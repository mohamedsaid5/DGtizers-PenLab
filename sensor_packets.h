#pragma once
#include "sensor.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <limits>
#include <string_view>

namespace sensor::packet {
using Text = std::wstring;
using View = std::wstring_view;
using List = std::vector<Event>;
using Byte = unsigned char;

// 0ED1:7821 occurs on multiple tablets. T0640 is a family token, while
// T0640K and T0640KD identify different control layouts. Use only explicit
// product strings, never a version number, serial, or count of HID collections.
inline Text bostoCode(const Device &d) {
    auto upper = [](Text s) {
        for (auto &ch : s)
            if (ch >= L'a' && ch <= L'z') ch = wchar_t(ch - L'a' + L'A');
        return s;
    };
    Text desc = upper(d.name + L"|" + d.hardware);
    if (upper(d.vidpid) != L"0ED1:7821" && desc.find(L"BOSTO") == Text::npos)
        return {};
    auto alnum = [](wchar_t c) {
        return (c >= L'A' && c <= L'Z') || (c >= L'0' && c <= L'9');
    };
    Text family, variant;
    for (size_t i = 0; i < desc.size();) {
        if (!alnum(desc[i])) { ++i; continue; }
        const auto start = i;
        while (i < desc.size() && alnum(desc[i])) ++i;
        auto token = View(desc).substr(start, i - start);
        if (token.substr(0, 5) == L"BOSTO") token.remove_prefix(5);
        if (token.empty() || token.front() != L'T') continue;
        token.remove_prefix(1);
        if (token.empty() && i+1 < desc.size() && (desc[i] == L'-'||desc[i]==L' '||desc[i]==L'_') &&
            desc[i+1] >= L'0' && desc[i+1] <= L'9') {
            const auto number = ++i;
            while (i < desc.size() && alnum(desc[i])) ++i;
            token = View(desc).substr(number, i-number);
        }
        if (!token.empty() && token.front() == L'0') token.remove_prefix(1);
        for (View digits : {L"430", L"640", L"1060"}) {
            if (token.substr(0,digits.size()) != digits) continue;
            auto suffix = token.substr(digits.size());
            // Accept a separated K/KD token, never infer K from a firmware number.
            if (suffix.empty() && i+1<desc.size() &&
                (desc[i]==L' '||desc[i]==L'-'||desc[i]==L'_') && desc[i+1]==L'K'){
                auto j=++i;
                while(i<desc.size()&&alnum(desc[i]))++i;
                suffix=View(desc).substr(j,i-j);
            }
            // A separated '-D' cannot be treated as confirmation of K.
            if (suffix == L"K" && i+1 < desc.size() && (desc[i] == L'-' || desc[i] == L' ' || desc[i]==L'_') &&
                desc[i+1] == L'D' && (i+2 == desc.size() || !alnum(desc[i+2]))) return L"?";
            if ((!family.empty() && family != digits) ||
                (!suffix.empty() && suffix != L"K" && suffix != L"KD") ||
                (!variant.empty() && !suffix.empty() && variant != suffix))
                return L"?";
            family = digits;
            if (!suffix.empty()) variant = suffix;
        }
    }
    return family.empty() ? Text() : L"T" + family + variant;
}
inline void noteBosto(Device &d) {
    auto code = bostoCode(d);
    if (code.empty() || code == L"?" || (d.name == L"BOSTO " + code && !d.hardware.empty())) return;
    // Keep the unabridged bus/HID product strings for Device status, including
    // any revision. The picker can now display one short, stable family name.
    if (!d.name.empty() && d.hardware.find(d.name) == Text::npos)
        d.hardware = d.hardware.empty() || d.name.find(d.hardware) != Text::npos
                     ? d.name : d.hardware + L" · " + d.name;
    d.name = L"BOSTO " + code;
}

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
    // GS1563. See the independent vendor report trace cited in SENSOR.md.
    {L"256C:2009", 14, L"M22D", L"Huion Kamvas 16 (Gen 3)", Proto::Giano, 69920,39340,16383,8},
};
inline bool pw600l(View id, View tag) {
    return (id == L"256C:2008" && tag == L"M22C") || (id == L"256C:2009" && tag == L"M22D");
}

