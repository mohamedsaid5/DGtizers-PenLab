// All edits stay local until Apply. A section reset never deletes application data.
int settingsSection=0;
QStackedWidget *preferencesBook=nullptr;
std::function<void()> syncPreferences;
int readoutPeriod() const {
    return QVector<int>{80,150,250,500}.value(pref.value("readoutPeriod",1).toInt(),150);
}
void optionsPage(){
    auto w=new QWidget;stack->addWidget(w);
    auto layout=col(w,0);
    auto bodyLine=row(layout);layout->setStretch(0,1);bodyLine->setSpacing(13);
    auto menu=frame();menu->setFixedWidth(198);bodyLine->addWidget(menu);
    auto links=col(menu,10);links->setSpacing(5);
    auto book=preferencesBook=new QStackedWidget;bodyLine->addWidget(book,1);
    auto group=new QButtonGroup(menu);
    QVBoxLayout *section=nullptr;
    QMap<S,QWidget*> editors;
    QMap<S,int> sections;
    Obj defaults;
    auto add=[&](int mark,S title,S intro){
        const int index=book->count();
        auto link=btn(S(title).replace("&","&&"),[=]{book->setCurrentIndex(index);});
        link->setIcon(symbol(mark,teal()));link->setIconSize({19,19});
        link->setStyleSheet("QPushButton{text-align:"+S(ar?"right":"left")+";border:0;padding:0 10px;background:transparent}"
          "QPushButton:checked{background:"+wash()+";color:"+teal()+";font-weight:600}QPushButton:hover{background:"+wash()+"}");
        link->setMinimumHeight(43);link->setCheckable(true);
        group->addButton(link,index);links->addWidget(link);
        auto scroll=new QScrollArea;scroll->setWidgetResizable(true);
        scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
        auto host=frame();scroll->setWidget(host);book->addWidget(scroll);
        section=col(host,21);section->setAlignment(Qt::AlignTop);section->setSpacing(6);
        section->addWidget(label(title,19,ink(),600));
        auto description=label(intro,13,muted());description->setWordWrap(true);section->addWidget(description);
        section->addSpacing(10);
    };
    auto edit=[&](S key,S title,S hint,QWidget *field,QJsonValue initial){
        editors[key]=field;defaults[key]=initial;sections[key]=book->count()-1;
        field->setObjectName("pref_"+key);field->setAccessibleName(title);field->setToolTip(hint);
        auto line=new QFrame;line->setFixedHeight(1);line->setStyleSheet("background:"+edge());section->addWidget(line);
        auto lineBox=row(section);
        auto copy=new QVBoxLayout;copy->setSpacing(3);copy->setContentsMargins(0,6,8,6);
        auto caption=label(title,14,ink(),600);caption->setWordWrap(true);copy->addWidget(caption);
        auto desc=label(hint,12,muted());desc->setWordWrap(true);copy->addWidget(desc);
        lineBox->addLayout(copy,1);lineBox->addWidget(field);
    };
    auto toggle=[&](S key,S title,S hint,bool initial=false){
        auto field=new Toggle("");field->setFixedWidth(46);
        edit(key,title,hint,field,initial);return field;
    };
    auto pick=[&](S key,S title,S hint,QStringList values,int initial=0){
        auto field=combo();field->addItems(values);field->setFixedWidth(188);
        edit(key,title,hint,field,initial);
    };
    add(6,L("Appearance","المظهر"),L("Choose the language and layout for this workstation.","اختار لغة البرنامج وشكل مساحة العمل على الجهاز ده."));
    auto swatches=row(section);swatches->setSpacing(14);
    auto themes=new QButtonGroup(w);
    for(int i:{0,1}){
        auto b=btn(i?L("Dark","داكن"):L("Light","فاتح"),[]{});
        b->setCheckable(true);themes->addButton(b,i);b->setMinimumHeight(106);
        QPixmap image(256,156);image.fill(Qt::transparent);
        QPainter p(&image);p.setRenderHint(QPainter::Antialiasing);p.scale(2,2);
        auto rect=[&](int x,int y,int width,int height,const char *tone,int r=3){
            p.setPen(Qt::NoPen);p.setBrush(QColor(tone));p.drawRoundedRect(x,y,width,height,r,r);};
        rect(1,1,126,76,i?"#101115":"#e5e7f1",6);rect(4,4,25,70,"#242531");
        rect(7,10,18,6,"#737ee8");for(int j=0;j<4;++j)rect(8,22+9*j,14,3,"#6a6d82");
        rect(34,8,47,5,i?"#dadbea":"#474968");rect(34,19,61,51,i?"#222430":"#ffffff");
        rect(99,19,23,51,i?"#292c3b":"#fafaff");
        for(int j=0;j<4;++j)rect(103,26+9*j,15,3,i?"#686c87":"#c8cde2");
        p.setPen(QPen(QColor(i?"#afb7ff":"#545fc2"),2.5,Qt::SolidLine,Qt::RoundCap));
        QPainterPath path;path.moveTo(40,52);path.cubicTo(53,7,69,85,88,35);p.drawPath(path);p.end();
        b->setIcon(QIcon(image));b->setIconSize({128,78});swatches->addWidget(b,1);
    }
    auto night=new Toggle("");night->setObjectName("pref_dark");night->setParent(w);night->hide();editors["dark"]=night;defaults["dark"]=false;sections["dark"]=0;
    for(auto b:themes->buttons())connect(b,&QAbstractButton::clicked,night,[=]{night->setChecked(themes->id(b)==1);});
    connect(night,&QCheckBox::toggled,w,[=](bool v){themes->button(v)->setChecked(true);});
    themes->button(0)->setChecked(true);
    pick("ar",L("Language","اللغة"),L("Arabic uses a right-to-left layout.","اتجاه الواجهة بيتغيّر مع لغة العرض."),{"English","العربية"});
    settingsFold=toggle("fold",L("Compact sidebar","طيّ القائمة الجانبية"),L("Keep icons visible and hide navigation labels.","اعرض الأيقونات بس عشان توسّع مساحة الرسم."));
    toggle("rememberWindow",L("Restore window","استرجاع النافذة"),L("Remember size and position on exit.","احفظ حجم ومكان النافذة عند الخروج."),true);
    pick("startPage",L("Start page","صفحة البداية"),L("Opens the next time you launch PenLab.","بتظهر المرة الجاية لما تفتح البرنامج."),
         {L("Tablet test","فحص الرسم"),L("Display","الشاشة"),L("Catalog","الكتالوج"),L("History","السجل"),L("Device status","حالة الأجهزة"),L("Settings","الإعدادات"),L("USB check","فحص USB")});
    add(1,L("Pen & drawing","القلم والرسم"),L("Set up the canvas and the coverage grid.","اختار شكل لوحة الرسم ودقة فحص التغطية."));
    auto size=new Stepper;size->setRange(1,36);size->setSuffix(" px");size->setFixedWidth(144);
    edit("brush",L("Maximum brush width","أقصى سُمك للخط"),L("Changes the stroke width without changing pressure data.","بيغيّر سُمك الخط مع الحفاظ على قراءة الضغط الأصلية."),size,6);
    toggle("dots",L("Guide dots","نقط إرشادية"),L("Show a dotted background on the canvas.","اعرض نقط خفيفة على خلفية الرسم."),true);
    pick("gridStart",L("Coverage density","دقة التغطية"),L("Default grid for a new device session.","عدد الخانات عند بدء جلسة جديدة."),{"8 × 6    ·    48","16 × 12    ·    192","32 × 24    ·    768"});
    toggle("wide",L("Full screen","ملء الشاشة"),L("Expand the canvas when starting a supported test.","كبّر لوحة الرسم عند بدء الاختبارات المدعومة."));
    auto sample=new BrushPreview(size,qobject_cast<QCheckBox*>(editors["dots"]),qobject_cast<QComboBox*>(editors["gridStart"]));
    sample->setAccessibleName(L("Stroke and grid preview","معاينة الخط والشبكة"));
    section->addSpacing(6);section->addWidget(sample);
    add(5,L("Tests & readings","الفحص والقياسات"),L("Adjust guidance and live readings. The sensor sample rate stays unchanged.","خصّص الإرشادات وعرض القراءات من غير تغيير معدل التقاط العينات."));
    settingsAll=toggle("showAll",L("All tests","كل الاختبارات"),L("Turn off to start with the essential tests.","اقفله لو عايز تبدأ بالاختبارات الأساسية بس."),true);
    toggle("resumeLastTask",L("Resume last test","تذكّر آخر اختبار"),L("Otherwise new pen sessions start with pressure.","لو مقفول، جلسة القلم الجديدة هتبدأ باختبار الضغط."),true);
    toggle("guidedMotion",L("Animated guide","الشرح المتحرك"),L("Show each movement beside the drawing area.","اعرض حركة القلم المطلوبة بجانب لوحة الرسم."),true);
    toggle("liveStrip",L("Live measurements","القياسات المباشرة"),L("Show a compact bar under the canvas when space allows.","اعرض شريط القراءات تحت الرسم لما المساحة تسمح."),true);
    pick("readoutPeriod",L("Reading refresh","تحديث الأرقام"),L("Slower updates make changing numbers easier to read.","اختار وقت أطول لو الأرقام بتتغير بسرعة."),{"80 ms","150 ms","250 ms","500 ms"},1);
    toggle("showGraph",L("Pressure trace","منحنى الضغط"),L("Show the side graph when the guide finishes.","اعرض الرسم البياني الجانبي بعد انتهاء الشرح."),true);
    add(11,L("Devices & USB","الأجهزة وUSB"),L("Control what appears in device status and the device picker.","حدّد البيانات الظاهرة في حالة الأجهزة وقائمة الاختيار."));
    toggle("showOther",L("Other USB devices","أجهزة USB الأخرى"),L("Include unrecognized USB hardware in the test picker.","أظهر أجهزة USB غير المعروفة في قائمة أجهزة الفحص."));
    toggle("devicePhotos",L("Device photos","صور الأجهزة"),L("Use model photos in the connected device list.","اعرض صور الموديلات في قائمة الأجهزة المتصلة."),true);
    toggle("technical",L("Technical details","البيانات الفنية"),L("Show firmware, input ranges and mapping IDs in device status.","أظهر إصدار الجهاز ومدى الإشارة ورمز خريطة الأزرار."));
    toggle("extraHardware",L("USB inventory","قائمة ملحقات USB"),L("List other USB peripherals in device status.","اعرض باقي ملحقات USB في صفحة حالة الأجهزة."));
    pick("usbMode",L("USB check mode","طريقة فحص USB"),L("Choose which view opens first. Monitoring starts manually.","اختار صفحة البداية. المتابعة بتبدأ لما تضغط تشغيل."),{L("Quick check","فحص سريع"),L("Long watch","متابعة طويلة")});
    pick("watchDuration",L("Monitoring time","مدة المتابعة"),L("Use this duration for new monitoring sessions.","المدة الافتراضية لمتابعة جديدة من غير تغيير مؤقت شغّال."),{L("5 min","٥ دقائق"),L("15 min","١٥ دقيقة"),L("30 min","٣٠ دقيقة"),L("60 min","٦٠ دقيقة")},1);
    add(2,L("Display test","اختبار الشاشة"),L("These defaults do not start a test automatically.","الإعدادات دي بتجهّز الاختبار، وتشغيله بإيدك."));
    pick("pattern17",L("First pattern","أول نمط"),L("Choose the starting color or grid.","اختار لون أو شبكة البداية."),ar?QStringList{"كل الألوان","أبيض","أسود","أحمر","أخضر","أزرق","رمادي","تدرّج رمادي","شبكة هندسية","مربعات"}:QStringList{"All colors","White","Black","Red","Green","Blue","Gray","Grayscale ramp","Geometry grid","Checkerboard"});
    pick("speed17",L("Advance","تغيير النمط"),L("Switch by click or on a timer.","غيّر بالنقر أو بعد مدة محددة."),{L("Manual click","بالنقر"),L("Every 2 seconds","كل ثانيتين"),L("Every 5 seconds","كل ٥ ثوانٍ"),L("Every 10 seconds","كل ١٠ ثوانٍ")});
    toggle("guidedDisplay",L("Inspection prompts","خطوات فحص الشاشة"),L("Show guidance in manual mode.","اعرض إرشادات فحص الشاشة في الوضع اليدوي."),true);
    auto patterns=qobject_cast<QComboBox*>(editors["pattern17"]);
    section->addSpacing(8);section->addWidget(label(L("Pattern preview","معاينة النمط"),13,muted(),500));
    auto preview=new PatternPreview;preview->setFixedHeight(126);preview->setCursor(Qt::ArrowCursor);
    preview->setFocusPolicy(Qt::NoFocus);preview->setAttribute(Qt::WA_TransparentForMouseEvents);section->addWidget(preview);
    auto swatch=row(section);
    for(int j=0;j<10;++j){
        auto choice=new PatternPreview(j-1,true);choice->setToolTip(patterns->itemText(j));choice->setAccessibleName(choice->toolTip());
        choice->setChecked(j==0);swatch->addWidget(choice,1);
        connect(choice,&QPushButton::clicked,patterns,[=]{patterns->setCurrentIndex(j);choice->setChecked(true);});
        connect(patterns,QOverload<int>::of(&QComboBox::currentIndexChanged),choice,[=](int i){choice->setChecked(i==j);});
    }
    connect(patterns,QOverload<int>::of(&QComboBox::currentIndexChanged),preview,[=](int i){preview->index=i-1;preview->update();});
    add(4,L("History & catalog","السجل والكتالوج"),L("Organize saved reports and product images.","نظّم عرض التقارير المحفوظة وصور الموديلات."));
    pick("historyRange",L("Default period","الفترة الافتراضية"),L("Only the list is filtered. All records stay on disk.","الفلتر بيغيّر العرض بس، كل التقارير بتفضل محفوظة."),periodNames());
    toggle("oldestFirst",L("Oldest first","الأقدم أولًا"),L("Reverse the order of the history list.","اعكس ترتيب التقارير في السجل."));
    toggle("historySerial",L("Serial in list","السيريال في القائمة"),L("Keep it in the report even when hidden here.","السيريال بيفضل في التقرير حتى لو أخفيته من القائمة."),true);
    pick("tileSize",L("Catalog images","صور الكتالوج"),L("Choose how much space each model takes.","اختار حجم عرض كل موديل في الكتالوج."),{L("Standard","عادي"),L("Large","كبير"),L("Extra large","كبير جدًا")});
    toggle("historySummary",L("Report highlights","ملخص القياسات"),L("Show peak, rate, samples and gaps above the report.","اعرض ملخص الضغط والمعدل والعينات والفجوات فوق التقرير."),true);
    toggle("historyTotals",L("Result totals","إجمالي النتائج"),L("Count reports by outcome for the search and period.","اعرض عدد التقارير لكل نتيجة حسب البحث والفترة."),true);
    links->addStretch();
    auto note=label(L("Changes take effect after Apply.","اضغط تطبيق لتفعيل التعديلات."),12,muted());fix(note);note->setWordWrap(true);
    auto fields=[=]{
        Obj o;
        for(auto k:editors.keys()){
            auto f=editors[k];
            if(auto c=qobject_cast<QComboBox*>(f))o[k]=c->currentIndex();
            else if(auto b=qobject_cast<QCheckBox*>(f))o[k]=b->isChecked();
            else o[k]=qobject_cast<QSpinBox*>(f)->value();
        }
        return o;
    };
    auto load=[=](Obj o,int index=-1){
        for(auto k:editors.keys()){
            if(!o.contains(k)||(index>=0&&sections[k]!=index))continue;
            auto f=editors[k];auto value=o.value(k);
            if(auto c=qobject_cast<QComboBox*>(f))c->setCurrentIndex(qBound(0,value.toInt(defaults[k].toInt()),c->count()-1));
            else if(auto b=qobject_cast<QCheckBox*>(f))b->setChecked(value.toBool(defaults[k].toBool()));
            else qobject_cast<QSpinBox*>(f)->setValue(value.toInt(6));
        }
    };
    auto baseline=std::make_shared<Obj>();
    syncPreferences=[=]{
        Obj changes,existing=fields();
        for(auto k:editors.keys()){
            auto value=pref.value(k,defaults[k].toVariant());
            if(k=="fold")value=fold;
            if(k=="ar")value=int(ar);
            QJsonValue current=defaults[k].isBool()?QJsonValue(value.toBool()):QJsonValue(value.toInt());
            if(!baseline->contains(k)||existing[k]==baseline->value(k))changes[k]=current;
            (*baseline)[k]=current;
        }
        load(changes);
    };
    syncPreferences();
    for(auto field:editors){
        auto dirty=[=]{note->setText(L("Unsaved changes. Select Apply to save.","تعديلات غير محفوظة. اضغط تطبيق للحفظ."));};
        if(auto box=qobject_cast<QComboBox*>(field))connect(box,QOverload<int>::of(&QComboBox::activated),w,dirty);
        if(auto number=qobject_cast<QSpinBox*>(field))connect(number,QOverload<int>::of(&QSpinBox::valueChanged),w,dirty);
        if(auto button=qobject_cast<QCheckBox*>(field))connect(button,&QCheckBox::clicked,w,dirty);
    }
    for(auto b:themes->buttons())connect(b,&QAbstractButton::clicked,w,[=]{note->setText(L("Select Apply to save the theme.","اضغط تطبيق لحفظ المظهر."));});
    links->addWidget(btn(L("Import settings","استيراد الإعدادات"),[=]{
        auto file=QFileDialog::getOpenFileName(this,"",{},"JSON (*.json)");if(file.isEmpty())return;
        auto o=json(file).object();
        if(o["format"]!="PenLabSettings1"){info(this,L("Invalid settings file","ملف الإعدادات غير صالح"));return;}
        if(o["english"].isBool())o["ar"]=int(!o["english"].toBool());
        load(o);note->setText(L("Review imported settings before applying.","راجع الإعدادات المستوردة قبل التطبيق."));
    }));
    links->addWidget(btn(L("Export settings","تصدير الإعدادات"),[=]{
        auto file=QFileDialog::getSaveFileName(this,"","PenLab-settings.json","JSON (*.json)");if(file.isEmpty())return;
        auto o=fields();o["english"]=!o.take("ar").toInt();o["format"]="PenLabSettings1";
        if(put(file,o))note->setText(L("Settings exported","تم تصدير الإعدادات"));
        else info(this,L("Export failed","تعذّر التصدير"));
    }));
    auto bottom=row(layout);
    bottom->addWidget(btn(L("Reset section","استعادة القسم"),[=]{load(defaults,book->currentIndex());note->setText(L("Section reset. Apply to save.","تمت استعادة القسم. اضغط تطبيق للحفظ."));}));
    bottom->addWidget(btn(L("All defaults","استعادة الكل"),[=]{load(defaults);note->setText(L("Defaults restored. Apply to save.","تمت استعادة الكل. اضغط تطبيق للحفظ."));}));
    bottom->addWidget(note,1);
    bottom->addWidget(btn(L("Apply","تطبيق"),[=]{
        auto obj=fields();
        for(auto k:editors.keys()){
            auto value=obj.value(k);
            if(k=="ar")pref.setValue(k,value.toInt()==1);
            else if(value.isBool())pref.setValue(k,value.toBool());
            else pref.setValue(k,value.toInt());
        }
        pref.sync();
        if(pref.status()!=QSettings::NoError){info(this,L("Save failed","تعذر الحفظ"));return;}
        if(!usb.watch.started()&&!usb.watch.running){
            usb.watch.minutes=QVector<int>{5,15,30,60}.value(obj["watchDuration"].toInt(),15);
            if(usb.runs.empty())usb.watch.open=obj["usbMode"].toInt()==1;
        }
        updateUi.setInterval(readoutPeriod());rebuild();
    },"primary"));
    connect(book,&QStackedWidget::currentChanged,w,[=](int i){settingsSection=i;group->button(i)->setChecked(true);});
    book->setCurrentIndex(settingsSection);group->button(settingsSection)->setChecked(true);
}
