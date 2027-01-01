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
    if(page || !now().running||simpleReview)return;
    if(routeLive()&&direction==1){nextSymptomStep();return;}
    if(now().probe.trial.id>=0){if(focusMode)full(false);now().probe.finish();openDiagnostics(3);return;}
    const int dest=visibleIndex(now().task+direction,direction);
    if(dest<0){
        if(direction==1){
            if(focusMode)full(false);
            if(simpleMode)openSummary();else resultPage();
        }
        return;
    }
    if(focusMode && (dest==Palm||dest==Photo))full(false);
    selectTask(dest);
}
void redoStep(){
    if(page || !now().running || !Session::applicable(now().task,model()))return;
    previewIndex=-1;
    if(now().probe.trial.id>=0){
        auto &a=now();auto &t=a.probe.trial;t.begin(t.id);a.endStroke();a.strokes.clear();++a.strokeRevision;a.dirty=true;
    }else now().restartTask();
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
    now().probe.finish();
    now().profile=0;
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
        b->setToolTip(both?L("Show all tests","عرض كل الاختبارات"):L("Show 6 basic tests","عرض الاختبارات الأساسية الستة"));
        modes->addWidget(b,1);return b;
    };
    basicSwitch=addSwitch(false);allSwitch=addSwitch(true);
    railCol->addLayout(modes);
    makeAdvanced(railCol);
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
    tips->setStyleSheet("font-size:14px;font-weight:500;background:transparent;color:"+ink());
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
    adorn(confirmChoice,Success,successInk());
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
        b->setStyleSheet("QPushButton{padding:0 2px;font-size:12px;border-radius:6px;background:transparent;border:none}QPushButton:hover{background:"+wash()+"}QPushButton:focus{border:1px solid "+teal()+"}");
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
    // Keep the viewport width independent of the amount of explanatory text.
    // Otherwise wrapping can repeatedly add and remove a vertical scroll bar.
    for(auto *area:{panelScroll,detailsArea}){
        area->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOn);
        area->verticalScrollBar()->setStyleSheet(
            "QScrollBar:vertical{width:8px;margin:1px;}"
            "QScrollBar:vertical:disabled,QScrollBar::handle:vertical:disabled{background:transparent;}");
    }
    panelScroll->widget()->layout()->setContentsMargins(13,12,13,12);
    panelScroll->widget()->layout()->setSpacing(5);
    pressureNote->setMinimumHeight(43);
    graph->setMinimumHeight(54);
    source->setWordWrap(true);
    summary->setWordWrap(true);
    delta->setWordWrap(true);verdict->setWordWrap(true);
    counter->show();
}
void updateGuide(const Model&m, S tip) {
    auto &a=now();
    const bool live=devices.contains(active), working=live&&a.running;
    const bool relevant=Session::applicable(a.task,m);
    const bool observed=a.task==Photo || a.task==Palm;
    const bool issue=a.manualReview(a.task,m)||(a.task==Palm && a.palmStray && a.palmReviewed)||(a.task==Dropouts&&a.continuity.flagged());
    const bool byHand=a.probe.trial.id<0&&a.manualDone(a.task,m);
    const bool complete=relevant&&(a.complete(a.task,m)||byHand);
    const int pct=relevant?a.progress(a.task,m):0;
    const int dest=visibleIndex(a.task+1,1);
    int recorded=0,total=0;
    for(int i=0;i<Count;++i){
        auto item=tasks->item(i);
        bool supported=Session::applicable(i,m);
        if(i==Controls){
            auto caption=supported?taskHint(i):m.map.contains("companion")?
                L("Use the separate controller.","اختار الريموت المنفصل."):
                L("No built-in controls. Choose Pen switches.","مفيش أزرار مدمجة. اختار أزرار القلم.");
            if(item->toolTip()!=caption)item->setToolTip(caption);
        }
        int value=supported?a.progress(i,m):0;
        bool flagged=a.manualReview(i,m)||(i==Palm && a.palmReviewed && a.palmStray)||(i==Dropouts&&a.continuity.flagged());
        if(!item->isHidden()&&supported){++total;if(a.complete(i,m)||a.manualDone(i,m))++recorded;}
        if(item->data(ui::Amount).toInt()!=value||!item->data(ui::Amount).isValid()||
           item->data(ui::Usable).toBool()!=supported||item->data(ui::Flag).toBool()!=flagged) {
            item->setData(ui::Amount,value);item->setData(ui::Usable,supported);item->setData(ui::Flag,flagged);
            item->setData(Qt::AccessibleDescriptionRole,taskHint(i)+"  "+n(value)+"%");
        }
    }
    railFoot->setVisible(a.probe.trial.id<0&&!extra && height()>=674);
    if(!extra){
        railTitle->setText(L("Basics   ","الأساسيات   ")+fraction(recorded,total));
        railBar->setRange(0,qMax(1,total));railBar->setValue(recorded);
        railInfo->setText(total && total==recorded?L("Ready to review your results.","راجع النتائج واحفظ التقرير."):
            L("Skip leaves a step open. You can return to it in Results.","التخطّي بيسيب الخطوة مفتوحة. ارجع لها من النتيجة."));
    }
    counter->setText(!a.id.isEmpty()?fraction(recorded,total)+"  "+L("recorded","تم تسجيلها"):"");
    const bool exercise=a.probe.trial.id>=0;
    const bool extended=working&&exercise;
    if(exercise)syncExercises();
    const bool manualProgress=!exercise&&(a.task==Controls||a.task==PenKeys)&&!a.marksFor(a.task).isEmpty();
    const int checkedPct=manualProgress?Session::percent(a.marksFor(a.task).size(),a.manualTotal(a.task,m)):pct;
    bar->setValue(exercise?a.probe.trial.pct():checkedPct);
    bar->setVisible(working&&relevant);
    bar->setAccessibleName(exercise?inspection::name(a.probe.trial.id):taskName(a.task));
    guidance.tryAgain->setVisible(working && relevant);
    next->setVisible(working);
    const bool last=extended||dest<0, advance=extended?a.probe.trial.complete():complete||last;
    if(!relevant&&working&&(a.task!=Controls||!m.map.contains("companion")))tip=L("Not applicable to this model. Choose another step.","الاختبار ده مش مناسب للموديل. اختار خطوة تانية.");
    if(!relevant&&!working)tip=L("This step doesn't apply to the selected model.","الاختبار ده مش مناسب للموديل المختار.");
    if(!relevant&&a.task==Controls)tip=m.map.contains("companion")?
        L("Choose the controller in the device list.","اختار الريموت من قائمة الأجهزة."):
        L("Choose Pen switches to check the stylus.","اختار أزرار القلم لاختبار القلم نفسه.");
    if(!live && a.id.isEmpty() && m.id<0)tip=L("Your tablet will appear in the device list when connected.","هيظهر التابلت في قائمة الأجهزة بمجرد توصيله.");
    if(!live && !a.id.isEmpty())tip=L("Disconnected. You can still save this test.","الجهاز اتفصل. تقدر تحفظ نتائج الفحص.");
    if(working && observed && focusMode)tip=L("Press Esc to review this step.","اضغط Esc لمراجعة الخطوة.");
    if(working && issue && a.task==Palm)tip=L("Stray marks reported. Review this result.","اتسجلت علامات زائدة. راجع النتيجة.");
    if(manualProgress)tip=byHand?L("Manual check complete","اكتمل التأكيد اليدوي"):
        L("Manual check   ","تأكيد يدوي   ")+fraction(a.marksFor(a.task).size(),a.manualTotal(a.task,m));
    if(exercise)tip=working?a.probe.trial.feedback():inspection::prepare(a.probe.trial.id);
    tips->setText(tip);tips->setToolTip(tip);
    S status=complete?L("Recorded","تم الرصد"):a.running?L("In progress","جاري الفحص"):L("Not tested","لم يُفحص");
    if(!working&&!a.id.isEmpty()){
        auto decision=a.result(m,needsUsbReview(a));
        status=!ar?decision:decision=="REVIEW"?"تحتاج مراجعة":decision=="PASS"?"ناجح":decision=="FAIL"?"عطل مسجّل":"لم يُفحص";
    }
    const S action=last?L("Review","مراجعة"):complete?L("Next","التالي"):L("Skip","تخطّي");
    next->setAccessibleName(action);
    next->setText(guideWidget->width()<335?S():action);
    next->setFixedWidth(guideWidget->width()<335?34:90);
    next->setToolTip(last?L("Review results","مراجعة النتائج"):
                  (complete?L("Next step","الخطوة التالية"):L("Move on without marking this step complete","تخطّي بدون احتساب نجاح"))+" · "+taskName(dest));
    if(next->property("filled")!=QVariant(advance)){
        next->setProperty("filled",advance);
        next->setStyleSheet(advance?"padding:0 6px;font-size:13px;font-weight:600;color:white;background:#216c73;border:0;":"padding:0 6px;font-size:13px;font-weight:600;");
    }
    ui::adorn(next,last?ui::Report:complete?ui::Next:ui::Skip,advance?S("white"):ink(),17);
    if(working && relevant && a.task==Controls && a.unplaced && !a.lastSignalMapped)
        status=a.shortcutOnly()?(!a.hardwareLabel().isEmpty()?L("Separate shortcut","اختصار منفصل"):
            L("Shortcut only","اختصار فقط")):L("Unconfirmed position","المكان غير مؤكد");
    else if(working&&a.task==Controls&&a.identity.driverProblem&&a.lastSignal.isEmpty())
        status=(L("Check device setup","راجع تثبيت الجهاز"));
    else if(working && !relevant)status=(L("Not applicable","غير منطبق"));
    else if(working&&issue)status=(L("Needs review","تحتاج مراجعة"));
    else if(working&&!complete)status=(pct?n(pct)+L("% of step","٪ من الخطوة"):L("Ready for input","في انتظار الإشارة"));
    const auto &trial=a.probe.trial;
    if(extended)status=trial.alerts?L("Review observations","راجع الملاحظات"):trial.complete()?L("Recorded","تم الرصد"):L("Exercise in progress","التجربة شغّالة");
    if(!extended&&working&&a.task==Controls&&relevant){
        if(a.panel.testing)status=a.panel.instruction();
        else if(a.controlsPassed(m))status=L("Function passed","الاستجابة سليمة");
    }
    if(manualProgress)
        status=a.markedFault(a.task)?L("Manual fault recorded","عطل مسجّل يدويًا"):
               (a.task==Controls?a.controlsPassed(m):a.complete(PenKeys,m))?L("Hardware passed · manual notes","استجابة مؤكدة وتأكيد يدوي"):
                                  L("Manual only · review signals","تأكيد يدوي · راجع الإشارات");
    verdict->setText(status);
    auto verdictTone=extended?(trial.alerts?alert():trial.complete()?successInk():muted()):issue?alert():complete?successInk():muted();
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
        instruction->setText(photo?L("Compare the tablet with this photo.","قارن التابلت بالصورة."):
                    L("Rest your palm and draw. Did extra marks appear?","اسند إيدك وارسم. ظهرت علامات زيادة؟"));
    }
    confirmation->setVisible(working&&observed&&relevant);
    stepReadout(a,m,working && relevant);
    ui::adorn(start,working?ui::Stop:ui::Play,working?(dark?"#ffaba9":"#ab3439"):"white",16);
    if(start->property("working")!=QVariant(working)){
        start->setProperty("working",working);
        start->setStyleSheet(working?S("QPushButton#primary{background:%1;color:%2;border:1px solid %3;padding:0 13px}QPushButton#primary:hover{border-color:%2}").arg(dark?"#38262c":"#fff5f5",dark?"#ffaba9":"#ab3439",dark?"#633a40":"#f6d8d8"):S("QPushButton#primary{padding:0 14px}"));
    }
}
// The readout follows the active exercise. Press Metrics to inspect the pressure source.
static S fraction(int a,int b) {
    return QChar(0x2066)+n(a)+" / "+n(b)+QChar(0x2069);
}
void stepReadout(const Session &a,const Model &m,bool activeStep) {
    graph->task=a.task;
    graph->amount=a.probe.trial.id>=0?a.probe.trial.pct():a.progress(a.task,m);
    // Compute one final value for each slot before touching the widgets. In
    // particular, pen and dial counters must never briefly become pressures.
    S reading=a.current<0?na():n(a.current);
    S caption=a.source.isEmpty()?L("Current pressure","الضغط الحالي"):
              a.source+"    "+n(a.low)+" – "+n(a.max);
    S secondary=(a.hasChange?QString("Δ  %1%2").arg(a.change>0?"+":"").arg(qlonglong(a.change)):QString("Δ  —"))
                +(panelScroll->width()<240?"\n":"     ")+L("Peak ","أقصى ")+(a.peak<0?na():n(a.peak));
    S line1=L("Model levels   ","مستويات الموديل   ")+m.levels();
    const bool scale=a.source=="Windows Ink";
    S notes=scale?L("Windows Ink • normalized reading","Windows Ink • قراءة مُطبّعة"):
        (a.max>0?L("Reported range   ","مدى الإشارة   ")+QChar(0x2066)+n(a.low)+" – "+n(a.max)+QChar(0x2069):L("Waiting for pen","في انتظار القلم"));
    if(!scale&&a.max>0&&m.rated&&a.max-a.low+1!=m.rated)notes+=L(" • Check revision"," • راجع الإصدار");
    if(a.task==Controls)notes=a.lastSignal.isEmpty()?L("Press any key or turn a dial.","اضغط زر أو لف بكرة."):a.signalText()+"  "+a.signalSource();
    else if(a.probe.trial.id==inspection::Edge)notes=L("Tablet edges   ","حواف التابلت   ")+fraction(a.probe.trial.value,4);
    else if(a.task==Coverage)notes=n(a.gridHits().size())+"/"+n(a.gridSize())+"   •   "+n(a.edges.size())+"/4 "+L("edges","حواف");
    if(!meter||meter->isHidden())notes+="\n"+n(a.rate())+L(" Hz   •   "," هرتز   •   ")+n(a.samples)+L(" samples"," عينة");
    auto info=[&](const S &title,const S &value,const S &detail,const S &summaryText,const S &note){
        caption=title;reading=value;secondary=detail;line1=summaryText;notes=note;
    };
    const auto &trial=a.probe.trial;
    if(activeStep&&!detailsOpen&&trial.id>=0){
        if(trial.id==inspection::Edge)
            info(L("Edges reached","الحواف المرصودة"),fraction(trial.value,4),
                 L("Tablet coordinates","إحداثيات التابلت"),
                 L("Check all four sides","جرّب الجوانب الأربعة"),
                 trial.missingCoords?trial.feedback():L("Grid coverage is measured separately.","تغطية الشبكة ليها اختبار منفصل."));
        if(trial.id==inspection::Freeze||trial.id==inspection::Fast||trial.id==inspection::Ghost)
            notes=L("Gap threshold   ","حد الفجوة   ")+n(a.probe.gap)+" ms";
        if(trial.id==inspection::Hover)
            notes=L("Largest drift   ","أكبر حركة   ")+num(trial.highest/100.,2)+"%";
        if(trial.id==inspection::Bounce){
            caption=L("Target key","الزر المطلوب");
            reading=trial.key?"K"+n(trial.key):na();
            secondary=L("Rapid repeats   ","تكرار سريع   ")+n(trial.alerts);
            line1=L("Threshold   ","حد التكرار   ")+n(a.probe.bounce)+" ms";
            if(a.unplaced&&!a.lastSignalMapped)notes=L("A shortcut cannot identify this switch.","إشارة الاختصار لوحدها ما تحددش الزر.");
        }
        if(trial.id==inspection::Rubber){
            caption=L("Rear eraser","الاستيكة الخلفية");
            reading=a.rub&&a.current>=0&&!trial.modeOnly?n(a.current):na();
            secondary=L("Eraser peak   ","أعلى ضغط للاستيكة   ")+(trial.value?n(trial.highest):na());
            if(trial.modeOnly)notes=L("Erase mode alone cannot identify the rear tip.","وضع المسح لوحده ما يثبتش وجود استيكة خلفية.");
        }
    }else if(activeStep&&!detailsOpen)switch(a.task) {
    case Dropouts: {
        auto &d=a.continuity;
        auto &p=d.pass[d.index()];
        auto pen=d.comparing?L("Pen B","القلم ب"):L("Pen A","القلم أ");
        info(pen+L("   ·   rows","   ·   صفوف"),fraction(d.lines-(d.comparing?12:0),12),
             L("Repeated areas   ","مناطق متكررة   ")+n(d.repeated(d.currentPen()).size()),
             d.done()?(d.comparing?L("Underlined = repeated with pen A","التسطير لمناطق القلم الأول المتكررة"):
                L("Orange = check. Red = repeated.","برتقالي للمراجعة، أحمر للتكرار.")):L("Gaps / lifts this pass   ","فجوات ورفع في الجولة   ")+n(p.delays)+" / "+n(p.breaks),
             d.done()?L("Lifts or pauses can also flag a cell. Use a compatible reference pen on the same tablet.",
                        "رفع السن أو التوقف ممكن يعلّم خلية. قارن بقلم سليم متوافق على نفس التابلت."):d.assessment());
        break;
    }
    case PenKeys: {
        int target=0,seen=0;
        for(int k=0;k<=4;++k)if(m.penTarget(k)){++target;seen+=a.penDone(m,k);}
        S caption=a.b1?L("Side 1","الزر الأول"):a.b2?L("Side 2","الزر الثاني"):a.b3?L("Side 3","الزر الثالث"):
            a.rub?L("Eraser","الممحاة"):a.provisionalErase?L("Erase mode","وضع المسح"):a.nibLive()?L("Nib","السن"):L("Pen signals","إشارات القلم");
        info(caption,fraction(seen,target),a.tipSeen?L("Tip detected","تم رصد السن"):L("Tap the nib","المس بالسن"),
            !m.knownPen()?L("Unknown pen layout. Verify its buttons.","أزرار القلم غير مؤكدة. راجع القلم الفعلي."):
            L("Switches   ","أزرار جانبية   ")+n(m.penSides())+
              (m.hasTail()?L("   +   eraser","   +   ممحاة"):S()),
            a.eraseModeSeen && ((m.hasTail()&&!a.eraser)||(m.penTarget(2)&&!a.side2))?
            L("Erase command only. Select the button or eraser you used and confirm it manually.",
                "وصل أمر مسح من غير تحديد مصدره. اختار الزر أو الاستيكة وأكّد النتيجة يدويًا."):
            L("Hold the nib close to the tablet during button checks.","خلّي السن قريب من التابلت وإنت بتجرّب الأزرار."));
        break;
    }
    case Draw:
        line1=(L("Longest stroke   ","أطول خط   ")+n(a.longestSamples)+L(" samples"," عينة"));
        notes=(a.strokesStarted>=3 && a.longestSamples<12?
            L("If a continuous stroke breaks up, try USB check and compare Direct HID.","لو الخط المتصل بيتقطّع، افحص USB وجرّب HID مباشر."):
            L("Draw a loop without lifting. Look for breaks in the line.","ارسم دايرة من غير رفع السن وراجع أي قطع في الخط."));
        break;
    case Controls: {
        if(m.penTap()){
            info(L("PenTap zones","مناطق القلم"),fraction(a.tapped.size(),m.keys),
                 L("Contact position only","موضع اللمس فقط"),
                 a.tapHeld?L("Current zone   ","المنطقة الحالية   ")+n(a.tapHeld):a.signalText(),
                 L("No coordinates? Check the DigiDraw driver.","مفيش إحداثيات؟ راجع تعريف DigiDraw."));
            break;
        }
        int both=0;for(int j=1;j<=m.dials;++j)both+=a.dir.value(j)==3;
        bool matched=!a.ambig && m.position() && a.verifiedLayout==m.id;
        int released=0;
        for(int i=1;i<=m.keys;++i)released+=a.up.contains(i)&&!a.down.contains(i);
        S numbers=m.keys+m.dials>0&&m.position()&&!a.ambig?fraction(matched?released+both:0,m.keys+m.dials):na();
        if(a.panelPenTime>=0&&clock.elapsed()-a.panelPenTime<950)
            numbers+=L("  ·  Pen active ","  ·  القلم شغال ")+n(a.panelPenPackets);
        info(a.sdkOwn?S("XPPen SDK"):a.hidOwn?L("Hardware · HID","الجهاز · HID"):
             a.sdkReady?L("SDK ready","SDK جاهز"):L("Controls recorded","عناصر تم رصدها"),numbers,
             m.keys?L("Keys released","الأزرار بعد الرفع")+"   "+fraction(matched?released:0,m.keys):m.id<0?L("Keys unconfirmed","عدد الأزرار غير مؤكد"):L("No keys listed","لا توجد أزرار مسجّلة"),
             m.dials?L("Dials, both ways","البكرات في الاتجاهين")+"   "+fraction(both,m.dials):m.id<0?L("Dials unconfirmed","البكرات غير مؤكدة"):L("No dials listed","لا توجد بكرات مسجّلة"),
             !a.down.isEmpty()?L("Held now   ","مضغوط الآن   ")+n(a.down.size()):
             a.lastSignal.isEmpty()?L("No signal? Check the selected device, its driver and the shortcut settings.",
                "مفيش إشارة؟ راجع الجهاز المختار والتعريف وإعدادات الاختصارات."):
             !a.lastSignalMapped?a.signalSource():
             a.signalText()+" · "+a.signalSource());break;
    }
    case Coverage:
        info(L("Squares covered","المربعات المغطاة"),fraction(a.gridHits().size(),a.gridSize()),
             L("Edges","الحواف")+"   "+fraction(a.edges.size(),4),
             L("Grid size in F11   ·   1 / 2 / 3","دقة الشبكة في F11   ·   ١ / ٢ / ٣"),
             a.coverageHint());break;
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
        notes=(L("Hover    ","تحويم    ")+answer(a.hover)+"\n"+L("Max tilt    ","أقصى ميل    ")+(a.tilt>=0?n(a.tilt)+"°":na()));
        line1=(a.tilt>=0?S("X    %1°       Y    %2°").arg(a.tiltX).arg(a.tiltY):L("Waiting for tilt","في انتظار الميل"));break;
    case Rate:
        line1=(a.rateIntervals?n(a.stepRate())+L(" Hz    ·    "," هرتز    ·    ")+n(a.rateGaps)+L(" gaps"," فجوة"):L("Waiting for samples","في انتظار العينات"));
        notes=(L("Max delay    ","أكبر تأخير    ")+n(a.stepDelay)+L(" ms\n"," مللي ثانية\n")+n(a.rateIntervals)+L(" sample intervals"," فترة بين العينات"));break;
    case Stress:
        line1=(L("Active time   ","الوقت الفعلي   ")+fraction(qMin(60,int(a.stress/1000)),60)+L(" s"," ث"));
        notes=(n(a.stressSamples)+L(" samples in this step"," عينة في الخطوة دي")+"\n"+n(a.gaps)+L(" gaps this session"," فجوة في الجلسة"));break;
    case Photo:
        caption=(L("Model code","كود الموديل"));reading=(m.code.isEmpty()?na():m.code);
        secondary=(str(a.identity.vidpid));notes=(L("Compare the model code and printed serial.","راجع كود الموديل والسيريال المطبوع."));break;
    case Jitter:
        line1=(L("Tip spread   ","تشتت السن   ")+num(a.jitter(),3)+"%");
        notes=(n(a.jitterN)+L(" stable samples"," عينة ثابتة"));break;
    case Diagonal:case Horizontal:{
        const int j=a.task==Diagonal;
        line1=(L("Segments   ","الأجزاء   ")+fraction(a.lineSteps[j].size(),Session::lineBands));
        notes=(L("Samples on the guide   ","عينات على المسار   ")+n(a.lineHits[j]));break;}
    case Curve:
        notes=(n(a.curveValues.size())+L(" distinct pressure readings"," قراءة ضغط مختلفة"));break;
    default:break;
    }
    if(a.task==Dropouts&&!detailsOpen&&a.continuity.hasData())
        caption=(a.continuity.comparing?L("Pen B","القلم ب"):L("Pen A","القلم أ"))+"  ·  "+
                (a.continuity.coord==1?L("Tablet","التابلت"):L("Screen","الشاشة"));
    source->setText(caption);source->setToolTip(caption);
    pressure->setText(reading);pressure->setToolTip(reading);
    delta->setText(secondary);summary->setText(line1);pressureNote->setText(notes);
}

