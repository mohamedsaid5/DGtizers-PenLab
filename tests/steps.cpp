// Deterministic replay of interactive steps. No USB device or existing settings are read.
#ifdef NDEBUG
#undef NDEBUG
#endif
#include "../core.h"
#include <cassert>
#include <iostream>

int main() {
    QTemporaryDir temp;
    assert(temp.isValid());
    storeDir = temp.path();
    assets = "assets";
    Catalog cat;
    cat.load();
    assert(cat.list.size() == 238);
    int remoteCount = 0, bundleCount = 0;
    for (const auto &m : cat.list) {
        remoteCount += m.remote();
        if (m.map.contains("companion")) {
            ++bundleCount;
            assert(!m.remote() && Session::applicable(Pressure,m));
            assert(!Session::applicable(Controls,m));
        }
        if (m.remote()) {
            assert(Session::applicable(Controls,m));
            assert(!Session::applicable(Pressure,m));
        }
    }
    assert(remoteCount == 7 && bundleCount == 11);
    assert(!cat.get(140).remote() && cat.get(236).remote());
    assert(!Session::applicable(Parallax,cat.get(0)));
    assert(!Session::applicable(Controls,cat.get(7))); // both explicit zeros
    assert(Session::applicable(Controls,cat.get(31))); // both unspecified
    int penProfiles=0;
    for(const auto &item:cat.list) {
        if(item.remote()||!item.knownPen())continue;
        ++penProfiles;
        assert(item.penSides()>=0 && item.penSides()<=3);
        assert(item.penTarget(0)&&item.penTarget(4)==item.hasTail());
        assert(item.penTarget(3)==item.thirdSwitch());
    }
    assert(cat.get(0).penSides()==1&&cat.get(0).hasTail());
    assert(cat.get(81).penSides()==1&&!cat.get(81).hasTail());
    assert(cat.get(29).penSides()==2&&!cat.get(29).hasTail());
    assert(cat.get(65).penSides()==3&&!cat.get(65).hasTail());
    assert(cat.get(135).penSides()==0&&!cat.get(135).hasTail());
    assert(cat.get(181).penSides()==2&&!cat.get(181).hasTail());
    assert(cat.get(42).penSides()==2&&cat.get(42).hasTail());
    assert(cat.get(39).penSides()==2&&cat.get(39).hasTail());
    assert(cat.get(38).penSides()==3&&!cat.get(38).hasTail());
    assert(cat.get(23).penSides()==2&&!cat.get(23).hasTail());
    auto configured=[&](int profile){
        Session pen;pen.running=true;pen.changeTask(PenKeys);
        pen.penOverride=profile;
        const auto item=pen.penModel(cat.get(29));
        assert(item.knownPen()&&item.customPen());
        assert(item.penSides()==(profile&3)&&item.hasTail()==bool(profile&4));
        assert(item.pen.isEmpty()==(profile!=2));
        Event tap;tap.pen=tap.raw=tap.contact=true;tap.maximum=8191;tap.value=400;
        pen.record(tap,.4,.6,true);tap.value=0;tap.contact=false;pen.record(tap,.4,.6,true);
        for(int i=1;i<=item.penSides();++i){
            assert(!pen.complete(PenKeys,item));
            Event key;key.pen=key.penButtonsOnly=true;
            key.side=i==1;key.side2=i==2;key.side3=i==3;
            pen.record(key,-1,-1,false);
            assert(pen.liveSide(i)&&pen.penDone(item,i)&&!pen.eraser);
            key.side=key.side2=key.side3=false;pen.record(key,-1,-1,false);
        }
        assert(pen.complete(PenKeys,item)!=item.hasTail());
        if(item.hasTail()){
            tap.eraser=tap.eraseModeOnly=tap.contact=true;tap.value=600;
            pen.record(tap,.4,.6,true);assert(!pen.eraser&&!pen.complete(PenKeys,item));
            tap.eraseModeOnly=false;tap.contact=false;tap.value=0;
            pen.record(tap,.4,.6,true);assert(!pen.eraser&&pen.rub);
            tap.contact=true;tap.value=200;pen.record(tap,.4,.6,true);
            assert(pen.eraser&&pen.penDone(item,4));
        }
        assert(pen.complete(PenKeys,item));
        if(!item.hasTail()){pen.eraser=true;assert(pen.penMismatch(item)&&!pen.complete(PenKeys,item));}
    };
    for(int profile=0;profile<8;++profile)configured(profile);
    Session unknown;unknown.tipSeen=unknown.side=unknown.side2=true;
    assert(!unknown.complete(PenKeys,Model{}));
    assert(!unknown.penModel(cat.get(0)).customPen());
    std::cout<<"PASS "<<penProfiles<<" catalog pen profiles, all 8 switch and rear eraser combinations, unknown and mismatch checks\n";
    auto model = cat.get(65); // Kamvas 13, Gen 3
    Session s;
    s.model = model.id;
    s.running = true;
    s.serial = "test";
    auto choose = [&](int t) {
        s.changeTask(t);
        for (bool arabic : {true,false}) {
            ar = arabic;
            assert(!s.hint(model).isEmpty());
        }
    };
    auto done = [&](int t) {
        auto p = s.progress(t, model);
        assert(p >= 0 && p <= 100);
        return p == 100 && s.complete(t, model);
    };
    for (int i = 0; i < Count; ++i) {
        choose(i);
        assert(s.progress(i,model) == 0);
    }
    Event e;
    e.pen = e.raw = true;
    e.maximum = 16383;
    auto sample = [&](int value, double x=.5, double y=.5, uint dt=5) {
        e.time += dt;
        e.contact = value > 0;
        e.value = value;
        s.record(e,x,y,true);
    };
    choose(Draw);
    e.side = true;
    for (int i = 0; i < 240; ++i) {
        e.tiltX = i < 100 ? -20 : 25;
        sample(80+i*60, .5+.4*std::sin(i*.04));
    }
    sample(0);
    e.side = false;
    e.tiltX = INT_MIN;
    assert(done(Draw) && s.rate() == 200);
    for (int i = 0; i < Count; ++i)
        if (i != Draw) assert(s.progress(i,model) == 0);

    choose(Pressure);
    sample(300); sample(11000);
    assert(!s.rose);
    sample(0); sample(12000); sample(0);
    assert(!done(Pressure)); // do not join two strokes
    sample(100); sample(4500); sample(12000);
    assert(s.rose && !done(Pressure));
    e.contact = false;
    e.value = 420;
    s.record(e,.5,.5,true);
    assert(s.lifted && !done(Pressure));
    sample(0);
    assert(done(Pressure) && !done(Curve));

    choose(Tilt);
    sample(0);
    assert(s.hover);
    e.tiltX = -9; sample(0);
    assert(!s.tiltLeft);
    e.tiltX = -15; sample(0);
    assert(!done(Tilt));
    e.tiltX = 25; sample(0);
    assert(done(Tilt));
    e.tiltX = INT_MIN;
    choose(PenKeys);
    sample(200);sample(0);
    e.side = true; sample(0); e.side=false;sample(0);
    e.side2 = true; sample(0);e.side2=false;sample(0);
    assert(!done(PenKeys));
    Model noEraser = model;
    noEraser.map["pen"] = Arr{.05,.2,.35,-1.};
    assert(s.complete(PenKeys,noEraser));
    e.eraser = true; e.eraseModeOnly=true;sample(0);
    assert(!done(PenKeys) && !s.eraser); // The fourth PW600L marker is a third button.
    e.eraser=e.eraseModeOnly=false;e.side3=true;sample(0);e.side3=false;sample(0);
    assert(done(PenKeys) && s.side3 && !s.eraser);
    e.side = e.side2 = e.eraser = false;

    choose(Jitter);
    for (int i=0;i<60;++i) sample(500,.5+.25*(i%2));
    assert(!done(Jitter));
    for (int i=0;i<50;++i) sample(500,.5+.001*(i%2));
    assert(done(Jitter) && s.jitter()>0.);
    choose(Coverage);
    sample(500,0,0); sample(500,1,1);
    assert(s.cells.size()==2);
    for (int y=0;y<6;++y) for (int x=0;x<8;++x) sample(500,x/7.,y/5.);
    assert(done(Coverage));
    for (int t : {Horizontal,Diagonal}) {
        choose(t);
        for (int i=0;i<100;++i) sample(500);
        assert(!done(t));
        sample(0);
        for (int i=0;i<=80;++i) sample(500,i/80.,.1);
        assert(!done(t));
        sample(0);
        for (int i=80;i>=0;--i) sample(500,i/80.,t==Diagonal?i/80.:.5);
        assert(done(t));
    }
    choose(Rate);
    e.time = UINT_MAX-10;
    for (int i=0;i<100;++i) sample(700,i/100.);
    assert(!done(Rate));
    sample(700,1.);
    assert(done(Rate) && s.stepRate()==200 && s.rateGaps==0);
    sample(400,.5,.5,75);
    assert(s.rateGaps==1 && s.stepDelay==75);
    choose(Photo);
    assert(!done(Photo));
    s.photoReviewed=true;
    assert(done(Photo));

    choose(Controls);
    // The display and the remote have different report layouts.
    Event k;
    k.key=1; k.pressed=true; k.mapped=true;
    k.reportId=L"28BD:0202"; k.reportLength=12;
    s.record(k,-1,-1,false);
    assert(s.unplaced==1 && !done(Controls));
    auto remote=cat.get(79);
    Session pad;
    pad.model=79;
    pad.changeTask(Controls);
    for (int key=1;key<=remote.keys;++key) {
        k.key=key;
        k.pressed=true;
        pad.record(k,-1,-1,false);
        assert(!pad.complete(Controls,remote));
        k.pressed=false;
        pad.record(k,-1,-1,false);
    }
    k.key=0; k.dial=1; k.delta=1;
    pad.record(k,-1,-1,false);
    assert(!pad.complete(Controls,remote));
    k.delta=-1;
    pad.record(k,-1,-1,false);
    assert(pad.complete(Controls,remote) && pad.result(remote)=="REVIEW");
    pad.restartTask();
    assert(pad.progress(Controls,remote)==0 && pad.up.isEmpty() && pad.dir.isEmpty());
    k.key=1; k.dial=k.delta=0; k.pressed=true;
    pad.record(k,-1,-1,false);
    assert(pad.down.contains(1));
    pad.changeTask(Photo);
    k.pressed=false;
    pad.record(k,-1,-1,false);
    pad.changeTask(Controls);
    assert(pad.up.isEmpty() && pad.down.isEmpty());

    choose(Parallax);
    for (int i=0;i<5;++i) {
        auto pt=Session::target(i);
        sample(300,pt.x(),pt.y());
    }
    assert(s.parallax==1); // four additional contacts were the same held stroke
    for (int i=1;i<5;++i) {
        auto pt=Session::target(i);
        sample(0); sample(300,pt.x(),pt.y());
    }
    assert(done(Parallax));

    choose(Touch);
    Event finger;
    finger.touch = finger.contact = true;
    finger.pointerId = 5;
    s.record(finger,.2,.8,false);
    s.record(finger,.4,.6,false);
    assert(s.touchPoints.size()==1 && s.touchPoints.value(5)==QPointF(.4,.6));
    finger.pointerId = 6;
    s.record(finger,-1,.5,false);
    assert(!done(Touch));
    s.record(finger,.5,.5,false);
    assert(done(Touch));
    finger.cancelled=true;
    s.record(finger,.5,.5,false);
    assert(s.touchPoints.size()==1 && s.touchPoints.contains(5));
    choose(Palm);
    assert(s.touchPoints.isEmpty());
    sample(600,.1); sample(600,.6);
    assert(s.palmDrawn && !done(Palm));
    s.palmReviewed=s.palmStray=true;
    assert(done(Palm) && s.result(model)=="REVIEW");

    choose(Stress);
    for (int i=0;i<100;++i) sample(600,.5,.5,10);
    assert(s.stress==0);
    sample(600,.6,.5,1000);
    assert(s.stress==0);
    for(int i=0;i<6000;++i) sample(600,.1+.4*(i%2),.5,10);
    assert(done(Stress) && s.stress==60000);

    choose(Curve);
    assert(s.curveTrace.isEmpty());
    for (int i=0;i<15;++i) sample(200+i);
    assert(!done(Curve)); // almost constant signal
    sample(11000);
    assert(done(Curve));
    // Retry exactly one step. Preserve the selected device and every other completed exercise.
    for(int i=0;i<Count;++i) {
        auto retry=s;
        retry.changeTask(i);
        retry.restartTask();
        assert(retry.model==s.model && retry.serial==s.serial && retry.running && retry.dirty);
        assert(retry.progress(i,model)==0);
        for (int j=0;j<Count;++j)
            if (j!=i) assert(retry.progress(j,model)==s.progress(j,model));
    }
    e.raw=false; e.maximum=1024;
    sample(500);
    assert(!done(Pressure) && !done(Curve) && done(Coverage));
    std::cout<<"PASS 17 guided exercises, independent retries, device-specific control events, pressure sources, touch tracking, 11 bundles and 7 controllers\n";
}
