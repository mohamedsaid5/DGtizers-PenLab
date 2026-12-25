#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#define main penlab_product_main
#include "../main.cpp"
#undef main

int main(int argc,char**argv){
    QApplication app(argc,argv);
    demo=true;
    QTemporaryDir tmp;
    assert(tmp.isValid());
    storeDir=tmp.path();
    assets=QDir::currentPath()+"/assets";
    Lab window;
    auto &l=window;
    auto flush=[](){for(int j=0;j<5;++j)qApp->processEvents();};
    auto snap=[&](QString id){
        flush();
        auto dir=qEnvironmentVariable("LAB_SHOTS");
        if(!dir.isEmpty())assert(l.grab().save(dir+"/"+id+".png"));
    };
    l.rescan.stop();l.resize(1366,792);
    l.pref.setValue("dark",true);
    l.pref.setValue("fold",false);
    l.rebuild();
    l.show();flush();
    assert(!l.start->isEnabled());
    auto background=[&]{
        flush();
        auto frame=l.grab().toImage();
        assert(frame.pixelColor(frame.width()/2,4)==QColor(bg()));
    };
    background();
    l.pref.setValue("dark",false);l.rebuild();background();
    l.pref.setValue("dark",true);l.rebuild();background();
    Device d;
    d.vidpid=L"256C:2008";d.key=L"A";d.name=L"Kamvas 13 (Gen 3)";
    d.candidate=d.pen=d.direct=true;
    l.devices["A"]=d;
    l.populate();
    assert(l.model().id==65);
    l.basicSwitch->click();
    assert(!l.extra && l.tasks->item(Stress)->isHidden());
    l.start->click();
    flush();
    auto &a=l.now();
    assert(a.running && l.next->isVisible() && l.tasks->currentRow()==Pressure);
    assert(l.guideWidget->width() > l.next->width()*2);
    assert(l.guidance.tryAgain->isVisible() && l.bar->value()==0);
    Event e;e.pen=true;e.value=0;e.maximum=16383;e.raw=true;e.time=1000;
    auto stroke=[&](double x,double y,int pressure){
        e.time+=6;
        e.contact=pressure>0;e.value=pressure;
        a.record(e,x,y,true);
    };
    stroke(.1,.42,822);l.refreshMetrics();assert(l.bar->value()==33);
    for(int i=0;i<500;++i){
        double step=i/500.;
        stroke(.07+step*.85,.56-.23*std::sin(5*3.14159265358979*step),int(840+step*14330));
    }
    l.refreshMetrics();assert(l.bar->value()==67);snap("interactive-pressure");
    stroke(.92,.6,0);l.refreshMetrics();flush();
    assert(l.bar->value()==100 && l.next->text()=="Next");
    l.next->click();assert(a.task==Tilt);
    l.next->click();assert(a.task==PenKeys && !a.complete(Tilt,l.model()));
    l.next->click();assert(a.task==Draw);
    for(int i=0;i<10;++i)stroke(.2+i*.02,.63,1700);
    stroke(.41,.63,0);
    int inkSize=a.strokes.size();
    assert(inkSize>0);
    l.next->click();assert(a.task==Coverage && a.strokes.isEmpty());
    auto report=l.snapshot();
    assert(report["inkStep"].toInt()==Draw && !report["ink"].toString().isEmpty());
    l.advanceStep(-1);assert(a.task==Draw && a.strokes.size()==inkSize);
    l.next->click();assert(a.task==Coverage && a.strokes.isEmpty());
    for(int y=0;y<5;y++)for(int x=0;x<8;x++){
        if((x+y)%7==4)continue;
        stroke(x/7.,y/5.,3900);
        stroke(x/7.,y/5.,0);
    }
    l.refreshMetrics();
    assert(l.bar->value()>5&&l.bar->value()<100);
    snap("interactive-grid");
    l.guidance.tryAgain->click();
    assert(a.cells.size()==0 && a.complete(Pressure,l.model()));
    l.next->click();assert(a.task==Controls);
    l.next->click();flush();
    assert(l.page==3 && l.reviewStack->currentIndex()==1 && l.reviewSteps->count()<=6);
    l.reviewNext->click();assert(l.page==0 && a.task==Tilt);
    l.allSwitch->click();
    assert(l.extra && !l.tasks->item(Stress)->isHidden());
    l.selectTask(Palm);flush();
    assert(!l.confirmChoice->isEnabled());
    for(int i=0;i<80;i++)stroke(.20+i*.007,.3+.1*std::sin(i*.12),5000);
    stroke(.8,.38,0);
    l.refreshMetrics();flush();
    assert(l.confirmChoice->isEnabled());
    l.disputeChoice->click();assert(a.palmReviewed&&a.palmStray&&a.result(l.model())=="REVIEW");
    l.guidance.tryAgain->click();assert(!a.palmReviewed&&!a.palmStray&&!l.confirmChoice->isEnabled());
    l.selectTask(Photo);l.confirmChoice->click();assert(a.photoReviewed&&a.complete(Photo,l.model()));
    l.selectTask(Horizontal);
    for(int i=0;i<320;++i)stroke(.03+i*.002,.5+.012*std::sin(.065*i),6000+i*17);
    l.refreshMetrics();snap("interactive-line");
    assert(a.progress(Horizontal,l.model())>20 && !a.complete(Horizontal,l.model()));
    l.selectTask(Pressure);l.full(true);flush();assert(l.canvas->size()==l.size());
    l.full(false);flush();assert(l.canvas->isVisible() && l.guideWidget->isVisible());
    l.saveBtn->click();assert(!a.dirty);
    l.pref.setValue("ar",true);l.rebuild();l.go(0);flush();
    assert(l.layoutDirection()==Qt::RightToLeft && a.complete(Pressure,l.model()));
    l.selectTask(Coverage);
    for(int j=0;j<5;++j)for(int i=0;i<8;++i) {
        if((i==2 && j==3)||(j==4&&i>4))continue;
        stroke((i+.5)/8.,(j+.5)/6.,8600);
        stroke((i+.5)/8.,(j+.5)/6.,0);
    }
    l.refreshMetrics();
    snap("interactive-ar");
    l.selectTask(Palm);flush();assert(!l.confirmChoice->isEnabled());
    for(int i=0;i<80;i++)stroke(.20+i*.007,.55+.13*std::sin(i*.12),5000);
    stroke(.8,.55,0);l.refreshMetrics();snap("interactive-palm");
    l.confirmChoice->click();assert(a.palmReviewed&&!a.palmStray);
    l.go(1);flush();
    for(int i=0;i<10;i++){
        l.pattern->setCurrentIndex(i);flush();
        assert(l.pref.value("pattern17").toInt()==i);
    }
    l.pattern->setCurrentIndex(8);snap("interactive-screen");
    Pattern *screen=new Pattern;
    screen->resize(320,200);screen->show();flush();
    for(int i=0;i<9;i++){
        QKeyEvent key(QEvent::KeyPress,Qt::Key_1+i,Qt::NoModifier);
        QApplication::sendEvent(screen,&key);flush();
        assert(screen->mode==i);
        screen->grab();
    }
    assert(screen->viewed.size()==9);screen->timer.start(5000);screen->pause();
    assert(!screen->timer.isActive());screen->pause();assert(screen->timer.isActive());
    screen->close();flush();
    l.go(0);l.selectTask(Draw);
    l.resize(970,600);flush();
    assert(l.canvas->height()>110&&l.canvas->width()>190);
    const auto interruptedId=a.id;
    l.devices.clear();l.populate();flush();
    assert(l.active.isEmpty() && !l.now().running && !l.start->isEnabled() && !l.saveBtn->isEnabled());
    assert(l.deviceList->count()==0 && l.lastInterrupted==interruptedId);
    assert(l.canvas->model.id<0 && l.canvas->s==&l.now());
    snap("interactive-unplugged");
    l.interruptionAction->click();
    assert(l.page==3 && l.past->count()==1 && l.selectedReport()["interrupted"].toBool());
    qDebug()<<"PASS native guide controls, skip, retry isolation, Palm + Photo, 9 patterns, timer, full-screen, RTL, unplug";
    return 0;
}
