#include <QPainterPath>
#pragma once
#include "core.h"
#include "original/ink.h"
#include "surface_guides.h"
// Cached artwork is composited at runtime. Coordinates always refer to the entire original.
static QPixmap artwork(S file, int limit = 1600) {
    if (file.isEmpty())
        return {};
    S key = file + n(limit) + n(dark);
    QPixmap pic;
    if (QPixmapCache::find(key, &pic))
        return pic;
    QImageReader r(file);
    auto z = r.size();
    if (!z.isValid() || z.width() > 10000 || z.height() > 10000)
        return {};
    if (z.width() > limit || z.height() > limit)
        r.setScaledSize(z.scaled(limit, limit, Qt::KeepAspectRatio));
    QImage im = r.read().convertToFormat(QImage::Format_ARGB32);
    if (dark && !im.isNull()) {
        int w = im.width(), h = im.height();
        QVector<int> queue;
        auto add = [&](int i) {
            QRgb &c = ((QRgb *)im.bits())[i];
            if (qAlpha(c) && qMin(qMin(qRed(c), qGreen(c)), qBlue(c)) > 224) {
                c = 0;
                queue << i;
            }
        };
        for (int i = 0; i < w; ++i) {
            add(i);
            add((h - 1) * w + i);
        }
        for (int j = 0; j < h; ++j) {
            add(j * w);
            add(j * w + w - 1);
        }
        for (int i = 0; i < queue.size(); i++) {
            int a = queue[i];
            if (a % w)
                add(a - 1);
            if (a % w < w - 1)
                add(a + 1);
            if (a >= w)
                add(a - w);
            if (a < w * (h - 1))
                add(a + w);
        }
    }
    pic = QPixmap::fromImage(im);
    QPixmapCache::insert(key, pic);
    return pic;
}
static QRectF fit(QSize obj, QRectF r) {
    if (obj.isEmpty() || r.isEmpty())
        return {};
    QSizeF s = obj;
    s.scale(r.size(), Qt::KeepAspectRatio);
    return QRectF(r.center() - QPointF(s.width() / 2, s.height() / 2), s);
}
static void drawPic(QPainter &p, QPixmap im, QRectF r) {
    if (!im.isNull())
        p.drawPixmap(r, im, QRectF(im.rect()));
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
        const QColor lightInk("#182831");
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
                eraser.setPen(QPen(Qt::black, 30, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
                if (!from || sample.start) eraser.drawPoint(pos);
                else eraser.drawLine(pixel(v[from - 1]), pos);
            } else {
                // Fallback strength affects width only; never fabricate a sensor reading.
                nib.deposit(layer, pos, sample.p < 0 ? .5 : sample.p, brush, dark, lightInk);
            }
        }
        p.drawImage(QRectF(QPointF(0, 0), QSizeF(size())), layer, layer.rect());
    }

    void layoutPhoto(QPainter &p, bool map) {
        auto &a = *s;
        auto &m = model;
        bool pen = (!map && a.task == PenKeys && !m.pen.isEmpty());
        bool reference = map && !m.layout.isEmpty();
        QPixmap pic = artwork(pen ? m.pen : reference ? m.layout : m.photo);
        QRectF r = fit(pic.size(), QRectF(rect()).adjusted(12, 14, -12, map || a.task==PenKeys ? -76 : -20));
        drawPic(p, pic, r);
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
                    double u = z[i].toDouble();
                    pulse({r.x() + r.width() * u, r.center().y()},
                          i == 0   ? a.contact
                          : i == 1 ? a.b1
                          : i == 2 ? a.b2
                                   : a.rub,
                          i == 0   ? a.contact
                          : i == 1 ? a.side
                          : i == 2 ? a.side2
                                   : a.eraser,
                          i == 0   ? "•"
                          : i == 3 ? "E"
                                   : n(i),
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
                const auto stamp = dial ? a.dialFlash.value(j) : a.keyFlash.value(i + 1);
                const bool flash = stamp > 0 && now >= stamp && now - stamp < 260;
                pulse(pt, trusted && (flash || (!dial && a.down.contains(i + 1))),
                      trusted && (dial ? a.dir.value(j) == 3 : a.up.contains(i + 1)),
                      m.position() ? n(i + 1) : "·", trusted ? a.spin.value(j) * .35 : 0., dial);
            }
        }
        if (pic.isNull() && !map && a.task != PenKeys) {
            textAt(p, QRectF(rect()).adjusted(10, 6, -10, -6),
                   m.id >= 0 ? L("No photo is available for this model.", "صورة الموديل ده غير متاحة.")
                             : L("Choose a model from the catalog to see its photo.",
                                 "اختار الموديل من الكتالوج لعرض صورته."),
                   muted(), 15, Qt::AlignCenter | Qt::TextWordWrap);
        }
        if ((map && (!reference || pic.isNull())) || (a.task == PenKeys && !pen)) {
            // No physical picture: keep the received signal visible without assigning a position.
            QRectF textArea(6, 6, width() - 12, qMax(20, height() - 86));
            if (pic.isNull()) {
                const S feedback = map ? a.lastSignal :
                            a.rub ? L("Eraser", "الممحاة") :
                            a.b1 ? L("Side 1", "الزر الأول") :
                            a.b2 ? L("Side 2", "الزر الثاني") :
                            a.contact ? L("Tip", "سن القلم") : taskHint(PenKeys);
                textAt(p, textArea, feedback.isEmpty() ? taskHint(Controls) : feedback, teal(), 18,
                       Qt::AlignCenter | Qt::TextWordWrap);
            }
        }
        if (a.task == PenKeys) {
            SurfaceGuides{p,a,m,double(width()),double(height()),full}.penStatus();
        } else if (map) {
            S status = a.lastSignal;
            if (status.isEmpty())
                status =
                    m.map.contains("companion")
                        ? L("Test the separate ACK05 from the device list", "اختبر ACK05 من قائمة الأجهزة")
                        : L("Waiting for a signal from the selected device", "في انتظار إشارة من الجهاز المختار");
            if (status == a.lastSignal && pic.isNull() && !status.isEmpty())
                status = taskName(Controls);
            const auto age = QDateTime::currentMSecsSinceEpoch() - a.lastFlash;
            textAt(p, QRectF(4, height() - 72, width()-8, 34), status,
                   age >= 0 && age < 260 ? alert() : teal(), width()<430?11:14,Qt::AlignCenter|Qt::TextWordWrap);
            S dirText;
            for (int i = 1; i <= qMin(3, m.dials); ++i)
                dirText += "  D" + n(i) + "  " + (a.dir.value(i) & 1 ? "↻" : "·") + " " +
                           (a.dir.value(i) & 2 ? "↺" : "·");
            const auto label=m.position() && !a.signalSource().isEmpty()
                ? a.signalSource() : L("Reference only · order unknown", "مرجع فقط · ترتيب غير مؤكد");
            textAt(p, QRectF(4, height()-38, width()-8, 34), label+"   "+dirText,
                   muted(),width()<430?10:12,Qt::AlignCenter|Qt::TextWordWrap);
        }
    }

  public:
    Session *s = nullptr;
    Model model;
    bool dots = true, full = false;
    int brush = 10;
    explicit Surface(QWidget *w = nullptr) : QWidget(w) {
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
        p.setBrush(QColor(dark ? "#101d27" : "#F6F9FA"));
        p.drawRoundedRect(QRectF(rect()), 14, 14);
        if (!s || (!s->running && model.id < 0 && model.photo.isEmpty())) {
            const bool connected = s && !s->identity.key.empty();
            const Session empty;
            SurfaceGuides{p, s ? *s : empty, model, double(width()), double(height()), full}.waiting(connected);
            return;
        }
        auto &a = *s;
        int t = a.task, w = width(), h = height();
        if (!a.running || t == Photo || t == Controls || t == PenKeys) {
            layoutPhoto(p, t == Controls);
            return;
        }
        if (dots && t != Coverage && t != Curve) {
            p.setPen(QPen(QColor(dark ? "#293d4a" : "#d4e0e1"), 1.4, Qt::SolidLine, Qt::RoundCap));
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
        guides.draw();
        if (!a.strokes.isEmpty())
            strokes(p);
        if (a.havePoint && t != Curve && t != Touch) {
            QPointF pos(a.x*(w-1), a.y*(h-1));
            const bool outside = (t == Horizontal || t == Diagonal) &&
                std::abs(a.y - (t==Horizontal ? .5 : a.x)) > Session::lineTolerance;
            auto c=QColor(outside || a.rub ? alert() : teal());
            const double radius = a.rub ? 15. : (a.pressure>0 && a.contact ? 6. + a.pressure*9 : 6.);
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

class Tile : public QStyledItemDelegate {
  public:
    using QStyledItemDelegate::QStyledItemDelegate;
    QSize sizeHint(const QStyleOptionViewItem &, const QModelIndex &) const override { return {211, 169}; }
    void paint(QPainter *p, const QStyleOptionViewItem &o, const QModelIndex &i) const override {
        p->save();
        p->setRenderHints(QPainter::SmoothPixmapTransform | QPainter::Antialiasing);
        p->setClipRect(o.rect);
        auto r = o.rect.adjusted(4, 4, -5, -5);
        bool active = o.state & QStyle::State_Selected;
        p->setPen(QPen(QColor(active ? teal() : edge()), active ? 2 : 1));
        p->setBrush(QColor(active ? wash() : card()));
        p->drawRoundedRect(r, 12, 12);
        auto pic = artwork(i.data(Qt::UserRole + 1).toString(), 380);
        auto rect = r.adjusted(12, 8, -12, -62);
        drawPic(*p, pic, fit(pic.size(), rect));
        textAt(*p, QRectF(r.x() + 4, r.bottom() - 62, r.width() - 8, 41), i.data().toString(), ink(), 12,
               Qt::AlignCenter | Qt::TextWordWrap);
        textAt(*p, QRectF(r.x(), r.bottom() - 21, r.width(), 16), i.data(Qt::UserRole + 2).toString(), teal(), 11);
        p->restore();
    }
};
