// Run from the project root. Set PHOTO_SHOTS to save the rendered review sheets.
#ifdef NDEBUG
#undef NDEBUG
#endif
#include "../surface.h"
#include <QStandardItemModel>
#include <cassert>
#include <iostream>

static void testPaper() {
    for(auto paper:{qRgb(255,255,255),qRgb(235,241,245)}) {
        QImage im(100,60,QImage::Format_RGB32);
        im.fill(paper);
        QPainter p(&im);
        p.fillRect(12,14,76,32,Qt::black);
        p.fillRect(14,16,72,28,Qt::white);
        p.end();
        const auto mapped=penlab_art::prepare(im,false);
        assert(mapped.size()==im.size());
        assert(mapped.pixel(0,0)==0 && mapped.pixel(50,30)==qRgb(255,255,255));
        assert(mapped.pixel(12,14)==qRgb(0,0,0));
        assert(penlab_art::prepare(im,true).size()==QSize(80,36));
        im=im.convertToFormat(QImage::Format_ARGB32);
        im.setPixel(8,10,qRgba(10,50,240,180));
        assert(penlab_art::prepare(im,false)==im);
    }
}

int main(int argc,char **argv) {
    testPaper();
    const QImage tight("assets/map65.jpg");
    const auto cut=penlab_art::prepare(tight,false);
    assert(!cut.isNull() && cut.size()==tight.size() && !qAlpha(cut.pixel(0,0)));
    assert(cut.pixel(tight.width()/2,tight.height()/2)==tight.pixel(tight.width()/2,tight.height()/2));
    QApplication app(argc,argv);
    QApplication::setStyle("Fusion");
    QPixmapCache::setCacheLimit(62000);
    QTemporaryDir temp;
    assert(temp.isValid());
    assets="assets";
    storeDir=temp.path();
    Catalog cat;
    cat.load();
    assert(cat.list.size()==238);
    auto dir=qEnvironmentVariable("PHOTO_SHOTS");
    if(!dir.isEmpty()) assert(QDir().mkpath(dir));
    auto save=[&](const QImage &image,S name){
        if(!dir.isEmpty()) assert(image.save(dir+"/"+name+".png"));
    };
    QStandardItemModel items;
    int maps=0,pens=0;
    for(auto &m:cat.list){
        auto item=new QStandardItem(m.name);
        item->setData(m.photo,Qt::UserRole+1);
        item->setData(m.code,Qt::UserRole+2);
        items.appendRow(item);
        if(!m.pen.isEmpty()) ++pens;
        if(!m.layout.isEmpty()) ++maps;
    }
    assert(maps==159 && pens==66);
    Tile tile;
    QStyleOptionViewItem opt;
    opt.rect=QRect(QPoint(),tile.sizeHint(opt,{}));
    const int w=231,h=179, cols=5, rows=5;
    opt.rect.moveCenter(QRect(0,0,w,h).center());
    QVector<qint64> lightKeys;
    const auto target=opt.rect.size()-QSize(32,82);
    QElapsedTimer elapsed;
    elapsed.start();
    for(bool theme:{false,true}){
        dark=theme;
        S prefix=dark?"dark":"light";
        QImage all(14*96,17*68,QImage::Format_RGB32);
        all.fill(QColor(bg()));
        QPainter overview(&all);
        overview.setRenderHint(QPainter::SmoothPixmapTransform);
        for(int page=0;page*cols*rows<items.rowCount();++page){
            QImage sheet(cols*w,rows*h,QImage::Format_RGB32);
            sheet.fill(QColor(bg()));
            QPainter p(&sheet);
            for(int cell=0;cell<cols*rows;++cell){
                int i=page*cols*rows+cell;
                if(i>=items.rowCount()) break;
                const auto &m=cat.list[i];
                QPixmap image=Tile::thumbnail(m.photo,target);
                assert(!image.isNull());
                if (!dark) lightKeys.append(image.cacheKey());
                else assert(lightKeys.at(i)==image.cacheKey());
                p.save();
                p.translate(cell%cols*w,cell/cols*h);
                opt.state=QStyle::State_Enabled;
                if(!cell) opt.state|=QStyle::State_Selected;
                else if(cell==1) opt.state|=QStyle::State_MouseOver;
                tile.paint(&p,opt,items.index(i,0));
                p.restore();
                penlab_art::backdrop(overview,image,QRectF(i%14*96,i/14*68,95,67),4);
                drawPic(overview,image,fit(image.size(),QRectF(i%14*96+4,i/14*68+4,87,59)));
            }
            p.end();
            save(sheet,prefix+"-"+n(page+1).rightJustified(2,'0'));
        }
        overview.end();
        save(all,prefix+"-overview");
    }
    // Reference locations normalize against the entire, untrimmed bitmap.
    // Render the full collection over each background without editing files.
    for(bool theme:{false,true}){
        dark=theme;
        QImage refs(14*96,17*76,QImage::Format_RGB32);
        refs.fill(QColor(bg()));
        QPainter p(&refs);
        p.setRenderHint(QPainter::SmoothPixmapTransform);
        int i=0;
        for (bool stylus:{false,true}) for (const auto &m:cat.list) {
            const auto &file=stylus?m.pen:m.layout;
            if(file.isEmpty()) continue;
            auto pix=artwork(file,1600,true);
            assert(!pix.isNull());
            const auto original=QImageReader(file).size();
            const auto expected=original.width()>1600||original.height()>1600?
                original.scaled(1600,1600,Qt::KeepAspectRatio):original;
            assert(pix.size()==expected);
            const QRectF r(i%14*96+2,i/14*76+2,92,72);
            penlab_art::backdrop(p,pix,r,4);
            drawPic(p,pix,fit(pix.size(),r.adjusted(2,2,-2,-2)));
            ++i;
        }
        p.end();
        save(refs,dark?"dark-controls":"light-controls");
    }
    std::cout<<items.rowCount()<<" devices, "<<maps<<" layouts, "<<pens<<" pens. "<<elapsed.elapsed()<<"ms\n";
}
