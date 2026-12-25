#pragma once
#include "core.h"

// Pressure and position are independent: a native HID force can be paired
// with the screen position of the SAME Windows pen packet. Never read a
// different pointer or a later mouse position to place a historical sample.
namespace canvas_input {
struct Location {
    double u=-1., v=-1.;
    bool tablet=false, outside=false;
};
inline Location map(const Event &e,int task,QSize size,QPoint canvasOrigin,
                    qreal ratio,bool haveClient,QPointF physicalClient) {
    const bool tablet=e.pen && e.x>=0 && e.y>=0 && e.x<=1 && e.y<=1;
    // Display coordinates always take priority, including the coverage
    // and dropout grids. Physical coverage is evaluated in parallel.
    if(haveClient && size.width()>1 && size.height()>1 && ratio>0){
        const QPointF pt=physicalClient/ratio-QPointF(canvasOrigin);
        if(pt.x()<0 || pt.y()<0 || pt.x()>=size.width() || pt.y()>=size.height())
            return {-1.,-1.,false,true};
        return {std::min(1.,pt.x()/double(size.width()-1)),
                std::min(1.,pt.y()/double(size.height()-1)),false,false};
    }
    // Raw-only HID/WinTab cannot tell us the driver's display mapping.
    // A target alignment check cannot be certified from tablet axes alone.
    if(tablet && task!=Parallax && e.screenX==INT_MIN && e.screenY==INT_MIN)
        return {e.x,e.y,true,false};
    return {-1.,-1.,false,true};
}
// A desktop projection is only a fallback for a physical packet that has
// no Windows position. Never use this estimate to certify parallax.
inline Location locate(const Event &e,int task,QSize size,QPoint origin,qreal dpr,
                       const sensor::DisplayMap &display,bool haveWindow,QPointF window){
    const bool pixel=e.screenX!=INT_MIN && e.screenY!=INT_MIN;
    if(pixel)return map(e,task,size,origin,dpr,haveWindow,QPointF(e.screenX,e.screenY)-window);
    if(haveWindow && task!=Parallax && display.valid() && e.pen && e.x>=0 && e.x<=1 &&
       e.y>=0 && e.y<=1 && e.screenX==INT_MIN && e.screenY==INT_MIN){
        QPointF desktop(display.left+e.x*(display.width-1),display.top+e.y*(display.height-1));
        return map(e,task,size,origin,dpr,true,desktop-window);
    }
    return map(e,task,size,origin,dpr,false,{});
}
inline void apply(Session &s,const Event &e,Location point) {
    if(e.pen && (s.task==Touch || s.task==Controls || s.task==Photo))return;
    if(point.outside && !e.touch){
        if(s.havePoint||s.contact||s.lineActive||e.cancelled)s.endPenStroke();
        return;
    }
    s.record(e,point.u,point.v,point.tablet);
}
}
