#include <QPainterPath>
#pragma once
#include "core.h"
#include "canvas_input.h"
#include "original/ink.h"
#include "surface_guides.h"
#include "artwork.h"
#include "continuity_view.h"
static QRectF fit(QSize obj, QRectF r) {
    if (obj.isEmpty() || r.isEmpty())
        return {};
    QSizeF s = obj;
    s.scale(r.size(), Qt::KeepAspectRatio);
    return QRectF(r.center() - QPointF(s.width() / 2, s.height() / 2), s);
}
static void drawPic(QPainter &p, const QPixmap &im, QRectF r) {
    if (im.isNull() || r.isEmpty()) return;
    const QSize size=(r.size()*p.device()->devicePixelRatioF()).toSize();
    if (!size.isEmpty() && im.width()>1.5*size.width()) {
        const S key="penlab:scaled:"+S::number(im.cacheKey())+":"+n(size.width())+":"+n(size.height());
        QPixmap antialiased;
        if (!QPixmapCache::find(key,&antialiased)) {
            antialiased=im.scaled(size,Qt::IgnoreAspectRatio,Qt::SmoothTransformation);
            QPixmapCache::insert(key,antialiased);
        }
        p.drawPixmap(r,antialiased,QRectF(antialiased.rect()));
    } else p.drawPixmap(r,im,QRectF(im.rect()));
}
static void textAt(QPainter &p, QRectF r, S text, S color, int size = 13, int flags = Qt::AlignCenter) {
    p.setPen(QColor(color));
    QFont f = p.font();
    f.setPixelSize(size);
    f.setWeight(QFont::DemiBold);
    p.setFont(f);
    p.drawText(r, flags, text);
}
class Surface : public QWidget {
    QImage layer;
    penlab18::Nib nib;
    QSize logicalSize;
    qreal nativeDpr = 0;
    quint64 paintedRevision = 0;
    const Session *paintedSession = nullptr;
    int from = 0, paintedBrush = 0;
    bool paintedDark = false;
    QSize dotSize;
    QVector<QPointF> dotPoints;

