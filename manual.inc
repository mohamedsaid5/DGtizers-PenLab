// Decisions belong to the selected physical control, never to the latest packet.
// Pad IDs: 1..64 keys, 101..116 clockwise and 201..216 counterclockwise.
// Pen IDs are stored separately: 0 nib, 1..3 side switches, 4 rear eraser.
QWidget *manualBox=nullptr,*manualSizes=nullptr;
QComboBox *manualControl=nullptr;
QPushButton *manualPhotos=nullptr,*manualGood=nullptr,*manualBad=nullptr,*manualUndo=nullptr;
QPushButton *fewer[2]={},*more[2]={};
QLabel *manualHint=nullptr,*manualCount=nullptr,*manualSize[2]={};
S manualOwner;
int manualTask=-1,manualLayout=-2,manualKeys=-1,manualDials=-1,manualPen=-2;
QMap<int,int> displayedMarks;
static S controlCaption(int id){
    if(id>200)return L("Dial ","بكرة ")+n(id-200)+"  ↺";
    if(id>100)return L("Dial ","بكرة ")+n(id-100)+"  ↻";
    return L("Key ","زر ")+n(id);
}
static S penCaption(int id){
    return id==0?L("Pen tip","سن القلم"):id==4?L("Rear eraser","الاستيكة الخلفية"):
        L("Pen button ","زر القلم ")+n(id);
}
bool manualActive() {
    auto &s=now();
    return prepared&&page==0&&s.running&&!s.panel.testing&&s.probe.trial.id<0&&
        (s.task==PenKeys||s.task==Controls)&&manualTask==s.task&&active==manualOwner&&
        devices.contains(active)&&!manualBox->isHidden()&&!simpleReview&&!detailsOpen;
}
void resizeManual(int kind,int delta){
    if(!manualActive()||now().task!=Controls)return;
    auto &s=now();const Model m=model();
    int k=s.keyCount(m),d=s.dialCount(m);
    if(kind)d=qBound(0,d+delta,16);else k=qBound(0,k+delta,64);
    if(!k&&!d)return;
    s.operatorKeys=k;s.operatorDials=d;
    auto keep=[=](int id){return id>200?id<=200+d:id>100?id<=100+d:id<=k;};
    for(auto it=s.operatorMarks.begin();it!=s.operatorMarks.end();)
        if(!keep(it.key()))it=s.operatorMarks.erase(it);else ++it;
    for(int i=s.keyHistory.size()-1;i>=0;--i)
        if(!keep(s.keyHistory[i].id))s.keyHistory.removeAt(i);
    if(!keep(s.operatorFocus)||s.operatorMarks.contains(s.operatorFocus))s.operatorFocus=-1;
    s.dirty=true;refreshMetrics();canvas->update();
}
void setManual(int status){
    if(!manualActive()||manualControl->currentIndex()<0)return;
    auto &s=now();const bool pen=s.task==PenKeys;
    if(pen)s.penSelected=true;
    auto &marks=pen?s.penMarks:s.operatorMarks;
    auto &focus=pen?s.penFocus:s.operatorFocus;
    auto &history=pen?s.penHistory:s.keyHistory;
    const int at=manualControl->currentIndex(),id=manualControl->currentData().toInt();
    if(status){
        if(marks.value(id)!=status){
            if(history.size()>=256)history.removeFirst();
            history.append(Session::ManualChange{id,marks.value(id)});
            marks[id]=status;
        }
        // A jump via the picker can leave earlier controls unanswered. Wrap once.
        focus=id;
        for(int j=1;j<manualControl->count();++j){
            const int candidate=manualControl->itemData((at+j)%manualControl->count()).toInt();
            if(!marks.contains(candidate)){focus=candidate;break;}
        }
    }else{
        if(history.isEmpty())return;
        const auto last=history.takeLast();focus=last.id;
        if(last.prior)marks[focus]=last.prior;else marks.remove(focus);
    }
    s.dirty=true;
    refreshMetrics();canvas->update();
}
void createManual(QVBoxLayout *parent){
    manualOwner.clear();manualLayout=-2;manualTask=-1;
    manualBox=frame();manualBox->setObjectName("manualBox");
    auto v=col(manualBox,7);v->setSpacing(5);
    manualCount=label("",12,teal(),600);manualCount->setWordWrap(true);fix(manualCount);v->addWidget(manualCount);
    manualSizes=new QWidget;auto sizes=new QHBoxLayout(manualSizes);
    sizes->setContentsMargins(0,0,0,0);sizes->setSpacing(6);v->addWidget(manualSizes);
    for(int i=0;i<2;i++){
        const S name=i?L("Dials","بكرات"):L("Keys","أزرار");
        auto col=new QVBoxLayout;col->setSpacing(1);sizes->addLayout(col,1);
        auto title=label(name,12,muted(),500);title->setAlignment(Qt::AlignCenter);col->addWidget(title);
        auto line=row(col);line->setSpacing(3);line->setDirection(QBoxLayout::LeftToRight);
        fewer[i]=btn("−",[this,i]{resizeManual(i,-1);});
        more[i]=btn("+",[this,i]{resizeManual(i,1);});
        manualSize[i]=label("",14,ink(),600);manualSize[i]->setAlignment(Qt::AlignCenter);
        for(auto b:{fewer[i],more[i]}){
            b->setFixedSize(26,26);b->setStyleSheet("padding:0;font-size:16px;");
            b->setAccessibleName((b==more[i]?L("Increase ","زيادة عدد "):L("Decrease ","تقليل عدد "))+name);
            b->setToolTip(b->accessibleName());
        }
        line->addWidget(fewer[i]);line->addWidget(manualSize[i],1);line->addWidget(more[i]);
    }
    manualControl=combo();manualControl->setObjectName("manualControl");manualControl->setMinimumWidth(1);
    manualControl->setMaxVisibleItems(12);
    manualControl->setAccessibleName(L("Control to check","العنصر المطلوب اختباره"));
    manualControl->setSizePolicy(QSizePolicy::Ignored,QSizePolicy::Fixed);v->addWidget(manualControl);
    auto actions=row(v);actions->setSpacing(3);
    manualGood=btn(L("Works","سليم"),[this]{setManual(1);},"accept");
    manualBad=btn(L("Fault","فيه عطل"),[this]{setManual(-1);},"dispute");
    manualUndo=btn("↶",[this]{setManual(0);});
    manualUndo->setToolTip(L("Undo the last decision","تراجع عن آخر تأكيد"));
    manualUndo->setAccessibleName(manualUndo->toolTip());manualUndo->setFixedWidth(30);
    for(auto b:{manualGood,manualBad,manualUndo}){
        if(b!=manualUndo){b->setCheckable(true);b->setSizePolicy(QSizePolicy::Ignored,QSizePolicy::Fixed);}
        b->setMinimumHeight(32);b->setStyleSheet("padding:0 2px;font-size:13px;");
        actions->addWidget(b,b==manualUndo?0:1);
    }
    manualHint=label("",12,muted());manualHint->setWordWrap(true);fix(manualHint);v->addWidget(manualHint);
    manualPhotos=btn(L("Find a pen","القلم المناسب"),[this]{showPhotos(model(),true);});
    manualPhotos->setMinimumHeight(30);v->addWidget(manualPhotos);
    parent->insertWidget(1,penLayoutChoice);
    parent->insertWidget(2,manualBox);manualBox->hide();
    connect(manualControl,QOverload<int>::of(&QComboBox::currentIndexChanged),this,[this](int i){
        if(i<0||!manualActive())return;
        auto &s=now();
        if(s.task==PenKeys)s.penSelected=true;
        (s.task==PenKeys?s.penFocus:s.operatorFocus)=manualControl->currentData().toInt();
        updateManual(s,model());canvas->update();
    });
}
void updateManual(const Session &s,const Model &m){
    const bool pen=s.task==PenKeys;
    const bool visible=s.running&&(pen||s.task==Controls)&&s.probe.trial.id<0&&!detailsOpen&&
        devices.contains(active)&&Session::applicable(s.task,m)&&!s.panel.testing;
    manualBox->setVisible(visible);
    manualPhotos->setVisible(visible&&pen);
    if(!visible)return;
    QSignalBlocker block(manualControl);
    const int k=s.keyCount(m),d=s.dialCount(m);
    const auto &marks=s.marksFor(s.task);
    const bool repopulate=manualOwner!=active||manualTask!=s.task||manualLayout!=m.id||
        manualKeys!=k||manualDials!=d||manualPen!=m.penLayout();
    if(repopulate){
        manualControl->clear();manualOwner=active;manualLayout=m.id;manualTask=s.task;
        manualKeys=k;manualDials=d;manualPen=m.penLayout();manualSizes->setVisible(!pen);
        auto add=[&](int id){manualControl->addItem(pen?penCaption(id):controlCaption(id),id);};
        if(pen){
            const S choices=pensFor(connectedEntry());
            manualPhotos->setText(choices.isEmpty()||choices.size()>25?L("Compatible pens","الأقلام المتوافقة"):choices+"  ↗");
            manualPhotos->setToolTip(choices);
            for(int i=0;i<=4;i++)if(!m.knownPen()||m.penTarget(i))add(i);
        }else{
            for(int i=1;i<=k;i++)add(i);
            for(int i=1;i<=d;i++){add(i+100);add(i+200);}
            for(int i=0;i<2;i++){
                manualSize[i]->setText(n(i?d:k));
                fewer[i]->setEnabled(k+d>1&&(i?d:k)>0);
                more[i]->setEnabled(i?d<16:k<64);
            }
        }
    }
    if(pen&&!s.penSelected&&(s.eraseModeSeen||s.unassignedSeen)&&!s.side2){
        const int target=s.side||marks.contains(1)?2:1;
        if(manualControl->findData(target)>=0)now().penFocus=target;
    }
    int pos=manualControl->findData(pen?s.penFocus:s.operatorFocus);
    if(pos<0&&manualControl->count()){
        pos=0;
        for(int i=0;i<manualControl->count();++i)if(!marks.contains(manualControl->itemData(i).toInt())){pos=i;break;}
        (pen?now().penFocus:now().operatorFocus)=manualControl->itemData(pos).toInt();
    }
    manualControl->setCurrentIndex(pos);
    if(repopulate||displayedMarks!=marks){
        displayedMarks=marks;
        int good=0,bad=0;
        for(int i=0;i<manualControl->count();++i){
            const int code=manualControl->itemData(i).toInt(),mark=marks.value(code);
            good+=mark>0;bad+=mark<0;
            auto caption=(pen?penCaption(code):controlCaption(code))+(mark>0?L("  ✓ Works","  ✓ سليم"):mark<0?L("  × Fault","  × عطل"):S());
            if(manualControl->itemText(i)!=caption)manualControl->setItemText(i,caption);
        }
        manualCount->setText(L("Manual check","تأكيد يدوي")+"   "+fraction(good+bad,manualControl->count())+
            "     ✓ "+n(good)+"   × "+n(bad));
    }
    const int state=pos<0?0:marks.value(manualControl->currentData().toInt());
    manualControl->setEnabled(pos>=0);
    manualGood->setEnabled(pos>=0);manualBad->setEnabled(pos>=0);
    manualGood->setChecked(state>0);manualBad->setChecked(state<0);
    manualUndo->setEnabled(!(pen?s.penHistory:s.keyHistory).isEmpty());
    manualHint->setText(pos<0?L("Set the number of keys or dials with +.","حدّد عدد الأزرار أو البكرات بعلامة +."):
        s.manualDone(s.task,m)?L("Manual check complete. Select an item to correct it.","تم التأكيد اليدوي. اختار أي عنصر لتعديله."):
        pen&&s.eraseModeSeen&&!s.side2?L("Erase mode detected. Select the part you used and confirm it.","وصل أمر مسح. اختار الزر أو الاستيكة اللي جرّبتها وأكّد النتيجة."):
        pen&&s.unassignedSeen&&!s.side2?L("Side signal, no number. Select the button you pressed and confirm.","وصلت إشارة من غير رقم. اختار الزر اللي ضغطت عليه وأكّد النتيجة."):
        pen&&s.side2?L("Button 2 detected. Manual checks are recorded separately.","تم رصد زر القلم ٢. التأكيد اليدوي بيتسجّل لوحده."):
        pen?L("Choose the pen layout above. Each decision moves to the next part.","اختار نوع القلم فوق. بعد كل تأكيد هننقل للجزء التالي."):
        !pen&&m.map["geometryOnly"].toBool()&&!s.changedLayout(m)?L("Press the circled key. Confirm what happened to move on.","اضغط الزر اللي عليه دايرة بنفسجي، وأكّد النتيجة عشان ننتقل للي بعده."):
        L("Adjust the counts here. Each decision moves to the next control.","عدّل العدد من هنا. بعد كل تأكيد هننقل للعنصر التالي."));
}
