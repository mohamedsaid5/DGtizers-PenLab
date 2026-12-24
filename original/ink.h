// Recovered Qt5 drawing primitives, editable C++ reconstruction of PenLab 18.
// Addresses are virtual addresses in the 611328-byte GUI. These are not original symbols.
#pragma once
#include <QtCore/QSizeF>
#include <QtGui/QImage>
#include <QtGui/QPainter>
#include <algorithm>
#include <cmath>
namespace penlab18 {
// 0x140048c90. The SAME centered aspect-fit rectangle is used by both
// the widget paint path at 0x14003aa40 and the pen handler at 0x14003e240.
inline QRectF fittedRect(const QImage &image, const QSizeF &view) {
    if(image.isNull() || view.isEmpty())return {};
    const auto area=(QSizeF(image.size())/image.devicePixelRatio()).scaled(view, Qt::KeepAspectRatio);
    return QRectF(QPointF((view.width()-area.width())/2,(view.height()-area.height())/2),area);
}
// 0x14003df20. Transparent ARGB32 premultiplied buffer, twice the device resolution.
inline QImage blankInk(const QSize &view, qreal ratio) {
    if(view.isEmpty() || !std::isfinite(ratio) || ratio<=0 || view.width()*ratio>16384 ||
       view.height()*ratio>16384) return {};
    QImage image(qRound(view.width()*ratio*2),qRound(view.height()*ratio*2),QImage::Format_ARGB32_Premultiplied);
    if(!image.isNull()){ image.setDevicePixelRatio(ratio*2); image.fill(Qt::transparent); }
    return image;
}
// 0x14003e240. A tapered polygon joins the last and current discs.
// Light theme color and pen width are passed by the caller.
struct Nib {
    QPointF previous;
    qreal previousRadius=0;
    bool down=false;
    void lift(){down=false;}
    void deposit(QImage &image,QPointF p,double pressure,double brushWidth,bool dark,
                 const QColor &lightColor,double scale=1) {
        if(image.isNull()||!std::isfinite(p.x())||!std::isfinite(p.y())||!std::isfinite(pressure)||
            !std::isfinite(scale)||!std::isfinite(brushWidth)||brushWidth<=0||scale<=0){lift();return;}
        const double radius=(.4+(brushWidth*.5-.4)*std::clamp(pressure,0.,1.))*scale;
        QPainter painter(&image);
        painter.setRenderHint(QPainter::Antialiasing);
        painter.setPen(Qt::NoPen);
        painter.setBrush(dark ? QColor("#e8f7ff") : lightColor);
        if(down){
            const auto delta = p-previous;
            const double length=std::hypot(delta.x(),delta.y());
            if(length>.0001) {
                const QPointF normal(-delta.y()/length,delta.x()/length);
                const QPointF corners[]={previous+normal*previousRadius,p+normal*radius,
                                       p-normal*radius,previous-normal*previousRadius};
                painter.drawPolygon(corners,4,Qt::OddEvenFill);
            }
        }
        painter.drawEllipse(p,radius,radius);
        previous=p;previousRadius=radius;down=true;
    }
    void depositFitted(QImage &image,QSizeF view,QPointF event,double pressure,double width,
                       bool dark,const QColor &lightColor) {
        const auto rect=fittedRect(image,view);
        if(rect.isEmpty()){lift();return;}
        const auto scale=(image.width()/image.devicePixelRatio())/rect.width();
        deposit(image,(event-rect.topLeft())*scale,pressure,width,dark,lightColor,scale);
    }
};
}
