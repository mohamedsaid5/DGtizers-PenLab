#pragma once
#include "sensor_packets.h"
#include "original/catalog18.h"
#include <cstddef>

// Independent ABI declarations for the pinned Windows x64 library. See SDK.md.
// Use the shipped VC header and example (by value, 32-bit X/Y/pressure).
namespace xpsdk {
using namespace sensor;
using packet::View;
struct Packet {
    int32_t type;
    uint16_t physical, virtualKey;
    int32_t status, penStatus, x, y, pressure;
    int16_t wheel;
    uint16_t penButton;
    int8_t tiltX,tiltY;
};
struct Info {
    uint32_t xmin,xmax,ymin,ymax,pressure;
    char vendor[32],product[32];
    uint32_t version;
    char serial[32];
};
struct Notification {int32_t penAlive,battery,status;};
static_assert(sizeof(Packet)==36 && offsetof(Packet,physical)==4 && offsetof(Packet,wheel)==28 &&
              sizeof(Info)==120 && offsetof(Info,serial)==88 && sizeof(Notification)==12);
inline constexpr auto dllHash="748bbf518ab2929f479386316d145b617cc15f6198f78ddedabf287681e6f9e6";
inline bool potential(const Device &d){
    auto vid=View(d.vidpid).substr(0,4);
    if(vid==L"28BD" || vid==L"5543")return true;
    auto desc=d.name+L" "+d.hardware;
    for(auto &ch:desc)if(ch>=L'a'&&ch<=L'z')ch-=32;
    return desc.find(L"XP-PEN")!=std::wstring::npos||desc.find(L"XPPEN")!=std::wstring::npos||
           desc.find(L"UGEE")!=std::wstring::npos;
}
// Do not infer order from a button count. Require an independent panel
// profile for this hardware and its exact catalog layout. No remote devices.
inline bool eligible(View id,int model) {
    if(id.substr(0,5)!=L"28BD:"||model<0||model>=int(std::size(penlab18::devices)))return false;
    const auto &m=penlab18::devices[model];
    if(m.experimental||m.geometryOnly||m.ratedLevels<=0 || m.nKeys<1 || m.nKeys>16 ||
        m.title.substr(0,5)!="XPPen" || m.pointCount!=m.nKeys+m.nDials)return false;
    auto match=[&](const packet::Controls &c){
        return id==c.id && c.keys==m.nKeys &&
          (model==c.index || packet::samePanel(c.index,model));
    };
    for(auto &c:packet::xpPanels)if(match(c))return true;
    for(auto &c:packet::additionalControls)if(match(c))return true;
    for(auto &c:packet::controls)if(match(c))return true;
    return false;
}
// One physical switch per test gesture. A mask is not an ordinal. Ambiguous
// combinations wait for release and cannot silently complete a switch.
struct Decoder {
    unsigned held=0;
    bool waitUp=false;
    enum Action { Ignore, Press, Release, Cancel, Virtual, Turn };
    Action consume(int type,int status,unsigned mask,unsigned vk,int wheel,int keys,int &value){
        value=0;
        if(type==4){
            if(wheel < -32768 || wheel>32767 || !wheel)return Ignore;
            value=wheel;return Turn;
        }
        if(type!=2 || (status!=0 && status!=1) || keys<1 || keys>16)return Ignore;
        if(!mask && vk)return status?Virtual:Ignore;
        if(waitUp){
            if(!status && !mask)waitUp=false;
            return Ignore;
        }
        if((mask>>keys) || (mask&(mask-1)) || (held && mask && mask!=held)){
            held=0;waitUp=!!status;return Cancel;
        }
        if(status){
            if(!mask || held)return Ignore;
            held=mask;
        }else{
            if(!held || (mask && mask!=held))return Ignore;
            mask=held;held=0;
        }
        for(;mask;mask>>=1)++value;
        return status?Press:Release;
    }
};
}
