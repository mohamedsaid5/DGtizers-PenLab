#pragma once
// Fixed geometry: new packets change pixels, never the layout of the canvas.
class LiveReadout final : public QWidget {
public:
    QStringList captions,values;
    QVector<double> trend;
    int indexes[4]={0,1,2,3};
    bool hold=false,big=false,mini=true,expand=true;
    void release(){hold=false;big=false;setFixedHeight(54);update();}
    void mousePressEvent(QMouseEvent*) override{hold=!hold;update();}
    void mouseDoubleClickEvent(QMouseEvent*)override{if(expand){big=!big;hold=false;setFixedHeight(big?120:54);update();}}
    void setSession(const Session &s){
        if(hold&&!values.isEmpty())return;
        captions=QStringList{L("Peak","أعلى ضغط"),L("Rate","المعدل"),L("Samples","العينات"),L("Gaps","الفجوات")};
        values=QStringList{s.peak<0?na():n(s.peak),s.rate()>0?n(s.rate())+" Hz":na(),n(s.samples),n(s.gaps)};
        trend=s.task==Curve?s.curveTrace:s.curve;
        if(s.probe.trial.id==inspection::Edge){
            captions[0]=L("Edges","الحواف");
            values[0]=n(s.probe.trial.value)+"/4";
        }else if(s.task==Coverage){
            captions[0]=L("Cells","الخانات");
            values[0]=n(s.gridHits().size())+"/"+n(s.gridCols()*s.gridRows());
        }else if(s.task==Tilt){
            captions[0]=L("Tilt","الميل");values[0]=s.tilt<0?na():n(s.tilt)+"°";
        }
        captions<<L("Minimum","الأدنى")<<L("Mean","المتوسط")<<L("Current","الحالي")<<L("Delta","التغيّر");
        const auto &m=s.probe.nib;
        values<<(m.count?n(m.lo):na())<<(m.count?n(m.avg()):na())<<(s.current<0?na():n(s.current))<<(s.hasChange?S::number(s.change):na());
        auto c=captions,v=values;captions.clear();values.clear();
        for(int k:indexes)if(k<8){captions<<c[k];values<<v[k];}
        setAccessibleName(captions.join(" / ")+"  "+values.join(" / "));
        update();
    }
    void paintEvent(QPaintEvent*)override{
        if(values.empty()&&!mini)return;
        QPainter p(this);p.setRenderHint(QPainter::Antialiasing);
        p.setPen(QColor(edge()));p.setBrush(QColor(bg()));
        p.drawRoundedRect(rect().adjusted(0,0,-1,-1),8,8);
        if(hold){p.setPen(QColor(alert()));p.drawRoundedRect(rect().adjusted(1,1,-2,-2),8,8);p.drawText(6,17,"Ⅱ");}
        int plot=big||values.isEmpty()?width():width()>480&&mini?width()/4:0,cell=(width()-plot)/qMax(1,values.size());
        for(int i=0;!big&&i<values.size();++i){
            int x=ar?width()-(i+1)*cell:i*cell;
            if(i){p.setPen(QColor(edge()));p.drawLine(ar?x+cell:x,12,ar?x+cell:x,height()-12);}
            QFont f=font();f.setPixelSize(12);p.setFont(f);p.setPen(QColor(muted()));
            p.drawText(QRect(x,3,cell,23),Qt::AlignCenter,captions[i]);
            f.setPixelSize(cell<86?14:16);f.setWeight(QFont::DemiBold);p.setFont(f);
            p.setPen(QColor(captions[i]==L("Gaps","الفجوات")&&values[i]!="0"?alert():i?ink():teal()));
            p.drawText(QRect(x,24,cell,25),Qt::AlignCenter,values[i]);
        }
        if(!plot||trend.size()<2)return;
        QRectF box(ar?13:width()-plot+13,10,plot-26,height()-20);
        QPainterPath line;
        for(int j=0;j<trend.size();++j){
            QPointF point(box.left()+box.width()*j/(trend.size()-1),box.bottom()-box.height()*qBound(0.,trend[j],1.));
            if(j)line.lineTo(point);else line.moveTo(point);
        }
        p.setBrush(Qt::NoBrush);p.setPen(QPen(QColor(teal()),1.8));p.drawPath(line);
        p.setBrush(QColor(teal()));p.drawEllipse(line.currentPosition(),2.3,2.3);
        line.lineTo(box.bottomRight());line.lineTo(box.bottomLeft());
        auto tint=QColor(teal());tint.setAlpha(38);p.fillPath(line,tint);
    }
};

static QLabel *summaryTile(QBoxLayout *line,int mark,S text,S color) {
    auto w=frame();line->addWidget(w,1);
    auto r=new QHBoxLayout(w);r->setContentsMargins(13,9,13,9);r->setSpacing(11);
    auto icon=new QLabel;icon->setPixmap(symbol(mark,color).pixmap(22,22));r->addWidget(icon);
    auto block=new QVBoxLayout;block->setSpacing(0);r->addLayout(block,1);
    auto cap=label(text,12,muted());fix(cap);cap->setToolTip(text);
    auto total=label("0",21,color,600);fix(total);
    total->setAlignment(Qt::AlignLeading|Qt::AlignVCenter|Qt::AlignAbsolute);
    if(ar)total->setAlignment(Qt::AlignRight|Qt::AlignAbsolute|Qt::AlignVCenter);
    block->addWidget(cap);block->addWidget(total);return total;
}

