#pragma once
#include <QGraphicsView>
#include <QGraphicsPixmapItem>
#include <QWheelEvent>
#include <QMouseEvent>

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
class Browser final:public QDialog {
    const Obj index=json(assets+"/gallery/catalog.json").object();
    const Arr devices=index["devices"].toArray(),pens=index["pens"].toArray();
    const Model initial;
    const int selected;
    bool penList=false;
    int angle=0;
    QVector<S> files;
    QVector<S> tokens[2];
    QPushButton *devicesBtn,*pensBtn,*alternate;
    QLabel *hint,*count,*heading,*note;
    QWidget *toolbar;
    QLineEdit *query;
    QListWidget *list;
    QComboBox *choice;
    View *preview;
    Obj current()const{
        if(!list->currentItem())return {};
        int id=list->currentItem()->data(Qt::UserRole).toInt();
        if(id==-1)return {{"name",initial.name},{"code",initial.code}};
        return (penList?pens:devices).at(id).toObject();
    }
    void pick(){
        angle=0;files.clear();
        const Obj item=current();
        Obj shown=item,link;
        const int slot=choice->currentIndex();
        if(!penList&&slot>0){
            link=item["links"].toArray().at(slot-1).toObject();
            shown=pens.at(link["pen"].toInt(-1)).toObject();
        }
        const bool original=!penList&&slot==0&&list->currentItem()&&
            list->currentItem()->data(Qt::UserRole).toInt()==selected&&!initial.photo.isEmpty();
        if(original)files.append(initial.photo);
        else for(auto id:shown["photos"].toArray())files.append(fileFor(id.toInt(-1)));
        alternate->setVisible(files.size()>1);
        alternate->setText(L("Next photo","صورة تانية"));
        preview->showPhoto(files.value(0));
        auto lang=ar?"ar":"en";
        QStringList lines;
        if(link["seller"].toBool())lines<<L("Retailer listing. Check the model and revision.","ترشيح من متجر. راجع رقم الموديل والإصدار.");
        if(!link[lang].toString().isEmpty())lines<<link[lang].toString();
        if(!shown[lang].toString().isEmpty())lines<<shown[lang].toString();
        if(!penList&&slot==0&&!item.isEmpty())
            lines<<(item["links"].toArray().isEmpty()?L("No confirmed pen link for this entry.","مفيش قلم مرتبط بالإصدار ده بشكل مؤكد."):
                L("Use the menu above to see pen photos. Check the revision before choosing a pen.",
                  "اختار القلم من القائمة فوق عشان تشوف صورته. راجع إصدار الجهاز قبل اختيار القلم."));
        note->setText(lines.join("  "));
        note->setVisible(!lines.isEmpty());
    }
    void select(bool startPen=false){
        const Obj item=current();
        QSignalBlocker block(choice);
        choice->clear();
        const bool local=!penList&&list->currentItem()&&list->currentItem()->data(Qt::UserRole).toInt()==selected;
        heading->setText(item.isEmpty()?L("No matches","مفيش نتائج"):local?initial.name:caption(item));
        choice->setVisible(!item.isEmpty()&&!penList);
        preview->setVisible(!item.isEmpty());
        toolbar->setVisible(!item.isEmpty());
        if(!item.isEmpty()){
            choice->addItem(penList?caption(item):L("Device photo","صورة الجهاز"));
            for(auto pair:item["links"].toArray()){
                const Obj link=pair.toObject();
                choice->addItem(caption(pens.at(link["pen"].toInt(-1)).toObject())+
                    (link["seller"].toBool()?L("  ·  Retailer","  ·  متجر"):""));
            }
            if(startPen&&choice->count()>1)choice->setCurrentIndex(1);
        }
        choice->setEnabled(choice->count()>1);pick();
    }
    void filter(bool startPen=false){
        QSignalBlocker block(list);list->clear();
        const S term=searchToken(query->text());
        const auto &entries=penList?pens:devices;
        int row=0;
        auto add=[&](S name,int i){
            auto entry=new QListWidgetItem(name,list);entry->setToolTip(name);
            entry->setData(Qt::UserRole,i);
            if(!penList&&i==selected)row=list->count()-1;
        };
        if(!penList&&selected==-1&&initial.id>=0&&norm(initial.name+initial.code).contains(term))add(initial.name,-1);
        for(int i=0;i<entries.size();++i){
            if(!tokens[penList][i].contains(term))continue;
            add(!penList&&i==selected?initial.name:caption(entries.at(i).toObject()),i);
        }
        devicesBtn->setChecked(!penList);pensBtn->setChecked(penList);
        const S units=penList?L("Pens","الأقلام"):L("Devices","الأجهزة");
        count->setText(units+"  ·  "+n(list->count()));
        if(list->count()){list->setCurrentRow(row);list->scrollToItem(list->currentItem());}
        select(startPen);
    }
    void switchList(bool pen){
        QSignalBlocker block(query);
        penList=pen;query->clear();filter();query->setFocus();
    }
public:
    Browser(QWidget *parent,const Model &m,bool startPen=false):QDialog(parent),initial(m),
        selected(index["desktop"].toObject().value(n(m.id)).toInt(-1)){
        setWindowTitle(L("Device and pen photos","صور الأجهزة والأقلام"));
        setLayoutDirection(ar?Qt::RightToLeft:Qt::LeftToRight);
        setStyleSheet(theme());
        resize(qMin(1060,parent->width()-30),qMin(730,parent->height()-40));
        auto outer=col(this,16);
        auto top=row(outer);
        top->addWidget(label(windowTitle(),19,ink(),600),1);
        top->addWidget(btn(L("Close","إغلاق"),[this]{reject();}));
        auto body=row(outer);body->setSpacing(14);outer->setStretchFactor(body,1);
        auto side=new QVBoxLayout;body->addLayout(side,3);
        auto tabs=row(side);
        devicesBtn=btn(L("Devices","الأجهزة"),[this]{switchList(false);});
        pensBtn=btn(L("Pens","الأقلام"),[this]{switchList(true);});
        for(auto b:{devicesBtn,pensBtn}){b->setCheckable(true);tabs->addWidget(b,1);}
        query=new QLineEdit;query->setPlaceholderText(L("Name or model code","اسم أو كود الموديل"));
        query->setClearButtonEnabled(true);side->addWidget(query);
        list=new QListWidget;list->setMinimumWidth(200);list->setUniformItemSizes(true);
        list->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
        list->setTextElideMode(Qt::ElideRight);list->setLayoutDirection(Qt::LeftToRight);
        side->addWidget(list,1);count=label("",12,muted());side->addWidget(count);
        auto panel=frame();body->addWidget(panel,7);auto main=col(panel,14);
        heading=label("",17,ink(),600);heading->setWordWrap(true);fix(heading);main->addWidget(heading);
        choice=combo();choice->setSizePolicy(QSizePolicy::Ignored,QSizePolicy::Fixed);
        choice->setAccessibleName(L("Device or pen photo","صورة الجهاز أو القلم"));main->addWidget(choice);
        preview=new View;main->addWidget(preview,1);
        toolbar=new QWidget;main->addWidget(toolbar);auto actions=new QHBoxLayout(toolbar);
        actions->setContentsMargins(0,0,0,0);actions->setSpacing(8);
        alternate=btn("",[this]{
            if(files.isEmpty())return;
            angle=(angle+1)%files.size();preview->showPhoto(files[angle]);
            alternate->setText(n(angle+1)+" / "+n(files.size())+L("  Next","  التالي"));
        });
        actions->addWidget(alternate);
        hint=label(L("Wheel to zoom · Drag to pan","كبّر بالبكرة واسحب الصورة"),12,muted());fix(hint);
        actions->addWidget(hint,1);
        for(int x:{-1,0,1}){
            auto b=btn(x<0?S("−"):x>0?S("+"):L("Fit","ملاءمة"),[this,x]{preview->zoom(x<0?.8:x>0?1.25:0);});
            b->setAccessibleName(x<0?L("Zoom out","تصغير"):x>0?L("Zoom in","تكبير"):b->text());
            actions->addWidget(b);
        }
        note=label("",13,ink());note->setWordWrap(true);fix(note);main->addWidget(note);
        for(int t:{0,1})for(auto value:(t?pens:devices)){
            auto o=value.toObject();S words=caption(o);
            for(auto alias:o["aliases"].toArray())words+=" "+alias.toString();
            if(!t&&tokens[t].size()==selected)words+=" "+initial.name+" "+initial.code;
            tokens[t].append(searchToken(words));
        }
        connect(query,&QLineEdit::textChanged,this,[this]{filter();});
        connect(list,&QListWidget::currentRowChanged,this,[this]{select();});
        connect(choice,QOverload<int>::of(&QComboBox::currentIndexChanged),this,[this]{pick();});
        if(startPen&&selected<0)switchList(true);else filter(startPen);
        query->setFocus();
    }
};
}
