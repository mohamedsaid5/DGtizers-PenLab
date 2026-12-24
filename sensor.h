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
    std::vector<Event> events(void *nativeMsg);
};
} // namespace sensor
