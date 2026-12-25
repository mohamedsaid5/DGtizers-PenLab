#ifdef NDEBUG
#undef NDEBUG
#endif
#include "../wacom_panel.h"
#include <cassert>
#include <iostream>
using namespace sensor;
static void cintiq16(){
    using namespace wacom_panel;
    struct Cap{
        unsigned ReportID=0x11,UsagePage=0xff0d;
        bool IsAlias=false,IsAbsolute=true,IsRange=true;
        int LinkCollection=4;
        struct {unsigned UsageMin=0x910, UsageMax=0x917;} Range;
        struct {unsigned Usage=0;} NotRange;
    };
    constexpr auto id=L"056A:03B2";
    std::vector<Cap> group(1);
    assert(descriptorMatch(id,192,group));
    assert(descriptorMatch(id,9,group));
    assert(!descriptorMatch(id,1,group));
    assert(!descriptorMatch(id,4097,group));
    assert(!descriptorMatch(L"056A:03B3",192,group));
    assert(!descriptorMatch(L"056A:03C0",192,group));
    for(int bad=0;bad<7;++bad){
        auto copy=group;
        switch(bad){
        case 0:copy[0].ReportID=0x10;break;
        case 1:copy[0].UsagePage=9;break;
        case 2:copy[0].IsAlias=true;break;
        case 3:copy[0].IsAbsolute=false;break;
        case 4:copy[0].Range.UsageMin=0x911;break;
        case 5:copy[0].Range.UsageMax=0x918;break;
        case 6:copy.push_back(group.front());break;
        }
        assert(!descriptorMatch(id,192,copy));
    }
    std::vector<Cap> split(8);
    for(unsigned k=0;k<8;++k){
        split[k].IsRange=false;
        split[k].NotRange.Usage=0x917-k;
    }
    assert(descriptorMatch(id,192,split));
    split[5].LinkCollection=5;
    assert(!descriptorMatch(id,192,split));
    packet::State s;
    packet::List out;
    unsigned short active[]={0x910,0x917};
    for(unsigned i=0;i<8;++i){
        active[0]=0x910+i;
        assert(descriptorInput(s,out,id,192,0x11,active,1));
        assert(out.size()==1 && out[0].pressed && out[0].mapped &&
              unsigned(out[0].key)==i+1 && out[0].reportTag==descriptorTag);
        out.clear();
        assert(descriptorInput(s,out,id,192,0x11,active,1)&&out.empty());
        assert(!descriptorInput(s,out,id,192,0x11,nullptr,0));
        assert(!descriptorInput(s,out,id,192,0x10,active,0));
        assert(!descriptorInput(s,out,L"056A:03B3",192,0x11,active,0));
        assert(!descriptorInput(s,out,id,192,0x11,active,9));
        assert(out.empty());
        assert(descriptorInput(s,out,id,192,0x11,active,0));
        assert(out.size()==1 && !out[0].pressed && unsigned(out[0].key)==i+1);
        out.clear();
    }
    assert(!descriptorInput(s,out,id,192,0x11,active,2));
    active[0]=0x90f;
    assert(!descriptorInput(s,out,id,192,0x11,active,2));
    active[0]=0x910;
    assert(descriptorInput(s,out,id,192,0x11,active,2));
    assert(out.size()==2 && out[0].key==1 && out[1].key==8);
    packet::Byte unrelated[9]={0x11,0xff};
    assert(!decode(s,out,id,unrelated,9));
    assert(!layout(id,9));
}
int main(){
    cintiq16();
    unsigned pairs=0, turns=0;
    for(auto &c:wacom_panel::layouts){
        packet::State s;
        packet::List out;
        std::vector<packet::Byte> frame(c.size);
        auto b=frame.data()+(c.size==193);
        const bool ptk=c.index==38 || c.index==40 || c.index==43;
        auto feed=[&](){
            out.clear();
            assert(wacom_panel::decode(s,out,c.id,frame.data(),c.size));
            for(auto &e:out){
                if(c.index==76 && !e.mapped){
                    assert(!e.key && !e.dial && e.signalName==(e.pressed?L"Movink C ↓":L"Movink C ↑"));
                }else assert(e.mapped && !!e.key!=!!e.dial);
            }
        };
        assert(!wacom_panel::decode(s,out,c.id,nullptr,c.size));
        for(int report:{0x10,0x1e,0x1f,0x21,0xd2}){
            b[0]=report;
            assert(!wacom_panel::decode(s,out,c.id,frame.data(),c.size));
        }
        b[0]=0x11;
        for(auto id:{L"056A:0360",L"056A:0361",L"056A:0393",L"056A:03F8",L"056A:0374",L"28BD:0357"})
            assert(!wacom_panel::decode(s,out,id,frame.data(),c.size));
        assert(!wacom_panel::decode(s,out,c.id,frame.data(),43));
        int outside=c.index==38?4:c.index==118?6:8;
        for(int k=c.keys;k>0;--k){
            if(k>outside)b[3]=1u<<(k-outside-1);
            else b[1]=1u<<(k-1);
            feed(); assert(out.size()==1 && out[0].key==k && out[0].pressed);
            feed(); assert(out.empty());
            b[1]=b[3]=0;
            feed(); assert(out.size()==1 && out[0].key==k && !out[0].pressed);
            ++pairs;
        }
        if(c.index==76){
            b[1]=4;feed();
            assert(out.size()==1 && !out[0].mapped && !out[0].key && out[0].pressed);
            feed();assert(out.empty());
            b[1]=6;feed();assert(out.size()==1 && out[0].key==2 && out[0].mapped);
            b[1]=0xf0;feed();assert(out.empty());
            b[1]=2;feed();
            assert(out.size()==1 && !out[0].mapped && !out[0].key && !out[0].pressed);
            b[1]=0;feed();
            assert(out.size()==1 && out[0].mapped && out[0].key==2 && !out[0].pressed);
            continue;
        }
        if(c.index==190){
            b[1]=0x81;b[3]=1;b[4]=0xc2;feed();
            assert(out.size()==2 && out[0].key==1 && out[1].key==8);
            b[1]=0;feed();assert(out.size()==2);
            continue;
        }
        b[1]=1;b[3]=1;feed();
        assert(out.size()==2 && out[0].key==1 && out[1].key==outside+1);
        b[3]=128;feed();assert(out.empty());
        b[1]=b[3]=0;feed();assert(out.size()==2);
        if(ptk){
            b[4]=0x81;b[5]=0x7f;feed();
            assert(int(out.size())==c.dials && out[0].dial==1 && out[0].delta==1);
            if(c.dials==2)assert(out[1].dial==2 && out[1].delta==-1);
            b[4]=0xff;b[5]=1;feed();
            assert(int(out.size())==c.dials && out[0].dial==1 && out[0].delta==-1);
            if(c.dials==2)assert(out[1].dial==2 && out[1].delta==1);
            turns+=2*c.dials;
            b[4]=13;b[5]=0x73;feed();assert(out.empty());
            b[4]=12;b[5]=0x74;feed();
            assert(int(out.size())==c.dials && out[0].delta==12);
            if(c.dials==2)assert(out[1].delta==-12);
            turns+=c.dials;
        }else{
            const int sign=packet::View(c.id)==L"056A:03DC"?1:-1;
            b[4]=128+71;feed();assert(out.empty());
            b[4]=128;feed();assert(out.size()==1 && out[0].dial==1 && out[0].delta==sign);
            b[4]=128+71;feed();assert(out.size()==1 && out[0].delta==-sign);
            b[4]=128+35;feed();assert(out.empty());
            b[4]=0;feed();assert(out.empty());
            b[4]=128+12;feed();assert(out.empty());
            b[4]=128+72;feed();assert(out.empty());
            b[4]=128;feed();assert(out.empty());
            turns+=2;
        }
    }
    std::cout<<"PASS Cintiq Pro 16 descriptor and 8 key pairs, ambiguous Movink C. Wacom USB Intuos Pro, DTH-271 and Movink A/B "<<pairs<<" key pairs and "<<turns<<" dial movements, packet bounds, endpoint separation, wrap and lift\n";
}