struct Controls {
    const wchar_t *id;
    int size;
    const wchar_t *firmware;
    int keys, dials, index;
};
// The hardware ID resolves to one canonical model. Only accept these
// equivalent catalogue variants, which share the same physical panel,
// product image and ordered controls. Never infer this from key count.
struct PanelAlias { int actual, selected; };
inline constexpr PanelAlias panelAliases[] = {
    {42,120},{117,119},                         // PTH-660/860 Paper Edition, same wired tablet
    {8,34},{8,36},                              // Deco 01 V3
    {103,100},{103,101},{103,102},              // Deco LW
    {2,114},{2,115},                             // Deco 01 V2
    {24,33},{24,121},                           // CTL-4100WL
    {48,49},{48,116},                           // Xencelabs Medium
    {51,220},                                   // GS1563
    {93,91},{93,92},{93,94},{93,96},{93,97},{93,98},{93,99}, // Deco M / MW
    {104,105},{104,106},                        // Deco L
    {122,123},                                  // CTL-6100WL
    {129,127},{129,128},                        // UGEE S640
    {148,149},                                  // Huion HS64
    {167,69},{167,164},{167,165},{167,166},      // Artist 16 2nd
    {171,157},                                  // Artist 13.3 Pro
    {174,172},{174,173},{174,175},               // Artist 13 2nd
    {181,177},{181,178},{181,179},{181,180},     // Artist 12 2nd
    {186,183},{186,184},{186,185}                // Artist 10 2nd
};
inline constexpr bool samePanel(int actual,int selected) {
    for(const auto &alias:panelAliases)
        if(actual==alias.actual && selected==alias.selected) return true;
    return false;
}
// Keep the archived files intact. See HUION_PANEL.md for upstream evidence.
inline constexpr Controls legacyControls[] = {
#include "sensor_controls.inc"
};
inline constexpr auto controls=[]{
    std::array<Controls,std::size(legacyControls)> c{};
    for(size_t i=0;i<c.size();i++){
        c[i]=legacyControls[i];
        if(c[i].index==26||c[i].index==44)c[i].dials=1;
    }
    return c;
}();
inline constexpr Profile huionRevisions[] = {
    {L"256C:0060",12,L"T22B",L"Huion Q630M",Proto::Giano,53340,33340,8191,8},
    {L"256C:0066",12,L"T253",L"Huion H641P",Proto::HuTilt,32000,20000,8191,6},
    {L"256C:0067",12,L"T254",L"Huion H951P",Proto::HuTilt,44200,27600,8191,11},
    {L"256C:0068",12,L"T255",L"Huion H1061P",Proto::HuTilt,53340,33340,8191,11},
    {L"256C:006D",12,L"T197",L"Huion KD200",Proto::Giano,45720,28575,8191,6},
    {L"256C:0064",12,L"T197",L"Huion KD200",Proto::Giano,45720,28575,8191,6},
};
inline constexpr Controls huionPanels[]={
    {L"256C:0060",12,L"T216",8,2,147},
    {L"256C:0060",12,L"T22B",8,2,147},
    {L"256C:0066",12,L"T253",6,1,26},
    {L"256C:0067",12,L"T254",11,1,32},
    {L"256C:0068",12,L"T255",11,1,44},
    {L"256C:006D",12,L"T197",6,1,140},
    {L"256C:0064",12,L"T197",6,1,140},
    {L"256C:006D",12,L"T18D",8,1,146},
};
inline constexpr bool inspiroy2(int index){return index==26||index==32||index==44;}
inline constexpr bool gianoPanel(int index){return index==147||index==146||index==140;}
// Additional matches use the exact profile (including the report size and
// Huion firmware), the recovered model row and the same hard-key count.
// Keep the original generated table intact. No proximity or count-only match.
inline constexpr Controls additionalControls[] = {
    {L"28BD:0936",12,L"",8,0,93},
    {L"256C:006E",12,L"T153",12,0,134},
    // Only the discrete keys have a verified report. Keep strips unpositioned.
    {L"256C:006E",12,L"M174",14,0,225},
    {L"256C:006E",12,L"M184",20,0,198},
    {L"256C:0061",12,L"T209",6,0,144},
    {L"256C:0064",12,L"T211",8,0,142},
    {L"256C:0064",12,L"T212",8,0,141},
    {L"256C:0064",12,L"T217",4,0,30},
    {L"256C:006D",12,L"M19S",10,0,221},
    {L"256C:006D",12,L"M20Q",8,0,78},
    {L"256C:006D",12,L"M210",7,0,203},
    {L"256C:006D",12,L"M211",10,0,196},
    {L"256C:006D",12,L"T172",8,0,145},
    {L"256C:006D",12,L"T193",4,0,148},
    {L"256C:006E",12,L"T172",8,0,145},
    {L"256C:006E",12,L"T188",12,0,133},
    {L"056A:0374",192,L"",4,0,23},
    {L"056A:0374",193,L"",4,0,23},
    {L"056A:0375",192,L"",4,0,22},
    {L"056A:0376",64,L"",4,0,24},
    {L"056A:0376",192,L"",4,0,24},
    {L"056A:0376",193,L"",4,0,24},
    {L"056A:0377",193,L"",4,0,24},
    {L"056A:0377",361,L"",4,0,24},
    {L"056A:0378",192,L"",4,0,122},
    {L"056A:03C5",192,L"",4,0,24},
    {L"056A:03C5",193,L"",4,0,24},
    {L"056A:03C7",192,L"",4,0,122},
};
// OTD control-specific evidence. Do not infer pen coordinates from these
// contracts: e.g. the two 0947 pressure variants have different X/Y bounds.
inline constexpr Controls xpPanels[] = {
    {L"28BD:290B",12,L"",8,1,73},  // UGEE UE12 Plus. OTD #4690, UGEE E12PLUS table.
    {L"28BD:0948",12,L"",8,0,5},   // Deco mini7 V2
    {L"28BD:2904",12,L"",8,0,6},   // Deco 640
    {L"28BD:0947",12,L"",8,0,8},   // Deco 01 V3 (both revisions)
    {L"28BD:096F",14,L"",8,1,53},  // Artist 15.6 Pro V2
    {L"28BD:096E",14,L"",8,1,59},  // Artist 13.3 Pro V2
    {L"28BD:290C",12,L"",9,0,61},  // UE16. Wheel status not confirmed.
    {L"28BD:097E",14,L"",8,2,68},  // Artist 16 3rd
    {L"28BD:097D",14,L"",8,2,70},  // Artist 12 3rd
    {L"28BD:0935",12,L"",8,0,103}, // Deco LW. Deco L has 10-byte reports.
    {L"28BD:092C",12,L"",8,2,155}, // Innovator 16
    {L"28BD:090D",10,L"",8,1,168}, // Artist 15.6 Pro
    {L"28BD:092B",12,L"",8,1,171}, // Artist 13.3 Pro
    {L"5543:004A",8,L"",6,0,182}   // Artist 10S, UC-Logic V1
};
inline const Profile *identify(View id, int size, View fw);
inline const Controls *controlLayout(View id, int size, View tag) {
    for (auto &c : xpPanels)
        if (id == c.id && size == c.size && tag == c.firmware)
            return &c;
    for (auto &c : controls)
        if (id == c.id && size == c.size && tag == c.firmware)
            return &c;
    for(const auto &c:huionPanels)
        if(id==c.id && size==c.size && tag==c.firmware)return &c;
    for (auto &c : additionalControls)
        if (id == c.id && size == c.size && tag == c.firmware) {
            auto *p = identify(id,size,tag);
            return p && p->buttons == c.keys ? &c : nullptr;
        }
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
    for(const auto &r:huionRevisions)if(id==r.id && size==r.length && fw==r.tag){
        if(found)return nullptr;
        found=&r;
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

// Standard Digitizers page. Secondary Tip (0x43) normally has an entirely
// different meaning from Secondary Barrel (0x5A). Certain Huion variants
// mislabel the latter. Match the complete switch set of a single pen report
// and the hardware ID before interpreting that one usage differently.
struct PenSwitches {
    bool tip = false, barrel = false, secondaryTip = false, secondaryBarrel = false;
    bool invert = false, erase = false;
    void include(unsigned usage) {
        switch (usage) {
        case 0x42: tip = true; break;
        case 0x44: barrel = true; break;
        case 0x43: secondaryTip = true; break;
        case 0x5a: secondaryBarrel = true; break;
        case 0x3c: invert = true; break;
        case 0x45: erase = true; break;
        }
    }
    bool mislabelledBarrel(View id, View tag) const {
        return (id == L"256C:2012" || id == L"256C:8251" || pw600l(id, tag)) && tip && barrel &&
               secondaryTip && invert && erase && !secondaryBarrel;
    }
    // A driver can expose a barrel switch as an absolute 0/1 value
    // instead of a button usage. Never treat another value (notably
    // Secondary Tip or Eraser) as evidence for a second barrel switch.
    bool barrelValue(unsigned usage, int value, int low, int high, bool absolute) {
        if (!absolute || low != 0 || high != 1 || (value != 0 && value != 1) ||
            (usage != 0x44 && usage != 0x5a))
            return false;
        if (value) include(usage);
        return true;
    }
    void apply(Event &e, bool fixSecondaryTip) const {
        e.contact = tip || erase;
        e.side = barrel;
        e.side2 = secondaryBarrel || (fixSecondaryTip && secondaryTip);
        // The same Invert/Eraser flags can come from the opposite end or a
        // button configured to erase. Never infer the physical end from them.
        e.eraser = e.eraseModeOnly = invert || erase;
    }
};

// Supplement an Ink or WinTab position stream without copying the pressure,
// coordinates or tip contact a second time. Empty snapshots release held keys.
inline Event switchSnapshot(const Event &e) {
    Event buttons;
    buttons.pen = buttons.penButtonsOnly = true;
    buttons.side = e.side;
    buttons.side2 = e.side2;
    buttons.side3 = e.side3;
    buttons.eraser = e.eraser;
    buttons.eraseModeOnly = e.eraseModeOnly;
    buttons.signalName = e.signalName;
    buttons.time = e.time;
    return buttons;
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
        e.contact = e.side = e.side2 = e.side3 = e.eraser = e.eraseModeOnly = e.raw = false;
        e.pressure = -1;
        e.minimum = 0;
        e.value = e.maximum = -1;
        out.push_back(e);
        lastPen = false;
    }
    void pen(List &out, const Event &e, bool switchesOnly = false) {
        if (switchesOnly) {
            // Auto already receives position and pressure from Windows Ink.
            // Only emit changes, including the empty state on release.
            if ((!lastPen && !e.side && !e.side2 && !e.side3 && !e.eraser) ||
                (lastPen && last.side == e.side && last.side2 == e.side2 &&
                 last.side3 == e.side3 && last.eraser == e.eraser && last.eraseModeOnly == e.eraseModeOnly))
                return;
            auto buttons = switchSnapshot(e);
            lastPen = e.side || e.side2 || e.side3 || e.eraser;
            last = buttons;
            out.push_back(buttons);
            return;
        }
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
    if (!b || n != c.size || n < 8)
        return false;
    if (View(c.id) == L"5543:004A") {
        if (b[1]!=0xe0) return false;
        if (b[0]==8 && b[3]==1 && !(trio(b+4)>>6)) s.buttons(out,b[4],L"Artist 10S");
        return true; // never reinterpret a wheel or unknown subtype as keys
    }
    if(inspiroy2(c.index)||gianoPanel(c.index)){
        // Preserve the original physical ordering of the images. The
        // Inspiroy M/L group switches precede the eight ordinary switches.
        // Q630M function switches occupy positions seven and eight.
        if(b[0]!=8)return b[1]==0xe0 || b[1]==0xf1 || b[1]==0xe3 || b[1]==0xf0;
        if(b[1]==0xe0 || (b[1]==0xe3 && (c.index==32 || c.index==44))){
            unsigned mask=trio(b+4);
            if(!(mask>>c.keys))s.buttons(out,mask,L"Huion");
            return true;
        }
        if(b[1]==0xf1){
            const int dial=inspiroy2(c.index)?1:b[3];
            if(dial>=1 && dial<=c.dials && (b[5]==1 || b[5]==2))
                State::wheel(out,b[5]==1?1:-1,dial,L"Huion");
            return true;
        }
        if(b[1]==0xf0 && gianoPanel(c.index)){
            // Giano may carry both key bits and signed wheel increments.
            if((b[4]>>c.keys) || (b[6] && c.dials<2))return true;
            s.buttons(out,b[4],L"Huion");
            for(int i=1;i<=c.dials;i++)State::wheel(out,i8(b[4+i]),i,L"Huion");
            return true;
        }
        return false;
    }
    // Intuos reports require the offset-aware Wacom parser in vendor().
    if (View(c.id).substr(0,4) == L"056A")
        return false;
    if (View(c.id).substr(0, 4) == L"28BD") {
        if ((b[1] & 0xf0) != 0xf0)
            return false;
        // Ignore non-button traffic without synthesizing a release.
        if (b[1]==0xf2 || b[1]==0xf8) return true;
        if (controlLayout(c.id,c.size,c.firmware)==&c) {
            for (const auto &p : xpPanels) if (p.index==c.index) {
                if (b[0]!=2 || b[1]!=0xf0 || (trio(b+2)>>c.keys)) return true;
                if (c.dials) {
                    const bool gen2=c.index==68 || c.index==70;
                    const int mask=c.dials==1 ? 3 : gen2 ? 15 : 51;
                    if (b[7]&~mask) return true;
                    for (int axis=1;axis<=c.dials;++axis) {
                        int dir=(b[7]>>(axis==1?0:gen2?2:4))&3;
                        if (dir==1 || dir==2)
                            State::wheel(out,dir==1?1:-1,axis,L"XP / UGEE");
                    }
                } else if (b[7]) State::dialBits(out,b[7],L"XP / UGEE dial",false);
                s.buttons(out,trio(b+2),L"XP / UGEE");
                return true;
            }
        }
        // Several older XP layouts cover the keys only. Surface a wheel
        // on the known auxiliary report, but never guess its physical location.
        if (c.dials)
            State::dialBits(out, b[7], L"Panel", true, c.dials);
        else if (b[0] == 2)
            State::dialBits(out, b[7], L"XP / UGEE dial", false);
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
inline bool vendor(State &s, List &out, const Profile &p, const Byte *b, int n, bool allowPen,
                   bool switchesOnly = false) {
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
        s.pen(out, e, switchesOnly);
        return true;
    }
    const bool xp = mode == P::XP || mode == P::XPShift || mode == P::XP16 || mode == P::XPOld;
    const bool vk = mode == P::VK || mode == P::VKTilt || mode == P::VKShort;
    const bool kamvasGen3 = pw600l(p.id, p.tag);
    if (kamvasGen3 && (b[0] != 8 || n != 14))
        return false;
    auto keys = [&](int mask, const wchar_t *label) {
        if (p.buttons <= 0)
            return;
        s.buttons(out, mask & ((1u << std::min(p.buttons, 20)) - 1u), label);
    };
    if (xp && mode!=P::XPOld && (b[1]==0xf2 || b[1]==0xf8)) return true;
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
            if (View(p.id)==L"2FEB:0005" && (b[0]!=2 || b[3]>1 || (word(b+4)>>6))) return true;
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
    if (kamvasGen3 && (f & 0xf0) != 0x80)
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
                x += (kamvasGen3 ? b[8] : b[8] & 1) << 16;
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
    e.side3 = kamvasGen3 && bool(f & 8);
    e.eraser = xp && bool(f & 8);
    if (tilt >= 0 && tilt + 1 < n && std::abs(i8(b[tilt])) <= 90 && std::abs(i8(b[tilt + 1])) <= 90) {
        e.tiltX = i8(b[tilt]);
        e.tiltY = i8(b[tilt + 1]);
    }
    e.signalName = L"USB · " + Text(p.name);
    s.pen(out, e, switchesOnly);
    return true;
}
// A digitizer collection can expose positions but omit the second barrel
// usage. Reuse only validated VEIKK pen frames, keeping HID coordinates.
inline void mergeVK(Event &e,const Profile *p,const Byte *b,int n){
    if(!p || n<9 || n!=p->length || b[1]!=0x41 ||
       (p->proto!=Proto::VK && p->proto!=Proto::VKTilt && p->proto!=Proto::VKShort))return;
    State scratch;List decoded;
    if(!vendor(scratch,decoded,*p,b,n,true,false)||decoded.size()!=1||!decoded[0].pen)return;
    const auto &valid=decoded.front();
    if(valid.side2||valid.side){
        e.side=valid.side;e.side2=valid.side2;
        e.eraseModeOnly=e.eraser=false;
    }
}
} // namespace sensor::packet
