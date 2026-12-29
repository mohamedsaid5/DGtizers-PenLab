// Use UI_SHOTS with tests/inspection_preview.sh. No live hardware or persistent profiles.
#define PENLAB_PREVIEW_FIXTURES
#include "visual_audit.cpp"
void guidedReplay(S root,bool rtl,bool night){
    QTemporaryDir dir;assert(dir.isValid());storeDir=dir.path();
    {QSettings settings(path("preferences.ini"),QSettings::IniFormat);
    settings.setValue("serviceBrand",rtl?S("مركز القلم للصيانة"):S("Pen Service Center"));settings.setValue("ar",rtl);settings.setValue("dark",night);settings.setValue("fold",false);}
    Lab l;l.rescan.stop();l.resize(1440,906);l.show();
    Album shots(root,S(rtl?"ar-":"en-")+(night?"dark":"light"));
    auto snap=[&](S name){shots.capture(name,l);};
    l.devices["1"]=fixture(L"1",L"256C:2008",L"Kamvas 13 (Gen 3)",16383);l.populate();
    l.chooseProfile(4);l.start->click();assert(l.now().running);
    auto &a=l.now();
    l.selectTask(Pressure);input(a,Pressure);
    l.checkpoint();assert(json(l.localSnapshot("Drafts",a.id)).object()["draft"].toBool());
    l.selectTask(Controls);a.probe.capture=true;input(a,Controls);assert(!a.probe.signalLog.isEmpty());
    l.refreshMetrics();snap("buttons");
    l.selectTask(Coverage);
    Event e;e.pen=e.raw=true;e.maximum=16383;e.time=5000;
    auto pen=[&](double x,double y,int p,uint dt=5){
        e.value=p;e.contact=p>0;e.x=x;e.y=y;e.time+=dt;a.record(e,x,y,true);
    };
    for(int pass=0;pass<2;pass++)for(int y=0;y<12;y++){
        for(int x=0;x<16;x++){
            if(y>=9&&x>11)continue;
            if((y==6||y==5)&&(x==9||x==10))pen((x+.32)/16.,(y+.39)/12.,9010,140);
            else pen((x+.32)/16.,(y+.39)/12.,2000+700*x,pass==0&&((x==8&&y==6)||(x==9&&y==7)||(x==3&&y==2))?130:5);
        }
        pen(.9,(y+.5)/12.,0);
    }
    assert(a.probe.surface.covered==180&&a.probe.surface.cells[6*16+9].incidents==2);
    l.selectTask(Dropouts);
    for(int k=0;k<4;k++){
        if(k==2)assert(a.continuity.compare());
        for(int y=0;y<6;y++){
            for(int j=0;j<61;j++){
                double x=(k%2?.98-.96*j/60.:.02+.96*j/60.);
                auto dt=(y==2&&j==(k%2?23:37))||(!k&&y==1&&j==14)?173:5;
                pen(x,(y+.5)/6.,5400+k*520+j*100,dt);
            }
            pen(.5,(y+.5)/6.,0);
        }
    }
    assert(a.continuity.done()&&a.continuity.repeated(0).intersects(a.continuity.repeated(1)));
    a.service={{"case","DEMO-0417"},{"complaint",L("Broken strokes near the center","تقطيع الخطوط قرب منتصف السطح")},
        {"technician","PenLab QA"},{"notes",L("Repeat the same path.","إعادة نفس المسار بعد الصيانة.")},{"action",L("Check a second PC","تجربة كمبيوتر آخر")}};
    for(int i=0;i<=6;++i){l.openDiagnostics(i);snap(QStringList{"diagnosis","heatmap","compare","advanced","support","service","events"}[i]);}
    l.openDiagnostics(0);flush();
    for(auto scroll:l.diagnosticBody->findChildren<QScrollArea*>())if(scroll->findChild<QWidget*>("drawing-grid")){
        auto bar=scroll->verticalScrollBar();bar->setValue(bar->maximum());
    }
    snap("surface-samples");
    l.mapStyle=1;l.openDiagnostics(1);snap("pressure-map");l.mapStyle=0;
    l.launch(Pressure,inspection::Activation);
    for(int k=0;k<2;++k){pen(.22+.2*k,.5,185);pen(.22+.2*k,.5,0);}
    l.refreshMetrics();assert(a.probe.trial.pct()==66);snap("exercise");a.probe.finish();
    l.launch(Draw);input(a,Draw);l.refreshMetrics();snap("drawing");
    assert(l.save());assert(!QFile::exists(l.localSnapshot("Drafts",a.id)));
    assert(json(l.localSnapshot("Backups",a.id)).object()["id"]==a.id);
    l.go(3);assert(l.records.size()==1);snap("report");
    auto report=l.selectedReport();assert(!report.isEmpty());
    assert(!l.customerReport(report).contains(a.service["notes"].toString()));
    for(auto step:report["steps"].toArray())if(step.toObject()["task"]==Touch)assert(!step.toObject()["shown"].toBool());
    assert(l.writeServicePdf(shots.target+"/customer.pdf",report,true));
    assert(l.writeServicePdf(shots.target+"/technician.pdf",report,false));
    l.reportView->setHtml(l.customerReport(report));snap("customer");
    l.go(5);snap("preferences");for(int j=0;j<l.preferencesBook->count();++j){l.preferencesBook->setCurrentIndex(j);snap("setting-"+QString::number(j).rightJustified(2,'0'));}
    l.preferencesBook->setCurrentIndex(6);snap("thresholds");
    l.preferencesBook->setCurrentIndex(8);snap("strip");
    l.devices["2"]=fixture(L"2",L"28BD:0918",L"Star G960S Plus",8191);l.populate();l.selectDevice("2");
    l.go(0);l.selectTask(Controls);l.start->click();assert(l.now().model==0);
    auto &xp=l.now();assert(xp.running && xp.task==Controls && xp.probe.nib.count==0);
    auto key=[&](int k,bool down){
        Event button;button.reportId=L"28BD:0918";button.reportLength=12;
        button.signalName=L"XPPen HID";button.mapped=true;button.key=k;
        button.pressed=down;button.time=uint(3000+175*xp.hardwareTransitions);
        xp.record(button,-1,-1,false);
    };
    for(int index:{2,4,1}){key(index,true);key(index,false);}
    xp.keyFlash.clear();key(3,true);
    assert(xp.down.contains(3)&&xp.up.size()==3);
    l.refreshMetrics();snap("xppen");l.selectDevice("1");assert(l.now().probe.surface.covered==188);

    l.go(6);l.usbPage->pickMode(false);snap("usb");
    auto &watch=l.usb.watch;watch.screenKey="display";watch.usbKey="1";
    auto screen=longwatch::Screens{true,{{"display","Kamvas 13"}}};
    auto unit=usbcheck::Snapshot{true,{L"1"}};
    watch.readScreens=[=]{return screen;};watch.readUsb=[=]{return unit;};
    watch.minutes=120;assert(watch.start("256C:2008","Kamvas 13","Kamvas 13"));watch.timer.stop();
    for(int t=1000;t<=5400000;t+=1000){
        if(t==750000||t==3200000)watch.note(longwatch::Event::Frozen);
        auto up=t<820000||t>=1210000;
        watch.sample(t,up?unit:usbcheck::Snapshot{true,{}},(t<3600000||t>=3880000)?screen:longwatch::Screens{true,{}});
    }
    l.usbPage->pickMode(true);l.usbPage->sync();snap("watch");watch.stop();
    l.go(1);snap("display");
    l.go(0);l.chooseProfile(1);assert(l.tasks->item(Controls)->isHidden());
    l.chooseProfile(4);assert(!l.tasks->item(Controls)->isHidden());
    l.launch(PenKeys);input(l.now(),PenKeys);l.refreshMetrics();snap("pen");
    for(int i=0;i<inspection::Exercises;++i){
        // Use a model with an actual rear eraser for the eraser exercise.
        if(i==inspection::Rubber){l.selectDevice("2");assert(l.model().hasTail());}
        auto task=inspection::target(i);l.launch(task,i);auto &active=l.now();
        assert(active.task==task&&active.running&&active.probe.trial.id==i);
        if(i==inspection::Activation||i==inspection::Release){pen(.23,.48,185);pen(.23,.48,0);}
        if(i==inspection::Ramp)for(int j=1;j<45;++j)pen(.12+j*.014,.52,230*j);
        if(i==inspection::Ghost)for(int j=0;j<160;++j)pen(.2+.003*j,.5,0,10);
        if(i==inspection::Slow)for(int j=0;j<165;++j)pen(.02+.003*j,.5,4000,12);
        if(i==inspection::Bounce){input(active,Controls);}
        if(i==inspection::Rubber){Event rear;rear.eraser=rear.pen=rear.raw=rear.contact=true;rear.time=81000;rear.maximum=8191;
            rear.value=960;active.record(rear,.42,.33,true);rear.time+=5;rear.value=4500;active.record(rear,.58,.56,true);}
        if(i==inspection::Freeze){
            for(int n=0;n<=350;++n)pen(.5+.28*std::sin(n*.013),.49+.19*std::sin(n*.026),3500,10);
        }
        if(i==inspection::Hover){
            for(int n=0;n<25;++n)pen(.5,.5,0);
        }
        if(i==inspection::Fast){pen(.2,.2,4000);pen(.8,.2,6000,60);pen(.8,.2,0);}
        if(i==inspection::Spike)for(int n=0;n<46;++n)pen(.1+n*.012,.42,5000);
        if(i==inspection::Edge){pen(.01,.5,1200);pen(.55,.99,1000);}l.refreshMetrics();flush();snap("exercise-"+QString::number(i).rightJustified(2,'0'));
        assert(l.trialRow->isVisible()&&l.canvas->isVisible()&&!l.canvas->grab().isNull());
        if(i==inspection::Freeze)snap("freeze");
        if(i==inspection::Hover)snap("hover");
        if(i==inspection::Fast)snap("fast");
        l.advanceStep();assert(l.page==7&&active.probe.runs.contains(i));
    }
    assert(a.probe.runs.size()+xp.probe.runs.size()==inspection::Exercises);

    l.resize(940,600);l.openDiagnostics(1);snap("small");l.openDiagnostics(3);snap("small-advanced");
    l.devices.clear();l.populate();assert(l.active.isEmpty());snap("unplugged");
    qInfo()<<"PASS"<<shots.mode<<shots.names.size()<<"native previews with synthetic inputs";
}
int main(int argc,char **argv){
    QApplication app(argc,argv);QApplication::setStyle("Fusion");demo=true;assets=QDir::currentPath()+"/assets";
    auto root=qEnvironmentVariable("UI_SHOTS");assert(!root.isEmpty());
    for(bool rtl:{true,false})for(bool night:{true,false})guidedReplay(root,rtl,night);
}
