#pragma once
// Keep native keyboard, accessibility and focus semantics. All control glyphs use scalable strokes.
#include <QListView>
#include <QStyleOptionViewItem>
static void pickerLabel(QPainter &p,QRect bounds,const QString &name,const QIcon &icon,
                        const QColor &color,bool rtl) {
    if(!icon.isNull()){
        icon.paint(&p,QRect(rtl?bounds.right()-21:bounds.left(),bounds.center().y()-10,22,21));
        bounds.adjust(rtl?0:30,0,rtl?-30:0,0);
    }
    p.setPen(color);
    p.drawText(bounds,Qt::AlignAbsolute|(rtl?Qt::AlignRight:Qt::AlignLeft)|Qt::AlignVCenter|Qt::TextSingleLine,
               p.fontMetrics().elidedText(name,Qt::ElideRight,qMax(0,bounds.width())));
}
class PickerRow final:public QStyledItemDelegate {
    QComboBox *owner;
public:
    explicit PickerRow(QComboBox *c):QStyledItemDelegate(c),owner(c){}
    QSize sizeHint(const QStyleOptionViewItem &o,const QModelIndex &i) const override {
        int icon=i.data(Qt::DecorationRole).isNull()?0:30;
        return {o.fontMetrics.horizontalAdvance(i.data().toString())+icon+62,qMax(36,o.fontMetrics.height()+15)};
    }
    void paint(QPainter *p,const QStyleOptionViewItem &opt,const QModelIndex &index) const override {
        const bool current=index.row()==owner->currentIndex();
        const bool hover=opt.state&(QStyle::State_Selected|QStyle::State_MouseOver);
        const bool rtl=owner->isRightToLeft();
        QRect r=opt.rect.adjusted(2,1,-2,-1);
        p->save();
        p->setRenderHint(QPainter::Antialiasing);
        p->setPen(Qt::NoPen);
        if(current || hover){
            p->setBrush(QColor(current?wash():bg()));
            p->drawRoundedRect(r,7,7);
        }
        if(current){
            p->save();p->translate(rtl?r.left()+8:r.right()-26,r.center().y()-9);p->scale(.79,.79);
            ui::drawMark(*p,ui::Success,QColor(teal()));p->restore();
        }
        auto f=opt.font;f.setWeight(current?QFont::DemiBold:QFont::Normal);p->setFont(f);
        pickerLabel(*p,r.adjusted(rtl?33:10,0,rtl?-10:-33,0),index.data().toString(),
                    qvariant_cast<QIcon>(index.data(Qt::DecorationRole)),QColor(current?teal():ink()),rtl);
        p->restore();
    }
};
class Picker final:public QComboBox {
public:
    Picker(){
        auto list=new QListView;
        list->setFrameShape(QFrame::NoFrame);
        list->setSpacing(0);list->setMouseTracking(true);list->setUniformItemSizes(true);
        list->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
        list->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
        setView(list);setItemDelegate(new PickerRow(this));
        setMaxVisibleItems(8);setMinimumHeight(38);setMinimumContentsLength(6);
        setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
        setSizePolicy(QSizePolicy::Expanding,QSizePolicy::Fixed);
        setCursor(Qt::PointingHandCursor);
    }
    void showPopup() override {
        if(!count())return;
        auto pop=view()->window();
        if(pop!=window()){
            pop->setObjectName("pickerPopup");
            pop->setAttribute(Qt::WA_TranslucentBackground);
            auto colors=pop->palette();colors.setColor(QPalette::Window,QColor(card()));
            colors.setColor(QPalette::Base,QColor(card()));pop->setPalette(colors);
            if(pop->layout())pop->layout()->setContentsMargins(0,0,0,0);
            if(auto f=qobject_cast<QFrame*>(pop))f->setFrameShape(QFrame::NoFrame);
        }
        view()->setLayoutDirection(layoutDirection());
        view()->setMinimumWidth(qMin(500,qMax(130,view()->sizeHintForColumn(0)+22)));
        QComboBox::showPopup();
        update();
    }
    void hidePopup() override {QComboBox::hidePopup();update();}
protected:
    void paintEvent(QPaintEvent *)override{
        QPainter p(this);p.setRenderHint(QPainter::Antialiasing);
        const bool rtl=isRightToLeft(),open=view()->isVisible(),focus=(hasFocus()||open)&&isEnabled();
        const bool hover=underMouse()&&isEnabled();
        p.setPen(QPen(QColor(focus?teal():hover?muted():dark?"#42434e":"#d6d8df"),focus?1.5:1.0));
        p.setBrush(QColor(!isEnabled()?bg():dark?"#222329":"#ffffff"));
        p.drawRoundedRect(QRectF(rect()).adjusted(1,1,-1,-1),7,7);
        const bool empty=currentIndex()<0;
        pickerLabel(p,rect().adjusted(rtl?39:13,2,rtl?-13:-39,-2),empty?placeholderText():currentText(),
                    itemIcon(currentIndex()),QColor(!empty&&isEnabled()?ink():muted()),rtl);
        p.translate(rtl?19:width()-19,height()*.5);
        if(open)p.rotate(180);
        p.setBrush(Qt::NoBrush);
        p.setPen(QPen(QColor(focus||hover?teal():muted()),1.65,Qt::SolidLine,Qt::RoundCap,Qt::RoundJoin));
        QPainterPath path;path.moveTo(-4,-1.8);path.lineTo(0,2.2);path.lineTo(4,-1.8);p.drawPath(path);
    }
};
static QComboBox *combo(){return new Picker;}

