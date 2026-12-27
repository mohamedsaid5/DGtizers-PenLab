#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#define main penlab_product_main
#include "../main.cpp"
#undef main

int main(int argc,char **argv){
    QApplication app(argc,argv);app.setStyle("Fusion");demo=true;
    QTemporaryDir temp;assert(temp.isValid());storeDir=temp.path();assets=QDir::currentPath()+"/assets";
    Lab l;l.rescan.stop();l.resize(1366,806);l.show();l.activateWindow();l.foldSidebar(false);
    auto flush=[](){for(int i=0;i<5;i++)qApp->processEvents();};
    auto snap=[&](const S &file){
        flush();auto dir=qEnvironmentVariable("LAB_SHOTS");
        if(!dir.isEmpty())assert(l.grab().save(dir+"/v150-"+file+".png"));
    };
    Device a;a.key=L"tablet-a";a.vidpid=L"28BD:0918";a.name=L"XPPen Star G960S Plus";
    a.candidate=a.ink=a.usb=a.pen=a.direct=true;
    l.devices["tablet-a"]=a;l.populate();flush();
    assert(l.foot->cursor().shape()==Qt::PointingHandCursor&&l.foot->text().contains("↗"));
    auto &s=l.now();
    l.advancedSwitch->click();flush();
    assert(l.advancedList->isVisible()&&l.tasks->isHidden()&&l.profilePicker->currentIndex()==9&&!s.running);
    l.advancedList->setCurrentRow(inspection::Edge);flush();
    assert(s.running&&s.probe.trial.id==inspection::Edge&&l.density->isHidden());
    assert(l.profilePicker->currentText().contains("Edge")&&l.advancedList->currentItem()->text().contains("Edge"));
    Event pen;pen.pen=pen.contact=true;pen.time=100;pen.value=300;pen.maximum=8191;
    s.record(pen,.01,.5,true);l.refreshMetrics();
    assert(s.probe.trial.value==1&&s.gridHits().isEmpty()&&!s.physicalHits());
    assert(l.meter->values.at(0)=="1/4"&&l.pressureNote->text().contains("separately"));
    snap("edge");
    l.full(true);flush();assert(l.mini->text().contains("Edge response"));l.full(false);flush();
    for(auto xy:{QPointF(.99,.5),QPointF(.5,.01),QPointF(.5,.99)}){
        pen.time+=10;s.record(pen,xy.x(),xy.y(),true);
    }
    l.refreshMetrics();assert(s.probe.trial.complete()&&l.trialNext->isVisible()&&s.gridHits().isEmpty()&&!s.physicalHits());
    l.trialNext->click();flush();assert(s.probe.trial.id==inspection::Slow);
    l.advancedList->setCurrentRow(inspection::Fast);flush();
    assert(s.probe.runs.value(inspection::Edge)["value"].toInt()==4);
    assert(l.advancedList->currentRow()==inspection::Fast);
    l.allSwitch->click();l.selectTask(Controls);flush();
    assert(s.probe.trial.id<0&&l.tasks->isVisible()&&l.manualBox->isVisible());
    Event e;e.signalName=L"Tablet shortcut S2";e.pressed=true;s.control(e);l.refreshMetrics();
    l.manualControl->setCurrentIndex(1);l.manualGood->click();
    assert(s.operatorMarks.value(2)==1&&!s.controlsPassed(l.model())&&s.up.isEmpty());
    assert(s.result(l.model())=="REVIEW");
    l.manualControl->setCurrentIndex(2);l.manualBad->click();flush();
    auto report=l.snapshot();assert(report["result"]=="FAIL"&&report["manualControls"].toArray().size()==2);
    assert(l.formatReport(report,true).contains("Manual · fault"));
    snap("manual");
    l.manualUndo->click();assert(!s.operatorMarks.contains(3)&&s.operatorMarks.value(2)==1);
    l.selectTask(Draw);l.selectTask(Controls);assert(s.operatorMarks.value(2)==1);
    l.redoStep();assert(s.operatorMarks.isEmpty());
    l.openDiagnostics(3);l.launch(Coverage,inspection::Edge);flush();
    assert(l.advancedList->isVisible()&&l.advancedList->currentRow()==inspection::Edge);
    l.pref.setValue("ar",true);l.pref.setValue("dark",true);l.rebuild();l.foldSidebar(false);flush();
    assert(l.advancedList->currentRow()==inspection::Edge&&l.profilePicker->currentText().contains("الحواف"));
    pen.time+=100;s.record(pen,.01,.5,true);pen.time+=20;s.record(pen,.5,.99,true);
    l.refreshMetrics();assert(s.probe.trial.value==2&&l.meter->values.at(0)=="2/4");
    snap("edge-ar");
    l.selectTask(Controls);l.manualControl->setCurrentIndex(1);l.manualGood->click();snap("manual-ar");
    l.go(6);auto p=l.usbPage;
    usbcheck::Snapshot first{true,{a.key}};
    auto &quick=l.usb;quick.read=[&]{return first;};
    auto button=[&](const char *name){auto b=p->findChild<QPushButton*>(name);assert(b);return b;};
    auto box=[&](const char *name){auto b=p->findChild<QComboBox*>(name);assert(b);return b;};
    auto start=button("primary");snap("ready");
    for(int i=0;i<4;i++)assert(p->findChild<QLabel*>("quickPhase"+n(i))->isVisible());
    button("quickGuide")->click();assert(!quick.illustrated);
    button("quickGuide")->click();start->click();quick.timer.stop();assert(quick.running());
    quick.labelText="A";
    for(int i=250;i<=11500;i+=250){
        if(i==10250){quick.runs.back().edge(10100,false);quick.runs.back().edge(10155,true);}
        quick.sampleAt(i,first);
        for(int k=0;k<25;k++)quick.runs.back().stream.receive(i-250+k*10,i-250+k*10,true);
    }
    p->sync();snap("quick");
    assert(p->findChild<QLabel*>("quickPhase1")->text().contains("●"));
    assert(p->findChild<QWidget*>("cableMotion")->isVisible());
    button("quickGuide")->click();assert(quick.running()&&!p->findChild<QWidget*>("cableMotion")->isVisible());button("quickGuide")->click();
    for(int i=11750;i<=30000;i+=250)quick.sampleAt(i,first);
    p->sync();assert(quick.canCompare());snap("compare");
    Device b=a;b.key=L"tablet-b";
    l.devices.remove("tablet-a");l.populate();p->sync();
    l.devices["tablet-b"]=b;l.populate();p->sync();flush();
    assert(quick.selected=="tablet-b"&&quick.runs.empty()&&quick.configuring&&quick.labelText.isEmpty());
    assert(QFileInfo(quick.labelArchive).isFile()&&json(quick.labelArchive).object()["reference"]=="A");
    first.present={b.key};
    start->click();quick.timer.stop();assert(quick.running());
    l.devices.remove("tablet-b");l.populate();p->sync();quick.sampleAt(250,{true,{}});
    assert(quick.running()&&quick.last().drops==1&&quick.selected=="tablet-b");
    l.devices["tablet-b"]=b;l.populate();p->sync();quick.sampleAt(500,first);
    assert(quick.last().returns==1&&quick.running());start->click();
    // A deliberate switch between two connected units also starts a clean case.
    l.devices["tablet-a"]=a;l.populate();l.selectDevice("tablet-b");p->sync();
    assert(quick.selected=="tablet-b");
    l.selectDevice("tablet-a");p->sync();
    assert(quick.selected=="tablet-a"&&quick.runs.empty());
    l.devices.remove("tablet-a");l.populate();l.selectDevice("tablet-b");p->sync();
    auto &watch=quick.watch;
    watch.readUsb=[&]{return first;};
    watch.readScreens=[](){return longwatch::Screens{true,{{"screen1","DISPLAY 1"}}};};
    p->pickMode(true);flush();assert(watch.usbKey=="tablet-b");
    auto next=button("watchNext");next->click();assert(button("watchPrev")->isEnabled());
    button("watchGuide")->click();assert(!watch.illustrated);
    button("watchGuide")->click();snap("watch");
    button("watchMark")->click();assert(!watch.started()&&watch.events.isEmpty());
    button("watchStart")->click();watch.timer.stop();assert(watch.running);
    watch.sample(1000,first,{});button("watchMark")->click();assert(watch.flags==1);
    snap("watch-live");
    l.devices.remove("tablet-b");l.devices["tablet-a"]=a;l.populate();p->sync();
    assert(watch.running&&watch.usbKey=="tablet-b"&&button("switchWatch")->isVisible());
    S oldLog=watch.journal;button("switchWatch")->click();flush();
    assert(!watch.started()&&watch.usbKey=="tablet-a"&&QFileInfo(oldLog).isFile());
    l.resize(820,568);l.foldSidebar(true);snap("compact");
    assert(l.width()==820&&l.height()==568);
    assert(p->findChild<QScrollArea*>("longWatch")->horizontalScrollBar()->maximum()==0);
    qInfo()<<"PASS illustrated USB, device handoff, manual marks, independent exercises and Arabic layout";
}
