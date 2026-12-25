#include "../pad_packets.h"
#include "../original/catalog18.h"
#include <cassert>
#include <iostream>
#include <map>
#include <set>
using namespace sensor;
using namespace sensor::packet;

// Drive the real Win32 adapter through synthetic input. Count payload reads to
// check rejection before any code from an unrelated keyboard can be inspected.
namespace sensor::fake {
using std::map;
using std::set;
using std::vector;
using DWORD = unsigned;
using UINT = unsigned;
using USHORT = unsigned short;
using SHORT = short;
using USAGE = USHORT;
using HANDLE = unsigned;
using HWND = unsigned;
using HRAWINPUT = void *;
constexpr UINT RIM_TYPEKEYBOARD = 1, RIM_TYPEMOUSE = 0, RIM_INPUT = 0, RID_INPUT = 1;
constexpr USHORT RI_KEY_BREAK = 1, RI_MOUSE_WHEEL = 1024, RI_MOUSE_HWHEEL = 2048;
UINT GET_RAWINPUT_CODE_WPARAM(UINT w) { return w & 255; }
struct RAWINPUTDEVICELIST { HANDLE hDevice; DWORD dwType; };
struct RAWINPUTHEADER { DWORD dwType, dwSize; HANDLE hDevice; };
struct RAWKEYBOARD { USHORT MakeCode, Flags, VKey, Reserved; };
struct RAWMOUSE { USHORT usButtonFlags, usButtonData; };
struct RAWINPUT {
    RAWINPUTHEADER header;
    struct { RAWKEYBOARD keyboard; RAWMOUSE mouse; } data;
};
struct MSG { HWND hwnd = 77; UINT wParam = RIM_INPUT; HRAWINPUT lParam = nullptr; DWORD time = 555; };
using Devices = map<Text, Device>;
vector<RAWINPUTDEVICELIST> inputs = {{1, 1}, {2, 1}, {3, 0}, {4, 1}, {5, 1}, {6, 2}};
map<HANDLE, Text> paths;
map<Text, Text> owners;
HWND foreground = 77;
unsigned readCount = 0;
HWND GetForegroundWindow() { return foreground; }
Text pathOf(HANDLE h) { return paths[h]; }
struct Identity { Text key; presence::State state; };
struct Snapshot {
    Identity locate(const Text &path, const Devices &) {
        return {owners[path], path == L"offline" ? presence::State::offline : presence::State::ready};
    }
};
UINT GetRawInputDeviceList(RAWINPUTDEVICELIST *dst, UINT *count, UINT) {
    if (!dst) { *count = unsigned(inputs.size()); return 0; }
    std::copy(inputs.begin(), inputs.end(), dst);
    return *count;
}
UINT GetRawInputData(HRAWINPUT data, UINT mode, RAWINPUT *dst, UINT *length, UINT) {
    assert(mode == RID_INPUT && *length == sizeof(*dst));
    ++readCount;
    *dst = *static_cast<RAWINPUT *>(data);
    return dst->header.dwSize;
}
struct Endpoint { map<int, State> states; };
struct Report {
    bool pp = true;
    int length = 1;
    Byte data[1] = {8};
    std::map<int, vector<USAGE>> held;
    struct Field { bool present, absolute; int v; };
    Field pan{false, false, 0};
    vector<USAGE> usages(int p, bool &valid) { valid = held.count(p); return held[p]; }
    Field field(int p, int u) { assert(p == 12 && u == 0x238); return pan; }
};
#include "../pad_win.inc"

void routing() {
    Device a;
    a.usb = a.pen = a.candidate = true;
    a.key = L"USB\\VID_28BD&PID_0918\\A";
    a.vidpid = L"28BD:0918";
    Device b = a;
    b.key.back() = L'B';
    Device regular;
    regular.usb = true;
    regular.key = L"USB\\VID_1000&PID_A000\\C";
    regular.vidpid = L"1000:A000";
    Devices devices{{a.key,a}, {b.key,b}, {regular.key,regular}};
    paths = {{1,L"normal"}, {2,L"pad"}, {3,L"wheel"}, {4,L"second"}, {5,L"offline"}};
    owners = {{L"normal",regular.key}, {L"pad",a.key}, {L"wheel",a.key},
              {L"second",b.key}, {L"offline",a.key}};
    Snapshot snapshot;
    PadMonitor monitor;
    monitor.scan(devices,snapshot);
    assert(monitor.sources.size() == 3 && devices[a.key].controls && !devices[regular.key].controls);
    set<std::pair<USHORT,USHORT>> wanted;
    monitor.subscribe(a.key,wanted);
    assert(wanted.empty());
    monitor.active = true;
    monitor.subscribe(regular.key,wanted);
    assert(wanted.empty());
    monitor.subscribe(b.key,wanted);
    assert(wanted.size()==1 && wanted.count({1,6}));
    monitor.subscribe(a.key,wanted);
    assert(wanted.size()==2 && wanted.count({1,2}));
    List out;
    MSG msg;
    RAWINPUT packet{};
    msg.lParam = &packet;
    auto raw = [&](HANDLE h, DWORD type = 1, DWORD length = sizeof(RAWINPUT)) {
        packet.header = {type, length, h};
        monitor.raw(out,msg,a.key,77,packet.header);
    };
    for (HANDLE h : {0,1,4,5,6}) raw(h);
    raw(3); raw(2,0); raw(2,1,1); raw(2,1,4096);
    monitor.active = false; raw(2); monitor.active = true;
    msg.wParam = 1; raw(2); msg.wParam = 0;
    foreground = 11; raw(2); foreground = 77;
    paths[2] = L"reused"; raw(2); paths[2] = L"pad";
    assert(readCount == 0 && out.empty());
    auto &key = packet.data.keyboard;
    key.MakeCode = 0xff; raw(2);
    key = {3, 0, 255, 0}; raw(2);
    assert(out.empty());
    key = {20, 0, 66, 0}; raw(2); raw(2);
    assert(out.size()==1 && out[0].pressed && !out[0].mapped && !out[0].key &&
           out[0].time==555 && out[0].signalName==L"Tablet shortcut S1 ↓");
    key.MakeCode = 10; raw(2); raw(2);
    key.Flags = 1; raw(2);
    key.MakeCode = 20; raw(2);
    assert(out.size()==3 && out.back().signalName==L"Tablet combo S2 ↑" && !out.back().pressed);
    key.Flags = 0; raw(2); monitor.clear();
    key.Flags = 1; raw(2);
    assert(out.size()==4);
    // A session-local label repeats across presses and changes for another
    // signal. It never grants a physical match, even on the known Star G960S+.
    key={33,0,67,0};raw(2);raw(2);
    assert(out.size()==5 && out.back().signalName==L"Tablet shortcut S1 ↓");
    key.Flags=1;raw(2);assert(out.back().signalName==L"Tablet shortcut S1 ↑");
    key={34,0,68,0};raw(2);assert(out.back().signalName==L"Tablet shortcut S2 ↓");
    key.Flags=1;raw(2);
    key={33,0,67,0};raw(2);assert(out.back().signalName==L"Tablet shortcut S1 ↓");
    assert(!out.back().mapped && !out.back().key && !out.back().dial);
    key.Flags=1;raw(2);
    out.resize(4);
    auto &mouse = packet.data.mouse;
    mouse = {1,1}; raw(3,0);
    assert(out.size()==4);
    mouse = {RI_MOUSE_WHEEL,120}; raw(3,0);
    assert(out.back().dial==1 && out.back().delta==1 && !out.back().mapped);
    mouse = {RI_MOUSE_HWHEEL,65535}; raw(3,0);
    assert(out.back().dial==2 && out.back().delta==-1 && !out.back().mapped);
    unsigned count = readCount;
    devices.erase(a.key);
    monitor.scan(devices,snapshot);
    raw(2); raw(3,0);
    assert(count==readCount);

    // A missing pen cannot authorize input from an ordinary USB keyboard.
    // Require a separately verified control collection on this exact parent.
    Device board;
    board.key=L"USB\\VID_0ED1&PID_7821\\T";
    board.name=L"BOSTO T640K";
    board.vidpid=L"0ED1:7821";
    board.usb=board.candidate=true;
    owners[L"pad"]=board.key;
    devices[board.key]=board;
    monitor.scan(devices,snapshot,{board.key});
    assert(!monitor.sources.count(2));
    devices[board.key].hid=devices[board.key].controls=true;
    monitor.scan(devices,snapshot,{L"USB\\VID_0ED1&PID_7821\\OTHER"});
    assert(!monitor.sources.count(2));
    devices[board.key].driverProblem=true;
    monitor.scan(devices,snapshot,{board.key});
    assert(!monitor.sources.count(2));
    devices[board.key].driverProblem=false;
    monitor.scan(devices,snapshot,{board.key});
    assert(monitor.sources.count(2));
    raw(2);
    assert(count==readCount);
    out.clear();
    packet.header={1,sizeof(RAWINPUT),2};
    key={20,0,66,0};
    monitor.raw(out,msg,board.key,77,packet.header);
    assert(readCount==count+1 && out.size()==1 && !out.front().mapped && !out.front().key);
    monitor.scan(devices,snapshot);
    monitor.raw(out,msg,board.key,77,packet.header);
    assert(readCount==count+1);

    out.clear();
    Endpoint ep;
    Report r;
    r.held[12] = {233};
    padGeneric(monitor.labels,12,out,r,ep);
    padGeneric(monitor.labels,12,out,r,ep);
    assert(out.size()==1 && out.back().pressed && !out.back().mapped);
    r.held[12].clear();
    r.held[7] = {1}; // error / rollover
    padGeneric(monitor.labels,12,out,r,ep);
    assert(out.size()==2 && !out.back().pressed);
    r.held[7] = {28};
    padGeneric(monitor.labels,12,out,r,ep);
    assert(out.size()==3 && out.back().signalName==L"Tablet shortcut S2 ↓");
    r.held[7].clear();
    r.pan = {true,false,-9};
    padGeneric(monitor.labels,12,out,r,ep);
    assert(out.size()==5 && !out.back().mapped && out.back().dial==2 && out.back().delta==-1);
    r.pan.present=false;
    r.held[12]={233};padGeneric(monitor.labels,12,out,r,ep);
    assert(out.back().signalName==L"Consumer control S1 ↓");
    r.held[12]={232};padGeneric(monitor.labels,12,out,r,ep);
    assert(out.size()==8 && out[6].signalName==L"Consumer control S1 ↑" &&
           out.back().signalName==L"Consumer control S3 ↓");
    r.held[12]={232,233};padGeneric(monitor.labels,12,out,r,ep);
    r.held[12]={233,232};padGeneric(monitor.labels,12,out,r,ep);
    assert(out.size()==10 && out.back().signalName==L"Consumer control S4 ↓");
}
} // namespace sensor::fake

