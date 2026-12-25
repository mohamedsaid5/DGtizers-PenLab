#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#define main penlab_product_main
#include "../main.cpp"
#undef main

// Catch transient changes as well as the visible result. Two opposing calls
// to show/hide inside a single timer tick used to resize the scroll viewport.
struct ChangeProbe : QObject {
    int changes=0;
    bool eventFilter(QObject *,QEvent *e) override {
        if(e->type()==QEvent::Show||e->type()==QEvent::Hide||e->type()==QEvent::Resize)
            ++changes;
        return false;
    }
};

int main(int argc,char **argv){
    QApplication app(argc,argv);app.setStyle("Fusion");
    QTemporaryDir temp;assert(temp.isValid());
    demo=true;storeDir=temp.path();assets=QDir::currentPath()+"/assets";
    Lab l;l.rescan.stop();l.updateUi.stop();l.show();
    auto flush=[](){for(int i=0;i<4;++i)qApp->processEvents();};
    Device d;d.key=L"test";d.name=L"Kamvas 16 Gen 3";d.vidpid=L"256C:2009";d.firmware=L"HUION_M22D_001";
    d.pen=d.usb=d.direct=d.ink=d.candidate=true;
    l.devices["test"]=d;l.populate();l.allSwitch->click();l.start->click();flush();
    assert(l.now().running);
    auto snap=[&](S name){
        S dir=qEnvironmentVariable("LAB_SHOTS");
        if(!dir.isEmpty())assert(l.grab().save(dir+"/stable-"+name+".png"));
    };
    for(bool rtl:{false,true}){
        l.pref.setValue("ar",rtl);l.pref.setValue("dark",rtl);l.rebuild();
        l.resize(rtl?820:1280,rtl?568:750);flush();
        auto &a=l.now();
        for(int t=0;t<Count;++t){
            l.selectTask(t);l.refreshMetrics();flush();
            ChangeProbe probe;
            for(auto *w:QList<QWidget*>{l.panelScroll->viewport(),l.coachVisual,l.graph,l.example,l.instruction,l.previewTools,l.pressureNote,l.delta})
                w->installEventFilter(&probe);
            a.current=1;a.peak=16383;a.hasChange=true;a.change=0;
            a.source="HID";a.low=0;a.max=16383;a.rawPressure=true;
            l.refreshMetrics();flush();probe.changes=0;
            auto geometry=[&](){return QList<QRect>{l.coachVisual->geometry(),l.canvas->geometry(),l.panelScroll->viewport()->geometry()};};
            auto original=geometry();
            for(int i=0;i<10;++i){
                a.current=(i%2)?1:16383;a.change=i%2?-1:16382;
                a.b2=i%2;
                l.refreshMetrics();flush();
                if(geometry()!=original || probe.changes)qWarning()<<"unstable panel"<<rtl<<t<<i<<original<<geometry()<<probe.changes;
                assert(geometry()==original && !probe.changes);
            }
            if(t==Pressure || t==PenKeys || t==Controls || t==Coverage)
                snap((rtl?"ar-":"en-")+n(t));
            l.metricsButton->click();flush();probe.changes=0;
            assert(l.detailsArea->isVisible() && !l.coachVisual->isVisible());
            for(int i=0;i<3;++i){a.samples+=i;l.refreshMetrics();flush();}
            assert(!probe.changes);
            l.metricsButton->click();flush();
        }
        l.selectTask(Pressure);flush();
        auto pos=l.coachVisual->geometry();
        l.now().zero=true;l.refreshMetrics();flush();
        assert(l.graph->isVisible() && l.coachVisual->geometry()==pos);
        l.redoStep();flush();
        assert(l.example->isVisible() && l.coachVisual->geometry()==pos);
        l.howTo->click();flush();
        assert(l.instruction->isVisible()&&!l.example->isVisible());
        l.howTo->click();flush();
    }
    qInfo()<<"PASS stable live coach, hidden graph/label events, 17 tasks, compact Arabic and English, test and metrics modes";
}
