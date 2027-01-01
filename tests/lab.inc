#include <cstdio>
#define CHECK(x)                                                                                                  \
    do {                                                                                                          \
        if (!(x)) {                                                                                               \
            qCritical() << "Failed" << #x << __LINE__;                                                            \
            return 1;                                                                                             \
        }                                                                                                         \
    } while (0)
int labTest(Lab &l) {
    auto flush = []() {
        for (int k = 0; k < 5; k++)
            qApp->processEvents();
    };
    l.rescan.stop();
    l.resize(1310, 800);
    flush();
    CHECK(l.cat.list.size() == 238);
    auto snap = [&](S s) {
        flush();
        if (!l.grab().save(qEnvironmentVariable("LAB_SHOTS", QDir::tempPath()) + "/" + s + ".png"))
            qFatal("save error");
    };
    auto dev = [](S name, S usb) {
        Device d;
        d.name = name.toStdWString();
        d.key = d.vidpid = usb.toStdWString();
        d.candidate = true;
        d.pen = true;
        d.direct = true;
        d.serial = L"EXAMPLE-0001";
        d.driver = L"Windows HID";
        return d;
    };
    snap("idle");
    CHECK(!l.start->isEnabled());
    l.devices["28BD:0918"] = dev("Star G960S Plus", "28BD:0918");
    l.devices["256C:2008"] = dev("Kamvas 13 (Gen 3)", "256C:2008");
    l.populate();
    l.deviceList->setCurrentIndex(1);
    l.selectDevice("28BD:0918");
    CHECK(l.now().model == 0);
    snap("welcome");
    l.beginEnd();
    l.selectTask(Pressure);
    auto &a = l.now();
    Event e;
    e.pen = e.contact = e.raw = true;
    e.maximum = 8191;
    e.tiltX = 12;
    e.tiltY = -20;
    for (int i = 0; i < 300; i++) {
        double x = i / 300.;
        e.time += 5;
        e.value = int(8191 * x);
        a.record(e, x, .54 + .22 * sin(18 * x), true);
    }
    l.refreshMetrics();
    snap("pressure");
    CHECK(a.rose && a.peak > 8000 && a.rate() == 200);
    e.value = 0;
    e.contact = false;
    a.record(e, 1, 1, true);
    CHECK(a.complete(Pressure, l.model()));
    l.selectTask(Controls);
    Event key;
    key.key = 1;key.reportId=L"28BD:0918";key.reportLength=12;
    key.pressed = key.mapped = true;
    key.signalName = L"XP-Pen";
    a.control(key);
    key.pressed = false;
    a.control(key);
    CHECK(a.up.size() == 1);
    l.refreshMetrics();
    snap("controls");
    CHECK(a.verifiedLayout==0);
    l.metricsButton->click();flush();
    CHECK(l.route->isVisible()&&l.detailsArea->isVisible());
    snap("metrics");
    l.metricsButton->click();flush();
    l.selectTask(Coverage);
    e.contact = true;
    a.record(e, 0, 0, true);
    a.record(e, 1, 1, true);
    CHECK(a.cells.size() == 2);
    for (int j = 0; j < 6; j++) {
        e.contact = true;
        for (int i = 0; i <= 40; i++)
            a.record(e, i / 40., j / 5., true);
        e.contact = false;
        a.record(e, 1, j / 5., true);
    }
    CHECK(a.cells.size() == 48 && a.edges.size() == 4);
    l.full(true);
    flush();
    CHECK(l.canvas->size() == l.size());
    l.full(false);
    flush();
    CHECK(l.canvas->isVisible());
    l.save();
    l.go(3);
    CHECK(l.records.size() == 1);
    snap("saved");
    l.selectDevice("256C:2008");
    CHECK(l.now().peak < 0);
    CHECK(l.now().model == 65);
    CHECK(l.model().rated == 16384);
    l.go(0);
    l.deviceList->setCurrentIndex(l.deviceList->findData("256C:2008"));
    l.pref.setValue("dark",true);l.pref.setValue("fold",true);
    l.rebuild();l.resize(1366,768);
    l.selectTask(Stress);l.beginEnd();
    auto &kam=l.now();
    CHECK(kam.running && kam.model==65 && kam.current<0);
    Event k;k.pen=k.contact=k.raw=true;k.maximum=16383;k.time=1;
    for(int i=0;i<2000;i++){
        double t=double(i)/1999.;
        k.value=int((.46+.38*std::sin(11*t)) * 16383);
        k.time+=8;
        kam.record(k,.5+.47*std::sin(23*t),.5+.46*std::sin(32*t),true);
    }
    CHECK(kam.hasChange && kam.peak>13000 && kam.max==16383);
    l.refreshMetrics();
    CHECK(l.tips->text().contains("2000 samples") && l.tips->text().contains("Session gaps 0"));
    snap("kamvas");
    l.selectTask(Coverage);
    for(int i=0;i<6;i++)for(int j=0;j<=7;j++){
        k.time+=10;kam.record(k,double(j)/7,double(i)/5,true);
    }
    l.refreshMetrics(); CHECK(kam.complete(Coverage,l.model()));
    snap("coverage");
    l.full(true);flush();CHECK(l.canvas->size()==l.size());l.full(false);flush();
    l.selectTask(Pressure);
    l.pref.setValue("dark",false);l.rebuild();
    l.deviceList->setCurrentIndex(l.deviceList->findData("28BD:0918"));
    l.selectDevice("28BD:0918");
    CHECK(l.now().peak > 8000);
    CHECK(!kam.running && kam.peak>13000);
    l.go(2);
    CHECK(l.scope == 1 && l.gallery->count() == 381);
    CHECK(l.profileId() == l.now().model);
    l.scopeBtn[0]->click();
    CHECK(l.scope == 0 && l.gallery->count() == 486);
    l.scopeBtn[1]->click();
    l.search->setText("G960 plus");
    CHECK(l.gallery->count() == 1);
    l.search->clear();
    snap("catalog");
    CHECK(l.gallery->visualItemRect(l.gallery->item(0)).height() >= 155);
    for (int i = 1; i < 6; i++) {
        l.go(i);
        snap("page" + n(i));
    }
    l.pref.setValue("ar", true);
    l.pref.setValue("dark", true);
    l.rebuild();
    l.go(0);
    l.resize(1170, 730);
    l.selectTask(Controls);
    snap("ar");
    for (int i = 0; i < Count; i++) {
        l.selectTask(i);
        flush();
        CHECK(l.canvas->width() > 180);
        CHECK(l.canvas->height() > 100);
        l.canvas->grab();
    }
    l.go(2);
    snap("arcatalog");
    l.go(0);
    l.resize(950, 600);
    l.selectTask(Draw);
    snap("small");
    qDebug() << "width:" << l.size() << "canvas:" << l.canvas->size();
    CHECK(l.now().peak > 8000);
    l.now().retry();
    CHECK(l.now().cells.isEmpty());
    auto custom = Obj{{"name", "Test entry"}, {"code", "TT"}};
    CHECK(l.commitModel(238, custom));
    CHECK(l.cat.list.size() == 239);
    custom["deleted"] = true;
    CHECK(l.commitModel(238, custom));
    CHECK(l.cat.list[238].deleted);
    l.pref.setValue("fold", true);
    l.rebuild();
    l.go(0);
    CHECK(l.side->width() == 62);
    l.pref.setValue("showAll",false);l.fillTasks();
    CHECK(l.tasks->count()==Count && l.tasks->item(Stress)->isHidden() && !l.tasks->item(Controls)->isHidden());
    l.pref.setValue("showAll",true);l.fillTasks();CHECK(!l.tasks->item(Stress)->isHidden());
    l.pref.setValue("ar",false);l.pref.setValue("fold",false);l.rebuild();
    l.resize(1366,768);l.selectTask(Pressure);l.beginEnd();
    for(int i=0;i<900;++i){
        double x=i/899.;
        e.time+=5;e.value=int((.06+.91*x)*8191);
        a.record(e,.025+.95*x,.51-.27*sin(5.*3.14159265*x),true);
    }
    l.refreshMetrics();snap("reference");
    l.selectTask(Controls);
    key.pressed=true;a.control(key);l.refreshMetrics();snap("key-reference");
    flush();
    Session q;
    Event val;
    val.pen = true;
    val.value = 640;
    val.contact = true;
    val.maximum = 1024;
    q.record(val, .3, .3, false);
    CHECK(q.source == "Windows Ink" && q.current == 640 && q.max == 1024);
    val.value = 1300;
    val.maximum = 16383;
    val.raw = true;
    q.record(val, .5, .5, true);
    CHECK(q.peak == 1300 && q.max == 16383 && q.values.size() == 1);
    Event dial;
    dial.dial = 1;
    dial.delta = 1;
    q.control(dial);
    CHECK(q.dir.isEmpty());
    dial.mapped = true;
    q.control(dial);
    dial.delta = -1;
    q.control(dial);
    CHECK(q.dir[1] == 3);
    qDebug() << "PASS: 238 models, USB selection, isolated pressure, release, HID controls, full grid, "
                "fullscreen, 17 tasks, history, search, themes, CRUD";
    return 0;
}
