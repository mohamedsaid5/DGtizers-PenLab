// Windows support for sensor.cpp. All reads are local to present devices.
// This file is included in its own translation unit, outside Qt headers.
#ifndef NOMINMAX
#define NOMINMAX
#endif
#if !defined(_WIN32_WINNT) || (_WIN32_WINNT < 0x0a00)
#undef _WIN32_WINNT
#define _WIN32_WINNT 0x0a00
#endif
#include <windows.h>
#include <setupapi.h>
#include <cfgmgr32.h>
#include <initguid.h>
#include <devpkey.h>
extern "C" {
#include <hidsdi.h>
#if defined(__MINGW32__) && !defined(CM_Get_Device_Interface_Property)
// MinGW-w64 12 ships the cfgmgr32 import but omits this SDK declaration.
CMAPI CONFIGRET WINAPI CM_Get_Device_Interface_PropertyW(PCWSTR, const DEVPROPKEY *, DEVPROPTYPE *,
                                                        PBYTE, PULONG, ULONG);
#endif
}
#include "sensor_packets.h"
#include "huion_extra.h"
#include "pen_history.h"
#include "pad_packets.h"
#include "presence.h"
#include <cwctype>
#include <map>
#include <set>

namespace sensor {
namespace win {
using packet::Byte;
using packet::Controls;
using packet::List;
using packet::plausible;
using packet::pressure;
using packet::Profile;
using packet::ratio;
using packet::State;
using packet::Text;
using packet::View;
using std::map;
using std::set;
using std::vector;

Text cap(Text s) {
    for (auto &c : s)
        c = std::towupper(c);
    return s;
}
Text clean(Text s) {
    for (auto &c : s)
        if (c < 32 || (c >= 0x202a && c <= 0x202e) || (c >= 0x2066 && c <= 0x2069))
            c = L' ';
    auto i = s.find_first_not_of(L' ');
    if (i == Text::npos)
        return {};
    s = s.substr(i);
    s.resize(s.find_last_not_of(L' ') + 1);
    return s;
}
Text hex4(unsigned i) {
    wchar_t b[12];
    swprintf(b, 12, L"%04X", i & 0xffff);
    return b;
}
Text idOf(Text path) {
    auto a = path.find(L"VID_"), b = path.find(L"PID_");
    if (a == Text::npos || b == Text::npos || a + 8 > path.size() || b + 8 > path.size())
        return {};
    return path.substr(a + 4, 4) + L":" + path.substr(b + 4, 4);
}
Text apparentSerial(Text s) {
    s = clean(s);
    if (s.size() < 4 || s.size() > 128 || s.find_first_not_of(L"0 -") == Text::npos ||
        s.find_first_of(L"&#{}\\/") != Text::npos)
        return {};
    auto u = cap(s);
    if (u == L"UNKNOWN" || u == L"DEFAULT" || u == L"12345678" || u == L"0123456789" || u == L"NONE")
        return {};
    return s;
}
bool known(View id) {
    auto vid = id.substr(0, 4);
    return vid == L"28BD" || vid == L"256C" || vid == L"2FEB" || vid == L"056A" || vid == L"5543" ||
           vid == L"0531" || id == L"0ED1:7821";
}
bool tablet(View id, View name) {
    if (known(id))
        return true;
    Text u = cap(Text(name));
    for (auto f : {L"BOSTO", L"VEIKK", L"HUION", L"DIGIDRAW", L"UGEE", L"XPPEN", L"XP-PEN", L"XENCELABS",
                   L"TOURBOX", L"WACOM", L"PEN DISPLAY", L"PEN TABLET", L"GRAPHICS TABLET", L"DRAWING TABLET",
                   L"DIGITIZER", L"GRAPHIC TABLET", L"TABLET DEVICE"})
        if (u.find(f) != Text::npos)
            return true;
    return false;
}
Text label(View id) {
    if (id == L"28BD:0918")
        return L"XPPen Star G960S Plus";
    if (id == L"28BD:0202")
        return L"XPPen ACK05";
    if (id == L"056A:0331")
        return L"Wacom ExpressKey Remote";
    if (id == L"28BD:5202" || id == L"28BD:5203")
        return L"Xencelabs Quick Keys";
    if (id == L"2FEB:0009")
        return L"VEIKK VK430 ?";
    if (id == L"2FEB:000B")
        return L"VEIKK Voila L VO1060";
    if (id.substr(0, 4) == L"2FEB") {
        for (auto &p : packet::profiles)
            if (id == p.id)
                return Text(p.name) + L" ?";
        return L"VEIKK";
    }
    return {};
}
Text nodeID(DEVINST node) {
    wchar_t path[MAX_DEVICE_ID_LEN] = {};
    return CM_Get_Device_IDW(node, path, MAX_DEVICE_ID_LEN, 0) == CR_SUCCESS ? cap(path) : Text();
}
Text attribute(DEVINST node, const DEVPROPKEY &key) {
    wchar_t val[512] = {};
    ULONG size = sizeof(val) - 2;
    DEVPROPTYPE type = 0;
    return CM_Get_DevNode_PropertyW(node, &key, &type, (BYTE *)val, &size, 0) == CR_SUCCESS &&
                   type == DEVPROP_TYPE_STRING
               ? clean(val)
               : Text();
}
Text pathOf(HANDLE device) {
    UINT n = 0;
    if (GetRawInputDeviceInfoW(device, RIDI_DEVICENAME, nullptr, &n) != 0 || n < 1 || n > 4096)
        return {};
    vector<wchar_t> b(n + 1);
    return GetRawInputDeviceInfoW(device, RIDI_DEVICENAME, b.data(), &n) == UINT(-1) ? Text() : Text(b.data());
}
using Devices = map<Text, Device>;
struct DriverData {
    Text version,date,provider,service;
    void apply(Device &d)const{
        d.driverVersion=version;d.driverProvider=provider;d.driverDate=date;d.driverService=service;
    }
};
static DriverData driverData(DEVINST node){
    DriverData d;
    d.provider=attribute(node,DEVPKEY_Device_DriverProvider);
    d.version=attribute(node,DEVPKEY_Device_DriverVersion);
    d.service=attribute(node,DEVPKEY_Device_Service);
    FILETIME fileTime{};DEVPROPTYPE type=0;ULONG size=sizeof(fileTime);
    SYSTEMTIME t{};
    if(CM_Get_DevNode_PropertyW(node,&DEVPKEY_Device_DriverDate,&type,
        reinterpret_cast<PBYTE>(&fileTime),&size,0)==CR_SUCCESS && type==DEVPROP_TYPE_FILETIME &&
        size==sizeof(fileTime) && FileTimeToSystemTime(&fileTime,&t) && t.wYear>1970){
        wchar_t date[24]{};
        swprintf(date,24,L"%04u-%02u-%02u",unsigned(t.wYear),unsigned(t.wMonth),unsigned(t.wDay));
        d.date=date;
    }
    return d;
}
struct Identity {
    Text key, desc, driver;
    presence::State state = presence::State::unbound;
    DriverData details;
};

bool reportedFalse(DEVINST node, const DEVPROPKEY &key) {
    DEVPROP_BOOLEAN value = DEVPROP_TRUE;
    ULONG size = sizeof(value);
    DEVPROPTYPE type = 0;
    return CM_Get_DevNode_PropertyW(node, &key, &type, reinterpret_cast<BYTE *>(&value), &size, 0) ==
               CR_SUCCESS && type == DEVPROP_TYPE_BOOLEAN && value == DEVPROP_FALSE;
}

presence::Node inspect(DEVINST node) {
    auto id = nodeID(node);
    ULONG flags = 0, problem = 0;
    presence::Status status;
    status.available = CM_Get_DevNode_Status(&flags, &problem, node, 0) == CR_SUCCESS;
    status.started = flags & DN_STARTED;
    status.problem = flags & DN_HAS_PROBLEM;
    status.noDriver = problem == CM_PROB_FAILED_INSTALL || problem == CM_PROB_NOT_CONFIGURED;
    status.removing = flags & (DN_WILL_BE_REMOVED | DN_QUERY_REMOVE_PENDING | DN_QUERY_REMOVE_ACTIVE);
    status.disconnected = (flags & DN_DEVICE_DISCONNECTED) || reportedFalse(node, DEVPKEY_Device_IsPresent);
    if (presence::bluetooth(id))
        status.disconnected |= reportedFalse(node, DEVPKEY_DeviceContainer_IsConnected);
    auto service = cap(attribute(node, DEVPKEY_Device_Service));
    return {id, presence::assess(id, service, status)};
}

// Every cache is per scan. A replug always requires fresh PnP evidence, even
// when Windows reuses the same handle, VID/PID, instance string or device name.
struct Snapshot {
    map<DEVINST, presence::Node> nodes;
    map<HANDLE, Identity> handles;
    Diagnostics stats;

