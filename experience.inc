// Simple and Advanced share the same physical measurements, sessions and history.
bool simpleMode=false,simpleReview=false;
QWidget *modeSwitch=nullptr,*simpleStrip=nullptr,*simpleSummary=nullptr,*simpleCenter=nullptr;
QPushButton *useSimple=nullptr,*useAdvanced=nullptr,*summaryClose=nullptr;
QLabel *simpleHeading=nullptr,*summaryTitle=nullptr,*summaryDetails=nullptr,*simpleHint=nullptr;
QMap<int,QPushButton*> stepButtons,summaryButtons;
QMap<int,QLabel*> stepStates;
S summaryOwner;
static bool quickTask(int id){
    return id==Pressure||id==PenKeys||id==Draw||id==Coverage||id==Controls;
}
static S shortName(int id){
    switch(id){
    case Pressure:return L("Pressure","الضغط");
    case PenKeys:return L("Pen buttons","أزرار القلم");
    case Draw:return L("Drawing","الرسم");
    case Coverage:return L("Surface","السطح");
    default:return L("Tablet keys","أزرار الجهاز");
    }
}
void applyExperience(){
    bool prior=simpleMode;
    simpleMode=pref.value("experience",1).toInt()==0;
    if(!simpleMode||prior!=simpleMode){simpleReview=false;summaryOwner.clear();}
    if(simpleMode!=prior && wt){wintab.close();wt=false;now().running=false;now().endStroke();}
    if(!simpleMode)return;
    if(page!=0&&page!=1&&page!=2&&page!=3&&page!=8&&page!=5&&page!=6)page=0;
    if(settingsSection!=0&&prior!=simpleMode)settingsSection=0;
    detailsOpen=false;previewIndex=-1;
    for(auto &s:sessions){
        if(s.probe.trial.id>=0){s.probe.finish();s.running=false;s.endStroke();}
        if(s.panel.testing)s.panel.cancel();
        if(!quickTask(s.task))s.changeTask(Pressure);
    }
}
void makeModeSwitch(QVBoxLayout *box){
    modeSwitch=new QWidget;modeSwitch->setObjectName("interfaceMode");
    auto line=new QHBoxLayout(modeSwitch);line->setContentsMargins(3,3,3,3);line->setSpacing(1);
    auto group=new QButtonGroup(modeSwitch);
    for(int i=0;i<2;++i){
        auto b=btn(i?L("Advanced","متقدم"):L("Simple","مبسّط"),[this,i]{
            if(simpleMode==(i==0))return;
            // Never commit unrelated settings when switching modes.
            if(page==5&&pendingMode&&pendingMode(i)){
                (simpleMode?useSimple:useAdvanced)->setChecked(true);
                return;
            }
            pref.setValue("experience",i);pref.sync();
            rebuild();
        });
        b->setObjectName(i?"advancedMode":"simpleMode");
        b->setAccessibleName(b->text());b->setToolTip(i?L("Advanced · All tests, tools and reports","متقدم · كل الاختبارات والأدوات والتقارير"):
            L("Simple · Guided checks for everyday use","مبسّط · فحوصات أساسية خطوة بخطوة"));
        b->setCheckable(true);b->setChecked((i==0)==simpleMode);group->addButton(b);
        b->setSizePolicy(QSizePolicy::Ignored,QSizePolicy::Fixed);b->setFixedHeight(29);
        b->setStyleSheet("QPushButton{background:transparent;color:#c2c6db;border:0;padding:0 1px;font-size:12px;border-radius:6px;}"
            "QPushButton:hover{background:#353947;color:white}QPushButton:checked{background:#216c73;color:white;font-weight:600}");
        line->addWidget(b,1);
        if(i)useAdvanced=b;else useSimple=b;
    }
    modeSwitch->setAttribute(Qt::WA_StyledBackground);
    modeSwitch->setStyleSheet("QWidget#interfaceMode{background:#262834;border-radius:8px;}");
    box->addWidget(modeSwitch);
}
void compactModeSwitch(){
    if(!modeSwitch)return;
    for(auto b:{useSimple,useAdvanced}){
        b->setVisible(!fold||!b->isChecked());
        b->setText(fold?S():b->accessibleName());
        b->setIcon(fold?ui::icon(b==useSimple?ui::Play:ui::Grid,"#cbd0ff"):QIcon());
    }
}
void openSummary(){
    if(focusMode)full(false);
    auto &a=now();
    if(a.id.isEmpty())return;
    if(a.running)beginEnd(false);
    simpleReview=true;summaryOwner=active;refresh();
}
void showSimpleTask(int id,bool resume){
    if(!quickTask(id)||!Session::applicable(id,model()))return;
    simpleReview=false;selectTask(id);
    if(resume&&!now().running&&devices.contains(active))beginEnd(false);
}
void simpleWidgets(QLabel *heading,QPushButton *choose,QPushButton *infoButton){
    stepButtons.clear();stepStates.clear();summaryButtons.clear();
    if(!simpleMode)return;
    simpleHeading=heading;heading->setText(L("Check your tablet","افحص جهازك"));
    choose->show();infoButton->hide();rail->hide();usbShortcut->hide();howTo->hide();
    howTo->setChecked(true);
    auto strip=simpleStrip=new QWidget;
    auto steps=new QHBoxLayout(strip);steps->setSpacing(6);steps->setContentsMargins(0,0,0,0);
    body->insertWidget(2,strip);
    simpleCenter=canvas->parentWidget();
    auto rowBox=qobject_cast<QHBoxLayout*>(body->itemAt(body->indexOf(trialRow)+1)->layout());
    auto summaryCard=frame();simpleSummary=summaryCard;summaryCard->hide();
    rowBox->addWidget(summaryCard,1);
    auto v=col(summaryCard,16);v->setSpacing(8);
    summaryTitle=label("",19,ink(),600);summaryTitle->setWordWrap(true);v->addWidget(summaryTitle);
    summaryDetails=label("",13,muted());summaryDetails->setWordWrap(true);v->addWidget(summaryDetails);
    auto list=new QScrollArea;list->setFrameShape(QFrame::NoFrame);list->setWidgetResizable(true);
    list->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    auto group=new QWidget;list->setWidget(group);v->addWidget(list,1);
    auto rows=col(group,0);rows->setSpacing(6);
    for(int id:{Pressure,PenKeys,Draw,Coverage,Controls}){
        auto b=btn(shortName(id),[this,id]{showSimpleTask(id,simpleReview);});
        b->setAccessibleName(shortName(id));b->setObjectName("simpleStep"+n(id));
        b->setSizePolicy(QSizePolicy::Ignored,QSizePolicy::Fixed);b->setFixedHeight(40);
        b->setCheckable(true);b->setToolTip(taskHint(id));
        b->setStyleSheet("QPushButton{padding:1px 2px;font-size:13px;font-weight:500;border-radius:8px;border:1px solid "+edge()+";background:"+card()+";color:"+ink()+";}"
            "QPushButton:checked{color:"+teal()+";border:1px solid "+teal()+";background:"+wash()+";font-weight:600}QPushButton:hover{background:"+wash()+"}");
        stepButtons[id]=b;steps->addWidget(b,1);
        auto line=frame();rows->addWidget(line);auto h=new QHBoxLayout(line);h->setContentsMargins(10,5,10,5);
        auto name=label(shortName(id),14,ink(),600);h->addWidget(name,2);
        auto note=stepStates[id]=label("",13,muted());note->setWordWrap(true);h->addWidget(note,4);
        auto test=summaryButtons[id]=btn(L("Check","اختبر"),[this,id]{showSimpleTask(id,true);});
        test->setAccessibleName(L("Check ","اختبر ")+shortName(id));h->addWidget(test);
    }
    rows->addStretch();
    summaryClose=btn(L("Back to tests","رجوع للفحص"),[this]{simpleReview=false;refresh();});
    auto bottom=static_cast<QHBoxLayout*>(body->itemAt(body->count()-1)->layout());
    bottom->insertWidget(0,summaryClose);
    auto sideCol=static_cast<QVBoxLayout*>(serial->parentWidget()->layout());
    simpleHint=label("",14,ink(),500);simpleHint->setWordWrap(true);fix(simpleHint);
    simpleHint->setObjectName("simpleInstruction");
    drawingCol->insertWidget(drawingCol->indexOf(canvas),simpleHint);
    simpleHint->setStyleSheet("font-size:15px;font-weight:600;padding:6px 10px;background:"+wash()+";color:"+ink()+";border-radius:8px;");
    panelScroll->widget()->setMinimumHeight(0);
    gridTools[3]->setText(L("Summary","الملخّص"));
    gridTools[3]->setProperty("caption",gridTools[3]->text());
}
void simpleReadout(const Model &m){
    auto &a=now();
    const bool live=devices.contains(active);
    if(!live||summaryOwner!=active||a.id.isEmpty())simpleReview=false;
    int total=0,done=0;
    for(auto it=stepButtons.cbegin();it!=stepButtons.cend();++it){
        int id=it.key();auto button=it.value();
        bool applicable=Session::applicable(id,m);
        button->setVisible(applicable);stepStates[id]->parentWidget()->setVisible(applicable);
        if(!applicable)continue;
        ++total;
        bool complete=a.complete(id,m);
        bool fault=a.markedFault(id);
        bool byHand=a.manualDone(id,m);
        bool uncertain=a.manualReview(id,m)||(id==PenKeys&&a.penMismatch(m));
        bool checked=complete&&!fault&&!uncertain;
        done+=checked||byHand;
        button->setChecked(!simpleReview&&a.task==id);
        int style=fault?4:byHand&&!checked?5:checked?3:a.task==id?2:1;
        if(button->property("stateId").toInt()!=style){
            button->setProperty("stateId",style);
            button->setIcon(ui::icon(fault?int(ui::Cross):checked?int(ui::Success):byHand?int(ui::Report):id,
                fault?alert():checked?successInk():a.task==id?teal():muted()));
        }
        if(simpleReview){
            auto note=stepStates[id];
            note->setText(fault?L("Fault marked manually","عطل مسجّل يدويًا"):byHand?L("Manually checked","تم التأكيد يدويًا"):
                uncertain?L("Needs confirmation","محتاج تأكيد"):
                checked?L("Response recorded","تم تسجيل الاستجابة"):a.progress(id,m)>0?L("Incomplete","غير مكتمل"):
                id==Controls&&a.unplaced?L("Shortcut received. Check the key manually.","وصل اختصار. راجع الزر يدويًا."):L("No result yet","لسه مفيش نتيجة"));
            note->setStyleSheet("background:transparent;font-size:13px;color:"+(fault?alert():checked?successInk():muted())+";");
        }
    }
    simpleSummary->setVisible(simpleReview);simpleCenter->setVisible(!simpleReview);
    simpleStrip->setVisible(live&&!simpleReview&&total>1);
    panelScroll->setVisible(live&&!simpleReview);
    summaryClose->setVisible(simpleReview);
    start->setVisible(live&&!simpleReview);
    saveBtn->setVisible(simpleReview);
    newTest->setVisible(!a.running&&!a.id.isEmpty()&&live);
    counter->setVisible(live&&!simpleReview&&!a.id.isEmpty());counter->setText(fraction(done,total)+L(" recorded"," اتسجّلوا"));
    simpleHeading->setText(simpleReview?L("Your results","نتيجة الفحص"):L("Check your tablet","افحص جهازك"));
    if(simpleReview){
        summaryTitle->setText(L("Checks recorded   ","الاختبارات المسجّلة   ")+fraction(done,total));
        summaryDetails->setText(savedClock.isValid()&&!a.dirty?L("Saved. Open History to read the report.","اتحفظ التقرير. افتح السجل لمراجعته."):
          L("Choose Check to repeat any step. Missing readings alone do not prove a fault.",
            "تقدر تعيد أي اختبار من هنا. غياب القراءة لوحده ما يثبتش وجود عطل."));
        return;
    }
    mode->hide();grip->hide();density->hide();serial->hide();meter->hide();
    vendorQuick->hide();checkLayout->hide();helpDriver->hide();tracePen->hide();tryPen->hide();
    gridTools[1]->hide();gridTools[2]->hide();gridTools[3]->setVisible(!a.id.isEmpty());
    if(!a.running)gridTools[4]->hide();
    simpleHint->setVisible(live&&!simpleReview);
    if(!live){
        subtitle->setText(L("Getting started","البداية"));guideWidget->setVisible(!lastInterrupted.isEmpty()||!pendingReports.isEmpty());
        return;
    }
    guideWidget->setVisible(a.running);
    taskTitle->setText(a.running?L("What to do now","اعمل إيه دلوقتي؟"):shortName(a.task));
    subtitle->setText(a.running?shortName(a.task):deviceList->currentText());
    auto lesson=instructionsFor(a,m);
    S prompt;
    for(const auto &line:lesson)if(!line.recorded){prompt=line.text;break;}
    if(prompt.isEmpty())prompt=taskHint(a.task);
    bool complete=a.complete(a.task,m);
    if(!a.running){
        prompt=a.id.isEmpty()?L("Press Start test, then follow the example.","اضغط «بدء الفحص» واتبع الحركة في الرسم."):
            L("Press Resume to continue, or open Summary to review your checks.","اضغط «استكمال» أو افتح «الملخّص» لمراجعة الفحص.");
        if(a.ambig)prompt+=L(" Use Change model to confirm the code."," اضغط «تغيير الموديل» لتأكيد الكود.");
        else if(a.identity.driverProblem)prompt+=L(" Check the driver in Advanced mode."," راجع التعريف في الوضع المتقدم.");
    }else if(complete){
        prompt=visibleIndex(a.task+1,1)<0?L("Reading recorded. Review your results.","القراءة اتسجّلت. راجع النتيجة."):
            L("Reading recorded. Choose Next.","القراءة اتسجّلت. اضغط «التالي».");
    }
    if(a.running&&a.manualDone(a.task,m))prompt=L("Manual check complete. Continue to review.","اكتمل التأكيد اليدوي. كمّل لمراجعة النتيجة.");
    else if(a.running&&a.task==PenKeys&&a.unassignedSeen&&!a.side2)
        prompt=L("Side signal detected without a number. Choose the switch you used and confirm.","وصلت إشارة جانبية من غير رقم. حدّد الزر اللي ضغطته وأكّد النتيجة.");
    else if(a.running&&a.task==PenKeys&&a.penSelected&&m.knownPen()){
        const int step=a.penFocus==4?m.penSides()+1:a.penFocus;
        if(step<lesson.size())prompt=lesson[step].text;
    }
    else if(a.running&&a.task==PenKeys&&a.eraseModeSeen&&!a.side2)
        prompt=L("Which part did you use? Select it above.","اختار فوق الزر أو الاستيكة اللي جرّبتها.");
    else if(a.running&&(a.task==PenKeys||a.task==Controls)&&!a.marksFor(a.task).isEmpty())
        prompt=L("Try the selected control, then choose Works or Fault.","جرّب العنصر المختار واضغط «سليم» أو «فيه عطل».");
    simpleHint->setText(prompt);
    if(a.running){
        auto line=complete?L("Response recorded","تم تسجيل الاستجابة"):
            a.task==Controls&&a.unplaced?L("Unknown key. Use the manual check.","الزر مش معروف. استخدم التأكيد اليدوي."):
            a.task==Coverage?fraction(a.gridHits().size(),a.gridSize())+L(" cells"," مربع"):L("Follow the example","اتبع الرسم");
        if((a.task==Controls||a.task==PenKeys)&&!a.marksFor(a.task).isEmpty())
            line=L("Manual check   ","تأكيد يدوي   ")+fraction(a.marksFor(a.task).size(),a.manualTotal(a.task,m));
        if(a.markedFault(a.task))line=L("Fault marked manually","عطل مسجّل يدويًا");
        tips->setText(line);tips->setToolTip(line);
    }
    directions->hide();previewTools->hide();instruction->hide();state->hide();guardButton->hide();
    auto showPressure=a.running&&a.task==Pressure;
    pressure->setVisible(showPressure);source->setVisible(showPressure);
    if(showPressure){
        source->setText(L("Current pressure","الضغط الحالي"));
        pressure->setText(a.current>=0&&a.max>a.low?n(qBound(0,qRound(100.*(a.current-a.low)/(a.max-a.low)),100))+"%":na());
    }
    if(a.task==PenKeys)penLayoutChoice->setVisible(true);
    delta->hide();summary->hide();pressureNote->hide();verdict->hide();
    coachVisual->setVisible(!complete&&a.task!=Controls&&!a.manualDone(a.task,m));
    if(!complete)coachVisual->setCurrentWidget(example);
}
