// Native Qt replay only. Uses no user installation or tablet.
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#define main test_only_app
#include "../main.cpp"
#undef main
int main(int argc,char **argv){
    QApplication app(argc,argv);app.setStyle("Fusion");
    QTemporaryDir tmp;assert(tmp.isValid());demo=true;assets=QDir::currentPath()+"/assets";storeDir=tmp.path();
    Lab l;l.rescan.stop();l.resize(1280,750);l.show();
    auto shot=[&](S name){
        for(int i=0;i<4;++i)app.processEvents();
        auto dir=qEnvironmentVariable("LAB_SHOTS");
        if(!dir.isEmpty())assert(l.grab().save(dir+"/"+name+".png"));
    };
    Device d;d.usb=d.pen=d.candidate=d.ink=d.direct=true;d.vidpid=L"256C:2012";
    d.key=L"mock1";d.name=L"Huion Inspiroy Frego M";
    l.devices["mock1"]=d;l.populate();l.basicSwitch->click();l.start->click();l.selectTask(Draw);
    assert(l.tracePen->isVisible());l.tracePen->click();
    auto &s=l.now();assert(s.running&&s.task==Dropouts&&l.extra&&l.tasks->count()==Count);
    Event e;e.pen=e.raw=true;e.maximum=8191;e.time=UINT_MAX-512;
    auto send=[&](double x,double y,bool touch=true,int ms=10,bool raw=true){
        e.time+=ms;e.contact=touch;e.value=touch?2100:0;
        s.record(e,x,y,raw);l.canvas->update();
    };
    auto &c=s.continuity;
    auto sweep=[&](int count,int badRow){
        for(int k=0;k<count;++k){
            int old=c.lines;double y=(c.row()+.5)/6.;bool reverse=c.reverse();
            for(int i=0;i<120;++i){
                int sample=reverse?119-i:i;
                if(old%6==badRow&&sample>=45&&sample<62)continue;
                send((sample+.5)/120.,y,true,old%6==badRow && sample==(reverse?44:62)?160:8);
            }
            assert(c.lines==old+1);
            send(.5,y,false);
        }
        l.refreshMetrics();
    };
    // A tap in the middle, hover, short jumps or accidental clicks cannot finish rows.
    send(.5,.05);send(.6,.05,false);send(.02,.06);send(.98,.06, true,2);
    assert(!c.lines && c.delayed && !c.flagged());send(.2,.06,false);
    send(.02,.08);send(.15,.08);send(.16,.08,false);send(.2,.08);
    assert(c.flagged()&&c.pass[0].breaks==1);
    s.endStroke();assert(!c.flagged()&&!c.pass[0].breaks);
    for(int i=0;i<96;++i)send((i+.5)/120.,.08);
    send(.81,.08,false);l.refreshMetrics();assert(l.shortRow->isVisible());
    l.shortRow->click();assert(c.lines==1&&c.flagged()&&c.pass[0].partialRows==1);
    assert(c.pass[0].suspect.contains(11));
    l.redoStep();
    sweep(3,2);shot("pen-dropouts-start");sweep(9,2);
    assert(c.done()&&c.repeated(0).contains(2*12+5)&&!s.complete(Coverage,l.model()));
    assert(s.result(l.model())=="REVIEW"&&s.complete(Dropouts,l.model()));
    auto report=l.snapshot();assert(report["continuity"].toObject()["repeatA"].toInt()>0);
    assert(l.formatReport(report).contains("C6"));
    assert(l.comparePen->isVisible());
    l.pref.setValue("ar",true);l.pref.setValue("dark",true);l.rebuild();
    l.selectTask(Dropouts);shot("pen-dropouts-review");
    l.comparePen->click();assert(c.comparing&&!c.done());
    sweep(12,-1);assert(c.done()&&!c.compare()&&c.assessment().contains("الأول"));
    assert(l.snapshot()["continuity"].toObject()["overlap"].toInt()==0);
    shot("pen-dropouts-compare");
    l.redoStep();assert(!c.hasData()&&!c.lines&&!c.comparing);
    sweep(12,1);l.comparePen->click();sweep(12,1);
    assert(c.done()&&c.assessment().contains("القلمين"));
    assert(l.snapshot()["continuity"].toObject()["overlap"].toInt()>0);
    l.redoStep();sweep(1,-1);
    send(.03,.25,true,10,false);assert(c.changed&&c.lines==0);
    l.redoStep();sweep(12,-1);assert(c.done()&&!c.flagged());
    l.redoStep();l.resize(830,573);l.selectTask(Dropouts);shot("pen-dropouts-compact");
    l.full(true);shot("pen-dropouts-full");l.full(false);
    Device bosto;
    bosto.key=L"usb2";bosto.vidpid=L"0ED1:7821";bosto.name=L"T0640 V14 00 1225";
    bosto.usb=bosto.candidate=bosto.driverProblem=true;
    sensor::packet::noteBosto(bosto);
    l.devices["usb2"]=bosto;l.populate();l.selectDevice("usb2");
    l.selectTask(Controls);l.start->click();l.refreshMetrics();
    assert(l.now().ambig&&l.model().id<0&&l.helpDriver->isVisible());
    assert(!l.deviceList->currentText().contains("16HD"));
    shot("bosto-signals-compact");
    l.resize(1260,745);shot("bosto-keys-ar");
    Event key;key.signalName=L"BOSTO · signal ↓";key.pressed=true;
    l.now().control(key);l.refreshMetrics();
    assert(l.now().unplaced==1 && !l.now().complete(Controls,l.model()));
    l.redoStep();
    l.resize(830,573);l.helpDriver->click();
    assert(l.page==4&&l.vendorHelp->isVisible());
    assert(l.inventory->toPlainText().contains("T640KD"));
    auto details=l.activeDriverHints();assert(details.maker=="BOSTO"&&details.needsReview&&details.website.startsWith("https://www.bostotablet.com/"));
    shot("bosto-state-compact");
    l.resize(1260,745);shot("bosto-state-ar");
    l.pref.setValue("ar",false);l.pref.setValue("dark",false);l.rebuild();l.go(4);shot("bosto-state-en");
    Device w=bosto;w.key=L"wacom";w.name=L"Wacom";w.hardware=L"";w.vidpid=L"056A:0375";
    l.devices["wacom"]=w;l.populate();l.selectDevice("wacom");l.deviceInfo();
    assert(l.activeDriverHints().maker=="Wacom"&&l.vendorHelp->toolTip().startsWith("https://www.wacom.com/"));
    w.candidate=false;assert(DriverHints::describe(w,Model{},nullptr).website.isEmpty());
    l.selectDevice("mock1");l.deviceInfo();assert(l.vendorHelp->isVisible() && l.vendorHelp->toolTip()=="https://www.huion.com/download");
    qInfo()<<"PASS BOSTO and Wacom selected-device official links, ambiguous variants and setup advice";
    qInfo()<<"PASS pen A/B, opposite passes, no interpolation, gaps, time rollover, lifts, source switch, resets, status and report";
}
