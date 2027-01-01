// Reassembled v18 Qt test layout. The implementation in qt-original retains the original dimensions.
void fillTasks() {
    extra=!simpleMode&&(now().profile||pref.value("showAll",true).toBool());
    if(basicSwitch){basicSwitch->setChecked(!extra);allSwitch->setChecked(extra);}
    if(allTestsAction){QSignalBlocker b(allTestsAction);allTestsAction->setChecked(extra);}
    if(!simpleMode&&settingsAll&&!now().profile){QSignalBlocker b(settingsAll);settingsAll->setChecked(extra);}
    QSignalBlocker block(tasks);
    for (int i=0;i<Count;++i) {
        tasks->item(i)->setHidden(!showTask(i));
        tasks->item(i)->setToolTip(taskName(i)+"   •   "+taskHint(i));
    }
    if(now().probe.trial.id<0 && !extra && !basicTask(now().task)) now().changeTask(Pressure);
    if(now().probe.trial.id<0&&(simpleMode||now().profile)&&!showTask(now().task)){int first=visibleIndex(0,1);if(first>=0)now().changeTask(first);}
    tasks->setCurrentRow(now().task);
}
void testsPage() {
    using namespace penlab18::visuals;
    auto host=new QWidget;
    testBody=host;
    stack->addWidget(host);
    auto blank=[](int size=13, S color={},int weight=400){
        auto l=label("",size,color,weight);
        fix(l);return l;
    };
    auto clockText=counter=label("",13,muted());
    connection=label("",12,successInk(),600);
    deviceList=combo();
    deviceList->setIconSize(QSize(25,21));
    deviceList->setAccessibleName(L("Connected device","الجهاز المتصل"));
    auto scanButton=iconBtn(8,L("Rescan","إعادة البحث"),[this]{scan();});
    auto infoButton=btn("",[this]{go(4);});
    auto choose=btn("",[this]{
        pickModel();
    });
    tasks=new QListWidget;
    tasks->setUniformItemSizes(true);
    subtitle=blank(16,ink(),600);mode=label("",11,muted());mode->setLayoutDirection(Qt::LeftToRight);
    canvas=new Surface;
    canvas->dots=pref.value("dots",true).toBool();
    canvas->brush=pref.value("brush",6).toInt();
    tips=blank(12,muted());
    auto photo=btn("",[this]{selectTask(Photo);});
    auto clear=btn("",[this]{
        if(now().task!=Draw || !now().running)return;
        now().restartTask();
        canvas->invalidate();refreshMetrics();
    });
    again=btn("",[this]{
        if(now().task!=Coverage)selectTask(Coverage);
        if(!focusMode && devices.contains(active)) full(true);
    });
    metricsButton=btn("",[this]{
        detailsOpen=!detailsOpen;
        refreshMetrics();
    });
    auto result=btn("",[this]{if(simpleMode)openSummary();else resultPage();});
    auto fullButton=iconBtn(7,L("Full screen • F11","ملء الشاشة • F11"),[this]{full(true);});
    fullButton->setMinimumWidth(32);
    fullButton->setMaximumWidth(96);
    clear->setShortcut(QKeySequence("Ctrl+Delete"));
    taskTitle=blank(15,ink(),600);instruction=blank(12,muted());
    source=blank(12,muted());pressure=blank(31,ink(),700);
    delta=blank(12,teal(),600);
    graph=new SignalGraph;
    summary=blank(12,ink(),500);
    pressureNote=blank(12,muted());
    verdict=blank(12,teal(),600);
    stats=blank(12);stats->setTextFormat(Qt::RichText);
    thumb=blank(12);
    detailsArea=new QScrollArea;
    detailsArea->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    serial=new QLineEdit;
    serial->setMaxLength(128);
    serial->setClearButtonEnabled(true);
    serial->setLayoutDirection(Qt::LeftToRight);
    start=btn("",[this]{beginEnd();},"primary");
    saveBtn=btn("",[this]{if(save()&&simpleMode)simpleReadout(model());});
    auto themeButton=btn("",[this]{pref.setValue("followOS",false);pref.setValue("dark",!dark); rebuild();});
    auto langButton=btn("",[this]{pref.setValue("ar",!ar); rebuild();});
    const auto screen=windowHandle()?windowHandle()->screen():QGuiApplication::primaryScreen();
    const auto available=screen?screen->availableGeometry():QRect(0,0,1280,720);
    TestPageWidgets w{*clockText,*connection,*deviceList,*scanButton,*infoButton,*choose,*tasks,
                      *subtitle,*mode,*canvas,*tips,*photo,*clear,*again,*metricsButton,*result,*fullButton,
                      *taskTitle,*instruction,*source,*pressure,*delta,*graph,*summary,*pressureNote,*verdict,
                      *stats,*thumb,*detailsArea,*serial,*start,*saveBtn,*themeButton,*langButton};
    body=layoutTestPage(*host,w,{!ar,dark},pref,available);
    auto heading=body->itemAt(0)->layout()->itemAt(0)->widget();
    heading->setStyleSheet("font-size:22px;font-weight:600;color:"+ink());
    auto selector=body->itemAt(1)->widget();
    selector->setObjectName("selector");
    mode->setStyleSheet("font-size:11px;font-weight:500;color:"+muted()+";background:"+bg()+";border-radius:5px;padding:4px 7px;");
    selector->layout()->setContentsMargins(0,0,0,0);
    selector->layout()->itemAt(0)->widget()->hide();
    deviceList->setStyleSheet("font-size:14px;font-weight:500");
    deviceList->setMinimumHeight(38);
    for(auto b:{scanButton,infoButton,choose})b->setMinimumHeight(36);
    tasks->addItem(taskName(Dropouts));
    body->setSizeConstraint(QLayout::SetDefaultConstraint);
    for (auto b:{clear,again,metricsButton,result,fullButton}) b->setMinimumHeight(32);
    panelScroll=qobject_cast<QScrollArea*>(static_cast<QHBoxLayout*>(body->itemAt(2)->layout())->itemAt(2)->widget());
    // Keep access to the original modes without taking width away from the device selector.
    route=combo();
    route->setAccessibleName(L("Pen input","مصدر القلم"));
    route->addItems({L("Automatic","تلقائي"),L("Direct HID","HID مباشر"),"WinTab"});
    auto sideCol=qobject_cast<QVBoxLayout*>(serial->parentWidget()->layout());
    sideCol->insertWidget(sideCol->indexOf(serial),route);
    route->hide();
    detailsArea->setMinimumHeight(105);
    // When expanded the original stats area owns the scroll. Retain an explicit reset and serial warning.
    state=blank(12,muted());state->setWordWrap(true);
    state->setMinimumHeight(22);
    sideCol->insertWidget(sideCol->indexOf(serial),state);
    auto reset=btn(L("New test","فحص جديد"),[this]{if(resetSession())refresh();});
    reset->setObjectName("newTest");
    newTest=reset;
    auto footer=static_cast<QHBoxLayout*>(body->itemAt(3)->layout());
    footer->insertWidget(2,reset);
    clear->setToolTip(L("Clear strokes","مسح الرسم"));
    again->setToolTip(L("Full surface coverage • N for a second pass","تغطية السطح بالكامل • N لجولة ثانية"));
    metricsButton->setToolTip(L("Pressure details and input source","تفاصيل الضغط ومصدر القلم"));
    result->setToolTip(L("Test results and fault notes","نتائج الفحص وتسجيل الأعطال"));
    fullButton->setToolTip(L("Full screen • F11","ملء الشاشة • F11"));
    connect(deviceList,QOverload<int>::of(&QComboBox::activated),this,[this](int){
        selectDevice(deviceList->currentData().toString());
    });
    connect(route,QOverload<int>::of(&QComboBox::activated),this,[this](int i){
        if(wt){wintab.close();wt=false;}
        if(i==1 && !devices.value(active).direct){
            route->setCurrentIndex(0);i=0;
            info(this,L("Direct HID unavailable. Automatic input is selected.","القراءة المباشرة غير متاحة. تم اختيار الوضع التلقائي."));
        }
        now().direct=i==1;
        engine.select(active.toStdWString(),now().direct);
        refresh();
    });
    connect(serial,&QLineEdit::textEdited,this,[this](S x){
        now().serial=x.trimmed();
        if(!now().id.isEmpty())now().dirty=true;
    });
    connect(tasks,&QListWidget::currentRowChanged,this,[this](int i){
        if(i>=0 && i<Count && prepared)selectTask(i);
    });
    auto allAction=allTestsAction=new QAction(L("Show all tests","عرض كل الاختبارات"),tasks);
    allAction->setCheckable(true);
    allAction->setChecked(pref.value("showAll",true).toBool());
    tasks->setContextMenuPolicy(Qt::ActionsContextMenu);
    tasks->addAction(allAction);
    connect(allAction,&QAction::toggled,this,[this](bool checked){
        switchSet(checked);
    });
    auto repeat=new QAction(L("Repeat coverage • N","إعادة التغطية • N"),tasks);
    tasks->addAction(repeat);
    connect(repeat,&QAction::triggered,this,[this]{
        if(!now().running) return;
        redoStep();
    });
    initGuide(clear,result,fullButton);
    initCoach(sideCol);
    initSketch();
    trialTools();
    profilePicker=combo();profilePicker->addItems(profileNames());profilePicker->addItem(L("Advanced tests","اختبارات متقدمة"));profilePicker->setAccessibleName(L("Test profiles","أنظمة الفحص"));
    profilePicker->setMinimumWidth(1);profilePicker->setSizePolicy(QSizePolicy::Ignored,QSizePolicy::Fixed);
    static_cast<QVBoxLayout*>(rail->layout())->insertWidget(0,profilePicker);
    connect(profilePicker,QOverload<int>::of(&QComboBox::activated),profilePicker,[this](int index){chooseProfile(index);});
    meter=new LiveReadout;meter->setFixedHeight(54);meter->hide();
    meter->mini=pref.value("miniTrace",true).toBool();
    meter->expand=pref.value("expandTrace",true).toBool();
    for(int i=0;i<4;i++)meter->indexes[i]=qBound(0,pref.value("indicator"+n(i),i).toInt(),8);
    meter->setCursor(Qt::PointingHandCursor);
    meter->setToolTip(L("Click to hold the readings. Double click to expand the trace.","اضغط لتثبيت القراءات أو مرتين لتكبير المنحنى."));
    drawingCol->insertWidget(drawingCol->indexOf(canvas)+1,meter);
    ui::adorn(themeButton,dark?ui::Sun:ui::Moon);
    ui::adorn(infoButton,ui::Info);
    choose->setObjectName("quickModel");
    choose->setText(L("Change model","تغيير الموديل"));
    choose->setToolTip(L("Select the code printed on the tablet","اختار الكود المكتوب على الجهاز"));
    ui::adorn(choose,ui::Select);
    ui::adorn(langButton,ui::Language);
    themeButton->setToolTip(themeButton->text());
    themeButton->setAccessibleName(themeButton->text());
    themeButton->setText("");themeButton->setFixedWidth(39);themeButton->setStyleSheet("padding:0;");
    simpleWidgets(qobject_cast<QLabel*>(heading),choose,infoButton);
    if(!simpleMode){
        stageHint=label("",14,ink(),500);fix(stageHint);stageHint->setWordWrap(true);
        stageHint->setStyleSheet("font-size:14px;padding:5px 9px;background:"+wash()+";color:"+ink()+";border-radius:7px;");
        drawingCol->insertWidget(drawingCol->indexOf(canvas),stageHint);
    }else stageHint=nullptr;
    routeWidgets();
    drawer=btn(L("Tests","الاختبارات"),[this]{expandDraw=!expandDraw;redrawTools();fitPanels();});
    drawer->setVisible(!simpleMode);drawer->setCheckable(true);drawer->setChecked(true);
    static_cast<QHBoxLayout*>(selector->layout())->insertWidget(1,drawer);
    drawer->setMinimumWidth(1);
    if(!sessions.contains(active))now().task=tasks->currentRow();
    fillTasks();
}
void fitReadout(int task) {
    // Reserve the widest delta and fraction for a task, independently of the
    // current value. A 5-digit peak must not move the rows below it.
    const bool narrow=panelScroll->width()<240;
    const int px=task==Photo?19:(narrow&&task==Coverage?23:32);
    if(pressure->property("readoutPx").toInt()!=px){
        pressure->setProperty("readoutPx",px);
        pressure->setStyleSheet("font-size:"+n(px)+"px;font-weight:700;color:"+ink()+";background:transparent");
    }
    delta->setMinimumHeight(narrow?2*delta->fontMetrics().lineSpacing()+2:0);
}
void fitPanels() {
    if(!tasks||!panelScroll||!prepared||focusMode||!rail)return;
    // Match the original widths whenever space allows, keep the canvas usable on smaller monitors.
    int usable=width()-side->width();
    usbShortcut->setVisible(!simpleMode&&usable>=785);
    guideStatus();
    int panelW=usable>=1050?194:usable>=940?175:usable>=800?158:146;
    rail->setFixedWidth(panelW);
    auto rows=extra?Count:6;
    railFoot->setVisible(now().probe.trial.id<0&&!extra&&height()>=674);
    int h=qBound(29,(height()-225)/rows,extra?38:43);
    if(tasks->item(0)->sizeHint().height()!=h)
        for(int i=0;i<Count;++i) tasks->item(i)->setSizeHint({110,h});
    int mid=usable-(simpleMode||rail->isHidden()?0:panelW)-(usable>=940?265:usable>=800?226:198)-85;
    bool compact=mid<465;
    for (int i=0;i<4;i++) {
        auto b=gridTools[i];
        if(i!=2)b->setText(compact?"":b->property("caption").toString());
    }
    metricsButton->setText(compact?S():detailsOpen?L("Back","رجوع"):L("Metrics","القياسات"));
    guideWidget->setFixedHeight(mid<370?70:mid<500?60:52);
    const int pad=width()<1110?10:15;
    body->setContentsMargins(pad,14,pad,12);
    body->setSpacing(height()<680?7:12);
    if(grip)grip->setVisible(!simpleMode&&usable>=980);
    panelScroll->setFixedWidth(simpleMode?qBound(202,usable/4,285):usable>=980?qBound(215,pref.value("panelWidth",265).toInt(),360):usable>=940?265:usable>=800?226:198);
    redrawTools();
    fitReadout(now().task);
}
void resizeEvent(QResizeEvent *e) override {
    QWidget::resizeEvent(e);fitPanels();
}
