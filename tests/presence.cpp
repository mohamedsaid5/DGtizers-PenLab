// g++ -std=c++17 -O2 -Wall -Wextra sensor.cpp tests/presence.cpp -o /tmp/testPresence && /tmp/testPresence
#include "../presence.h"
#include <cassert>
#include <iostream>
#include <set>

using namespace sensor::presence;
using std::wstring;

static Node active(const wstring &id, View service = {}) {
    Status s;
    s.available = s.started = true;
    return {id, assess(id, service, s)};
}

int main() {
    const auto usb = Source::usbInventory, input = Source::input;
    const auto pci = active(L"PCI\\VEN_8086&DEV_9D2F\\3&1234");
    const auto hub = active(L"USB\\ROOT_HUB30\\4&1234&0&0");
    const auto dock = active(L"USB\\VID_1234&PID_0056\\5&1234&0&1");
    const auto xp = active(L"USB\\VID_28BD&PID_0918\\XP01");
    const auto xp2 = active(L"USB\\VID_28BD&PID_0918\\XP02");
    const auto composite = active(L"USB\\VID_28BD&PID_0918&MI_01\\6&552&0&01");
    const auto stylus = active(L"HID\\VID_28BD&PID_0918&MI_01&COL01\\8&554&0&0000");
    const auto keys = active(L"HID\\VID_28BD&PID_0918&MI_01&COL02\\8&554&0&0001");

    // A path, a handle, an installed driver, and an unanchored collection
    // must never each become their own tablet. No product-name fallback.
    assert(!resolve(input, {}));
    assert(!resolve(input, {active(L"POINTER:42")}));
    assert(!resolve(input, {active(LR"(\\?\HID#VID_28BD&PID_0918#PEN#{GUID})")}));
    assert(!resolve(input, {stylus}));
    assert(!resolve(input, {stylus, composite}));
    assert(!resolve(input, {stylus, composite, dock}));
    assert(!resolve(input, {stylus, dock}));
    assert(!resolve(input, {active(L"HID\\VID_"), xp}));
    assert(!resolve(usb, {composite, xp, hub, pci}));
    assert(!resolve(usb, {active(L"USB\\VID_28BD&PID_0918\\"), hub, pci}));
    assert(!resolve(usb, {active(L"USB\\VID_2XBD&PID_0918\\1"), hub, pci}));
    assert(!resolve(usb, {active(L"USB\\VID_0000&PID_0002\\1"), hub, pci}));
    assert(!resolve(usb, {xp, hub}));
    assert(!resolve(usb, {xp, pci}));
    for (auto softwareParent : {L"ROOT\\XPPEN\\0000", L"SWD\\DRIVERENUM\\HUION",
                                L"SW\\WACOM\\0000", L"ROOT\\VIRTUALUSB\\0000",
                                L"VMBUS\\VID_28BD&PID_0918\\0", L"UMB\\XP-PEN\\0",
                                L"HID\\VIRTUALPEN\\0", L"RDPBUS\\INK\\0"}) {
        auto p = active(softwareParent);
        assert(resolve(input, {stylus, p, xp}).state == State::software);
        assert(resolve(usb, {xp, hub, p}).state == State::software);
    }
    assert(resolve(input, {active(stylus.id, L"VHIDMINI"), xp}).state == State::software);
    assert(resolve(input, {active(stylus.id, L"VHF"), xp}).state == State::software);

    // A stale leaf or parent fails, even when all other nodes still look live.
    Status status;
    assert(assess(stylus.id, {}, status) == State::offline);
    status.available = true;
    assert(assess(stylus.id, {}, status) == State::offline);
    status.started = true;
    for (bool Status::*flag : {&Status::removing, &Status::disconnected, &Status::problem}) {
        status.*flag = true;
        auto lost = assess(stylus.id, {}, status);
        assert(lost == State::offline);
        assert(!resolve(input, {{stylus.id, lost}, composite, xp}));
        assert(!resolve(input, {stylus, {composite.id, lost}, xp}));
        assert(!resolve(input, {stylus, composite, {xp.id, lost}}));
        assert(!resolve(usb, {{xp.id, lost}, hub, pci}));
        assert(!resolve(usb, {xp, {hub.id, lost}, pci}));
        status.*flag = false;
    }
    status.problem = status.noDriver = true;
    auto missing = Node{xp.id, assess(xp.id, {}, status)};
    assert(resolve(usb, {missing, hub, pci}).key == xp.id);
    assert(!resolve(input, {stylus, missing}));
    assert(!resolve(usb, {missing, hub, active(L"ROOT\\FAKEUSB\\0")}));

    // Two XPPens of exactly the same model stay separate, while HID, keys
    // and Ink resolve to the same physical instance. A fresh snapshot with
    // no USB parent invalidates a cached handle even if its old path survives.
    std::set<wstring> inventory;
    for (auto d : {xp, xp2, active(L"USB\\VID_0ED1&PID_7821\\BOSTO"),
                   active(L"USB\\VID_2FEB&PID_000B\\VEIKK"),
                   active(L"USB\\VID_256C&PID_2008\\HUION"),
                   active(L"USB\\VID_28BD&PID_0202\\ACK05"),
                   active(L"USB\\VID_056A&PID_0331\\REMOTE")}) {
        auto route = resolve(usb, {d, dock, hub, pci});
        assert(route.key == d.id && inventory.insert(route.key).second);
    }
    assert(inventory.size() == 7);
    auto selected = resolve(input, {stylus, composite, xp});
    auto panel = resolve(input, {keys, composite, xp});
    assert(selected.key == xp.id && selected.key == panel.key);
    assert(confirmInput(selected, inventory.count(selected.key)));
    inventory.erase(xp.id);
    assert(!confirmInput(selected, inventory.count(selected.key)));
    assert(!confirmInput(panel, inventory.count(panel.key)));
    auto other = resolve(input, {stylus, composite, xp2});
    assert(other.key == xp2.id && confirmInput(other, inventory.count(other.key)));

    // Bluetooth and onboard pen collections require distinct, active
    // hardware nodes. The USB radio is not a surrogate Bluetooth tablet.
    auto classic = active(L"BTHENUM\\{00001124-0000-1000-8000-00805F9B34FB}_VID&0002056A\\A001");
    auto ble = active(L"BTHLE\\DEV_AABBCCDDEEFF\\8&5106&0&AABBCCDDEEFF");
    auto acpi = active(L"ACPI\\WCOM1234\\1");
    for (auto physical : {classic, ble, acpi, active(L"BTHENUM\\DEV_AABBCCDDEEFF\\1"),
                          active(L"I2C\\WCOM1234\\2"), active(L"SPI\\WCOM1234\\2")}) {
        auto route = resolve(input, {stylus, physical});
        assert(route.key == physical.id && confirmInput(route, false));
        assert(!resolve(input, {stylus, {physical.id, State::offline}}));
    }
    assert(!resolve(input, {stylus, active(L"BTH\\MS_BTHBRB\\1"), dock}));
    assert(!resolve(input, {stylus, hub, pci}));
    sensor::Diagnostics stats;
    for (auto state : {State::ready, State::software, State::unbound, State::driverless, State::offline})
        count(stats, state);
    assert(stats.software == 1 && stats.unbound == 1 && stats.offline == 2);
#ifndef _WIN32
    sensor::Engine engine;
    assert(engine.scan(&stats).empty());
    assert(!stats.unbound && !stats.software && !stats.offline);
#endif
    std::cout << "Presence: USB, Bluetooth, integrated pens, software, stale and unplugged inputs OK\n";
}
