#pragma once

#include <climits>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

namespace sensor {
// Counts apply to filtered input endpoints, not the number of physical tablets.
// Excluded interfaces are never returned as Device objects.
struct Diagnostics {
    int unbound = 0, offline = 0, software = 0;
};

// The private key groups physical collections. Serial is always unverified.
// Absolute physical pixels from the selected unit's own display mapping.
// Never sample the mouse or use another device as a proxy for a pen.
struct DisplayMap {
    int left=0,top=0,width=0,height=0;
    bool conflict=false;
    bool valid()const {return !conflict && width>1 && height>1 && width<=131072 && height<=131072;}
    void offer(int x,int y,int w,int h){
        if(conflict)return;
        if(valid()&&(x!=left||y!=top||w!=width||h!=height)){conflict=true;return;}
        left=x;top=y;width=w;height=h;
    }
};
struct Device {
    std::wstring key, name, vidpid, serial, driver;
    bool pen = false, touch = false, hid = false, usb = false, controls = false;
    int pressureMax = -1; // HID descriptor only. Unknown if no HID pressure axis is exposed.
    bool candidate = false; // Relevant for the tablet picker. Other devices are inventory only.
    bool ink = false;       // Windows pointer pen
    bool direct = false;    // Direct pen reporting offered
    std::wstring hardware, firmware;
    // Do not substitute a Windows pointer range for the physical tablet's specifications.
    int profilePressureMax = -1, pointerPressureMax = -1;
    std::wstring profileName, hidSerial, usbSerial;
    DisplayMap display;
    bool h420Descriptor = false; // Exact indexed product string #6, not a name match.
    std::wstring driverVersion,driverDate,driverProvider,driverService;
    bool driverProblem = false; // PnP reports an unconfigured USB root device or a failed driver install.
};

struct Event {
    bool pen = false, touch = false, contact = false, eraser = false, side = false, side2 = false, raw = false;
    double x = -1, y = -1, pressure = -1;      // Independently optional. Normalized to [0,1].
    int screenX = INT_MIN, screenY = INT_MIN;  // Windows physical pixel coordinates, if present
    int value = -1, minimum = 0, maximum = -1; // Native range. Never expanded from normalized data.
    int tiltX = INT_MIN, tiltY = INT_MIN;      // Degrees or INT_MIN when unavailable
    int battery = -1;
    int pointerId = 0, key = 0, dial = 0, delta = 0; // key and dial are one-based
    bool pressed = false;
    std::wstring signalName;
    uint32_t time = 0;
    bool mapped = false; // A recognized vendor format produced this control index.
    bool cancelled = false;
    int reportLength = 0; // actual report, not an estimate from the catalog
    std::wstring reportId, reportTag; // selected endpoint VID:PID and firmware discriminator
    // A supplemental switch snapshot has no coordinates or contact sample.
    // Erase mode can come from a mapped barrel button as well as a tail.
    bool penButtonsOnly = false, eraseModeOnly = false, side3 = false;
    bool genericBarrel=false; // Ink can collapse several switches into one flag.
};

// All calls on the GUI thread. Scan on plug/unplug or request. Never run it on a pen event.
// Pass the untouched MSG to events before Qt handles it. Process the returned list in order.
// Do not consume WM_INPUT. Keep the default processing (including DefWindowProc) intact.
class Engine {
    struct Impl;
    std::unique_ptr<Impl> p;

  public:
    Engine();
    ~Engine();
    void attach(void *hwnd);
    std::vector<Device> scan(Diagnostics *stats = nullptr);
    void select(const std::wstring &key, bool direct = false);
    void monitorPad(bool active);
    std::vector<Event> events(void *nativeMsg);
};
} // namespace sensor
