#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#define main penlab_product_main
#include "../main.cpp"
#undef main

// Native Qt test. All devices and transitions are synthetic. The INI
// file is scoped to a temporary local user, deleted on exit.
static void raw(Session &s,int key,bool pressed,int tick){
    Event e;e.key=key;e.pressed=pressed;e.mapped=true;e.reportId=s.identity.vidpid;
    e.time=tick;e.reportLength=12;s.control(e);
}
static void labelPulse(Session &s,int index,bool down){
    Event e;e.signalName=L"Tablet shortcut S"+std::to_wstring(index)+(down?L" ↓":L" ↑");
    e.pressed=down;s.control(e);
}
static void baseline(Session &s,const Model&m){
    s.samples=400;s.tipSeen=s.side=s.eraser=s.hover=s.tiltLeft=s.tiltRight=true;
    s.rawPressure=s.drawComplete=s.zero=true;s.max=m.rated-1;s.low=0;
    for(int k=0;k<s.gridSize();k++){s.cells.insert(k);s.physicalCells[0].insert(k);}
    for(int k=1;k<=4;k++){s.edges.insert(k);s.physicalEdges.insert(k);}
    assert(s.complete(PenKeys,m)&&s.complete(Pressure,m)&&s.complete(Coverage,m)&&s.physicalCoverage());
}
int main(int argc,char **argv){
    QApplication app(argc,argv);app.setStyle("Fusion");demo=true;
    QTemporaryDir root;assert(root.isValid());storeDir=root.path();assets=QDir::currentPath()+"/assets";
    Catalog c;c.load();auto m=c.get(0);
    int hints[3]={};QSet<S> companies;
    for(const auto &row:c.list){
        auto route=vendor_pages::get(row.id);assert(route);
        companies.insert(route->maker);++hints[route->page];
        for(S u:{S(route->url),S(route->centre)}){
            assert(vendor_pages::allowed(u));
            auto link=QUrl(u,QUrl::StrictMode);
            assert(link.isValid()&&link.scheme()=="https"&&!link.host().isEmpty()&&!link.path().endsWith(".exe"));
        }
    }
    assert(companies.size()==11&&hints[0]==115&&hints[1]==113&&hints[2]==10);
    assert(!vendor_pages::get(-1)&&!vendor_pages::get(238));
    assert(!vendor_pages::allowed("https://www.xp-pen.com/download?test")&&!vendor_pages::allowed("file:///tmp/setup.exe"));
    assert(S(vendor_pages::get(10)->url).endsWith("/TW610TW410"));
    assert(S(vendor_pages::get(232)->url).endsWith("/K30"));
    Device d;d.name=L"XPPen Star G960S Plus";d.key=L"USB-A";d.driver=L"HID";d.vidpid=L"28BD:0918";
    d.direct=d.ink=d.usb=d.pen=d.controls=d.candidate=true;d.driverProvider=L"Microsoft";d.driverVersion=L"1.5.2";
    Session s;s.identity=d;s.model=0;s.running=true;s.changeTask(Controls);
    assert(DriverHints::describe(d,m,&s).website.endsWith("star-g960s-plus.html"));
    s.ambig=true;assert(DriverHints::describe(d,m,&s).website=="https://www.xp-pen.com/download");s.ambig=false;
    Device clash=d;clash.driverProvider=L"Huion";assert(DriverHints::describe(clash,m,&s).conflict);
    // Exercise every eligible diagram, including reversed source numbering
    // and wheels with the opposite raw sign. This validates guide logic only.
    int guides=0,steps=0;
    for(const auto &row:c.list){
        PanelCheck challenge;
        challenge.configure(d,row,false,false,false);
        if(!challenge.eligible)continue;
        ++guides;
        challenge.keyRoute=challenge.dialRoute="fixture";
        challenge.start(false);
        const int total=2*(row.keys+2*row.dials);
        for(int i=0;i<total;++i){
            const int target=challenge.target();
            assert(target&&challenge.testing&&challenge.step==i);
            if(qAbs(target)>100){
                const int src=201+row.dials-qAbs(target);
                challenge.feed(src,false,target>0?-1:1);
            }else{
                const int src=1+row.keys-target;
                challenge.feed(src,true);
                assert(challenge.step==i);
                challenge.feed(src,false);
            }
            ++steps;
        }
        assert(!challenge.testing&&challenge.verified&&challenge.valid(challenge.positions));
        for(int k=1;k<=row.keys;++k)assert(challenge.rawAt(k)==1+row.keys-k);
        for(int k=1;k<=row.dials;++k)assert(challenge.rawAt(100+k)==-(101+row.dials-k));
        challenge.configure(d,row,false,true,false);
        assert(!challenge.eligible&&!challenge.verified);
    }
    assert(guides>=122);
    qInfo()<<"PASS guided order permutations for"<<guides<<"diagrams and"<<steps<<"synthetic steps";
    s.panel.configure(d,m,false,false,true);
    assert(s.panel.eligible);baseline(s,m);
    int tick=120;
    for(int k:{4,2,1,3}){
        labelPulse(s,k,true);raw(s,k,true,tick+=100);labelPulse(s,k,false);raw(s,k,false,tick+=100);
    }
    assert(s.echo.suppressed==8 && !s.unplaced && !m.fieldVerified() && s.controlsPassed(m));
    assert(s.result(m)=="PASS" && s.result(m,true)=="REVIEW");
    s.note="confirmed";assert(s.result(m)=="FAIL");s.note.clear();
    s.rawPressure=false;assert(s.result(m)=="REVIEW");s.rawPressure=true;
    labelPulse(s,8,true);labelPulse(s,8,false);assert(s.result(m)=="REVIEW");
    PadEcho slow;slow.updateAt(false,1,true,100);slow.updateAt(false,1,false,144);
    slow.updateAt(true,3,true,410);assert(!slow.updateAt(true,3,false,500));
    s.restartTask();s.panel.start(false);
    assert(s.panel.targets.size()==8&&s.panel.targets[0]!=s.panel.targets[4]);
    for(int i=0;i<8;i++){
        int hardware=5-s.panel.target();
        raw(s,hardware,true,tick+=120);assert(s.panel.held==hardware);
        raw(s,hardware,false,tick+=120);assert(s.panel.step==i+1);
    }
    assert(s.panel.verified&&s.panel.rawAt(4)==1&&s.panel.index(3)==2&&s.result(m)=="PASS");
    s.restartTask();raw(s,1,true,tick+=100);
    assert(s.panel.cached&&s.lastHardware.startsWith("K4") && !s.controlsPassed(m));
    raw(s,1,false,tick+=100);s.restartTask();
    auto unitB=d;unitB.key=L"USB-B";
    for(int j=0;j<4;j++){
        auto variant=d;
        if(!j)variant=unitB;
        if(j==1)variant.driverVersion=L"2.0";
        if(j==2)variant.firmware=L"rev2";
        PanelCheck different;different.configure(variant,m,false,false,true);
        Event e;e.key=1;e.reportId=d.vidpid;e.reportLength=12;different.source(e,j==3);assert(!different.cached);
    }
    s.panel.start(false);
    for(int i=0;i<8;i++){
        int id=10+s.panel.target();labelPulse(s,id,true);labelPulse(s,id,false);
    }
    assert(s.panel.verified&&s.panel.temporary&&!s.complete(Controls,m)&&s.result(m)=="REVIEW");
    labelPulse(s,12,true);assert(s.panel.preview==2);s.leavePanel();assert(!s.panel.preview&&!s.panel.verified);
    s.restartTask();s.panel.start(false);
    int target=s.panel.target();labelPulse(s,2,true);
    raw(s,target,true,tick+=120);labelPulse(s,2,false);raw(s,target,false,tick+=100);
    assert(!s.panel.temporary&&s.panel.step==1&&s.unplaced==0);
    s.restartTask();s.panel.start(true);
    for(int j=0;j<2;j++){labelPulse(s,1,true);labelPulse(s,1,false);}
    assert(s.panel.failed&&!s.panel.verified);
    PanelCheck wheel;wheel.eligible=true;wheel.keys=2;wheel.dials=2;wheel.keyRoute=wheel.dialRoute="fixture";wheel.start(false);
    for(int j=0;j<12;j++){
        const int pos=wheel.target();
        if(pos>0&&pos<100){wheel.feed(pos,true);wheel.feed(pos,false);}
        else wheel.feed(qAbs(pos),false,pos>0?-1:1);
    }
    assert(wheel.verified&&wheel.rawAt(101)==-101&&wheel.valid(wheel.positions));
    qInfo()<<"PASS two-round key and dial verification, local recall and invalidation, shortcut isolation, hardware-only PASS, 238 routes";
    Lab l;l.rescan.stop();l.resize(1260,750);l.show();l.activateWindow();
    auto snap=[&](S file){
        for(int k=0;k<4;k++)qApp->processEvents();
        S dir=qEnvironmentVariable("LAB_SHOTS");
        if(!dir.isEmpty())assert(l.grab().save(dir+"/release130-"+file+".png"));
    };
    l.devices["USB-A"]=d;l.populate();l.selectDevice("USB-A");l.go(0);snap("ready");
    assert(l.vendorQuick->isVisible()&&l.vendorQuick->toolTip().contains("star-g960s-plus"));
    l.start->click();l.selectTask(Controls);
    assert(l.checkLayout->isVisible());l.checkLayout->click();snap("positions");
    auto &a=l.now();assert(a.panel.testing);
    for(int i=0;i<8;i++){
        const int k=a.panel.target();raw(a,k,true,tick+=100);raw(a,k,false,tick+=100);
    }
    assert(a.panel.verified);l.refreshMetrics();snap("done");
    auto o=l.snapshot();assert(o["padFunction"]=="PASS"&&o["layoutReview"]=="checked");
    assert(l.formatReport(o).contains("Positions checked"));
    l.go(2);l.search->setText("G960S Plus");snap("catalog");
    assert(l.details->toHtml().contains("vendor:open"));
    l.details->anchorClicked(QUrl("vendor:copy"));assert(qApp->clipboard()->text()=="StarG960S-Plus");
    l.go(4);l.technicalInfo->setChecked(true);snap("status");
    assert(l.inventory->toPlainText().contains("1.5.2"));
    l.pref.setValue("ar",true);l.pref.setValue("dark",true);l.rebuild();l.go(0);l.selectTask(Controls);
    l.checkLayout->click();snap("arabic");l.resize(860,585);snap("compact");
    l.go(2);l.search->setText("TW610");snap("catalog-ar");
    l.go(4);snap("status-ar");
    qInfo()<<"PASS driver pages, catalog copy, driver information, position guide and report in Qt";
}