    presence::Decision walk(DEVINST node, presence::Source source, DEVINST &anchor) {
        vector<presence::Node> path;
        for (int i = 0; i < 20; ++i) {
            auto found = nodes.find(node);
            if (found == nodes.end())
                found = nodes.emplace(node, inspect(node)).first;
            const auto &n = found->second;
            path.push_back(n);
            anchor = node;
            if (n.id.empty() || (n.state != presence::State::ready &&
                                 !(i == 0 && n.state == presence::State::driverless)))
                break;
            if (source == presence::Source::input) {
                if (presence::usbDevice(n.id) || presence::bluetooth(n.id) || presence::integrated(n.id) ||
                    presence::starts(n.id, L"BTH\\") || presence::starts(n.id, L"USB\\ROOT_HUB"))
                    break;
            } else if (!presence::starts(n.id, L"USB\\"))
                break;
            DEVINST parent;
            if (CM_Get_Parent(&parent, node, 0) != CR_SUCCESS || parent == node)
                break;
            node = parent;
        }
        return presence::resolve(source, path);
    }

    Identity locate(Text path, const Devices &items) {
        // Ask Windows for the interface ID. Turning a symbolic link into a
        // string key before proving it is active is how drivers became pens.
        if (path.empty())
            return {};
        if (presence::starts(path, L"\\??\\"))
            path.replace(0, 4, L"\\\\?\\");
        wchar_t instance[MAX_DEVICE_ID_LEN] = {};
        DEVPROPTYPE type = 0;
        ULONG size = sizeof(instance);
        if (CM_Get_Device_Interface_PropertyW(path.c_str(), &DEVPKEY_Device_InstanceId, &type,
                reinterpret_cast<BYTE *>(instance), &size, 0) != CR_SUCCESS ||
            type != DEVPROP_TYPE_STRING || !*instance)
            return {};
        DEVPROP_BOOLEAN enabled = DEVPROP_FALSE;
        size = sizeof(enabled);
        if (CM_Get_Device_Interface_PropertyW(path.c_str(), &DEVPKEY_DeviceInterface_Enabled, &type,
                reinterpret_cast<BYTE *>(&enabled), &size, 0) != CR_SUCCESS ||
            type != DEVPROP_TYPE_BOOLEAN || enabled != DEVPROP_TRUE)
            return {{}, {}, {}, presence::State::offline};
        DEVINST node, anchor;
        if (CM_Locate_DevNodeW(&node, instance, CM_LOCATE_DEVNODE_NORMAL) != CR_SUCCESS)
            return {{}, {}, {}, presence::State::offline};
        auto route = walk(node, presence::Source::input, anchor);
        route = presence::confirmInput(route, items.count(route.key) != 0);
        if (!route)
            return {{}, {}, {}, route.state};
        auto description = attribute(anchor, DEVPKEY_Device_BusReportedDeviceDesc);
        if (description.empty() && node != anchor)
            description = attribute(node, DEVPKEY_Device_BusReportedDeviceDesc);
        return {route.key, description, attribute(node, DEVPKEY_Device_DriverDesc), route.state, driverData(node)};
    }