class HistoryRow final : public QStyledItemDelegate {
public:
    using QStyledItemDelegate::QStyledItemDelegate;
    QSize sizeHint(const QStyleOptionViewItem&,const QModelIndex&) const override{return {175,82};}
    void paint(QPainter *p,const QStyleOptionViewItem &o,const QModelIndex &index)const override{
        p->save();p->setRenderHint(QPainter::Antialiasing);
        auto r=o.rect.adjusted(1,2,-1,-2);
        const bool selected=o.state&QStyle::State_Selected;
        auto data=index.data(Qt::UserRole+1).toStringList();
        if(data.size()<5){p->restore();return;}
        const S tone=data[4]=="PASS"?successInk():data[4]=="FAIL"?(dark?"#ffaaa1":"#a53333"):data[4]=="REVIEW"?alert():muted();
        p->setPen(Qt::NoPen);p->setBrush(QColor(selected?wash():o.state&QStyle::State_MouseOver?bg():card()));
        p->drawRoundedRect(r,8,8);
        r.adjust(13,0,-13,0);
        auto text=[&](QRect area,S value,int size,S color,bool strong,bool right){
            auto font=o.font;font.setPixelSize(size);font.setWeight(strong?QFont::DemiBold:QFont::Normal);
            p->setFont(font);p->setPen(QColor(color));
            p->drawText(area,Qt::AlignAbsolute|Qt::AlignVCenter|(right?Qt::AlignRight:Qt::AlignLeft),p->fontMetrics().elidedText(value,Qt::ElideRight,area.width()));
        };
        text({r.x(),r.y()+4,r.width(),25},data[0],14,selected?teal():ink(),true,ar);
        text({r.x(),r.y()+28,r.width(),21},data[1],12,muted(),false,ar);
        int w=qMin(r.width()/2,108);
        text({ar?r.right()-w+1:r.x(),r.y()+49,w,23},data[2],12,tone,true,ar);
        text({ar?r.x():r.x()+w,r.y()+49,r.width()-w,23},data[3],12,muted(),false,!ar);
        p->restore();
    }
};

// Preferences preview only. Does not write to the active pen session.
class BrushPreview final:public QWidget{
public:
    QSpinBox *pen;
    QCheckBox *dots;
    QComboBox *density;
    BrushPreview(QSpinBox *size,QCheckBox *points,QComboBox *cells):pen(size),dots(points),density(cells){
        setFixedHeight(142);
        connect(pen,QOverload<int>::of(&QSpinBox::valueChanged),this,[this]{update();});
        connect(dots,&QCheckBox::toggled,this,[this]{update();});
        connect(density,QOverload<int>::of(&QComboBox::currentIndexChanged),this,[this]{update();});
    }
    void paintEvent(QPaintEvent*)override{
        QPainter p(this);p.setRenderHint(QPainter::Antialiasing);
        const int square=154,offset=ar?square+16:0;
        QRectF canvas(offset+1,1,width()-square-18,height()-2);
        p.setPen(QColor(edge()));p.setBrush(QColor(bg()));p.drawRoundedRect(canvas,9,9);
        if(dots->isChecked()){
            p.setPen(QPen(QColor(edge()),1.9,Qt::SolidLine,Qt::RoundCap));
            for(int y=14;y<height()-6;y+=14)
                for(int x=canvas.x()+12;x<canvas.right()-6;x+=14)p.drawPoint(x,y);
        }
        QPainterPath wave;
        auto x=canvas.left()+27,span=canvas.width()-54;
        wave.moveTo(x,82);wave.cubicTo(x+span*.18,-62,x+span*.36,202,x+span*.57,78);
        wave.cubicTo(x+span*.73,-15,x+span*.82,135,x+span,56);
        for(int i=1;i<=300;++i){
            const double t=i/300.;
            p.setPen(QPen(QColor(teal()),.7+(pen->value()-.7)*t,Qt::SolidLine,Qt::RoundCap));
            p.drawLine(wave.pointAtPercent((i-1)/300.),wave.pointAtPercent(t));
        }
        const int side=ar?0:width()-square;
        int factor=1<<qBound(0,density->currentIndex(),2);double pitch=18./factor;
        p.setPen(Qt::NoPen);
        for(int j=0;j<6*factor;++j)for(int i=0;i<8*factor;++i){
            p.setBrush(QColor(j==0||i==0||i==8*factor-1||j==6*factor-1?teal():wash()));
            p.drawRoundedRect(QRectF(side+5+i*pitch,4+j*pitch,pitch-1,pitch-1),1.2,1.2);
        }
        p.setPen(QColor(muted()));p.drawText(QRect(side,116,square,25),Qt::AlignCenter,n(8*factor)+" × "+n(6*factor));
    }
};

class PanelGrip final:public QWidget {
    int start=0;
public:
    std::function<void(int)> adjust;
    PanelGrip(){setFixedWidth(7);setCursor(Qt::SplitHCursor);}
    void mousePressEvent(QMouseEvent *e)override{start=e->globalX();}
    void mouseMoveEvent(QMouseEvent *e)override{
        if(!(e->buttons()&Qt::LeftButton))return;
        int change=e->globalX()-start;start=e->globalX();if(adjust)adjust(ar?change:-change);
    }
    void paintEvent(QPaintEvent*)override{
        QPainter p(this);p.setPen(Qt::NoPen);p.setBrush(QColor(underMouse()?teal():edge()));
        p.drawRoundedRect(1,height()/2-23,4,46,2,2);
    }
};
