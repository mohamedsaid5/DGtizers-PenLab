// Run tests/visual_audit.sh from a clean checkout. The synthetic devices and pen
// reports exercise the actual Qt pages, but cannot validate a hardware driver.
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#define main penlab_product_main
#include "../main.cpp"
#undef main

namespace {
void flush() {
    for(int i=0;i<5;++i) QCoreApplication::processEvents();
}
struct Album {
    QString target, mode;
    QVector<QImage> thumbnails;
    QStringList names;
    explicit Album(QString root,QString appearance):target(root+"/"+appearance),mode(appearance) {
        assert(QDir().mkpath(target));
    }
    void capture(QString name,QWidget &window,QWidget *popup=nullptr) {
        flush();
        assert(window.isVisible() && !names.contains(name));
        auto frame=window.grab();
        if(popup) {
            assert(popup->isVisible() && popup!=&window);
            QPainter p(&frame);
            QPoint origin=window.mapFromGlobal(popup->mapToGlobal({0,0}));
            assert(window.rect().intersects(QRect(origin,popup->size())));
            p.drawPixmap(origin,popup->grab());
        }
        assert(!frame.isNull() && frame.save(target+"/"+name+".png"));
        names<<name;
        thumbnails<<frame.toImage().scaled(472,276,Qt::KeepAspectRatio,Qt::SmoothTransformation);
    }
    void comboBox(QString name, Lab &lab, QComboBox *box) {
        flush();
        assert(box && box->isVisible() && box->isEnabled());
        // Qt 5's offscreen platform uses a fixed 800×600 virtual desktop.
        // Pan the real window so Qt can anchor the popup to its own selector,
        // otherwise it will be clamped to a different part of the screenshot.
        auto original=lab.geometry();
        if(QGuiApplication::platformName()=="offscreen"){
            auto desktop=QGuiApplication::primaryScreen()->availableGeometry();
            if(box->width()>desktop.width()-20) {
                lab.resize(qMax(lab.minimumWidth(),lab.width()-box->width()+desktop.width()-32),lab.height());
                flush();
            }
            auto center=box->mapToGlobal(box->rect().center());
            auto target=desktop.center();
            target.setY(box->mapTo(&lab,QPoint()).y()>lab.height()/2 ? desktop.bottom()-50 : desktop.top()+60);
            lab.move(lab.pos()+target-center);
            flush();
        }
        box->showPopup();
        flush();
        auto popup=box->view()->window();
        QRect local(popup->mapToGlobal({0,0}),popup->size());
        QRect anchor(box->mapToGlobal({0,0}),box->size());
        // Upward and downward placement are both valid. The menu must leave
        // the selector and its open arrow visible to the operator.
        assert(local.intersected(anchor).height()<=2);
        capture("dropdown-"+name,lab,popup);
        box->hidePopup();
        if(lab.geometry()!=original)lab.setGeometry(original);
        flush();
    }
    void contactSheets() {
        for(int start=0;start<names.size();start+=12) {
            QImage sheet(3*486,((qMin(12,names.size()-start)+2)/3)*316,QImage::Format_RGB32);
            sheet.fill(QColor("#e2e8ed"));
            QPainter p(&sheet);
            p.setFont(QFont("DejaVu Sans",11,QFont::DemiBold));
            p.setPen(QColor("#132c44"));
            for(int j=0;j<12 && start+j<names.size();++j){
                auto &thumb=thumbnails.at(start+j);
                int x=j%3*486, y=j/3*316;
                p.drawText(x+8,y+22,mode+"    /    "+names.at(start+j));
                p.drawImage(x+(486-thumb.width())/2,y+30+(276-thumb.height())/2,thumb);
            }
            p.end();
            assert(sheet.save(target+"/sheet-"+n(1+start/12)+".png"));
        }
        qInfo()<<mode<<names.size()<<"screens in"<<target;
    }
};

Device fixture(const wchar_t *key,const wchar_t *id,const wchar_t *name,int maximum) {
    Device d;
    d.key=key; d.vidpid=id; d.name=name; d.serial=std::wstring(L"SAMPLE-000")+key;
    d.driver=L"Windows HID";
    d.candidate=d.pen=d.direct=d.usb=d.hid=d.controls=true;
    d.pressureMax=maximum; d.pointerPressureMax=1024;
    return d;
}

void input(Session &a,int task) {
    Event e;
    e.pen=e.raw=true;
    e.maximum=16383;
    e.time=1000;
    auto stroke=[&](double x,double y,int value) {
        e.time+=5;
        e.contact=value>0;
        e.value=value;
        a.record(e,x,y,true);
    };
    if(task==Photo)return;
    if(task==Controls) {
        Event key;
        key.reportId=L"256C:2008";key.reportTag=L"M22C";key.reportLength=14;
        key.key=1;key.mapped=key.pressed=true;key.signalName=L"Huion";a.control(key);
        key.pressed=false;a.control(key);
        key.key=3;key.pressed=true;a.control(key);
        key.key=0;key.dial=1;key.delta=3;a.control(key);
        return;
    }
    if(task==Touch) {
        Event finger;
        finger.touch=finger.contact=true;
        for(int i=1;i<=3;++i) {
            finger.pointerId=i; a.record(finger,.12+.18*i,.39+.15*(i%2),false);
        }
        return;
    }
    if(task==PenKeys){e.side=true;stroke(.5,.45,0);return;}
    if(task==Tilt){e.tiltX=-23;stroke(.4,.45,0);e.tiltX=32;e.tiltY=12;stroke(.6,.48,0);return;}
    if(task==Jitter){for(int i=0;i<38;++i)stroke(.5+.002*std::sin(i),.5,6800);return;}
    if(task==Parallax) {
        for(int i=0;i<2;++i){
            auto p=a.target(i);
            stroke(p.x(),p.y(),4000);stroke(p.x(),p.y(),0);
        }
        return;
    }
    if(task==Coverage) {
        for(int y=0;y<5;++y)for(int x=0;x<8;++x) {
            if((x+2*y)%7==4)continue;
            stroke(x/7.,y/5.,7000); stroke(x/7.,y/5.,0);
        }
        return;
    }
    for(int i=0;i<=420;++i) {
        double t=i/420.,x=.06+.85*t,y=.53-.22*std::sin(14*t);
        if(task==Horizontal||task==Diagonal)y=(task==Horizontal?.50:x)+.007*std::sin(36*t);
        if(task==Draw||task==Stress) {
            x=.14+.70*t+.09*std::sin(32*t);
            y=.5+.22*std::cos(32*t)-.075*std::sin(9*t);
        }
        stroke(x,y,int(740+14500*(task==Pressure?t:.5-.45*std::cos(8*t))));
    }
}

void run(QString root,bool rtl,bool night) {
    QTemporaryDir dir;
    assert(dir.isValid());
    storeDir=dir.path();
    {
        QSettings pref(path("preferences.ini"),QSettings::IniFormat);
        pref.setValue("ar",rtl);pref.setValue("dark",night);pref.setValue("fold",false);
    }
    Album shots(root,QString(rtl?"ar-":"en-")+(night?"dark":"light"));
    Lab l;
    l.rescan.stop();
    l.resize(1366,792);
    l.move(0,0);
    l.show();
    auto snap=[&](QString name){shots.capture(name,l);};
    l.go(0);
    assert(l.normal->isRightToLeft()==rtl && dark==night);
    assert(!l.start->isEnabled());
    snap("disconnected");
    l.go(4); snap("status-empty");
    l.go(3); snap("history-empty");
    l.go(0);
    l.devices["1"]=fixture(L"1",L"256C:2008",L"Kamvas 13 (Gen 3)",16383);
    l.devices["2"]=fixture(L"2",L"28BD:0918",L"Star G960S Plus",8191);
    l.devices["3"]=fixture(L"3",L"28BD:0918",L"Star G960S Plus",8191);
    l.populate();
    assert(l.model().id==65 && l.deviceList->count()==3);
    snap("connected");
    shots.comboBox("device",l,l.deviceList);
    l.basicSwitch->click();snap("essentials");
    l.allSwitch->click();
    l.metricsButton->click();flush();
    l.panelScroll->ensureWidgetVisible(l.route);
    shots.comboBox("input",l,l.route);
    l.metricsButton->click();
    l.start->click();
    assert(l.now().running);
    const char *names[]={"pressure","tilt","pen-keys","jitter","draw","coverage","horizontal","diagonal",
                         "rate","photo","controls","parallax","touch","palm","stress","curve","dropouts"};
    static_assert(std::size(names)==Count);
    for(int task=0;task<Count;++task){
        l.selectTask(task);
        assert(l.now().task==task && !l.tasks->item(task)->isHidden());
        input(l.now(),task);
        l.refreshMetrics();
        snap("task-"+n(task+1).rightJustified(2,'0')+"-"+names[task]);
        if(task==Pressure){
            l.metricsButton->click();snap("metrics");l.metricsButton->click();
            Event up;up.pen=up.raw=true;up.value=0;up.maximum=16383;
            l.now().record(up,.91,.55,true);
        }
        if(task==Draw||task==Coverage) {
            l.full(true);flush();l.refreshMetrics();
            assert(l.canvas->size()==l.size());
            snap("fullscreen-"+QString(names[task]));
            l.full(false);flush();
            assert(l.canvas->isVisible() && l.guideWidget->isVisible());
        }
    }
    l.now().serial="SAMPLE-0001";
    assert(l.save());
    l.resultPage();
    assert(l.reviewStack->currentIndex()==1);
    snap("results");
    l.go(3);
    assert(l.past->count()==1);
    snap("history");
    shots.comboBox("history",l,l.historyStatus);
    l.compare();snap("history-compare");
    l.go(1);
    snap("display");
    shots.comboBox("monitor",l,l.screens);
    shots.comboBox("pattern",l,l.pattern);
    shots.comboBox("time",l,l.speed);
    auto screen=new Pattern;
    screen->showFullScreen();
    for(int i=0;i<9;++i) {
        screen->mode=i;screen->update();
        shots.capture("pattern-"+n(i+1),*screen);
    }
    assert(screen->viewed.size()==9);
    screen->close();flush();
    l.go(2);
    // Give asynchronous thumbnails a chance to be painted on the visible tiles.
    auto settle=[](){QEventLoop loop;QTimer::singleShot(1000,&loop,&QEventLoop::quit);loop.exec();};
    settle();snap("catalog");
    l.search->setText("G960+");flush();
    assert(l.gallery->count()==1);
    l.gallery->setCurrentRow(0);
    settle();snap("catalog-search");
    l.search->setText("UNLISTED-SAMPLE");
    assert(!l.gallery->count());
    snap("catalog-empty");
    l.search->setText("G960+");
    for(int model:{0,-1}){
        QTimer::singleShot(0,&l,[&] {
            auto dlg=qobject_cast<QDialog *>(QApplication::activeModalWidget());
            assert(dlg);
            shots.capture(model<0?"catalog-add":"catalog-edit",*dlg);
            dlg->reject();
        });
        l.editModel(model);
    }
    l.go(4);
    snap("status");
    for(auto button:l.stack->currentWidget()->findChildren<QPushButton*>()) {
        if(button->text()!=L("IT guide","دليل مسؤول النظام")) continue;
        button->click();flush();
        for(auto dlg:l.findChildren<QDialog*>())if(dlg->isVisible()){
            shots.capture("it-guide",*dlg);
            dlg->close();
        }
    }
    assert(shots.names.contains("it-guide"));
    l.go(6);snap("usb");
    l.go(5);snap("settings");
    for(auto box:l.stack->currentWidget()->findChildren<QComboBox*>())
        if(box->isVisible() && box->findText("English")>=0) shots.comboBox("language",l,box);
    assert(shots.names.contains("dropdown-language"));
    l.go(0);
    QKeyEvent down(QEvent::KeyPress,Qt::Key_Down,Qt::NoModifier);
    QApplication::sendEvent(l.deviceList,&down);
    assert(l.active=="2" && l.deviceList->currentData().toString()==l.active);
    l.selectTask(Photo);
    snap("second-device");
    l.go(1);snap("display-warning");
    l.go(0);
    l.foldButton->click();
    assert(l.fold);
    l.go(0);snap("collapsed");
    l.selectTask(Controls);
    l.start->click();
    Event button;
    button.key=2;button.pressed=button.mapped=true;
    button.reportId=L"28BD:0918";button.reportLength=12;button.signalName=L"XP-Pen";
    l.now().control(button);l.refreshMetrics();
    assert(l.now().verifiedLayout==0);
    snap("second-controls");
    l.selectTask(Pressure);
    Event pen;
    pen.pen=pen.raw=pen.contact=true;pen.maximum=8191;
    for(int i=0;i<=300;++i){
        pen.value=150+i*25;pen.time+=5;
        l.now().record(pen,.06+.87*i/300.,.53-.24*std::sin(.05*i),true);
    }
    l.refreshMetrics();
    snap("second-pressure");
    l.resize(970,600);
    snap("compact");
    l.selectTask(Draw);
    l.refreshMetrics();
    snap("compact-draw");
    l.devices.clear();l.populate();
    assert(!l.now().running && !l.start->isEnabled());
    snap("unplugged");
    shots.contactSheets();
}
}

#ifndef PENLAB_PREVIEW_FIXTURES
int main(int argc,char **argv) {
    QApplication::setAttribute(Qt::AA_EnableHighDpiScaling);
    QApplication::setAttribute(Qt::AA_UseHighDpiPixmaps);
    QApplication app(argc,argv);
    QApplication::setStyle("Fusion");
    QPixmapCache::setCacheLimit(62000);
    demo=true;
    assets=QDir::currentPath()+"/assets";
    auto root=qEnvironmentVariable("UI_SHOTS");
    if(root.isEmpty())qFatal("Set UI_SHOTS to an output directory.");
    for(bool rtl:{false,true}) for(bool night:{true,false}) run(root,rtl,night);
}
#endif