    const Identity &input(HANDLE h, const Text &path, const Devices &items) {
        auto found = handles.find(h);
        if (found == handles.end()) {
            found = handles.emplace(h, locate(path, items)).first;
            presence::count(stats, found->second.state);
        }
        return found->second;
    }
};
void usbInventory(Devices &items, Snapshot &scan) {
    auto set = SetupDiGetClassDevsW(nullptr, L"USB", nullptr, DIGCF_PRESENT | DIGCF_ALLCLASSES);
    if (set == INVALID_HANDLE_VALUE)
        return;
    SP_DEVINFO_DATA info{};
    info.cbSize = sizeof(info);
    for (DWORD i = 0; SetupDiEnumDeviceInfo(set, i, &info); ++i) {
        if (!presence::usbDevice(nodeID(info.DevInst)))
            continue;
        DEVINST anchor;
        auto route = scan.walk(info.DevInst, presence::Source::usbInventory, anchor);
        if (!route)
            continue;
        const auto &inst = route.key;
        auto id = idOf(inst);
        auto &d = items[inst];
        d.key = inst;
        d.usb = true;
        d.driverProblem = route.state == presence::State::driverless;
        d.vidpid = id;
        d.name = attribute(info.DevInst, DEVPKEY_Device_BusReportedDeviceDesc);
        if (d.name.empty())
            d.name = L"USB " + id;
        d.driver = attribute(info.DevInst, DEVPKEY_Device_DriverDesc);
        d.hardware = d.name;
        d.candidate = tablet(id, d.name);
        if(d.candidate)driverData(info.DevInst).apply(d);
        DWORD type = 0, flags = 0;
        if (SetupDiGetDeviceRegistryPropertyW(set, &info, SPDRP_CAPABILITIES, &type,
                                              reinterpret_cast<BYTE *>(&flags), sizeof(flags), nullptr) &&
            (flags & CM_DEVCAP_UNIQUEID))
            d.serial = d.usbSerial = apparentSerial(inst.substr(inst.rfind(L'\\') + 1));
    }
    SetupDiDestroyDeviceInfoList(set);
}
struct Endpoint {
    Text key, id;
    HANDLE handle = nullptr;
    USHORT page = 0, usage = 0;
    bool digitizer = false, touch = false;
    set<int> barrelFixReports, tipReports;
    map<int,unsigned> barrelValues;
    int length = 0, pressureMax = -1;
    vector<BYTE> mem;
    const Profile *profile = nullptr;
    const Controls *panel = nullptr;
    map<int, State> states;
    map<int,pad::PanelArray> panelFormats;
    bool cintiqControls=false;
    PHIDP_PREPARSED_DATA descriptor() {
        return mem.empty() ? nullptr : reinterpret_cast<PHIDP_PREPARSED_DATA>(mem.data());
    }
    // Some Windows stacks expose the control interface without a pen.
    // Only the vendor report descriptor can prove this sibling is a panel.
    bool bostoCollection() {
        if (id != L"0ED1:7821" || page != 0xff00 || usage != 1 || length != 8 || !descriptor())
            return false;
        HIDP_VALUE_CAPS v{};
        USHORT count = 1;
        return HidP_GetSpecificValueCaps(HidP_Input, 0xff00, 0, 2, &v, &count, descriptor()) ==
                   HIDP_STATUS_SUCCESS && count == 1 && v.ReportID == 4 && v.BitSize == 8 &&
               v.ReportCount == 7 && v.LogicalMin == 0 && v.LogicalMax == 255;
    }
    void load(const Text &tag) {
        UINT n = 0;
        if (GetRawInputDeviceInfoW(handle, RIDI_PREPARSEDDATA, nullptr, &n) != 0 || !n || n > 1024 * 256)
            return;
        mem.resize(n);
        if (GetRawInputDeviceInfoW(handle, RIDI_PREPARSEDDATA, mem.data(), &n) == UINT(-1)) {
            mem.clear();
            return;
        }
        HIDP_CAPS c{};
        if (HidP_GetCaps(descriptor(), &c) != HIDP_STATUS_SUCCESS) {
            mem.clear();
            return;
        }
        length = c.InputReportByteLength;
        if(wacom_panel::descriptorControls(id,length) && c.NumberInputButtonCaps &&
           c.NumberInputButtonCaps<=512){
            USHORT count=c.NumberInputButtonCaps;
            vector<HIDP_BUTTON_CAPS> keys(count);
            if(HidP_GetButtonCaps(HidP_Input,keys.data(),&count,descriptor())==HIDP_STATUS_SUCCESS &&
               count==keys.size())cintiqControls=wacom_panel::descriptorMatch(id,length,keys);
        }
        // Only descriptor-confirmed vendor byte arrays can identify a
        // shorter physical key report within a larger composite collection.
        if(length>8 && c.NumberInputValueCaps && c.NumberInputValueCaps<=512 &&
            c.NumberInputButtonCaps<=512 && (id.substr(0,4)==L"28BD" || id.substr(0,4)==L"256C" ||
                id.substr(0,4)==L"056A" || id.substr(0,4)==L"2FEB")){
            USHORT nv=c.NumberInputValueCaps,nb=c.NumberInputButtonCaps;
            vector<HIDP_VALUE_CAPS> values(nv);
            vector<HIDP_BUTTON_CAPS> keys(nb);
            if(HidP_GetValueCaps(HidP_Input,values.data(),&nv,descriptor())==HIDP_STATUS_SUCCESS &&
                nv==values.size() && (!nb || (HidP_GetButtonCaps(HidP_Input,keys.data(),&nb,descriptor())==
                     HIDP_STATUS_SUCCESS && nb==keys.size())))
                panelFormats=pad::panelArrays(id,tag,length,values,keys);
        }
        // Some tablets share USB/Bluetooth IDs with accessories. The ID
        // alone is insufficient evidence to reinterpret Secondary Tip.
        if (digitizer &&
            c.NumberInputButtonCaps && c.NumberInputButtonCaps <= 512) {
            USHORT count = c.NumberInputButtonCaps;
            vector<HIDP_BUTTON_CAPS> buttons(count);
            if (HidP_GetButtonCaps(HidP_Input, buttons.data(), &count, descriptor()) == HIDP_STATUS_SUCCESS &&
                count <= buttons.size()) {
                map<std::pair<int, int>, packet::PenSwitches> groups;
                for (USHORT i = 0; i < count; ++i) {
                    const auto &cap = buttons[i];
                    if (cap.UsagePage != 13)
                        continue;
                    auto &group = groups[{cap.ReportID, cap.LinkCollection}];
                    if (!cap.IsRange) {
                        group.include(cap.NotRange.Usage);
                    } else if (cap.Range.UsageMax >= cap.Range.UsageMin &&
                               cap.Range.UsageMax - cap.Range.UsageMin <= 4) {
                        for (unsigned u = cap.Range.UsageMin; u <= cap.Range.UsageMax; ++u)
                            group.include(u);
                    }
                }
                for (const auto &item : groups){
                    if(item.second.tip)tipReports.insert(item.first.first);
                    if (item.second.mislabelledBarrel(id, tag))
                        barrelFixReports.insert(item.first.first);
                }
            }
        }
        // HIDP_VALUE_CAPS entries are not returned by HidP_GetUsages.
        // Cache only unambiguous binary switches for this report ID.
        if (digitizer && c.NumberInputValueCaps) {
            for (USHORT u : {0x44,0x5a}) {
                HIDP_VALUE_CAPS cap{};
                USHORT found=1;
                if (HidP_GetSpecificValueCaps(HidP_Input,13,0,u,&cap,&found,descriptor())==HIDP_STATUS_SUCCESS &&
                    found==1 && cap.IsAbsolute && cap.ReportCount==1 && cap.LogicalMin==0 && cap.LogicalMax==1)
                    barrelValues[cap.ReportID] |= u==0x44 ? 1u : 2u;
            }
        }
        HIDP_VALUE_CAPS v{};
        USHORT count = 1;
        if (HidP_GetSpecificValueCaps(HidP_Input, 13, 0, 48, &v, &count, descriptor()) == HIDP_STATUS_SUCCESS &&
            count == 1 && v.LogicalMax > v.LogicalMin)
            pressureMax = v.LogicalMax;
    }
};
struct Pen {
    Text key;
    vector<POINTER_DEVICE_PROPERTY> axes;
    int x = -1, y = -1, p = -1, battery = -1;
    vector<POINTER_DEVICE_PROPERTY> switches;
    void load(HANDLE h, const Device &device, const Text &tag, bool matchingPen) {
        UINT n = 0;
        if (!GetPointerDeviceProperties(h, &n, nullptr) || n > 512 || !n)
            return;
        vector<POINTER_DEVICE_PROPERTY> all(n);
        if (!GetPointerDeviceProperties(h, &n, all.data()) || n > all.size())
            return;
        all.resize(n);
        packet::PenSwitches shape;
        for (const auto &a : all)
            if (a.usagePageId == 13)
                shape.include(a.usageId);
        const bool fixSecondaryTip = matchingPen || shape.mislabelledBarrel(device.vidpid, tag);
        bool first = false, second = false;
        for (auto &a : all) {
            if (a.logicalMax <= a.logicalMin)
                continue;
            auto pg = a.usagePageId, u = a.usageId;
            if (pg == 13 && a.logicalMin == 0 && a.logicalMax == 1) {
                bool secondary = u == 0x5a || (u == 0x43 && fixSecondaryTip && !shape.secondaryBarrel);
                if ((u == 0x44 && !first) || (secondary && !second)) {
                    switches.push_back(a);
                    first |= u == 0x44;
                    second |= secondary;
                }
            }
            int *index = pg == 1 && u == 48      ? &x
                         : pg == 1 && u == 49    ? &y
                         : pg == 13 && u == 48   ? &p
                         : pg == 13 && u == 0x3b ? &battery
                                                 : nullptr;
            if (index && *index < 0) {
                *index = int(axes.size());
                axes.push_back(a);
            }
        }
    }
    void readSwitches(UINT pointer, Event &e) {
        // Some drivers omit these optional properties. Read separately so a
        // rejected button query cannot discard pressure, battery or position.
        LONG values[2] = {};
        if(switches.empty())return;
        if(!GetRawPointerDeviceData(pointer,1,UINT(switches.size()),switches.data(),values)){
            // One unsupported optional usage must not suppress its sibling.
            for(size_t i=0;i<switches.size();++i)
                if(!GetRawPointerDeviceData(pointer,1,1,&switches[i],values+i))values[i]=-1;
        }
        bool primary = false;
        for (size_t i = 0; i < switches.size(); ++i) {
            if (values[i] != 0 && values[i] != 1)
                continue;
            if (switches[i].usageId == 0x44)
                primary = values[i] != 0;
            else
                e.side2 = values[i] != 0;
        }
        // Some drivers expose a generic barrel flag for either button.
        // Prefer an explicit secondary bit and preserve simultaneous presses
        // when the primary usage also confirms them.
        e.side = primary || (e.side && !e.side2);
        if(primary)e.genericBarrel=false;
    }
    double fraction(int i, const LONG *data) const {
        if (!data || i < 0)
            return -1.;
        return ratio(data[i], axes[i].logicalMin, axes[i].logicalMax);
    }
};
Text fwMark(const Device &d) {
    if(auto tag=sensor::huion_extra::tagFor(d);!tag.empty())return tag;
    auto s = cap(d.firmware);
    if (s.find(L"HUION_") == 0) {
        auto k = s.find(L'_', 6);
        if (k == Text::npos || s.size() != k + 7 || s.find_first_not_of(L"0123456789", k + 1) != Text::npos)
            return {};
        return s.substr(6, k - 6);
    }
    if (d.vidpid == L"2FEB:0009")
        return s;
    return {};
}
bool display24Candidate(const Text &id){
    return id==L"28BD:520D" || id==L"28BD:520A";
}
void descriptors(Device &d, const Text &path, bool firmwareOnly,const Text &sourceId) {
    if (path.empty())
        return;
    // Query strings with zero desired I/O access. No output or feature reports.
    HANDLE h = CreateFileW(path.c_str(), 0, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING,
                           FILE_ATTRIBUTE_NORMAL, nullptr);
    if (h == INVALID_HANDLE_VALUE)
        return;
    wchar_t value[256] = {};
    if (!firmwareOnly && HidD_GetProductString(h, value, sizeof(value) - 2)) {
        auto s = clean(value);
        if (!s.empty() && s != d.hardware) {
            if (d.hardware.empty())
                d.hardware = s;
            if (d.name.empty() || d.name.find(s) == Text::npos)
                d.name = d.name.empty() ? s : d.name + L" · " + s;
        }
    }
    if (!firmwareOnly && d.hidSerial.empty() && HidD_GetSerialNumberString(h, value, sizeof(value) - 2)) {
        d.hidSerial=apparentSerial(value);
        if(!d.hidSerial.empty()) d.serial=d.hidSerial;
    }
    // Xencelabs may put the LPH2412 model string at USB index 4.
    // A missing/foreign string never qualifies a display by USB ID alone.
    int idx = d.vidpid.find(L"256C:") == 0 ? 201 : d.vidpid == L"2FEB:0009" ? 23 :
              (sourceId==d.vidpid && display24Candidate(sourceId)) ? 4 : 0;
    if (idx && d.firmware.empty() && HidD_GetIndexedString(h, idx, value, sizeof(value) - 2))
        d.firmware = clean(value);
    if(d.vidpid==L"256C:006E" && !d.h420Descriptor && d.firmware.empty() &&
       HidD_GetIndexedString(h,6,value,sizeof(value)-2) && cap(clean(value))==L"H420")
        d.h420Descriptor=true;
    CloseHandle(h);
}

using Endpoints = map<HANDLE, Endpoint>;
using Pointers = map<HANDLE, Pen>;
void collectHid(Devices &items, Endpoints &endpoints, Snapshot &scan) {
    UINT count = 0;
    if (GetRawInputDeviceList(nullptr, &count, sizeof(RAWINPUTDEVICELIST)) != 0 || count > 4096 || !count)
        return;
    vector<RAWINPUTDEVICELIST> list(count);
    UINT n = GetRawInputDeviceList(list.data(), &count, sizeof(RAWINPUTDEVICELIST));
    if (n == UINT(-1) || n > list.size())
        return;
    list.resize(n);
    map<Text, int> queried;
    for (const auto &entry : list) {
        if (entry.dwType != RIM_TYPEHID)
            continue;
        auto h = entry.hDevice;
        RID_DEVICE_INFO info{};
        info.cbSize = sizeof(info);
        UINT size = sizeof(info);
        if (GetRawInputDeviceInfoW(h, RIDI_DEVICEINFO, &info, &size) == UINT(-1))
            continue;
        auto hid = info.hid;
        auto pg = hid.usUsagePage, u = hid.usUsage;
        bool pen = pg == 13 && (u == 1 || u == 2 || u == 0x20);
        bool touch = pg == 13 && (u == 4 || u == 5);
        bool pad = (pg == 1 && (u == 7 || u == 8 || u == 0x0e)) || pg == 12 || pg == 13 || pg >= 0xff00;
        if (!pen && !touch && !pad)
            continue;
        Text path = pathOf(h);
        const auto &loc = scan.input(h, path, items);
        if (loc.key.empty())
            continue;
        Text id = hex4(hid.dwVendorId) + L":" + hex4(hid.dwProductId);
        auto member = items.find(loc.key);
        if (!pen && !touch && !tablet(id, loc.desc) && (member == items.end() || !member->second.candidate))
            continue;
        Device &d = items[loc.key];
        d.key = loc.key;
        if (d.vidpid.empty())
            d.vidpid = id;
        if (d.name.empty() && !loc.desc.empty())
            d.name = loc.desc;
        if (d.hardware.empty())
            d.hardware = d.name;
        if ((d.driver.empty() || pen) && !loc.driver.empty()){
            d.driver = loc.driver;loc.details.apply(d);
        }
        if (pen || known(id) || d.candidate) {
            // A composite tablet's first collection may not expose its
            // indexed firmware string. Retry on at most two pen/vendor
            // siblings of the same physical unit, only while still missing.
            int &tries = queried[loc.key];
            const bool needsTag = id.find(L"256C:") == 0 || id == L"2FEB:0009" || display24Candidate(id);
            const auto code = id == L"0ED1:7821" ? packet::bostoCode(d) : Text();
            const bool needsProduct = id == L"0ED1:7821" &&
                                      (code.empty() || code == L"T640" || code == L"T430" || code == L"T1060");
            if (!tries || (((needsTag && d.firmware.empty()) || needsProduct) &&
                           (pen || pg >= 0xff00) && tries < 3)) {
                descriptors(d, path, tries > 0 && !needsProduct, id);
                ++tries;
            }
        }
        d.hid = true;
        d.pen |= pen;
        d.touch |= touch;
        d.candidate |= pen || tablet(id, d.name);
        if (d.name.empty())
            d.name = (pen ? L"HID digitizer " : touch ? L"HID touch " : L"HID ") + id;
        if (touch)
            continue;
        auto &a = endpoints[h];
        a.handle = h;
        a.key = d.key;
        a.id = id;
        a.page = pg;
        a.usage = u;
        a.digitizer = pen;
        d.controls |= !pen && pad;
    }
    // Assign profiles only after all endpoint metadata has been gathered.
    // Never bind a first collection using another physical device's tag.
    for (auto &entry : endpoints) {
        auto &a = entry.second;
        auto &d = items.at(a.key);
        Text tag = fwMark(d);
        a.load(tag);
        a.profile = packet::identify(a.id, a.length, tag);
        a.panel = packet::controlLayout(a.id, a.length, tag);
        if (a.profile) {
            auto &p = *a.profile;
            d.pen = true;
            packet::noteProfile(d, p);
            d.controls |= p.buttons > 0;
        }
        if (a.pressureMax > 0 && a.digitizer)
            d.pressureMax = a.pressureMax;
        d.direct |= a.digitizer || a.profile;
        d.controls |= (d.vidpid==a.id && sensor::huion_extra::layout(a.id,a.length,tag));
        d.controls |= bool(a.panel) || a.cintiqControls || sensor::wacom_panel::layout(a.id,a.length)!=nullptr;
    }
}
void collectPointers(Devices &items, Pointers &pointers, Snapshot &scan, const Endpoints &endpoints) {
    UINT n = 0;
    if (!GetPointerDevices(&n, nullptr) || n > 512 || !n)
        return;
    vector<POINTER_DEVICE_INFO> list(n);
    if (!GetPointerDevices(&n, list.data()) || n > list.size())
        return;
    list.resize(n);
    for (auto &item : list) {
        auto type = item.pointerDeviceType;
        bool pen = type == POINTER_DEVICE_TYPE_INTEGRATED_PEN || type == POINTER_DEVICE_TYPE_EXTERNAL_PEN;
        if (!pen && type != POINTER_DEVICE_TYPE_TOUCH)
            continue;
        HANDLE h = item.device;
        if (!h)
            continue;
        Text product = clean(item.productString);
        const auto &loc = scan.input(h, pathOf(h), items);
        if (loc.key.empty())
            continue;
        const auto &bound = loc.key;
        Device &d = items[bound];
        d.key = bound;
        if (d.driver.empty()){
            d.driver = loc.driver;loc.details.apply(d);
        }
        if (d.name.empty())
            d.name = loc.desc;
        if (d.name.empty())
            d.name = product.empty() ? (pen ? L"Windows Ink" : L"Windows Touch") : product;
        if (d.hardware.empty())
            d.hardware = product;
        else if (pen && d.vidpid == L"0ED1:7821" && !product.empty() &&
                 d.hardware.find(product) == Text::npos && d.name.find(product) == Text::npos)
            d.hardware += L" · " + product;
        d.ink |= pen;
        d.pen |= pen;
        d.candidate |= pen;
        d.touch |= !pen;
        auto &p = pointers[h];
        p.key = d.key;
        const auto ep = endpoints.find(h);
        p.load(h, d, fwMark(d), ep != endpoints.end() && !ep->second.barrelFixReports.empty());
        if(pen && p.x>=0 && p.y>=0){
            RECT axes{},screen{};
            if(item.displayOrientation!=0)d.display.conflict=true;
            else if(GetPointerDeviceRects(h,&axes,&screen) &&
                    axes.right>axes.left && axes.bottom>axes.top)
                d.display.offer(screen.left,screen.top,screen.right-screen.left,screen.bottom-screen.top);
        }
        if (pen && p.p >= 0)
            d.pointerPressureMax = p.axes[p.p].logicalMax;
    }
}
struct Field {
    int v = 0, lo = 0, hi = 0;
    bool absolute = false, present = false;
    double fraction() const { return present ? ratio(v, lo, hi) : -1.; }
};
struct Report {
    PHIDP_PREPARSED_DATA pp;
    PCHAR data;
    ULONG length;
    unsigned barrelValues = 0;
    Field field(USHORT pg, USHORT u) {
        if (!pp)
            return {};
        HIDP_VALUE_CAPS c{};
        USHORT n = 1;
        ULONG val = 0;
        if (HidP_GetSpecificValueCaps(HidP_Input, pg, 0, u, &c, &n, pp) != HIDP_STATUS_SUCCESS || n != 1 ||
            c.LogicalMax <= c.LogicalMin || !c.BitSize || c.BitSize > 32)
            return {};
        if (HidP_GetUsageValue(HidP_Input, pg, c.LinkCollection, u, &val, pp, data, length) != HIDP_STATUS_SUCCESS)
            return {};
        if (c.LogicalMin < 0 && c.BitSize < 32 && (val & (1u << (c.BitSize - 1))))
            val |= ~0u << c.BitSize;
        int v = static_cast<LONG>(val);
        if (!plausible(v, c.LogicalMin, c.LogicalMax))
            return {};
        return {v, int(c.LogicalMin), int(c.LogicalMax), bool(c.IsAbsolute), true};
    }
    vector<USAGE> usages(USHORT pg, bool &valid) {
        if (!pp) {
            valid = false;
            return {};
        }
        USAGE u[128];
        ULONG n = 128;
        valid = HidP_GetUsages(HidP_Input, pg, 0, u, &n, pp, data, length) == HIDP_STATUS_SUCCESS && n <= 128;
        if (!valid)
            return {};
        return {u, u + n};
    }
    bool switches(Event &e, bool fixSecondaryTip) {
        bool valid = false;
        auto usagesOn = usages(13, valid);
        packet::PenSwitches pressed;
        for (auto u : usagesOn)
            pressed.include(u);
        if (barrelValues) {
            for (USHORT u : {0x44,0x5a}) {
                if (!(barrelValues & (u==0x44 ? 1u : 2u)))continue;
                auto value=field(13,u);
                if (value.present && pressed.barrelValue(u,value.v,value.lo,value.hi,value.absolute))
                    valid=true;
            }
        }
        if (!valid)
            return false;
        pressed.apply(e, fixSecondaryTip);
        return true;
    }
    bool direct(Event &e, bool fixSecondaryTip, bool tipUsage) {
        auto x = field(1, 48), y = field(1, 49);
        if (!x.present || !x.absolute || !y.present || !y.absolute)
            return false;
        e.pen = true;
        e.x = x.fraction();
        e.y = y.fraction();
        auto battery = field(13, 0x3b);
        if (battery.present && battery.fraction() >= 0)
            e.battery = int(battery.fraction() * 100 + .5);
        auto p = field(13, 48);
        if (p.present && p.lo >= 0)
            pressure(e, p.v, p.lo, p.hi, true);
        const bool switchesValid=switches(e, fixSecondaryTip);
        if(switchesValid&&e.eraser&&e.contact&&!e.side&&!e.side2&&e.pressure>0){
            bool valid=false;
            auto active=usages(13,valid);
            if(valid && std::find(active.begin(),active.end(),0x3c)!=active.end() &&
               std::find(active.begin(),active.end(),0x45)!=active.end() &&
               std::find(active.begin(),active.end(),0x42)==active.end())e.eraseModeOnly=false;
        }
        if(!switchesValid && e.pressure<0)return false;
        // Preserve a reported lift even when a residual pressure value
        // follows. Infer contact only if no contact switch was readable.
        if(!tipUsage||!switchesValid)e.contact|=e.pressure>0;
        auto tilt = [this](USHORT u) {
            LONG deg = 0;
            if (HidP_GetScaledUsageValue(HidP_Input, 13, 0, u, &deg, pp, data, length) == HIDP_STATUS_SUCCESS &&
                deg >= -90 && deg <= 90)
                return int(deg);
            return INT_MIN;
        };
        e.tiltX = tilt(61);
        e.tiltY = tilt(62);
        e.signalName = L"Digitizer HID";
        return true;
    }
    void generic(State &s, List &out) {
        bool valid = false;
        auto buttons = usages(9, valid);
        if (valid) {
            uint64_t mask = 0;
            for (auto u : buttons)
                if (u && u <= 64)
                    mask |= uint64_t(1) << (u - 1);
            s.buttons(out, mask, L"HID usage", false);
        }
        for (auto u : {55, 56}) {
            Field d = field(1, u);
            if (d.present && !d.absolute && d.v >= -4096 && d.v <= 4096)
                State::wheel(out, d.v, 1, u == 55 ? L"HID Dial" : L"HID Wheel", false);
        }
    }
};
#include "pad_win.inc"
// Legacy Neo has a TourBox-labelled HID device and a separate silicon
// bridge. A lone CP210x port is NEVER treated as a controller.
struct Neo {
    Text device, port;
    HANDLE handle = INVALID_HANDLE_VALUE;
    HWND owner = nullptr;
    UINT_PTR clock = 0;
    State state;

