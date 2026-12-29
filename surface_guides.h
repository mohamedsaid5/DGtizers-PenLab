#pragma once
#include "core.h"
#include <QPainterPath>

// Every guide is a view, drawn before ink. It has no access to edit a session,
// award a test result, or generate input. Positions are in logical canvas pixels.
struct SurfaceGuides {
    QPainter &p;
    const Session &a;
    const Model &model;
    const double w, h;
    const bool full;
    const QColor accent = QColor(teal());
    const QColor quiet = QColor(dark ? "#53566c" : "#adb0c1");
    const QColor paper = QColor(dark ? "#131418" : "#fafafd");

    static QColor tint(QColor c, int opacity) { c.setAlpha(opacity); return c; }
    void pen(QColor c, double width = 1., Qt::PenStyle style = Qt::SolidLine) {
        p.setPen(QPen(c, width, style, Qt::RoundCap, Qt::RoundJoin));
        p.setBrush(Qt::NoBrush);
    }
    void dot(QPointF c, double r, QColor color) {
        p.setBrush(color);
        p.setPen(Qt::NoPen);
        p.drawEllipse(c, r, r);
    }
    void mark(QPointF c, double r, QColor color) {
        pen(color, 1.8);
        p.drawLine(c + QPointF(-.42*r, -.05*r), c + QPointF(-.08*r, .3*r));
        p.drawLine(c + QPointF(-.08*r, .3*r), c + QPointF(.5*r,-.34*r));
    }
    void beacon(QPointF c, double r, QColor color) {
        dot(c, 1.55*r, tint(color, 27));
        pen(color, 1.7);
        p.setBrush(paper);
        p.drawEllipse(c, r, r);
        dot(c,.42*r,color);
    }
    void words(QRectF r, const S &title, QColor color, int size = 12, bool bold = true) {
        QFont font = p.font(); font.setPixelSize(size);
        font.setWeight(bold ? QFont::DemiBold : QFont::Normal);
        p.setFont(font); p.setPen(color);
        p.drawText(r, Qt::AlignCenter | Qt::TextWordWrap, title);
    }

    // A small illustration rather than a photo of a device we haven't identified.
    void waiting(bool connected, bool chooseDevice=false) {
        const double scale = qBound(.46, qMin(w/390., h/255.), 1.32);
        const double mid = .5*h - (h < 230 ? 22 : 33);
        p.save();
        p.translate(w*.5, mid);
        p.scale(scale,scale);
        pen(quiet, 1.6);
        p.setBrush(QColor(card()));
        p.drawRoundedRect(QRectF(-74,-43,148,86),10,10);
        pen(tint(quiet,160),1.2);
        p.setBrush(paper);
        p.drawRoundedRect(QRectF(-50,-36,116,72),4,4);
        pen(quiet,1.4);
        p.drawEllipse(QPointF(-62,-22),6,6);
        for(int i=0;i<3;++i) p.drawRoundedRect(QRectF(-66,-8+11*i,8,7),2,2);
        dot({-62,31},2,connected?accent:quiet);
        pen(accent,2);
        QPainterPath trace;
        trace.moveTo(-31,16);trace.cubicTo(-18,16,-4,-30,6,-11);
        trace.cubicTo(17,19,-28,16,-5,2);
        trace.cubicTo(2,-2,7,1,10,4);trace.quadTo(15,8,24,0);
        p.drawPath(trace);
        p.translate(24,0);
        p.rotate(-44);
        pen(accent,1.4);
        p.setBrush(QColor(card()));
        QPainterPath stylus;
        stylus.moveTo(1,0); stylus.lineTo(12,-5); stylus.lineTo(85,-5);
        stylus.cubicTo(92,-5,92,5,85,5);stylus.lineTo(12,5); stylus.closeSubpath();
        p.drawPath(stylus);
        p.drawLine(12,-5,12,5);p.drawLine(79,-5,79,5);
        pen(accent,2.5);p.drawLine(28,0,43,0);
        p.restore();
        double y = mid + scale*43 + (h<200 ? 8:18);
        words({4,y,w-8,22},chooseDevice ? L("Select a device","اختار جهاز")
                            : connected ? L("Device detected","تم اكتشاف الجهاز")
                                        : L("Connect a tablet","وصّل جهاز الرسم"),QColor(ink()),w<300?13:16);
        words({8,y+23,w-16,qMax(23.,qMin(42.,h-y-24))},
              chooseDevice ? L("Use the device list above, then start a test.","اختار من قائمة الأجهزة فوق، وبعدين ابدأ الفحص.")
              : connected ? L("The device photo is unavailable.","صورة الجهاز غير متوفرة.")
                        : L("Use a USB data cable, then select the device above.","استخدم كابل بيانات USB، وبعدين اختار الجهاز من فوق."),
              QColor(muted()),w<320?10:13,false);
    }

