#pragma once
#include "core.h"

// Catalog photos use white paper, but reference diagrams use pale blue. Learn
// the matte from the perimeter only. Don't touch photographs with a textured
// border, or PNGs that already have alpha. The original files are never changed.
namespace penlab_art {
static QImage prepare(QImage src, bool trim) {
    if (src.isNull() || src.width() < 3 || src.height() < 3) return src;
    const int w=src.width(), h=src.height();
    if (!src.hasAlphaChannel()) {
        src=src.convertToFormat(QImage::Format_ARGB32);
        QRgb *px=reinterpret_cast<QRgb *>(src.bits());
        const int size=w*h;
        auto perimeter=[&](auto visit) {
            for (int x=0;x<w;++x) { visit(x); visit(size-w+x); }
            for (int y=w;y<size-w;y+=w) { visit(y); visit(y+w-1); }
        };
        int histogram[256]={};
        int count=0;
        perimeter([&](int i) {
            QRgb c=px[i];
            if (qMin(qMin(qRed(c),qGreen(c)),qBlue(c))>=218 &&
                qAbs(qRed(c)-qBlue(c))<26 && qAbs(qGreen(c)-qBlue(c))<26) {
                ++histogram[qGray(c)];
                ++count;
            }
        });
        // Close-up stylus references often reach both horizontal edges.
        // Edge-to-edge diagrams can leave paper visible only in their
        // corners. Require all four corners to agree with the pale driver
        // matte, plus dark artwork intersecting the upper or lower edge.
        const auto driverCorner=[&](int i){
            QRgb c=px[i];
            return qAbs(qRed(c)-236)<=6 && qAbs(qGreen(c)-241)<=6 && qAbs(qBlue(c)-245)<=6;
        };
        const bool closeMap=!trim && w<=3*h && driverCorner(0) && driverCorner(w-1)
            && driverCorner(size-1) && driverCorner(size-w)
            && (qGray(px[w/2])<140 || qGray(px[size-w/2-1])<140);
        const double minimum=closeMap?.025:(!trim && w>3*h) ? .13 : .65;
        if (count < (w+h-2)*minimum) return src;
        int peak=int(std::max_element(histogram,histogram+256)-histogram);
        int red=0,green=0,blue=0;
        count=0;
        perimeter([&](int i) {
            QRgb c=px[i];
            if (qAbs(qGray(c)-peak)<=2) {
                red+=qRed(c); green+=qGreen(c); blue+=qBlue(c); ++count;
            }
        });
        if (count < (w+h-2)*minimum) return src;
        red/=count; green/=count; blue/=count;
        if (qMin(qMin(red,green),blue)<216) return src;
        auto delta=[&](QRgb c) {
            return qMax(qAbs(red-qRed(c)),qMax(qAbs(green-qGreen(c)),qAbs(blue-qBlue(c))));
        };
        // Some driver references consist only of faint control outlines on
        // an empty sheet. Preserve the outlines and increase their contrast
        // on both themes without replacing the interior with white blocks.
        if (w<=3*h) {
            int empty=0,solid=0,samples=0;
            for (int i=0;i<size;i+=13) {
                ++samples;
                empty+=delta(px[i])<=8;
                solid+=delta(px[i])>168;
            }
            if (empty>.80*samples && solid<.003*samples) {
                for (int i=0;i<size;++i) {
                    int alpha=qBound(0,(delta(px[i])-8)*7,255);
                    px[i]=alpha ? qRgba(30,57,73,alpha) : 0;
                }
                return src;
            }
        }
        // A four-connected search leaves light bezels, screens and interiors
        // untouched. Keep the original dimensions for all mapped artwork.
        QVector<int> queue;
        queue.reserve(size/2);
        auto add=[&](int i){
            if (px[i] && delta(px[i])<=8) { px[i]=0; queue.append(i); }
        };
        perimeter(add);
        auto neighbors=[&](int i,auto visit){
            const int x=i%w;
            if (x) visit(i-1);
            if (x<w-1) visit(i+1);
            if (i>=w) visit(i-w);
            if (i<size-w) visit(i+w);
        };
        const bool paper=qMin(qMin(red,green),blue)>=249;
        for(int j=0;j<queue.size();++j) {
            // Many catalog JPEGs include a gray drop shadow baked into
            // white paper. Follow only gradual, neutral changes from the
            // matte. A sharp transition, tint, or outline stops the search.
            const int shade=qAlpha(px[queue[j]]);
            neighbors(queue[j],[&](int i){
                const QRgb c=px[i];
                if (qAlpha(c)!=255) return;
                const int d=delta(c);
                if (d<=8) { px[i]=0; queue.append(i); return; }
                // Slightly tinted reflections occur beneath a few tablets.
                const int tint=i>size*3/5 ? 29 : 6;
                if (paper && d<=100 && qAbs(d-shade)<=16 &&
                    qAbs(qRed(c)-qGreen(c))<=tint && qAbs(qBlue(c)-qRed(c))<=tint) {
                    auto channel=[&](int v,int base) { return qBound(0,base+(v-base)*255/d,255); };
                    px[i]=qRgba(channel(qRed(c),red),channel(qGreen(c),green),channel(qBlue(c),blue),d);
                    queue.append(i);
                }
            });
        }
        // The source is a flattened JPEG. Soften just one antialiased edge
        // pixel and remove the paper's contribution before smooth resampling.
        auto soften=[&](int i){
            QRgb c=px[i];
            if(qAlpha(c)!=255) return;
            const int d=delta(c);
            if (d>=176) return;
            const int alpha=qMax(20,d*255/176);
            auto mix=[&](int v,int base){return qBound(0,base+(v-base)*255/alpha,255);};
            px[i]=qRgba(mix(qRed(c),red),mix(qGreen(c),green),mix(qBlue(c),blue),alpha);
        };
        for (int i:queue) neighbors(i,soften);
    } else {
        src=src.convertToFormat(QImage::Format_ARGB32);
    }
    if (!trim) return src;
    int l=w,r=-1,t=h,b=-1;
    for (int y=0;y<h;++y) {
        const auto *row=reinterpret_cast<const QRgb *>(src.constScanLine(y));
        for (int x=0;x<w;++x) if(qAlpha(row[x])>50) {
            l=qMin(l,x); r=qMax(r,x); t=qMin(t,y); b=y;
        }
    }
    if (r<=l || b<=t) return src;
    const QRect crop=QRect(QPoint(l,t),QPoint(r,b)).adjusted(-2,-2,2,2)&src.rect();
    return crop==src.rect()?src:src.copy(crop);
}
// A thumbnail and a full-size photo each need only one inexpensive probe.
// No native pixmap reads, sampling, or source decoding on a theme switch.
enum Tone { Deep, Normal, Pale, Outline };
static QCache<qint64,Tone> &tones() {
    static QCache<qint64,Tone> table(1500);
    return table;
}
static Tone classify(const QImage &im) {
    qint64 light=0,opacity=0,count=0;
    const int sx=qMax(1,im.width()/64), sy=qMax(1,im.height()/64);
    for(int y=sy/2;y<im.height();y+=sy) {
        auto row=reinterpret_cast<const QRgb *>(im.constScanLine(y));
        for(int x=sx/2;x<im.width();x+=sx) {
            opacity+=qAlpha(row[x]);
            light+=qGray(row[x]); // premultiplied
            ++count;
        }
    }
    if (opacity<count*22) return Outline;
    const auto level=light*255/qMax<qint64>(1,opacity);
    return level<105 ? Deep : level>175 ? Pale : Normal;
}
static void backdrop(QPainter &p,const QPixmap &pic,QRectF bounds,qreal radius) {
    const auto cached=tones().object(pic.cacheKey());
    const Tone tone=cached?*cached:Normal;
    QRadialGradient glow(.5,.45,.77);
    glow.setCoordinateMode(QGradient::ObjectBoundingMode);
    if(tone==Outline) {
        glow.setColorAt(0,QColor(dark?"#d3e0e6":"#ffffff"));
        glow.setColorAt(1,QColor(dark?"#899fad":"#e5edf2"));
    } else if(dark) {
        glow.setColorAt(0,QColor(tone==Deep?"#898b99":"#535561"));
        glow.setColorAt(.68,QColor(tone==Deep?"#626573":"#373945"));
        glow.setColorAt(1,QColor("#464854"));
    } else {
        glow.setColorAt(0,QColor(tone==Pale?"#c4c5ce":"#ffffff"));
        glow.setColorAt(1,QColor(tone==Pale?"#ecf0f4":"#f1f2f6"));
    }
    p.save();
    p.setPen(Qt::NoPen);
    p.setBrush(glow);
    p.drawRoundedRect(bounds,radius,radius);
    p.restore();
}
}

