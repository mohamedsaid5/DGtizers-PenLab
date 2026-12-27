// A technician's observation is never a substitute for a hardware report.
// Positive ids 1..64 are keys, 101..116 and 201..216 are the two dial directions.
QWidget *manualBox=nullptr;
QComboBox *manualControl=nullptr;
QPushButton *manualGood=nullptr,*manualBad=nullptr,*manualUndo=nullptr;
QLabel *manualHint=nullptr,*manualCount=nullptr;
S manualOwner;
int manualLayout=-2;
QMap<int,int> displayedMarks;
static S controlCaption(int id){
    if(id>200)return L("Dial ","بكرة ")+n(id-200)+"  ↺";
    if(id>100)return L("Dial ","بكرة ")+n(id-100)+"  ↻";
    return L("Key ","زر ")+n(id);
}
void setManual(int status){
    auto &s=now();
    if(!s.running||s.task!=Controls||s.panel.testing||s.probe.trial.id>=0||
       !devices.contains(active)||active!=manualOwner||manualControl->currentIndex()<0)return;
    const int id=manualControl->currentData().toInt();
    if(!id)return;
    if(status)s.operatorMarks[id]=status;
    else s.operatorMarks.remove(id);
    s.dirty=true;
    refreshMetrics();canvas->update();
}
void createManual(QVBoxLayout *parent){
    manualOwner.clear();manualLayout=-2;
    manualBox=frame();manualBox->setObjectName("manualBox");
    auto v=col(manualBox,7);v->setSpacing(5);
    manualCount=label("",12,teal(),600);manualCount->setWordWrap(true);fix(manualCount);v->addWidget(manualCount);
    manualControl=combo();manualControl->setObjectName("manualControl");manualControl->setMinimumWidth(1);
    manualControl->setAccessibleName(L("Select a control to confirm","اختار عنصر للتأكيد اليدوي"));
    manualControl->setSizePolicy(QSizePolicy::Ignored,QSizePolicy::Fixed);v->addWidget(manualControl);
    auto actions=row(v);actions->setSpacing(3);
    manualGood=btn(L("Works","سليم"),[this]{setManual(1);},"accept");
    manualBad=btn(L("Fault","عطل"),[this]{setManual(-1);},"dispute");
    manualUndo=btn("↶",[this]{setManual(0);});
    manualUndo->setToolTip(L("Clear this manual decision","امسح تأكيد العنصر ده"));
    manualUndo->setAccessibleName(manualUndo->toolTip());manualUndo->setFixedWidth(27);
    for(auto b:{manualGood,manualBad,manualUndo}){
        if(b!=manualUndo){b->setCheckable(true);b->setSizePolicy(QSizePolicy::Ignored,QSizePolicy::Fixed);}
        b->setMinimumHeight(28);b->setStyleSheet("padding:0 2px;font-size:12px;");
        actions->addWidget(b,b==manualUndo?0:1);
    }
    manualHint=label("",12,muted());manualHint->setWordWrap(true);fix(manualHint);v->addWidget(manualHint);
    parent->insertWidget(1,manualBox);manualBox->hide();
    connect(manualControl,QOverload<int>::of(&QComboBox::currentIndexChanged),this,[this](int i){
        if(i<0||manualOwner!=active||!prepared)return;
        now().operatorFocus=manualControl->currentData().toInt();updateManual(now(),model());canvas->update();
    });
}
void updateManual(const Session &s,const Model &m){
    const bool visible=s.running&&s.task==Controls&&s.probe.trial.id<0&&!detailsOpen&&
        devices.contains(active)&&Session::applicable(Controls,m)&&!s.panel.testing;
    manualBox->setVisible(visible);
    if(!visible)return;
    QSignalBlocker block(manualControl);
    const bool repopulate=manualOwner!=active||manualLayout!=m.id||!manualControl->count();
    if(repopulate){
        manualControl->clear();manualOwner=active;manualLayout=m.id;
        auto add=[&](int id){manualControl->addItem(controlCaption(id),id);};
        bool unknown=m.keys<=0&&m.dials<=0;
        for(int i=1;i<=(unknown?64:qMin(64,m.keys));i++)add(i);
        for(int i=1;i<=(unknown?16:qMin(16,m.dials));i++){add(i+100);add(i+200);}
    }
    manualControl->setCurrentIndex(qMax(0,manualControl->findData(s.operatorFocus)));
    if(repopulate||displayedMarks!=s.operatorMarks){
        displayedMarks=s.operatorMarks;
        int good=0,bad=0;
        for(int i=0;i<manualControl->count();++i){
            int code=manualControl->itemData(i).toInt(),mark=displayedMarks.value(code);
            good+=mark>0;bad+=mark<0;
            auto caption=controlCaption(code)+(mark>0?L("  ✓ Works","  ✓ سليم"):mark<0?L("  × Fault","  × عطل"):S());
            if(manualControl->itemText(i)!=caption)manualControl->setItemText(i,caption);
        }
        manualCount->setText(L("Manual check","تأكيد يدوي")+"    ✓ "+n(good)+"   × "+n(bad));
    }
    const int id=manualControl->currentData().toInt(),state=s.operatorMarks.value(id);
    manualGood->setChecked(state>0);manualBad->setChecked(state<0);manualUndo->setEnabled(state!=0);
    manualHint->setText(state?L("Saved as your observation. Choose another control or undo.","اتسجّل كتأكيد منك. اختار عنصر تاني أو تراجع."):
        !s.lastSignalMapped&&s.unplaced?L("Signal without a position. Choose the key you tested and confirm its action.","الإشارة من غير مكان. اختار الزر اللي جرّبته وأكّد استجابته."):
        L("Test the selected control. Mark only what you verified. Manual marks stay separate.","جرّب العنصر المختار وسجّل اللي اتأكدت منه. التأكيد اليدوي منفصل."));
}