// An inline, reversible coach. It never creates input or changes a measurement.
QPushButton *howTo=nullptr, *usbShortcut=nullptr, *tryPen=nullptr;
QPushButton *shortRow=nullptr,*comparePen=nullptr,*tracePen=nullptr,*helpDriver=nullptr,*vendorQuick=nullptr,*checkLayout=nullptr;
QComboBox *density=nullptr,*penLayoutChoice=nullptr;
QWidget *previewTools=nullptr;
QPushButton *previewBack=nullptr,*previewForward=nullptr,*previewLive=nullptr;
int previewIndex=-1,lessonCount=0,lessonCurrent=0,lessonTask=-1;
S lessonDevice;
void inspectGuide(int by) {
    if(!by || lessonCount<1)previewIndex=-1;
    else previewIndex=((previewIndex<0?lessonCurrent:previewIndex)+by+lessonCount)%lessonCount;
    refreshMetrics();
}
MotionGuide *example=nullptr;
QStackedWidget *coachVisual=nullptr;
QLabel *directions=nullptr;
QPushButton *guardButton=nullptr;
S guardDevice;
int guardTask=-1;
bool guardOff=false;
bool guarded() const {
    return prepared && page==0 && guardTask>=0 && !guardOff &&
           active==guardDevice && devices.contains(active);
}
bool eventFilter(QObject *receiver,QEvent *event) override {
    if(guardTask>=0 && shortcut_guard::relevant(event,focusMode) && guarded() &&
       shortcut_guard::stop(this,receiver,event))return true;
    return QWidget::eventFilter(receiver,event);
}
void resetGuard(){
    guardDevice.clear();guardTask=-1;guardOff=false;
    if(guardButton)guardButton->hide();
}
void syncGuard(const Session &a,const Model &m){
    if(page!=0 || !a.running || active.isEmpty() || !devices.contains(active) ||
       (a.task!=PenKeys && a.task!=Controls) || !Session::applicable(a.task,m)){
        if(guardTask>=0)resetGuard();
        return;
    }
    if(guardTask!=a.task || guardDevice!=active){
        guardDevice=active;guardTask=a.task;guardOff=!pref.value("protectKeys",true).toBool();
    }
    if(guardButton->isHidden() || guardButton->property("mark").toInt()!=(guardOff?ui::Unlock:ui::Lock)){
        guardButton->setChecked(!guardOff);
        guardButton->setText(guardOff?L("Shortcuts on","الاختصارات شغالة"):
                                      L("Shortcuts paused","الاختصارات متوقفة"));
        guardButton->setToolTip(guardOff?
            L("Click to pause shortcuts in PenLab.","اضغط لإيقاف الاختصارات داخل البرنامج."):
            L("PenLab only. Use the mouse or click to enable shortcuts for this step. System commands can still run.",
              "داخل البرنامج فقط. استخدم الماوس أو اضغط لتفعيل الاختصارات للخطوة دي. أوامر النظام ممكن تشتغل."));
        ui::adorn(guardButton,guardOff?ui::Unlock:ui::Lock,{},16);
        guardButton->show();
    }
    if(!guardOff && serial->hasFocus())canvas->setFocus();
}
void initCoach(QVBoxLayout *sc) {
    guardButton=btn("",[this]{
        guardOff=!guardButton->isChecked();
        refreshMetrics();
    });
    guardButton->setCheckable(true);
    guardButton->setStyleSheet("font-size:12px;padding:2px 3px");
    guardButton->setMinimumHeight(30);
    sc->insertWidget(sc->indexOf(instruction),guardButton);
    resetGuard();
    auto head=static_cast<QHBoxLayout*>(body->itemAt(0)->layout());
    usbShortcut=btn(L("USB check","فحص USB"),[this]{go(6);});
    usbShortcut->setIcon(symbol(11,teal()));
    usbShortcut->setToolTip(L("Check connection stability, even if no tablet appears.","افحص ثبات الاتصال حتى لو الجهاز مش ظاهر."));
    howTo=btn(L("How to test","طريقة الفحص"),[this]{
        if(detailsOpen)howTo->setChecked(true);
        pref.setValue("guidedMotion",howTo->isChecked());
        detailsOpen=false;panelScroll->verticalScrollBar()->setValue(0);refreshMetrics();
    },"accept");
    howTo->setCheckable(true);howTo->setChecked(pref.value("guidedMotion",true).toBool());
    howTo->setToolTip(L("Show animated instructions for the selected check","اعرض شرح متحرك لخطوات الاختبار المختار"));
    ui::adorn(howTo,ui::Play,teal(),15);
    for(auto b:{usbShortcut,howTo}){
        b->setMinimumHeight(29);b->setStyleSheet("font-size:12px;padding:0 8px;");
        head->addWidget(b);
    }
    density=combo();
    density->setAccessibleName(L("Grid density","دقة الشبكة"));
    density->setSizePolicy(QSizePolicy::Ignored,QSizePolicy::Fixed);
    density->setMinimumWidth(1);
    density->addItems({L("8 × 6    ·    48 cells","8 × 6    ·    48 خانة"),
                       L("16 × 12   ·   192 cells","16 × 12   ·   192 خانة"),
                       L("32 × 24   ·   768 cells","32 × 24   ·   768 خانة")});
    density->setToolTip(L("F11 for full screen. 1, 2 and 3 change density. Esc returns.",
        "F11 لملء الشاشة، و1 و2 و3 لتغيير الدقة، وEsc للرجوع."));
    connect(density,QOverload<int>::of(&QComboBox::currentIndexChanged),this,[this](int i){
        if(i<0||i>2||now().task!=Coverage)return;
        now().gridMode=i;
        if(now().running)now().dirty=true;
        canvas->update();refreshMetrics();
    });
    penLayoutChoice=combo();
    penLayoutChoice->setSizePolicy(QSizePolicy::Ignored,QSizePolicy::Fixed);
    penLayoutChoice->setMinimumWidth(1);
    penLayoutChoice->setMinimumHeight(30);
    penLayoutChoice->setStyleSheet("font-size:12px;");
    penLayoutChoice->setAccessibleName(L("Physical pen layout","تجهيزات القلم الفعلي"));
    penLayoutChoice->setToolTip(L("Use the supplied pen or choose the physical layout. Saved for this device and model. Auto clears it.",
        "اختيارك هيتحفظ للجهاز والموديل ده. اختار تلقائي لإلغاء التخصيص."));
    penLayoutChoice->addItems({L("Auto · supplied pen","تلقائي · القلم المرفق"),L("Nib only","سن فقط"),
        L("1 switch","زر واحد"),L("2 switches","زرّين"),L("3 switches","٣ أزرار"),
        L("Nib + eraser","سن وممحاة"),L("1 switch + eraser","زر وممحاة"),
        L("2 switches + eraser","زرّين وممحاة"),L("3 switches + eraser","٣ أزرار وممحاة")});
    connect(penLayoutChoice,QOverload<int>::of(&QComboBox::activated),this,[this](int i){
        if(i<0||i>8||now().task!=PenKeys||i-1==now().penOverride)return;
        auto &state=now();const auto key=penSetting(state.identity,state.model);
        if(!key.isEmpty()){
            if(i==0)pref.remove(key);else pref.setValue(key,i-1);
        }
        state.penOverride=i-1;state.clearPenMarks();previewIndex=-1;
        if(!now().id.isEmpty())now().dirty=true;
        refresh();
    });
    sc->insertWidget(sc->indexOf(instruction),penLayoutChoice);
    example=new MotionGuide;
    sc->removeWidget(graph);
    coachVisual=new QStackedWidget;
    coachVisual->setSizePolicy(QSizePolicy::Ignored,QSizePolicy::Fixed);
    coachVisual->setFixedHeight(78);
    coachVisual->addWidget(example);coachVisual->addWidget(graph);
    previewIndex=-1;
    previewTools=new QWidget;
    auto previewRow=new QHBoxLayout(previewTools);
    previewRow->setSpacing(3);previewRow->setContentsMargins(0,0,0,0);
    previewBack=btn("",[this]{inspectGuide(-1);});
    previewForward=btn("",[this]{inspectGuide(1);});
    previewLive=btn("",[this]{inspectGuide(0);});
    ui::adorn(previewBack,ar?ui::Next:ui::Previous,teal(),15);
    ui::adorn(previewForward,ar?ui::Previous:ui::Next,teal(),15);
    previewBack->setToolTip(L("Preview previous movement","اعرض الحركة اللي فاتت"));
    previewForward->setToolTip(L("Preview next movement","اعرض الحركة الجاية"));
    previewLive->setToolTip(L("Follow live readings. Preview never changes your score.",
        "تابع القراءات المباشرة. تجربة الشرح مش بتغير نتيجة الفحص."));
    for(auto b:{previewBack,previewLive,previewForward}){
        b->setAccessibleName(b->toolTip());
        b->setStyleSheet("font-size:11px;padding:0 1px;border-radius:7px");
        b->setFixedHeight(26);
        if(b!=previewLive)b->setFixedWidth(27);
        else b->setSizePolicy(QSizePolicy::Ignored,QSizePolicy::Fixed);
        previewRow->addWidget(b,b==previewLive?1:0);
    }
    directions=label("",12);fix(directions);directions->setTextFormat(Qt::RichText);
    directions->setWordWrap(true);
    tryPen=btn(L("Test pen switches","اختبر أزرار القلم"),[this]{selectTask(PenKeys);});
    tracePen=btn(L("Check pen dropouts","اختبار تقطيع القلم"),[this]{
        selectTask(Dropouts);tasks->scrollToItem(tasks->item(Dropouts));
    });
    shortRow=btn(L("Mark missing edge","سجّل طرف ناقص"),[this]{
        auto &s=now();
        if(s.running&&s.task==Dropouts&&s.continuity.finishRow(true)){
            s.dirty=true;canvas->invalidate();refreshMetrics();
        }
    });
    shortRow->setToolTip(L("Only if the pen cannot reach the arrow. Missing cells stay marked for review.",
                           "لو القلم مش قادر يوصل للسهم. الخلايا الناقصة هتفضل ظاهرة للمراجعة."));
    comparePen=btn(L("Start with pen B","ابدأ بالقلم التاني"),[this]{
        auto &s=now();
        if(s.running && s.task==Dropouts && s.continuity.compare()){
            s.endStroke();s.dirty=true;canvas->invalidate();refreshMetrics();
        }
    });
    comparePen->setToolTip(L("Swap to a known-good compatible pen on this same tablet first.",
                             "بدّل لقلم متوافق وسليم على نفس التابلت قبل الضغط."));
    helpDriver=btn(L("Driver && signals","التعريف والإشارات"),[this]{go(4);});
    vendorQuick=btn("",[this]{openDriverPage(activeDriverHints().website);});
    checkLayout=btn("",[this]{toggleLayoutCheck();});
    for(auto b:{comparePen,tracePen,checkLayout,vendorQuick,helpDriver,shortRow}){
        b->setStyleSheet("font-size:12px;padding:2px 3px");b->setMinimumHeight(30);
        sc->insertWidget(sc->indexOf(instruction),b);
    }
    tryPen->setStyleSheet("font-size:12px;padding:0 3px");
    for(QWidget *w:{static_cast<QWidget*>(density),static_cast<QWidget*>(coachVisual),previewTools,
                    static_cast<QWidget*>(directions),static_cast<QWidget*>(tryPen)})
        sc->insertWidget(sc->indexOf(instruction),w);
    createManual(sc);
    // Extra height belongs below the panel, never between live readings.
    sc->addStretch(1);
}
void toggleLayoutCheck(){
    auto &a=now();const auto m=model();
    if(!a.running||a.task!=Controls||a.ambig||!a.panel.eligible)return;
    if(a.panel.testing)a.panel.cancel();
    else{
        const bool shortcut=a.shortcutTransitions>0 && !a.hardwareTransitions && m.keys>0;
        if(!a.down.isEmpty())return;
        a.panel.start(shortcut);a.dirty=true;
    }
    canvas->update();refreshMetrics();
}
void guideStatus(){
    if(!howTo)return;
    const bool compact=width()-side->width()<850;
    const bool on=howTo->isChecked();
    const auto state=!on?L("Off","متوقف"):detailsOpen?L("Hidden","مخفي"):L("On","شغّال");
    const auto name=(compact?L("Guide","الشرح"):L("How to test","طريقة الفحص"))+" · "+state;
    if(howTo->text()==name)return;
    howTo->setText(name);howTo->setAccessibleName(name);
    const S color=on&&!detailsOpen?successInk():muted();
    howTo->setStyleSheet("QPushButton{font-size:12px;font-weight:600;padding:0 8px;border:1px solid "+color+
        ";border-radius:7px;color:"+color+";background:"+(on&&!detailsOpen?wash():card())+"}");
    ui::adorn(howTo,on&&!detailsOpen?ui::Success:ui::Play,color,15);
    howTo->setToolTip(on&&!detailsOpen?L("Hide the guide. Testing will continue.","إخفاء الشرح مع استمرار الفحص."):
        L("Show instructions. Start the test separately.","اعرض الخطوات. ابدأ الفحص من زر البدء."));
}
void updateCoach(const Session &a,const Model &m){
    guideStatus();
    const bool trialActive=a.probe.trial.id>=0;
    const bool drawing=a.task==Draw&&!trialActive;
    updateManual(a,m);
    gridTools[0]->setVisible(drawing&&a.running&&!a.strokes.isEmpty());
    gridTools[0]->setEnabled(drawing&&a.running&&!a.strokes.isEmpty());
    gridTools[1]->setVisible(!trialActive&&(drawing||a.task==Coverage));
    gridTools[1]->setEnabled(devices.contains(active)&&!m.remote());
    gridTools[2]->setVisible(!simpleMode&&(devices.contains(active)||!a.id.isEmpty()));
    gridTools[3]->setVisible(!a.id.isEmpty());
    gridTools[2]->setEnabled(devices.contains(active)||!a.id.isEmpty());
    gridTools[3]->setEnabled(!a.id.isEmpty());
    gridTools[4]->setVisible(devices.contains(active)&&a.task!=Photo&&a.task!=Controls&&a.task!=PenKeys&&!m.remote());
    gridTools[4]->setEnabled(devices.contains(active));
    syncGuard(a,m);
    const bool show=howTo->isChecked() && !detailsOpen;
    const bool relevant=Session::applicable(a.task,m);
    const bool noKeys=a.task==Controls && !relevant;
    if(lessonTask!=a.task||lessonDevice!=active||!show){
        previewIndex=-1;lessonTask=a.task;lessonDevice=active;
    }
    penLayoutChoice->setVisible(!trialActive&&a.task==PenKeys&&relevant&&!detailsOpen);
    if(a.task==PenKeys){
        int layout=cat.get(a.model).penLayout();
        S text=L("Auto · ","تلقائي · ")+(penlayout::valid(layout)?penLayoutChoice->itemText(layout+1):L("Choose layout","حدّد شكل القلم"));
        if(penLayoutChoice->itemText(0)!=text)penLayoutChoice->setItemText(0,text);
    }
    if(penLayoutChoice->currentIndex()!=a.penOverride+1){
        QSignalBlocker block(penLayoutChoice);penLayoutChoice->setCurrentIndex(a.penOverride+1);
    }
    const bool illustrated=show && relevant && !(a.task==Dropouts&&a.continuity.done());
    if(!illustrated)previewIndex=-1;
    const bool checkingRow=a.task==Dropouts&&a.running&&!detailsOpen&&!a.continuity.done();
    shortRow->setVisible(checkingRow);
    shortRow->setEnabled(checkingRow&&a.continuity.canFinishShort()&&(a.continuity.lift||a.continuity.stale()));
    tracePen->setVisible(!trialActive&&(a.task==Draw||a.task==Rate||a.task==Coverage)&&!detailsOpen&&!m.remote()&&!active.isEmpty());
    comparePen->setVisible(a.task==Dropouts&&a.running&&a.continuity.done()&&!a.continuity.comparing&&!detailsOpen);
    const bool canGuide=!trialActive && a.running && a.task==Controls && relevant && !detailsOpen && a.panel.eligible;
    checkLayout->setVisible(canGuide);
    if(canGuide){
        const auto &g=a.panel;
        checkLayout->setEnabled(g.testing||a.down.isEmpty());
        const bool shortcuts=a.shortcutTransitions&&!a.hardwareTransitions&&m.keys;
        checkLayout->setText(g.testing?L("Stop position check","إيقاف التحقق"):
            shortcuts?L("Check shortcuts","تجربة الاختصارات"):
            g.verified||g.failed?L("Recheck positions","إعادة فحص المواضع"):L("Check positions","تحقّق من المواضع"));
        checkLayout->setToolTip(L("Follow the blue ring twice. Shortcut previews last until focus changes.",
                                 "اتبع الدائرة الزرقاء في جولتين. معاينة الاختصارات مؤقتة وتنتهي بمغادرة الفحص."));
    }
    helpDriver->setVisible(!detailsOpen&&!active.isEmpty()&&relevant&&
        (a.task==Controls || (!m.remote()&&(a.identity.driverProblem||(!a.identity.ink&&!a.identity.direct)))));
    const bool showText=(show||(!detailsOpen&&!relevant)) && !(a.task==Dropouts&&a.continuity.done());
    directions->setVisible(showText);
    instruction->setVisible(!detailsOpen && !show && relevant);
    tryPen->setVisible(noKeys && !m.remote() && Session::applicable(PenKeys,m));
    for(auto *label:{source,pressure,delta,summary})label->setVisible(!noKeys);
    pressureNote->setVisible(!detailsOpen&&!noKeys);
    if(trialActive&&!show)instruction->setText(inspection::lesson(a.probe.trial.id));
    if(!trialActive&&!show&&relevant&&a.task==PenKeys)instruction->setText(m.thirdSwitch()?
        L("Tap the nib, then try each of the three switches.","المس بالسن وجرّب الأزرار الثلاثة."):
        L("Tap the nib, then test the available switches.","المس بالسن وجرّب الأزرار الموجودة."));
    if(a.probe.trial.id>=0&&illustrated){
        const auto &trial=a.probe.trial;
        previewTools->hide();coachVisual->hide();
        auto html="<b>1</b>  "+escape(inspection::prepare(trial.id))+"<br><b>2</b>  "+escape(inspection::lesson(trial.id))+
            "<br><b>3</b>  "+escape(trial.complete()?inspection::meaning(trial.id,trial.alerts>0):trial.feedback())+
            "<br><br><b>"+L("Live   ","مباشر   ")+inspection::progressText(trial)+"</b><br>"+
            L("Flags   ","ملاحظات   ")+n(trial.alerts);
        if(trial.lowest!=INT_MAX)html+="<br>"+L("Minimum   ","أقل ضغط   ")+n(trial.lowest)+"<br>"+L("Peak   ","أعلى ضغط   ")+n(trial.highest);
        if(trial.id==inspection::Freeze)html+="<br>"+L("Longest gap   ","أطول فجوة   ")+QChar(0x2066)+n(trial.highest)+" ms"+QChar(0x2069);
        if(directions->text()!=html)directions->setText(html);
        return;
    }
    if(!directions->isHidden()){
        auto lesson=instructionsFor(a,m);
        QStringList rows;
        lessonCount=lesson.size();
        int target=0;
        while(target<lessonCount&&lesson[target].recorded)++target;
        if(target==lessonCount)target=qMax(0,lessonCount-1);
        if(a.task==PenKeys&&a.penSelected&&m.knownPen()&&a.running)
            target=qMin(lessonCount-1,a.penFocus==4?m.penSides()+1:a.penFocus);
        if(lessonCurrent!=target || previewIndex>=lessonCount)previewIndex=-1;
        lessonCurrent=target;
        if(previewIndex>=0)target=previewIndex;
        const S count=n(target+1)+"/"+n(lessonCount);
        const S tracking=previewIndex<0?(a.running?L("Live ","مباشر "):L("Guide ","شرح "))+count:L("Resume ","متابعة ")+count;
        if(previewLive->text()!=tracking)previewLive->setText(tracking);
        if(previewIndex<0){
            auto lead=!a.running?L("Press Start to record","اضغط بدء الفحص للتسجيل"):
                a.complete(a.task,m)?L("Recorded • review or continue","اتسجّل • راجع أو كمّل"):
                L("Now  ","دلوقتي  ")+count;
            rows.append("<div style='color:"+teal()+"'><b>"+lead+"</b></div>");
        }
        if(previewIndex>=0)rows.append("<div style='color:"+teal()+"'><b>"+L("Example only","شرح الحركة فقط")+"</b></div>");
        for(int j=0;j<lesson.size();j++){
            bool done=lesson[j].recorded;
            bool current=target==j && (previewIndex>=0||!done);
            auto color=current?ink():done?successInk():muted();
            S marker=done?S("✓ ")+n(j+1):n(j+1);
            rows.append("<div style='margin-bottom:4px;color:"+color+"'>"+
                (current?"<b>":"")+marker+"&nbsp; "+escape(lesson[j].text)+(current?"</b>":"")+"</div>");
        }
        auto text="<div dir='"+S(ar?"rtl":"ltr")+"'>"+rows.join("")+"</div>";
        if(directions->text()!=text)directions->setText(text);
        if(a.task==PenKeys){
            int buttons=qMax(0,m.penSides());
            example->setProperty("buttons",buttons);
            example->setProperty("tail",m.hasTail());
            if(target>buttons&&m.hasTail())target=4;
        }
        example->setProperty("penTap",m.penTap());
        example->follow(a.task,target);
    }
    previewTools->setVisible(illustrated&&lessonCount>1);
    const bool drawExample=illustrated && (!a.complete(a.task,m)||previewIndex>=0||a.task==Photo||a.task==Palm);
    const bool plot=pref.value("showGraph",true).toBool()&&!detailsOpen&&relevant&&a.task!=Dropouts&&a.task!=Photo&&a.task!=Palm;
    coachVisual->setVisible(drawExample||plot);
    if(drawExample)coachVisual->setCurrentWidget(example);
    else if(plot){
        coachVisual->setCurrentWidget(graph);
        graph->trace=a.task==Curve?a.curveTrace:a.curve;
        graph->update();
    }
}
