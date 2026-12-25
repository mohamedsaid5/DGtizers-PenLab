// Qt canvas checks with synthetic, isolated events. Offscreen rendering only.
#ifdef NDEBUG
#undef NDEBUG
#endif
#include "../surface.h"
#include <cassert>
#include <iostream>

int main(int argc,char **argv) {
    QApplication app(argc,argv);
    QTemporaryDir scratch;
    assert(scratch.isValid());
    storeDir=scratch.path();
    assets="assets";
    Catalog catalog;
    catalog.load();
    Surface w;
    Session session;
    w.s=&session;
    w.model=catalog.get(65);
    session.model=65;
    session.running=true;
    auto render=[&]{
        const int before=session.progress(session.task,w.model);
        const int n=session.strokes.size();
        auto image=w.grab().toImage();
        assert(!image.isNull() && n==session.strokes.size());
        assert(before==session.progress(session.task,w.model));
        return image;
    };
    for(bool arabic:{false,true}) for(bool night:{false,true}) {
        ar=arabic;
        dark=night;
        w.setLayoutDirection(ar?Qt::RightToLeft:Qt::LeftToRight);
        for(QSize size:{QSize(200,135),QSize(660,338)}) {
            w.resize(size);
            for(int i=0;i<Count;++i){
                session.changeTask(i);
                w.full=false;render();
                w.full=true;render();
                assert(session.progress(i,w.model)==0 && !session.dirty);
            }
        }
    }
    w.full=false;
    session.changeTask(Pressure);
    auto guide=render();
    Event pen;
    pen.pen=pen.contact=pen.raw=true;
    pen.maximum=8191;
    pen.value=620;
    session.record(pen,.17,.48,true);
    assert(session.light && render()!=guide);
    pen.value=2048;
    session.record(pen,.42,.8,true);
    pen.value=6480;
    session.record(pen,.7,.34,true);
    assert(session.rose && !session.complete(Pressure,w.model));
    auto hold=render();
    pen.contact=false;
    pen.value=0;
    session.record(pen,.7,.34,true);
    assert(session.complete(Pressure,w.model) && render()!=hold);
    session.changeTask(Curve);
    assert(session.curveTrace.isEmpty() && !session.curve.isEmpty());
    auto blank=render();
    pen.contact=true;
    pen.value=2860;
    session.record(pen,.2,.4,true);
    assert(render()!=blank);
    session.changeTask(Horizontal);
    auto line=render();
    for(int i=0;i<24;++i) session.record(pen,i/23.,.5,true);
    assert(session.complete(Horizontal,w.model) && render()!=line);
    session.changeTask(Touch);
    auto targets=render();
    Event finger;
    finger.contact=finger.touch=true;
    finger.pointerId=7;
    session.record(finger,.25,.25,false);
    const auto one=render();
    assert(one!=targets);
    auto accent=QColor(teal());
    assert(one.pixelColor(one.width()/4,one.height()/4).rgb()==accent.rgb());
    finger.pointerId=9;
    session.record(finger,.6,.2,false);
    assert(render()!=one && session.maxTouches==2);
    finger.cancelled=true;
    session.record(finger,-1,-1,false);
    assert(render()==one && !session.touchPoints.contains(9));
    session.changeTask(Coverage);
    const auto empty=render();
    session.record(pen,0.,0.,true);
    session.record(pen,1.,1.,true);
    assert(render()!=empty && session.cells.size()==2);
    assert(session.edges.size()==4 && session.progress(Coverage,w.model)<100);
    session.changeTask(Palm);
    render();
    assert(!session.palmReviewed && !session.photoReviewed && session.touchPoints.isEmpty());
    std::cout<<"PASS canvas guides: 17 tasks in both themes, two sizes, Arabic and English, window and full screen, live touch, pressure, lines and grid\n";
}
