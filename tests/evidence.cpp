// Exercise the same state machines that receive production events.
#ifdef NDEBUG
#undef NDEBUG
#endif
#include "../core.h"
#include "../findings.h"
#include <cassert>
int main(){
    using namespace inspection;
    Event pen;pen.pen=pen.raw=true;pen.maximum=1000;
    Evidence p;auto &t=p.trial;
    auto input=[&](int value,int dt=5,double x=.5,double y=.5,bool contact=true){
        pen.time+=dt;pen.value=value;pen.contact=contact;pen.x=x;pen.y=y;
        t.sample(pen,x,y,value/1000.,65,35);
    };
    auto lift=[&]{input(0,5,.5,.5,false);};
    auto finish=[&](){assert(!t.feedback().isEmpty()&&t.complete()&&t.pct()==100);p.finish();};
    t.begin(Activation);
    for(int i=0;i<3;++i){input(0);input(5+i);input(45);assert(t.value==i);lift();}
    assert(t.lowest==5&&t.highest==7);finish();
    t.begin(Release);
    for(int i=0;i<2;++i){input(70);lift();}
    input(60);input(40,5,.6,.6,false);input(38,200,.6,.6,false);
    assert(t.alerts==1);finish();
    t.begin(Spike);
    for(int i=0;i<100;++i)input(i==20?950:250);
    assert(t.alerts==1);finish();
    t.begin(Ramp);for(int i=0;i<8;++i)input(10+110*i);assert(!t.alerts);finish();
    t.begin(Hover);input(5);assert(!t.value);
    for(int i=0;i<50;++i)input(0,4,.5+i*.0001,.7,false);
    assert(t.highest==49);finish();
    t.begin(Ghost);lift();input(0,5100,.5,.6,false);assert(!t.complete());
    for(int i=0;i<51;++i)input(i==10?20:0,100,.5,.5,i==10);
    assert(t.alerts==1);finish();
    t.begin(Edge);input(25,5,.5,.5);assert(t.value==0);input(25,5,0,1);input(25,5,1,0);finish();
    t.begin(Slow);for(int i=0;i<=60;++i)input(95,50,.02+.96*i/60);finish();
    t.begin(Fast);for(int i=0;i<3;++i){input(45,5,.1);input(75,10,.5);input(65,20,.9);lift();}finish();
    t.begin(Bounce);Event k;k.key=1;k.pressed=true;
    p.signal(k,false,false,false);assert(!t.key&&!t.value&&p.signalLog.isEmpty());
    p.capture=true;
    for(int i=0;i<5;++i){
        k.time+=i==2?12:540;k.pressed=true;p.signal(k,true,false,false);
        p.signal(k,true,true,false);k.time+=50;k.pressed=false;p.signal(k,true,true,false);
    }
    assert(t.alerts==1&&p.repeatedKeys==1&&p.duplicateDown==5&&p.clicks[1]==5);finish();
    for(int i=0;i<300;++i)p.signal(k,false,false,false);
    assert(p.signalLog.size()==256);
    t.begin(Freeze);input(200);input(201,10,.4);assert(!t.checkSilence(1199)&&t.checkSilence(1200)&&!t.checkSilence(1210));
    input(201,1400,.3);for(int i=0;i<101;++i)input(200,50,i%2?.25:.75);
    assert(t.highest==1400&&t.alerts==1);finish();
    t.begin(Rubber);pen.eraser=true;pen.eraseModeOnly=true;input(520);pen.eraseModeOnly=false;pen.side2=true;input(400);
    assert(!t.value);pen.side2=false;
    for(int i=0;i<20;++i)input(20+i*10);
    assert(t.lowest==20&&t.highest==210);finish();
    assert(p.runs.size()==Exercises&&p.json()["exercises"].toObject().size()==Exercises);
    Session a;auto &probe=a.probe;auto send=[&](double x=.3,bool raw=true){
        pen.time+=100;pen.x=raw?x:-1;pen.y=raw?.1:-1;probe.input(pen,x,.1,raw,Draw,a.continuity);
    };
    send();assert(probe.rubber.peak==210&&!probe.nib.count);
    pen.eraser=false;pen.value=125;
    send();send();send();assert(probe.surface.covered==1&&!probe.surface.repeated);
    send(.3,false);send();assert(!probe.surface.repeated);
    send();assert(probe.surface.repeated==1&&probe.window.covered==1);
    auto findings=analyze(a,Model{},false);assert(findings.front().level==3);
    pen.value=1024;send();assert(probe.nib.peak==125&&probe.invalid==1);
    pen.maximum=16383;pen.value=15555;send(1);
    assert(probe.changes==1&&probe.nib.count==1&&probe.nib.first==15555&&probe.nib.avg()==15555);
    assert(!probe.rubber.count&&!probe.window.covered&&probe.surface.covered==1);
    pen.raw=false;pen.maximum=1024;pen.value=700;send();
    assert(probe.changes==2&&probe.source=="Windows Ink"&&probe.nib.peak==700);
    pen.signalName=L"WinTab";send();assert(probe.changes==3&&probe.source=="WinTab");
    qInfo()<<"PASS 12 guided exercises, 2 coordinate spaces, repeat rules, silence, button evidence, 3 input sources and separate eraser values";
}
