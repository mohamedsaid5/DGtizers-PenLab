#ifdef NDEBUG
#undef NDEBUG
#endif
#include "../surface.h"
#include "../coach.h"
#include "../pad_packets.h"
#include <cassert>
int main(int argc,char **argv){
    QApplication app(argc,argv);QTemporaryDir tmp;assert(tmp.isValid());
    storeDir=tmp.path();assets="assets";Catalog cat;cat.load();
    {
        Device q;q.vidpid=L"28BD:2901";bool ambiguous=true;
        assert(cat.identify(q,ambiguous)==130 && !ambiguous);
        Event qe;qe.reportId=q.vidpid;qe.reportLength=12;qe.key=1;qe.mapped=true;
        assert(selectedReportModel(qe,q)<0);
        const auto v2=cat.get(11),old=cat.get(125);
        assert(v2.map["pts"]==old.map["pts"] && QImage(v2.layout)==QImage(old.layout));
        Session vk;vk.running=true;vk.task=Controls;vk.model=11;vk.identity.vidpid=L"2FEB:0005";
        Event e;e.mapped=e.pressed=true;e.reportId=vk.identity.vidpid;e.reportLength=13;e.key=1;
        vk.identity.name=L"VEIKK VK640";vk.control(e);assert(vk.verifiedLayout<0);
        vk.identity.hardware=L"VEIKK VK640 V2";vk.control(e);assert(vk.verifiedLayout==11);
        e.pressed=false;vk.control(e);assert(vk.up.contains(1));
        e.key=2;e.pressed=true;e.reportLength=9;vk.control(e);assert(!vk.seen.contains(2));
    }
    for(auto pair:sensor::packet::panelAliases){
        if(pair.actual!=42&&pair.actual!=117)continue;
        auto m=cat.get(pair.actual),p=cat.get(pair.selected);
        assert(m.map["pts"]==p.map["pts"] && QImage(m.layout)==QImage(p.layout));
    }
    {
        auto k=cat.get(232);assert(k.keys==11 && k.dials==2 && !k.position());
        assert(k.map["pts"].toArray().size()==13);
        bool amb=false;Device d;d.name=L"DigiDraw KDial K30";
        assert(cat.identify(d,amb)==232 && !amb);
        d.name=L"Huion Inspiroy 2 S";d.firmware=L"HUION_T253_230512";d.vidpid=L"256C:0066";
        assert(cat.identify(d,amb)==26 && !amb);
    }
    for(int row:{10,14}){
        Model m=cat.get(row);
        Session a;a.running=true;a.task=Controls;a.model=row;
        a.identity.firmware=row==10?L"TURING_T252_01":L"TURING_T251_03";
        bool ambiguous=false;assert(cat.identify(a.identity,ambiguous)==row&&!ambiguous);
        Event e;e.pen=true;e.contact=true;e.pointerId=73;
        auto tap=[&](){e.contact=true;a.penTap(m,e);e.contact=false;a.penTap(m,e);};
        e.x=.1;e.y=.8;tap();assert(a.tapped.isEmpty());
        e.x=e.y=-1;e.screenX=1;e.screenY=1;tap();assert(a.tapped.isEmpty());
        e.y=.025;e.x=.1;a.ambig=true;tap();a.ambig=false;
        e.eraser=true;tap();e.eraser=false;
        e.contact=true;a.penTap(m,e);e.x=.8;a.penTap(m,e);e.contact=false;a.penTap(m,e);
        assert(a.tapped.isEmpty());
        for(int k=m.keys;k>0;--k){
            e.contact=true;e.x=(k-.5)/m.keys;a.penTap(m,e);assert(a.tapHeld==k);
            e.contact=false;a.penTap(m,e);assert(a.tapped.contains(k));
        }
        assert(a.tapped.size()==m.keys && a.seen.isEmpty() && a.up.isEmpty() &&
               a.verifiedLayout<0 && !a.complete(Controls,m) && !a.hardwareTransitions);
        assert(instructionsFor(a,m).size()==3);
        Surface p;p.s=&a;p.model=m;p.resize(960,550);p.show();
        if(qEnvironmentVariableIsSet("LAB_SHOTS"))
            assert(p.grab().save(qEnvironmentVariable("LAB_SHOTS")+"/pen-tap-"+n(row)+".png"));
        a.restartTask();assert(!a.tapHeld && a.tapped.isEmpty());
        a.identity.firmware=L"TURING_T253";tap();assert(a.tapped.isEmpty());
    }
    using namespace sensor::packet;
    const View id=L"2FEB:000B"; const auto *pr=identify(id,13,L"");assert(pr);
    State s;List out;Byte b[13]={2,0x42,3,1,2};
    auto turn=[&](int n=13){out.clear();sensor::pad::auxiliary(s,out,id,pr,b,n,L"");};
    turn();assert(out.size()==1 && out[0].mapped && out[0].dial==1 && out[0].delta==1);
    b[4]=1;turn();assert(out.size()==1&&out[0].delta==-1);
    turn(12);assert(out.empty());b[4]=3;turn();assert(out.empty());
    b[4]=1;b[3]=0;turn();assert(out.empty());b[3]=1;b[1]=0x43;turn();assert(out.empty());
    b[1]=0x42;assert(!sensor::pad::auxiliary(s,out,L"2FEB:0005",pr,b,13,L"")&&out.empty());
    qInfo()<<"PASS DigiDraw 26 positions, separate zone/shortcut evidence, bad input, VEIKK VO1060 wheel and Wacom aliases";
}