    static DEVINST parentOf(Text key) {
        DEVINST node = 0, parent = 0;
        if (CM_Locate_DevNodeW(&node, key.data(), CM_LOCATE_DEVNODE_NORMAL) != CR_SUCCESS)
            return 0;
        return CM_Get_Parent(&parent, node, 0) == CR_SUCCESS ? parent : 0;
    }
    void detect(Devices &devices) {
        Text next, com;
        for (auto &item : devices) {
            auto &d = item.second;
            if (d.vidpid != L"0483:5710" || cap(d.name).find(L"TOURBOX") == Text::npos)
                continue;
            auto parent = parentOf(d.key);
            if (!parent)
                continue;
            vector<Text> siblings;
            for (const auto &other : devices)
                if (other.second.vidpid == L"10C4:EA60" && parentOf(other.first) == parent)
                    siblings.push_back(other.first);
            if (siblings.size() != 1)
                continue;
            DEVINST serial = 0;
            if (CM_Locate_DevNodeW(&serial, siblings[0].data(), CM_LOCATE_DEVNODE_NORMAL) != CR_SUCCESS)
                continue;
            const auto title = cap(attribute(serial, DEVPKEY_Device_FriendlyName));
            auto start = title.rfind(L"(COM");
            if (start == Text::npos || title.back() != L')')
                continue;
            auto digits = title.substr(start + 4, title.size() - start - 5);
            if (digits.empty() || digits.size() > 4 || digits.find_first_not_of(L"0123456789") != Text::npos)
                continue;
            if (!next.empty()) {
                next.clear();
                com.clear();
                break;
            }
            next = d.key;
            com = L"\\\\.\\COM" + digits;
        }
        if (next != device || com != port)
            close();
        device = next;
        port = com;
        if (!device.empty()) {
            auto &d = devices.at(device);
            d.name = L"TourBox Neo";
            d.controls = d.candidate = d.direct = true;
        }
    }
    void close() {
        if (clock)
            KillTimer(owner, clock);
        clock = 0;
        if (handle != INVALID_HANDLE_VALUE)
            CloseHandle(handle);
        handle = INVALID_HANDLE_VALUE;
        state = State();
    }
    void open(HWND window, const Text &chosen, bool optedIn) {
        if (!window || !optedIn || port.empty() || chosen != device || GetForegroundWindow() != window) {
            close();
            return;
        }
        if (handle != INVALID_HANDLE_VALUE && owner == window)
            return;
        close();
        owner = window;
        handle =
            CreateFileW(port.c_str(), GENERIC_READ, 0, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
        if (handle == INVALID_HANDLE_VALUE)
            return;
        COMMTIMEOUTS timeout{};
        timeout.ReadIntervalTimeout = MAXDWORD;
        DCB config{};
        config.DCBlength = sizeof config;
        if (!GetCommState(handle, &config)) {
            close();
            return;
        }
        config.BaudRate = CBR_115200;
        config.ByteSize = 8;
        config.Parity = NOPARITY;
        config.StopBits = ONESTOPBIT;
        config.fOutX = config.fInX = config.fParity = FALSE;
        config.fBinary = TRUE;
        if (!SetCommState(handle, &config) || !SetCommTimeouts(handle, &timeout)) {
            close();
            return;
        }
        clock = SetTimer(owner, reinterpret_cast<UINT_PTR>(this), 16, nullptr);
        if (!clock)
            close();
    }
    void tick(List &out, MSG &msg) {
        if (handle == INVALID_HANDLE_VALUE || msg.wParam != clock || msg.hwnd != owner)
            return;
        BYTE b[128];
        DWORD n = 0;
        if (!ReadFile(handle, b, sizeof(b), &n, nullptr)) {
            close();
            return;
        }
        for (DWORD i = 0; i < n; i++)
            packet::neo(state, out, b[i]);
        for(auto &e : out) e.time=msg.time;
    }
    ~Neo() { close(); }
};
} // namespace win
using namespace win;
struct Engine::Impl {
    HWND hwnd = nullptr;
    Text current;
    PadMonitor pad;
    Neo neo;
    Devices devices;
    Endpoints hid;
    Pointers pointers;
    bool request = false, direct = false;
    set<std::pair<USHORT, USHORT>> registrations;
    void clear() {
        pad.clear();
        for (auto &it : hid)
            it.second.states.clear();
    }
    void subscribe() {
        neo.open(hwnd, current, request);
        auto device = devices.find(current);
        direct = request || (device != devices.end() && !device->second.ink);
        set<std::pair<USHORT, USHORT>> wanted;
        if (hwnd && device != devices.end()) {
            for (auto &item : hid) {
                auto &a = item.second;
                if (a.key == current && a.page && a.usage)
                    wanted.emplace(a.page, a.usage);
            }
            pad.subscribe(current, wanted);
        }
        for (auto i = registrations.begin(); i != registrations.end();) {
            if (wanted.count(*i)) {
                ++i;
                continue;
            }
            RAWINPUTDEVICE r{i->first, i->second, RIDEV_REMOVE, nullptr};
            RegisterRawInputDevices(&r, 1, sizeof(r));
            i = registrations.erase(i);
        }
        for (auto &item : wanted)
            if (!registrations.count(item)) {
                RAWINPUTDEVICE r{item.first, item.second, RIDEV_DEVNOTIFY, hwnd};
                if (RegisterRawInputDevices(&r, 1, sizeof(r)))
                    registrations.insert(item);
            }
    }
    void pointer(List &out, const MSG &msg) {
        UINT id = GET_POINTERID_WPARAM(msg.wParam);
        POINTER_INFO pi{};
        if (!GetPointerInfo(id, &pi))
            return;
        auto it = pointers.find(pi.sourceDevice);
        if (it == pointers.end() || it->second.key != current)
            return;
        Pen &p = it->second;
        Event e;
        e.time = pi.dwTime;
        e.pointerId = int(id);
        e.screenX = pi.ptPixelLocation.x;
        e.screenY = pi.ptPixelLocation.y;
        e.cancelled = pi.pointerFlags & POINTER_FLAG_CANCELED;
        e.contact = !e.cancelled && msg.message != WM_POINTERUP && (pi.pointerFlags & POINTER_FLAG_INCONTACT);
        if (pi.pointerType == PT_TOUCH) {
            e.touch = true;
            out.push_back(e);
            return;
        }
        if (pi.pointerType != PT_PEN || direct)
            return;
        e.pen = true;
        if (e.cancelled) {
            out.push_back(e);
            return;
        }
        POINTER_PEN_INFO data{};
        if (!GetPointerPenInfo(id, &data))
            return;
        auto decode=[&](const POINTER_PEN_INFO &sample,const LONG *rawValues,bool latest){
            auto &meta=sample.pointerInfo;
            Event q;
            q.pen=true;q.pointerId=int(id);q.time=meta.dwTime;
            q.screenX=meta.ptPixelLocation.x;q.screenY=meta.ptPixelLocation.y;
            q.cancelled=bool(meta.pointerFlags & POINTER_FLAG_CANCELED);
            q.contact=!q.cancelled && (!latest || msg.message!=WM_POINTERUP) &&
                (meta.pointerFlags & POINTER_FLAG_INCONTACT);
            q.genericBarrel=q.side=bool(sample.penFlags&PEN_FLAG_BARREL);
            q.eraser=q.eraseModeOnly=bool(sample.penFlags&(PEN_FLAG_INVERTED|PEN_FLAG_ERASER));
            if(latest)p.readSwitches(id,q);
            // An inverted tool *and* a simultaneous erase contact with
            // pressure are stronger than an erase-mode shortcut alone.
            if((sample.penFlags&PEN_FLAG_INVERTED)&&(sample.penFlags&PEN_FLAG_ERASER)&&
               !q.side&&!q.side2&&q.contact&&(sample.penMask&PEN_MASK_PRESSURE)&&sample.pressure>0)
                q.eraseModeOnly=false;
            if(sample.penMask&PEN_MASK_TILT_X)q.tiltX=sample.tiltX;
            if(sample.penMask&PEN_MASK_TILT_Y)q.tiltY=sample.tiltY;
            if(rawValues){
                auto x=p.fraction(p.x,rawValues), y=p.fraction(p.y,rawValues);
                auto level=p.fraction(p.battery,rawValues);
                if(level>=0)q.battery=int(level*100+.5);
                if(x>=0 && y>=0){q.x=x;q.y=y;}
                if(p.p>=0){
                    auto &axis=p.axes[p.p];
                    if(axis.logicalMin>=0)pressure(q,rawValues[p.p],axis.logicalMin,axis.logicalMax,true);
                }
            }
            if(q.pressure<0 && (sample.penMask&PEN_MASK_PRESSURE))
                pressure(q,int(sample.pressure),0,1024,false);
            q.signalName=q.raw?L"Pointer HID":L"Windows Ink";
            return q;
        };
        LONG latest[4]={};
        const UINT axes=UINT(p.axes.size());
        const bool haveRaw=axes && axes<=4 && GetRawPointerDeviceData(id,1,axes,p.axes.data(),latest);
        auto currentSample=decode(data,haveRaw?latest:nullptr,true);
        // Reconstruct only a real coalesced pointer update. Proximity,
        // cancellation and button-only packets are not synthetic ink.
        if(msg.message==WM_POINTERUPDATE && pi.historyCount>1 && pi.historyCount<=256 &&
           e.contact && !e.cancelled){
            UINT32 count=pi.historyCount;
            vector<POINTER_PEN_INFO> history(count);
            if(GetPointerPenInfoHistory(id,&count,history.data()) && count==history.size() &&
               history.front().pointerInfo.dwTime==pi.dwTime &&
               history.front().pointerInfo.frameId==pi.frameId) {
                vector<LONG> values(haveRaw?count*axes:0);
                bool valid=!haveRaw ||
                    (GetRawPointerDeviceData(id,count,axes,p.axes.data(),values.data()) &&
                     std::equal(latest,latest+axes,values.begin()));
                List batch; batch.reserve(count);batch.push_back(currentSample);
                for(UINT i=0;valid && i<count;++i){
                    const auto &meta=history[i].pointerInfo;
                    valid=meta.sourceDevice==pi.sourceDevice && meta.pointerId==id &&
                          meta.pointerType==PT_PEN && (meta.pointerFlags & POINTER_FLAG_INCONTACT) &&
                          !(meta.pointerFlags & POINTER_FLAG_CANCELED);
                    if(valid && i){
                        auto prior=decode(history[i],haveRaw?&values[i*axes]:nullptr,false);
                        // Do not manufacture a tip from a coalesced barrel press.
                        // Its history lacks the properties needed to distinguish switches.
                        if(prior.genericBarrel||currentSample.side||currentSample.side2||currentSample.side3){
                            valid=false;
                            break;
                        }
                        prior.side=prior.side2=prior.side3=false;
                        // Never splice a normalized fallback into a native batch.
                        valid=prior.raw==currentSample.raw && prior.maximum==currentSample.maximum &&
                              prior.minimum==currentSample.minimum;
                        if(valid)batch.push_back(prior);
                    }
                }
                if(valid && replayHistory(out,batch))return;
            }
        }
        out.push_back(currentSample);
    }
    void raw(List &out, const MSG &msg) {
        auto h = reinterpret_cast<HRAWINPUT>(msg.lParam);
        RAWINPUTHEADER header{};
        UINT cb = sizeof(header);
        if (GetRawInputData(h, RID_HEADER, &header, &cb, sizeof(header)) != sizeof(header))
            return;
        if (header.dwType != RIM_TYPEHID) {
            if (pad.active)
                pad.raw(out, msg, current, hwnd, header);
            return;
        }
        if (header.dwSize < sizeof(RAWINPUTHEADER) + 8 ||
            header.dwSize > 1024 * 1024)
            return;
        auto it = hid.find(header.hDevice);
        if (it == hid.end() || it->second.key != current)
            return;
        auto &ep = it->second;
        auto &dev = devices.at(current);
        cb = header.dwSize;
        vector<BYTE> bytes(cb);
        if (GetRawInputData(h, RID_INPUT, bytes.data(), &cb, sizeof(header)) != header.dwSize)
            return;
        auto &pkt = reinterpret_cast<RAWINPUT *>(bytes.data())->data.hid;
        auto size = pkt.dwSizeHid;
        if (!size || size > 65535 || pkt.dwCount > 4096 ||
            pkt.dwCount > (bytes.data() + bytes.size() - pkt.bRawData) / size)
            return;
        const auto tag = fwMark(dev);
        for (DWORD j = 0; j < pkt.dwCount; j++) {
            BYTE *b = pkt.bRawData + size * j;
            auto &s = ep.states[b[0]];
            if (pad.active && ep.id == dev.vidpid && !ep.panel && !ep.profile &&
                sensor::pad::bostoPanel(s,out,ep.id,ep.page,ep.usage,b,size))
                continue;
            if(ep.cintiqControls && b[0]==0x11){
                if(pad.active && ep.id==dev.vidpid && int(size)==ep.length){
                    USAGE keys[8]={};ULONG count=8;
                    if(HidP_GetUsages(HidP_Input,0xff0d,0,keys,&count,ep.descriptor(),
                       reinterpret_cast<PCHAR>(b),size)==HIDP_STATUS_SUCCESS)
                        wacom_panel::descriptorInput(s,out,ep.id,ep.length,b[0],keys,count);
                }
                continue;
            }
            if(ep.id==dev.vidpid && int(size)==ep.length &&
               sensor::huion_extra::decode(s,out,ep.id,tag,b,int(size)))continue;
            if(ep.id==dev.vidpid && sensor::wacom_panel::decode(s,out,ep.id,b,int(size)))continue;
            if (packet::remote(s, out, dev.vidpid, tag, b, int(size)))
                continue;
            if (pad.active && ep.id==dev.vidpid && ep.panelFormats.count(b[0]) &&
                    sensor::pad::physicalMarker(ep.id,b,int(size))) {
                sensor::pad::arrayPanel(s,out,ep.id,tag,ep.length,ep.panelFormats,b,int(size),
                    [&](const sensor::pad::PanelArray& v,Byte* values){
                        return HidP_GetUsageValueArray(HidP_Input,USHORT(v.page),USHORT(v.link),USHORT(v.usage),
                            reinterpret_cast<PCHAR>(values),USHORT(v.count),ep.descriptor(),
                            reinterpret_cast<PCHAR>(b),size)==HIDP_STATUS_SUCCESS;
                    });
                continue;
            }
            if (ep.panel && packet::panel(s, out, *ep.panel, b, int(size)))
                continue;
            if (pad.active && ep.id==dev.vidpid && !ep.panel && !ep.profile &&
                sensor::pad::livePanel(s,out,ep.id,tag,ep.length,b,int(size)))
                continue;
            if (pad.active && !ep.panel &&
                sensor::pad::auxiliary(s, out, ep.id, ep.profile, b, int(size), tag))
                continue;
            Report r{ep.descriptor(), reinterpret_cast<PCHAR>(b), size};
            if (ep.profile && packet::vendor(s, out, *ep.profile, b, int(size), !ep.digitizer, !direct))
                continue;
            if (ep.digitizer) {
                const bool fixSecondaryTip = ep.barrelFixReports.count(b[0]) != 0;
                auto barrel=ep.barrelValues.find(b[0]);
                if (barrel!=ep.barrelValues.end())r.barrelValues=barrel->second;
                Event e;
                if (direct && r.direct(e, fixSecondaryTip, ep.tipReports.count(b[0])!=0)) {
                    packet::mergeVK(e,ep.profile,b,int(size));
                    s.pen(out, e);
                    continue;
                }
                if (r.switches(e, fixSecondaryTip)) {
                    packet::mergeVK(e,ep.profile,b,int(size));
                    e.signalName = L"Digitizer HID";
                    s.pen(out, e, true);
                    continue;
                }
                if (ep.profile && packet::vendor(s, out, *ep.profile, b, int(size), true, !direct))
                    continue;
            }
            if (!ep.digitizer) {
                r.generic(s, out);
                if (pad.active && ep.id == dev.vidpid &&
                    sensor::pad::eligible(dev,ep.bostoCollection()))
                    padGeneric(pad.labels, uintptr_t(header.hDevice), out, r, ep);
            }
        }
        for (auto &e : out) {
            e.time = msg.time;
            if(e.mapped) {
                if(!e.reportLength)e.reportLength=int(size);
                e.reportId=ep.id;
                if(e.reportTag.empty())e.reportTag=tag;
                if (ep.id!=dev.vidpid) e.mapped=false;
            }
        }
    }
};

Engine::Engine() : p(new Impl) {
}
Engine::~Engine() {
    p->hwnd = nullptr;
    p->subscribe();
}
void Engine::attach(void *hwnd) {
    if (hwnd == p->hwnd)
        return;
    p->hwnd = nullptr;
    p->subscribe();
    p->hwnd = static_cast<HWND>(hwnd);
    p->subscribe();
}
vector<Device> Engine::scan(Diagnostics *stats) {
    Devices next;
    Endpoints raw;
    Pointers pens;
    Snapshot snapshot;
    usbInventory(next, snapshot);
    collectHid(next, raw, snapshot);
    collectPointers(next, pens, snapshot, raw);
    set<Text> bostoCollections;
    for (auto &entry : raw)
        if (entry.second.bostoCollection()) bostoCollections.insert(entry.second.key);
    p->pad.scan(next, snapshot, bostoCollections);
    if (stats)
        *stats = snapshot.stats;
    p->neo.detect(next);
    vector<Device> result;
    for (auto &it : next) {
        auto &d = it.second;
        // A matched report signature is more specific than the VID:PID fallback.
        if (d.profileName.empty()) packet::noteBosto(d);
        Text model = d.profileName.empty() ? label(d.vidpid) : Text();
        auto tag = fwMark(d);
        if (tag == L"T21H")
            model = L"Huion Keydial Mini K20";
        if (cap(d.firmware).find(L"TURING_T253") == 0)
            model = L"DigiDraw KeyDial K30";
        if (!model.empty() && cap(d.name).find(cap(model)) == Text::npos)
            d.name = model + (d.name.empty() ? Text() : L" · " + d.name);
        result.push_back(d);
    }
    p->devices.swap(next);
    p->hid.swap(raw);
    p->pointers.swap(pens);
    if (!p->devices.count(p->current)) {
        p->pad.active = false;
        p->current.clear();
    }
    p->subscribe();
    return result;
}
void Engine::monitorPad(bool active) {
    if (active == p->pad.active)
        return;
    p->pad.active = active;
    // Do not reset the ongoing digitizer stream when entering a panel.
    p->pad.clear();
    for(auto &it:p->hid)if(!it.second.digitizer)it.second.states.clear();
    p->subscribe();
}
void Engine::select(const std::wstring &key, bool direct) {
    if (key != p->current)
        p->pad.active = false;
    if (key != p->current || direct != p->request)
        p->clear();
    p->current = p->devices.count(key) ? key : Text();
    p->request = direct;
    p->subscribe();
}
vector<Event> Engine::events(void *nativeMsg) {
    List out;
    if (!nativeMsg || !p->hwnd || p->current.empty())
        return out;
    auto &msg = *static_cast<MSG *>(nativeMsg);
    if (!p->neo.device.empty() && p->request && p->current == p->neo.device) {
        if (msg.message == WM_ACTIVATEAPP || msg.message == WM_SETFOCUS)
            p->neo.open(p->hwnd, p->current, msg.message == WM_SETFOCUS || msg.wParam != 0);
        if (msg.message == WM_TIMER) {
            if (GetForegroundWindow() == p->hwnd)
                p->neo.tick(out, msg);
            return out;
        }
    }
    if (msg.message == WM_KILLFOCUS || msg.message == WM_CANCELMODE ||
        (msg.message == WM_ACTIVATEAPP && !msg.wParam)) {
        p->clear();
        return out;
    }
    if (msg.message != WM_POINTERUP && msg.message != WM_POINTERDOWN && msg.message != WM_POINTERUPDATE &&
        msg.message != WM_INPUT)
        return out;
    if (GetForegroundWindow() != p->hwnd)
        return out;
    if (msg.message == WM_INPUT) {
        if (GET_RAWINPUT_CODE_WPARAM(msg.wParam) == RIM_INPUT)
            p->raw(out, msg);
    } else
        p->pointer(out, msg);
    return out;
}
} // namespace sensor
