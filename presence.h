#pragma once
#include "sensor.h"
#include <string_view>

namespace sensor::presence {
using View = std::wstring_view;

inline bool starts(View id, View prefix) {
    return id.substr(0, prefix.size()) == prefix;
}

// PnP IDs are upper case here. Ignore instance/serial text when checking for
// software enumerators. A real device may contain arbitrary text in its serial.
inline bool software(View id, View service) {
    for (auto p : {L"ROOT\\", L"SWD\\", L"SW\\", L"UMB\\", L"VMBUS\\", L"RDP",
                   L"VHF\\", L"VHID\\", L"VIRTUAL", L"HID\\VIRTUAL", L"HID\\VHID"})
        if (starts(id, p))
            return true;
    return service == L"VHF" || service == L"VHIDMINI" || service == L"VHIDMINI2" ||
           service == L"VIRTUALHID" || service == L"VJOY" || service == L"RDPINPUT";
}

// Only an actual USB device instance can be selected. A composite function
// (&MI_xx) has to be resolved to its parent, never treated as a new tablet.
inline bool usbDevice(View id) {
    if (!starts(id, L"USB\\VID_") || id.size() < 23 || id.substr(12, 5) != L"&PID_" ||
        id[21] != L'\\' || id.find(L'\\', 22) != View::npos)
        return false;
    for (auto part : {id.substr(8, 4), id.substr(17, 4)})
        if (part.find_first_not_of(L"0123456789ABCDEF") != View::npos)
            return false;
    return id.substr(8, 4) != L"0000";
}

// A USB interface may be one function of a composite device. Its hardware
// ID and the pen collection's USB-style hardware ID must still agree with
// that device. Don't e.g. promote a dock when its child disappears.
inline bool conflicts(View child, View parent) {
    if (!starts(child, L"HID\\VID_") && !starts(child, L"USB\\VID_"))
        return false;
    if (child.size() < 21 || child.substr(12, 5) != L"&PID_")
        return true;
    return child.substr(8, 4) != L"0000" && child.substr(8, 13) != parent.substr(8, 13);
}

inline bool bluetooth(View id) {
    // Classic HID profiles may be siblings of the DEV_ node, rather than
    // children. The service instance (including its per-device suffix) is
    // itself a suitable grouping key in that case.
    return starts(id, L"BTHENUM\\DEV_") || starts(id, L"BTHLE\\DEV_") ||
           starts(id, L"BTHENUM\\{00001124-0000-1000-8000-00805F9B34FB}");
}

inline bool integrated(View id) {
    return starts(id, L"ACPI\\") || starts(id, L"I2C\\") || starts(id, L"SPI\\");
}

enum class State { unbound, software, offline, driverless, ready };
struct Status {
    bool available = false, started = false, problem = false, noDriver = false;
    bool disconnected = false, removing = false;
};
inline State assess(View id, View service, const Status &status) {
    if (id.empty())
        return State::unbound;
    if (software(id, service))
        return State::software;
    if (!status.available || status.disconnected || status.removing)
        return State::offline;
    if (status.problem)
        return status.noDriver ? State::driverless : State::offline;
    return status.started ? State::ready : State::offline;
}
struct Node {
    std::wstring id;
    State state = State::unbound;
};

// This is the sole gate for both USB inventory and input endpoints. The
// enumerator supplies real devnodes from leaf to parent, never names, model
// matches, registry-installed drivers, or raw path fragments.
enum class Source { usbInventory, input };
struct Decision {
    std::wstring key;
    State state = State::unbound;
    explicit operator bool() const { return !key.empty(); }
};

inline Decision resolve(Source source, const std::vector<Node> &lineage) {
    bool inventory = source == Source::usbInventory;
    // An enabled interface must have a running driver. For inventory only, a
    // proven, physically enumerated USB device lacking a driver is still useful.
    for (size_t i = 0; i < lineage.size(); ++i) {
        auto &n = lineage[i];
        if (n.id.empty())
            break;
        if (n.state != State::ready && !(inventory && !i && n.state == State::driverless))
            return {{}, n.state};
        if (inventory) {
            if (i == 0 && !usbDevice(n.id))
                break;
            // A virtual USB controller can also publish a USB node or root
            // hub. Require the upstream host to be backed by PCI or firmware.
            if (i > 1 && starts(lineage[i - 1].id, L"USB\\ROOT_HUB") &&
                (starts(n.id, L"PCI\\VEN_") || starts(n.id, L"ACPI\\")))
                return {lineage.front().id, lineage.front().state};
            if (!starts(n.id, L"USB\\"))
                break;
        } else {
            if (usbDevice(n.id)) {
                for (size_t j = 0; j < i; ++j)
                    if (conflicts(lineage[j].id, n.id))
                        return {};
                return {n.id, State::ready};
            }
            if (bluetooth(n.id) || integrated(n.id))
                return {n.id, State::ready};
            // Do not follow the Bluetooth adapter itself and accidentally
            // merge wireless pens with each other under its USB VID/PID.
            if (starts(n.id, L"BTH\\") || starts(n.id, L"USB\\ROOT_HUB"))
                break;
        }
    }
    return {};
}

// Never create a second record for a missing USB parent. A stale or virtual
// collection can still supply a valid VID/PID after the tablet was unplugged.
inline Decision confirmInput(Decision decision, bool inUsbSnapshot) {
    if (decision && usbDevice(decision.key) && !inUsbSnapshot)
        return {{}, State::offline};
    return decision;
}

inline void count(Diagnostics &stats, State state) {
    if (state == State::software)
        ++stats.software;
    else if (state == State::offline || state == State::driverless)
        ++stats.offline;
    else if (state == State::unbound)
        ++stats.unbound;
}
} // namespace sensor::presence
