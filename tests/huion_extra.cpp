// Synthetic report tests only. No initialization strings or device access.
#ifdef NDEBUG
#undef NDEBUG
#endif
#include "../huion_extra.h"
#include "../pad_packets.h"
#include <cassert>
#include <iostream>

int main(){
    using namespace sensor;
    using namespace sensor::packet;
    namespace h=sensor::huion_extra;
    int routes=0;
    for(const auto &c:h::layouts){
        Device d;
        d.vidpid=c.id;
        if(c.index==152)d.h420Descriptor=true;
        else if(c.index==153)d.firmware=L"OEM02_T195_221105";
        else d.firmware=Text(L"HUION_")+c.firmware+L"_220906";
        assert(h::tagFor(d)==c.firmware && h::model(d)==c.index);
        assert(h::layout(c.id,c.size,c.firmware)==&c);
        assert(!h::layout(c.id,c.size-1,c.firmware));
        assert(!h::layout(c.id,c.size,L""));
        assert(!h::layout(L"256C:0000",c.size,c.firmware));
        assert(!controlLayout(c.id,c.size,c.firmware));
        State s;
        List out;
        Byte b[12]={};
        auto feed=[&](){out.clear();return h::decode(s,out,c.id,c.firmware,b,c.size);};
        assert(!h::decode(s,out,c.id,c.firmware,nullptr,c.size));
        for(int n=0;n<c.size;n++)assert(!h::decode(s,out,c.id,c.firmware,b,n));
        b[0]=1;b[1]=0xe0;b[4]=1;
        assert(feed() && out.empty());
        b[0]=Byte(c.size==8?7:8);
        b[1]=0x81;
        assert(!feed() && out.empty()); // active nib
        b[1]=0xe0;
        for(int i=0;i<c.keys;++i){
            b[4]=b[5]=b[6]=0;
            b[4+i/8]=Byte(1<<(i%8));
            assert(feed() && out.size()==1 && out[0].mapped && out[0].key==i+1 && out[0].pressed);
            assert(feed() && out.empty());
            b[4]=b[5]=b[6]=0;
            assert(feed() && out.size()==1 && out[0].mapped && out[0].key==i+1 && !out[0].pressed);
        }
        b[4]=1;
        b[4+c.keys/8]|=Byte(1<<(c.keys%8));
        assert(feed() && out.empty() && !s.held); // never truncate a foreign bit
        b[4]=b[5]=b[6]=0;
        b[1]=0xf0;b[5]=3;
        assert(feed() && out.empty());
        b[5]=8;
        assert(feed());
        if(c.dials){
            assert(out.size()==1 && out[0].dial==1 && out[0].delta==5 && out[0].mapped);
            assert(feed() && out.empty());
            b[5]=1;
            assert(feed() && out.size()==1 && out[0].delta==-7);
            for(auto lift:{0,9,255}){
                b[5]=Byte(lift);assert(feed() && out.empty());
                b[5]=5;assert(feed() && out.empty());
            }
        }else assert(out.empty());
        b[1]=0xf1;b[5]=2;
        assert(feed() && out.empty());
        // A composite endpoint may name a longer maximum. Only a validated
        // array length, exact extraction and an all-zero trailer can route it.
        State t;
        List events;
        Byte buffer[64]={};
        buffer[0]=Byte(c.size==8?7:8);buffer[1]=0xe0;buffer[4]=1;
        const std::map<int,pad::PanelArray> arrays={{buffer[0],{0xff00,1,1,unsigned(c.size-1)}}};
        auto parse=[&](bool ok){
            return pad::arrayPanel(t,events,c.id,c.firmware,64,arrays,buffer,64,
                [&](const auto &,Byte *dst){std::copy(buffer+1,buffer+c.size,dst);return ok;});
        };
        assert(pad::physicalMarker(c.id,buffer,64));
        assert(!parse(false) && events.empty());
        buffer[c.size]=1;assert(!parse(true) && events.empty());
        buffer[c.size]=0;assert(parse(true) && events.size()==1 && events[0].reportLength==c.size);
        assert(events[0].mapped && events[0].pressed && events[0].key==1);
        ++routes;
    }
    Device d;
    d.vidpid=L"256C:006E";d.name=L"H420";d.hardware=L"H420";
    assert(h::model(d)<0);
    d.h420Descriptor=true;
    assert(h::model(d)==152);
    d.firmware=L"HUION_T151_150012";
    assert(h::model(d)<0);
    d.vidpid=L"256C:0064";
    for(auto fw:{L"HUION_T195_123456",L"OEM02_T195_12345",L"OEM02_T195_1234567",
                 L"OEM02_T195_12345X",L"OEM03_T195_123456",L"OEM02_T195_      ",L""}){
        d.firmware=fw;assert(h::model(d)<0);
    }
    d.vidpid=L"256C:006D";
    d.firmware=L"huion_m19f_200110";assert(h::model(d)==222);
    d.firmware=L"HUION_M19F_12345";assert(h::model(d)<0);
    d.vidpid=L"256C:006E";
    for(auto fw:{L"HUION_M175_200456",L"HUION_M167_200456",L"HUION_M192_200456",
                 L"HUION_M193_200456",L"HUION_M19F_200456",L"HUION_M174_200456"}){
        d.firmware=fw;assert(h::model(d)<0);
    }
    State s;
    List out;
    Byte paired[12]={8,0xe0,0,0,1};
    assert(h::decode(s,out,d.vidpid,L"M167",paired,12));
    assert(out.size()==1 && out[0].pressed && !out[0].mapped);
    paired[4]=0;
    assert(h::decode(s,out,d.vidpid,L"M167",paired,12));
    assert(out.size()==2 && !out[1].pressed && !out[1].mapped);
    std::cout<<"PASS "<<routes<<" UCLogic fixtures, malformed inputs, strip lift, paired key ambiguity\n";
}
