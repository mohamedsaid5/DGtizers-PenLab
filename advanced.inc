// Keep the name, progress and selection of each exercise independent from the
// lower-level canvas that supplies its pen or panel data.
QPushButton *advancedSwitch=nullptr;
QListWidget *advancedList=nullptr;
void makeAdvanced(QVBoxLayout *column){
    advancedSwitch=btn(L("Advanced tests","اختبارات متقدمة"),[this]{browseExercises();},"scope");
    advancedSwitch->setObjectName("scope");
    advancedSwitch->setAccessibleName(L("Advanced tests","الاختبارات المتقدمة"));
    advancedSwitch->setCheckable(true);advancedSwitch->setFixedHeight(28);
    advancedSwitch->setSizePolicy(QSizePolicy::Ignored,QSizePolicy::Fixed);
    column->addWidget(advancedSwitch);
    advancedList=new QListWidget;advancedList->setObjectName("exerciseList");
    advancedList->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    advancedList->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
    advancedList->setMinimumWidth(1);advancedList->setSizePolicy(QSizePolicy::Ignored,QSizePolicy::Expanding);
    advancedList->setStyleSheet("QListWidget{background:transparent;border:none;padding:0}QScrollBar:vertical{width:7px;}");
    advancedList->setItemDelegate(new ui::TestRows(advancedList));
    advancedList->setMouseTracking(true);advancedList->setCursor(Qt::PointingHandCursor);
    advancedList->setAccessibleName(advancedSwitch->accessibleName());
    for(int i=0;i<inspection::Exercises;i++){
        auto r=new QListWidgetItem(inspection::name(i),advancedList);
        r->setSizeHint({108,40});
        r->setData(Qt::UserRole+190,inspection::name(i));
        r->setToolTip(inspection::name(i)+"\n"+inspection::prepare(i)+"\n"+inspection::lesson(i));
    }
    column->addWidget(advancedList,1);advancedList->hide();
    connect(advancedList,&QListWidget::currentRowChanged,this,[this](int i){
        if(!prepared||i<0||i>=inspection::Exercises||now().probe.trial.id==i||!exerciseAvailable(i,model()))return;
        launchExercise(i);
    });
}
// Exercise selection owns the identity shown by the page. The regular task
// supplies its input route, never a transient page or a persisted preference.
void launchExercise(int id,bool startNow=true){
    if(!keepRoute&&plan.symptom>=0)cancelRoute();
    if(!devices.contains(active)||!exerciseAvailable(id,model()))return;
    // QProgressBar::setValue can repaint sibling widgets synchronously. Keep
    // the old frame intact until the entire exercise has been bound.
    const bool paint=testBody->updatesEnabled();
    if(paint)testBody->setUpdatesEnabled(false);
    auto &session=now();
    session.probe.finish(); // also commit retries sharing the same input route
    if(session.panel.testing)session.panel.cancel();
    previewIndex=-1;
    prepareCanvas(inspection::target(id));
    session.probe.trial.begin(id);

    // Prepare every label, rail, counter and guide while Diagnostics is still
    // visible. beginEnd refreshes on success, including for a cold start.
    const bool starting=startNow&&!session.running;
    if(starting)beginEnd(false);
    if(session.running)session.dirty=true;
    if(!starting||!session.running)refresh();
    if(page!=0)go(0);
    if(paint)testBody->setUpdatesEnabled(true);
}
void browseExercises(){
    auto &s=now();
    if(s.probe.trial.id>=0){refresh();return;}
    if(!devices.contains(active)){openDiagnostics(3);return;}
    int first=-1;
    for(int i=0;i<inspection::Exercises;++i){
        if(!exerciseAvailable(i,model()))continue;
        if(first<0)first=i;
        auto result=s.probe.runs.value(i);
        if(result["value"].toInt()<result["goal"].toInt(1)){first=i;break;}
    }
    if(first<0){openDiagnostics(3);return;}
    launchExercise(first,false);
}
void syncExercises(bool reset=false){
    if(!advancedList||!profilePicker)return;
    auto &s=now();int id=s.probe.trial.id;
    const bool on=id>=0;
    QSignalBlocker list(advancedList),picker(profilePicker);
    advancedSwitch->setChecked(on);allSwitch->setChecked(!on&&extra);basicSwitch->setChecked(!on&&!extra);
    tasks->setVisible(!on);
    const auto title=on?inspection::name(id):L("Advanced tests","اختبارات متقدمة");
    if(profilePicker->itemText(9)!=title)profilePicker->setItemText(9,title);
    profilePicker->setCurrentIndex(on?9:s.profile);
    profilePicker->setToolTip(profilePicker->currentText());
    if(!on){advancedList->hide();return;}
    railFoot->hide();
    const bool change=advancedList->currentRow()!=id;
    int completed=0,possible=0;
    const auto m=model();
    for(int i=0;i<inspection::Exercises;++i){
        auto row=advancedList->item(i);
        const bool supported=exerciseAvailable(i,m);possible+=supported;
        auto prev=s.probe.runs.value(i);
        const int pct=i==id?s.probe.trial.pct():qBound(0,100*prev["value"].toInt()/qMax(1,prev["goal"].toInt(1)),100);
        const bool alert=i==id?s.probe.trial.alerts>0:prev["alerts"].toInt()>0;
        if(supported&&pct>=100)++completed;
        if(reset||change||row->data(ui::Amount).toInt()!=pct||row->data(ui::Flag).toBool()!=alert||row->data(ui::Usable).toBool()!=supported){
            row->setData(ui::Amount,pct);row->setData(ui::Flag,alert);row->setData(ui::Usable,supported);
            row->setFlags(supported?Qt::ItemFlags(Qt::ItemIsSelectable|Qt::ItemIsEnabled):Qt::NoItemFlags);
            row->setData(Qt::AccessibleDescriptionRole,supported?inspection::lesson(i)+" "+n(pct)+"%":L("Unavailable","غير متاح"));
        }
    }
    counter->setText(fraction(completed,possible)+L(" advanced"," متقدم"));
    if(change||reset)advancedList->setCurrentRow(id);
    advancedList->show();
    if(change||reset)advancedList->scrollToItem(advancedList->item(id));
}
