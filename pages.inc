// Import compatible preferences once, always leaving the previous product's store untouched.
void restoreLegacyPreferences() {
    if (demo || pref.contains("legacyChecked")) return;
    QSettings old("DGtizers","PenLab12");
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
    auto v = col(w, 22);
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
    auto guide=label(L("Inspect the screen visually. Click or use the arrow keys to change patterns. Space pauses the timer. Esc exits.",
                         "راجع الشاشة بعينك. نقرة أو الأسهم لتغيير النمط، والمسافة لإيقاف المؤقّت واستكماله. اضغط Esc للرجوع."),
                       13, muted());
    guide->setWordWrap(true);
    v->addWidget(guide);
    auto displayCount=label("",13,muted());
    connect(screens,QOverload<int>::of(&QComboBox::currentIndexChanged),displayCount,[displayCount](int){displayCount->clear();});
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
            auto p = new Pattern;
            p->mode = qMax(0,pattern->currentIndex()-1);
            auto label=QPointer<QLabel>(displayCount);
            p->onShown=[label](int,int total){
                if(label)label->setText(L("Patterns viewed   ","الأنماط المعروضة   ")+n(total)+"/9");
            };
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
    foot->addWidget(b);
    foot->addStretch();
    foot->addWidget(displayCount);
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
    r->addWidget(btn(L("Back to test", "رجوع للفحص"), [this] { go(0); }));
    gallery = new QListWidget;
    gallery->setViewMode(QListView::IconMode);
    gallery->setResizeMode(QListView::Adjust);
    gallery->setMovement(QListView::Static);
    gallery->setUniformItemSizes(true);
    gallery->setGridSize({231, 179}); // 0x14001f8a0, 0xb3000000e7
    gallery->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
    gallery->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    gallery->setItemDelegate(new Tile(gallery));
    v->addWidget(gallery, 1);
    details = new QTextBrowser;
    details->setFixedHeight(82);
    details->document()->setDocumentMargin(9);
    details->setOpenLinks(false);
    connect(details, &QTextBrowser::anchorClicked, this, [](QUrl url) {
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
    Session clean;
    clean.identity = a.identity;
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
    dlg.setWindowTitle(i < 0 ? L("Add model", "إضافة موديل") : L("Edit model", "تعديل الموديل"));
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
void deviceInfo() {
    S html="<h3>"+L("Drawing devices","أجهزة الرسم")+"   ·   "+n(tabletCount)+"</h3>";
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
        html+="<p style='margin-bottom:5px;margin-top:10px;font-size:15px;color:"+teal()+"'><b>"+
              (active==key?"●  ":"")+fixed(escape(label))+"</b>"+gap+fixed(escape(str(d.vidpid)))+"</p>";
        QStringList channels;
        if(d.ink)channels<<"Windows Ink";
        if(d.direct)channels<<"Direct HID";
        if(d.usb)channels<<"USB";
        if(d.touch)channels<<"Touch";
        if(d.controls)channels<<"Controls";
        html+=fixed(escape(str(d.name)))+gap+fixed(channels.join("  /  "))+"<br>";
        html+=field(L("Serial (unverified)","سيريال غير مؤكد"),d.serial.empty()?na():str(d.serial))+gap+
              field(L("Driver","التعريف"),d.driver.empty()?na():str(d.driver));
        if(!d.firmware.empty())html+=gap+field(L("Firmware","البرنامج الثابت"),str(d.firmware));
        if(!d.usbSerial.empty() && !d.hidSerial.empty() && d.hidSerial!=d.usbSerial)
            html+="<br><b style='color:"+alert()+"'>"+
                  L("Different serials. Check the printed label.","الأرقام مختلفة. راجع ملصق الجهاز.")+
                  "</b>   "+field("USB",str(d.usbSerial))+gap+field("HID",str(d.hidSerial));
        if(sessions.contains(key) && sessions[key].battery>=0)
            html+=gap+field(L("Battery","البطارية"),n(sessions[key].battery)+"%");
        html+="<br>"+field(L("Model levels","مستويات الموديل"),m.levels())+gap+
              field(L("HID maximum","حد HID"),d.pressureMax>0?n(d.pressureMax):na());
        if(d.pointerPressureMax>0)
            html+=gap+field(L("Windows pointer maximum","حد مؤشر ويندوز"),n(d.pointerPressureMax));
        if(d.profilePressureMax>0)
            html+="<br>"+field(L("Report profile maximum","حد صيغة التقرير"),n(d.profilePressureMax));
        if(m.id>=0 && (m.keys || m.dials)){
            html+="<br>"+field(L("Keys","الأزرار"),n(m.keys))+gap+field(L("Dials","البكرات"),n(m.dials))+
                  gap+field(L("Map","الخريطة"),m.map["code"].toString(na()));
            if(!m.position())html+=gap+L("Unconfirmed key order. Signal numbers only.",
                                         "ترتيب الأزرار غير مؤكّد. أرقام الإشارات فقط.");
        }
        if (d.candidate && !d.pen && !d.ink && !d.direct && !m.remote())
            html += "<br>" + L("No pen signal confirmed. Check the data cable and driver.",
                               "لم تتأكد إشارة القلم. راجع كابل البيانات والتعريف.");
        html += "<br><br>";
    }
    if (!listed)
        html += L("No drawing tablet detected. Check the USB data cable.",
                  "لم يظهر تابلت رسم. راجع كابل USB للبيانات.");
    html += "<h3>" + L("Displays", "الشاشات") + "</h3>";
    for (auto sc : qApp->screens())
        html+=fixed(escape(sc->name())+"   "+n(sc->size().width())+" × "+n(sc->size().height())+
                    "    "+num(sc->refreshRate(),1)+" Hz")+"<br>";
    if(!other.isEmpty())html+="<h3>"+L("Other USB hardware","أجهزة USB أخرى")+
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
    auto w = frame();
    stack->addWidget(w);
    auto v = col(w, 14);
    auto line = row(v);
    line->addWidget(btn(L("Refresh", "تحديث"), [this] { scan(); }));
    line->addWidget(btn(L("Copy", "نسخ"), [this] { qApp->clipboard()->setText(inventory->toPlainText()); }));
    line->addWidget(btn(L("IT guide", "دليل مسؤول النظام"), [this] {
        auto d = new QDialog(normal);
        d->setWindowTitle("PenLab  •  IT");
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
    auto extraUSB = new Toggle(L("Show other USB in list", "عرض باقي أجهزة USB في القائمة"));
    showOther=pref.value("showOther",showOther).toBool();
    extraUSB->setChecked(showOther);
    connect(extraUSB, &QCheckBox::toggled, this, [=](bool checked) {
        showOther = checked;
        pref.setValue("showOther",showOther);
        populate();
        deviceInfo();
    });
    line->addWidget(extraUSB);
    line->addStretch();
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
    auto note = label(L("Updates are manual. Legacy services are not part of this build. Verify all serials on "
                        "the printed label.",
                        "التحديث يدوي. النسخة لا تشمل خدمات الإصدارات السابقة. راجع السيريال على ملصق الجهاز."),
                      13, alert());
    note->setWordWrap(true);
    v->addWidget(note);
    inventory = new QTextBrowser;
    styleReportView(inventory);
    v->addWidget(inventory, 1);
}
void optionsPage() {
    auto w=new QWidget;
    stack->addWidget(w);
    auto v=col(w,0);
    v->setSpacing(14);
    auto top=row(v);
    top->setSpacing(14);
    auto group=[&](int mark,S title){
        auto box=frame();
        top->addWidget(box,1);
        auto content=col(box,18);
        content->setSpacing(12);
        auto head=row(content);
        auto icon=new QLabel;
        icon->setPixmap(ui::icon(mark,teal()).pixmap(23,23));
        head->addWidget(icon);head->addWidget(label(title,17,ink(),700));head->addStretch();
        content->addSpacing(5);
        return content;
    };
    auto appearance=group(dark?ui::Moon:ui::Sun,L("Appearance","المظهر"));
    auto drawing=group(Draw,L("Drawing & tests","الرسم والفحص"));
    auto lang = combo();
    lang->addItems({"English", "العربية"});
    lang->setAccessibleName(L("Language", "اللغة"));
    appearance->addWidget(label(L("Language","اللغة"),13,muted()));
    appearance->addWidget(lang);
    QList<QCheckBox *> checks;
    QStringList keys = {"dark", "fold", "dots", "wide", "showAll"};
    for (S text :
         {L("Dark mode", "الوضع الداكن"), L("Collapse sidebar", "طيّ القائمة"),
          L("Drawing grid dots", "نقط خلفية الرسم"), L("Full screen when starting a test", "ملء الشاشة عند بدء الفحص"),
          L("Show all tests", "عرض كل الاختبارات")}) {
        auto b = new Toggle(text);
        checks << b;
    }
    settingsAll=checks[4];
    settingsFold=checks[1];
    appearance->addWidget(checks[0]);
    appearance->addWidget(checks[1]);
    appearance->addStretch();
    auto size=new Stepper;
    size->setRange(1,36);
    size->setSuffix(" px");
    size->setAccessibleName(L("Maximum brush width","أقصى سُمك للخط"));
    drawing->addWidget(label(L("Maximum brush width","أقصى سُمك للخط"),13,muted()));
    drawing->addWidget(size);
    drawing->addWidget(checks[2]);
    drawing->addWidget(checks[3]);
    drawing->addWidget(checks[4]);
    drawing->addStretch();
    auto apply = [=](Obj obj) {
        lang->setCurrentIndex(!obj["english"].toBool(true));
        size->setValue(obj["brush"].toInt(6));
        for (int j = 0; j < keys.size(); j++)
            checks[j]->setChecked(obj[keys[j]].toBool(j == 2 || j == 4));
    };
    auto fields = [=]() {
        Obj obj{{"format", "PenLabSettings1"}, {"english", lang->currentIndex() == 0}, {"brush", size->value()}};
        for (int j = 0; j < keys.size(); j++)
            obj[keys[j]] = checks[j]->isChecked();
        return obj;
    };
    Obj source{{"english", !ar}, {"brush", pref.value("brush", 6).toInt()}};
    for (auto key : keys)
        source[key] = pref.value(key, key == "dots" || key == "showAll").toBool();
    apply(source);
    auto backup=frame();v->addWidget(backup);
    auto backupCol=col(backup,18);
    backupCol->addWidget(label(L("Settings backup","نسخة الإعدادات"),16,ink(),700));
    auto note =
        label(L("Window position and size are saved on exit. Settings backups exclude catalog and reports.",
                "موضع النافذة وحجمها بيتحفظوا عند الخروج. نسخة الإعدادات لا تشمل الكتالوج والتقارير."),
              13, muted());
    note->setWordWrap(true);
    backupCol->addWidget(note);
    auto backups=row(backupCol);
    v->addStretch();
    auto r=row(v);
    r->addWidget(btn(
        L("Apply", "تطبيق"),
        [=] {
            auto obj = fields();
            for (auto k : keys)
                pref.setValue(k, obj[k].toBool());
            pref.setValue("brush", size->value());
            pref.setValue("ar", lang->currentIndex() == 1);
            pref.sync();
            if(pref.status()!=QSettings::NoError){ info(this,L("Save failed","تعذر الحفظ"));return; }
            rebuild();
        },
        "primary"));
    r->addWidget(btn(L("Defaults", "الافتراضي"), [=] { apply({}); }));
    r->addStretch();
    backups->addWidget(btn(L("Import", "استيراد"), [=] {
        auto name = QFileDialog::getOpenFileName(this, "", {}, "JSON (*.json)");
        if (name.isEmpty())
            return;
        auto o = json(name).object();
        if (o["format"] == "PenLabSettings1") {
            apply(o);
            note->setText(L("Review and apply the imported settings.","راجع الإعدادات المستوردة واضغط تطبيق."));
        }
        else
            info(this, L("Invalid settings file", "ملف الإعدادات غير صالح"));
    }));
    backups->addWidget(btn(L("Export", "تصدير"), [=] {
        auto name = QFileDialog::getSaveFileName(this, "", "PenLab-settings.json", "JSON (*.json)");
        if (name.isEmpty())return;
        if (!put(name, fields()))
            info(this, L("Export failed", "تعذّر التصدير"));
        else note->setText(L("Settings exported","تم تصدير الإعدادات"));
    }));
    backups->addStretch();
}
