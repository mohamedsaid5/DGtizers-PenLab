#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#define main penlab_product_main
#include "../main.cpp"
#undef main
int main(int argc,char **argv){
    QApplication app(argc,argv); demo=true;
    QTemporaryDir dir;assert(dir.isValid());storeDir=dir.path();assets="assets";
    using namespace usbcheck;
    Snapshot present{true,{L"demo"}};
    UsbCheckState s;s.read=[&]{return present;};s.chosen=true;s.selected="demo";
    assert(s.begin("test",false));s.timer.stop();
    Event e;e.pen=true;e.contact=true;e.value=300;e.maximum=8191;
    s.receive("other",e);assert(s.last().stream.packets==0);
    for(int ms:{0,10,20,30,125}){e.time=ms;s.receive("demo",e);}
    assert(s.last().stream.gapCount==1&&s.last().stream.maxPause==95);
    s.runs.back().edge(8111,false);s.runs.back().edge(8120,true);
    for(int ms=250;ms<=30000;ms+=250)s.sampleAt(ms,present);
    assert(s.last().drops==1&&s.last().returns==1);
    auto trial=s.report()["trials"].toArray().first().toObject();
    assert(trial["phases"].toArray()[1].toObject()["usbDrops"].toInt()==1);
    assert(trial["maxPenGapMs"].toInt()==95);
    Session a;a.running=true;a.changeTask(PenKeys);
    Event side;side.pen=side.penButtonsOnly=side.side2=true;
    a.record(side,-1,-1,false);
    e.genericBarrel=e.side=true;a.record(e,.2,.3,true);
    assert(a.side2&&!a.side&&!a.tipSeen&&!a.nibLive());
    side.side2=false;side.eraser=true;a.record(side,-1,-1,false);
    e.side=false;a.record(e,.2,.3,true);
    assert(a.eraser&&!a.tipSeen&&a.probe.rubber.count==1);
    assert(s.readable().contains("8111 ms")&&s.readable().contains("95 ms"));
    a.probe.trial.begin(inspection::Rubber);
    for(int i=0;i<20;i++){e.time+=9;a.record(e,-1,-1,false);}
    assert(a.probe.trial.complete()&&a.probe.rubber.count==21);
    Stream live;
    for(int j=0;j<6;j++)live.receive(j*5,j*5,true);
    assert(!live.pendingGap(80)&&live.pendingGap(130)==105);
    live.receive(145,145,false);
    assert(!live.pendingGap(600)&&!live.gapCount);
    Lab l;l.rescan.stop();l.resize(1440,870);l.show();l.activateWindow();
    auto flush=[](){for(int i=0;i<5;i++)qApp->processEvents();};
    auto snap=[&](S name){
        flush();auto path=qEnvironmentVariable("LAB_SHOTS");
        if(!path.isEmpty())assert(l.grab().save(path+"/v140-"+name+".png"));
    };
    Device d;d.key=L"XPP";d.name=L"XP-Pen Star G960S Plus";d.vidpid=L"28BD:0918";
    d.pen=d.usb=d.direct=d.ink=d.candidate=true;
    l.devices["XPP"]=d;l.populate();flush();
    l.allSwitch->click();l.selectTask(PenKeys);l.start->click();flush();
    auto &session=l.now();
    assert(l.howTo->text().contains("On")&&session.running);
    l.howTo->click();flush();assert(l.howTo->text().contains("Off")&&session.running);
    l.howTo->click();flush();assert(l.howTo->isChecked());
    l.foldSidebar(false);snap("pen");
    l.openDiagnostics(3);snap("advanced-en");
    for(int i=0;i<inspection::Exercises;++i){
        assert(!inspection::prepare(i).isEmpty());
        if(!l.exerciseAvailable(i,l.model()))continue;
        l.launch(inspection::target(i),i);flush();
        assert(session.probe.trial.id==i&&l.trialRow->isVisible()&&!l.trialAction->text().isEmpty());
        if(i==inspection::Fast)snap("speed");
        if(i==inspection::Activation){
            for(int j=0;j<3;j++){
                Event e;e.pen=true;e.contact=true;e.value=50;e.maximum=8191;
                session.record(e,.3,.3,false);e.contact=false;e.value=0;session.record(e,.3,.3,false);
            }
            l.refreshMetrics();flush();
            assert(l.trialNext->isVisible());l.trialNext->click();flush();
            assert(session.probe.trial.id==inspection::Release);
        }
        l.advanceStep();flush();assert(l.page==7&&l.diagnosticTab==3);
    }
    l.launch(Draw);flush();
    Event stroke;stroke.pen=stroke.contact=true;stroke.maximum=8191;
    for(int i=0;i<601;i++){
        double t=i/600.;stroke.value=300+int(7500*std::sin(3.14159265*t));stroke.time=i*6+100;
        session.record(stroke,.07+.86*t,.5-.24*std::sin(18*t),false);
    }
    l.refreshMetrics();snap("drawing");
    l.pref.setValue("ar",true);l.pref.setValue("dark",true);l.rebuild();flush();
    assert(l.howTo->text().contains("شغّال"));
    l.foldSidebar(false);snap("drawing-ar");
    Device xs=d;xs.name=L"XPPen Deco Fun XS (Black)";xs.key=L"XS";xs.vidpid=L"28BD:0930";
    l.devices["XS"]=xs;l.populate();
    l.resize(1600,900);l.go(4);snap("status");
    l.devices.remove("XS");l.populate();l.resize(1440,870);
    l.launch(Coverage);flush();session.gridMode=0;
    for(int i=0;i<48;++i)session.cells.insert(i);
    for(int i=0;i<12;++i)session.physicalCells[0].insert(i+16);
    l.openDiagnostics(0);flush();
    for(auto scroll:l.diagnosticBody->findChildren<QScrollArea*>())if(scroll->findChild<QWidget*>("drawing-grid")){
        auto bar=scroll->verticalScrollBar();bar->setValue(bar->maximum());
    }
    snap("coverage");
    auto g=l.diagnosticBody->findChild<QWidget*>("drawing-grid");
    assert(g&&static_cast<inspection::MapWidget*>(g)->grid.cells.size()==48);
    assert(l.diagnosticBody->findChild<QWidget*>("physical-grid"));
    l.openDiagnostics(3);snap("advanced");
    l.usb.read=[](){return Snapshot{true,{L"XPP"}};};l.go(6);flush();
    l.usbPage->findChild<QPushButton*>("primary")->click();l.usb.timer.stop();
    assert(l.usb.running());{
        for(int t=250;t<=11500;t+=250){
            if(t==9250){l.usb.runs.back().edge(9120,false);l.usb.runs.back().edge(9210,true);}
            l.usb.sampleAt(t,Snapshot{true,{L"XPP"}});
            for(int j=0;j<25;j++)if(t!=8750||j>8)l.usb.runs.back().stream.receive(t-250+j*10,t-250+j*10,true);
        }
        l.usbPage->sync();snap("usb");l.usb.stop();
    }
    l.go(2);flush();
    if(l.gallery)for(int t=0;t<=16;t++){
        auto bar=l.gallery->verticalScrollBar();bar->setValue(t*bar->maximum()/16);flush();
    }
    qInfo()<<"PASS passive control routing, eraser fusion, sub-poll USB and timed data gaps";
}