    QTimer idlePointer;
    bool inactiveTip=false;
    void moveEvent(QMoveEvent *e) override {
        forgetMapping();
        QWidget::moveEvent(e);
    }
    void resizeEvent(QResizeEvent *e) override {
        forgetMapping();
        QWidget::resizeEvent(e);
    }
    void hideEvent(QHideEvent *e) override {
        retirePointer();
        QWidget::hideEvent(e);
    }
    void strokes(QPainter &p) {
        // The v18 fitted backing could leave a strip unpaintable after a resize.
        // Preserve normalized input and replay onto the full new viewport instead.
        const auto &v = s->strokes;
        const qreal d = devicePixelRatioF();
        if (size().isEmpty()) return;
        if (layer.isNull() || logicalSize != size() || nativeDpr != d || from > v.size() ||
            paintedRevision != s->strokeRevision || paintedSession != s || paintedDark != dark ||
            paintedBrush != brush) {
            const auto budget = std::sqrt(32000000. / width() / height()) * .5;
            layer = penlab18::blankInk(size(), std::min(double(d), budget));
            if (layer.isNull()) return;
            logicalSize = size();
            nativeDpr = d;
            paintedRevision = s->strokeRevision;
            paintedSession = s;
            paintedDark = dark;
            paintedBrush = brush;
            nib.lift();
            from = 0;
        }
        auto darkInk=s->task==Draw?paperTone().lightness()<128:dark;
        QColor lightInk(darkInk?"#e8f7ff":"#182831");
        if(s->task==Draw&&penColor)lightInk=QColor(penColor==1?(darkInk?"#b9bfff":"#464fc4"):penColor==2?(darkInk?"#6fdac4":"#077968"):(darkInk?"#ff8f87":"#c64245"));
        auto pixel = [this](const Point &point) {
            return QPointF(point.x * (width() - 1), point.y * (height() - 1));
        };
        for (; from < v.size(); ++from) {
            const auto &sample = v[from];
            const auto pos = pixel(sample);
            if (!from || sample.start) nib.lift();
            if (sample.erase) {
                nib.lift();
                QPainter eraser(&layer);
                eraser.setRenderHint(QPainter::Antialiasing);
                eraser.setCompositionMode(QPainter::CompositionMode_Clear);
                eraser.setPen(QPen(Qt::black, s->task==Draw?eraserSize:30, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
                if (!from || sample.start) eraser.drawPoint(pos);
                else eraser.drawLine(pixel(v[from - 1]), pos);
            } else {
                // Fallback strength affects width only; never fabricate a sensor reading.
                nib.deposit(layer, pos, sample.p < 0 ? .5 : sample.p, brush, false, lightInk);
            }
        }
        p.drawImage(QRectF(QPointF(0, 0), QSizeF(size())), layer, layer.rect());
    }

    void layoutPhoto(QPainter &p, bool map) {
        auto &a = *s;
        auto &m = model;
        bool pen = (!map && a.task == PenKeys && !m.pen.isEmpty());
        // The numbered reference is a visual checklist, never a HID mapping.
        const bool manualMap=map&&a.running&&!a.ambig&&!a.changedLayout(m)&&
            m.map["geometryOnly"].toBool()&&m.keys>0&&m.map["pts"].toArray().size()==m.keys+m.dials;
        bool reference = map && !m.layout.isEmpty();
        QPixmap pic = artwork(pen ? m.pen : reference ? m.layout : m.photo,1600,pen || reference);
        if(a.task==PenKeys && (!pen || pic.isNull())){
            SurfaceGuides view{p,a,m,double(width()),double(height()),full};
            view.penDiagram();view.penStatus();return;
        }
        QRectF r = fit(pic.size(), QRectF(rect()).adjusted(12, 14, -12, map || a.task==PenKeys ? -76 : -20));
        if (!r.isEmpty()) {
            // The entire frame remains intact for normalized control positions.
            const auto frame=QRectF(rect()).adjusted(0,0,0,map || a.task==PenKeys ? -68 : 0);
            penlab_art::backdrop(p,pic,frame,14);
            drawPic(p,pic,r);
        }
        auto pulse = [&](QPointF pt, bool on, bool done, S key, double turn, bool dial) {
            // 0x14003aa40. Pressing the wheel and rotating it can share a center.
            // The ring must be hollow so it never obscures its push switch.
            double rad = qBound(4., r.width() * .012, 11.);
            if (dial) {
                const double outer = rad * 2.2;
                p.setBrush(Qt::NoBrush);
                p.setPen(QPen(QColor(on ? "#ffb345" : done ? "#1bc7a9" : "#8aa7b2"), 2.5));
                p.drawEllipse(pt, outer, outer);
                p.setPen(QPen(QColor(on ? "#ffb345" : "#1bc7a9"), 3, Qt::SolidLine, Qt::RoundCap));
                const QPointF axis(std::sin(turn), -std::cos(turn));
                p.drawLine(pt + axis * (rad * 1.35), pt + axis * (outer + 2));
                return;
            }
            if (pen) rad = qMax(8., rad);
            p.setPen(QPen(QColor(on ? "#ffb345" : done ? "#16c7a6" : "#ffffff"), on ? 2.3 : 1.0));
            p.setBrush(QColor(on ? "#ffb345" : done ? "#00c9a4" : "#18343c"));
            p.drawEllipse(pt, rad, rad);
            if (rad >= 5.0 || key.size() == 1)
                textAt(p, QRectF(pt - QPointF(rad, rad), QSizeF(rad * 2, rad * 2)), key,
                       on || done ? "#122e3d" : "#ffffff", qBound(7, int(rad * 1.2), 11));
        };
        if (pen && !pic.isNull()) {
            Arr z = m.map["pen"].toArray();
            for (int i = 0; i < z.size(); i++)
                if (z[i].toDouble() >= 0) {
                    const int k=(i==3&&!m.thirdSwitch())?4:i;
                    if(!m.penTarget(k))continue;
                    double u = z[i].toDouble();
                    pulse({r.x() + r.width() * u, r.center().y()},
                          i==0 ? a.nibLive() : k==4?a.rub:a.liveSide(k),
                          a.penDone(m,k),
                          i==0 ? "•" : k==4?"E":n(k),
                          0, false);
                }
        } else if (reference && !pic.isNull()) {
            auto pts = m.map["pts"].toArray();
            for (int i = 0; i < pts.size(); i++) {
                auto xy = pts.at(i).toArray();
                int j = i + 1 - m.keys;
                bool dial = i >= m.keys;
                QPointF pt(r.x() + r.width() * xy.at(0).toDouble(), r.y() + r.height() * xy.at(1).toDouble());
                bool trusted = m.position() && !a.ambig && a.verifiedLayout == m.id;
                const auto now = QDateTime::currentMSecsSinceEpoch();
                const int point=dial?100+j:i+1;
                const int rawId=a.panel.rawAt(point);
                const int dataId=dial?qAbs(rawId)-100:rawId;
                const auto stamp = dial ? a.dialFlash.value(dataId) : a.keyFlash.value(dataId);
                const bool flash = stamp > 0 && now >= stamp && now - stamp < 260;
                if(m.penTap()&&!a.ambig && a.model==m.id){
                    pulse(pt,a.tapHeld==i+1 || (a.tapRecent==i+1 && now>=a.tapAt && now-a.tapAt<240),
                          a.tapped.contains(i+1),n(i+1),0.,false);
                    continue;
                }
                const bool prompt=a.panel.testing&&qAbs(a.panel.target())==point;
                const bool inferred=a.panel.temporary&&a.panel.verified&&!dial&&a.panel.preview==i+1;
                pulse(pt,!a.panel.testing&&trusted&&(flash||(!dial&&a.down.contains(dataId))),
                      !a.panel.testing&&trusted&&(dial?a.dir.value(dataId)==3:a.up.contains(dataId)),
                      (m.position()||manualMap)?n(i+1):"·",trusted?a.spin.value(dataId)*.35*(rawId<0?-1:1):0.,dial);
                if(!a.panel.testing&&a.task==Controls&&a.probe.trial.id<0&&(m.position()||manualMap)&&!a.ambig&&!a.changedLayout(m)){
                    // Segmented outer rings distinguish human observations
                    // from the filled circles driven by HID events.
                    const auto manual=[&](int control,int start,int span){
                        const int mark=a.operatorMarks.value(control);
                        if(!mark&&a.operatorFocus!=control)return;
                        auto color=QColor(mark<0?"#f0646b":mark>0?"#25c6a0":"#a59aff");
                        const double rad=qBound(4.,r.width()*.012,11.)*(dial?2.2:1)+4;
                        p.save();p.setBrush(Qt::NoBrush);p.setPen(QPen(color,2.3,Qt::DashLine));
                        p.drawArc(QRectF(pt-QPointF(rad,rad),QSizeF(2*rad,2*rad)),16*start,16*span);p.restore();
                    };
                    manual(point,0,dial?176:360);if(dial)manual(point+100,180,176);
                }
                if(prompt||inferred){
                    p.save();p.setBrush(Qt::NoBrush);
                    const double radius=qBound(4.,r.width()*.012,11.)*(dial?2.2:1)+4;
                    p.setPen(QPen(QColor("#111827"),5));p.drawEllipse(pt,radius,radius);
                    p.setPen(QPen(QColor(inferred?"#d6a5ff":a.panel.held?"#ffb345":"#49caff"),3));
                    p.drawEllipse(pt,radius,radius);p.restore();
                }
            }
        }
        if(map && !Session::applicable(Controls,m)){
            textAt(p,QRectF(8,height()-66,width()-16,60),a.hint(m),muted(),width()<440?11:14,Qt::AlignCenter|Qt::TextWordWrap);
            return;
        }
        if(map && pic.isNull() && sensor::packet::bostoCode(a.identity)==L"T640"){
            // Show the ambiguity and actual observations, never an invented key layout.
            const bool received=!a.lastSignal.isEmpty();
            const int w=width(),h=height(),cy=h/2;
            const S tone=received?teal():alert();
            const int fs=w<410||h<230?12:15;
            p.save();
            p.setLayoutDirection(ar?Qt::RightToLeft:Qt::LeftToRight);
            const auto box=QRectF(qMax(8,(w-490)/2),qMax(6,cy-99),qMin(490,w-16),qMin(198,h-12));
            p.setBrush(QColor(wash()));p.setPen(QPen(QColor(tone),1));
            p.drawRoundedRect(box,14,14);
            const auto line=[&](double top,double bottom,S value,S color,int size){
                textAt(p,QRectF(box.left()+7,box.top()+top*box.height(),box.width()-14,(bottom-top)*box.height()),
                       value,color,size,Qt::AlignCenter|Qt::TextWordWrap);
            };
            line(.04,.25,L("Check the code on the back","طابق كود الموديل على ظهر الجهاز"),muted(),fs-1);
            line(.25,.49,QChar(0x2066)+S("T640    ·    T640K    ·    T640KD")+QChar(0x2069),ink(),w<380?13:18);
            line(.50,.76,received?a.signalText():a.identity.driverProblem?
                 L("Windows reports a driver setup issue","ويندوز أبلغ عن مشكلة في تثبيت الجهاز"):
                 L("Press and release a single key","اضغط على زر واحد وسيبه"),tone,fs);
            line(.77,.97,received?L("Signal events, not key positions   ","إشارات بدون مكان مؤكد   ")+n(a.unplaced):
                 L("Open Driver & signals","افتح التعريف والإشارات"),muted(),fs-1);
            p.restore();
            return;
        }
        if (pic.isNull() && !map && a.task != PenKeys) {
            textAt(p, QRectF(rect()).adjusted(10, 6, -10, -6),
                   m.id >= 0 ? L("No photo is available for this model.", "صورة الموديل ده غير متاحة.")
                             : L("Choose a model from the catalog to see its photo.",
                                 "اختار الموديل من الكتالوج لعرض صورته."),
                   muted(), 15, Qt::AlignCenter | Qt::TextWordWrap);
        }
        if(map && pic.isNull()){
            QRectF textArea(6, 6, width() - 12, qMax(20, height() - 86));
            const S feedback=a.signalText();
            textAt(p,textArea,feedback.isEmpty()?a.hint(m):feedback,teal(),18,Qt::AlignCenter|Qt::TextWordWrap);
        }
        if (a.task == PenKeys) {
            SurfaceGuides{p,a,m,double(width()),double(height()),full}.penStatus();
        } else if (map) {
            if(!manualMap&&a.running&&a.probe.trial.id<0&&!a.panel.testing&&(a.changedLayout(m)||!m.position()||a.ambig)&&a.keyCount(m)){
                // A count override does not create coordinates for unmapped keys.
                const int count=a.keyCount(m),cols=qMin(count,qMax(1,(width()-12)/31));
                const int first=qBound(1,a.operatorFocus<=count?a.operatorFocus-cols/2:1,count-cols+1);
                double pitch=qMin(38.,(width()-10.)/cols);
                for(int item=0;item<cols;item++){
                    const int key=first+item,mark=a.operatorMarks.value(key);
                    QRectF rect((width()-pitch*cols)/2+(ar?cols-1-item:item)*pitch+2,height()-39,pitch-4,29);
                    p.save();p.setPen(QPen(QColor(a.operatorFocus==key?teal():muted()),a.operatorFocus==key?2:1));
                    p.setBrush(QColor(mark>0?"#147565":mark<0?"#ac3842":card()));p.drawRoundedRect(rect,6,6);p.restore();
                    textAt(p,rect,n(key),mark?S("#ffffff"):ink(),12);
                }
                textAt(p,QRectF(4,height()-72,width()-8,30),a.signalText().isEmpty()?
                    L("Manual order · positions unverified","ترتيب يدوي · أماكن الأزرار غير مؤكدة"):a.signalText(),teal(),13);
                return;
            }
            if(m.penTap()){
                textAt(p,QRectF(5,height()-70,width()-10,31),
                    L("Zones touched   ","مناطق تم لمسها   ")+n(a.tapped.size())+" / "+n(m.keys),teal(),13);
                textAt(p,QRectF(5,height()-40,width()-10,35),
                    L("Position only. Check shortcuts separately.","الموضع فقط. راجع تنفيذ الاختصار بشكل منفصل."),
                    muted(),width()<430?10:12,Qt::AlignCenter|Qt::TextWordWrap);
                return;
            }
            // Preserve the last verified ID when the driver also emits a
            // shortcut. Never attribute the shortcut to that physical key.
            if(a.panel.testing){
                textAt(p,QRectF(4,height()-73,width()-8,35),a.panel.instruction(),teal(),width()<410?12:15);
                const S note=a.panel.temporary?
                    L("Preview only · follow the blue ring twice","معاينة فقط · اتبع الدائرة الزرقاء مرتين"):
                    L("Follow the blue ring. Release each key.","اتبع الدائرة الزرقاء وسيب كل زر بعد الضغط.");
                textAt(p,QRectF(5,height()-39,width()-10,38),note,muted(),width()<420?10:12,Qt::AlignCenter|Qt::TextWordWrap);
                return;
            }
            S status = a.signalText();
            if (status.isEmpty())
                status =
                    a.identity.driverProblem ? L("Windows reports a device setup problem.","ويندوز أبلغ عن مشكلة في التثبيت.") :
                    m.map.contains("companion")
                        ? L("Test the separate ACK05 from the device list", "اختبر ACK05 من قائمة الأجهزة")
                        : L("Waiting for a signal from the selected device", "في انتظار إشارة من الجهاز المختار");
            if (status == a.signalText() && pic.isNull() && !status.isEmpty())
                status = taskName(Controls);
            const auto age = QDateTime::currentMSecsSinceEpoch() - a.lastFlash;
            if(!a.lastSignalMapped && age>=0 && age<370 && a.unplaced) {
                p.setBrush(QColor(wash()));p.setPen(Qt::NoPen);
                p.drawRoundedRect(QRectF(6,height()-71,width()-12,32),8,8);
            }
            textAt(p, QRectF(4, height() - 72, width()-8, 34), status,
                   age >= 0 && age < 260 ? alert() : teal(), width()<430?11:14,Qt::AlignCenter|Qt::TextWordWrap);
            S dirText;
            for(int i=1;i<=qMin(3,m.dials);++i){
                int raw=a.panel.rawAt(100+i), flags=a.dir.value(qAbs(raw)-100);
                dirText+="  D"+n(i)+" "+(flags&(raw>0?1:2)?"↻":"·")+(flags&(raw>0?2:1)?"↺":"·");
            }
            const auto label=(a.panel.verified||a.panel.failed||a.controlsPassed(m))?a.layoutState(m):
                manualMap?L("Manual guide · numbers show the order to test, not the signal ID","دليل يدوي · الأرقام لترتيب الاختبار، والإشارة وحدها ما بتحدّدش الزر"):
                m.position()&&!a.signalSource().isEmpty()?a.signalSource():
                m.position()?L("Choose Check positions to follow the ring","اختار تحقّق من المواضع عشان تتبع الدائرة"):
                L("Reference only · order unknown", "مرجع فقط · ترتيب غير مؤكد");
            textAt(p, QRectF(4, height()-38, width()-8, 34), label+"   "+dirText,
                   muted(),width()<430?10:12,Qt::AlignCenter|Qt::TextWordWrap);
        }
    }

  public:
    Session *s = nullptr;
    Model model;
    bool dots = true, full = false, waitingForSelection = false;
    int paper=0,penColor=0,eraserSize=30;
    bool pointerRing=true;
    double zoom=1.;
    QColor paperTone()const{
        if(s&&s->task==Draw&&paper)return paper==1?QColor("#ffffff"):QColor("#131418");
        return QColor(dark?"#131418":"#fafafd");
    }
    QImage drawingImage(){
        if(!s||s->task!=Draw||s->strokes.isEmpty())return {};
        grab();
        if(layer.isNull())return {};
        QImage image(layer.size(),QImage::Format_RGB32);image.fill(paperTone());
        QPainter painter(&image);painter.drawImage(image.rect(),layer,layer.rect());painter.end();return image;
    }
    int brush = 10;
    // Show one tip over the canvas only. The shell, other widgets and
    // unrelated pointing devices retain their standard cursors.
    void retirePointer() {
        idlePointer.stop();
        if(testAttribute(Qt::WA_SetCursor))unsetCursor();
        if(!inactiveTip){inactiveTip=true;update();}
    }
    void trackPointer(bool present){
        if(!present){retirePointer();return;}
        inactiveTip=false;
        if(!idlePointer.isActive())setCursor(Qt::BlankCursor);
        idlePointer.start();
    }
    // The next sample must begin a fresh segment after any geometry
    // change. Never dereference a session during hide/destruction.
    bool geometryDirty=false;
    void forgetMapping(){geometryDirty=true;retirePointer();}
    void prepareInput(Session &session){
        if(!geometryDirty)return;
        geometryDirty=false;
        if(session.havePoint||session.contact||!session.touches.isEmpty())session.endStroke();
    }
    bool tipVisible() const {return s && s->havePoint && !inactiveTip;}
    explicit Surface(QWidget *w = nullptr) : QWidget(w) {
        idlePointer.setSingleShot(true);
        idlePointer.setInterval(600);
        connect(&idlePointer,&QTimer::timeout,this,[this]{retirePointer();});
        setAttribute(Qt::WA_OpaquePaintEvent);
        setMinimumSize(200, 135);
        setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    }
    void invalidate() {
        layer = QImage();
        from = 0;
        update();
    }
    void paintEvent(QPaintEvent *) override {
        QPainter p(this);
        p.setRenderHints(QPainter::Antialiasing | QPainter::SmoothPixmapTransform);
        p.fillRect(rect(), QColor(card()));
        p.setPen(Qt::NoPen);
        p.setBrush(paperTone());
        p.drawRoundedRect(QRectF(rect()), 14, 14);
        if (!s || (!s->running && model.id < 0 && model.photo.isEmpty())) {
            const bool connected = s && !s->identity.key.empty();
            const Session empty;
            SurfaceGuides{p, s ? *s : empty, model, double(width()), double(height()), full}.waiting(connected,waitingForSelection);
            return;
        }
        auto &a = *s;
        int t = a.task, w = width(), h = height();
        if (!a.running || t == Photo || t == Controls || t == PenKeys) {
            layoutPhoto(p, t == Controls);
            return;
        }
        if(t==Dropouts){drawContinuity(p,a,w,h,full,tipVisible());return;}
        if (dots && t != Coverage && t != Curve) {
            p.setPen(QPen(QColor(paperTone().lightness()<128 ? "#30313a" : "#dfe0e9"), 1.4, Qt::SolidLine, Qt::RoundCap));
            if(dotSize!=size()){
                dotSize=size();
                dotPoints.clear();
                dotPoints.reserve((w/18+1)*(h/18+1));
                for (int i = 12; i < w - 5; i += 18)
                    for (int j = 12; j < h - 5; j += 18)
                        dotPoints.append(QPointF(i,j));
            }
            p.drawPoints(dotPoints.constData(),dotPoints.size());
        }
        SurfaceGuides guides{p,a,model,double(w),double(h),full};
        const auto &trial=a.probe.trial;
        if(trial.id<0)guides.draw();
        else {
            p.save();
            p.setBrush(Qt::NoBrush);p.setPen(QPen(QColor(teal()),2,Qt::DashLine,Qt::RoundCap));
            auto line=[&](double y,bool current){
                auto color=QColor(current?teal():muted());
                p.setPen(QPen(color,2,Qt::DashLine,Qt::RoundCap));
                p.drawLine(QPointF(w*.09,y),QPointF(w*.91,y));
                p.setBrush(color);p.drawEllipse(QPointF(w*.09,y),5,5);p.setBrush(Qt::NoBrush);
                p.drawLine(QPointF(w*.91-12,y-7),QPointF(w*.91,y));p.drawLine(QPointF(w*.91-12,y+7),QPointF(w*.91,y));
            };
            switch(trial.id){
            case inspection::Fast:
                for(int i=0;i<3;++i)line(h*(i+1)/4.,trial.value==i);
                break;
            case inspection::Ramp:case inspection::Slow:line(.5*h,true);break;
            case inspection::Edge:
                for(int j=0;j<4;++j){
                    p.setPen(QPen(QColor((trial.mask&(1<<j))?successInk():muted()),5,Qt::SolidLine,Qt::RoundCap));
                    int x=j%2?w-9:9,y=j%2?h-9:9;
                    if(j<2)p.drawLine(x,16,x,h-16);else p.drawLine(16,y,w-16,y);
                }break;
            case inspection::Ghost:case inspection::Freeze:case inspection::Spike:
                p.drawEllipse(QRectF(.18*w,.19*h,.64*w,.62*h));break;
            default:
                p.drawEllipse(QPointF(.5*w,.5*h),28,28);
                p.setBrush(QColor(teal()));p.drawEllipse(QPointF(.5*w,.5*h),4,4);
            }
            p.restore();
        }
        if(t==Draw&&zoom!=1.){
            p.translate((w-1)/2.,(h-1)/2.);p.scale(zoom,zoom);p.translate(-(w-1)/2.,-(h-1)/2.);
        }
        if (!a.strokes.isEmpty() && t!=Coverage)
            strokes(p);
        if (pointerRing&&tipVisible() && t != Curve && t != Touch) {
            QPointF pos(a.x*(w-1), a.y*(h-1));
            const bool outside = (t == Horizontal || t == Diagonal) &&
                std::abs(a.y - (t==Horizontal ? .5 : a.x)) > Session::lineTolerance;
            auto c=QColor(outside || a.rub ? alert() : teal());
            const double radius = a.rub ? (t==Draw?eraserSize/2.:15.) : (a.pressure>0 && a.contact ? 6. + a.pressure*9 : 6.);
            if(a.contact)guides.dot(pos,radius+3,guides.tint(c,32));
            guides.pen(c,1.6);p.drawEllipse(pos,radius,radius);
        }
    }
};
// A shared renderer keeps previews and full screen checks consistent. In full screen,
// render geometry in native pixels even if Windows uses fractional UI scaling.
static void renderTestPattern(QPainter &p,QRect r,int mode,int tile=32) {
    if(r.isEmpty())return;
    const QColor solids[]={Qt::white,Qt::black,Qt::red,Qt::green,Qt::blue,QColor("#808080")};
    if(mode<0){
        for(int i=0;i<6;++i){
            auto left=r.x()+i*r.width()/6, right=r.x()+(i+1)*r.width()/6;
            p.fillRect(left,r.y(),right-left,r.height(),solids[i]);
        }
    }else if(mode<6)p.fillRect(r,solids[mode]);
    else if(mode==6){
        QLinearGradient g(r.left(),r.top(),r.right(),r.top());
        g.setColorAt(0,Qt::black);g.setColorAt(1,Qt::white);p.fillRect(r,g);
    }else{
        p.save();p.setRenderHint(QPainter::Antialiasing,false);p.setClipRect(r,Qt::IntersectClip);
        p.fillRect(r,Qt::black);
        if(mode==7){
            for(int i=r.left();i<=r.right();i+=tile)p.fillRect(i,r.top(),1,r.height(),Qt::white);
            for(int j=r.top();j<=r.bottom();j+=tile)p.fillRect(r.left(),j,r.width(),1,Qt::white);
            p.fillRect(r.right(),r.top(),1,r.height(),Qt::white);
            p.fillRect(r.left(),r.bottom(),r.width(),1,Qt::white);
        }else{
            for(int j=0;j<r.height();j+=tile)
                for(int i=(j/tile%2)?0:tile;i<r.width();i+=tile*2)
                    p.fillRect(i+r.left(),j+r.top(),tile,tile,Qt::white);
        }
        p.restore();
    }
}
class PatternPreview final: public QPushButton {
public:
    int index=-1;
    bool thumbnail=false;
    explicit PatternPreview(int i=-1,bool small=false):index(i),thumbnail(small) {
        setCheckable(small);setAutoDefault(false);setCursor(Qt::PointingHandCursor);
        setMouseTracking(true);
        setMinimumHeight(small?54:98);
        setSizePolicy(QSizePolicy::Ignored,small?QSizePolicy::Fixed:QSizePolicy::Expanding);
    }
    void paintEvent(QPaintEvent*) override {
        QPainter p(this);p.setRenderHint(QPainter::Antialiasing);
        const int pad=thumbnail?4:2;
        QRect inner=rect().adjusted(pad,pad,-pad,-pad);
        QPainterPath path;path.addRoundedRect(QRectF(inner),8,8);
        p.save();p.setClipPath(path);
        renderTestPattern(p,inner,index,thumbnail?8:24);
        p.restore();
        p.setPen(QPen(QColor(edge()),1));p.drawPath(path);
        if(isChecked()||hasFocus()||underMouse()){
            p.setPen(QPen(QColor(isChecked()||hasFocus()?teal():muted()),2));
            p.drawRoundedRect(QRectF(rect()).adjusted(1,1,-1,-1),11,11);
        }
    }
};
class Pattern : public QWidget {
  public:
    int mode=0;
    QTimer timer;
    int pausedMs=0;
    QSet<int> viewed;
    std::function<void(int,int)> onShown;
    Pattern() : QWidget(nullptr, Qt::Window | Qt::FramelessWindowHint) {
        setAttribute(Qt::WA_DeleteOnClose);
        setCursor(Qt::BlankCursor);
        connect(&timer,&QTimer::timeout,this,[this]{next();});
    }
    void next(int direction=1){mode=(mode+direction+9)%9;update();}
    void pause(){
        if(timer.isActive()){pausedMs=timer.interval();timer.stop();}
        else if(pausedMs>0){timer.start(pausedMs);pausedMs=0;}
        else next();
    }
    void keyPressEvent(QKeyEvent *e) override {
        if(e->isAutoRepeat())return;
        switch(e->key()){
        case Qt::Key_Escape:case Qt::Key_F11:close();break;
        case Qt::Key_Left:case Qt::Key_Up:case Qt::Key_Backspace:next(-1);break;
        case Qt::Key_Right:case Qt::Key_Down:case Qt::Key_Return:next();break;
        case Qt::Key_Space:pause();break;
        default:if(e->key()>=Qt::Key_1&&e->key()<=Qt::Key_9){mode=e->key()-Qt::Key_1;update();}break;
        }
    }
    void mousePressEvent(QMouseEvent *e) override {
        if(e->button()==Qt::RightButton)close();
        else if(e->button()==Qt::LeftButton)next();
    }
    void paintEvent(QPaintEvent *) override {
        QPainter p(this);
        auto ratio=devicePixelRatioF();
        p.scale(1./ratio,1./ratio);
        renderTestPattern(p,QRect(QPoint(),size()*ratio),mode);
        if(!viewed.contains(mode)){
            viewed<<mode;
            if(onShown)onShown(mode,viewed.size());
        }
    }
};

#include <QThreadPool>
#include <QRunnable>
class Tile : public QStyledItemDelegate {
    struct Request {S path,key;int limit;QSize size;QPersistentModelIndex item;};
    QThreadPool pool;
    QList<Request> pending;
    QSet<S> busy,failed;
    void pump(){
        auto view=qobject_cast<QListView*>(parent());
        while(view && busy.size()<2 && !pending.isEmpty()){
            const Request req=pending.takeLast();
            if(!req.item.isValid() || !view->visualRect(req.item).intersects(view->viewport()->rect()))continue;
            if(busy.contains(req.key)||failed.contains(req.key))continue;
            QPixmap hit;if(QPixmapCache::find(req.key,&hit))continue;
            busy.insert(req.key);
            // A dedicated bounded pool waits for workers before this QObject
            // can be destroyed. Never dereference a model index on a worker.
            pool.start(QRunnable::create([this,path=req.path,key=req.key,limit=req.limit,size=req.size]{
                auto image=decodeArt(path,limit,false,size);
                QMetaObject::invokeMethod(this,[this,key,image=std::move(image)]()mutable{
                    busy.remove(key);
                    if(image.isNull())failed.insert(key);
                    else cacheArt(key,std::move(image));
                    if(auto view=qobject_cast<QListView*>(parent()))view->viewport()->update();
                    pump();
                },Qt::QueuedConnection);
            }));
        }
    }
    QPixmap request(const QModelIndex &item,QSize size){
        const S file=item.data(Qt::UserRole+1).toString();
        if(file.isEmpty())return {};
        const int limit=qMax(380,2*size.width());
        const S key=artKey(file,limit,false,size);
        QPixmap pix;
        if(QPixmapCache::find(key,&pix)||failed.contains(key)||busy.contains(key))return pix;
        for(auto &req:pending)if(req.key==key){req.item=item;return {};}
        if(pending.size()>=64)pending.removeFirst();
        pending.append(Request{file,key,limit,size,QPersistentModelIndex(item)});
        if(busy.size()<2)QTimer::singleShot(0,this,[this]{pump();});
        return {};
    }
  public:
    using QStyledItemDelegate::QStyledItemDelegate;
    ~Tile()override{pending.clear();pool.waitForDone();}
    QSize sizeHint(const QStyleOptionViewItem &, const QModelIndex &) const override { return {225, 175}; }
    static QPixmap thumbnail(const S &file,QSize target) {
        return artwork(file,qMax(380,2*target.width()),false,target);
    }
    void paint(QPainter *p, const QStyleOptionViewItem &o, const QModelIndex &i) const override {
        p->save();
        p->setRenderHints(QPainter::SmoothPixmapTransform | QPainter::Antialiasing);
        p->setClipRect(o.rect,Qt::IntersectClip);
        const auto r=o.rect.adjusted(2,2,-2,-2);
        const bool active=o.state & QStyle::State_Selected;
        const bool hover=o.state & (QStyle::State_MouseOver|QStyle::State_HasFocus);
        p->setPen(QPen(QColor(active || hover ? teal() : edge()),active ? 2 : 1));
        p->setBrush(QColor(active ? wash() : card()));
        p->drawRoundedRect(r,10,10);

        const auto box=r.adjusted(7,7,-7,-59);
        p->setPen(Qt::NoPen);
        const auto area=box.adjusted(7,6,-7,-6);
        const auto target=area.size()*p->device()->devicePixelRatioF();
        const auto pic=const_cast<Tile*>(this)->request(i,target);
        penlab_art::backdrop(*p,pic,box,7);
        if (!pic.isNull()) drawPic(*p,pic,fit(pic.size(),area));
        else {
            S file=i.data(Qt::UserRole+1).toString();
            auto missing=file.isEmpty()||failed.contains(artKey(file,qMax(380,2*target.width()),false,target));
            textAt(*p,area,missing?L("Photo unavailable","الصورة غير متاحة"):L("Loading…","تحميل…"),muted(),12);
        }
        if (active) {
            QPointF at(o.direction==Qt::RightToLeft?box.right()-13:box.left()+13,box.top()+13);
            p->setPen(Qt::NoPen);
            p->setBrush(QColor(teal()));
            p->drawEllipse(at,9,9);
            p->setPen(QPen(QColor(card()),1.8,Qt::SolidLine,Qt::RoundCap,Qt::RoundJoin));
            p->drawPolyline(QPolygonF{QVector<QPointF>{at+QPointF(-4,0),at+QPointF(-1,3),at+QPointF(4,-3)}});
        }

        QFont f=p->font();
        f.setPixelSize(12);
        f.setWeight(QFont::DemiBold);
        p->setFont(f);
        p->setPen(QColor(ink()));
        const auto label=QRect(r.x()+9,r.bottom()-55,r.width()-18,34);
        const S code=i.data(Qt::UserRole+2).toString().simplified();
        S name=i.data().toString().simplified();
        if (!code.isEmpty() && name.endsWith(" - "+code,Qt::CaseInsensitive)) name.chop(code.size()+3);
        QFontMetrics fm(f,p->device());
        if (fm.horizontalAdvance(name)<=label.width()) p->drawText(label.translated(0,3),Qt::AlignCenter,name);
        else {
            int split=name.lastIndexOf(' ');
            while(split>0 && fm.horizontalAdvance(name.left(split))>label.width())
                split=name.lastIndexOf(' ',split-1);
            if (split<=0) p->drawText(label,Qt::AlignCenter,fm.elidedText(name,Qt::ElideRight,label.width()));
            else {
                p->drawText(label.adjusted(0,0,0,-17),Qt::AlignCenter,name.left(split));
                p->drawText(label.adjusted(0,17,0,0),Qt::AlignCenter,
                            fm.elidedText(name.mid(split+1),Qt::ElideRight,label.width()));
            }
        }
        f.setPixelSize(11);
        f.setWeight(QFont::Medium);
        p->setFont(f);
        p->setPen(QColor(active ? teal() : muted()));
        p->drawText(QRect(label.x(),r.bottom()-21,label.width(),16),Qt::AlignCenter,
                    QFontMetrics(f,p->device()).elidedText(code,Qt::ElideRight,label.width()));
        p->restore();
    }
};
