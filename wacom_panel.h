#pragma once
#include "sensor_packets.h"

// Wacom USB Intuos Pro, Cintiq Pro and Movink 13. See WACOM_PANEL.md for packet evidence and the
// distinct key order expected by the existing numbered photo overlays.
namespace sensor::wacom_panel {
using packet::Byte;
using packet::Controls;
using packet::View;
inline constexpr Controls layouts[] = {
    {L"056A:03F0",9,L"",2,0,76},   {L"056A:03F0",192,L"",2,0,76},
    {L"056A:03C0",9,L"",8,0,190},  {L"056A:03C0",192,L"",8,0,190},
    {L"056A:0357",44,L"",9,1,42},  {L"056A:0357",192,L"",9,1,42},
    {L"056A:0358",44,L"",9,1,117}, {L"056A:0358",192,L"",9,1,117},
    {L"056A:0358",193,L"",9,1,117},
    {L"056A:0392",44,L"",7,1,118}, {L"056A:0392",192,L"",7,1,118},
    {L"056A:0392",193,L"",7,1,118},{L"056A:03DC",192,L"",7,1,118},
    {L"056A:03F5",9,L"",5,1,38},   {L"056A:03F7",9,L"",10,2,40},
    {L"056A:03F9",9,L"",10,2,43},
    {L"056A:03F5",192,L"",5,1,38}, {L"056A:03F7",192,L"",10,2,40},
    {L"056A:03F9",192,L"",10,2,43}
};
inline constexpr const Controls *layout(View id,int length) {
    for(const auto &c:layouts)if(c.size==length && id==c.id)return &c;
    return nullptr;
}
inline constexpr bool generation3(int row){return row==38 || row==40 || row==43;}
inline constexpr int expressKeys(int row){return row==118 ? 6 : row==38 ? 4 : 8;}
inline constexpr int signedDial(Byte raw){return int(raw&63) - int(raw&64);}

// DTH167 has a published USB ID and named ExpressKey ordering, but do
// not assume a raw mask offset. Require the *connected* device's HID
// capabilities and consume the actual usages returned by Windows.
inline constexpr wchar_t descriptorTag[]=L"FF0D:11:0910-0917";
inline constexpr bool descriptorControls(View id,int length){
    return id==L"056A:03B2" && length>=2 && length<=4096;
}
template<class Cap>
inline bool descriptorMatch(View id,int length,const std::vector<Cap> &caps) {
    if(!descriptorControls(id,length) || caps.empty() || caps.size()>512)return false;
    unsigned mask=0;
    int link=-1;
    for(const auto &v:caps){
        if(v.ReportID!=0x11)continue;
        if(v.UsagePage!=0xff0d || v.IsAlias || !v.IsAbsolute ||
           (link>=0 && link!=v.LinkCollection))return false;
        link=v.LinkCollection;
        const unsigned first=v.IsRange?v.Range.UsageMin:v.NotRange.Usage;
        const unsigned last=v.IsRange?v.Range.UsageMax:v.NotRange.Usage;
        if(first<0x910 || first>last || last>0x917)return false;
        for(unsigned u=first;u<=last;++u){
            const unsigned bit=1u<<(u-0x910);
            if(mask&bit)return false;
            mask|=bit;
        }
    }
    return mask==255;
}
// Only called after descriptorMatch, the exact report-ID and handle
// checks, and a successful usage read. A failed read cannot fake a release.
inline bool descriptorButtons(packet::State &s,packet::List &out,View id,int n,unsigned mask){
    if(!descriptorControls(id,n) || mask>255)return false;
    auto start=out.size();
    s.buttons(out,mask,L"Cintiq Pro 16");
    for(;start<out.size();++start)out[start].reportTag=descriptorTag;
    return true;
}
inline bool descriptorInput(packet::State &s,packet::List &out,View id,int length,
                            int report,const unsigned short *usages,unsigned count) {
    if(report!=0x11 || !usages || count>8)return false;
    unsigned mask=0;
    for(unsigned i=0;i<count;++i){
        if(usages[i]<0x910 || usages[i]>0x917)return false;
        const unsigned bit=1u<<(usages[i]-0x910);
        if(mask&bit)return false;
        mask|=bit;
    }
    return descriptorButtons(s,out,id,length,mask);
}

// Returns true for a recognized control report, even on invalid field values.
// This prevents falling through to an older, less specific Wacom decoder.
// No commands, feature writes, shortcut inference or shared cross-device state.
inline bool decode(packet::State &s,packet::List &out,View id,const Byte *data,int n){
    const auto *c=layout(id,n);
    if(!c || !data)return false;
    const Byte *b=data+(n==193 ? 1 : 0);
    if(b[0]!=0x11)return false;
    if(c->index==76){
        // DTH-135 touch keys A/B have unambiguous locations. The physical
        // side button C can be left or right in firmware. Never light the
        // synthetic top-center coordinate in the legacy photo.
        if(b[1]&0xf8)return true;
        auto start=out.size();
        s.buttons(out,b[1],L"Movink");
        for(;start<out.size();++start){
            auto &e=out[start];
            if(e.key!=3)continue;
            e.key=0;e.mapped=false;
            e.signalName=e.pressed?L"Movink C ↓":L"Movink C ↑";
        }
        return true;
    }
    if(c->index==190){
        // DTH-271 report 17 has exactly eight switches followed by seven
        // constant bytes. The two rear banks occupy the low and high nibble.
        s.buttons(out,b[1],L"Cintiq Pro 27");
        return true;
    }
    const int side=expressKeys(c->index);
    const unsigned centers=unsigned(c->keys-side);
    if((b[1]>>side) || (b[3]>>centers)){
        s.previous=INT_MIN;
        return true;
    }
    const unsigned mask=unsigned(b[1])|(unsigned(b[3])<<side);
    s.buttons(out,mask,L"Intuos Pro");
    if(generation3(c->index)){
        for(int axis=1;axis<=c->dials;++axis){
            const auto delta=signedDial(b[3+axis]);
            if(delta>=-12 && delta<=12)
                packet::State::wheel(out,delta,axis,L"Intuos Pro dial");
        }
    }else{
        // Absolute touch ring. Establish a baseline on contact, never span
        // a lift, and suppress the ambiguous exact half-turn.
        const int position=b[4]&127;
        if(!(b[4]&128) || position>=72){
            s.previous=INT_MIN;
            return true;
        }
        if(s.previous>=0 && s.previous<72){
            const int delta=(position-s.previous+108)%72-36;
            // 0357/0358/0392 report counterclockwise-positive values.
            // The newer 03DC uses the normal HID direction in Linux.
            if(delta!=-36)
                packet::State::wheel(out,id==L"056A:03DC"?delta:-delta,1,L"Intuos Pro ring");
        }
        s.previous=position;
    }
    return true;
}
} // namespace sensor::wacom_panel
