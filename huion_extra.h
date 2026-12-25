#pragma once
#include "sensor_packets.h"

// Strict, read-only UCLogic frame overlays. See HUION_EXTRA.md for evidence,
// physical controls excluded from each route, and firmware-specific limits.
namespace sensor::huion_extra {
using packet::View;
using packet::Controls;
inline constexpr Controls layouts[] = {
    {L"256C:006E",12,L"M171",4,1,62},
    {L"256C:006D",12,L"M171",4,1,62},
    {L"256C:006D",12,L"M20J",4,1,62},
    {L"256C:006D",12,L"T174",12,0,136},
    {L"256C:006E",12,L"T174",12,0,136},
    {L"256C:006D",12,L"T175",8,0,150},
    {L"256C:006E",12,L"T175",8,0,150},
    {L"256C:006E",8,L"INDEX_6:H420",3,0,152},
    {L"256C:0064",12,L"OEM02_T195",1,0,153},
    {L"256C:006E",12,L"M194",20,0,199},
    {L"256C:006E",12,L"M189",16,0,200},
    {L"256C:006D",12,L"M183",6,1,202},
    {L"256C:006D",12,L"M20M",6,1,202},
    {L"256C:006D",12,L"M20H",8,0,222},
    {L"256C:006D",12,L"M19F",8,0,222},
    {L"256C:006D",12,L"M215",8,0,222},
    {L"256C:006E",12,L"M162",14,1,226},
};
inline constexpr const Controls *layout(View id,int size,View tag){
    if(tag.empty() || id.substr(0,5)!=L"256C:")return nullptr;
    for(auto &c:layouts)
        if(size==c.size && id==c.id && tag==c.firmware)return &c;
    return nullptr;
}
// Indexed strings are independent of displayed product names or saved catalog choices.
inline packet::Text tagFor(const Device &d){
    if(d.vidpid.compare(0,5,L"256C:")!=0)return {};
    if(d.h420Descriptor && d.vidpid==L"256C:006E" && d.firmware.empty())return L"INDEX_6:H420";
    auto s=d.firmware;
    for(auto &c:s)if(c>=L'a' && c<=L'z')c=wchar_t(c-L'a'+L'A');
    if(s.size()!=17 || s[10]!=L'_' || s.find_first_not_of(L"0123456789",11)!=packet::Text::npos)return {};
    if(d.vidpid==L"256C:0064" && s.compare(0,11,L"OEM02_T195_")==0)return L"OEM02_T195";
    if(s.compare(0,6,L"HUION_")==0)return s.substr(6,4);
    return {};
}
inline int model(const Device &d){
    const auto tag=tagFor(d);
    if(tag.empty())return -1;
    for(auto &c:layouts)if(d.vidpid==c.id && tag==c.firmware)return c.index;
    return -1;
}
// A known family with a malformed auxiliary frame must not fall through to a
// less selective bitmap parser. Leave all pen packets to the pen decoder.
inline bool decode(packet::State &state,packet::List &out,View id,View tag,const packet::Byte *b,int n){
    if(!b || n<2 || (b[1]!=0xe0 && b[1]!=0xf0 && b[1]!=0xf1))return false;
    const auto *c=layout(id,n,tag);
    const bool mirrored=id==L"256C:006E" && tag==L"M167" && n==12;
    if(!c && !mirrored)return false;
    if(b[0]!=(n==8?7:8))return true;
    if(b[1]==0xe0){
        const unsigned mask=packet::trio(b+4);
        if(mirrored){
            if(!(mask>>10))state.buttons(out,mask,L"GT-221 Pro paired keys",false);
        }else if(!(mask>>c->keys)){
            state.buttons(out,mask,c->index==153?L"GAOMON M5":L"Huion");
        }
        return true;
    }
    // The GT-221 and dual-strip panels lack a verified physical side tag.
    if(!c || !c->dials)return true;
    const int position=b[5];
    if(b[1]!=0xf0 || position<1 || position>8){
        state.previous=INT_MIN;
        return true;
    }
    if(state.previous!=INT_MIN)
        packet::State::wheel(out,position-state.previous,1,L"Huion touch strip");
    state.previous=position;
    return true;
}
}
