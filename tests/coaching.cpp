// Run with Qt's offscreen backend. No workstation, service or device is used.
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#define main penlab_product_main
#include "../main.cpp"
#undef main

int main(int argc,char **argv){
    QApplication app(argc,argv);app.setStyle("Fusion");
    demo=true;
    QTemporaryDir temp;assert(temp.isValid());
    assets=QDir::currentPath()+"/assets";storeDir=temp.path();
    Lab l;l.rescan.stop();l.resize(1280,740);l.show();
    auto flush=[](){for(int i=0;i<4;i++)qApp->processEvents();};
    auto snap=[&](const S &name){
        flush();S dir=qEnvironmentVariable("LAB_SHOTS");
        if(!dir.isEmpty())assert(l.grab().save(dir+"/coach-"+name+".png"));
    };
    l.go(6);
    assert(l.usbPage&&l.usbPage->isVisible());
    snap("usb-empty");
    l.go(0);
    Device d;d.usb=d.direct=d.ink=d.pen=d.candidate=true;
    d.name=L"Huion Inspiroy Frego M";d.vidpid=L"256C:2012";d.key=L"USB\\VID_256C&PID_2012\\TEST";
    auto k=str(d.key);
    l.devices[k]=d;l.populate();assert(l.model().id==29&&!l.now().ambig);
    l.basicSwitch->click();
    l.start->click();
    assert(l.now().running);
    auto &a=l.now();
    for(bool rtl:{false,true}) {
        l.pref.setValue("ar",rtl);l.pref.setValue("dark",rtl);l.rebuild();l.allSwitch->click();
        for(int i=0;i<Count;i++){
            l.selectTask(i);flush();
            assert(!instructionsFor(a,l.model()).isEmpty());
            assert(!l.directions->text().isEmpty());
            l.example->grab();assert(!a.dirty&&!a.samples);
            if(rtl)snap("lesson-"+n(i));
        }
    }
    l.basicSwitch->click();l.selectTask(Controls);
    assert(l.tryPen->isVisible()&&!Session::applicable(Controls,l.model()));
    snap("no-keys");l.tryPen->click();assert(a.task==PenKeys);
    Event e;e.pen=e.raw=true;e.maximum=8191;e.value=0;
    auto sample=[&](double x,double y,int v,uint dt=8u){
        e.time+=dt;e.contact=v>0;e.value=v;a.record(e,x,y,true);
    };
    sample(.5,.5,300);sample(.5,.5,0);
    assert(a.tipSeen&&!a.eraser&&!a.side2);
    e.eraser=e.eraseModeOnly=true;sample(.5,.5,0);
    assert(!a.eraser&&!a.side2&&!a.rub&&a.eraseModeSeen);
    e.eraser=e.eraseModeOnly=false;
    e.side=true;sample(.5,.5,0);
    e.side=false;sample(.5,.5,0);
    l.refreshMetrics();snap("pen");
    Event extra;extra.pen=extra.penButtonsOnly=extra.side2=true;
    auto samples=a.samples;
    a.record(extra,-1,-1,false);
    assert(a.side2&&a.b2&&a.samples==samples&&a.current==0&&!a.eraser);
    sample(.5,.5,0);assert(a.b2);
    extra.side2=false;a.record(extra,-1,-1,false);assert(!a.b2&&a.side2);
    assert(a.complete(PenKeys,l.model()));
    l.selectTask(Draw);
    for(int i=0;i<20;i++){sample(.1,.1,100);sample(.2,.2,200);sample(.2,.2,0);}
    assert(!a.complete(Draw,l.model()));
    l.refreshMetrics();snap("short");
    for(int i=0;i<=100;i++) sample(.5+.41*std::cos(i*.063),.5+.3*std::sin(i*.063),3500);
    assert(a.complete(Draw,l.model()));
    l.selectTask(Coverage);l.density->setCurrentIndex(1);
    for(int y=0;y<12;++y)for(int x=0;x<16;++x)sample(x/15.,y/11.,1000);
    assert(a.complete(Coverage,l.model())&&a.medium.size()==192);
    l.density->setCurrentIndex(2);assert(a.gridSize()==768&&!a.complete(Coverage,l.model()));
    l.refreshMetrics();snap("fine");
    l.full(true);flush();assert(l.focusMode&&!l.focusBar->isVisible());
    l.full(false);l.resize(980,600);l.pref.setValue("ar",false);l.pref.setValue("dark",false);l.rebuild();
    assert(a.gridMode==2&&a.gridHits().size()==192);
    for(int y=0;y<24;++y)for(int x=0;x<32;++x)sample(x/31.,y/23.,2000);
    assert(a.complete(Coverage,l.model())&&l.snapshot()["gridCovered"].toInt()==768);
    assert(l.snapshot()["coverageBitmap"].toString().count('1')==768);
    assert(l.formatReport(l.snapshot()).contains("data:image/png"));
    // Every applicable basic check matters. A successful repeat with a
    // different cable must not silently erase a previous disconnect.
    a.zero=true;
    assert(a.result(l.model())=="REVIEW");
    a.hover=a.tiltLeft=a.tiltRight=true;
    assert(a.result(l.model())=="PASS");
    auto &usb=l.usb;
    usb.revision=a.usbRevisionAtReset+1;
    usb.runs.resize(2);
    usb.runs[0].key=usb.runs[1].key=d.key;
    usb.runs[0].result=usbcheck::Result::interrupted;
    usb.runs[1].result=usbcheck::Result::stable;
    usb.dates.resize(2);usb.ids.resize(2);
    assert(l.snapshot()["result"].toString()=="REVIEW");
    l.resultPage();
    l.setReviewNote("Sample fault");
    assert(l.reviewSnapshot["result"].toString()=="FAIL");
    l.setReviewNote("");
    assert(l.reviewSnapshot["result"].toString()=="REVIEW");
    l.go(0);
    a.usbRevisionAtReset=usb.revision;
    assert(!l.snapshot().contains("usbCheck"));
    usb.reset();
    l.selectTask(Draw);l.redoStep();snap("draw");
    l.howTo->click();assert(!l.example->isVisible());
    l.howTo->click();assert(l.example->isVisible());
    l.go(6);snap("usb-small");assert(l.usbPage->isVisible());
    l.go(0);
    l.resize(1344,760);l.selectTask(Pressure);snap("pressure");
    l.go(4);snap("device-status");
    l.go(0);l.selectTask(PenKeys);l.redoStep();snap("pen-en");
    l.pref.setValue("fold",false);l.resize(820,568);l.rebuild();snap("compact");
    assert(l.width()==820&&l.height()==568);
    l.resize(1366,768);
    d.name=L"Kamvas 16 Gen 3";d.key=L"B";d.vidpid=L"256C:2009";d.firmware=L"HUION_M22D_001";
    l.devices["B"]=d;l.populate();l.selectDevice("B");l.deviceList->setCurrentIndex(l.deviceList->findData("B"));
    assert(l.model().id==51&&!l.now().ambig&&l.model().thirdSwitch());
    l.selectTask(Controls);l.beginEnd();
    Event pad;pad.signalName=L"Tablet shortcut";pad.pressed=true;l.now().control(pad);
    assert(l.now().unplaced==1&&l.now().up.isEmpty()&&!l.now().complete(Controls,l.model()));
    l.refreshMetrics();snap("unplaced");
    pad.mapped=true;pad.reportId=d.vidpid;pad.reportLength=14;pad.reportTag=L"M22D";pad.signalName=L"Huion";
    pad.key=2;l.now().control(pad);pad.pressed=false;l.now().control(pad);
    pad.key=0;pad.dial=2;pad.delta=1;l.now().control(pad);
    assert(l.now().up.contains(2)&&l.now().dir.value(2)==1&&!l.now().dir.contains(1));
    l.refreshMetrics();snap("mapped");
    l.pref.setValue("ar",true);l.pref.setValue("dark",false);l.rebuild();
    l.selectTask(Controls);snap("keys-ar");
    l.selectTask(Parallax);snap("parallax");
    l.go(6);snap("usb-ar");
    l.go(0);l.selectTask(PenKeys);snap("three-buttons");
    d.name=L"XPPen Star G960S Plus";d.key=L"XP";d.vidpid=L"28BD:0918";d.firmware.clear();
    l.devices["XP"]=d;l.populate();l.selectDevice("XP");
    l.deviceList->setCurrentIndex(l.deviceList->findData("XP"));
    l.selectTask(PenKeys);l.start->click();flush();
    assert(l.now().running&&l.model().id==0&&l.model().penSides()==1&&l.model().hasTail());
    assert(instructionsFor(l.now(),l.model()).size()==3);
    assert(l.penLayoutChoice->isVisible()&&l.penLayoutChoice->currentIndex()==0);
    snap("g960s-plus");
    auto profile=[&](int choice){
        l.penLayoutChoice->setCurrentIndex(choice+1);
        l.penLayoutChoice->activated(choice+1);flush();
        const auto m=l.model();
        assert(l.now().penOverride==choice&&m.customPen()==(choice>=0));
        assert(l.canvas->model.penLayout()==m.penLayout());
        assert(instructionsFor(l.now(),m).size()==1+m.penSides()+int(m.hasTail()));
        const auto report=l.snapshot();
        assert(report["penSides"].toInt(-1)==m.penSides());
        assert(report["penTail"].toBool()==m.hasTail()&&report["penChoice"].toBool()==m.customPen());
        assert(!l.now().side&&!l.now().tipSeen&&!l.now().eraser);
        if(choice==7||choice==0)snap("layout-"+n(choice));
    };
    for(int profileId=0;profileId<8;++profileId)profile(profileId);
    profile(-1);assert(l.model().penSides()==1&&l.model().hasTail());
    assert(l.sessions["B"].penOverride==-1);
    qInfo()<<"PASS G960S Plus, 8 pen configurations, automatic restore, reports and session isolation";
    qInfo()<<"PASS bilingual coach, Frego second switch, interrupted drawing, dense coverage, USB, GS1563 and fallback";
}
