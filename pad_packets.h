#pragma once
#include "sensor_packets.h"
#include "huion_extra.h"
#include "wacom_panel.h"
#include "presence.h"
#include <set>
#include <array>
#include <map>

namespace sensor::pad {
using packet::Byte;
using packet::List;
using packet::Profile;
using packet::State;
using packet::View;

// A product name alone cannot turn a keyboard into a drawing device. Require a
// known tablet family, a live physical parent and a pen, dedicated remote
// or a separately verified hardware control collection under that parent.
inline bool eligible(const Device &d, bool bostoCollection = false) {
    const auto id = View(d.vidpid), vid = id.substr(0,4);
    bool dedicated = id == L"28BD:0202" || id == L"28BD:5202" || id == L"28BD:5203" ||
                     id == L"056A:0331" || id == L"256C:0069" || id == L"256C:8251";
    bool family = vid == L"28BD" || vid == L"256C" || vid == L"2FEB" || vid == L"056A" ||
                  vid == L"5543" || vid == L"0531" || id == L"0ED1:7821";
    const bool panel = bostoCollection && d.usb && d.hid && d.controls && id == L"0ED1:7821" &&
                       presence::starts(d.key, L"USB\\VID_0ED1&PID_7821\\");
    return d.candidate && !d.driverProblem && family && (d.pen || dedicated || panel) &&
           ((d.usb && presence::usbDevice(d.key)) || presence::bluetooth(d.key));
}

// Ephemeral equality labels, scoped to the selected tablet's foreground
// check. Never export payloads, key codes, typed text or shortcut commands.
// An S number distinguishes signals only. It cannot establish a location.
struct Signals {
    std::vector<uint64_t> signatures;
    static uint64_t mix(uint64_t value, uint64_t next) {
        return value ^ (next + 0x9e3779b97f4a7c15ULL + (value << 6) + (value >> 2));
    }
    template<class Set>
    unsigned label(uintptr_t endpoint, unsigned channel, const Set &parts) {
        uint64_t signature = mix(endpoint,channel);
        for (auto part : parts)
            signature = mix(signature,part);
        auto at = std::find(signatures.begin(),signatures.end(),signature);
        if (at != signatures.end()) return unsigned(at-signatures.begin()) + 1;
        if (signatures.size() >= 64) return 0;
        signatures.push_back(signature);
        return unsigned(signatures.size());
    }
};
inline void pulse(List &out, const wchar_t *kind, bool down, unsigned number) {
    Event e;
    e.pressed = down;
    e.signalName = std::wstring(kind);
    if (number) e.signalName += L" S" + std::to_wstring(number);
    e.signalName += down ? L" ↓" : L" ↑";
    out.push_back(e);
}

struct Chord {
    std::set<unsigned> held;
    unsigned lastLabel = 0;
    bool multi = false;
    void change(List &out, unsigned token, bool down, Signals &labels, uintptr_t endpoint) {
        if (!token) return;
        if (down) {
            if (held.size() >= 32 || !held.insert(token).second)
                return; // suppress repeated make events
            multi = held.size() > 1;
            lastLabel = labels.label(endpoint,0,held);
            pulse(out, multi ? L"Tablet combo" : L"Tablet shortcut", true, lastLabel);
        } else if (held.erase(token) && held.empty()) {
            pulse(out, multi ? L"Tablet combo" : L"Tablet shortcut", false, lastLabel);
            multi = false;
            lastLabel = 0;
        }
    }
};

// Each HID usage report is a complete snapshot. A change from A directly
// to B is valid even when a driver never sends an intermediate empty report.
inline void usageState(State &s, List &out, unsigned label, bool on, const wchar_t *name) {
    if (s.held && (!on || s.previous != int(label))) {
        pulse(out, name, false, unsigned(s.previous));
        s.held = 0;
    }
    if (on && !s.held) {
        pulse(out, name, true, label);
        s.held = 1;
        s.previous = int(label);
    }
}

inline void wheel(List &out, int delta, bool horizontal) {
    // Preserve the direction of sub-detent wheels too. The value describes an
    // OS scroll event, never an inferred dial angle or physical control index.
    if (delta)
        State::wheel(out, delta > 0 ? 1 : -1, horizontal ? 2 : 1,
                     horizontal ? L"Tablet pan" : L"Tablet wheel", false);
}

// BYX / BOSTO vendor collection documented in DIGImend #518. The same
// packet can originate from mirrored controls, with opposite physical scroll
// directions. Report logical transitions only, never a guessed key or dial.
inline bool bostoPanel(State &s, List &out, View id, unsigned page, unsigned usage,
                       const Byte *b, unsigned size) {
    if (id != L"0ED1:7821" || page != 0xff00 || usage != 1 ||
        !b || size != 8 || b[0] != 4 || b[3] > 1 || b[5] || b[6] || b[7])
        return false;
    const unsigned scroll = packet::word(b+1);
    if (scroll && scroll != 0x0010 && scroll != 0x0100)
        return false;
    const unsigned mask = unsigned(b[4]) | (unsigned(b[3]) << 8);
    const auto at = out.size();
    s.buttons(out,mask,L"BOSTO · signal",false);
    for (size_t i=at;i<out.size();++i) {
        out[i].key = 0;
        out[i].signalName += out[i].pressed ? L" ↓" : L" ↑";
    }
    if (scroll) {
        Event e;
        e.signalName = scroll == 0x0010 ? L"BOSTO · scroll A" : L"BOSTO · scroll B";
        out.push_back(e);
    }
    return true;
}

// A composite collection may have a separate, longer report. Windows gives
// HIDP_CAPS the *maximum* size of the collection. Never shorten a packet on
// that basis alone. Require one unambiguous byte-array descriptor for this
// report ID, the same tablet and the exact registered control format.
inline bool candidateReport(View id,View tag,unsigned report,int length) {
    const View family=id.substr(0,4);
    if (sensor::huion_extra::layout(id,length,tag))
        return report==(length==8?7u:8u);
    if (family==L"28BD" || family==L"256C") {
        if (report!=(family==L"28BD"?2u:8u)) return false;
        auto *c=packet::controlLayout(id,length,tag);
        return c && c->keys>0 && c->keys<=24 && c->index!=86;
    }
    if (family==L"056A") {
        auto *c=packet::controlLayout(id,length,tag);
        auto *p=packet::identify(id,length,tag);
        return report==0x11 && c && p && p->proto==packet::Proto::Wac && p->buttons==4;
    }
    if (id==L"2FEB:0005" || id==L"2FEB:0008" || id==L"2FEB:0009") {
        auto *p=packet::identify(id,length,tag);
        return report==2 && p && length==13 && (p->proto==packet::Proto::VK || p->proto==packet::Proto::VKTilt);
    }
    return false;
}
struct PanelArray {
    unsigned page, usage, link, count;
};
// Query only at enumeration. The template lets portable tests exercise the
// very same descriptor validation as the Windows adapter.
template<class ValueCaps,class ButtonCaps>
inline std::map<int,PanelArray> panelArrays(View id,View tag,int maximum,
        const std::vector<ValueCaps>& values,const std::vector<ButtonCaps>& buttons) {
    std::map<int,PanelArray> result;
    std::set<int> used;
    for (const auto &button:buttons) used.insert(button.ReportID);
    for (const auto &v:values) {
        const int report=v.ReportID;
        if(!used.insert(report).second){result.erase(report);continue;}
        if(!report || v.UsagePage<0xff00 || v.IsRange || v.IsAlias || !v.NotRange.Usage ||
           v.BitSize!=8 || v.ReportCount<7 || v.ReportCount>511 ||
           v.LogicalMin!=0 || v.LogicalMax!=255 || v.ReportCount+1>=maximum ||
           !candidateReport(id,tag,report,v.ReportCount+1))continue;
        result.emplace(report,PanelArray{v.UsagePage,v.NotRange.Usage,v.LinkCollection,unsigned(v.ReportCount)});
    }
    return result;
}

// Retry a descriptor-less endpoint only for complete, model-specific physical
// reports. Keep keyboard, consumer and pen reports on their original paths.
inline bool livePanel(State &s, List &out, View id, View tag, int declared,
                      const Byte *b, int n) {
    if (declared!=0 || !b || n<8 || !candidateReport(id,tag,b[0],n))return false;
    if(sensor::huion_extra::layout(id,n,tag))
        return sensor::huion_extra::decode(s,out,id,tag,b,n);
    auto *c=packet::controlLayout(id,n,tag);
    const auto family=id.substr(0,4);
    if(family==L"056A" || family==L"2FEB"){
        auto *profile=packet::identify(id,n,tag);
        if(!profile || profile->buttons<1 || profile->buttons>16)return false;
        if(family==L"056A"){
            if((b[1]>>profile->buttons)!=0)return false;
        }else{
            if(b[1]!=0x42 || b[2]!=1 || b[3]>1 ||
               (packet::word(b+4)>>profile->buttons)!=0)return false;
        }
        return packet::vendor(s,out,*profile,b,n,false);
    }
    const bool xp=family==L"28BD";
    if(!c)return false;
    if(!xp && ((b[1]==0xe3 && (c->index==32||c->index==44)) ||
               (b[1]==0xf0 && packet::gianoPanel(c->index))))
        return packet::panel(s,out,*c,b,n);
    if(xp ? b[1]!=0xf0 : (b[1]!=0xe0 && b[1]!=0xf1))return false;
    if ((xp || b[1]==0xe0) && (packet::trio(b+(xp?2:4)) >> c->keys)) return false;
    return packet::panel(s,out,*c,b,n);
}

// Preserve unrelated pen reports which share a report ID. A failed
// extraction of a control packet must not fall through and get reinterpreted
// as a different (longer) model's key bitmap.
inline bool physicalMarker(View id,const Byte *b,int n) {
    if(!b || n<2)return false;
    const auto family=id.substr(0,4);
    if(family==L"28BD")return b[0]==2 && (b[1]&0xf0)==0xf0;
    if(family==L"256C")return (b[0]==8 || (b[0]==7 && id==L"256C:006E" && b[1]==0xe0)) && (b[1]==0xe0 || b[1]==0xf1 || b[1]==0xe3 || b[1]==0xf0);
    if(family==L"2FEB")return b[0]==2 && b[1]==0x42;
    return family==L"056A" && b[0]==0x11;
}

template<class Extract>
inline bool arrayPanel(State &s,List &out,View id,View tag,int maximum,
                       const std::map<int,PanelArray>& formats,const Byte *b,int n,Extract extract) {
    if(!b || n<8 || formats.empty())return false;
    auto it=formats.find(b[0]);
    if(it==formats.end())return false;
    const auto &v=it->second;
    const int length=int(v.count)+1;
    if(length<8 || length>512 || length>=maximum || (n!=length && n!=maximum))return false;
    if(n==maximum){
        // A nonempty trailer, a shifted field or a failed HID extraction is
        // not padding. Do not reuse the collection maximum as a model clue.
        std::array<Byte,512> values{};
        if(!std::all_of(b+length,b+n,[](Byte x){return x==0;}) ||
           !extract(v,values.data()) || !std::equal(b+1,b+length,values.begin()))return false;
    }
    const auto start=out.size();
    if(!livePanel(s,out,id,tag,0,b,length))return false;
    for(size_t i=start;i<out.size();++i)
        if(out[i].mapped)out[i].reportLength=length; // descriptor-proven length for this ID
    return true;
}

// Called after the exact remote and panel decoders, before the pen parser.
// A matching family/marker without matching metadata is signal-only evidence.
// Report references and expected directions are documented in PAD.md.
inline bool auxiliary(State &s, List &out, View id, const Profile *profile,
                      const Byte *b, int n, View tag) {
    if (!b || n < 7)
        return false;
    const bool gs1333 = id == L"256C:2008", gs1563 = id == L"256C:2009";
    const bool kamvas = gs1333 || gs1563;
    const bool matched = packet::pw600l(id, tag);
    auto kamvasKey = [&] {
        // A repeated held button or an ambiguous rollover is not another
        // confirmed press. Wait for the all-up packet before the next key.
        unsigned mask = b[4];
        if ((mask && s.held) || (mask & (mask - 1)) || (gs1333 && mask > 64))
            return;
        s.buttons(out, mask, L"Kamvas", matched);
    };
    if (kamvas && n == 7 && b[0] == 9 && !b[2] && !b[3]) {
        if (b[1] == 0xe0 && !b[5] && !b[6]) {
            kamvasKey();
            return true;
        }
        if (b[1] == 0xf0 && !b[4]) {
            for (int j = 5; j <= 6; ++j)
                if (b[j] && b[j] != 1 && b[j] != 255)
                    return true;
            for (int j = 5; j <= 6; ++j)
                State::wheel(out, packet::i8(b[j]), j-4, L"Kamvas", matched);
            return true;
        }
    }
    if (kamvas && n == 14 && b[0] == 8 && (b[1] >> 4) == 0xe) {
        kamvasKey();
        return true;
    }
    if (kamvas && n == 14 && b[0] == 8 && (b[1] >> 4) == 0xf) {
        // The wheel number is a separate field. Treating byte 5 as a bit mask
        // collapses both dials onto dial 1.
        if ((b[3] == 1 || b[3] == 2) && (b[5] == 1 || b[5] == 2))
            State::wheel(out, b[5] == 1 ? 1 : -1, b[3], L"Kamvas", matched);
        return true;
    }
    // VO1060 has a single relative wheel. Only the 13-byte VO1060
    // endpoint with its own profile qualifies. Do not mistake touchpad
    // packets, the center push or mouse wheel messages for a dial turn.
    if(id==L"2FEB:000B" && profile && id==View(profile->id) &&
       profile->length==13 && profile->proto==packet::Proto::VK && n==13 &&
       b[0]==2 && b[1]==0x42 && b[2]==3) {
        if(b[3]==1 && (b[4]==1 || b[4]==2) && !b[5])
            State::wheel(out,b[4]==2?1:-1,1,L"VO1060");
        return true;
    }
    if (profile)
        return false; // leave verified pen and key reports to the existing parser
    auto vid = id.substr(0,4);
    if (vid == L"256C" && b[0] == 8 && (n == 12 || n == 14) && b[1] == 0xe0) {
        s.buttons(out, packet::trio(b + 4), L"Huion", false);
        return true;
    }
    if (vid == L"256C" && b[0] == 8 && n == 12 && b[1] == 0xf1) {
        State::dialBits(out, b[5], L"Huion dial", false);
        return true;
    }
    if (vid == L"28BD" && b[0] == 2 && (n == 8 || n == 10 || n == 12 || n == 14) && b[1] == 0xf0) {
        if (id == L"28BD:097D") {
            // Artist 12 (3rd Gen) uses bits 2/3 for its second dial.
            if (b[7] == 4 || b[7] == 8)
                State::wheel(out, b[7] == 4 ? 1 : -1, 2, L"Artist", false);
            else
                State::dialBits(out, b[7], L"Artist", false, 1);
            s.buttons(out, b[2], L"Artist", false);
        } else {
            State::dialBits(out, b[7], L"XP / UGEE", false);
            s.buttons(out, packet::trio(b + 2), L"XP / UGEE", false);
        }
        return true;
    }
    if (vid == L"2FEB" && b[0] == 2 && (n == 9 || n == 13) && b[1] == 0x42 && b[2] == 1 && b[3] <= 1) {
        s.buttons(out, b[3] ? packet::word(b + 4) : 0, L"VEIKK", false);
        return true;
    }
    return false;
}
} // namespace sensor::pad
