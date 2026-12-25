#pragma once
#include "core.h"

static void drawContinuity(QPainter &p,const Session &s,int w,int h,bool full,bool showTip=true){
    const auto &d=s.continuity;
    const auto &current=d.pass[d.index()];
    auto prior=d.index()%2?d.pass[d.index()-1].suspect:QSet<int>{};
    const auto repeat=d.repeated(d.currentPen());
    const auto first=d.repeated(0);
    const double dx=w/double(Continuity::cols),dy=h/double(Continuity::rows);
    auto accent=QColor(teal()),quiet=QColor(muted()),fg=QColor(ink());
    const QColor amber(dark?"#ffbb61":"#a75504");
    const QColor red(dark?"#ff8d99":"#b12b46");
    auto shade=[](QColor c,int alpha){c.setAlpha(alpha);return c;};
    p.save();
    p.setLayoutDirection(Qt::LeftToRight);
    QFont f=p.font();f.setPixelSize(qBound(9,int(dy/3),14));p.setFont(f);
    for(int y=0;y<Continuity::rows;y++){
        const bool active=!d.done()&&d.row()==y;
        for(int x=0;x<Continuity::cols;x++){
            const int k=y*Continuity::cols+x;
            const bool flagged=current.suspect.contains(k)||prior.contains(k);
            const bool seen=current.visited.contains(k);
            auto color=repeat.contains(k)?red:flagged?amber:seen||active?accent:quiet;
            QRectF r(dx*x,dy*y,dx,dy);
            p.setBrush(shade(color,flagged?54:seen?47:active?28:10));
            p.setPen(QPen(shade(color,active||flagged?170:60),1));
            p.drawRoundedRect(r.adjusted(1,1,-1,-1),qMin(6.,dy/6),qMin(6.,dy/6));
            p.setPen(color);
            if(!active && (flagged||dx>=36))
                p.drawText(r,Qt::AlignCenter,S(QChar('A'+y))+n(x+1));
            if(d.comparing && first.contains(k)){
                p.setPen(QPen(amber,2));p.drawLine(r.bottomLeft()+QPointF(4,-4),r.bottomRight()+QPointF(-4,-4));
            }
        }
        if(!active)continue;
        const double cy=(y+.5)*dy, from=(d.reverse()?w-.5*dx:.5*dx),to=w-from;
        const double step=(d.reverse()?-1.:1.)*qMin(8.,dy/4);
        p.setPen(QPen(accent,2,Qt::DashLine));p.drawLine(QPointF(from,cy),QPointF(to,cy));
        p.setPen(QPen(accent,2.5,Qt::SolidLine,Qt::RoundCap));
        p.drawLine(QPointF(to-step,cy-step),QPointF(to,cy));
        p.drawLine(QPointF(to-step,cy+step),QPointF(to,cy));
        p.setBrush(accent);p.drawEllipse(QPointF(from,cy),qMin(dx*.3,7.),qMin(dx*.3,7.));
    }
    if(showTip&&s.havePoint&&!d.done()){
        p.setBrush(QColor(card()));p.setPen(QPen(fg,2.));
        p.drawEllipse(QPointF(s.x*(w-1),s.y*(h-1)),5,5);
    }
    if((d.done()&&full)||d.stale()||d.delayed){
        // At completion keep the cell centres visible. The report has the full list.
        QRectF box(6,d.done()?h*.5-20:d.row()<3?h-52:6,w-12,40);
        p.setPen(QPen(shade(fg,80)));p.setBrush(QColor(card()));p.drawRoundedRect(box,8,8);
        p.setPen(fg);
        p.drawText(box.adjusted(4,1,-4,-1),Qt::AlignCenter|Qt::TextWordWrap,
                    d.done()?d.assessment()+L("   ·   Esc to return","   ·   Esc للرجوع"):d.assessment());
    }
    p.restore();
}
