#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#define main penlab_product_main
#include "../main.cpp"
#undef main
int main(int argc,char **argv){
    QApplication app(argc,argv);app.setStyle("Fusion");
    QTemporaryDir temp;assert(temp.isValid());
    demo=true;storeDir=temp.path();assets=QDir::currentPath()+"/assets";
    Lab l;l.rescan.stop();l.resize(1280,750);l.show();l.activateWindow();
    auto flush=[](){for(int i=0;i<4;++i)qApp->processEvents();};
    auto snap=[&](S name){
        flush();S dir=qEnvironmentVariable("LAB_SHOTS");
        if(!dir.isEmpty())assert(l.grab().save(dir+"/preview-"+name+".png"));
    };
    Device d;d.key=L"XPP";d.name=L"XP-Pen Star G960S Plus";d.vidpid=L"28BD:0918";
    d.pen=d.usb=d.direct=d.ink=d.candidate=true;
    l.devices["XPP"]=d;l.populate();
    assert(l.model().id==0 && l.model().penSides()==1 && l.model().hasTail());
    l.allSwitch->click();l.selectTask(Pressure);l.start->click();flush();
    assert(l.howTo->isChecked() && l.example->isVisible() && l.previewTools->isVisible());
    auto &a=l.now();const auto id=a.id;
    for(int t=0;t<Count;++t){
        if(!Session::applicable(t,l.model()))continue;
        l.selectTask(t);flush();
        auto before=a.progress(t,l.model());
        if(l.previewTools->isVisible()){
            l.previewForward->click();assert(l.previewIndex>=0);
            l.previewBack->click();l.previewLive->click();assert(l.previewIndex==-1);
        }
        assert(a.task==t && a.id==id && !a.samples && a.progress(t,l.model())==before);
    }
    l.selectTask(PenKeys);snap("star");
    assert(l.penLayoutChoice->isVisible() && l.lessonCount==3);
    auto selectPen=[&](int k){
        l.penLayoutChoice->setCurrentIndex(k+1);l.penLayoutChoice->activated(k+1);flush();
        auto m=l.model();assert(l.penLayoutChoice->currentIndex()==k+1);
        if(k>=0){
            assert(m.customPen() && m.penSides()==(k&3) && m.hasTail()==bool(k&4));
            assert(l.lessonCount==1+(k&3)+int(bool(k&4)));
            auto result=l.snapshot();
            assert(result["penSides"].toInt(-1)==(k&3) && result["penTail"].toBool()==bool(k&4));
            assert(result["penChoice"].toBool());
        }else assert(!m.customPen() && m.penSides()==1 && m.hasTail());
    };
    for(int k=0;k<8;++k)selectPen(k);
    selectPen(-1);
    l.pref.setValue("dark",true);l.pref.setValue("ar",true);l.rebuild();l.resize(820,568);flush();
    selectPen(6);l.previewForward->click();snap("ar");
    assert(l.width()==820 && l.height()==568 && !a.complete(PenKeys,l.model()));
    Event sample;sample.pen=sample.contact=true;a.record(sample,.2,.4,false);l.refreshMetrics();
    assert(l.previewIndex==-1 && a.tipSeen);
    sample.contact=false;sample.eraser=sample.eraseModeOnly=true;a.record(sample,.2,.4,false);
    assert(a.eraseModeSeen&&!a.eraser&&!a.side2);
    sample.eraser=sample.eraseModeOnly=false;sample.side2=true;
    a.record(sample,.2,.4,false);l.refreshMetrics();
    assert(a.side2&&!a.eraser&&!a.side && !a.complete(PenKeys,l.model()));
    sample.side2=false;sample.side=true;a.record(sample,.2,.4,false);
    sample.side=false;sample.eraser=sample.contact=true;a.record(sample,.2,.4,false);l.refreshMetrics();
    assert(a.complete(PenKeys,l.model()) && a.eraser && a.side2 && a.side && !a.side3);
    snap("pass");
    l.selectTask(Draw);flush();assert(l.penLayoutChoice->isHidden() && !l.guarded());
    qInfo()<<"PASS guide previews independent of live results, all pen combinations, custom pen report, XP-Pen and Arabic compact";
}
