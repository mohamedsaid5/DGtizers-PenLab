#pragma once
#include "sensor.h"
#include <algorithm>
#include <cmath>
#include <limits>
#include <string_view>

namespace sensor::packet {
using Text = std::wstring;
using View = std::wstring_view;
using List = std::vector<Event>;
using Byte = unsigned char;

enum class Proto { XP, XP16, XPShift, XPOld, Hu, HuTilt, Giano, OldHu, VK, VKTilt, VKShort, Wac, WacOffset };
struct Profile {
    const wchar_t *id;
    int length;
    const wchar_t *tag;
    const wchar_t *name;
    Proto proto;
    int mx, my, mp, buttons;
};
inline constexpr Profile profiles[] = {
#include "sensor_profiles.inc"
};

struct Controls {
    const wchar_t *id;
    int size;
    const wchar_t *firmware;
    int keys, dials, index;
};
inline constexpr Controls controls[] = {
#include "sensor_controls.inc"
};
inline const Controls *controlLayout(View id, int size, View tag) {
    for (auto &c : controls)
        if (id == c.id && size == c.size && tag == c.firmware)
            return &c;
    return nullptr;
}

inline const Profile *identify(View id, int size, View fw) {
    const Profile *found = nullptr;
    for (auto &r : profiles) {
        if (id != r.id || r.length != size || fw != r.tag)
            continue;
        if (found)
            return nullptr; // shared hardware signature with conflicting specifications
        found = &r;
    }
    return found;
}

// Keep descriptor, firmware profile and pointer ranges independent. A profile
// identifies a report layout. It does not imply that a driver exposes all bits.
inline void noteProfile(Device &d, const Profile &p) {
    d.profileName = p.name;
    d.profilePressureMax = p.mp;
    if (d.name.find(p.name) == Text::npos)
        d.name = d.profileName + (d.name.empty() ? Text() : L" · " + d.name);
}

inline int i8(Byte b) {
    return b > 127 ? int(b) - 256 : b;
}
inline int word(const Byte *b) {
    return int(b[0]) + int(b[1]) * 256;
}
inline int trio(const Byte *b) {
    return word(b) + int(b[2]) * 65536;
}

inline bool plausible(int value, int lo, int hi) {
    return lo < hi && value >= lo && value <= hi;
}
inline double ratio(int value, int lo, int hi) {
    return plausible(value, lo, hi) ? (double(value) - lo) / (double(hi) - lo) : -1.;
}
inline void pressure(Event &e, int value, int lo, int hi, bool raw) {
    if (!plausible(value, lo, hi))
        return;
    e.raw = raw;
    e.value = value;
    e.minimum = lo;
    e.maximum = hi;
    e.pressure = ratio(value, lo, hi);
}

// State is local to one physical interface and report ID. It is discarded at a
// change of selection, loss of focus, or device removal.
struct State {
    uint64_t held = 0;
    int previous = INT_MIN;
    int remoteSerial = -1;
    bool lastPen = false;
    Event last;
    void buttons(List &out, uint64_t mask, const wchar_t *label, bool recognized = true) {
        uint64_t different = held ^ mask;
        for (int bit = 0; different; ++bit, different >>= 1)
            if (different & 1) {
                Event e;
                e.mapped = recognized;
                e.key = bit + 1;
                e.pressed = bool(mask & (uint64_t(1) << bit));
                e.signalName = Text(label) + L" " + std::to_wstring(e.key);
                out.push_back(e);
            }
        held = mask;
    }
    static void wheel(List &out, int delta, int axis, const wchar_t *label, bool recognized = true) {
        if (!delta)
            return;
        Event e;
        e.mapped = recognized;
        e.delta = delta;
        e.dial = axis;
        e.signalName = label;
        out.push_back(e);
    }
    static void dialBits(List &out, int bits, const wchar_t *label, bool recognized = true, int axes = 2) {
        if (axes >= 1 && (bits == 1 || bits == 2))
            wheel(out, bits == 1 ? 1 : -1, 1, label, recognized);
        if (axes >= 2 && (bits == 16 || bits == 32))
            wheel(out, bits == 16 ? 1 : -1, 2, label, recognized);
    }
    void leave(List &out) {
        if (!lastPen)
            return;
        Event e = last;
        e.contact = e.side = e.side2 = e.eraser = e.raw = false;
        e.pressure = -1;
        e.minimum = 0;
        e.value = e.maximum = -1;
        out.push_back(e);
        lastPen = false;
    }
    void pen(List &out, const Event &e) {
        last = e;
        lastPen = true;
        out.push_back(e);
    }
};

// Legacy one-byte TourBox reports. The device has three dials and eleven
// separately mapped buttons. Dial pushes are reported without a location.
inline void neo(State &state, List &out, Byte code) {
    static constexpr Byte keyCodes[] = {0x01, 0x02, 0x22, 0x23, 0x2a, 0x10, 0x12, 0x13, 0x11, 0x00, 0x03};
    for (unsigned i = 0; i < sizeof(keyCodes); i++) {
        if ((code & 127) != keyCodes[i])
            continue;
        uint64_t bit = uint64_t(1) << i;
        state.buttons(out, (code & 128) ? state.held & ~bit : state.held | bit, L"TourBox");
        return;
    }
    switch (code) {
    case 0x09:
    case 0x49:
        State::wheel(out, code == 0x49 ? 1 : -1, 1, L"Scroll");
        break;
    case 0x04:
    case 0x44:
        State::wheel(out, code == 0x44 ? 1 : -1, 2, L"Knob");
        break;
    case 0x0f:
    case 0x4f:
        State::wheel(out, code == 0x0f ? 1 : -1, 3, L"Dial");
        break;
    case 0x37:
    case 0x38: {
        Event e;
        e.signalName = L"TourBox · Dial press";
        out.push_back(e);
        break;
    }
    }
}

inline bool remote(State &s, List &out, View id, View firmware, const Byte *b, int n) {
    if (n >= 13 && id == L"056A:0331" && b[0] == 17) {
        // One receiver may serve several remotes. Do not mix reports from a second unit.
        if (s.remoteSerial < 0)
            s.remoteSerial = trio(b + 3);
        if (s.remoteSerial != trio(b + 3))
            return true;
        s.buttons(out, trio(b + 9) & 0x3ffff, L"ExpressKey");
        const int a = b[12] & 127;
        if (!(b[12] & 128) || a < 1 || a > 72) {
            s.previous = INT_MIN;
            return true;
        }
        if (s.previous != INT_MIN) {
            int change = (a - s.previous + 108) % 72 - 36;
            if (std::abs(change) < 36)
                State::wheel(out, change, 1, L"ExpressKey ring");
        }
        s.previous = a;
        return true;
    }
    if (n >= 8 && b[0] == 2 && b[1] == 0xf0 && (id == L"28BD:5202" || id == L"28BD:5203" || id == L"28BD:0202")) {
        bool quick = id != L"28BD:0202";
        if (b[7])
            State::dialBits(out, b[7], quick ? L"Quick Keys" : L"ACK05", true, 1);
        else
            s.buttons(out, word(b + 2) & (quick ? 0x3ff : 0x7ff), quick ? L"Quick Keys" : L"ACK05");
        return true;
    }
    if (n >= 7 && (id == L"256C:0069" || id == L"256C:8251") && firmware == L"T21H") {
        if (b[1] == 0xe0) {
            s.buttons(out, trio(b + 4) & 0x7ffff, L"K20");
            return true;
        }
        if (b[1] == 0xf1) {
            State::dialBits(out, b[5], L"K20", true, 1);
            return true;
        }
    }
    return false;
}

inline bool panel(State &s, List &out, const Controls &c, const Byte *b, int n) {
    if (n != c.size || n < 8)
        return false;
    if (View(c.id).substr(0, 4) == L"28BD") {
        if ((b[1] & 0xf0) != 0xf0)
            return false;
        State::dialBits(out, b[7], L"Panel", true, c.dials);
        s.buttons(out, trio(b + 2) & ((1u << c.keys) - 1), L"Panel", c.index != 86);
        return true;
    }
    if (b[1] == 0xe0) {
        s.buttons(out, trio(b + 4) & ((1u << c.keys) - 1), L"Huion");
        return true;
    }
    if (b[1] == 0xf1 && c.dials) {
        State::dialBits(out, b[5], L"Huion", true, c.dials);
        return true;
    }
    return false;
}

// Passive parsing only. A matching interface length alone is insufficient. The
// caller must supply a unique profile including VID:PID and firmware when required.
inline bool vendor(State &s, List &out, const Profile &p, const Byte *b, int n, bool allowPen) {
    if (n != p.length || n < 8)
        return false;
    using P = Proto;
    const P mode = p.proto;
    if (mode == P::Wac || mode == P::WacOffset) {
        if (mode == P::WacOffset) {
            ++b;
            --n;
        }
        if (n < 13)
            return false;
        if (b[0] == 0x11) {
            if (p.buttons > 0)
                s.buttons(out, b[1] & ((1u << std::min(p.buttons, 8)) - 1), L"Wacom");
            return true;
        }
        if (!allowPen || (b[0] != 0x10 && b[0] != 0x1e))
            return false;
        int shift = b[0] == 0x1e ? 1 : 0;
        int x = trio(b + 2 + shift), y = trio(b + 5 + shift), v = word(b + 8 + shift);
        if (!plausible(x, 0, p.mx) || !plausible(y, 0, p.my) || !plausible(v, 0, p.mp))
            return false;
        if (!(b[1] & 32)) {
            s.leave(out);
            return true;
        }
        Event e;
        int flags = b[1 + shift];
        e.pen = true;
        e.contact = v > 0;
        e.side = flags & 2;
        e.side2 = flags & 4;
        e.eraser = flags & 16;
        e.x = ratio(x, 0, p.mx);
        e.y = ratio(y, 0, p.my);
        pressure(e, v, 0, p.mp, true);
        if (std::abs(i8(b[10 + shift])) <= 90 && std::abs(i8(b[11 + shift])) <= 90) {
            e.tiltX = i8(b[10 + shift]);
            e.tiltY = i8(b[11 + shift]);
        }
        e.signalName = L"Wacom Digitizer";
        s.pen(out, e);
        return true;
    }
    const bool xp = mode == P::XP || mode == P::XPShift || mode == P::XP16 || mode == P::XPOld;
    const bool vk = mode == P::VK || mode == P::VKTilt || mode == P::VKShort;
    auto keys = [&](int mask, const wchar_t *label) {
        if (p.buttons <= 0)
            return;
        s.buttons(out, mask & ((1u << std::min(p.buttons, 20)) - 1u), label);
    };
    if (xp && b[1] != 0xc0 && mode != P::XP16 &&
        ((mode == P::XPOld && (b[1] & 0x20)) || (mode != P::XPOld && (b[1] & 0xf0) == 0xf0))) {
        keys(trio(b + (mode == P::XPOld ? 4 : 2)), L"XP / UGEE");
        if (mode != P::XPOld)
            State::dialBits(out, b[7], L"XP / UGEE dial");
        return true;
    }
    if (vk) {
        if (b[1] == 0x43)
            return true; // touchpad report
        if (b[1] == 0x42 && b[2] == 1) {
            keys(b[3] & 1 ? word(b + 4) : 0, L"VEIKK");
            return true;
        }
        if (b[1] != 0x41)
            return false;
    }
    if (!xp && !vk) {
        if (b[1] == 0xe0) {
            keys(trio(b + 4), L"Huion");
            return true;
        }
        if (b[1] == 0xf1) {
            State::dialBits(out, b[5], L"Huion dial", false);
            return true;
        }
        if (b[1] == 0xe3 || b[1] == 0xf0)
            return true; // modes or touch strips, not buttons
    }
    if (!allowPen)
        return false;
    int f = vk ? b[2] : b[1];
    if (f == 0xc0 || f == 0) {
        s.leave(out);
        return true;
    }
    if ((f & 0xf0) != 0xa0 && (f & 0xf0) != 0x80 && mode != P::OldHu)
        return false;
    int x = 0, y = 0, pressureRaw = 0, tilt = -1;
    if (vk) {
        if (mode == P::VKShort) {
            if (n < 9)
                return false;
            x = word(b + 3);
            y = word(b + 5);
            pressureRaw = word(b + 7);
        } else {
            if (n < 11)
                return false;
            x = trio(b + 3);
            y = trio(b + 6);
            pressureRaw = word(b + 9);
            if (mode == P::VKTilt)
                tilt = 11;
        }
    } else {
        x = word(b + 2);
        y = word(b + 4);
        pressureRaw = word(b + 6);
        if (xp) {
            if (n >= 12) {
                x += b[10] * 65536;
                y += b[11] * 65536;
            }
            if (mode == P::XPShift)
                pressureRaw -= 8192;
            if (mode == P::XP16) {
                if (n < 14 || (f & 0xf0) != 0xa0)
                    return false;
                pressureRaw = (pressureRaw & 0xbfff) | ((b[13] & 1) << 13);
            }
            tilt = 8;
        } else {
            if (mode == P::Giano && n > 8)
                x += (b[8] & 1) << 16;
            if (mode == P::HuTilt || mode == P::Giano)
                tilt = 10;
        }
    }
    if (!plausible(x, 0, p.mx) || !plausible(y, 0, p.my) || !plausible(pressureRaw, 0, p.mp))
        return false;
    Event e;
    e.pen = true;
    e.x = ratio(x, 0, p.mx);
    e.y = ratio(y, 0, p.my);
    pressure(e, pressureRaw, 0, p.mp, true);
    e.contact = pressureRaw > 0;
    e.side = bool(f & 2);
    e.side2 = bool(f & 4);
    e.eraser = xp && bool(f & 8);
    if (tilt >= 0 && tilt + 1 < n && std::abs(i8(b[tilt])) <= 90 && std::abs(i8(b[tilt + 1])) <= 90) {
        e.tiltX = i8(b[tilt]);
        e.tiltY = i8(b[tilt + 1]);
    }
    e.signalName = L"USB · " + Text(p.name);
    s.pen(out, e);
    return true;
}
} // namespace sensor::packet