void matchedControls(){
    std::set<int> selected;
    for(auto &pair:panelAliases){
        assert(samePanel(pair.actual,pair.selected)&&!samePanel(pair.selected,pair.actual));
        assert(selected.insert(pair.selected).second);
        auto &a=penlab18::devices[pair.actual], &b=penlab18::devices[pair.selected];
        assert(a.nKeys==b.nKeys && a.nDials==b.nDials && a.pointCount==b.pointCount);
        assert(!a.geometryOnly&&!b.geometryOnly && !a.experimental&&!b.experimental);
        // PTH-660/Paper labels differ, images and all coordinates match.
        assert(a.mapCode==b.mapCode || (pair.actual==122 && pair.selected==123) ||
            (pair.actual==42 && pair.selected==120 && a.mapCode=="WACOM_42" && b.mapCode=="WACOM_120"));
        for(int k=0;k<a.pointCount;k++){
            auto &x=penlab18::coordinates[a.firstPoint+k], &y=penlab18::coordinates[b.firstPoint+k];
            assert(x.x==y.x && x.y==y.y);
        }
    }
    assert(!samePanel(-1,0)&&!samePanel(125,11)&&!samePanel(104,100)&&!samePanel(2,8));
    assert(!controlLayout(L"256C:006E",64,L"T153"));

    auto exercise=[](const Controls &c) {
        bool wacom=View(c.id).substr(0,4)==L"056A";
        bool huion=View(c.id).substr(0,4)==L"256C";
        const auto *profile=identify(c.id,c.size,c.firmware);
        assert(profile && profile->buttons==c.keys);
        assert(controlLayout(c.id,c.size,c.firmware)==&c);
        assert(!controlLayout(c.id,c.size,L"unknown"));
        assert(!controlLayout(c.id,c.size+5,c.firmware));
        auto &model=penlab18::devices[c.index];
        assert(model.nKeys==c.keys && !model.experimental && !model.geometryOnly);
        assert(model.pointCount==c.keys+model.nDials && c.dials==0);
        if(model.nDials){
            assert(c.index==225 || c.index==198);
            Byte strip[12]={8,0xf1,0,0,0,1};
            State testState;List events;
            assert(!packet::panel(testState,events,c,strip,12) && events.empty());
        }
        if(huion){
            bool match=false;
            for(auto &r:penlab18::huion){
                Text tag(r.firmware.begin(),r.firmware.end());
                for(auto &ch:tag)if(ch>=L'a' && ch<=L'z') ch-=32;
                if (r.product==std::stoi(c.id+5,nullptr,16) && r.modelIndex==c.index &&
                    tag==c.firmware && r.keys==c.keys) match=true;
            }
            assert(match);
        } else {
            const Text id(c.id);
            assert(model.usb.find(std::string(id.begin(),id.end()))!=std::string_view::npos);
        }
        std::vector<Byte> data(c.size);
        int offset = profile->proto == Proto::WacOffset ? 1 : 0;
        data[offset]=wacom?0x11:huion?8:2;
        if (!wacom) data[1]=huion?0xe0:0xf0;
        State state;List out;
        auto feed=[&]{
            out.clear();
            bool decoded=packet::panel(state,out,c,data.data(),int(data.size()));
            if(wacom){
                assert(!decoded);
                decoded=packet::vendor(state,out,*profile,data.data(),int(data.size()),false);
            }
            assert(decoded);
        };
        for(int bit=0;bit<c.keys;++bit){
            auto &mask=data[(wacom?offset+1:huion?4:2)+bit/8];
            mask=Byte(1<<(bit%8));feed();
            assert(out.size()==1 && out[0].pressed && out[0].mapped && out[0].key==bit+1);
            feed();assert(out.empty());
            mask=0;feed();
            assert(out.size()==1 && !out[0].pressed && out[0].key==bit+1 && out[0].mapped);
        }
    };
    for(auto &c:additionalControls)exercise(c);
    for(auto &c:xpPanels){
        assert(controlLayout(c.id,c.size,L"")==&c);
        assert(!controlLayout(c.id,c.size,L"unknown"));
        assert(!controlLayout(c.id,c.size+1,L""));
        const bool old=c.index==182;
        std::vector<Byte> bytes(c.size);
        bytes[0]=old?8:2; bytes[1]=old?0xe0:0xf0;
        if(old)bytes[3]=1;
        State state;
        auto input=[&](){
            List e;
            assert(packet::panel(state,e,c,bytes.data(),c.size));
            return e;
        };
        for(int k=c.keys;k>=1;--k){
            const int idx=(old?4:2)+(k-1)/8;
            bytes[idx]=Byte(1<<((k-1)%8));
            auto a=input();
            assert(a.size()==1 && a[0].mapped && a[0].key==k && a[0].pressed);
            bytes[idx]=0;
            if(old){bytes[3]=16;assert(input().empty());bytes[3]=1;}
            else {bytes[1]=0xf2;assert(input().empty());bytes[1]=0xf8;assert(input().empty());bytes[1]=0xf0;}
            auto r=input();
            assert(r.size()==1 && r[0].key==k && !r[0].pressed);
        }
        if(!old){
            bytes[0]=6; bytes[2]=1; assert(input().empty());bytes[0]=2;bytes[2]=0;
            const int off=(c.index==68 || c.index==70)?2:4;
            for(int j=1;j<=c.dials;++j)for(int sign:{1,-1}){
                bytes[7]=Byte((sign>0?1:2)<<(j==1?0:off));
                auto out=input();
                assert(out.size()==1 && out[0].dial==j && out[0].mapped && out[0].delta==sign);
            }
            if(c.dials==2){
                bytes[7]=Byte(off==2?16:4);assert(input().empty());
                bytes[7]=Byte(1|(2<<off));auto e=input();assert(e.size()==2 && e[0].delta==1 && e[1].delta==-1);
            }
        }
    }
    // The two wheels share direction bytes. The index byte picks a dial.
    for(auto &v:huionRevisions)assert(identify(v.id,v.length,v.tag)==&v);
    for(auto &c:huionPanels){
        assert(controlLayout(c.id,12,c.firmware)==&c && identify(c.id,12,c.firmware));
        assert(!controlLayout(c.id,12,L"UNKNOWN") && !controlLayout(c.id,7,c.firmware));
        State local;List result;
        Byte f[12]={8,0xf1,1,0,0,1};
        for(int d=1;d<=c.dials;d++)for(int dir:{1,-1}){
            f[3]=Byte(d);f[5]=Byte(dir==1?1:2);result.clear();
            assert(packet::panel(local,result,c,f,12)&&result.size()==1);
            assert(result.front().dial==d && result.front().mapped && result.front().delta==dir);
        }
        if(gianoPanel(c.index)){
            f[3]=3;result.clear();
            assert(packet::panel(local,result,c,f,12)&&result.empty());
            f[1]=0xf0;f[4]=1;f[5]=0xff;
            f[6]=c.dials>1?1:0;
            assert(packet::panel(local,result,c,f,12)&&result.size()==size_t(c.dials+1));
            assert(result[0].key==1 && result[1].dial==1 && result[1].delta==-1);
            if(c.dials>1)assert(result[2].dial==2&&result[2].delta==1);
        }
        else if(c.keys==11){
            f[1]=0xe3;f[4]=4;f[5]=0;result.clear();
            assert(sensor::pad::livePanel(local,result,c.id,c.firmware,0,f,12)&&result.size()==1);
            assert(result[0].key==3&&result[0].pressed);
            f[4]=0;result.clear();
            assert(packet::panel(local,result,c,f,12)&&result.size()==1&&!result[0].pressed);
        }
    }
    auto *star=controlLayout(L"28BD:0918",12,L"");
    assert(star && star->index==0 && star->keys==4);exercise(*star);
    // No preparsed descriptor means no profile at enumeration. The actual
    // complete G960S+ report can still be matched, including key release.
    Byte keys[12]={2,0xf0,4}; State state; List out;
    auto report=[&](int declared=0,int length=12){
        out.clear();
        return pad::livePanel(state,out,L"28BD:0918",L"",declared,keys,length);
    };
    assert(report() && out.size()==1 && out[0].key==3 && out[0].mapped && out[0].pressed);
    assert(report() && out.empty());
    assert(!report(10) && !report(0,10) && !report(0,7));
    keys[0]=1; assert(!report()); keys[0]=2;
    keys[1]=0xa1; assert(!report()); keys[1]=0xf0;
    keys[2]=16; assert(!report()); keys[2]=0;
    assert(report() && out.size()==1 && out[0].key==3 && !out[0].pressed);
    assert(!controlLayout(L"28BD:0918",8,L""));
    assert(!controlLayout(L"256C:0064",12,L""));
}
static void compositeReports(){
    struct Values {
        unsigned ReportID=2, UsagePage=0xff01, LinkCollection=3;
        bool IsRange=false, IsAlias=false;
        struct {unsigned Usage=4;} NotRange;
        int BitSize=8, ReportCount=11, LogicalMin=0, LogicalMax=255;
    };
    struct Buttons {unsigned ReportID;};
    const View star=L"28BD:0918";
    auto formats=[&](std::vector<Values> v,std::vector<Buttons> k={},int maximum=64){
        return pad::panelArrays(star,L"",maximum,v,k);
    };
    const Values f;
    auto format=formats({f},{{4},{7}});
    assert(format.size()==1 && format.count(2));
    assert(formats({f,f}).empty() && formats({f},{{2}}).empty());
    assert(formats({f},{},12).empty() && formats({f},{},10).empty());
    for(int j=0;j<9;++j){
        Values bad;
        if(j==0)bad.ReportID=3;
        if(j==1)bad.UsagePage=7;
        if(j==2)bad.IsAlias=true;
        if(j==3)bad.IsRange=true;
        if(j==4)bad.ReportCount=10;
        if(j==5)bad.BitSize=16;
        if(j==6)bad.LogicalMin=-128;
        if(j==7)bad.LogicalMax=65535;
        if(j==8)bad.NotRange.Usage=0;
        assert(formats({bad}).empty());
    }
    Byte b[64]={2,0xf0,0};
    List out;State state;
    assert(pad::physicalMarker(star,b,64) && !pad::physicalMarker(star,b,1));
    assert(!pad::physicalMarker(L"2FEB:0008",b,64));
    auto frame=[&](int n=64,int fault=0,View id=L"28BD:0918"){
        out.clear();
        return pad::arrayPanel(state,out,id,L"",64,format,b,n,[&](auto &v,Byte *dst){
            assert(v.link==3 && v.page==0xff01 && v.usage==4 && v.count==11);
            std::copy_n(b+1,v.count,dst);
            if(fault==1)dst[1]^=1;
            return fault!=2;
        });
    };
    for(int bit=0;bit<4;++bit){
        b[2]=Byte(1<<bit);
        assert(!frame(11)&&!frame(13)&&!frame(65)&&!frame(64,1)&&!frame(64,2));
        assert(!frame(64,0,L"28BD:0000")&&out.empty());
        b[61]=3;assert(!frame());b[61]=0;
        assert(frame() && out.size()==1 && out[0].mapped && out[0].key==bit+1 &&
            out[0].pressed && out[0].reportLength==12);
        assert(frame() && out.empty());
        b[2]=0;assert(frame(12) && out.size()==1 && !out[0].pressed && out[0].key==bit+1);
    }
    b[2]=16;assert(!frame()&&out.empty());
    b[2]=1;b[1]=0xa1;assert(!pad::physicalMarker(star,b,64));
    assert(!frame()&&out.empty());b[1]=0xf0;
    b[0]=3;assert(!frame()&&out.empty());
    auto send=[&](View id,View tag,std::vector<Byte> v){
        out.clear();
        return pad::livePanel(state,out,id,tag,0,v.data(),int(v.size()));
    };
    std::vector<Byte> vk(13);vk[0]=2;vk[1]=0x42;vk[2]=vk[3]=1;vk[4]=32;
    assert(send(L"2FEB:0005",L"",vk)&&out.size()==1&&out[0].mapped&&out[0].key==6);
    vk[3]=0;assert(send(L"2FEB:0005",L"",vk)&&out.size()==1&&!out[0].pressed);
    vk[3]=1;vk[4]=128;
    assert(!send(L"2FEB:0005",L"",vk)&&out.empty());
    assert(send(L"2FEB:0008",L"",vk)&&out.size()==1&&out[0].mapped&&out[0].key==8);
    vk[3]=0;assert(send(L"2FEB:0008",L"",vk)&&out.size()==1&&!out[0].pressed);
    vk[1]=0x41;assert(!send(L"2FEB:0008",L"",vk)&&out.empty());
    vk[1]=0x42;vk[3]=1;vk[4]=4;
    assert(!send(L"2FEB:0009",L"",vk)&&out.empty());
    assert(send(L"2FEB:0009",L"2022/12/9",vk)&&out.size()==1&&out[0].key==3);
    vk[3]=0;assert(send(L"2FEB:0009",L"2022/12/9",vk)&&out.size()==1&&!out[0].pressed);
    std::vector<Byte> ctl(192);ctl[0]=0x11;ctl[1]=8;
    assert(send(L"056A:0374",L"",ctl)&&out.size()==1&&out[0].mapped&&out[0].key==4);
    ctl[1]=0;assert(send(L"056A:0374",L"",ctl)&&out.size()==1&&!out[0].pressed);
    ctl[0]=0x10;assert(!send(L"056A:0374",L"",ctl)&&out.empty());
    ctl[0]=0x11;ctl[1]=16;assert(!send(L"056A:0374",L"",ctl)&&out.empty());
    std::cout<<"PASS descriptor-proven composite pad reports, rejected conflicts, Wacom CTL and VEIKK fallback\n";
}

