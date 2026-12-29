#pragma once
// The drawings display the requested movement, never a measured value.
// Hiding a drawing or paging through instructions cannot change the timer.
class ConnectionSketch final:public QWidget {
    QTimer animation;
    int tick=0;
public:
    enum Scene { Still,TabletEnd,ComputerEnd,Recovery,Pick,Time,Mark,Review };
    Scene scene=Still;
    ConnectionSketch(){
        setSizePolicy(QSizePolicy::Expanding,QSizePolicy::Preferred);
        setMinimumHeight(84);setMaximumHeight(138);
        animation.setInterval(55);
        connect(&animation,&QTimer::timeout,this,[this]{tick=(tick+1)%96;update();});
    }
    void change(Scene next){if(next!=scene){scene=next;tick=0;update();}}
    void showEvent(QShowEvent*)override{animation.start();}
    void hideEvent(QHideEvent*)override{animation.stop();}
    void paintEvent(QPaintEvent*)override{
        QPainter p(this);p.setRenderHint(QPainter::Antialiasing);
        p.setPen(Qt::NoPen);p.setBrush(QColor(bg()));p.drawRoundedRect(rect(),9,9);
        double z=qMin(width()/365.,height()/100.);
        p.translate(width()*.5,height()*.5);p.scale(z,z);
        const QColor accent(teal()),green(successInk()),hot(alert()),text(ink()),paper(card());
        auto pen=[&](QColor color,double w=1.8){p.setPen(QPen(color,w,Qt::SolidLine,Qt::RoundCap,Qt::RoundJoin));};
        auto box=[&](QRectF r,QColor color){pen(color);p.setBrush(paper);p.drawRoundedRect(r,5,5);};
        auto dot=[&](QPointF pos,double rad,QColor col){p.setPen(Qt::NoPen);p.setBrush(col);p.drawEllipse(pos,rad,rad);};
        auto words=[&](double x,S title,QColor c){pen(c);QFont f=font();f.setPixelSize(12);f.setWeight(QFont::DemiBold);p.setFont(f);
            p.drawText(QRectF(x-76,25,152,23),Qt::AlignCenter,title);};
        const double w=std::sin(tick*6.2831853/48.);
        box({-145,-31,79,47},scene==TabletEnd?hot:accent);
        pen(accent);p.drawLine(-131,-30,-131,15);
        for(int i=0;i<4;i++)dot({-138.,-20.+i*8},1.7,accent);
        box({61,-34,85,45},scene==ComputerEnd?hot:accent);
        pen(accent);p.drawLine(103,11,103,18);p.drawLine(86,18,120,18);
        const auto tail=QPointF(-101+17*std::cos(tick*.265),-6+10*std::sin(tick*.265));
        pen(green);p.setBrush(Qt::NoBrush);p.drawEllipse(QPointF(-101,-6),17,10);
        pen(text,3.6);p.drawLine(tail,tail+QPointF(17,-25));dot(tail,2.6,green);
        if(scene<=Recovery){
            const double a=scene==TabletEnd?w*17:0,b=scene==ComputerEnd?w*17:0;
            QPainterPath cable; cable.moveTo(-56,-6);cable.cubicTo(-34,-6+a*2,29,-6+b*2,51,-6);
            p.setBrush(Qt::NoBrush);pen(accent,3);p.drawPath(cable);
            for(int j:{-1,1}){pen(text);p.setBrush(paper);p.drawRect(QRectF(j==-1?-66:51,-10,10,8));}
            dot(cable.pointAtPercent((tick%48)/48.),3.3,green);
            if(scene==TabletEnd||scene==ComputerEnd){
                const double x=scene==TabletEnd?-38:33;
                for(int dir:{-1,1}){
                    pen(hot,2);QPointF t(x,-6+dir*23);
                    p.drawLine(QPointF(x,-6+dir*16),t);
                    for(int dx:{-4,4})p.drawLine(t,t+QPointF(dx,-dir*4));
                }
            }
            pen(accent);p.setBrush(Qt::NoBrush);p.drawEllipse(QPointF(103,-11),14,14);
            p.drawLine(QPointF(103,-11),QPointF(103+10*std::sin(.06545*tick),-11-10*std::cos(.06545*tick)));
            words(-106,L("Tablet","التابلت"),scene==TabletEnd?hot:accent);
            words(103,L("Computer","الكمبيوتر"),scene==ComputerEnd?hot:accent);
        }else{
            pen(accent);p.drawLine(-65,-7,-44,-7);p.drawLine(40,-7,60,-7);
            dot({-45,-7},3,green);dot({40,-7},3,green);
            box({-36,-30,70,47},accent);
            if(scene==Pick){
                for(int i=0;i<3;i++){pen(i==tick/32?green:QColor(muted()),i==tick/32?3:1.5);
                    p.drawLine(-13,-19+12*i,24,-19+12*i);dot({-24.,-19.+12*i},3,i==tick/32?green:QColor(muted()));}
            }else if(scene==Time){
                pen(accent);p.drawEllipse(QPointF(-1,-7),17,17);p.drawLine(-1,-7,-10,-10);
                p.drawLine(QPointF(-1,-7),QPointF(-1+13*std::sin(.06545*tick),-7-13*std::cos(.06545*tick)));
            }else if(scene==Mark){
                dot({-1,-7},11+2*w,hot);pen(paper,2.5);p.drawLine(-1,-12,-1,-5);dot({-1,-1},1.6,paper);
            }else{
                pen(accent);p.drawLine(-24,-7,22,-7);for(int j=0;j<3;j++)dot({-19.+19*j,-7},3.5,j==1?hot:green);
            }
            pen(scene==Mark?hot:green,2);
            for(int i=0;i<55;i++)p.drawPoint(QPointF(76+i,-11+7*std::sin((i+tick)*.13)));
            words(-103,L("USB data","بيانات USB"),accent);
            words(103,L("Display","الشاشة"),accent);
        }
    }
};
inline void styleConnectionGuide(QPushButton *button,bool on){
    const S caption=L("How to test","طريقة الفحص")+L(on?" · On":" · Off",on?" · شغّال":" · متوقف");
    if(caption==button->text())return;
    QSignalBlocker b(button);button->setChecked(on);button->setText(caption);button->setAccessibleName(caption);
    auto color=on?successInk():muted();
    button->setStyleSheet("QPushButton{font-size:12px;font-weight:600;padding:0 7px;border:1px solid "+color+
                          ";border-radius:7px;color:"+color+";background:"+(on?wash():card())+"}");
    button->setToolTip(L("Toggle illustrated help without stopping this check.","إظهار أو إخفاء الرسومات من غير إيقاف الفحص."));
}
inline S usbPickerCaption(const Device &device,int index,bool simple){
    S name=str(device.name).trimmed();
    // Leave unknown devices distinguishable even in the short list.
    auto id=str(device.vidpid);
    const bool generic=name.isEmpty()||name.compare("USB",Qt::CaseInsensitive)==0;
    if(name.isEmpty())name="USB";
    if(!id.isEmpty()&&(!simple||generic))name+="  ·  "+id;
    return QChar(0x2066)+n(index)+"   "+name+QChar(0x2069);
}
// Consider only likely tablets for automatic selection. Removable storage and
// other unrelated USB devices must never become the new target on their own.
inline S nextUsbDevice(const QMap<S,Device> &list,const S &active,const S &old){
    if(!active.isEmpty()&&list.value(active).usb)return active;
    if(!old.isEmpty()&&list.value(old).usb)return old;
    S single;
    for(auto i=list.cbegin();i!=list.cend();++i){
        if(!i->usb||!(i->candidate||i->pen))continue;
        if(!single.isEmpty())return {};
        single=i.key();
    }
    return single;
}