    void pressure() {
        // Keep a compact three-part cue. Completed stages use a tick and a filled line.
        const int step = a.complete(Pressure, model) ? 3 : a.rose ? 2 : a.light ? 1 : 0;
        const double top = full ? 55. : h<180 ? 10. : 18.;
        const double span = qMin(w-20.,565.) / 3.;
        const double sign = ar ? -1. : 1.;
        if (h > top+80 && (!full || a.strokes.isEmpty())) {
            for(int i=0;i<3;++i) {
                const double x=w*.5+sign*(i-1)*span;
                const bool done=i<step, now=i==step;
                const double start=x-sign*(span*.5-4);
                pen(tint(quiet,135),3.2);
                p.drawLine(QPointF(start,top),QPointF(x+sign*(span*.5-4),top));
                if(done || now) {
                    pen(accent,3.2);
                    p.drawLine(QPointF(start,top),QPointF(done?x+sign*(span*.5-4):x,top));
                }
                if(done) { dot({x,top},8,accent); mark({x,top},8,paper); }
                else if(now) beacon({x,top},6,accent);
                else {pen(quiet,1.3);p.setBrush(paper);p.drawEllipse(QPointF(x,top),4,4);}
                const S label = i==0 ? L("Light","خفيف") :
                                i==1 ? L("Increase","زوّد الضغط") : L("Release","ارفع القلم");
                words({x-span*.5,top+9,span,20},label,now?accent:QColor(muted()),w<300?10:12,now);
            }
        }
        if(!a.strokes.isEmpty() || step==3 || h<top+82) return;
        // The example disappears on first contact. Its dotted stroke is a suggestion only.
        p.save();
        p.translate(w*.5,h*.54+12);
        p.scale(sign,1);
        const double x=w*.365, y=qMin(h*.19,(h-top-40)*.31);
        QPainterPath path;
        path.moveTo(-x,y*.4);
        path.cubicTo(-x*.63,y*.4,-x*.57,-y,-x*.29,-y);
        path.cubicTo(-.03*x,-y,.04*x,y,.32*x,y);
        path.cubicTo(.57*x,y,.66*x,-.35*y,x,-.35*y);
        pen(tint(accent,dark?128:153),2.,Qt::DashLine);
        p.drawPath(path);
        beacon({-x,.4*y},w<280?6.:9.,accent);
        QPointF end(x,-.35*y);
        pen(accent,1.8);
        p.drawLine(end-QPointF(8,7),end);
        p.drawLine(end-QPointF(7,-8),end);
        p.restore();
    }
    void coverage() {
        // Alternate the next suggested direction each row, reducing empty pen travel.
        int next=-1;
        const int cols=a.gridCols(),rows=a.gridRows();
        for(int i=0;i<cols*rows;++i) {
            const int row=i/cols,col=(row%2 ? cols-1-i%cols : i%cols), index=row*cols+col;
            const bool covered=a.gridHits().contains(index), missed=a.misses().contains(index);
            if (!covered && next<0) next=index;
            QRectF r(col*w/cols,row*h/rows,w/cols,h/rows);
            const double gap=a.gridMode==2?.55:a.gridMode==1?1.:1.5;
            r.adjust(gap,gap,-gap,-gap);
            QColor fill = covered ? QColor(dark?"#13514f":"#bce9dc") :
                          missed ? QColor(dark?"#563e26":"#ffe2c1") :
                                   QColor(dark?"#233948":"#e1ebee");
            if(index==next) pen(accent,1.6);
            else p.setPen(Qt::NoPen);
            p.setBrush(fill);
            if(a.gridMode==2)p.drawRect(r);
            else p.drawRoundedRect(r,4,4);
            const double scale=qMin(r.width(),r.height());
            if(covered && scale>24)
                mark(r.center(),qMin(12.,scale*.28),tint(accent,170));
            if(index==next)
                beacon(r.center(),qMin(8.,scale*.23),accent);
        }
        const QPointF pts[]={{2,h*.5},{w-2,h*.5},{w*.5,2},{w*.5,h-2}};
        for(int i=0;i<4;++i) {
            const auto pt=pts[i];
            QPointF dir=i<2 ? QPointF(0,h*.5-2) : QPointF(w*.5-2,0);
            if(a.edges.contains(i)) {
                pen(accent,4);p.drawLine(pt-dir,pt+dir);
            } else if(next<0) {
                pen(QColor(alert()),4);p.drawLine(pt-.20*dir,pt+.20*dir);
                beacon(pt,7.,QColor(alert()));
            }
        }
    }
    void aim() {
        if(a.task==Parallax) {
            for(int i=0;i<5;++i) {
                auto pt=Session::target(i);
                QPointF c((w-1)*pt.x(),(h-1)*pt.y());
                if(i==a.parallax) {
                    const double r=qBound(8.,h*.042,17.);
                    beacon(c,r,accent);dot(c,r*.26,paper);dot(c,1.7,accent);
                } else if(i<a.parallax) {
                    dot(c,9,accent);mark(c,9,paper);
                } else {
                    pen(quiet,1.4);p.drawEllipse(c,5,5);
                }
            }
            return;
        }
        bool tilt=a.task==Tilt;
        const auto c = tilt || !a.jitterN ? QPointF(w/2.,h/2.) : QPointF(a.jx*(w-1),a.jy*(h-1));
        const auto r = qMin(qMin(w,h)*(h<180?.26:.31),116.);
        for(double ratio:{1.,.66,.33}) {
            pen(tint(quiet,ratio==1 ? 175:105),1.2);
            p.drawEllipse(c,r*ratio,r*ratio);
        }
        for(int i=0;i<24;++i) {
            double angle=i*3.141592653589793/12;
            auto v=QPointF(cos(angle),sin(angle));
            pen(quiet,i%6?1.:1.6);
            p.drawLine(c+v*r,c+v*(r+(i%6?3:7)));
        }
        pen(tint(quiet,150),1.,Qt::DashLine);
        p.drawLine(c-QPointF(r,0),c+QPointF(r,0));
        p.drawLine(c-QPointF(0,r),c+QPointF(0,r));
        if(tilt) {
            for(int i : {-1,1}) {
                bool done = i<0 ? a.tiltLeft : a.tiltRight;
                QPointF pos=c+QPointF(i*(r+20.),0);
                if(done) { dot(pos,8,accent);mark(pos,8,paper); }
                else {
                    pen(a.hover?accent:quiet,2);
                    p.drawLine(pos-QPointF(i*5,5),pos);
                    p.drawLine(pos-QPointF(i*5,-5),pos);
                }
            }
            if(a.tilt>=0) {
                QPointF dir(a.tiltX,a.tiltY);
                double length=qMax(60.,std::hypot(dir.x(),dir.y()));
                QPointF dest=c+dir*(r/length);
                pen(accent,2.5);p.drawLine(c,dest);beacon(dest,7,accent);
                words({0,c.y()+r+8,w,22},S("X  %1°       Y  %2°").arg(a.tiltX).arg(a.tiltY),QColor(ink()),12);
            } else dot(c,4,quiet);
        } else {
            beacon(c,7.,accent);
            if(a.jitterN && h>=180)
                words({0,h-30,w,22},L("Jitter   ","الاهتزاز   ")+QString::fromUtf8("\u200e")+num(a.jitter(),3)+"%",QColor(muted()));
        }
    }
    void line() {
        const bool diagonal = a.task==Diagonal;
        const double from=diagonal ? 0 : (h-1)*.5;
        const double dy=diagonal ? h-1 : 0;
        const double tolerance=(h-1)*Session::lineTolerance;
        auto at=[&](double t) {return QPointF((w-1)*t,from+t*dy);};
        // The actual scoring tolerance is measured on the vertical axis, including on diagonals.
        QPointF margin(0.,tolerance);
        QPolygonF strip;
        strip << at(0)-margin << at(1)-margin << at(1)+margin << at(0)+margin;
        p.setPen(Qt::NoPen);
        p.setBrush(tint(accent,21));
        p.drawPolygon(strip);
        pen(tint(accent,140),1.6,Qt::DashLine);p.drawLine(at(0),at(1));
        const auto &seen=a.lineSteps[diagonal?1:0];
        int next=-1;
        for(int i=0;i<Session::lineBands;++i) {
            double t=(i+.5)/Session::lineBands;
            if(!seen.contains(i) && next<0) next=i;
            bool done=seen.contains(i);
            QPointF c=at(t);
            if (done) {
                pen(tint(accent,185),3);
                p.drawLine(at(double(i)/Session::lineBands),at(double(i+1)/Session::lineBands));
            } else if(next==i) beacon(c,qMin(7.,tolerance*.55),accent);
            else {pen(quiet,1.4);p.setBrush(paper);p.drawEllipse(c,3.,3.);}
        }
    }
    void fingers() {
        const auto radius=qBound(11.,qMin(w,h)*.067,27.);
        if(!a.touches.isEmpty()) {
            // Do not infer touch coordinates from the count.
            for(auto it=a.touchPoints.cbegin();it!=a.touchPoints.cend();++it) {
                const auto c=QPointF(it.value().x()*(w-1),it.value().y()*(h-1));
                const auto color = a.task==Palm ? QColor(alert()) : accent;
                dot(c,radius*1.28,tint(color,32));
                pen(color,1.6);
                p.setBrush(tint(color,55));
                p.drawEllipse(c,radius,radius);
                dot(c,5.,color);
            }
        } else if(a.task==Touch && a.maxTouches<2) {
            for(int i:{-1,1}) {
                QPointF c(w*.5+i*radius*1.8,h*.49);
                pen(quiet,1.6,Qt::DashLine);
                p.drawEllipse(c,radius,radius);
            }
        }
        words({0,h-38,w,25},L("Active touches   ","اللمسات الحالية   ")+n(a.touches.size()),
              a.touches.isEmpty()?QColor(muted()):a.task==Palm?QColor(alert()):accent,13);
    }
    void curve() {
        const bool spacious=w>=320 && h>=195;
        const double left=spacious?48:13,right=w-16,top=full?57.:20.,bottom=h-(spacious?38.:15.);
        auto pt=[&](double x,double y){return QPointF(left+x*(right-left),bottom-y*(bottom-top));};
        for (int i=0;i<=4;++i) {
            pen(tint(quiet,i==0?140:70));
            p.drawLine(pt(0,i*.25),pt(1,i*.25));
            if(spacious) words({0,pt(0,i*.25).y()-10,left-2,20},n(i*25)+"%",QColor(muted()),10,false);
        }
        if(spacious) {
            double mid=(left+right)*.5;
            for(int i:{-1,1}) {
                const auto color=i<0?accent:QColor(alert());
                double x=mid+i*67;
                pen(color,2.1,i<0 ? Qt::SolidLine:Qt::DashLine);
                p.drawLine(QPointF(x-52,h-18),QPointF(x-29,h-18));
                words({x-26,h-31,86,25},i<0?L("Input","القراءة"):L("Smoothed","بعد التنعيم"),QColor(muted()),11);
            }
        }
        const auto &v = a.curveTrace;
        if(v.isEmpty()) {
            words({0,top,w,bottom-top},L("Vary the pressure","غيّر قوة الضغط"),QColor(muted()),14);
            return;
        }
        double avg=v.first();
        QPainterPath line, soft;
        for(int i=0;i<v.size();++i) {
            double t=double(i)/qMax(96,v.size()-1);
            avg=.82*avg+.18*v[i];
            if(!i){line.moveTo(pt(t,v[i]));soft.moveTo(pt(t,avg));}
            else{line.lineTo(pt(t,v[i]));soft.lineTo(pt(t,avg));}
        }
        QLinearGradient fill(0,top,0,bottom);
        fill.setColorAt(0,tint(accent,72));fill.setColorAt(1,tint(accent,4));
        auto area=line;
        area.lineTo(line.currentPosition().x(),bottom);area.lineTo(left,bottom);area.closeSubpath();
        p.fillPath(area,fill);
        pen(accent,2);p.drawPath(line);
        pen(QColor(alert()),1.7,Qt::DashLine);p.drawPath(soft);
        dot(line.currentPosition(),3.5,accent);
    }
    bool penLive(int k) const {
        return k==0 ? a.nibLive() : k==4 ? a.rub : a.liveSide(k);
    }
    // The shape is deliberately schematic. Never put guessed coordinates on
    // a device photo, or draw a missing switch solely because the driver is quiet.
    void penDiagram() {
        p.save();
        const double available=qMax(36.,h-76.);
        const bool showLabel=available>=100;
        const double center=available*.5+4;
        const double scale=qMin(qMin((w-18.)/324.,available/76.),2.8);
        if(scale<.2){p.restore();return;}
        p.translate(w/2.,center);
        p.scale(scale,scale);
        QPainterPath body;
        body.moveTo(-145,0);body.lineTo(-119,-13);body.quadTo(-113,-15,-104,-15);
        body.lineTo(125,-15);body.quadTo(142,-15,142,0);
        body.quadTo(142,15,125,15);body.lineTo(-104,15);
        body.quadTo(-113,15,-119,13);body.closeSubpath();
        QLinearGradient material(0,-15,0,15);
        material.setColorAt(0,dark?QColor("#4f6878"):QColor("#e1e9ed"));
        material.setColorAt(.4,dark?QColor("#384f5e"):QColor("#f9fbfc"));
        material.setColorAt(1,dark?QColor("#213542"):QColor("#c4d2da"));
        pen(quiet,1);p.setBrush(material);p.drawPath(body);
        pen(quiet,.9);p.drawLine(-114,-13,-114,13);
        if(model.hasTail())p.drawLine(121,-14,121,14);
        const auto color=[&](int k){return penLive(k)?QColor(alert()):a.penDone(model,k)?QColor(successInk()):QColor(muted());};
        pen(color(0),3);p.drawLine(-152,0,-145,0);
        int next=a.penSelected?(a.manualDone(PenKeys,model)?-2:a.penFocus):-1;
        for(int k=0;k<=4;++k){
            if(!model.penTarget(k))continue;
            if(!a.penDone(model,k)&&next==-1)next=k;
            const double x=k==0?-150:k==4?133:-79+(k-1)*31;
            if(k>0&&k<4){
                pen(color(k),1.5);p.setBrush((penLive(k)||a.penDone(model,k))?color(k):paper);
                p.drawRoundedRect(QRectF(x-13,-6.5,26,13),4,4);
            }else if(k==4){
                pen(color(k),2);p.drawLine(134,-5,134,5);
            }
            if(penLive(k))beacon({x,0},9,color(k));
            else if(k==next&&model.knownPen()){
                pen(accent,1.6);p.drawLine(QPointF(x,-27),QPointF(x,-14));
                p.drawLine(QPointF(x-4,-18),QPointF(x,-14));p.drawLine(QPointF(x+4,-18),QPointF(x,-14));
            }
        }
        p.restore();
        if(showLabel){
            words({5,available-25,w-10,24},
                    model.knownPen()?L("Pen diagram","رسم توضيحي للقلم"):
                                     L("Choose your pen layout","اختار نوع القلم"),
                    QColor(muted()),12,false);
        }
    }
    void penStatus() {
        QVector<int> buttons{0};
        for(int k=1;k<=4;k++)if(model.penTarget(k)||a.penDone(model,k)||penLive(k)||a.penMarks.contains(k)||(!model.knownPen()&&a.penFocus==k))buttons.append(k);
        const double cell=qMin(122.,(w-8)/buttons.size());
        const double left=.5*(w-cell*buttons.size());
        for(int i=0;i<buttons.size();++i){
            int k=buttons[i];
            bool live=penLive(k);
            bool done=a.penDone(model,k);
            auto color=(live||(!model.penTarget(k)&&model.knownPen())) ? QColor(alert()) : done ? accent : quiet;
            auto idx=ar?buttons.size()-i-1:i;
            QPointF c(left+(idx+.5)*cell,h-48);
            if(live) beacon(c,8,color);
            else if(done){ dot(c,8,color);mark(c,8,paper); }
            else {pen(color,1.5);p.drawEllipse(c,7,7);}
            if(a.running&&a.probe.trial.id<0&&((a.penSelected&&a.penFocus==k)||a.penMarks.contains(k))){
                const int mark=a.penMarks.value(k);
                p.save();p.setBrush(Qt::NoBrush);
                p.setPen(QPen(QColor(mark<0?"#f0646b":mark>0?"#25c6a0":"#9182ed"),2.3,Qt::DashLine));
                p.drawEllipse(c,12,12);p.restore();
            }
            const auto label=k==0?L("Tip","السن"):k==1?L("Side 1","زر ١"):k==2?L("Side 2","زر ٢"):
                k==3?L("Side 3","زر ٣"):L("Eraser","الممحاة");
            words({c.x()-cell*.5,h-36,cell,23},label,(done||live)?color:QColor(muted()),cell<80?11:12);
        }
    }
    bool exercise(){
        const auto &trial=a.probe.trial;
        const double sm=qMin(w,h);
        const double r=qMin(30.,sm*.12);
        const double y=h*.49;
        auto lineColor=tint(accent,145);
        if(trial.id==inspection::Activation || trial.id==inspection::Release){
            for(int i=0;i<3;++i){
                const double x=w*(ar?.77-i*.27:.23+i*.27);
                const QPointF center{x,y};
                const bool done=i<trial.value, active=i==trial.value;
                const QColor color=done?QColor(successInk()):active?accent:quiet;
                if(i<2){
                    const int sign=ar?-1:1;pen(tint(quiet,138),1.5,Qt::DashLine);
                    p.drawLine(center+QPointF((r+10)*sign,0),center+QPointF((w*.27-r-10)*sign,0));
                }
                if(active)dot(center,r*1.45,tint(accent,23));
                pen(color,active?2:1.2);p.setBrush(tint(color,done?37:15));p.drawEllipse(center,r,r);
                if(done)mark(center,r,color);
                else words(QRectF(x-r,y-r,r*2,r*2),n(i+1),color,qMax(10,int(r*.67)));
                if(h>120){
                    S label=done?L("Recorded","اتسجّلت"):active?(trial.hasOrigin?L("Lift","ارفع السن"):L("Touch","المس برفق")):L("Next","بعدها");
                    words({x-w*.13,y+1.56*r,w*.26,24},label,color,w<350?10:13,active);
                }
            }
            return true;
        }
        if(trial.id==inspection::Spike){
            const double dx=w*.8/100;
            for(int i=0;i<100;++i){
                pen(i<trial.value?accent:quiet,qMax(1.,dx*.46));
                double half=i%10==0?h*.10:h*.045;
                p.drawLine(QPointF(w*.10+i*dx,y-half),QPointF(w*.10+i*dx,y+half));
            }
            words({0.,h*.13,w,h*.19},n(trial.value)+" / 100",accent,16);return true;
        }
        if(trial.id==inspection::Fast){
            for(int i=0;i<3;++i){
                double v=h*(.24+i*.26),start=w*.19,end=w*.81;
                const auto color=i<trial.value?QColor(successInk()):i==trial.value?accent:quiet;
                pen(tint(color,145),1.9,Qt::DashLine);
                p.drawLine(QPointF(start,v),QPointF(end,v));pen(color,1.8);
                p.drawLine(QPointF(end-9,v-7),QPointF(end,v));p.drawLine(QPointF(end-9,v+7),QPointF(end,v));
                if(i<trial.value)mark({start-14,v},10,color);
                else if(i==trial.value)beacon({start,v},qMin(8.,r*.48),accent);
            }
            return true;
        }
        if(trial.id==inspection::Hover || trial.id==inspection::Ghost){
            const double r=qMin(80.,sm*.24);QPointF center(w*.5,h*.5);
            pen(tint(quiet,108),1.3,Qt::DashLine);p.drawEllipse(center,r*1.24,r*1.24);
            auto color=trial.alerts?QColor(alert()):accent;
            pen(quiet,2);p.drawEllipse(center,r,r);
            pen(color,4);p.drawArc(QRectF(center-QPointF(r,r),QSizeF(r*2,r*2)),90*16,-qRound(57.6*trial.pct()));
            if(trial.id==inspection::Ghost)words({w*.5-r,h*.5-r,r*2,r*2},num(trial.value/1000.,1)+" s",color,qMax(12,int(r*.36)));
            else beacon(center,qMin(8.,r*.28),color);
            return true;
        }
        if(trial.id==inspection::Freeze){
            QPainterPath loop;loop.moveTo(w*.5,y);
            loop.cubicTo(w*.08,h*.05,w*.08,h*.94,w*.5,y);
            loop.cubicTo(w*.92,h*.05,w*.92,h*.94,w*.5,y);
            pen(lineColor,2.,Qt::DashLine);p.drawPath(loop);
            if(!trial.value&&!trial.down)beacon(loop.pointAtPercent(0.),qMin(8.,r*.45),accent);
            words({0.,h*.08,w,h*.18},num(trial.value/1000.,1)+" / 5 s",accent,14);
            return true;
        }
        return false;
    }
    void draw() {
        p.save();
        if(a.probe.trial.id>=0&&exercise()){p.restore();return;}
        switch(a.task) {
            case Pressure: pressure();break;
            case Tilt: case Jitter: case Parallax: aim();break;
            case Horizontal: case Diagonal: line();break;
            case Coverage: coverage();break;
            case Touch: case Palm: fingers();break;
            case Curve: curve();break;
            case Draw:
                if(a.strokes.isEmpty()){
                    QPainterPath loop;
                    loop.moveTo(.16*w,.52*h);loop.cubicTo(.16*w,.12*h,.82*w,.12*h,.82*w,.52*h);
                    loop.cubicTo(.82*w,.92*h,.16*w,.92*h,.16*w,.52*h);
                    pen(tint(accent,136),2,Qt::DashLine);p.drawPath(loop);
                    beacon({.16*w,.52*h},qMin(8.,h*.04),accent);
                    words({w*.26,h*.31,w*.48,h*.38},L("One continuous loop","دايرة واحدة متصلة"),QColor(muted()),w<390?11:15,false);
                }
                break;
            default: break;
        }
        p.restore();
    }
};
