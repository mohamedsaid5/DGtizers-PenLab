#pragma once

#include <algorithm>
#include <cwchar>
#include <utility>
#include <set>
#include <string>
#include <vector>
#include "usb_flow.h"
#ifdef _WIN32
#include <windows.h>
#include <cfgmgr32.h>
#include <cwctype>
#endif

// This is a passive check of Windows USB enumeration. It never opens a device,
// changes power settings, or attributes a generic hotplug to the active tablet.
namespace usbcheck {
using Keys = std::set<std::wstring>;
struct Snapshot {
    bool valid = false;
    Keys present;
};

inline Snapshot readPresent() {
#ifdef _WIN32
    // https://learn.microsoft.com/windows/win32/api/cfgmgr32/nf-cfgmgr32-cm_get_device_id_listw
    // A USB arrival between the size and data queries can grow the MULTI_SZ.
    // Unknown USB devices may have VID_0000. Keep them for *change* detection
    // only. A target must already be in the main physical-device inventory.
    constexpr ULONG flags = CM_GETIDLIST_FILTER_ENUMERATOR | CM_GETIDLIST_FILTER_PRESENT;
    for (int attempt = 0; attempt < 3; ++attempt) {
        ULONG count = 0;
        if (CM_Get_Device_ID_List_SizeW(&count, L"USB", flags) != CR_SUCCESS ||
            !count || count > 1024 * 1024) return {};
        std::vector<wchar_t> ids(count + 2, 0);
        auto rc = CM_Get_Device_ID_ListW(L"USB", ids.data(), count, flags);
        if (rc == CR_BUFFER_SMALL) continue;
        if (rc != CR_SUCCESS) return {};
        Snapshot result{true,{}};
        for (const wchar_t *p = ids.data(); *p; p += std::wcslen(p) + 1) {
            std::wstring id(p);
            for (auto &c : id) c = std::towupper(c);
            if (id.rfind(L"USB\\",0) == 0 && id.rfind(L"USB\\ROOT_HUB",0) != 0 &&
                id.find(L"&MI_") == std::wstring::npos)
                result.present.insert(id);
        }
        return result;
    }
#endif
    return {}; // Enumeration errors must never look like a disconnect.
}

enum class Result { idle, watching, stable, interrupted, absent, unassigned, incomplete };
inline const char *code(Result r) {
    switch (r) {
        case Result::stable: return "stable";
        case Result::interrupted: return "interrupted";
        case Result::absent: return "not_detected";
        case Result::unassigned: return "unassigned";
        case Result::incomplete: return "incomplete";
        case Result::watching: return "watching";
        default: return "idle";
    }
}
inline bool comparable(Result r) {
    return r == Result::stable || r == Result::interrupted || r == Result::absent;
}
struct Change { int ms; bool present; };
struct Run {
    static constexpr int duration = 30000, period = 250;
    Result result = Result::idle;
    std::wstring key;
    Keys initial;
    int elapsed = 0, drops = 0, returns = 0, reads = 0, errors = 0, longestGap = 0;
    bool otherArrival = false, connected = false;
    std::vector<Change> changes;

    Stream stream;
    bool eventsAvailable=false;
    void edge(int ms,bool now) {
        if(!running() || blind() || now==connected)return;
        if(!changes.empty())ms=std::max(ms,changes.back().ms);
        connected=now;
        if(now)++returns;else ++drops;
        changes.push_back({std::min(ms,duration),now});
        stream.interrupt();
    }
    bool running() const {return result == Result::watching;}
    bool blind() const {return key.empty();}

    // For a missing tablet require explicit operator confirmation after the
    // cable is in place. An unrelated arrival is never a successful result.
    bool start(const std::wstring &target, const Snapshot &s, bool plugged) {
        if (running() || !s.valid || (target.empty() ? !plugged : !s.present.count(target)))
            return false;
        Run next;
        next.key = target;
        next.initial = s.present;
        next.connected = !next.blind();
        next.reads = 1;
        next.result = Result::watching;
        *this = std::move(next);
        return true;
    }
    void sample(int ms, const Snapshot &s) {
        if (!running() || ms <= elapsed) return;
        longestGap = std::max(longestGap, ms - elapsed);
        elapsed = ms;
        if (!s.valid) {
            ++errors;
        } else {
            ++reads;
            if (blind()) {
                for (const auto &id : s.present)
                    if (!initial.count(id)) otherArrival = true;
            } else {
                const bool now = s.present.count(key) != 0;
                edge(ms, now);
            }
        }
        if (elapsed < duration) return;
        // Reject stalled timers, suspend/resume and partial Windows snapshots.
        // A recorded interruption remains visible even if another read failed.
        if (drops) result = Result::interrupted;
        else if (errors || longestGap > 4 * period || reads < 90) result = Result::incomplete;
        else if (!blind()) result = Result::stable;
        else result = otherArrival ? Result::unassigned : Result::absent;
        initial.clear();
    }
};

enum class OtherPC { unknown, works, issue };
enum class Advice { retry, stable, cable, port, inspect, station, compare, uncertain };
inline Advice advice(const std::vector<Run> &runs, OtherPC peer) {
    if (runs.empty() || !comparable(runs.back().result)) return Advice::retry;
    if (runs.back().result == Result::stable) {
        if (runs.size() == 1) return Advice::stable;
        return runs.size() == 2 ? Advice::cable : Advice::port;
    }
    if (runs.size() < 3) return Advice::compare;
    if (peer == OtherPC::works) return Advice::station;
    if (peer == OtherPC::issue) return Advice::inspect;
    return Advice::uncertain;
}
} // namespace usbcheck