int main() {
    compositeReports();
    matchedControls();
    fake::routing();
    {
        State panel;
        List out;
        Byte data[10]={4};
        auto run=[&](){
            out.clear();
            return pad::bostoPanel(panel,out,L"0ED1:7821",0xff00,1,data,8);
        };
        for(int bit=0;bit<9;++bit) {
            data[4]=Byte(1u<<bit);
            data[3]=Byte(bit==8);
            assert(run() && out.size()==1 && out.front().pressed);
            assert(!out[0].mapped && !out[0].key && !out[0].dial && !out[0].pen);
            assert(out[0].signalName==L"BOSTO · signal "+std::to_wstring(bit+1)+L" ↓");
            assert(run() && out.empty());
            data[3]=data[4]=0;
            assert(run() && out.size()==1 && !out[0].pressed && !out[0].mapped);
        }
        data[4]=3;
        assert(run() && out.size()==2);
        data[4]=0; data[5]=1;
        assert(!run() && out.empty() && panel.held==3);
        data[5]=0;
        assert(run() && out.size()==2);
        data[1]=0x10;
        assert(run() && out.size()==1 && out.front().signalName==L"BOSTO · scroll A");
        assert(!out[0].dial && !out[0].delta && !out[0].mapped);
        data[2]=1;
        assert(!run() && out.empty());
        data[1]=0;
        assert(run() && out.size()==1 && out.front().signalName==L"BOSTO · scroll B");
        assert(!out[0].dial && !out[0].delta && !out[0].mapped);
        out.clear();
        for (int n=0;n<=10;++n)
            if (n!=8) assert(!pad::bostoPanel(panel,out,L"0ED1:7821",0xff00,1,data,n));
        assert(!pad::bostoPanel(panel,out,L"0ED1:7821",0xff00,1,nullptr,8));
        assert(!pad::bostoPanel(panel,out,L"256C:2008",0xff00,1,data,8));
        assert(!pad::bostoPanel(panel,out,L"0ED1:7821",13,2,data,8));
        assert(!pad::bostoPanel(panel,out,L"0ED1:7821",0xff00,2,data,8));
        data[0]=1;
        assert(!run() && out.empty());
    }
    List events;
    State state;
    for (bool large : {false, true}) {
        View id = large ? L"256C:2009" : L"256C:2008";
        View tag = large ? L"M22D" : L"M22C";
        auto report = [&](std::vector<Byte> b, bool known = true) {
            events.clear();
            return pad::auxiliary(state, events, id, nullptr, b.data(), int(b.size()), known ? tag : L"");
        };
        for (int n : {7,14}) {
            std::vector<Byte> b(n);
            b[0] = n == 7 ? 9 : 8;
            b[1] = 0xe0;
            for (int key = 1; key <= (large ? 8 : 7); ++key) {
                b[4] = Byte(1u << (key-1));
                assert(report(b) && events.size()==1 && events.front().key==key &&
                       events.front().pressed && events.front().mapped);
                assert(report(b) && events.empty());
                b[4] = 3;
                assert(report(b) && events.empty());
                b[4] = 0;
                assert(report(b) && events.size()==1 && !events.front().pressed);
            }
            for (int axis : {1,2}) {
                for (int dir : {-1,1}) {
                    b[1] = n == 7 ? 0xf0 : 0xf1;
                    if (n == 7) {
                        b[5] = b[6] = 0;
                        b[4 + axis] = Byte(dir);
                    } else {
                        b[2] = 1; b[3] = Byte(axis); b[5] = dir > 0 ? 1 : 2;
                    }
                    assert(report(b) && events.size()==1 && events[0].delta==dir &&
                           events[0].dial==axis && events[0].mapped);
                    assert(report(b,false) && !events[0].mapped);
                }
            }
            b[5] = 11;
            assert(report(b) && events.empty());
            b[1] = 0x81;
            assert(!report(b) && events.empty());
        }
    }
    for (int n = 0; n < 7; ++n) {
        Byte b[7] = {9,0xf0,0,0,0,1,0};
        assert(!pad::auxiliary(state,events,L"256C:2008",nullptr,b,n,L"M22C"));
    }
    auto fallback = [&](View id, std::vector<Byte> b) {
        events.clear();
        assert(pad::auxiliary(state,events,id,nullptr,b.data(),int(b.size()),L""));
        assert(events.size()==1 && !events[0].mapped && !events[0].pen);
        return events[0];
    };
    assert(fallback(L"256C:0064",{8,0xe0,0,0,8,0,0,0,0,0,0,0}).key==4);
    assert(!fallback(L"256C:0064",{8,0xe0,0,0,0,0,0,0,0,0,0,0}).pressed);
    assert(fallback(L"256C:0064",{8,0xf1,0,0,0,2,0,0,0,0,0,0}).delta==-1);
    assert(fallback(L"2FEB:0009",{2,0x42,1,1,2,0,0,0,0,0,0,0,0}).key==2);
    assert(!fallback(L"2FEB:0009",{2,0x42,1,0,0,0,0,0,0,0,0,0,0}).pressed);
    for (int j=0; j<4; ++j) {
        auto e=fallback(L"28BD:097D",{2,0xf0,0,0,0,0,0,Byte(1<<j),0,0,0,0,0,0});
        assert(e.delta==(j%2?-1:1) && e.dial==1+j/2);
    }
    Byte xp[12] = {2,0xf0,0,0,0,0,0,1};
    events.clear();
    auto *panel = controlLayout(L"28BD:091F",12,L"");
    assert(panel && packet::panel(state,events,*panel,xp,12) && events.size()==1);
    assert(events[0].dial==1 && events[0].delta==1 && !events[0].mapped);
    assert(!pad::auxiliary(state,events,L"1234:2222",nullptr,xp,12,L""));
    assert(!pad::auxiliary(state,events,L"28BD:0918",identify(L"28BD:0918",12,L""),xp,12,L""));
    std::cout << "PASS "<<std::size(panelAliases)<<" equivalent SKUs, "<<std::size(additionalControls)<<" extra exact signatures, G960S+ descriptor fallback, repeated S labels, selected tablet shortcuts, consumer controls, wheel, wrong endpoint rejection and dual Kamvas\n";
}