// A checkbox with a larger hit area. Space, Tab and accessibility stay with Qt.
class Toggle final:public QCheckBox{
public:
    explicit Toggle(const S &name):QCheckBox(name){setCursor(Qt::PointingHandCursor);setMinimumHeight(30);}
    QSize sizeHint()const override{return {fontMetrics().horizontalAdvance(text())+56,qMax(30,fontMetrics().height()+10)};}
    bool hitButton(const QPoint &point)const override{return rect().contains(point);}
protected:
    void paintEvent(QPaintEvent*)override{
        QPainter p(this);p.setRenderHint(QPainter::Antialiasing);
        const bool rtl=isRightToLeft();
        QRectF r(rtl?width()-39:3,(height()-20)/2.,36,20);
        if(hasFocus()){
            p.setPen(QPen(QColor(teal()),1));p.drawRoundedRect(r.adjusted(-2,-2,2,2),12,12);
        }
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(isChecked()?(dark?"#6571da":"#5059b9"):dark?"#4f515e":"#989baa"));
        p.drawRoundedRect(r,10,10);
        p.setBrush(Qt::white);p.drawEllipse(QPointF(r.x()+((rtl!=isChecked())?26:10),r.center().y()),7,7);
        pickerLabel(p,rect().adjusted(rtl?1:48,0,rtl?-48:-1,0),text(),{},QColor(isEnabled()?ink():muted()),rtl);
    }
};
class Stepper final:public QSpinBox{
    QPushButton *minus=nullptr,*plus=nullptr;
    void positionButtons(){
        const int y=(height()-26)/2;
        minus->move(isRightToLeft()?width()-32:5,y);
        plus->move(isRightToLeft()?5:width()-32,y);
    }
public:
    Stepper(){
        setAlignment(Qt::AlignCenter);setButtonSymbols(NoButtons);
        setMinimumSize(152,38);
        setStyleSheet("QSpinBox{border:1px solid "+edge()+";background:"+bg()+
                      ";border-radius:10px;padding:0 33px;} QSpinBox:focus{border-color:"+teal()+
                      ";} QSpinBox QLineEdit{background:transparent;border:0;padding:0;} "
                      "QPushButton{padding:0;border:0;background:"+card()+";border-radius:7px;color:"+teal()+
                      ";font-size:19px;font-weight:600;} QPushButton:hover{background:"+wash()+";}");
        auto step=[this](int n){
            auto b=new QPushButton(n>0?"+":QString::fromUtf8("−"),this);
            b->setAutoRepeat(true);b->setAutoDefault(false);b->setFixedSize(27,26);
            b->setCursor(Qt::PointingHandCursor);b->setFocusPolicy(Qt::NoFocus);
            b->setAccessibleName(n>0?L("Increase","زيادة"):L("Decrease","تقليل"));
            connect(b,&QPushButton::clicked,this,[this,n]{if(!isReadOnly())stepBy(n);});
            return b;
        };
        minus=step(-1);plus=step(1);positionButtons();
    }
    void setReadOnly(bool value){QSpinBox::setReadOnly(value);minus->setVisible(!value);plus->setVisible(!value);}
    void resizeEvent(QResizeEvent *event) override{QSpinBox::resizeEvent(event);positionButtons();}
};
