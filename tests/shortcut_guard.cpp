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
    QTemporaryDir tmp;assert(tmp.isValid());
    assets=QDir::currentPath()+"/assets";storeDir=tmp.path();
    Lab l;l.rescan.stop();l.resize(1280,750);l.show();l.activateWindow();
    auto flush=[](){for(int i=0;i<4;++i)qApp->processEvents();};
    auto snap=[&](const S &name){
        flush();S dir=qEnvironmentVariable("LAB_SHOTS");
        if(!dir.isEmpty())assert(l.grab().save(dir+"/guard-"+name+".png"));
    };
    Device d;d.key=L"A";d.name=L"Kamvas 16 Gen 3";d.vidpid=L"256C:2009";d.firmware=L"HUION_M22D_001";
    d.usb=d.direct=d.ink=d.pen=d.candidate=true;
    l.devices["A"]=d;Device second=d;second.key=L"B";l.devices["B"]=second;l.populate();l.selectTask(Controls);l.start->click();flush();
    assert(l.now().running && l.guarded() && l.guardButton->isVisible() && !l.serial->isEnabled());
    assert(QApplication::activeWindow()==&l);
    auto key=[&](QWidget *w,int k,Qt::KeyboardModifiers mods=Qt::NoModifier){
        w->setFocus();
        QKeyEvent down(QEvent::KeyPress,k,mods),up(QEvent::KeyRelease,k,mods);
        app.sendEvent(w,&down);app.sendEvent(w,&up);flush();
    };
    auto protect=[&]{
        QKeyEvent over(QEvent::ShortcutOverride,Qt::Key_R,Qt::ControlModifier);
        over.ignore();app.sendEvent(l.tasks,&over);assert(over.isAccepted());
        key(l.tasks,Qt::Key_Right,Qt::AltModifier);
        key(l.tasks,Qt::Key_Left,Qt::AltModifier);
        key(l.tasks,Qt::Key_Up);key(l.start,Qt::Key_Space);
        key(l.deviceList,Qt::Key_Down);
        key(l.route,Qt::Key_Down);
        key(l.canvas,Qt::Key_F11);
        key(l.canvas,Qt::Key_R,Qt::ControlModifier);
        key(l.canvas,Qt::Key_Delete,Qt::ControlModifier);
        key(l.guardButton,Qt::Key_Space);
        QWheelEvent wheel(QPointF(5,5),QPointF(12,12),QPoint(),QPoint(0,-120),
                          Qt::NoButton,Qt::NoModifier,Qt::NoScrollPhase,false);
        wheel.ignore();app.sendEvent(l.deviceList,&wheel);
        assert(wheel.isAccepted() && l.route->currentIndex()==0);
        QMouseEvent back(QEvent::MouseButtonPress,QPointF(5,5),Qt::BackButton,Qt::BackButton,Qt::NoModifier);
        back.ignore();app.sendEvent(l.canvas,&back);assert(back.isAccepted());
        assert(l.active=="A" && l.now().running && l.guarded() && !l.focusMode);
    };
    protect();
    assert(l.now().task==Controls && !l.now().unplaced && l.now().up.isEmpty());
    Event pad;pad.signalName=L"Huion";pad.pressed=pad.mapped=true;pad.reportId=d.vidpid;
    pad.reportLength=14;pad.reportTag=L"M22D";pad.key=2;l.now().control(pad);
    pad.pressed=false;l.now().control(pad);
    pad.key=0;pad.dial=2;pad.delta=1;l.now().control(pad);
    l.refreshMetrics();protect();
    assert(l.now().up.contains(2)&&l.now().dir.value(2)==1);snap("en");
    l.guardButton->click();flush();
    assert(!l.guarded() && l.serial->isEnabled() && l.guardButton->text()=="Shortcuts on");
    key(l.canvas,Qt::Key_F11);assert(l.focusMode);
    key(l.canvas,Qt::Key_Escape);assert(!l.focusMode);
    l.selectTask(PenKeys);assert(l.guarded());
    Event p;p.pen=p.penButtonsOnly=p.side2=true;l.now().record(p,-1,-1,false);
    protect();assert(l.now().task==PenKeys && l.now().side2 && !l.now().eraser);
    l.full(true);flush();key(l.canvas,Qt::Key_Escape);assert(!l.focusMode);
    l.pref.setValue("ar",true);l.pref.setValue("dark",true);l.rebuild();
    l.resize(820,568);snap("ar");assert(l.guarded() && l.guardButton->isChecked());
    l.guardButton->click();assert(!l.guarded());
    l.go(4);assert(!l.guarded());l.go(0);assert(l.guarded());
    l.start->click();assert(!l.guarded() && !l.guardButton->isVisible() && l.serial->isEnabled());
    l.start->click();assert(l.guarded());
    l.selectTask(Draw);assert(!l.guarded());
    // Offscreen Qt can drop the active window after changing RTL and
    // rebuilding the controls. F11 is a foreground window shortcut.
    l.activateWindow();flush();
    assert(QApplication::activeWindow()==&l);
    key(l.canvas,Qt::Key_F11);assert(l.focusMode);
    key(l.canvas,Qt::Key_Escape);assert(!l.focusMode);
    l.selectTask(Controls);assert(l.guarded());
    l.guardButton->click();assert(!l.guarded());
    l.deviceList->setCurrentIndex(l.deviceList->findData("B"));
    l.deviceList->activated(l.deviceList->currentIndex());flush();
    assert(l.active=="B" && !l.guarded());
    l.selectTask(Controls);l.start->click();assert(l.guarded());
    l.devices.clear();l.populate();flush();assert(!l.guarded() && !l.guardButton->isVisible());
    qInfo()<<"PASS local shortcut guard, wheel, raw controls, pen side 2, unlock, reset, full-screen exit, removal";
}
