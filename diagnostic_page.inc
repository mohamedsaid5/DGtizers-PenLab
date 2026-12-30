// A native inspection view. All readings belong to the selected session.
int diagnosticTab=0,mapStyle=0,mapMode=0,catalogSupport=-1;
QVBoxLayout *diagnosticLayout=nullptr;
QWidget *diagnosticBody=nullptr;
QVector<QPushButton*> diagnosticTabs;
QLabel *diagnosticDevice=nullptr,*diagnosticGuide=nullptr;
QPushButton *trialNext=nullptr;
QComboBox *profilePicker=nullptr;
QWidget *trialRow=nullptr;
QLabel *trialTitle=nullptr,*trialAction=nullptr;
QProgressBar *trialPercent=nullptr;
QStringList profileNames() const {
    return {L("Custom tests","اختيار يدوي"),L("Quick check","فحص سريع"),L("Before sale","قبل البيع"),
        L("Returns","فحص المرتجعات"),L("Full service","صيانة شاملة"),L("Pen only","القلم فقط"),
        L("Display only","الشاشة فقط"),L("USB socket","سوكت USB"),L("Long watch","متابعة طويلة")};
}
bool showTask(int task){return simpleMode?quickTask(task)&&Session::applicable(task,model()):profileTask(now(),model(),task,extra);}
static bool profileTask(const Session &a,const Model &m,int task,bool all){
    const int kind=a.profile;
    if(!kind)return all||basicTask(task);
    if(!Session::applicable(task,m))return false;
    if(m.remote())return task==Controls||task==Photo;
    if((task==Parallax&&!m.screen())||((task==Touch||task==Palm)&&!a.identity.touch))return false;
    if(kind==1)return task==Pressure||task==Draw||task==PenKeys;
    if(kind==2)return basicTask(task)||task==Photo;
    if(kind==3)return basicTask(task)||task==Rate||task==Dropouts||task==Jitter;
    if(kind==5)return task==Pressure||task==Tilt||task==PenKeys||task==Curve||task==Rate||task==Draw||task==Jitter;
    return true;
}
void chooseProfile(int index){
    if(index==9){browseExercises();return;}
    if(index<0||index>8)return;
    if(index>5){
        if(index==6)go(1);
        else{go(6);if(!usb.watch.running&&!usb.running())usbPage->pickMode(index==8);}
        QSignalBlocker b(profilePicker);profilePicker->setCurrentIndex(now().profile);return;
    }
    now().probe.finish();now().profile=index;
    fillTasks();
    auto first=visibleIndex(0,1);
    if(first>=0&&index)selectTask(first);
    fitPanels();refresh();
}
void launch(int task,int trial=-1,bool startNow=true){
    if(trial>=0){launchExercise(trial,startNow);return;}
    if(task==-1){go(6);return;}
    if(task==-2){go(4);return;}
    if(!devices.contains(active)||!Session::applicable(task,model()))return;
    detailsOpen=false;previewIndex=-1;panelScroll->verticalScrollBar()->setValue(0);
    go(0);
    if(tasks->item(task)->isHidden()){now().profile=0;switchSet(true);}
    selectTask(task);
    if(startNow&&!now().running)beginEnd(false);
}
bool exerciseAvailable(int i,const Model &m)const{
    return i>=0&&i<inspection::Exercises&&Session::applicable(inspection::target(i),m)&&!(i==inspection::Rubber&&m.knownPen()&&!m.hasTail());
}
int nextExercise(int after){
    const auto m=model();
    for(int i=after+1;i<inspection::Exercises;++i)
        if(exerciseAvailable(i,m))return i;
    return -1;
}
void trialTools(){
    trialRow=frame();auto layout=new QHBoxLayout(trialRow);layout->setContentsMargins(10,4,10,4);
    trialTitle=label("",13,teal(),600);trialAction=label("",13,ink());fix(trialAction);trialAction->setWordWrap(true);
    trialPercent=new QProgressBar;trialPercent->setStyleSheet("QProgressBar{background:"+edge()+";border:0;border-radius:4px;}QProgressBar::chunk{background:"+teal()+";border-radius:4px;}");trialPercent->setFixedSize(85,9);trialPercent->setTextVisible(false);
    layout->addWidget(trialTitle);layout->addWidget(trialAction,1);layout->addWidget(trialPercent);
    auto back=btn(L("All exercises","قائمة التجارب"),[this]{
        now().probe.finish();openDiagnostics(3);
    });
    back->setObjectName("exerciseOverview");layout->addWidget(back);
    trialNext=btn(L("Next check","التالي"),[this]{
        auto &t=now().probe.trial;
        if(!t.complete()||t.id<0)return;
        const int i=nextExercise(t.id);
        if(i>=0){if(focusMode)full(false);launchExercise(i);}
    });
    layout->addWidget(trialNext);
    body->insertWidget(2,trialRow);trialRow->hide();
}
void trialTick(){
    auto &t=now().probe.trial;
    bool on=t.id>=0;
    trialRow->setVisible(on);
    if(!on)return;
    trialTitle->setText(inspection::name(t.id)+"   "+n(t.pct())+"%");
    trialPercent->setValue(t.pct());
    trialNext->setVisible(t.complete()&&nextExercise(t.id)>=0);
    trialAction->setText(!now().running?L("Press Start test to record","اضغط بدء الفحص للتسجيل"):inspection::progressText(t)+"   ·   "+(t.complete()?inspection::meaning(t.id,t.alerts>0):t.feedback()));
}
void openDiagnostics(int section){
    diagnosticTab=section;if(section!=4)catalogSupport=-1;
    go(7);
}
void diagnosticPage(){
    auto host=new QWidget;stack->addWidget(host);diagnosticLayout=col(host,0);
    auto r=row(diagnosticLayout);
    diagnosticDevice=label("",14,ink(),600);fix(diagnosticDevice);r->addWidget(diagnosticDevice,1);
    r->addWidget(btn(L("Choose symptom","اختار المشكلة"),[this]{symptoms();}));
    r->addWidget(btn(L("Back to tests","رجوع للفحص"),[this]{go(0);}));
    r->addWidget(btn(L("Record details","بيانات الصيانة"),[this]{openDiagnostics(5);}));
    auto modes=frame();diagnosticLayout->addWidget(modes);
    auto h=new QHBoxLayout(modes);h->setContentsMargins(5,5,5,5);h->setSpacing(4);
    diagnosticTabs.clear();
    QStringList names={L("Findings","التشخيص"),L("Heatmap","خريطة السطح"),L("Pen A / B","مقارنة القلمين"),L("Advanced","اختبارات متقدمة"),L("Support","دعم الجهاز"),L("Service","الصيانة"),L("Activity","التنبيهات")};
    for(int i=0;i<names.size();i++){
        auto opt=btn(names[i],[this,i]{openDiagnostics(i);},"scope");opt->setCheckable(true);
        opt->setToolTip(opt->text());opt->setSizePolicy(QSizePolicy::Ignored,QSizePolicy::Fixed);
        h->addWidget(opt,1);diagnosticTabs<<opt;
    }
    diagnosticGuide=copyText("",13,teal(),600);
    diagnosticLayout->addWidget(diagnosticGuide);
    diagnosticBody=nullptr;
}
static QLabel *copyText(S text,int px=13,S color={},int weight=400){
    auto x=label(text,px,color.isEmpty()?muted():color,weight);
    x->setTextFormat(Qt::PlainText);x->setWordWrap(true);return x;
}
static QVBoxLayout *scrollColumn(QBoxLayout *r,int stretch=1){
    auto scroll=new QScrollArea;scroll->setWidgetResizable(true);scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    auto host=new QWidget;scroll->setWidget(host);r->addWidget(scroll,stretch);
    auto c=col(host,0);c->setSpacing(10);return c;
}
static QVBoxLayout *panel(QBoxLayout *r,S title,int stretch=0){
    auto box=frame();r->addWidget(box,stretch);
    auto c=col(box,14);c->setSpacing(8);
    if(!title.isEmpty())c->addWidget(copyText(title,16,ink(),600));return c;
}
static void pairRow(QBoxLayout *v,S key,S value,S color={}){
    auto r=row(v);r->addWidget(copyText(key),1);
    auto data=copyText(value,13,color.isEmpty()?ink():color,600);
    data->setAlignment(Qt::AlignTrailing|Qt::AlignVCenter);
    r->addWidget(data,1);
}
void populateDiagnostic(){
    if(page!=7||!diagnosticLayout)return;
    if(diagnosticBody){diagnosticLayout->removeWidget(diagnosticBody);diagnosticBody->hide();diagnosticBody->deleteLater();}
    auto host=diagnosticBody=new QWidget;diagnosticLayout->addWidget(host,1);auto v=col(host,0);
    const auto m=model();auto &a=now();bool live=devices.contains(active);
    for(int i=0;i<diagnosticTabs.size();++i)diagnosticTabs[i]->setChecked(i==diagnosticTab);
    diagnosticDevice->setText(live?deviceList->currentText()+L("   ·   Selected device","   ·   الجهاز المحدد"):L("Choose a connected device","اختار جهاز متصل"));
    diagnosticGuide->setText(inspection::diagnosticSteps().value(diagnosticTab));
    diagnosticGuide->setVisible(live||diagnosticTab==4||diagnosticTab==6);
    if(!live&&diagnosticTab!=4&&diagnosticTab!=6){
        auto content=panel(v,L("No device selected","مفيش جهاز محدد"),1);
        content->addWidget(copyText(L("Connect a tablet, then choose it in Test. Saved findings are in History.","وصّل تابلت واختاره من صفحة الفحص. هتلاقي النتائج المحفوظة في السجل.")));
        content->addWidget(btn(L("History","السجل"),[this]{go(3);}),0,Qt::AlignLeading);content->addStretch();return;
    }
    if(diagnosticTab==0){
        const auto list=inspection::analyze(a,m,needsUsbReview(a));
        auto stats=row(v);
        auto stat=[&](int mark,S name,S value,S tone){summaryTile(stats,mark,name,tone)->setText(value);};
        stat(1,L("Peak • tip","أعلى ضغط للسن"),a.probe.nib.count?n(a.probe.nib.peak):na(),teal());
        stat(5,L("Report rate","معدل العينات"),a.rate()?n(a.rate())+" Hz":na(),ink());
        stat(3,L("Repeated cells A","خانات متكررة • أ"),n(a.continuity.repeated(0).size()),alert());
        stat(6,L("Keys released","أزرار تم تحريرها"),m.keys>0?fraction(a.probe.clicks.size(),m.keys):na(),successInk());
        auto r=row(v);v->setStretch(1,1);
        auto findings=scrollColumn(r,8);
        auto plan=panel(findings,L("Guided diagnosis","التشخيص خطوة بخطوة"));
        int number=0;bool first=true;
        for(int task:{Pressure,PenKeys,Draw,Coverage,Dropouts,Controls}){
            if(!Session::applicable(task,m))continue;
            auto r=row(plan);const bool manual=a.manualDone(task,m);const bool done=a.complete(task,m)||manual;
            auto goNext=!done&&first;
            r->addWidget(copyText(n(++number)+"   "+taskName(task),13,ink(),600),1);
            const S current=task==Coverage?L("Edges ","حواف ")+fraction(a.edges.size(),4):n(a.progress(task,m))+"%";
            r->addWidget(copyText(a.markedFault(task)?L("Fault","عطل"):manual?L("Manual","يدوي"):done?L("Recorded","اتسجّل"):current,13,a.markedFault(task)?alert():manual?teal():done?successInk():muted()));
            r->addWidget(btn(done?L("Review","مراجعة"):goNext?L("Start here","ابدأ هنا"):L("Open","افتح"),[this,task]{launch(task);},goNext?"primary":""));
            if(!done)first=false;
        }
        auto extras=row(plan);
        extras->addWidget(btn(L("USB & cable","فحص الكابل والاتصال"),[this]{launch(-1);}));
        extras->addWidget(btn(L("Advanced","اختبارات متقدمة"),[this]{openDiagnostics(3);}));
        if(list.isEmpty())plan->addWidget(copyText(L("No findings yet. Unmeasured tests remain open.","مفيش ملاحظات مسجّلة حاليًا. كمّل الاختبارات الناقصة.")));
        for(auto &f:list){
            auto p=panel(findings,"");
            auto head=row(p);head->addWidget(copyText(f.title,16,ink(),600),1);
            head->addWidget(copyText(inspection::confidence(f.level),12,f.level==1?teal():alert(),600));
            p->addWidget(copyText(f.reason,13,muted()));
            auto actions=row(p);actions->addWidget(copyText(f.next,13,ink()),1);
            actions->addWidget(btn(f.task==-1?L("Check USB","فحص USB"):f.task==-2?L("Device status","حالة الأجهزة"):taskName(f.task),
                [this,f]{launch(f.task);}));
        }
        findings->addStretch();
        auto side=scrollColumn(r,4);
        auto levels=panel(side,L("Pressure source","مصدر الضغط"));levels->setSpacing(6);
        pairRow(levels,L("Channel","المصدر"),a.source.isEmpty()?na():a.source,teal());
        pairRow(levels,L("Model levels","مستويات الموديل"),m.levels());
        pairRow(levels,L("Reported range","مدى الإشارة"),a.max>0?n(a.low)+" – "+n(a.max):na());
        pairRow(levels,L("First contact","أول ضغط"),a.first>=0?n(a.first):na());
        pairRow(levels,L("Average • tip","متوسط السن"),a.probe.nib.count?n(a.probe.nib.avg()):na());
        pairRow(levels,L("Eraser peak","أقصى ضغط للاستّيكة"),a.probe.rubber.count?n(a.probe.rubber.peak):na());
        auto map=panel(side,L("Coverage test","نتيجة شبكة التغطية"));
        auto snapshotGrid=[&](S title,const QSet<int> &hits,S tag){
            pairRow(map,title,fraction(hits.size(),a.gridSize())+"  ·  "+n(100*hits.size()/a.gridSize())+"%",teal());
            auto pic=new inspection::MapWidget;pic->setObjectName(tag);
            auto &g=pic->grid;g.cols=a.gridCols();g.rows=a.gridRows();g.cells.fill({},a.gridSize());
            for(auto i:hits)if(i>=0&&i<g.cells.size())g.cells[i].hits=1;
            pic->setMinimumWidth(96);pic->setFixedHeight(94);pic->setCursor(Qt::ArrowCursor);pic->setFocusPolicy(Qt::NoFocus);
            map->addWidget(pic);
        };
        pairRow(map,L("Drawing edges","حواف الرسم"),fraction(a.edges.size(),4));
        pairRow(map,L("Tablet edges","حواف التابلت"),fraction(a.physicalEdges.size(),4));
        snapshotGrid(L("Drawing area","مساحة الرسم"),a.gridHits(),"drawing-grid");
        snapshotGrid(L("Tablet surface","سطح التابلت"),a.physicalCells[qBound(0,a.gridMode,2)],"physical-grid");
        map->addWidget(copyText(L("Gray cells lack samples. Window coverage can reach 100% before the tablet edges. Use F11 and check tablet mapping.",
            "الرمادي معناه إن مفيش عيّنة. ممكن تكمّل مساحة الرسم قبل حواف التابلت. استخدم F11 وراجع تعيين مساحة القلم."),12));
        map->addWidget(btn(L("Continue grid","كمّل الشبكة"),[this]{launch(Coverage);}));
        map->addWidget(btn(L("Explore heatmap","استكشف الخريطة"),[this]{openDiagnostics(1);},"primary"));
        side->addStretch();
        v->addWidget(copyText(L("Findings are based on recorded events. Confirm the cause before replacing parts.","النتائج مبنية على الإشارات المسجّلة. اتأكد من السبب قبل تغيير أي قطعة."),12));
    }else if(diagnosticTab==1){
        auto line=row(v);
        auto source=combo();source->addItems({L("Tablet coordinates","إحداثيات التابلت"),L("Window coordinates","إحداثيات النافذة"),L("Two passes • A","اتجاهين • القلم الأول"),L("Two passes • B","اتجاهين • القلم التاني")});
        if(mapMode==0&&!a.probe.surface.covered&&a.probe.window.covered)mapMode=1;
        if(mapMode==1&&!a.probe.window.covered&&a.probe.surface.covered)mapMode=0;
        source->setCurrentIndex(mapMode);line->addWidget(source,1);
        auto style=combo();style->addItems({L("Signal stability","استقرار الإشارة"),L("Average pressure","متوسط الضغط"),L("Local movement","الحركة داخل الخانة"),L("Sample density","كثافة العينات")});
        style->setCurrentIndex(mapMode<2?mapStyle:0);style->setEnabled(mapMode<2);line->addWidget(style,1);
        line->addWidget(btn(L("Test surface","فحص السطح"),[this]{launch(Coverage);},"primary"));
        auto r=row(v);v->setStretch(1,1);
        auto box=panel(r,"",8);auto chart=new inspection::MapWidget;box->addWidget(chart,1);
        auto side=scrollColumn(r,4);
        auto stats=panel(side,L("Surface readings","قراءات السطح"));
        auto summary=copyText("",14,teal(),600);stats->addWidget(summary);
        auto legend=copyText("");stats->addWidget(legend);
        auto details=panel(side,L("Selected cell","الخانة المحددة"));auto text=copyText("",14,ink(),500);details->addWidget(text);
        auto hint=panel(side,L("Confirm the finding","تأكيد الملاحظة"));
        hint->addWidget(copyText(L("A gap marks the next reported point. Lift, timing and driver delays can look similar.","الفجوة بتتسجل عند أول نقطة رجعت. رفع السن وتأخّر التعريف ممكن يبانوا بنفس الشكل.")));
        hint->addWidget(btn(L("Repeat both directions","فحص في الاتجاهين"),[this]{launch(Dropouts);}));
        side->addStretch();
        auto footer=copyText("");box->addWidget(footer);
        chart->change=[=](int i){
            auto &g=chart->grid;auto item=g.cells[i];
            S label=QChar('A'+i%g.cols)+n(i/g.cols+1);
            auto caption=label+"   ·   "+QStringList{L("Untested","غير مفحوصة"),L("Sampled","تم الرصد"),L("Review","راجع الخانة"),L("Repeated","ملاحظة متكررة")}[g.level(item)];
            if(mapMode<2)caption+="\n"+L("Samples   ","العينات   ")+n(item.hits)+"\n"+L("Gaps   ","الفجوات   ")+n(item.gaps)+"\n"+L("Longest gap   ","أطول فجوة   ")+n(item.delay)+" ms\n"+L("Mean pressure   ","متوسط الضغط   ")+(item.force<0?na():num(item.force/10.,1)+"%");
            else caption+="\n"+L("Passes with a reading   ","مرات الرصد   ")+n(item.hits)+" / 2\n"+L("Suspect passes   ","مرات الاشتباه   ")+n(item.runs);
            text->setText(caption);
        };
        auto draw=[=]{
            auto &probe=now().probe;
            auto &g=chart->grid;mapMode=source->currentIndex();style->setEnabled(mapMode<2);
            if(mapMode<2){mapStyle=style->currentIndex();g=inspection::Grid((mapMode?probe.window:probe.surface).json(),mapStyle);}
            else {QSignalBlocker b(style);style->setCurrentIndex(0);g.passes(now().continuity,mapMode-2);}
            int counts[4]={},best=0;
            for(int j=0;j<g.cells.size();++j){
                ++counts[g.level(g.cells[j])];if(g.level(g.cells[j])>g.level(g.cells[best]))best=j;
            }
            summary->setText(L("Cells sampled    ","الخانات المرصودة    ")+fraction(g.cells.size()-counts[0],g.cells.size()));
            legend->setText(L("Repeated   ","ملاحظة متكررة   ")+n(counts[3])+"\n"+L("Check again   ","أعد الفحص   ")+n(counts[2])+"\n"+L("Untested   ","غير مفحوصة   ")+n(counts[0]));
            footer->setText(g.mode?L("Light and dark shades indicate relative values. Gray cells have no data.","درجات اللون بتوضّح اختلاف القيم. الرمادي من غير بيانات."):
              L("Green · sampled     Amber · review     Red · repeated     Gray · untested","أخضر  رصدنا إشارة     برتقالي  راجعها     أحمر  اتكررت     رمادي  غير مفحوصة"));
            chart->select(best);
        };
        connect(source,QOverload<int>::of(&QComboBox::currentIndexChanged),host,draw);
        connect(style,QOverload<int>::of(&QComboBox::currentIndexChanged),host,draw);draw();
    }else if(diagnosticTab==2){
        auto &d=a.continuity;
        auto r=row(v);v->setStretch(0,1);
        for(int k:{0,1}){
            auto c=panel(r,k?L("Pen B  ·  Reference","القلم ب  ·  للمقارنة"):L("Pen A  ·  Original","القلم أ  ·  الأساسي"),1);
            auto pic=new inspection::MapWidget;pic->grid.passes(d,k);c->addWidget(pic,1);
            pairRow(c,L("Rows traced","صفوف تم فحصها"),fraction(qBound(0,d.lines-12*k,12),12));
            pairRow(c,L("Repeated cells","خانات متكررة"),n(d.repeated(k).size()),d.repeated(k).empty()?muted():alert());
            pairRow(c,L("Gaps / lifts","الفجوات / رفع السن"),fraction(d.pass[k*2].delays+d.pass[k*2+1].delays,d.pass[k*2].breaks+d.pass[k*2+1].breaks));
            pairRow(c,L("Peak pressure","أعلى ضغط"),a.probe.ab[k].count?n(a.probe.ab[k].peak):na(),teal());
        }
        auto info=panel(v,L("Controlled comparison","المقارنة بنفس الظروف"));auto foot=row(info);
        foot->addWidget(copyText(d.done()?d.assessment():L("Use the same device, cable and input. Follow all six rows in both directions with each pen.","ثبّت الجهاز والكابل والمصدر. امشِ على الست صفوف في الاتجاهين بكل قلم."),14,ink()),1);
        foot->addWidget(btn(d.done()&&!d.comparing?L("Start pen B","بدء القلم التاني"):d.done()?L("Repeat A / B","إعادة المقارنة"):L("Trace rows","فحص الصفوف"),[this]{
            auto &d=now().continuity;
            if(d.done()&&d.comparing){
                if(!ask(this,L("Clear this comparison and start again?","تمسح المقارنة الحالية وتبدأ من جديد؟")))return;
                d=Continuity{};now().probe.ab[0]={};now().probe.ab[1]={};
            }else if(d.done())d.compare();
            launch(Dropouts);
        },"primary"));
    }else extraDiagnostics(v,live);
}
void extraDiagnostics(QVBoxLayout *v,bool live){
    auto &a=now();auto m=model();
    if(diagnosticTab==3){

        auto scroll=new QScrollArea;scroll->setWidgetResizable(true);
        auto host=new QWidget;scroll->setWidget(host);v->addWidget(scroll,1);
        auto grid=new QGridLayout(host);grid->setContentsMargins(0,0,0,0);grid->setSpacing(10);
        int cols=width()-side->width()>=970?3:2;
        for(int i=0;i<inspection::Exercises;i++){
            auto tile=frame();grid->addWidget(tile,i/cols,i%cols);auto c=col(tile,14);
            auto h=row(c);auto title=copyText(n(i+1)+"   "+inspection::name(i),15,ink(),600);h->addWidget(title,1);
            auto prev=a.probe.runs.value(i);
            if(a.probe.trial.id==i)prev=a.probe.trial.json();
            const bool supported=exerciseAvailable(i,m);
            const bool hasRun=!prev.isEmpty();
            int progress=100*prev["value"].toInt()/qMax(1,prev["goal"].toInt(1));
            h->addWidget(copyText(!hasRun?L("New","جديد"):n(qMin(100,progress))+"%",13,!hasRun?muted():teal(),600));
            c->addWidget(copyText("1   "+inspection::prepare(i),13));
            c->addWidget(copyText("2   "+inspection::lesson(i),13,ink()),1);
            c->addWidget(copyText("3   "+(progress>=100?inspection::meaning(i,prev["alerts"].toInt()>0):
                hasRun?L("Incomplete. Repeat to reach the target.","القياس ناقص. كرّر للوصول للهدف."):
                L("Follow the counter, then review the reading.","اتبع العدّاد وبعدها راجع القراءة.")),12,progress>=100?teal():muted()));
            auto line=row(c);
            inspection::Trial initial;initial.begin(i);
            S desc=L("Progress   ","التقدّم   ")+inspection::progressText(initial);
            if(hasRun){
                int high=prev["highest"].toInt();
                desc=(i==inspection::Activation||i==inspection::Rubber)&&prev["lowest"].toInt()>=0?L("Range   ","المدى   ")+n(prev["lowest"].toInt())+" – "+n(high):
                    i==inspection::Hover?L("Drift   ","الحركة   ")+num(high/100.,2)+"%":
                    L("Flags   ","ملاحظات   ")+n(prev["alerts"].toInt());
            }
            line->addWidget(copyText(supported?desc:L("Not supported","غير مدعوم"),12,prev["alerts"].toInt()?alert():muted()),1);
            auto b=btn(!hasRun?L("Start","ابدأ"):L("Retry","إعادة"),[this,i]{launchExercise(i);});
            b->setProperty("exerciseId",i);
            b->setAccessibleName(b->text()+" · "+inspection::name(i));
            b->setEnabled(supported);b->setIcon(symbol(1,teal()));line->addWidget(b);
        }
    }else if(diagnosticTab==4){
        if(catalogSupport>=0)m=cat.get(catalogSupport);
        auto c=scrollColumn(v);auto pick=combo();pick->addItem(L("Selected device","الجهاز المحدد"),-1);
        for(const auto &item:cat.list)if(!item.deleted)pick->addItem(item.name,item.id);
        pick->setCurrentIndex(qMax(0,pick->findData(catalogSupport)));c->addWidget(pick);
        connect(pick,QOverload<int>::of(&QComboBox::activated),pick,[this,pick]{catalogSupport=pick->currentData().toInt();populateDiagnostic();});
        const bool same=live&&catalogSupport<0;
        diagnosticDevice->setText(same?m.name:L("Catalog reference   ·   ","مرجع الكتالوج   ·   ")+m.name);
        auto r=row(c);auto item=panel(r,m.name,4);
        auto pic=new QLabel;pic->setAlignment(Qt::AlignCenter);pic->setPixmap(Tile::thumbnail(m.photo,{320,180}));item->addWidget(pic,1);
        pairRow(item,L("Rated levels","مستويات الضغط"),m.levels());
        pairRow(item,L("Keys / dials","الأزرار / البكرات"),fraction(m.keys,m.dials));
        pairRow(item,L("Pen switches","أزرار القلم"),m.knownPen()?n(m.penSides()):na());
        pairRow(item,L("Rear eraser","استيكة خلفية"),m.knownPen()?answer(m.hasTail()):na());
        auto status=panel(r,L("Evidence for this model","حالة الدعم للموديل"),6);
        auto state=[&](S key,bool ok,S yes,S no){pairRow(status,key,ok?yes:no,ok?successInk():muted());};
        state(L("Device match","تحديد الجهاز"),same&&!a.ambig&&!a.manual&&m.id>=0,L("Automatic","تلقائي"),L("Unconfirmed","غير مؤكد"));
        state(L("Native pressure","الضغط الأصلي"),same&&a.rawPressure&&a.max>0,a.source+" • "+n(a.max),L("No raw reading","مفيش قراءة خام"));
        state(L("Physical layout","خريطة الأزرار"),m.position(),L("Layout available","الخريطة موجودة"),L("Not verified","غير مؤكدة"));
        state(L("Signal match","مطابقة الإشارات"),same&&a.verifiedLayout>=0&&a.verifiedLayout==m.id,L("Matched report","تمت المطابقة"),L("Not established","مفيش إثبات"));
        if(Session::applicable(Controls,m)){
            const bool passed=same&&a.controlsPassed(m);
            pairRow(status,L("Key / dial response","استجابة الأزرار"),passed?S("PASS"):L("Unconfirmed","غير مؤكدة"),passed?successInk():muted());
            pairRow(status,L("Position check","مطابقة المواضع"),same?a.layoutState(m):L("Reference","مرجع"),
                same&&a.panel.verified&&!a.panel.temporary?successInk():muted());
        }
        state(L("Serial","السيريال"),false,"",same&&!a.identity.serial.empty()?L("Check label","راجع الملصق"):na());
        status->addWidget(copyText(L("A functional pass checks actual press, release and dial signals. The two-round position check is separate.",
            "نجاح الاستجابة بيتطلب إشارات الضغط والرفع واتجاهات البكرات. مطابقة الأماكن على الصورة اختبار منفصل من جولتين.")));
        if(same){
            auto log=panel(c,L("Key and dial evidence","تسجيل إشارات الأزرار والبكرات"));
            auto toggle=new Toggle(L("Record up to 256 control transitions in memory","تسجيل آخر ٢٥٦ تغيّر للأزرار والبكرات في الذاكرة"));
            toggle->setChecked(a.probe.capture);log->addWidget(toggle);
            connect(toggle,&QCheckBox::toggled,toggle,[this](bool on){now().probe.capture=on;});
            log->addWidget(copyText(L("During Keys & dials only. No typing, serial or USB instance paths. Export is manual.","التسجيل وقت اختبار الأزرار بس. من غير نصوص أو سيريال أو مسارات ويندوز. التصدير باختيارك.")));
            auto actions=row(log);actions->addWidget(btn(L("Test controls","اختبار الأزرار"),[this]{launch(Controls);},"primary"));
            actions->addWidget(btn(L("Save signals","حفظ الإشارات"),[this]{
                auto &s=now();auto o=Obj{{"model",s.model},{"usb",str(s.identity.vidpid)},{"events",s.probe.signalLog}};
                branding::stamp(o);
                auto f=QFileDialog::getSaveFileName(this,"","PenLab-signals.json","JSON (*.json)");if(!f.isEmpty()&&!put(f,o))info(this,L("Export failed","تعذّر الحفظ"));
            }));actions->addWidget(btn(L("Clear","مسح"),[this]{now().probe.signalLog={};populateDiagnostic();}));
            actions->addStretch();actions->addWidget(label(n(a.probe.signalLog.size())+" / 256",13,teal()));
        }
        c->addStretch();
    }else if(diagnosticTab==5){
        auto c=scrollColumn(v);
        auto box=panel(c,L("Service record","بيانات أمر الصيانة"));
        auto fields=new QGridLayout;fields->setSpacing(12);box->addLayout(fields);
        int index=0;
        auto field=[&](S key,S title,int limit=90){
            auto val=new QLineEdit;val->setMaxLength(limit);val->setAccessibleName(title);
            val->setText(a.service[key].toString());
            auto editor=new QVBoxLayout;editor->setSpacing(4);
            auto caption=label(title,12,muted(),500);caption->setBuddy(val);editor->addWidget(caption);editor->addWidget(val);
            fields->addLayout(editor,index/2,index%2);++index;
            connect(val,&QLineEdit::textEdited,val,[this,key](S text){now().service[key]=text.trimmed();now().dirty=true;});
        };
        field("case",L("Service ticket","رقم طلب الصيانة"));field("technician",L("Technician","اسم الفني"));
        field("complaint",L("Customer complaint","شكوى العميل"),500);field("action",L("Recommended action","الإجراء المطلوب"),500);
        field("notes",L("Internal notes","ملاحظات داخلية للفني"),500);field("labelSerial",L("Serial from printed label","السيريال المكتوب على الجهاز"),128);
        auto r=row(c);
        for(auto k:{S("before"),S("after")}){
            auto p=panel(r,k=="before"?L("Before service","قبل الصيانة"):L("After service","بعد الصيانة"),1);
            auto thumb=new QLabel;thumb->setMinimumHeight(118);thumb->setAlignment(Qt::AlignCenter);
            auto im=readSavedInk(a.service[k].toString());
            if(im.isNull())thumb->setPixmap(symbol(9,muted()).pixmap(55,55));else thumb->setPixmap(QPixmap::fromImage(im.scaled(290,154,Qt::KeepAspectRatio,Qt::SmoothTransformation)));
            p->addWidget(thumb);auto controls=row(p);
            controls->addWidget(btn(L("Choose photo","اختيار صورة"),[this,k]{
                S key=active;auto f=QFileDialog::getOpenFileName(this,"",{},"Images (*.jpg *.jpeg *.png)");if(f.isEmpty()||key!=active)return;
                QImageReader reader(f);auto sz=reader.size();if(!sz.isValid()||qint64(sz.width())*sz.height()>64000000)return;
                reader.setAutoTransform(true);reader.setScaledSize(sz.scaled(800,380,Qt::KeepAspectRatio));
                auto im=reader.read();if(im.isNull()){info(this,L("Cannot read image","تعذر قراءة الصورة"));return;}
                QByteArray data;QBuffer buf(&data);buf.open(QIODevice::WriteOnly);im.save(&buf,"JPEG",87);
                now().service[k]=S::fromLatin1(data.toBase64());now().dirty=true;populateDiagnostic();
            }));
            controls->addWidget(btn(L("Remove","إزالة"),[this,k]{now().service.remove(k);now().dirty=true;populateDiagnostic();}));
        }
        auto actions=row(c);auto desc=copyText(L("Stored with this test only. Use the same ticket to link a later inspection.","البيانات بتتحفظ مع الفحص ده. استخدم نفس رقم الطلب لربط الفحص بعد الصيانة."));actions->addWidget(desc,1);
        auto b=btn(L("Save report","حفظ التقرير"),[this,desc]{if(save())desc->setText(L("Saved","تم الحفظ"));},"primary");
        b->setEnabled(!a.id.isEmpty());actions->addWidget(b);c->addStretch();
    }else{
        auto list=scrollColumn(v);
        auto info=panel(list,L("Session events","أحداث الجلسة"));
        for(auto &entry:activity)info->addWidget(copyText(entry,14,ink()));
        if(activity.isEmpty())info->addWidget(copyText(L("No events yet","مفيش أحداث لحد دلوقتي")));
        if(usb.watch.started()){
            auto monitor=panel(list,L("Long watch","متابعة طويلة"));
            for(auto e:usb.watch.events)monitor->addWidget(copyText(longwatch::stamp(e.ms)+"   "+longwatch::describe(e.event)));
        }
        list->addStretch();
    }
}
QStringList activity;
void logActivity(S msg){
    if(activity.size()>=60)activity.removeLast();
    activity.prepend(QTime::currentTime().toString("HH:mm:ss")+"     "+msg);
}
