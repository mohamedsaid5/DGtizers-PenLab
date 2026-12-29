QWidget *sketchTools=nullptr;
PanelGrip *grip=nullptr;
bool expandDraw=false;
QLabel *zoomValue=nullptr;
void redrawTools(){
    if(!sketchTools||!rail||!canvas)return;
    if(simpleMode){sketchTools->hide();rail->hide();canvas->zoom=1.;return;}
    bool drawing=now().task==Draw&&now().running;
    sketchTools->setVisible(drawing&&pref.value("drawToolbar",true).toBool()&&height()>=660);
    rail->setVisible(!drawing||!expandDraw||sketchTools->isHidden());
    if(!drawing)canvas->zoom=1.;
    zoomValue->setText(n(qRound(canvas->zoom*100))+"%");
}
void undoDraw(bool redo){
    auto &a=now();if(a.task!=Draw||!a.running)return;
    auto &from=redo?a.undone:a.strokes;auto &to=redo?a.strokes:a.undone;
    if(from.empty())return;
    int i=from.size()-1;
    while(i>0&&!from[i].start)--i;
    a.endPenStroke();to+=from.mid(i);from.resize(i);++a.strokeRevision;
    a.dirty=true;canvas->invalidate();canvas->update();
}
void initSketch(){
    auto layout=static_cast<QHBoxLayout*>(body->itemAt(2)->layout());
    grip=new PanelGrip;layout->insertWidget(layout->indexOf(panelScroll),grip);
    grip->adjust=[this](int amount){
        int width=qBound(215,panelScroll->width()+amount,360);
        pref.setValue("panelWidth",width);fitPanels();
    };
    grip->setToolTip(L("Drag to resize the readings panel","اسحب لتغيير عرض القياسات"));
    sketchTools=new QWidget;auto r=new QHBoxLayout(sketchTools);r->setContentsMargins(0,0,0,0);r->setSpacing(4);
    drawingCol->insertWidget(1,sketchTools);
    auto compact=[&](S caption,S desc,std::function<void()> f){
        auto b=btn(caption,f);b->setToolTip(desc);b->setAccessibleName(desc);b->setFixedSize(35,30);b->setStyleSheet("font-size:16px;padding:0;");r->addWidget(b);return b;
    };
    compact("",L("Show or hide tests","إظهار وإخفاء الاختبارات"),[this]{expandDraw=!expandDraw;redrawTools();})->setIcon(symbol(3,teal()));
    compact("↶",L("Undo stroke","تراجع عن الخط"),[this]{undoDraw(false);});
    compact("↷",L("Redo stroke","إعادة الخط"),[this]{undoDraw(true);});
    r->addStretch();
    auto change=[this](double by){
        now().endPenStroke();canvas->zoom=qBound(1.,canvas->zoom+by,3.);redrawTools();canvas->update();
    };
    compact("−",L("Zoom out","تصغير"),[change]{change(-.25);});
    zoomValue=label("100%",12,muted(),500);zoomValue->setFixedWidth(45);zoomValue->setAlignment(Qt::AlignCenter);r->addWidget(zoomValue);
    compact("+",L("Zoom in","تكبير"),[change]{change(.25);});
    r->addStretch();
    auto exportPng=btn("PNG",[this]{
        if(now().strokes.empty())return;
        auto image=canvas->drawingImage();
        auto file=QFileDialog::getSaveFileName(this,"","PenLab.png","PNG (*.png)");
        if(!file.isEmpty()&&!image.save(file,"PNG"))info(this,L("Could not save drawing","تعذّر حفظ الرسمة"));
    });
    exportPng->setToolTip(L("Save the full drawing","حفظ الرسمة بالكامل"));r->addWidget(exportPng);
    expandDraw=pref.value("autoExpand",false).toBool();
    sketchTools->hide();
    canvas->paper=pref.value("paper",0).toInt();
    canvas->penColor=pref.value("penColor",0).toInt();
    canvas->eraserSize=pref.value("eraserSize",30).toInt();
    canvas->pointerRing=pref.value("pointerRing",true).toBool();
}
