// These choices use stable product identities so imports may reorder the rows.
bool starredOnly=false;
QPushButton *starProduct=nullptr,*starFilter=nullptr,*identifyBtn=nullptr,*recentButton=nullptr;
QTimer *recentDelay=nullptr;
QStringList favorites()const{return pref.value("match/favorites").toStringList();}
void toggleStar(){
    if(entryId()<0||removed->isChecked())return;
    S key=library.rows[entryId()].stable;
    auto all=favorites();
    if(!all.removeAll(key))all.prepend(key);
    pref.setValue("match/favorites",all);
    if(starredOnly)filter();else displayDetails();
}
void rememberQuery(){
    const S text=search->text().trimmed().left(100);
    if(text.size()<2||!gallery->count()||removed->isChecked())return;
    auto recent=pref.value("match/recent").toStringList();
    recent.removeAll(text);recent.prepend(text);while(recent.size()>12)recent.removeLast();
    pref.setValue("match/recent",recent);
}
void reloadLibrary(){
    pinnedPen=-1;trail.clear();
    {QSignalBlocker hold(gallery);gallery->clear();}
    library.build(cat);clearCatalogFilters();
}
void catalogUpdate(){
    auto source=QFileDialog::getExistingDirectory(this,L("Select PenLab Match or its web folder","اختار مجلد PenLab Match أو مجلد web"));
    if(source.isEmpty())return;
    auto dir=source+(QFile::exists(source+"/web/guide.json")?"/web":"");
    auto infoData=matchdata::read(dir);
    if(infoData.isEmpty()){info(this,L("Invalid Match data. The catalog was not changed.","بيانات غير صالحة. الكتالوج الحالي محفوظ."));return;}
    if(!ask(this,L("Replace reference data with this offline Match library? Test profiles and history stay unchanged.","تحديث دليل التوافق من المجلد ده؟ ملفات الفحص والسجل هيفضلوا محفوظين.")+
        "\n"+n(infoData["devices"].toArray().size())+L(" devices   ·   "," جهاز   ·   ")+n(infoData["pens"].toArray().size())+L(" pens"," قلم")))return;
    QApplication::setOverrideCursor(Qt::WaitCursor);
    const bool ok=matchdata::install(source);
    QApplication::restoreOverrideCursor();
    if(!ok){info(this,L("Check the images and data files. The previous catalog is still active.","راجع الصور وملفات البيانات. الكتالوج السابق لسه شغال."));return;}
    reloadLibrary();
    info(this,L("Catalog updated","تم تحديث الكتالوج"));
}
void finderTools(QVBoxLayout *v,QMenu *menu){
    menu->addSeparator();
    menu->addAction(L("Update from Match folder…","تحديث من مجلد Match…"),[this]{catalogUpdate();});
    auto restore=menu->addAction(L("Use bundled catalog","استرجاع الكتالوج الأصلي"),[this]{
        if(ask(this,L("Return to the built-in reference library?","ترجع لدليل التوافق المرفق بالبرنامج؟"))){
            if(put(path("match-active.json"),Obj{}))reloadLibrary();
            else info(this,L("Could not switch catalog","تعذر تبديل الكتالوج"));
        }
    });
    connect(menu,&QMenu::aboutToShow,menu,[=]{restore->setEnabled(!library.folder.isEmpty());});
    auto line=row(v);
    starFilter=btn(L("★  Favorites","★  المفضلة"),[this]{
        const bool next=!starredOnly;clearCatalogFilters();starredOnly=next;filter();
    });
    starFilter->setCheckable(true);line->addWidget(starFilter);
    identifyBtn=btn(L("Identify pen","حدّد القلم"),[this]{identifyPen();});
    identifyBtn->setIcon(ui::icon(PenKeys,teal()));line->addWidget(identifyBtn);
    recentDelay=new QTimer(search);recentDelay->setSingleShot(true);recentDelay->setInterval(800);
    connect(recentDelay,&QTimer::timeout,search,[this]{rememberQuery();});
    connect(search,&QLineEdit::textEdited,search,[this]{recentDelay->start();});
    connect(search,&QLineEdit::returnPressed,search,[this]{rememberQuery();});
    recentButton=btn(L("Recent","آخر بحث"),[]{});
    auto historyMenu=new QMenu(recentButton);recentButton->setMenu(historyMenu);line->addWidget(recentButton);
    connect(historyMenu,&QMenu::aboutToShow,historyMenu,[=]{
        historyMenu->clear();
        const auto list=pref.value("match/recent").toStringList();
        if(list.isEmpty()){historyMenu->addAction(L("No searches yet","لسه مفيش عمليات بحث"))->setEnabled(false);return;}
        for(S item:list)historyMenu->addAction(S(item).replace("&","&&"),[this,item]{
            clearCatalogFilters();search->setText(item);rememberQuery();
        });
        historyMenu->addSeparator();
        historyMenu->addAction(L("Clear recent searches","مسح عمليات البحث"),[this]{recentDelay->stop();pref.remove("match/recent");});
    });
    line->addStretch();
}
void identifyPen(){
    QDialog dlg(this);dlg.setStyleSheet(theme());dlg.setObjectName("penFinder");
    dlg.setWindowTitle(L("Identify a pen","تحديد قلم مجهول"));dlg.resize(qMin(width()-48,1050),qMin(height()-50,660));
    auto v=col(&dlg,18);auto header=row(v);
    header->addWidget(label(L("What does your pen look like?","شكل القلم اللي معاك إيه؟"),20,ink(),600),1);
    header->addWidget(btn(L("Close","إغلاق"),[&]{dlg.reject();}));
    auto sub=label(L("Choose what you can see. Missing information is kept separate from a confirmed feature.",
        "اختار العلامات الواضحة بس. لو مش متأكد سيب الاختيار على «مش عارف»."),14,muted());sub->setWordWrap(true);v->addWidget(sub);
    auto body=row(v);v->setStretchFactor(body,1);
    auto form=frame();form->setFixedWidth(260);body->addWidget(form);auto fields=col(form,12);
    auto field=[&](S title,QStringList options){
        fields->addWidget(label(title,14,ink(),600));auto b=combo();b->setAccessibleName(title);b->addItem(L("Not sure","مش عارف"),S());
        for(int i=0;i<options.size();i+=2)b->addItem(options[i+1],options[i]);
        fields->addWidget(b);return b;
    };
    QSet<S> brands;for(auto &e:library.rows)if(e.pen)brands.insert(e.brand);
    QStringList sorted=brands.values(),options;sorted.sort();
    for(auto b:sorted)options<<b<<b;
    auto maker=field(L("Brand","الشركة"),options);
    auto switches=field(L("Side buttons","الأزرار الجانبية"),{"one",L("One","زرار واحد"),"two",L("Two","زرارين"),"three",L("Three","٣ أزرار")});
    auto end=field(L("Tail","آخر القلم"),{"eraser",L("Eraser","استيكة"),"plain",L("No eraser","من غير استيكة"),"hole",L("Opening","فتحة")});
    auto shape=field(L("Distinctive feature","علامة مميزة"),{"thin",L("Slim body","جسم رفيع"),"wheel",L("Wheel","بكرة"),"cap",L("Cap","غطاء"),"faceted",L("Flat sides","جوانب مسطحة"),"silver",L("Silver","فضي"),"red",L("Red","أحمر"),"gold",L("Gold","ذهبي"),"ink",L("Ink refill","خرطوشة حبر")});
    auto power=field(L("Power","الطاقة"),{"free",L("Battery free","بدون بطارية"),"cell",L("Battery","بطارية"),"charge",L("Rechargeable","قابل للشحن")});
    fields->addStretch();
    auto panel=new QVBoxLayout;body->addLayout(panel,1);
    auto count=label("",14,teal(),600);fix(count);panel->addWidget(count);
    auto list=new QListWidget;list->setViewMode(QListView::IconMode);list->setMovement(QListView::Static);
    list->setResizeMode(QListView::Adjust);list->setGridSize({208,165});list->setItemDelegate(new Tile(list));list->setUniformItemSizes(true);
    list->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);panel->addWidget(list,1);
    auto hint=label("",13,ink());fix(hint);hint->setWordWrap(true);panel->addWidget(hint);
    auto bottom=row(v);auto reset=btn(L("Reset","من الأول"),[&]{for(auto b:{maker,switches,end,shape,power})b->setCurrentIndex(0);});
    bottom->addWidget(reset);bottom->addStretch();
    auto open=btn(L("See compatible devices","اعرض الأجهزة المتوافقة"),[&]{dlg.accept();},"primary");bottom->addWidget(open);
    auto updateSelection=[&]{
        auto it=list->currentItem();open->setEnabled(it!=nullptr);
        hint->setText(it?library.rows[it->data(Qt::UserRole).toInt()].cue:L("Try removing one filter.","جرّب تقلّل الاختيارات."));
    };
    auto refresh=[&]{
        QSignalBlocker hold(list);list->clear();QVector<int> exact,partial;
        for(int i=0;i<library.rows.size();++i){
            const auto &e=library.rows[i];if(!e.pen||(maker->currentIndex()&&maker->currentText()!=e.brand))continue;
            bool unknown=false,excluded=false;
            auto test=[&](QComboBox *b,QStringList group){
                S tag=b->currentData().toString();if(tag.isEmpty()||e.traits.contains(tag))return;
                unknown=true;
                for(auto x:group)if(x!=tag&&e.traits.contains(x))excluded=true;
            };
            test(switches,{"one","two","three"});
            test(power,{"free","charge","cell"});
            test(end,end->currentData()=="eraser"?QStringList{"plain","hole"}:QStringList{"eraser"});
            test(shape,{});
            if(!excluded)(unknown?partial:exact).append(i);
        }
        for(int i:exact+partial){
            const auto &e=library.rows[i];auto it=new QListWidgetItem(e.name,list);
            it->setData(Qt::UserRole,i);it->setData(Qt::UserRole+1,e.files.value(0));
            it->setData(Qt::UserRole+2,partial.contains(i)?L("Missing details","بيانات ناقصة"):L("Candidate","احتمال"));
        }
        count->setText(L("Matching features   ","مطابق للاختيارات   ")+n(exact.size())+L("    ·    Incomplete data   ","    ·    بيانات ناقصة   ")+n(partial.size()));
        if(list->count())list->setCurrentRow(0);
        list->scrollToTop();updateSelection();
    };
    connect(list,&QListWidget::currentRowChanged,&dlg,[&]{updateSelection();});
    connect(list,&QListWidget::itemDoubleClicked,&dlg,[&]{dlg.accept();});
    for(auto b:{maker,switches,end,shape,power})connect(b,QOverload<int>::of(&QComboBox::currentIndexChanged),&dlg,[&]{refresh();});
    refresh();
    if(dlg.exec()==QDialog::Accepted&&list->currentItem()){
        int id=list->currentItem()->data(Qt::UserRole).toInt();
        starredOnly=false;trail.clear();pinnedPen=-1;browse({2,id,-1,{}});
    }
}
