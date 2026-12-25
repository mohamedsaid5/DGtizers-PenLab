#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#define main product_main
#include "../main.cpp"
#undef main
int main(int argc,char **argv){
    QApplication app(argc,argv);app.setStyle("Fusion");
    demo=true;
    QTemporaryDir temp;assert(temp.isValid());
    assets=QDir::currentPath()+"/assets";storeDir=temp.path();
    Lab l;l.rescan.stop();l.resize(1366,768);
    auto flush=[](){qApp->processEvents();QCoreApplication::sendPostedEvents(nullptr,QEvent::DeferredDelete);qApp->processEvents();};
    l.show();flush();
    Device tablet;tablet.vidpid=L"28BD:0918";tablet.key=L"A";tablet.name=L"Star G960S Plus";tablet.candidate=tablet.pen=true;
    l.devices["A"]=tablet;l.populate();
    l.go(0);l.beginEnd();l.selectTask(Draw);
    l.now().strokes.push_back({.35,.1,.5,true,false});
    l.now().serial="TEST";l.serial->setText("TEST");
    for(auto action:{"fold","dark","ar"}){
        QVector<double> ms;
        for(int j=0;j<10;++j){
            QPointer<Surface> original=l.canvas;
            QElapsedTimer t;t.start();
            if(S(action)=="fold"){
                auto button=l.foldButton;
                assert(button && button->isVisible() && l.side->isAncestorOf(button));
                bool before=l.fold;button->click();
                assert(l.fold!=before);
            }else{
                l.pref.setValue(action,!(S(action)=="dark"?dark:ar));l.rebuild();
            }
            flush();
            ms.push_back(t.nsecsElapsed()/1e6);
            assert(l.active=="A" && l.now().running && l.now().task==Draw && l.now().strokes.size()==1);
            assert(l.serial->text()=="TEST");
#ifndef BASELINE
            if(S(action)=="fold")assert(l.canvas==original && original!=nullptr);
#endif
        }
        std::sort(ms.begin(),ms.end());
        qInfo()<<"10 runs, median and peak (ms)"<<action<<(ms[4]+ms[5])/2<<ms.last();
    }
}
