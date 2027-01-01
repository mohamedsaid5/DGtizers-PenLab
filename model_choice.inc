// Model lookup is shared between Home, both test modes and the device catalog.
QPushButton *connectedLink=nullptr,*changeDevice=nullptr;
S lastCatalogOwner;
int lastCatalogModel=-2;
int connectedEntry(){
    if(!devices.contains(active))return -1;
    if(library.rows.isEmpty())library.build(cat);
    return library.byProfile.value(now().model,-1);
}
S pensFor(int entry){
    QStringList names;
    if(entry>=0&&entry<library.rows.size())
        for(auto link:library.rows[entry].links)
            names<<library.rows.at(link.target).name+(link.retailer?L(" (retailer)"," (متجر)"):"");
    return names.join("   ·   ");
}
void openConnected(){
    if(!loaded[2]||!connectedLink)return;
    lastCatalogOwner=active;lastCatalogModel=now().model;
    const int id=connectedEntry();
    const bool live=devices.contains(active);
    connectedLink->setVisible(live);changeDevice->setVisible(live);
    if(live){
        connectedLink->setText(L("●  Connected   ·   ","●  متصل   ·   ")+
            (id<0?L("Choose your model","حدّد الموديل"):model().name)+
            (now().ambig?L("   ·   Verify model","   ·   راجع الموديل"):""));
        connectedLink->setToolTip(deviceList->currentText());
    }
    starredOnly=false;pinnedPen=-1;trail.clear();
    browse({1,id,now().model,{}});
    if(live&&id<0){gallery->setCurrentRow(-1);displayDetails();}
}
void returnToAutomatic(){
    auto key=active;
    if(!devices.contains(key)||!resetSession()||key!=active)return;
    cancelRoute();simpleReview=false;
    rememberModel(devices.value(key),-1);now().manual=false;populate();go(0);
}
void pickModel(){
    if(!devices.contains(active)){go(2);return;}
    if(library.rows.isEmpty())library.build(cat);
    const auto key=active;
    QDialog d(this);d.setObjectName("modelPicker");d.setWindowTitle(L("Change model","تغيير الموديل"));
    d.setStyleSheet(theme());d.resize(qMin(740,width()-40),qMin(608,height()-46));
    auto v=col(&d,20);v->setSpacing(10);
    auto title=label(L("Which tablet is this?","أنهي موديل معاك؟"),22,ink(),700);v->addWidget(title);
    auto raw=label(L("Reported by Windows   ·   ","الاسم في ويندوز   ·   ")+str(devices[key].name)+"   "+str(devices[key].vidpid),13,muted());
    raw->setTextFormat(Qt::PlainText);raw->setWordWrap(true);v->addWidget(raw);
    auto query=new QLineEdit;query->setPlaceholderText(L("Type the code on the back, e.g. 1060","اكتب الكود اللي على ضهر الجهاز، مثل 1060"));
    query->setClearButtonEnabled(true);v->addWidget(query);
    auto list=new QListWidget;list->setLayoutDirection(Qt::LeftToRight);list->setUniformItemSizes(true);
    v->addWidget(list,1);
    auto help=label("",14,teal(),600);help->setTextFormat(Qt::PlainText);help->setWordWrap(true);v->addWidget(help);
    auto note=label(L("Check the exact code and revision. Your choice applies only to this device.",
                      "راجع الكود والإصدار على الملصق. اختيارك هيتحفظ للجهاز ده بس."),13,muted());
    note->setWordWrap(true);v->addWidget(note);
    auto h=row(v);
    auto automatic=btn(L("Automatic","تلقائي"),[&]{d.done(2);});automatic->setEnabled(now().manual);h->addWidget(automatic);
    h->addStretch();h->addWidget(btn(L("Cancel","إلغاء"),[&]{d.reject();}));
    auto ok=btn(L("Use this model","استخدم الموديل"),[&]{d.accept();},"primary");h->addWidget(ok);
    for(auto b:d.findChildren<QPushButton*>())b->setAutoDefault(false);
    auto update=[&]{
        const int id=list->currentItem()?list->currentItem()->data(Qt::UserRole).toInt():-1;
        ok->setEnabled(id>=0);
        const S pens=pensFor(library.byProfile.value(id,-1));
        help->setText(id<0?L("No test profile. Check the code or open Catalog.","مفيش ملف فحص مطابق. راجع الكود أو افتح الكتالوج."):
            pens.isEmpty()?L("No confirmed pen listed","مفيش قلم مؤكّد في الدليل"):L("Compatible pens   ·   ","الأقلام المتوافقة   ·   ")+pens);
    };
    auto fill=[&]{
        QSignalBlocker lock(list);list->clear();
        const S q=photos::searchToken(query->text());int selected=0;
        for(auto &m:cat.list){
            if(m.deleted)continue;
            auto token=photos::searchToken(m.name+" "+m.code+" "+m.usb);
            if(!q.isEmpty()&&!token.contains(q))continue;
            const bool current=now().model==m.id;
            if(current)selected=list->count();
            auto item=new QListWidgetItem((current?"●  ":"    ")+m.name+(m.code.isEmpty()?"":"    /    "+m.code),list);
            item->setData(Qt::UserRole,m.id);item->setSizeHint({0,38});
        }
        list->setCurrentRow(list->count()?selected:-1);
        if(list->currentItem())list->scrollToItem(list->currentItem());
        update();
    };
    connect(query,&QLineEdit::textChanged,&d,[&]{fill();});
    connect(list,&QListWidget::currentRowChanged,&d,[&]{update();});
    connect(list,&QListWidget::itemDoubleClicked,&d,[&]{d.accept();});
    connect(query,&QLineEdit::returnPressed,&d,[&]{if(list->count()==1)d.accept();});
    connect(deviceList,QOverload<int>::of(&QComboBox::currentIndexChanged),&d,[&]{if(key!=active)d.reject();});
    fill();query->setFocus();const int answer=d.exec();
    if(key!=active||!devices.contains(key))return;
    if(answer==2)returnToAutomatic();
    else if(answer==QDialog::Accepted&&list->currentItem())applyDeviceModel(list->currentItem()->data(Qt::UserRole).toInt());
}
S penSetting(const Device &device,int modelId)const{
    const S key=modelKey(device);
    return key.isEmpty()||modelId<0?S():"penChoice/"+key+"/"+n(modelId);
}
void restorePen(Session &s){
    auto key=penSetting(s.identity,s.model);
    int value=key.isEmpty()?-1:pref.value(key,-1).toInt();
    s.penOverride=penlayout::valid(value)?value:-1;
}
