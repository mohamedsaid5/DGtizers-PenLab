// The test selector remains vertical. Hidden or inapplicable checks stay available in All.
Ui::TestGuide guidance;
QWidget *guideWidget=nullptr,*confirmation=nullptr,*rail=nullptr;
QVBoxLayout *drawingCol=nullptr;
QPushButton *confirmChoice=nullptr,*disputeChoice=nullptr,*basicSwitch=nullptr,*allSwitch=nullptr;
QPushButton *gridTools[5]={};
QCheckBox *settingsAll=nullptr;
QAction *allTestsAction=nullptr;
QLabel *counter=nullptr,*railTitle=nullptr,*railInfo=nullptr;
QWidget *railFoot=nullptr;
QProgressBar *railBar=nullptr;
int visibleIndex(int first,int direction) {
    auto m=model();
    for (int i=first; i>=0 && i<Count; i+=direction)
        if(!tasks->item(i)->isHidden() && Session::applicable(i,m))return i;
    return -1;
}
void advanceStep(int direction=1) {
    if(page || !now().running)return;
    const int dest=visibleIndex(now().task+direction,direction);
    if(dest<0){
        if(direction==1){
            if(focusMode)full(false);
            resultPage();
        }
        return;
    }
    if(focusMode && (dest==Palm||dest==Photo))full(false);
    selectTask(dest);
}
void redoStep(){
    if(page || !now().running || !Session::applicable(now().task,model()))return;
    now().restartTask();
    canvas->invalidate();
    refreshMetrics();
}
void validateObservation(bool ok) {
    Session &a=now();
    if(!a.running || !devices.contains(active))return;
    if(a.task==Palm && a.palmDrawn) {
        a.palmReviewed=true;
        a.palmStray=!ok;
    }else if(a.task==Photo){
        if(!ok){a.photoReviewed=false;a.dirty=true;go(2);search->clear();return;}
        if(artwork(model().photo).isNull())return;
        a.photoReviewed=true;
    } else return;
    a.dirty=true;
    refreshMetrics();
}
void switchSet(bool all) {
    pref.setValue("showAll",all);
    if(settingsAll){QSignalBlocker b(settingsAll);settingsAll->setChecked(all);}
    fillTasks();
    if(!all && !Session::applicable(now().task,model())){
        int i=visibleIndex(0,1); if(i>=0)now().changeTask(i);
    }
    fitPanels();refresh();
}
void initGuide(QPushButton *clear,QPushButton *result,QPushButton *fullButton) {
    using namespace ui;
    auto layout=static_cast<QHBoxLayout*>(body->itemAt(2)->layout());
    layout->setSpacing(11);
    layout->removeWidget(tasks);
    rail=frame();
    auto railCol=col(rail,6);
    railCol->setSpacing(5);
    auto modes=new QHBoxLayout;
    modes->setSpacing(3);
    auto addSwitch=[&](bool both){
        auto b=btn(both?L("All","الكل"):L("Basics","أساسي"),[this,both]{switchSet(both);},"scope");
        b->setCheckable(true);b->setMinimumHeight(28);b->setMaximumHeight(28);
        b->setSizePolicy(QSizePolicy::Ignored,QSizePolicy::Fixed);
        b->setToolTip(both?L("Show all 16 tests","عرض كل الاختبارات"):L("Show 6 basic tests","عرض الاختبارات الأساسية الستة"));
        modes->addWidget(b,1);return b;
    };
    basicSwitch=addSwitch(false);allSwitch=addSwitch(true);
    railCol->addLayout(modes);
    tasks->setItemDelegate(new TestRows(tasks));
    tasks->setMouseTracking(true);
    tasks->setStyleSheet("QListWidget#tasks{background:transparent;border:none;padding:0;}QScrollBar:vertical{width:7px;margin:0;}");
    tasks->setCursor(Qt::PointingHandCursor);
    tasks->setAccessibleName(L("Tablet tests","اختبارات التابلت"));
    tasks->setMinimumWidth(1);tasks->setMaximumWidth(QWIDGETSIZE_MAX);
    tasks->setSizePolicy(QSizePolicy::Ignored,QSizePolicy::Expanding);
    railCol->addWidget(tasks,1);
    railFoot=new QWidget;
    auto foot=col(railFoot,7);foot->setSpacing(7);
    railTitle=label("",12,ink(),600);
    railInfo=label("",12,muted());railInfo->setWordWrap(true);fix(railInfo);
    railBar=new QProgressBar;railBar->setFixedHeight(5);railBar->setTextVisible(false);
    railBar->setSizePolicy(QSizePolicy::Ignored,QSizePolicy::Fixed);
    railBar->setAccessibleName(L("Basic steps completed","الخطوات الأساسية المكتملة"));
    railBar->setStyleSheet("QProgressBar{border:none;border-radius:2px;background:"+edge()+"}QProgressBar::chunk{border-radius:2px;background:"+teal()+"}");
    foot->addWidget(railTitle);foot->addWidget(railBar);foot->addWidget(railInfo);railCol->addWidget(railFoot);
    railFoot->hide();
    layout->insertWidget(0,rail);
    drawingCol=qobject_cast<QVBoxLayout*>(tips->parentWidget()->layout());
    drawingCol->setSpacing(8);
    drawingCol->removeWidget(tips);tips->deleteLater();
    guideWidget=new QWidget;
    guidance.setupUi(guideWidget);
    guidance.guideLayout->setStretch(0,1);
    drawingCol->insertWidget(2,guideWidget);
    tips=guidance.guideText;
    tips->setStyleSheet("font-size:13px;font-weight:500;background:transparent;color:"+ink());
    tips->setMinimumWidth(1);
    bar=guidance.guideProgress;
    bar->setStyleSheet("QProgressBar{background:"+edge()+";border:0;border-radius:2px}QProgressBar::chunk{background:"+teal()+";border-radius:2px}");
    next=guidance.advance;
    next->setCursor(Qt::PointingHandCursor);
    next->setLayoutDirection(Qt::LeftToRight);
    auto retry=guidance.tryAgain;
    retry->setToolTip(L("Repeat only this step","إعادة الخطوة الحالية فقط"));
    retry->setAccessibleName(retry->toolTip());
    retry->setStyleSheet("padding:0;");
    retry->setCursor(Qt::PointingHandCursor);
    adorn(retry,Restore);
    connect(retry,&QPushButton::clicked,this,[this]{redoStep();});
    connect(next,&QPushButton::clicked,this,[this]{advanceStep();});
    confirmation=new QWidget;
    auto confirmLayout=col(confirmation,0);
    confirmLayout->setSpacing(6);
    confirmChoice=btn("",[this]{validateObservation(true);},"accept");
    disputeChoice=btn("",[this]{validateObservation(false);},"dispute");
    for(auto b:{confirmChoice,disputeChoice}){
        b->setMinimumHeight(32);b->setSizePolicy(QSizePolicy::Ignored,QSizePolicy::Fixed);
        b->setCheckable(true);
        confirmLayout->addWidget(b);
    }
    adorn(confirmChoice,Success,teal());
    adorn(disputeChoice,Cross,alert());
    auto sc=qobject_cast<QVBoxLayout*>(serial->parentWidget()->layout());
    sc->insertWidget(sc->indexOf(graph)+1,confirmation);
    confirmation->hide();
    gridTools[0]=clear;gridTools[1]=again;gridTools[2]=metricsButton;gridTools[3]=result;gridTools[4]=fullButton;
    auto toolbar=static_cast<QHBoxLayout*>(drawingCol->itemAt(3)->layout());
    int icons[]={Erase,Grid,Chart,Report};
    for(int i=0;i<5;++i) {
        auto b=gridTools[i];
        b->setLayoutDirection(Qt::LeftToRight);
        b->setStyleSheet("padding:0 2px;font-size:12px;border-radius:8px");
        b->setMinimumWidth(26);
        if(i<4){adorn(b,icons[i],ink(),17);b->setProperty("caption",b->text());}
        b->setAccessibleName(b->toolTip());
        toolbar->setStretchFactor(b,i==4?4:10);
        if(i==4)b->setMaximumWidth(50);
    }
    start->setMinimumWidth(124);
    start->setAccessibleName(L("Start or pause the selected device test","بدء أو إيقاف فحص الجهاز المختار"));
    adorn(saveBtn,Disk);adorn(newTest,NewSheet);
    saveBtn->setToolTip(L("Save this test in history","احفظ الفحص في السجل"));
    serial->setAccessibleName(L("Serial number • verify on the label","السيريال، راجعه على الملصق"));
    serial->setStyleSheet("font-size:12px;padding:0 8px;");
    pressure->setStyleSheet("font-size:32px;font-weight:700;color:"+ink()+";background:transparent");
    counter->setStyleSheet("font-size:13px;color:"+muted()+";background:transparent;");
    panelScroll->widget()->layout()->setContentsMargins(13,12,13,12);
    panelScroll->widget()->layout()->setSpacing(5);
    pressureNote->setMinimumHeight(43);
    graph->setMinimumHeight(54);
    source->setWordWrap(true);
    summary->setWordWrap(true);
    counter->show();
}
void updateGuide(const Model&m, S tip) {
    auto &a=now();
    const bool live=devices.contains(active), working=live&&a.running;
    const bool relevant=Session::applicable(a.task,m);
    const bool observed=a.task==Photo || a.task==Palm;
    const bool issue=a.task==Palm && a.palmStray && a.palmReviewed;
    const bool complete=relevant&&a.complete(a.task,m);
    const int pct=relevant?a.progress(a.task,m):0;
    const int dest=visibleIndex(a.task+1,1);
    int recorded=0,total=0;
    for(int i=0;i<Count;++i){
        auto item=tasks->item(i);
        bool supported=Session::applicable(i,m);
        int value=supported?a.progress(i,m):0;
        bool flagged=i==Palm && a.palmReviewed && a.palmStray;
        if(!item->isHidden()&&supported){++total;if(a.complete(i,m))++recorded;}
        if(item->data(ui::Amount).toInt()!=value||!item->data(ui::Amount).isValid()||
           item->data(ui::Usable).toBool()!=supported||item->data(ui::Flag).toBool()!=flagged) {
            item->setData(ui::Amount,value);item->setData(ui::Usable,supported);item->setData(ui::Flag,flagged);
            item->setData(Qt::AccessibleDescriptionRole,taskHint(i)+"  "+n(value)+"%");
        }
    }
    railFoot->setVisible(!extra && height()>=674);
    if(!extra){
        railTitle->setText(L("Basics   ","الأساسيات   ")+fraction(recorded,total));
        railBar->setRange(0,qMax(1,total));railBar->setValue(recorded);
        railInfo->setText(total && total==recorded?L("Ready to review your results.","راجع النتائج واحفظ التقرير."):
            L("Skip leaves a step open. You can return to it in Results.","التخطّي بيسيب الخطوة مفتوحة. ارجع لها من النتيجة."));
    }
    counter->setText(!a.id.isEmpty()?fraction(recorded,total)+"  "+L("recorded","تم تسجيلها"):"");
    bar->setValue(pct);
    bar->setVisible(working&&relevant);bar->setAccessibleName(taskName(a.task));
    guidance.tryAgain->setVisible(working && relevant);
    next->setVisible(working);
    const bool last=dest<0, advance=complete||last;
    if(!relevant&&working&&(a.task!=Controls||!m.map.contains("companion")))tip=L("Not applicable to this model. Choose another step.","الاختبار ده مش مناسب للموديل. اختار خطوة تانية.");
    if(!relevant&&!working)tip=L("This step doesn't apply to the selected model.","الاختبار ده مش مناسب للموديل المختار.");
    if(!live && a.id.isEmpty() && m.id<0)tip=L("Your tablet will appear in the device list when connected.","هيظهر التابلت في قائمة الأجهزة بمجرد توصيله.");
    if(!live && !a.id.isEmpty())tip=L("Disconnected. You can still save this test.","الجهاز اتفصل. تقدر تحفظ نتائج الفحص.");
    if(working && observed && focusMode)tip=L("Press Esc to review this step.","اضغط Esc لمراجعة الخطوة.");
    if(working && issue)tip=L("Stray marks reported. Review this result.","اتسجلت علامات زائدة. راجع النتيجة.");
    tips->setText(tip);tips->setToolTip(tip);
    if(!working&&!a.id.isEmpty()&&ar){
        auto decision=a.result(m);
        verdict->setText(decision=="REVIEW"?"تحتاج مراجعة":decision=="PASS"?"ناجح":decision=="FAIL"?"عطل مسجّل":"لم يُفحص");
    }
    const S action=last?L("Review","مراجعة"):complete?L("Next","التالي"):L("Skip","تخطّي");
    next->setAccessibleName(action);
    next->setText(guideWidget->width()<335?S():action);
    next->setFixedWidth(guideWidget->width()<335?34:90);
    next->setToolTip(last?L("Review results","مراجعة النتائج"):
                  (complete?L("Next step","الخطوة التالية"):L("Move on without marking this step complete","تخطّي بدون احتساب نجاح"))+" · "+taskName(dest));
    if(next->property("filled")!=QVariant(advance)){
        next->setProperty("filled",advance);
        next->setStyleSheet(advance?"padding:0 6px;font-size:13px;font-weight:600;color:white;background:#08796f;border:0;":"padding:0 6px;font-size:13px;font-weight:600;");
    }
    ui::adorn(next,last?ui::Report:complete?ui::Next:ui::Skip,advance?S("white"):ink(),17);
    if(working && !relevant)verdict->setText(L("Not applicable","غير منطبق"));
    else if(working&&issue)verdict->setText(L("Needs review","تحتاج مراجعة"));
    else if(working&&!complete)verdict->setText(pct?n(pct)+L("% of step","٪ من الخطوة"):L("Ready for input","في انتظار الإشارة"));
    auto verdictTone=issue?alert():complete?teal():muted();
    if(verdict->property("tone").toString()!=verdictTone){
        verdict->setProperty("tone",verdictTone);
        verdict->setStyleSheet("font-size:12px;font-weight:600;color:"+verdictTone);
    }
    if(working&&observed&&relevant){
        auto photo=a.task==Photo;
        confirmChoice->setText(photo?L("Model matches","الموديل مطابق"):L("No stray marks","مفيش علامات زائدة"));
        disputeChoice->setText(photo?L("Change model","تغيير الموديل"):L("Stray marks","علامات زائدة"));
        confirmChoice->setEnabled(photo?!artwork(m.photo).isNull():a.palmDrawn);
        disputeChoice->setEnabled(photo||a.palmDrawn);
        confirmChoice->setChecked(photo?a.photoReviewed:a.palmReviewed&&!a.palmStray);
        disputeChoice->setChecked(!photo&&a.palmReviewed&&a.palmStray);
        graph->hide();instruction->show();
        instruction->setText(photo?L("Compare the tablet with this photo.","قارن التابلت بالصورة."):
                    L("Rest your palm and draw. Did extra marks appear?","اسند إيدك وارسم. ظهرت علامات زيادة؟"));
    }
    confirmation->setVisible(working&&observed&&relevant);
    stepReadout(a,m,working && relevant);
    ui::adorn(start,working?ui::Stop:ui::Play,working?(dark?"#ffb286":"#a04f29"):"white",16);
    if(start->property("working")!=QVariant(working)){
        start->setProperty("working",working);
        start->setStyleSheet(working?S("QPushButton#primary{background:%1;color:%2;border:1px solid %3;padding:0 13px}QPushButton#primary:hover{border-color:%2}").arg(dark?"#372e2b":"#fff5ed",dark?"#ffba93":"#944523",dark?"#714932":"#efcbb4"):S("QPushButton#primary{padding:0 14px}"));
    }
}
// The readout follows the active exercise. Press Metrics to inspect the pressure source.
static S fraction(int a,int b) {
    return QChar(0x2066)+n(a)+" / "+n(b)+QChar(0x2069);
}
void stepReadout(const Session &a,const Model &m,bool activeStep) {
    graph->task=a.task;
    graph->amount=a.progress(a.task,m);
    if(!activeStep||detailsOpen)return;
    auto info=[&](S caption,S reading,S secondary,S line1,S notes){
        source->setText(caption);source->setToolTip(caption);
        pressure->setText(reading);delta->setText(secondary);summary->setText(line1);pressureNote->setText(notes);
    };
    switch(a.task) {
    case Controls: {
        int both=0;for(int j=1;j<=m.dials;++j)both+=a.dir.value(j)==3;
        bool matched=!a.ambig && m.position() && a.verifiedLayout==m.id;
        int released=0;
        for(int i=1;i<=m.keys;++i)released+=a.up.contains(i)&&!a.down.contains(i);
        S numbers=m.keys+m.dials>0&&m.position()&&!a.ambig?fraction(matched?released+both:0,m.keys+m.dials):na();
        info(L("Controls recorded","عناصر تم رصدها"),numbers,
             m.keys?L("Keys released","الأزرار بعد الرفع")+"   "+fraction(matched?released:0,m.keys):L("No keys listed","لا توجد أزرار مسجّلة"),
             m.dials?L("Dials, both ways","البكرات في الاتجاهين")+"   "+fraction(both,m.dials):L("No dials listed","لا توجد بكرات مسجّلة"),
             !a.down.isEmpty()?L("Held now   ","مضغوط الآن   ")+n(a.down.size()):
             a.lastSignal.isEmpty()?L("Waiting for input","في انتظار الإشارة"):
             L("Unplaced signals   ","إشارات غير محددة   ")+n(a.unplaced));break;
    }
    case Coverage:
        info(L("Squares covered","المربعات المغطاة"),fraction(a.cells.size(),48),
             L("Edges","الحواف")+"   "+fraction(a.edges.size(),4),
             L("Fine grid","الشبكة الدقيقة")+"    "+fraction(a.fine.size(),768),
             a.coverageSource<0?L("Trace the grid with your pen.","مرّر القلم على الشبكة."):a.rawArea?
             L("Tablet coordinates","إحداثيات التابلت"):L("Screen coordinates only","إحداثيات الشاشة فقط"));break;
    case Touch:
        info(L("Active touches","لمسات حالية"),n(a.touches.size()),L("Peak   ","أقصى عدد   ")+n(a.maxTouches),
             L("Target   2 simultaneous","المطلوب لمستين مع بعض"),
             a.identity.touch?L("Touch interface detected","واجهة اللمس متصلة"):L("No touch interface reported","لم يتم رصد واجهة لمس"));break;
    case Parallax:
        info(L("Targets tapped","الأهداف المكتملة"),fraction(a.parallax,5),
             L("Touch the center","المس المنتصف"),
             m.screen()?L("Pen display","شاشة رسم"):L("Check monitor mapping","راجع توجيه الشاشة"),
             L("For best accuracy use full screen.","استخدم ملء الشاشة لدقة أعلى."));break;
    case Tilt:
        pressureNote->setText(L("Hover    ","تحويم    ")+answer(a.hover)+"\n"+L("Max tilt    ","أقصى ميل    ")+(a.tilt>=0?n(a.tilt)+"°":na()));
        summary->setText(a.tilt>=0?S("X    %1°       Y    %2°").arg(a.tiltX).arg(a.tiltY):L("Waiting for tilt","في انتظار الميل"));break;
    case Rate:
        summary->setText(a.rateIntervals?n(a.stepRate())+L(" Hz    ·    "," هرتز    ·    ")+n(a.rateGaps)+L(" gaps"," فجوة"):L("Waiting for samples","في انتظار العينات"));
        pressureNote->setText(L("Max delay    ","أكبر تأخير    ")+n(a.stepDelay)+L(" ms\n"," مللي ثانية\n")+n(a.rateIntervals)+L(" sample intervals"," فترة بين العينات"));break;
    case Stress:
        summary->setText(L("Active time   ","الوقت الفعلي   ")+fraction(qMin(60,int(a.stress/1000)),60)+L(" s"," ث"));
        pressureNote->setText(n(a.stressSamples)+L(" samples in this step"," عينة في الخطوة دي")+"\n"+n(a.gaps)+L(" gaps this session"," فجوة في الجلسة"));break;
    case Photo:
        source->setText(L("Model code","كود الموديل"));pressure->setText(m.code.isEmpty()?na():m.code);
        pressure->setToolTip(m.code);delta->setText(str(a.identity.vidpid));pressureNote->setText(L("Compare the model code and printed serial.","راجع كود الموديل والسيريال المطبوع."));break;
    case Jitter:
        summary->setText(L("Tip spread   ","تشتت السن   ")+num(a.jitter(),3)+"%");
        pressureNote->setText(n(a.jitterN)+L(" stable samples"," عينة ثابتة"));break;
    case Diagonal:case Horizontal:{
        const int j=a.task==Diagonal;
        summary->setText(L("Segments   ","الأجزاء   ")+fraction(a.lineSteps[j].size(),Session::lineBands));
        pressureNote->setText(L("Samples on the guide   ","عينات على المسار   ")+n(a.lineHits[j]));break;}
    case Curve:
        graph->trace=a.curveTrace;
        pressureNote->setText(n(a.curveValues.size())+L(" distinct pressure readings"," قراءة ضغط مختلفة"));break;
    default:break;
    }
}
