// The home dashboard and the symptom wizard share the existing device session.
QLabel *stageHint=nullptr;
QLabel *homeName=nullptr,*homeHint=nullptr,*homeArt=nullptr,*homeState=nullptr;
QPushButton *homeChange=nullptr,*homePens=nullptr;
QLabel *homeCheck=nullptr;
QVector<QPushButton*> homeActions;
QWidget *routeStrip=nullptr;
QLabel *routeNote=nullptr;
QPushButton *routeCancel=nullptr,*routeForward=nullptr,*drawer=nullptr;
QProgressBar *routeBar=nullptr;
struct GuidedRoute {
    S device,session;
    int symptom=-1,step=0;
    QVector<int> tasks;
} plan;
bool keepRoute=false;
S symptomName(int i)const{
    return QStringList{L("Lines break while drawing","القلم بيقطّع وأنا برسم"),L("Pressure feels wrong","الضغط مش مظبوط"),
        L("Ink appears before contact","القلم بيرسم قبل ما يلمس السطح"),L("Buttons do not respond","الأزرار مش شغّالة"),
        L("Tablet disconnects","الجهاز بيفصل ويرجع"),L("Cursor misses the tip","المؤشر بعيد عن السن"),
        L("Part of the surface is dead","جزء من السطح مش بيستجيب")}.value(i);
}
QVector<int> symptomSteps(int i){
    // Values starting at 100 are independent guided exercises.
    static const QVector<QVector<int>> paths{
        {Dropouts,100+inspection::Slow,100+inspection::Fast},
        {Pressure,100+inspection::Activation,100+inspection::Ramp,Curve},
        {100+inspection::Hover,100+inspection::Ghost,100+inspection::Release},
        {PenKeys,Controls,100+inspection::Bounce},{-1},{Parallax,100+inspection::Edge},
        {Coverage,100+inspection::Edge,Diagonal}};
    QVector<int> result;auto m=model();
    for(int k:paths.value(i)){
        if(k==-1){result<<k;continue;}
        if(!devices.contains(active))continue;
        if(k==Parallax&&!m.screen())continue;
        if(i==5&&!m.screen())continue;
        if(k>=100?exerciseAvailable(k-100,m):Session::applicable(k,m))result<<k;
    }
    return result;
}
S routeTitle(int k)const{
    return k<0?L("USB check","فحص USB"):k>=100?inspection::name(k-100):taskName(k);
}
bool routeLive(){
    if(plan.symptom<0)return false;
    auto &a=now();
    return plan.device==active&&devices.contains(active)&&plan.session==a.id&&
        plan.tasks.value(plan.step,-2)==(a.probe.trial.id>=0?100+a.probe.trial.id:a.task);
}
void refreshRoute(){
    if(!routeStrip)return;
    bool on=routeLive();
    routeStrip->setVisible(on);
    if(!on)return;
    const int pos=plan.step+1,num=plan.tasks.size();
    const auto &a=now();const bool done=a.probe.trial.id>=0?a.probe.trial.complete():a.complete(a.task,model())||a.manualDone(a.task,model());
    const S step=n(pos)+L(" of "," من ")+n(num);
    routeNote->setText(symptomName(plan.symptom)+"  ·  "+step);
    routeBar->setRange(0,num);routeBar->setValue(plan.step+int(done));
    routeForward->setText(pos==num?L("Review","النتيجة"):done?L("Next","التالي"):L("Skip","تخطّي"));
    routeForward->setEnabled(a.running);
    next->hide();trialNext->hide();
    if(auto b=trialRow->findChild<QPushButton*>("exerciseOverview"))b->hide();
}
void cancelRoute(){
    plan={};if(routeStrip)routeStrip->hide();
    if(trialRow)if(auto b=trialRow->findChild<QPushButton*>("exerciseOverview"))b->show();
}
void runPlanStep(){
    if(active!=plan.device||!devices.contains(active)||plan.tasks.isEmpty()){cancelRoute();return;}
    int k=plan.tasks.at(plan.step);
    keepRoute=true;
    if(k>=100)launchExercise(k-100);
    else launch(k);
    keepRoute=false;
    plan.session=now().id;
    if(!routeLive()){cancelRoute();return;}
    refreshMetrics();
}
void nextSymptomStep(){
    if(!routeLive()||!now().running)return;
    if(focusMode)full(false);
    if(plan.step+1<plan.tasks.size()){++plan.step;runPlanStep();return;}
    now().probe.finish();cancelRoute();resultPage();
}
void startSymptom(int i){
    auto steps=symptomSteps(i);
    if(steps.isEmpty())return;
    cancelRoute();
    if(i==4){go(6);if(!usb.running()&&!usb.watch.running)usbPage->pickMode(false);return;}
    if(simpleMode){pref.setValue("experience",1);rebuild();}
    if(now().service["complaint"].toString().trimmed().isEmpty())now().service["complaint"]=symptomName(i);
    plan={active,now().id,i,0,steps};
    runPlanStep();
}
void symptoms(){
    QDialog d(this);d.setObjectName("symptomWizard");d.setStyleSheet(theme());
    d.setWindowTitle(L("Guided diagnosis","تشخيص حسب المشكلة"));d.resize(qMin(930,width()-45),qMin(570,height()-40));
    auto v=col(&d,20);auto line=row(v);line->addWidget(label(L("What went wrong?","إيه المشكلة اللي لاحظتها؟"),21,ink(),600),1);
    line->addWidget(btn(L("Close","إغلاق"),[&]{d.reject();}));
    auto device=label("",14,teal(),600);fix(device);v->addWidget(device);
    auto body=row(v);v->setStretchFactor(body,1);auto issues=new QListWidget;body->addWidget(issues,1);
    auto summaryCard=frame();body->addWidget(summaryCard,1);auto info=col(summaryCard,16);
    info->addWidget(label(L("Suggested checks","خطوات الفحص المقترحة"),16,ink(),600));
    auto sequence=label("",15,ink());fix(sequence);sequence->setWordWrap(true);info->addWidget(sequence,1);
    auto help=label("",13,muted());fix(help);help->setWordWrap(true);info->addWidget(help);
    auto start=btn("",[&]{d.accept();},"primary");start->setObjectName("startDiagnosis");info->addWidget(start);
    for(int i=0;i<7;++i){
        auto entry=new QListWidgetItem(symptomName(i),issues);entry->setSizeHint({180,44});
        entry->setIcon(ui::icon(QVector<int>{Dropouts,Pressure,PenKeys,Controls,ui::Refresh,Parallax,Coverage}[i],teal()));
    }
    auto update=[&]{
        int i=issues->currentRow();auto steps=symptomSteps(i);QStringList lines;
        device->setText(devices.contains(active)?deviceList->currentText():L("Connect a tablet to begin","وصّل تابلت لبدء الفحص"));
        for(int k:steps)lines<<n(lines.size()+1)+"   "+routeTitle(k);
        sequence->setText(lines.isEmpty()?L("No applicable test for this selection.","مفيش اختبار مناسب للجهاز المختار."):lines.join("\n\n"));
        start->setEnabled(!steps.isEmpty());
        start->setText(i==4?L("Open USB check","افتح فحص USB"):L("Start checks","ابدأ الفحص"));
        help->setText(steps.isEmpty()?L("Choose a compatible tablet in Test. Cursor alignment needs a pen display.","اختار الجهاز من الفحص. اختبار المؤشر محتاج تابلت بشاشة."):
          i==4?L("Keep the cable connected and follow the animation.","سيب الكابل متوصل واتبع الرسم."):
          simpleMode?L("This opens Advanced mode. You can switch back after the checks.","هنفتح الوضع المتقدم عشان الاختبارات دي. تقدر ترجع للمبسّط بعدها."):
          L("Follow the guide. Skipped steps stay incomplete.","اتبع التعليمات. تخطّي أي خطوة بيسيبها غير مكتملة."));
    };
    connect(issues,&QListWidget::currentRowChanged,&d,[&]{update();});issues->setCurrentRow(0);
    connect(deviceList,QOverload<int>::of(&QComboBox::currentIndexChanged),&d,[&]{update();});
    if(d.exec()==QDialog::Accepted)startSymptom(issues->currentRow());
}
void routeWidgets(){
    routeStrip=frame();auto h=new QHBoxLayout(routeStrip);h->setContentsMargins(12,4,9,4);
    routeNote=label("",14,ink(),600);fix(routeNote);h->addWidget(routeNote,1);
    routeBar=new QProgressBar;routeBar->setFixedSize(84,7);routeBar->setTextVisible(false);
    routeBar->setStyleSheet("QProgressBar{background:"+edge()+";border:0;border-radius:3px;}QProgressBar::chunk{background:"+successInk()+";border-radius:3px;}");
    h->addWidget(routeBar);
    h->addWidget(routeCancel=btn(L("End guide","إنهاء الدليل"),[this]{cancelRoute();refresh();}));
    h->addWidget(routeForward=btn("",[this]{nextSymptomStep();},"primary"));
    body->insertWidget(2,routeStrip);routeStrip->hide();
}
void updateHome(){
    if(!loaded[8]||!homeName)return;
    const auto m=model();bool live=devices.contains(active);
    homeState->setText(live?L("●   Connected tablet","●   الجهاز المتصل"):L("PENLAB    /    2.1   BETA","PENLAB    /    2.1   BETA"));
    homeName->setText(live?(m.name.isEmpty()?deviceList->currentText():m.name):L("What would you like to do?","تحب تبدأ بإيه؟"));
    homeHint->setText(live?L("Start a check or follow a guide for a specific symptom.","ابدأ الفحص أو اختار المشكلة عشان نحدد الخطوات المناسبة."):
        L("Connect a tablet to test it, or explore pens and devices offline.","وصّل تابلت للفحص، أو ابحث عن قلم وجهاز حتى من غير توصيل."));
    homeChange->setVisible(live);homePens->setVisible(live&&m.id>=0);
    if(live){
        auto names=pensFor(connectedEntry());
        homeState->setText(now().ambig?L("●   Check the model","●   راجع الموديل"):now().manual?L("●   Connected · manual selection","●   متصل · اختيار يدوي"):L("●   Connected tablet","●   الجهاز المتصل"));
        homeHint->setText(now().ambig||m.id<0?L("Select the exact code on the back before testing.","اختار الكود المكتوب على ضهر التابلت قبل الفحص."):
            names.isEmpty()?L("No pen confirmed for this model","مفيش قلم مؤكّد للموديل ده"):L("Compatible pens   ·   ","الأقلام المتوافقة   ·   ")+names);
    }
    homeCheck->setText(live&&now().running?L("Return to test","استكمل الفحص"):L("Test device","فحص الجهاز"));
    const S file=live?m.photo:S();
    if(homeArt->property("photo").toString()!=file||homeArt->pixmap(Qt::ReturnByValue).isNull()){
        auto pic=file.isEmpty()?QPixmap():artwork(file,580,false,{430,245});
        homeArt->setPixmap(pic.isNull()?ui::icon(PenKeys,"#76e5ce").pixmap(82,82):pic.scaled(188,106,Qt::KeepAspectRatio,Qt::SmoothTransformation));
        homeArt->setProperty("photo",file);
    }
}
void homePage(){
    auto w=new QWidget;stack->addWidget(w);auto box=col(w,4);box->setSpacing(14);
    auto hero=new QFrame;hero->setObjectName("hero");hero->setStyleSheet("QFrame#hero{background:qlineargradient(x1:0,y1:0,x2:1,y2:0,stop:0 #182940,stop:1 #1f3d51);border-radius:18px;}");
    auto line=new QHBoxLayout(hero);line->setContentsMargins(24,16,24,16);
    auto copy=new QVBoxLayout;line->addLayout(copy,1);
    homeState=label("",13,"#75e1c4",600);copy->addWidget(homeState);
    homeName=label("",24,"#ffffff",700);fix(homeName);homeName->setWordWrap(true);copy->addWidget(homeName);
    homeHint=label("",14,"#d8e6ef");fix(homeHint);homeHint->setWordWrap(true);copy->addWidget(homeHint);
    auto tools=row(copy);
    homeChange=btn(L("Change model","تغيير الموديل"),[this]{pickModel();});
    homePens=btn(L("Device & pens","الجهاز والأقلام"),[this]{go(2);});
    for(auto b:{homeChange,homePens}){
        b->setStyleSheet("QPushButton{background:#2b4b61;color:#f4f8ff;border:1px solid #44667d;padding:4px 12px;border-radius:8px;} QPushButton:hover{background:#416486;}");
        b->setMinimumHeight(32);tools->addWidget(b);
    }
    tools->addStretch();
    homeArt=label("");homeArt->setFixedSize(195,108);homeArt->setAlignment(Qt::AlignCenter);line->addWidget(homeArt);
    box->addWidget(hero);
    S titles[]={L("Test device","فحص الجهاز"),L("Find a pen","البحث عن قلم"),L("Catalog","الكتالوج"),L("USB check","فحص USB"),L("Display test","اختبار الشاشة"),L("Service history","سجل الصيانة")};
    S hints[]={L("Pressure, drawing and keys","الضغط والرسم والأزرار"),L("Identify a pen by its features","حدّد القلم من شكله"),L("Devices, pens and comparisons","الأجهزة والأقلام والمقارنات"),L("Cable, port and dropouts","الكابل والمنفذ والتقطيع"),L("Colors and dead pixels","الألوان والبكسلات التالفة"),L("Reports and previous results","التقارير ونتائج الفحص")};
    const int icons[]={ui::Chart,PenKeys,ui::Grid,ui::Refresh,Photo,ui::Report};
    auto grid=new QGridLayout;grid->setSpacing(12);box->addLayout(grid,1);homeActions.clear();
    for(int i=0;i<6;++i){
        const S tint=QVector<S>{teal(),successInk(),teal(),alert(),successInk(),teal()}[i];
        auto b=btn("",[this,i]{
            if(i==1){go(2);starredOnly=false;pinnedPen=-1;trail.clear();browse({2,-1,-1,{}});search->setFocus();return;}
            if(i==2){go(2);return;}
            go(QVector<int>{0,2,2,6,1,3}[i]);
        });
        homeActions<<b;b->setObjectName("homeAction"+n(i));b->setAccessibleName(titles[i]);b->setMinimumHeight(100);
        b->setSizePolicy(QSizePolicy::Expanding,QSizePolicy::Expanding);
        b->setStyleSheet("QPushButton{background:"+card()+";border:1px solid "+edge()+";border-radius:15px;}QPushButton:hover,QPushButton:focus{border:1px solid "+tint+";background:"+wash()+";}");
        auto tile=col(b,16);tile->setSpacing(4);auto header=row(tile);
        auto icon=label("");icon->setPixmap(ui::icon(icons[i],tint).pixmap(39,39));header->addWidget(icon);header->addStretch();
        auto arrow=label("");arrow->setPixmap(ui::icon(ar?ui::Previous:ui::Next,muted()).pixmap(18,18));header->addWidget(arrow);
        tile->addStretch();auto name=label(titles[i],19,ink(),600);fix(name);tile->addWidget(name);
        if(i==0)homeCheck=name;
        auto hint=label(hints[i],14,muted());fix(hint);hint->setWordWrap(true);tile->addWidget(hint);
        for(auto text:b->findChildren<QLabel*>())text->setAttribute(Qt::WA_TransparentForMouseEvents);
        grid->addWidget(b,i/3,i%3);
    }
    auto tail=frame();auto h=new QHBoxLayout(tail);h->setContentsMargins(16,9,12,9);
    auto intro=label(L("Not sure which test to run?","مش عارف تختار أنهي اختبار؟"),15,ink(),600);fix(intro);h->addWidget(intro,1);
    auto guide=btn(L("Choose a symptom","اختار المشكلة"),[this]{symptoms();},"primary");guide->setObjectName("primary");h->addWidget(guide);
    box->addWidget(tail);
}