// All compositing is theme-neutral. Qt's bounded LRU holds only the final
// thumbnail for a grid item, never its full decoded source or a copy per theme.
static S artKey(const S &file,int limit,bool mapped,QSize thumbnail){
    return "penlab:art:"+n(limit)+":"+n(mapped)+":"+n(thumbnail.width())+":"+
                n(thumbnail.height())+":"+file;
}
// Safe on image workers. The QPixmap conversion and both caches stay on the UI thread.
static QImage decodeArt(const S &file,int limit,bool mapped,QSize thumbnail) {
    if (file.isEmpty() || limit<=0) return {};
    QImageReader reader(file);
    const auto size=reader.size();
    if (size.isEmpty() || size.width()>10000 || size.height()>10000) return {};
    if (size.width()>limit || size.height()>limit)
        reader.setScaledSize(size.scaled(limit,limit,Qt::KeepAspectRatio));
    QImage im=penlab_art::prepare(reader.read(),!mapped);
    if (im.isNull()) return {};
    im=im.convertToFormat(QImage::Format_ARGB32_Premultiplied);
    if (!thumbnail.isEmpty() && (im.width()>thumbnail.width() || im.height()>thumbnail.height()))
        im=im.scaled(thumbnail,Qt::KeepAspectRatio,Qt::SmoothTransformation);
    const auto tone=penlab_art::classify(im);
    // Keep narrow reference lines visible after filtering down to a tile.
    if (tone==penlab_art::Outline && !thumbnail.isEmpty()) {
        for (int y=0;y<im.height();++y) {
            auto row=reinterpret_cast<QRgb *>(im.scanLine(y));
            for (int x=0;x<im.width();++x) {
                const auto c=qUnpremultiply(row[x]);
                row[x]=qPremultiply(qRgba(qRed(c),qGreen(c),qBlue(c),qMin(255,3*qAlpha(c))));
            }
        }
    }
    return im;
}
static QPixmap cacheArt(const S &key,QImage im) {
    if(im.isNull())return {};
    const auto tone=penlab_art::classify(im);
    auto pic=QPixmap::fromImage(std::move(im));
    penlab_art::tones().insert(pic.cacheKey(),new penlab_art::Tone(tone));
    QPixmapCache::insert(key,pic);
    return pic;
}

static QPixmap artwork(const S &file,int limit=1600,bool mapped=false,QSize thumbnail={}) {
    const S key=artKey(file,limit,mapped,thumbnail);
    QPixmap pic;
    if (QPixmapCache::find(key,&pic))return pic;
    return cacheArt(key,decodeArt(file,limit,mapped,thumbnail));
}
