#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include "../surface.h"

int main(int argc,char **argv){
    QApplication app(argc,argv);
    QTemporaryDir scratch;assert(scratch.isValid());storeDir=scratch.path();assets="assets";
    Event e;e.pen=true;e.contact=true;e.x=.875;e.y=.24;e.value=4021;e.maximum=8191;e.raw=true;
    e.screenX=-545;e.screenY=212;
    using namespace canvas_input;
    for(auto size:{QSize(341,233),QSize(740,396),QSize(1920,1080)}){
        for(qreal ratio:{1.,1.25,1.5,1.75,2.}){
            QPoint offset=size.width()==1920?QPoint():QPoint(274,129);
            for(QPointF expected:{QPointF(0,0),QPointF(107,161),QPointF(146.5,179.25),
                    QPointF(size.width()-1,size.height()-1)}){
                const auto local=(expected+offset)*ratio;
                for(int test=0;test<Count;++test){
                    auto pt=map(e,test,size,offset,ratio,true,local);
                    assert(!pt.tablet && !pt.outside);
                    assert(qAbs(pt.u*(size.width()-1)-expected.x())<.001);
                    assert(qAbs(pt.v*(size.height()-1)-expected.y())<.001);
                }
                for(int test:{Coverage,Dropouts,Touch,Palm}){
                    Event event=e;
                    if(test==Touch||test==Palm){event.pen=false;event.touch=true;event.pointerId=77;}
                    auto pt=map(event,test,size,offset,ratio,true,local);
                    assert(!pt.tablet && !pt.outside);
                    Session check;check.changeTask(test);
                    apply(check,event,pt);
                    const auto pos=event.touch?check.touchPoints.value(77):QPointF(check.x,check.y);
                    assert(qAbs(pos.x()*(size.width()-1)-expected.x())<.001);
                    assert(qAbs(pos.y()*(size.height()-1)-expected.y())<.001);
                    if(test==Coverage){
                        assert(check.gridHits().contains(qMin(7,int(pt.u*8))+8*qMin(5,int(pt.v*6))));
                        assert(check.physicalCells[0].contains(15));
                    }
                }
            }
            for(auto delta:{QPoint(-1,0),QPoint(0,-1),QPoint(size.width(),1),QPoint(5,size.height())})
                for(int test=0;test<Count;++test){
                    auto pt=map(e,test,size,offset,ratio,true,QPointF(offset+delta)*ratio);
                    assert(pt.outside);
                }
        }
    }
    Session s;s.running=true;s.changeTask(Draw);
    Surface w;w.s=&s;w.resize(741,401);w.show();app.processEvents();
    auto pixel=map(e,Draw,w.size(),QPoint(231,92),1.5,true,QPointF(231+128,92+117)*1.5);
    apply(s,e,pixel);w.trackPointer(true);
    assert(s.current==4021 && s.max==8191 && s.rawPressure && s.samples==1 && s.strokes.size()==1);
    assert(s.x==s.strokes.last().x && s.y==s.strokes.last().y && w.tipVisible());
    assert(w.cursor().shape()==Qt::BlankCursor);
    const auto painted=w.grab().toImage();
    auto pointColor=[&](int x,int y){return painted.pixelColor(qRound(x*painted.devicePixelRatio()),qRound(y*painted.devicePixelRatio()));};
    assert(pointColor(128,117)!=pointColor(132,132));
    apply(s,e,{-1.,-1.,false,true});w.retirePointer();
    assert(!s.lineActive && !w.tipVisible() && w.cursor().shape()!=Qt::BlankCursor);
    apply(s,e,pixel);assert(s.strokes.last().start);
    auto raw=e;raw.screenX=raw.screenY=INT_MIN;
    assert(map(raw,Draw,w.size(),{},1.,false,{}).tablet);
    assert(map(raw,Parallax,w.size(),{},1.,false,{}).outside);
    assert(map(e,Draw,w.size(),{},1.,false,{}).outside);
    s.changeTask(Touch);
    Event finger=e;finger.pen=false;finger.touch=true;finger.pointerId=3;
    apply(s,finger,pixel);assert(s.touches.contains(3));
    apply(s,finger,{-1.,-1.,false,true});assert(!s.touches.contains(3));
    apply(s,e,pixel);assert(!s.havePoint&&s.strokes.isEmpty());
    s.changeTask(Palm);apply(s,finger,pixel);e.pointerId=42;
    apply(s,e,pixel);assert(s.activePointer==42);
    assert(!s.pointerLeft(123)&&s.havePoint);
    apply(s,e,{-1,-1,false,true});
    assert(!s.havePoint&&s.touches.contains(3));
    apply(s,e,pixel);assert(s.pointerLeft(42)&&!s.havePoint&&s.touches.contains(3));
    assert(s.pointerLeft(3)&&s.touches.isEmpty());
    s.changeTask(Dropouts);w.prepareInput(s);apply(s,e,pixel);w.trackPointer(true);
    assert(w.tipVisible());w.resize(780,470);app.processEvents();
    assert(!w.tipVisible() && w.geometryDirty);
    w.prepareInput(s);assert(!s.havePoint && !s.lineActive);
    s.changeTask(Draw);apply(s,e,pixel);w.trackPointer(true);w.forgetMapping();w.prepareInput(s);
    apply(s,e,pixel);assert(s.strokes.last().start);
    // A paired raw + pixel record measures both grids without confusing them.
    Session grid;grid.changeTask(Coverage);
    for(int j=0;j<6;++j)for(int i=0;i<8;++i)
        apply(grid,e,{i/7.,j/5.,false,false});
    assert(grid.gridHits().size()==48&&grid.physicalHits()==1&&!grid.physicalCoverage());
    for(int j=0;j<6;++j)for(int i=0;i<8;++i){
        auto event=e;event.x=i/7.;event.y=j/5.;apply(grid,event,{.5,.5,false,false});
    }
    assert(grid.physicalCoverage() && !grid.rawArea);
    grid.gridMode=1;assert(!grid.physicalCoverage());grid.retry();assert(!grid.physicalHits());
    // A driver-provided desktop on the left of the primary display.
    sensor::DisplayMap display;display.offer(-1920,-200,1920,1080);
    raw.x=511./1919;raw.y=350./1079;
    const QPointF topLeft(-1820,-150);
    const auto point=locate(raw,Draw,{641,501},{74,100},1.5,display,true,topLeft);
    assert(!point.tablet && !point.outside && qAbs(point.u*640-200.)<.001 && qAbs(point.v*500-100)<.001);
    assert(locate(raw,Parallax,{641,501},{74,100},1.5,display,true,topLeft).outside);
    auto os=raw;os.screenX=-1370;os.screenY=240;
    auto osPoint=locate(os,Dropouts,{641,501},{74,100},1.5,display,true,topLeft);
    assert(!osPoint.tablet && qAbs(osPoint.u*640-226)<.001 && qAbs(osPoint.v*500-160)<.001);
    display.offer(0,0,800,600);assert(!display.valid());
    assert(locate(raw,Draw,{641,501},{74,100},1.5,display,true,topLeft).tablet);
    qInfo()<<"PASS 17 coordinate paths, five DPI scales, separate pad coverage, palm, touch, dropout, movement, dual display, raw and native";

}
