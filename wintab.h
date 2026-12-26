#pragma once
#include "sensor.h"
#include <cstring>
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

// Optional, manually selected WinTab report source. The caller must close it
// whenever the physical tablet selection or inventory changes. No background
// polling, configuration dialogs, global defaults, on-disk settings or writes.
namespace sensor {
namespace wt_detail {
// PK_BUTTONS reports logical bit numbers, which a driver may reorder.
// With a cursor map, enumerate the physical buttons except the pressure
// switch. An aliased or disabled bit cannot identify a distinct switch.
struct ButtonMap {
    uint8_t count = 0, pressureButton = 0, logical[32]{};
    uint32_t sides(uint32_t bits) const {
        if (!count || count > 32 || pressureButton >= count)
            return bits & 6u; // Legacy WinTab convention. Do not invent a third button.
        uint32_t result = 0;
        unsigned side = 0;
        for (unsigned i = 0; i < count && side < 3; ++i) {
            if (i == pressureButton)
                continue;
            ++side;
            if (logical[i] >= 32 || (side == 3 && count != 4) || !(bits & (1u << logical[i])))
                continue;
            bool unique = true;
            for (unsigned j = 0; j < count; ++j)
                if (i != j && logical[j] == logical[i])
                    unique = false;
            if (unique)
                result |= 1u << side;
        }
        return result;
    }
};

inline bool sample(Event &e, int x, int y, int width, int height, int lo, int hi, uint32_t value, uint32_t status,
                   uint32_t buttons, uint32_t time, const ButtonMap &mapping = {}) {
    if (width <= 0 || height <= 0 || lo < 0 || hi <= lo || x < 0 || x > width || y < 0 || y > height ||
        value < uint32_t(lo) || value > uint32_t(hi))
        return false;
    e.pen = true;
    e.raw = true;
    e.signalName = L"WinTab";
    e.value = int(value);
    e.minimum = lo;
    e.maximum = hi;
    e.pressure = double(int(value) - lo) / (hi - lo);
    e.x = double(x) / width;
    e.y = 1. - double(y) / height;   // Digitizing context, positive output extent, origin at lower left
    e.eraser = e.eraseModeOnly = bool(status & 0x10u); // TPS_INVERT alone cannot identify a physical tail
    const uint32_t sideBits = mapping.sides(buttons);
    e.side = bool(sideBits & 2u);
    e.side2 = bool(sideBits & 4u);
    e.side3 = bool(sideBits & 8u);
    e.contact = e.value > lo;
    e.time = time;
    return true;
}
} // namespace wt_detail

class WinTab {
    DisplayMap mapped;
#ifdef _WIN32
    // WinTab 1.1 Unicode ABI. Selected packet field order follows pktdef.h.
    struct Axis {
        LONG lo, hi;
        UINT units;
        DWORD resolution;
    };
    struct Context {
        wchar_t name[40];
        UINT options, status, locks, base, device, rate;
        DWORD fields, relative, movement, down, up;
        LONG inOrigin[3], inExtent[3], outOrigin[3], outExtent[3];
        DWORD sensitivity[3];
        BOOL systemMode;
        int systemXY[2], systemExtent[2];
        DWORD systemSensitivity[2];
    };
    struct Frame {
        UINT status;
        DWORD time, buttons;
        LONG x, y;
        UINT pressure;
    };
    struct CursorFrame {
        UINT status;
        DWORD time;
        UINT cursor;
        DWORD buttons;
        LONG x, y;
        UINT pressure;
    };
    static_assert(sizeof(Axis) == 16 && sizeof(Context) == 212 && sizeof(Frame) == 24 &&
                  sizeof(CursorFrame) == 28, "WinTab ABI");
    using Info = UINT(WINAPI *)(UINT, UINT, LPVOID);
    using Open = HANDLE(WINAPI *)(HWND, Context *, BOOL);
    using Get = BOOL(WINAPI *)(HANDLE, Context *);
    using Close = BOOL(WINAPI *)(HANDLE);
    using Read = BOOL(WINAPI *)(HANDLE, UINT, LPVOID);
    HMODULE module = nullptr;
    HWND owner = nullptr;
    HANDLE context = nullptr;
    Close shut = nullptr;
    Read packet = nullptr;
    Info info = nullptr;
    bool cursorFrames = false;
    UINT lastCursor = UINT_MAX;
    wt_detail::ButtonMap buttons;
    Axis force{};
    int width = 0, height = 0;
    static constexpr UINT message = 0x7cd0;
    static constexpr DWORD bits = 0x0002u | 0x0004u | 0x0040u | 0x0080u | 0x0100u | 0x0400u;
    static constexpr DWORD cursorBit = 0x0020u;
    template <class F> F lookup(const char *name) const {
        FARPROC fn = GetProcAddress(module, name);
        static_assert(sizeof(F) == sizeof(fn), "Function pointer size");
        F result = nullptr;
        std::memcpy(&result, &fn, sizeof(fn));
        return result;
    }
    template <class T> static bool query(Info info, UINT category, UINT item, T &dst) {
        return info(category, item, nullptr) == sizeof(T) && info(category, item, &dst) == sizeof(T);
    }
    void cursorButtons(UINT cursor) {
        if (cursor == lastCursor)
            return;
        lastCursor = cursor;
        buttons = {};
        wt_detail::ButtonMap reported;
        // WTI_CURSORS + pkCursor, CSR_BUTTONS, CSR_NPBUTTON, CSR_BUTTONMAP.
        if (cursor < 100 && query(info, 200 + cursor, 4, reported.count) &&
            query(info, 200 + cursor, 9, reported.pressureButton) &&
            query(info, 200 + cursor, 7, reported.logical))
            buttons = reported;
    }
    static bool dimension(const Axis &a, int &dst) {
        int64_t span = int64_t(a.hi) - a.lo;
        if (span <= 0 || span > INT_MAX)
            return false;
        dst = int(span);
        return true;
    }
    bool start() {
        wchar_t system[MAX_PATH + 1] = {};
        auto length = GetSystemDirectoryW(system, MAX_PATH);
        if (!length || length >= MAX_PATH)
            return false;
        auto path = std::wstring(system) + L"\\Wintab32.dll";
        DWORD attr = GetFileAttributesW(path.c_str());
        if (attr == INVALID_FILE_ATTRIBUTES || (attr & (FILE_ATTRIBUTE_DIRECTORY | FILE_ATTRIBUTE_REPARSE_POINT)))
            return false;
        module = LoadLibraryExW(path.c_str(), nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32);
        if (!module)
            return false;
        wchar_t actual[MAX_PATH + 1] = {};
        if (!GetModuleFileNameW(module, actual, MAX_PATH) || lstrcmpiW(actual, path.c_str()))
            return false;
        info = lookup<Info>("WTInfoW");
        auto create = lookup<Open>("WTOpenW");
        auto inspect = lookup<Get>("WTGetW");
        shut = lookup<Close>("WTClose");
        packet = lookup<Read>("WTPacket");
        if (!info || !create || !shut || !packet || !inspect)
            return false;
        UINT count = 0;
        Context options{};
        // IFC_NDEVICES may include multiple virtual endpoints. Fail closed in
        // this case because the coordinates could belong to another tablet.
        if (!query(info, 1, 4, count) || count != 1 || !query(info, 3, 0, options) || options.device != 0)
            return false;
        Axis x{}, y{};
        UINT capabilities = 0;
        if (!query(info, 100, 6, capabilities) || (capabilities & bits) != bits || !query(info, 100, 12, x) ||
            !query(info, 100, 13, y) || !query(info, 100, 15, force) || !dimension(x, width) ||
            !dimension(y, height) || force.lo < 0 || force.hi <= force.lo)
            return false;
        // WTI_DEFSYSCTX gives the driver's system cursor mapping. Keep
        // the digitizing context for native pressure and physical coverage.
        // Only use an absolute, full-input mapping for the same device.
        Context sys{};
        if(query(info,4,0,sys) && sys.device==options.device && !sys.systemMode &&
           sys.inOrigin[0]==x.lo && sys.inOrigin[1]==y.lo &&
           sys.inExtent[0]==width && sys.inExtent[1]==height)
            mapped.offer(sys.systemXY[0],sys.systemXY[1],sys.systemExtent[0],sys.systemExtent[1]);
        lstrcpynW(options.name, L"PenLab 1.3.0 Beta", 40);
        options.options |= 4u; // CXO_MESSAGES
        options.base = message;
        options.relative = 0;
        options.fields = options.movement = bits | (capabilities & cursorBit);
        options.down = options.up = 0xffffffffu;
        options.inOrigin[0] = x.lo;
        options.inOrigin[1] = y.lo;
        options.outOrigin[0] = options.outOrigin[1] = 0;
        options.inExtent[0] = options.outExtent[0] = width;
        options.inExtent[1] = options.outExtent[1] = height;
        context = create(owner, &options, TRUE);
        if (!context && (capabilities & cursorBit)) {
            options.fields = options.movement = bits;
            context = create(owner, &options, TRUE);
        }
        if (!context)
            return false;
        Context active{};
        if (!inspect(context, &active))
            return false;
        cursorFrames = active.fields == (bits | cursorBit);
        return active.device == 0 && (active.fields == bits || cursorFrames) &&
               !(active.relative & active.fields) && active.base == message && (active.options & 4u) &&
               active.outOrigin[0] == 0 && active.outOrigin[1] == 0 && active.outExtent[0] == width &&
               active.outExtent[1] == height;
    }
#endif
  public:
    WinTab() = default;
    WinTab(const WinTab &) = delete;
    WinTab &operator=(const WinTab &) = delete;
    ~WinTab() { close(); }
    bool open(void *hwnd) {
        close();
#ifdef _WIN32
        owner = static_cast<HWND>(hwnd);
        if (owner && IsWindow(owner) && start())
            return true;
        close();
#else
        (void)hwnd;
#endif
        return false;
    }
    DisplayMap displayMap()const{return mapped;}
    void close() {
        mapped={};
#ifdef _WIN32
        auto prior = context;
        context = nullptr;
        owner = nullptr;
        if (prior && shut)
            shut(prior);
        if (module)
            FreeLibrary(module);
        module = nullptr;
        packet = nullptr;
        info = nullptr;
        cursorFrames = false;
        lastCursor = UINT_MAX;
        buttons = {};
        shut = nullptr;
#endif
    }
    std::vector<Event> events(void *nativeMsg) {
#ifdef _WIN32
        if (!nativeMsg || !owner || !context || !packet)
            return {};
        const auto &msg = *static_cast<MSG *>(nativeMsg);
        if (msg.hwnd != owner || GetForegroundWindow() != owner)
            return {};
        if (msg.message == message + 5 && reinterpret_cast<HANDLE>(msg.wParam) == context &&
            LOWORD(msg.lParam) == 0) {
            lastCursor = UINT_MAX;
            buttons = {};
            Event cancel;
            cancel.pen = true;
            cancel.cancelled = true;
            cancel.signalName = L"WinTab";
            cancel.time = msg.time;
            return {cancel};
        }
        if (msg.message != message || reinterpret_cast<HANDLE>(msg.lParam) != context)
            return {};
        // Leave room for the full set of standard fields if a legacy driver
        // unexpectedly changes its context while processing an event.
        alignas(16) unsigned char buffer[256] = {};
        if (!packet(context, UINT(msg.wParam), buffer))
            return {};
        Frame f{};
        if (cursorFrames) {
            CursorFrame c{};
            std::memcpy(&c, buffer, sizeof(c));
            cursorButtons(c.cursor);
            f = {c.status, c.time, c.buttons, c.x, c.y, c.pressure};
        } else {
            std::memcpy(&f, buffer, sizeof(f));
        }
        Event e;
        if (wt_detail::sample(e, f.x, f.y, width, height, force.lo, force.hi, f.pressure, f.status, f.buttons,
                              f.time, buttons))
            return {e};
#else
        (void)nativeMsg;
#endif
        return {};
    }
};
} // namespace sensor
