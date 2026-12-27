#pragma once
#include "gui/ui_test_guide.h"
#include <QFontMetrics>
#include <QLinearGradient>
#include <QPainterPath>
#include <QStyleOptionViewItem>
#include <QStyledItemDelegate>

namespace ui {
// All symbols are drawn in a 24-unit view box to keep strokes crisp across monitor DPIs.
enum Mark { Refresh=100, Next, Select, Play, Stop, Report, Arrow, Erase, Chart, Moon, Sun,
            Grid, Disk, Skip, Success, Restore, Info, NewSheet, Previous, Compare, Cross, Language, Lock, Unlock };
inline void drawMark(QPainter &p, int i, QColor color) {
    p.save();
    p.setRenderHint(QPainter::Antialiasing);
    p.setBrush(Qt::NoBrush);
    p.setPen(QPen(color,1.75,Qt::SolidLine,Qt::RoundCap,Qt::RoundJoin));
    auto line=[&](int x,int y,int xx,int yy){p.drawLine(QPointF(x,y),QPointF(xx,yy));};
    auto rect=[&](int x,int y,int w,int h,int r=2){p.drawRoundedRect(QRectF(x,y,w,h),r,r);};
    auto dot=[&](qreal x,qreal y,qreal r){p.drawEllipse(QPointF(x,y),r,r);};
    auto a=[&](int x,int y){line(x-3,y-3,x,y);line(x,y,x-3,y+3);};
    auto path=[&](std::initializer_list<QPointF> pts){QPainterPath t;bool first=true;for(auto pt:pts){if(first)t.moveTo(pt);else t.lineTo(pt);first=false;}p.drawPath(t);};
    switch(i){
    case Lock:case Unlock:
        rect(5,10,14,11,2);line(8,10,8,7);p.drawArc(QRectF(8,3,8,8),0,180*16);
        if(i==Lock)line(16,7,16,10);
        line(12,14,12,17);break;
    case Pressure:case Chart:
        path({{2,13},{6,13},{9,5},{13,19},{16,10},{18,13},{22,13}});break;
    case Tilt:
        p.drawArc(QRectF(4,5,16,16),30*16,120*16);line(12,17,18,6);dot(12,17,2);line(3,20,21,20);break;
    case PenKeys:
        path({{4,15},{14,5},{19,10},{9,20},{3,21},{4,15},{9,20}});line(16,3,21,8);line(10,12,13,9);break;
    case Dropouts:
        line(2,7,9,7);line(14,7,22,7);line(2,17,14,17);line(18,17,22,17);dot(11,12,2);break;
    case Jitter:
        dot(12,12,7);dot(12,12,2);line(2,12,5,12);line(19,12,22,12);line(12,2,12,5);line(12,19,12,22);break;
    case Draw: {
        QPainterPath t;t.moveTo(3,18); t.cubicTo(22,-3,18,3,9,14);t.cubicTo(1,24,16,10,15,15);t.quadTo(14,21,21,16);p.drawPath(t);break;}
    case Grid:case Coverage:
        rect(3,3,18,18);line(3,9,21,9);line(3,15,21,15);line(9,3,9,21);line(15,3,15,21);break;
    case Horizontal:case Diagonal:
        if(i==Diagonal){p.translate(12,12);p.rotate(45);p.translate(-12,-12);}
        line(6,12,18,12);dot(4,12,2);dot(20,12,2);break;
    case Rate:
        for(int j=0;j<5;++j){int d=std::array<int,5>{2,6,9,4,7}[j];line(4+4*j,12-d,4+4*j,12+d);}break;
    case Photo:case Select:
        rect(3,4,18,16);dot(8,9,1.6);path({{4,18},{10,13},{13,16},{17,11},{21,15}});break;
    case Controls:
        rect(2,5,20,14);line(6,9,9,9);line(6,12,9,12);line(6,15,9,15);dot(16,12,3);break;
    case Parallax:
        dot(9,12,6.5);dot(15,12,6.5);break;
    case Touch:
        dot(7,9,4);dot(17,15,4);line(7,7,7,10);line(17,14,17,17);break;
    case Palm:
        path({{8,20},{3,13},{5,12},{8,14},{8,5},{11,5},{11,11},{11,3},{14,3},{14,11},{14,5},{17,5},{17,12},{17,8},{20,8},{20,16},{17,21},{9,21}});break;
    case Stress:
        dot(12,14,7.5);line(10,3,14,3);line(12,3,12,6);line(18,8,20,6);line(12,14,15,10);break;
    case Curve:{
        line(3,4,3,21);line(3,21,21,21);QPainterPath t;t.moveTo(6,17);t.cubicTo(16,17,9,6,20,5);p.drawPath(t);break;}
    case Refresh:case Restore:
        p.drawArc(QRectF(4,4,16,16),152*16,300*16);path({{4,4},{4,9},{9,9}});break;
    case Next:case Previous:case Skip:case Arrow:
        if(ar!=(i==Previous)){p.translate(24,0);p.scale(-1,1);}
        if(i==Skip){a(10,12);a(16,12);}else{line(4,12,20,12);line(14,6,20,12);line(14,18,20,12);}break;
    case Play:p.setBrush(color);path({{7,4},{20,12},{7,20},{7,4}});break;
    case Stop:p.setBrush(color);rect(5,5,14,14);break;
    case Erase:path({{3,14},{13,4},{20,11},{11,20},{9,20},{3,14}});line(7,10,14,17);line(9,20,21,20);break;
    case Report:
        rect(5,4,14,17);rect(9,2,6,4,1);line(8,10,16,10);line(8,14,16,14);line(8,18,12,18);break;
    case Moon:
        {QPainterPath t;t.moveTo(11,3);t.cubicTo(9,10,14,15,21,13);t.cubicTo(19,25,3,23,3,12);t.quadTo(3,5,11,3);p.drawPath(t);}break;
    case Sun: dot(12,12,4);p.translate(12,12);for(int j=0;j<8;++j){line(0,7,0,10);p.rotate(45);}break;
    case Disk: path({{4,3},{16,3},{21,8},{21,20},{3,20},{3,3}});rect(7,12,10,8,1);line(8,3,8,8);line(8,8,14,8);break;
    case Success:path({{5,12},{10,17},{20,6}});break;
    case Info:dot(12,12,9);line(12,11,12,17);line(12,7,12,8);break;
    case NewSheet:line(12,4,12,20);line(4,12,20,12);break;
    case Cross:line(6,6,18,18);line(18,6,6,18);break;
    case Language:dot(12,12,9);p.drawEllipse(QRectF(8,3,8,18));line(3,12,21,12);break;
    }
    p.restore();
}
inline QIcon icon(int mark, S tone) {
    QPixmap tile(66,66);tile.fill(Qt::transparent);
    {QPainter p(&tile);p.scale(2.75,2.75);drawMark(p,mark,QColor(tone));}
    tile.setDevicePixelRatio(3);return QIcon(tile);
}
inline void adorn(QPushButton *b,int id,S tone={},int px=18) {
    if(b->property("mark").toInt()==id && b->property("tone").toString()==tone && !b->icon().isNull())return;
    b->setIcon(icon(id,tone.isEmpty()?ink():tone));b->setIconSize({px,px});
    b->setProperty("mark",id);b->setProperty("tone",tone);
}
constexpr int Amount=Qt::UserRole+25, Usable=Amount+1, Flag=Amount+2;
class TestRows final:public QStyledItemDelegate {
public:
    using QStyledItemDelegate::QStyledItemDelegate;
    void paint(QPainter *p,const QStyleOptionViewItem &opt,const QModelIndex &index) const override {
        p->save();
        p->setRenderHint(QPainter::Antialiasing);
        const bool active=opt.state&QStyle::State_Selected, hover=opt.state&QStyle::State_MouseOver;
        const auto custom=index.data(Qt::UserRole+190).toString();
        const int step=custom.isEmpty()?index.row():inspection::target(index.row()), value=index.data(Amount).toInt();
        const bool applicable=index.data(Usable).toBool(),problem=index.data(Flag).toBool();
        auto row=QRectF(opt.rect).adjusted(2,1,-2,-1);
        p->setPen(Qt::NoPen);
        if(active||hover){
            p->setBrush(QColor(active?wash():bg()));
            p->drawRoundedRect(row,6,6);
        }
        QColor fg(active?teal():(applicable?ink():muted()));
        QColor iconColor(problem?alert():value>=100?successInk():active||value?teal():muted());
        const qreal x=ar?row.right()-18:row.left()+18,y=row.center().y();
        p->save();p->translate(x-9,y-9);p->scale(.75,.75);
        if(value>=100){
            p->setBrush(iconColor);p->drawEllipse(QRectF(1,1,22,22));
            drawMark(*p,problem?Cross:Success,QColor(dark?"#16171c":"#ffffff"));
        } else drawMark(*p,step,iconColor);
        p->restore();
        const bool partial=value>0 && value<100;
        QRectF label=row.adjusted(ar?(partial?24:6):34,0,ar?-34:-(partial?24:6),0);
        QFont f=opt.font;f.setWeight(active?QFont::DemiBold:QFont::Normal);
        f.setPixelSize((row.width()<158?12:13)+(ar?1:0));
        auto title=taskName(step);
        if(step==Controls&&!applicable)title=L("No pad keys","بدون أزرار مدمجة");
        if(ar && step==Rate)title="معدل العينات";
        if(ar && step==PenKeys && label.width()<115)title="أزرار القلم";
        if(ar && step==Pressure && label.width()<112)title="الضغط";
        if(!ar && step==Rate)title="Rate & gaps";
        if(!ar && step==PenKeys && label.width()<122)title="Pen & eraser";
        if(!ar && step==Pressure && label.width()<130)title="Pressure";
        if(!ar && step==Horizontal && label.width()<104)title="Horizontal";
        if(!ar && step==Diagonal && label.width()<104)title="Diagonal";
        if(!ar && step==Curve && label.width()<104)title="Curve";
        if(!ar&&step==Controls&&label.width()<95)title=applicable?"Controls":"No keys";
        if(step==PenKeys)title=L("Pen switches","أزرار القلم");
        if(QFontMetrics(f).horizontalAdvance(title)>label.width()){
            if(step==Pressure)title=L("Pressure","الضغط");
            if(step==PenKeys)title=L("Pen keys","أزرار القلم");
            if(step==Palm)title=L("Palm","راحة اليد");
            if(step==Controls)title=L("Controls","التحكم");
            if(step==Rate)title=L("Rate & gaps","العينات");
            if(step==Tilt)title=L("Tilt & hover","الميل");
            if(step==Horizontal)title=L("Horizontal","أفقي");
            if(step==Diagonal)title=L("Diagonal","قطري");
            if(step==Curve)title=L("Curve","المنحنى");
        }
        if(!custom.isEmpty()){
            title=custom;
            if(QFontMetrics(f).horizontalAdvance(title)>label.width())f.setPixelSize(ar?12:11);
            if(QFontMetrics(f).horizontalAdvance(title)>label.width()){
                p->setFont(f);p->setPen(fg);
                p->drawText(label,Qt::AlignAbsolute|(ar?Qt::AlignRight:Qt::AlignLeft)|Qt::AlignVCenter|Qt::TextWordWrap,title);
                p->restore();return;
            }
        }
        p->setFont(f);p->setPen(fg);
        p->drawText(label,Qt::AlignAbsolute|(ar?Qt::AlignRight:Qt::AlignLeft)|Qt::AlignVCenter,
                    QFontMetrics(f).elidedText(title,Qt::ElideRight,int(label.width())));
        if(partial) {
            auto r=QRectF((ar?row.left()+8:row.right()-18),y-5,10,10);
            p->setBrush(Qt::NoBrush);
            p->setPen(QPen(QColor(edge()),2));p->drawEllipse(r);
            p->setPen(QPen(iconColor,2,Qt::SolidLine,Qt::RoundCap));p->drawArc(r,90*16,-value*576/10);
        }
        p->restore();
    }
};
} // namespace ui
