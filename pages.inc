// Import compatible preferences once, always leaving the previous product's store untouched.
void restoreLegacyPreferences() {
    if (demo || pref.contains("legacyChecked")) return;
    QSettings old(branding::previousPublisher(),"PenLab12");
    for (const S &key : QStringList{"dark","fold","dots","wide","brush","lastTask","display17","pattern17","speed17"})
        if(old.contains(key) && !pref.contains(key))
            pref.setValue(key, old.value(key));
    if (old.contains("english") && !pref.contains("ar"))
        pref.setValue("ar", !old.value("english").toBool());
    if (!pref.contains("window") && old.value("window17").type() == QVariant::ByteArray)
        pref.setValue("window", old.value("window17"));
    pref.setValue("legacyChecked",true);
    pref.sync();
}
void displayPage() {
    auto w = frame();
    stack->addWidget(w);
    auto v = col(w, 14);
    v->setSpacing(7);
    displayHelp = label("", 14, alert());
    displayHelp->setWordWrap(true);
    v->addWidget(displayHelp);
    auto selector = frame();
    v->addWidget(selector);
    auto choices = col(selector, 12);
    choices->addWidget(label(L("Display   /   Test pattern   /   Advance", "الشاشة   /   نمط الاختبار   /   التغيير"),14,ink()));
    auto f = row(choices);
    screens = combo();
    pattern = combo();
    speed = combo();
    for (auto *box : {screens,pattern,speed}) {
        box->setMinimumContentsLength(8);
        f->addWidget(box, 1);
    }
    pattern->addItems(
        ar ? QStringList{"فحص البكسلات • كل الألوان", "أبيض", "أسود", "أحمر", "أخضر", "أزرق", "رمادي", "تدرّج رمادي", "شبكة هندسية", "مربعات"}
           : QStringList{"Pixel check • all colors", "White", "Black", "Red", "Green", "Blue", "Gray", "Grayscale ramp", "Geometry grid",
                         "Checkerboard"});
    speed->addItems(ar ? QStringList{"بالنقر","كل ثانيتين","كل ٥ ثوانٍ","كل ١٠ ثوانٍ"}
                       : QStringList{"Manual click","Every 2 seconds","Every 5 seconds","Every 10 seconds"});
    pattern->setMaxVisibleItems(pattern->count());
    const int prevPattern=pref.contains("pattern")?pref.value("pattern").toInt()+1:0;
    pattern->setCurrentIndex(qBound(0, pref.value("pattern17",prevPattern).toInt(), 9));
    speed->setCurrentIndex(qBound(0, pref.value("speed17", pref.value("speed",0)).toInt(), 3));
    connect(pattern,QOverload<int>::of(&QComboBox::activated),this,[this](int i){pref.setValue("pattern17",i);});
    connect(speed,QOverload<int>::of(&QComboBox::activated),this,[this](int i){pref.setValue("speed17",i);});
    connect(screens,QOverload<int>::of(&QComboBox::activated),this,[this](int i){pref.setValue("display17",screens->itemData(i));});
    auto colors = row(v);
    auto swatches=new QButtonGroup(w);
    swatches->setExclusive(true);
    for(int i=0;i<10;++i){
        auto b=new PatternPreview(i-1,true);
        swatches->addButton(b,i);
        colors->addWidget(b,1);
        b->setToolTip(pattern->itemText(i));b->setAccessibleName(b->toolTip());
        connect(b,&QPushButton::clicked,w,[this,i]{pattern->setCurrentIndex(i);pref.setValue("pattern17",i);});
    }
    auto phead=row(v);
    auto selected=label("",15,ink(),600);
    phead->addWidget(selected);
    phead->addStretch();
    auto guided=new Toggle(L("Guided review","فحص بالخطوات"));
    guided->setObjectName("guidedReview");
    guided->setChecked(pref.value("guidedDisplay",true).toBool());
    guided->setToolTip(L("Use Manual click to inspect and record each pattern.","اختار «بالنقر» عشان تراجع وتسجّل كل نمط."));
    phead->addWidget(guided);
    auto previous=iconBtn(8,L("Previous pattern","النمط السابق"),[this]{pattern->setCurrentIndex(pattern->currentIndex()>1?pattern->currentIndex()-1:9);});
    auto forward=iconBtn(8,L("Next pattern","النمط التالي"),[this]{pattern->setCurrentIndex(pattern->currentIndex()%9+1);});
    previous->setIcon(ui::icon(ui::Previous,ink()));forward->setIcon(ui::icon(ui::Next,ink()));
    phead->addWidget(previous);phead->addWidget(forward);
    auto preview=new PatternPreview;
    preview->setToolTip(L("Click to preview the next pattern","اضغط لمعاينة النمط التالي"));
    preview->setAccessibleName(preview->toolTip());
    connect(preview,&QPushButton::clicked,forward,&QPushButton::click);
    auto refreshPattern=[=](int i){
        if(i<0)return;
        preview->index=i-1;preview->update();
        swatches->button(i)->setChecked(true);
        selected->setText(L("Preview   ·   ","معاينة   ·   ")+pattern->itemText(i));
        pref.setValue("pattern17",i);
    };
    connect(pattern,QOverload<int>::of(&QComboBox::currentIndexChanged),preview,refreshPattern);
    refreshPattern(pattern->currentIndex());
    v->addWidget(preview,1);
    auto guide=label("",13,ink());
    guide->setObjectName("displayDirections");guide->setWordWrap(true);fix(guide);
    v->addWidget(guide);
    auto describe=[this,guided,guide]{
        bool manual=speed->currentIndex()==0;
        {
            QSignalBlocker block(guided);
            guided->setChecked(manual && pref.value("guidedDisplay",true).toBool());
            guided->setEnabled(manual);
        }
        S help=!manual?L("Timed preview. Space pauses. Esc exits. Select Manual click for guided review.",
                         "عرض بمؤقّت. المسافة لإيقاف المؤقّت أو استكماله وEsc للخروج. اختار «بالنقر» للفحص بالخطوات."):
               guided->isChecked()?L("Check the monitor, then start. Click the image to record each observation.",
                                      "اتأكد من الشاشة واضغط بدء. اضغط على الصورة عشان تسجّل ملاحظتك لكل نمط."):
               L("Click or use arrows to change patterns. Esc exits.",
                 "اضغط على الشاشة أو استخدم الأسهم لتغيير النمط. اضغط Esc للرجوع.");
        guide->setText(patternLesson(pattern->currentIndex()-1)+"  "+help);
    };
    connect(guided,&QCheckBox::toggled,guide,[this,describe](bool enabled){
        pref.setValue("guidedDisplay",enabled);describe();
    });
    connect(speed,QOverload<int>::of(&QComboBox::currentIndexChanged),guide,describe);
    connect(pattern,QOverload<int>::of(&QComboBox::currentIndexChanged),guide,describe);
    describe();
    auto displayCount=label("",13,muted());
    displayCount->setObjectName("displaySummary");displayCount->setWordWrap(true);fix(displayCount);
    connect(screens,QOverload<int>::of(&QComboBox::currentIndexChanged),displayCount,[displayCount](int){
        displayCount->clear();displayCount->setToolTip({});
    });
    auto b = btn(
        L("Start full screen test", "بدء الاختبار بملء الشاشة"),
        [=] {
            auto list = qApp->screens();
            int i = screens->currentIndex();
            if (i < 0 || i >= list.size())
                return;
            if(list[i]->name()!=screens->currentData().toString()){
                displayInfo();
                info(this,L("Displays changed. Select the monitor again.","اتغيّر ترتيب الشاشات. اختار الشاشة تاني."));
                return;
            }
            pref.setValue("display17", list[i]->name());
            pref.setValue("pattern17", pattern->currentIndex());
            pref.setValue("speed17", speed->currentIndex());
            const int first=qMax(0,pattern->currentIndex()-1);
            const QPointer<QLabel> result(displayCount);
            Pattern *p=nullptr;
            displayCount->clear();displayCount->setToolTip({});
            if(guided->isChecked() && speed->currentIndex()==0){
                QStringList names;
                for(int j=1;j<=9;++j)names<<pattern->itemText(j);
                auto lesson=new GuidedPattern(first,names);
                p=lesson;
                displayCount->setText(L("No observations yet","لسه مفيش ملاحظات"));
                lesson->onObservation=[result](int clean,const QStringList &issues,int steps){
                    if(!result)return;
                    const S list=issues.join(L(", ","، "));
                    result->setText(L("Checked ","اتراجع ")+n(clean+issues.size())+"/9    ·    "+
                        L("Issues ","مشاكل ")+n(issues.size())+"    ·    "+
                        L("Skipped ","تخطّي ")+n(steps-clean-issues.size())+
                        (issues.isEmpty()?S():"\n"+list));
                    result->setToolTip(list);
                };
            }else{
                p=new Pattern;p->mode=first;
                p->onShown=[result](int,int total){
                    if(result)result->setText(L("Patterns viewed   ","الأنماط المعروضة   ")+n(total)+"/9");
                };
            }
            p->setAttribute(Qt::WA_QuitOnClose,false);
            connect(this,&QObject::destroyed,p,&QWidget::close);
            connect(qApp,&QGuiApplication::screenRemoved,p,[p](QScreen *){p->close();});
            p->winId();
            p->windowHandle()->setScreen(list[i]);
            p->setGeometry(list[i]->geometry());
            p->showFullScreen();
            p->activateWindow();
            if (speed->currentIndex())
                p->timer.start(QVector<int>{0, 2000, 5000, 10000}[speed->currentIndex()]);
        },
        "primary");
    auto foot=row(v);
    ui::adorn(b,ui::Play,"white",16);
    b->setAccessibleName(L("Start full screen test","بدء الاختبار بملء الشاشة"));
    foot->addWidget(b);
    foot->addWidget(displayCount,1);
}
void displayInfo() {
    screens->clear();
    for (auto m : qApp->screens()) {
        auto z = m->size() * m->devicePixelRatio();
        screens->addItem(n(screens->count() + 1) + "    " + m->name() + "   ·   " + n(z.width()) + " × " +
                         n(z.height()) + "     " + num(m->refreshRate(), 0) + " Hz", m->name());
    }
    int index=screens->findData(pref.value("display17"));
    if(index<0) index=qBound(0,pref.value("display",0).toInt(),qMax(0,screens->count()-1));
    screens->setCurrentIndex(index);
    displayHelp->setText(
        model().screen()
            ? L("Check that the selected screen belongs to the tablet.", "اتأكد إن الشاشة المختارة خاصة بالتابلت.")
            : model().spec["display"].toInt()<0 || model().remote()
              ? L("The selected tablet has no screen. This test will run on the selected monitor.",
                  "الجهاز المختار بدون شاشة. الاختبار هيظهر على شاشة الكمبيوتر اللي تختارها.")
            : L("No confirmed pen display. Check the target monitor.",
                "الجهاز المختار بدون شاشة أو نوعه غير مؤكد. الاختبار هيظهر على الشاشة اللي تختارها."));
}
void openDriverPage(const S &url) {
    if(!vendor_pages::allowed(url))return;
    if(!QDesktopServices::openUrl(QUrl(url,QUrl::StrictMode))){
        qApp->clipboard()->setText(url);
        info(normal,L("Link copied. Open it in a browser. ","تم نسخ الرابط. افتحه في المتصفح. ")+url);
    }
}
void showPhotos(const Model &m,bool pen=false){
    photos::Browser browser(this,m,pen);
    browser.exec();
}
void displayDetails() {
    auto it = gallery->currentItem();
    if (!it) {
        details->setPlainText(L("No matching models. Try another name or USB ID.","مفيش موديل مطابق. جرّب اسم أو معرّف USB تاني."));
        return;
    }
    auto m = cat.get(it->data(Qt::UserRole).toInt());
    S s = "<b>" + escape(m.name) + "</b>   ·   " + escape(m.code) + "   " + escape(m.usb) + "<br>" +
          L("Model levels  ", "مستويات الموديل  ") + m.levels() + "    ·    " + n(m.keys) + L(" keys", " أزرار") +
          "    ·    " + n(m.dials) + L(" dials", " بكرات") + "   " + escape(m.spec["detail"].toString());
    if(auto r=vendor_pages::get(m.id);r && !m.deleted){
        const auto link=[](S action,S text){
            return " &nbsp; <a style='color:"+teal()+"' href='vendor:"+action+"'><b>"+escape(text)+"</b></a>";
        };
        s+="<br>"+link("open",vendor_pages::caption(r->page)+" ↗");
        if(S(r->url)!=r->centre)s+=link("centre",L("All drivers","كل التعريفات"));
        s+=link("copy",L("Copy code","نسخ الكود"));
        s+=" &nbsp; <span style='color:"+muted()+"'>"+escape(QUrl(r->url).host())+"</span>";
    }
    if (!m.url.isEmpty())
        s += " &nbsp; <a style='color:" + teal() + "' href='" + escape(m.url) + "'>" +
             L("Specification source", "مصدر المواصفات") + "</a>";
    if (!m.spec["note"].toString().isEmpty())
        s += "<br>" + escape(m.spec["note"].toString());
    details->setHtml("<div dir='"+S(ar?"rtl":"ltr")+"'>"+s+"</div>");
}
void catalogPage() {
    auto w = new QWidget;
    stack->addWidget(w);
    auto v = col(w, 0);
    auto r = row(v);
    search = new QLineEdit;
    search->setPlaceholderText(L("Search by name, model or USB ID", "بحث بالاسم أو الموديل أو معرّف USB"));
    search->setClearButtonEnabled(true);
    r->addWidget(search, 1);
    removed = new Toggle(L("Deleted models", "الموديلات المحذوفة"));
    r->addWidget(removed);
    auto pictures=btn(L("Device & pen photos","صور الأجهزة والأقلام"),[this]{
        auto item=gallery->currentItem();
        showPhotos(item?cat.get(item->data(Qt::UserRole).toInt()):Model());
    });
    pictures->setProperty("photoLibrary",true);
    r->addWidget(pictures);
    r->addWidget(btn(L("Compatibility","دعم الموديل"),[this]{
        catalogSupport=gallery->currentItem()?gallery->currentItem()->data(Qt::UserRole).toInt():-1;
        openDiagnostics(4);
    }));
    r->addWidget(btn(L("Back to test", "رجوع للفحص"), [this] { go(0); }));
    gallery = new QListWidget;
    gallery->setViewMode(QListView::IconMode);
    gallery->setResizeMode(QListView::Adjust);
    gallery->setMovement(QListView::Static);
    gallery->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOn);
    gallery->setSpacing(0);
    gallery->verticalScrollBar()->setSingleStep(36);
    gallery->setUniformItemSizes(true);
    gallery->setGridSize(QVector<QSize>{{231,179},{273,211},{323,248}}.value(pref.value("tileSize",0).toInt(),QSize(231,179))); // 0x14001f8a0, 0xb3000000e7
    gallery->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
    gallery->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    gallery->setItemDelegate(new Tile(gallery));
    v->addWidget(gallery, 1);
    details = new QTextBrowser;
    details->setFixedHeight(106);
    details->document()->setDocumentMargin(9);
    details->setOpenLinks(false);
    connect(details, &QTextBrowser::anchorClicked, details, [this](QUrl url) {
        if(url.scheme()=="vendor"&&gallery->currentItem()){
            const int idx=gallery->currentItem()->data(Qt::UserRole).toInt();
            const auto r=vendor_pages::get(idx);
            if(!r||cat.get(idx).deleted)return;
            if(url.path()=="copy")qApp->clipboard()->setText(r->search);
            else if(url.path()=="open")openDriverPage(r->url);
            else if(url.path()=="centre")openDriverPage(r->centre);
            return;
        }
        if (url.scheme() == "https")
            QDesktopServices::openUrl(url);
    });
    v->addWidget(details);
    auto buttons = row(v);
    auto summary=label("",14,muted());
    auto open=btn(L("Open", "فتح"), [this] { chooseModel(); }, "primary");
    auto add=btn(L("Add", "إضافة"), [this] { editModel(-1); });
    auto edit=btn(L("Edit", "تعديل"), [this] {
        if (gallery->currentItem())
            editModel(gallery->currentItem()->data(Qt::UserRole).toInt());
    });
    auto remove=btn(L("Delete", "حذف"), [this] {
        if (!gallery->currentItem())
            return;
        int i = gallery->currentItem()->data(Qt::UserRole).toInt();
        if (!removed->isChecked() &&
            !ask(this, L("Move this entry to Deleted? Test history is kept.", "نقل للمحذوفات مع حفظ سجل الفحص؟")))
            return;
        auto o = cat.edit[n(i)].toObject();
        o["deleted"] = !removed->isChecked();
        commitModel(i, o);
    });
    buttons->addWidget(summary);
    buttons->addStretch();
    auto autoModel=btn(L("Automatic","تلقائي"),[this] {
        if(active.isEmpty()||!devices.contains(active))return;
        auto key=active;
        if(!resetSession()||key!=active)return;
        rememberModel(devices.value(active),-1);
        now().manual=false;
        populate();go(0);
    });
    buttons->addWidget(autoModel);
    for(auto *b:{add,edit,remove,open}) buttons->addWidget(b);
    auto updateList=[=] {
        summary->setText(n(gallery->count())+" / "+n(cat.list.size()));
        autoModel->setVisible(now().manual && devices.contains(active));
        open->setEnabled(gallery->currentItem() && !removed->isChecked());
        add->setEnabled(!removed->isChecked());
        edit->setEnabled(open->isEnabled());
        remove->setEnabled(gallery->currentItem()!=nullptr);
        remove->setText(removed->isChecked()?L("Restore","استعادة"):L("Delete","حذف"));
    };
    // Triggered after the signal-blocked filter, even if no rows remain.
    connect(details,&QTextBrowser::textChanged,summary,updateList);
    connect(search, &QLineEdit::textChanged, this, [this] { filter(); });
    connect(removed, &QCheckBox::toggled, this, [this] { filter(); });
    connect(gallery, &QListWidget::currentRowChanged, this, [this] { displayDetails(); });
    connect(gallery, &QListWidget::itemDoubleClicked, this, [this] { chooseModel(); });
}
void filter() {
    QSignalBlocker b(gallery);
    int previously=gallery->currentItem()?gallery->currentItem()->data(Qt::UserRole).toInt():now().model;
    gallery->clear();
    int match=-1;
    S text = norm(S(search->text()).replace("+","PLUS"));
    if (text == "G960PLUS" || text == "G960PLUSE")
        text = "G960SPLUS";
    for (auto &m : cat.list) {
        if (m.deleted != removed->isChecked())
            continue;
        if (!text.isEmpty() && !norm(m.name + m.code + m.usb).contains(text))
            continue;
        if (text.isEmpty() && !m.name.contains(search->text().trimmed(), Qt::CaseInsensitive))
            continue;
        if(m.id==previously)match=gallery->count();
        auto it = new QListWidgetItem(m.name, gallery);
        it->setData(Qt::UserRole, m.id);
        it->setData(Qt::UserRole + 1, m.photo);
        it->setData(Qt::UserRole + 2, m.code);
        it->setToolTip(m.name);
    }
    if (gallery->count()){
        gallery->setCurrentRow(qMax(0,match));
        gallery->scrollToItem(gallery->currentItem());
    }
    displayDetails();
}
bool resetSession() {
    if (now().dirty &&
        !ask(this, L("Replace the unsaved test for this device?", "استبدال الفحص غير المحفوظ للجهاز ده؟")))
        return false;
    if (wt) {
        wintab.close();
        wt = false;
    }
    auto &a = now();
    dropDraft(a.id);
    Session clean;
    configure(clean);
    clean.identity = a.identity;
    clean.gridMode=qBound(0,pref.value("gridStart",0).toInt(),2);
    clean.usbRevisionAtReset=usb.revision;
    clean.model = a.model;
    clean.direct = a.direct;
    clean.manual = a.manual;
    clean.ambig = a.ambig;
    clean.serial = a.serial;
    a = clean;
    return true;
}
S modelKey(const Device &d) const {
    if(d.key.empty()) return {};
    // The key follows the device instance. Never group devices by a possibly duplicated serial.
    const auto identity=str(d.key)+"|"+str(d.vidpid)+"|"+str(d.firmware)+"|"+str(d.hardware);
    return "product/"+S::fromLatin1(QCryptographicHash::hash(identity.toUtf8(),QCryptographicHash::Sha256).toHex());
}
int rememberedModel(const Device &d) {
    auto key=modelKey(d);
    if(key.isEmpty())return -1;
    const int i=pref.value(key,-1).toInt();
    return i>=0 && i<cat.list.size() && !cat.list.at(i).deleted ? i : -1;
}
void rememberModel(const Device &d,int index) {
    const S key=modelKey(d);
    if(!key.isEmpty()){
        if(index<0)pref.remove(key); else pref.setValue(key,index);
    }
}
void chooseModel() {
    if (!gallery->currentItem() || removed->isChecked())
        return;
    int chosen=gallery->currentItem()->data(Qt::UserRole).toInt();
    auto key=active;
    if (chosen!=now().model && !resetSession())
        return;
    if(key!=active)return;
    auto &s = now();
    s.model = chosen;
    s.manual = true;
    s.ambig = false;
    if (!active.isEmpty())
        deviceList->setItemText(deviceList->currentIndex(),
                                model().name + "    ·    " + str(devices.value(active).vidpid));
    if(!active.isEmpty()&&devices.contains(active))
        rememberModel(devices.value(active),s.model);
    go(0);
}
bool commitModel(int i, Obj o) {
    for (auto &s : sessions)
        if (s.model == i && (s.running || s.dirty)) {
            info(this, L("Save and end this test before editing.", "احفظ الفحص وأنهيه قبل التعديل."));
            return false;
        }
    Obj copy = cat.edit;
    copy[n(i)] = o;
    if (!put(cat.file, copy)) {
        info(this, L("Could not save catalog", "تعذر حفظ الكتالوج"));
        return false;
    }
    cat.load();
    filter();
    return true;
}
void editModel(int i) {
    Model m = cat.get(i);
    QDialog dlg(normal);
    dlg.setLayoutDirection(normal->layoutDirection());
    dlg.setWindowTitle(branding::title(i < 0 ? L("Add model", "إضافة موديل") : L("Edit model", "تعديل الموديل")));
    dlg.setMinimumWidth(500);
    auto v = col(&dlg, 18);
    auto f = new QFormLayout;
    v->addWidget(label(dlg.windowTitle(),20,ink(),700));
    f->setVerticalSpacing(11);
    v->addLayout(f);
    QLineEdit name(m.name), code(m.code), usb(m.usb);
    name.setMaxLength(120);
    code.setMaxLength(80);
    usb.setPlaceholderText("28BD:0918");
    usb.setReadOnly(i >= 0 && i < 238);
    f->addRow(L("Brand and name", "الشركة والاسم"), &name);
    f->addRow(L("Model code", "رمز الموديل"), &code);
    f->addRow("USB ID", &usb);
    Stepper levels;
    levels.setRange(0, 65536);
    levels.setValue(m.rated);
    levels.setReadOnly(i >= 0 && i < 238);
    f->addRow(L("Levels", "مستويات الضغط"), &levels);
    S pic;
    auto file = new QLabel;
    v->addWidget(btn(L("Choose image", "اختيار صورة"), [&] {
        pic = QFileDialog::getOpenFileName(&dlg, "", {}, "Images (*.jpg *.jpeg *.png)");
        file->setText(QFileInfo(pic).fileName());
    }));
    v->addWidget(file);
    auto note=label(L("Local changes only. Built-in USB IDs, maps and driver rules stay unchanged.",
                     "تعديلات محلية فقط. تظل معرّفات USB وخرائط الأجهزة وقواعد التعريف الأصلية كما هي."),13,muted());
    note->setWordWrap(true);
    v->addWidget(note);
    auto save = btn(
        L("Save model", "حفظ الموديل"),
        [&] {
            if (name.text().trimmed().isEmpty() || code.text().trimmed().isEmpty()) {
                info(&dlg, L("Enter a name and code.", "اكتب الاسم والرمز."));
                return;
            }
            S id = usb.text().trimmed().toUpper();
            if (!usb.isReadOnly() && !id.isEmpty()) {
                if (!id.contains(QRegularExpression("^[0-9A-F]{4}:[0-9A-F]{4}$"))) {
                    info(&dlg, L("Use format 1234:ABCD", "اكتب المعرّف بالشكل 1234:ABCD"));
                    return;
                }
                for (auto &row : cat.list)
                    if (row.id != i && row.usb.contains(id)) {
                        info(&dlg, L("USB ID is already used.", "المعرّف مستخدم."));
                        return;
                    }
            }
            Obj o = cat.edit[n(i)].toObject();
            o["name"] = name.text().trimmed();
            o["code"] = code.text().trimmed();
            o["usb"] = id;
            o["levels"] = levels.value();
            if (!pic.isEmpty()) {
                QImageReader reader(pic);
                auto size = reader.size();
                if (!size.isValid() || size.width() > 8000 || size.height() > 8000) {
                    info(&dlg, L("Invalid image", "صورة غير صالحة"));
                    return;
                }
                size.scale(1600, 1600, Qt::KeepAspectRatio);
                if (reader.size().width() > 1600 || reader.size().height() > 1600)
                    reader.setScaledSize(size);
                S dst = fileId() + ".png";
                if (!reader.read().save(path(dst))) {
                    info(&dlg, L("Could not save the image", "تعذر حفظ الصورة"));
                    return;
                }
                o["image"] = dst;
            }
            if (commitModel(i < 0 ? cat.list.size() : i, o))
                dlg.accept();
        },
        "primary");
    auto actions=row(v);
    actions->addWidget(save);
    actions->addWidget(btn(L("Cancel","إلغاء"),[&]{dlg.reject();}));
    dlg.exec();
}
QPushButton *vendorHelp=nullptr;
DriverHints activeDriverHints(){
    if(active.isEmpty()||!devices.contains(active))return {};
    return DriverHints::describe(devices.value(active),model(),&now());
}
QLabel *deviceCounts[4]={};
QCheckBox *technicalInfo=nullptr;
QStringList inventoryKeys;
void deviceInfo() {
    const bool expanded=technicalInfo->isChecked();
    inventoryKeys.clear();
    int tested=0,review=0;
    if(vendorHelp){
        const auto h=activeDriverHints();
        vendorHelp->setVisible(!h.website.isEmpty());
        vendorHelp->setText(h.maker+" · "+vendor_pages::caption(h.destination)+" ↗");
        vendorHelp->setToolTip(h.website);
    }
    S html;
    const auto fixed=[](const S &value){return ar?S(QChar(0x202A))+value+QChar(0x202C)+QChar(0x200F):value;};
    const auto field=[&](const S &name,const S &value){
        return "<span style='color:"+muted()+"'>"+name+"</span>&nbsp; <b>"+fixed(escape(value))+"</b>";
    };
    const S gap=" &nbsp; · &nbsp; ";
    QStringList other;
    int listed=0;
    for (auto it = devices.begin(); it != devices.end(); ++it) {
        auto d = it.value();
        S key = it.key();
        bool amb;
        auto m = cat.get(cat.identify(d, amb));
        if (sessions.contains(key) && sessions[key].manual) {
            m = cat.get(sessions[key].model);
            amb = false;
        }
        S label = m.id >= 0 ? m.name + (amb ? " ?" : "") : str(d.name);
        if(!d.candidate && m.id<0) {
            other.append(escape(label)+" &nbsp; "+escape(str(d.vidpid)));
            continue;
        }
        ++listed;
        int row=deviceList->findData(key);
        if(row>=0)label=deviceList->itemText(row);
        inventoryKeys<<key;
        const auto tone=active==key?teal():ink();
        S panel=active==key?wash():bg();
        // Reserve gutters around the thumbnail. Qt rich text tracks table
        // direction and paragraph direction independently for inline images.
        html+="<table dir='ltr' width='98%' cellspacing='0' cellpadding='10' bgcolor='"+panel+"'><tr>";
        S action="<td valign='middle' align='center' width='114'>";
        if(active==key)action+="<b style='color:"+teal()+"'>"+L("●  Selected","●  المحدد")+"</b><br>";
        if(row>=0)action+="<a href='inspect:"+n(listed-1)+"' style='color:"+teal()+"'>"+
            (active==key?L("Open tests","فتح الفحص"):L("Select device","اختيار الجهاز"))+"</a>";
        const auto hint=DriverHints::describe(d,m,sessions.contains(key)?&sessions[key]:nullptr);
        if(!hint.website.isEmpty())action+="<br><a style='color:"+teal()+"' href='download:"+n(listed-1)+"'>"+vendor_pages::caption(hint.destination)+" ↗</a>";
        action+="</td>";
        S photo;
        if(pref.value("devicePhotos",true).toBool()&&!m.photo.isEmpty()){
            auto image=Tile::thumbnail(m.photo,QSize(280,176));
            if(!image.isNull()){
                QPixmap tile(300,192);tile.fill(Qt::transparent);
                QPainter paint(&tile);paint.setRenderHint(QPainter::SmoothPixmapTransform);
                penlab_art::backdrop(paint,image,tile.rect(),10);
                drawPic(paint,image,fit(image.size(),tile.rect().adjusted(10,8,-10,-8)));
                paint.end();
                auto url=QUrl("modelpic:"+n(listed));
                inventory->document()->addResource(QTextDocument::ImageResource,url,tile.toImage());
                photo="<td valign='middle' align='center' width='158'><p dir='ltr' align='center' style='margin:0'>"
                      "<a href='photo:"+n(listed-1)+"'><img width='124' height='79' src='"+url.toString()+"'></a></p></td>";
            }
        }
        if(photo.isEmpty()&&pref.value("devicePhotos",true).toBool()){
            auto url=QUrl("placeholder:"+n(listed));
            inventory->document()->addResource(QTextDocument::ImageResource,url,symbol(11,muted()).pixmap(52,52).toImage());
            photo="<td width='150' align='center' valign='middle'><img src='"+url.toString()+"' width='40' height='40'><br>"+
                  L("No model photo","الصورة غير متاحة")+"</td>";
        }
        html+=(ar?action:photo);
        html+="<td valign='middle' dir='"+S(ar?"rtl":"ltr")+"'><p style='margin:0 0 5px 0;font-size:16px;color:"+tone+"'><b>"+
              fixed(escape(label))+"</b></p>";
        if(sessions.contains(key)&&sessions[key].samples>0)++tested;
        QStringList channels;
        if(d.ink)channels<<"Windows Ink";
        if(d.direct)channels<<"Direct HID";
        if(d.usb)channels<<"USB";
        if(d.touch)channels<<"Touch";
        if(d.controls)channels<<"Controls";
        html+=field(L("Driver","التعريف"),d.driver.empty()?na():str(d.driver))+gap+
              field(L("Model levels","مستويات الموديل"),m.levels())+gap+
              field(L("HID maximum","حد HID"),d.pressureMax>0?n(d.pressureMax):na());
        html+="<br>"+field(L("Serial (unverified)","سيريال غير مؤكد"),d.serial.empty()?na():str(d.serial));
        if(m.id>=0&&(m.keys||m.dials))html+=gap+field(L("Keys","الأزرار"),n(m.keys))+gap+field(L("Dials","البكرات"),n(m.dials));
        if(expanded)html+="<br>"+fixed(escape(str(d.name)))+gap+fixed(escape(str(d.vidpid)))+gap+fixed(channels.join(" / "));
        const auto &advice=hint;
        if(!advice.status.isEmpty())html+="<br>"+field(L("Driver status","حالة التعريف"),advice.status);
        if(!d.driverVersion.empty())html+=gap+field(L("Version","الإصدار"),str(d.driverVersion));
        if(!d.driverProvider.empty())html+=gap+field(L("Provider","المزوّد"),str(d.driverProvider));
        if(expanded){
            if(!d.driverDate.empty())html+="<br>"+field(L("Driver date","تاريخ التعريف"),str(d.driverDate));
            if(!d.driverService.empty())html+=gap+field(L("Device service","خدمة الجهاز"),str(d.driverService)+" · "+DriverHints::serviceState(d));
        }
        if(advice.needsReview||(m.id>=0&&amb)||(!d.usbSerial.empty()&&!d.hidSerial.empty()&&d.hidSerial!=d.usbSerial))++review;
        if(!advice.connection.isEmpty()){
            html+="<br><b style='color:"+(advice.needsReview?alert():(sessions.contains(key)&&sessions[key].samples>0?successInk():teal()))+"'>"+escape(advice.connection)+"</b>";
            if(!advice.advice.isEmpty())html+="<br>"+escape(advice.advice);
            if(advice.maker=="BOSTO" && !d.hardware.empty())
                html+="<br>"+field(L("Device text","النص اللي بعته الجهاز"),str(d.hardware).left(150));
        }
        if(expanded&&!d.firmware.empty())html+=gap+field(L("Firmware","البرنامج الثابت"),str(d.firmware));
        if(!d.usbSerial.empty() && !d.hidSerial.empty() && d.hidSerial!=d.usbSerial)
            html+="<br><b style='color:"+alert()+"'>"+
                  L("Different serials. Check the printed label.","الأرقام مختلفة. راجع ملصق الجهاز.")+
                  "</b>   "+field("USB",str(d.usbSerial))+gap+field("HID",str(d.hidSerial));
        if(sessions.contains(key) && sessions[key].battery>=0)
            html+=gap+field(L("Battery","البطارية"),n(sessions[key].battery)+"%");
        if(expanded){
            if(d.pointerPressureMax>0)html+="<br>"+field(L("Windows pointer maximum","حد مؤشر ويندوز"),n(d.pointerPressureMax));
            if(d.profilePressureMax>0)html+=gap+field(L("Report profile maximum","حد صيغة التقرير"),n(d.profilePressureMax));
            if(m.id>=0&&(m.keys||m.dials))html+=gap+field(L("Map","الخريطة"),m.map["code"].toString(na()));
        }
        if(m.id>=0&&(m.keys||m.dials)&&!m.position())
            html+="<br>"+L("Unconfirmed key order. Signal numbers only.","ترتيب الأزرار غير مؤكّد. أرقام الإشارات فقط.");
        html+="</td>"+(ar?photo:action);
        html+="</tr></table><p style='font-size:8px;margin:0'>&nbsp;</p>";
    }
    deviceCounts[0]->setText(n(listed));deviceCounts[1]->setText(n(tested));
    deviceCounts[2]->setText(n(review));deviceCounts[3]->setText(n(qApp->screens().size()));
    if (!listed)
        html += L("No drawing tablet detected. Check the USB data cable.",
                  "لم يظهر تابلت رسم. راجع كابل USB للبيانات.");
    html += "<h3>" + L("Displays", "الشاشات") + "</h3>";
    for (auto sc : qApp->screens())
        html+=fixed(escape(sc->name())+"   "+n(sc->size().width())+" × "+n(sc->size().height())+
                    "    "+num(sc->refreshRate(),1)+" Hz")+"<br>";
    if(!other.isEmpty()&&(expanded||pref.value("extraHardware",false).toBool()))html+="<h3>"+L("Other USB hardware","أجهزة USB أخرى")+
        "  ·  "+n(other.size())+"</h3>"+other.join("<br>");
    const int ignored=diagnostics.software+diagnostics.offline+diagnostics.unbound;
    if(ignored)html+="<p style='color:"+muted()+"'>"+
        L("Excluded input endpoints","مداخل الإدخال المستبعدة")+"  ·  "+
        L("Virtual ","افتراضية ")+n(diagnostics.software)+" &nbsp; "+
        L("Offline ","غير متصلة ")+n(diagnostics.offline)+" &nbsp; "+
        L("Unverified ","غير مؤكدة ")+n(diagnostics.unbound)+"</p>";
    inventory->setHtml("<html><body dir='"+S(ar?"rtl":"ltr")+"' style='line-height:145%;color:"+ink()+"'>"+html+"</body></html>");
}
void statePage() {
    auto w=new QWidget;stack->addWidget(w);
    auto v=col(w,0);
    auto counts=row(v);
    deviceCounts[0]=summaryTile(counts,11,L("Drawing devices","أجهزة الرسم"),teal());
    deviceCounts[1]=summaryTile(counts,1,L("Pen samples received","أجهزة أرسلت عينات"),successInk());
    deviceCounts[2]=summaryTile(counts,5,L("Needs review","يحتاج مراجعة"),alert());
    deviceCounts[3]=summaryTile(counts,2,L("Displays","الشاشات"),ink());
    auto line=row(v);
    technicalInfo=new Toggle(L("Technical details","التفاصيل الفنية"));
    technicalInfo->setChecked(pref.value("technical",false).toBool());
    connect(technicalInfo,&QCheckBox::toggled,w,[this]{deviceInfo();});
    line->addWidget(technicalInfo);line->addStretch();
    line->addWidget(btn(L("Copy", "نسخ"), [this] { qApp->clipboard()->setText(inventory->toPlainText()); }));
    line->addWidget(btn(L("IT guide", "دليل مسؤول النظام"), [this] {
        auto d = new QDialog(normal);
        d->setWindowTitle(branding::title("PenLab  •  IT"));
        d->setLayoutDirection(normal->layoutDirection());
        d->setAttribute(Qt::WA_DeleteOnClose);
        d->resize(740, 500);
        auto b = new QTextBrowser;
        auto v=col(d,18);
        v->addWidget(label(L("Driver guide","دليل التعريفات"),20,ink(),700));
        styleReportView(b);
        v->addWidget(b);
        v->addWidget(btn(L("Close","إغلاق"),[d]{d->close();}),0,Qt::AlignTrailing);
        b->setPlainText(readText(QFileInfo(assets).absolutePath() + L("/IT/Drivers-EN.txt","/IT/Drivers-AR.txt")));
        d->show();
    }));
    auto extraUSB = new Toggle(L("Other USB", "باقي أجهزة USB"));
    showOther=pref.value("showOther",showOther).toBool();
    extraUSB->setChecked(showOther);
    connect(extraUSB, &QCheckBox::toggled, this, [=](bool checked) {
        showOther = checked;
        pref.setValue("showOther",showOther);
        populate();
        deviceInfo();
    });
    line->insertWidget(1,extraUSB);
    line->addWidget(btn(L("Windows Update", "تحديثات ويندوز"), [this] {
#ifdef DRIVER_CHECK
        if (!devices.contains(active) || !devices.value(active).usb || !devices.value(active).candidate ||
            now().running) {
            info(this, L("End the test and select a recognized USB tablet first",
                         "أنهِ الفحص واختار تابلت USB معروف أولًا"));
            return;
        }
        driver::check(normal, str(devices.value(active).vidpid));
#else
   QDesktopServices::openUrl(QUrl("ms-settings:windowsupdate"));
#endif
    }));
    inventory=new QTextBrowser;
    styleReportView(inventory);inventory->setOpenLinks(false);
    inventory->setWordWrapMode(QTextOption::WrapAtWordBoundaryOrAnywhere);
    inventory->document()->setDocumentMargin(10);
    connect(inventory,&QTextBrowser::anchorClicked,w,[this](QUrl url){
        if(url.scheme()!="inspect" && url.scheme()!="download" && url.scheme()!="photo")return;
        bool valid=false;
        const auto key=inventoryKeys.value(url.path().toInt(&valid));
        if(!valid||key.isEmpty()||!devices.contains(key))return;
        if(url.scheme()=="photo"){
            bool amb=false;
            const auto id=sessions.contains(key)&&sessions[key].manual?sessions[key].model:cat.identify(devices.value(key),amb);
            if(id>=0)showPhotos(cat.get(id));
            return;
        }
        if(url.scheme()=="download"){
            bool amb=false;auto d=devices.value(key);
            auto s=sessions.contains(key)?&sessions[key]:nullptr;
            auto m=cat.get(s?s->model:cat.identify(d,amb));
            openDriverPage(DriverHints::describe(d,m,s).website);return;
        }
        if(key!=active&&now().running&&!ask(this,L("Pause this test and switch devices?","توقف الفحص الحالي وتنتقل للجهاز التاني؟")))return;
        if(active!=key)selectDevice(key);
        go(0);
    });
    v->addWidget(inventory,1);
    auto usbLine=row(v);
    usbLine->addWidget(btn(L("USB check","فحص USB"),[this]{go(6);}));
    vendorHelp=btn("",[this]{openDriverPage(activeDriverHints().website);});
    usbLine->addWidget(btn(L("Recheck driver","إعادة فحص التعريف"),[this]{scan();deviceInfo();}));
    vendorHelp->hide();
    usbLine->addWidget(vendorHelp);
    auto usbHint=label(L("Quick check or longer monitoring for dropouts.","فحص سريع أو متابعة طويلة للفصل المتكرر."),12,muted());
    fix(usbHint);usbHint->setWordWrap(true);usbLine->addWidget(usbHint,1);
    auto note = label(L("Script updates are off. Windows Update only runs on request and requires approval to install.",
                        "تحديثات السكربت متوقفة. البحث في Windows Update بطلبك، والتثبيت بموافقتك."),
                      12, muted());
    note->setWordWrap(true);
    v->addWidget(note);

}
#include "settings.inc"
