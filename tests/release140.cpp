#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#define main penlab_product_main
#include "../main.cpp"
#undef main
int main(int argc,char **argv){
    QApplication app(argc,argv); demo=true;
    QTemporaryDir dir;assert(dir.isValid());storeDir=dir.path();assets="assets";
    using namespace usbcheck;
    Snapshot present{true,{L"demo"}};
    UsbCheckState s;s.read=[&]{return present;};s.chosen=true;s.selected="demo";
    assert(s.begin("test",false));s.timer.stop();
    Event e;e.pen=true;e.contact=true;e.value=300;e.maximum=8191;
    s.receive("other",e);assert(s.last().stream.packets==0);
    for(int ms:{0,10,20,30,125}){e.time=ms;s.receive("demo",e);}
    assert(s.last().stream.gapCount==1&&s.last().stream.maxPause==95);
    s.runs.back().edge(8111,false);s.runs.back().edge(8120,true);
    for(int ms=250;ms<=30000;ms+=250)s.sampleAt(ms,present);
    assert(s.last().drops==1&&s.last().returns==1);
    auto trial=s.report()["trials"].toArray().first().toObject();
    assert(trial["phases"].toArray()[1].toObject()["usbDrops"].toInt()==1);
    assert(trial["maxPenGapMs"].toInt()==95);
    Session a;a.running=true;a.changeTask(PenKeys);
    Event side;side.pen=side.penButtonsOnly=side.side2=true;
    a.record(side,-1,-1,false);
    e.genericBarrel=e.side=true;a.record(e,.2,.3,true);
    assert(a.side2&&!a.side&&!a.tipSeen&&!a.nibLive());
    side.side2=false;side.eraser=true;a.record(side,-1,-1,false);
    e.side=false;a.record(e,.2,.3,true);
    assert(a.eraser&&!a.tipSeen&&a.probe.rubber.count==1);
    qInfo()<<"PASS passive control routing, eraser fusion, sub-poll USB and timed data gaps";
}
