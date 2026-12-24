#pragma once
// Pressure is kept on the physical/driver scale in the label. Only the trace uses a fraction.
class SignalGraph final:public QWidget{
public:
    QVector<double> trace;
    int task=Pressure, amount=0;
    S unit;
    void paintEvent(QPaintEvent*)override{
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        auto r=QRectF(rect()).adjusted(1,1,-1,-1);
        p.setBrush(QColor(dark?"#13232e":"#f2f7f8"));p.setPen(Qt::NoPen);p.drawRoundedRect(r,9,9);
        auto grid=QColor(dark?"#29414e":"#dce9eb");
        if(task==Controls||task==Photo||task==Palm||task==Touch || task==Coverage||task==Parallax||task==PenKeys){
            const auto c=r.center();
            double rad=qMin(r.height()*.36,r.width()*.22);
            auto box=QRectF(c.x()-rad,c.y()-rad,rad*2,rad*2);
            p.setBrush(Qt::NoBrush);
            p.setPen(QPen(grid,5));p.drawEllipse(box);
            p.setPen(QPen(QColor(teal()),5,Qt::SolidLine,Qt::RoundCap));
            p.drawArc(box,90*16,-qBound(0,amount,100)*576/10);
            QFont f=p.font();f.setPixelSize(qBound(10,int(rad*.58),20));f.setBold(true);p.setFont(f);
            p.setPen(QColor(teal()));p.drawText(r,Qt::AlignCenter,n(amount)+"%");
            return;
        }
        p.setPen(QPen(grid,1,Qt::DotLine));
        for(int i=1;i<4;++i)p.drawLine(QPointF(6,i*height()/4.),QPointF(width()-6,i*height()/4.));
        if(trace.isEmpty()){
            p.setPen(QColor(muted()));QFont f=p.font();f.setPixelSize(12);p.setFont(f);
            p.drawText(rect(),Qt::AlignCenter,L("Waiting for input","في انتظار القلم"));
            return;
        }
        QPainterPath path;
        int from=qMax(0,trace.size()-220);
        for(int i=from;i<trace.size();++i){
            QPointF pt(7+(width()-14.)*(i-from)/qMax(1,trace.size()-1-from),height()-8-(height()-16)*qBound(0.,trace[i],1.));
            if(i==from)path.moveTo(pt);else path.lineTo(pt);
        }
        auto last=path.currentPosition();
        auto area=path;area.lineTo(last.x(),height()-4);area.lineTo(7,height()-4);area.closeSubpath();
        QLinearGradient fill(0,0,0,height());fill.setColorAt(0,QColor(24,187,161,80));fill.setColorAt(1,QColor(24,187,161,4));
        p.fillPath(area,fill);p.setPen(QPen(QColor(teal()),2,Qt::SolidLine,Qt::RoundCap,Qt::RoundJoin));p.drawPath(path);
        p.setBrush(QColor(teal()));p.setPen(Qt::NoPen);p.drawEllipse(last,3.1,3.1);
    }
};
