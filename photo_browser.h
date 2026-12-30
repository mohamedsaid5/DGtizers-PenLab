#pragma once
#include <QGraphicsView>
#include <QGraphicsPixmapItem>
#include <QWheelEvent>
#include <QMouseEvent>
#include "match_data.h"

// A read-only reference. Never change the active tablet, sensor profile,
// calibrated landmarks or manual pen layout when browsing another model.
namespace photos {
class View final : public QGraphicsView {
    QGraphicsScene scene_;
    qreal factor=1;
    void refit(){
        if(scene_.sceneRect().isEmpty())return;
        const auto area=viewport()->size()-QSize(24,24);
        const auto size=scene_.sceneRect().size();
        const qreal scale=qMax(.01,qMin(area.width()/size.width(),area.height()/size.height()))*factor;
        setTransform(QTransform::fromScale(scale,scale));
    }
public:
    explicit View(QWidget *parent=nullptr):QGraphicsView(parent){
        setScene(&scene_);
        setStyleSheet("QGraphicsView{background:#fff;border:0;border-radius:10px;}");
        setFrameShape(QFrame::NoFrame);
        setRenderHint(QPainter::SmoothPixmapTransform);
        setTransformationAnchor(AnchorUnderMouse);
        setDragMode(ScrollHandDrag);
        setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
        setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
        setMinimumSize(140,130);
        setLayoutDirection(Qt::LeftToRight);
        setAccessibleName(L("Photo preview","معاينة الصورة"));
    }
    void showPhoto(const S &file){
        scene_.clear();factor=1;
        QImageReader reader(file);
        auto size=file.isEmpty()?QSize():reader.size();
        QPixmap pic;
        if(size.isValid()&&size.width()<=10000&&size.height()<=10000){
            if(qMax(size.width(),size.height())>4096)
                reader.setScaledSize(size.scaled(4096,4096,Qt::KeepAspectRatio));
            pic=QPixmap::fromImage(reader.read());
        }
        if(pic.isNull()){
            auto msg=scene_.addSimpleText(L("No verified image for this model","مفيش صورة مؤكدة للموديل ده"));
            msg->setBrush(QColor("#61687a"));
            scene_.setSceneRect(msg->boundingRect().adjusted(-100,-100,100,100));
        }else{
            scene_.addPixmap(pic)->setTransformationMode(Qt::SmoothTransformation);
            scene_.setSceneRect(pic.rect());
        }
        refit();centerOn(scene_.sceneRect().center());
    }
    void zoom(qreal multiplier){
        factor=multiplier==0?1:qBound(1.,factor*multiplier,8.);
        refit();
        if(factor==1)centerOn(scene_.sceneRect().center());
    }
    qreal magnification()const{return factor;}
protected:
    void resizeEvent(QResizeEvent *e)override{QGraphicsView::resizeEvent(e);refit();}
    void wheelEvent(QWheelEvent *e)override{
        if(e->angleDelta().y())zoom(e->angleDelta().y()>0?1.25:.8);
        e->accept();
    }
    void mouseDoubleClickEvent(QMouseEvent *e)override{zoom(factor==1?2.:0.);e->accept();}
};
static S fileFor(int number){
    if(number<0)return {};
    return number<238?catalogPhoto(number):assets+"/gallery/"+n(number)+".jpg";
}
static S searchToken(S words){
    for(int i=0;i<words.size();++i){
        const auto d=words.at(i).digitValue();
        if(d>=0)words[i]=QChar('0'+d);
    }
    return norm(words);
}
static S caption(const Obj &o){
    S name=o["brand"].toString()+" "+o["name"].toString(),code=o["code"].toString();
    if(!code.isEmpty()&&!name.contains(code,Qt::CaseInsensitive))name+="  ·  "+code;
    return name;
}
// Reference IDs occupy independent slots in this vector, never Session::model.
// The only route into a test is through a valid, explicitly selected profile.
struct Entry {
    bool pen=false;
    S name,words,code,cue,stable,brand;
    QStringList traits;
    QVector<S> files;
    QVector<int> profiles;
    struct Link {int target;bool retailer;S note;};
    QVector<Link> links;
    bool matches(const S &q)const{
        return q.isEmpty()||words.contains(q,Qt::CaseInsensitive);
    }
};
struct Index {
    S folder;
    QVector<Entry> rows;
    QMap<int,int> byProfile;
    void build(const Catalog &cat){
        rows.clear();byProfile.clear();
        auto obj=matchdata::load(folder);
        if(obj.isEmpty())obj=json(assets+"/gallery/catalog.json").object();
        const auto devices=obj["devices"].toArray(),pens=obj["pens"].toArray();
        const auto ids=obj["desktop"].toObject();
        const S lang=ar?"ar":"en";
        for(bool pen:{false,true})for(auto value:(pen?pens:devices)){
            auto o=value.toObject();
            Entry e;e.pen=pen;e.name=caption(o);e.words=e.name;e.code=o["code"].toString();
            e.cue=o[lang].toString();e.brand=o["brand"].toString();
            e.stable=S(pen?"P/":"D/")+e.brand+"/"+o["name"].toString();
            for(auto v:o["traits"].toArray())e.traits<<v.toString();
            for(auto alias:o["aliases"].toArray())e.words+=" "+alias.toString();
            for(auto id:o["photos"].toArray())if(id.toInt(-1)>=0)e.files.append(folder.isEmpty()?fileFor(id.toInt()):folder+"/images/"+n(id.toInt())+".jpg");
            rows.append(e);
        }
        for(int d=0;d<devices.size();++d){
            for(auto value:devices.at(d).toObject()["links"].toArray()){
                auto link=value.toObject();
                int pen=link["pen"].toInt(-1);
                if(pen<0||pen>=pens.size())continue;
                int p=devices.size()+pen;
                const auto msg=link[lang].toString();
                const bool seller=link["seller"].toBool();
                rows[d].links.append({p,seller,msg});
                rows[p].links.append({d,seller,msg});
            }
        }
        for(const auto &m:cat.list){
            int id=ids.value(n(m.id)).toInt(-1);
            if(id<0||id>=devices.size()){
                id=rows.size();Entry e;e.name=m.name;e.code=m.code;e.stable="L/"+n(m.id);rows.append(e);
            }
            byProfile.insert(m.id,id);
            Entry &e=rows[id];
            e.profiles.append(m.id);
            e.words+=" "+m.name+" "+m.code+" "+m.usb;
        }
        for(auto &e:rows){
            const auto tokens=searchToken(e.words);
            e.words+=' '+tokens;
        }
    }
};
}
