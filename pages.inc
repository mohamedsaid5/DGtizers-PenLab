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
S profileSpecs(const Model &m){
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
    return s;
}
#include "finder.inc"
photos::Index library;
int scope=0,angle=0,pinnedPen=-1,pinnedProfile=-1;
QVector<S> photosShown;
QPushButton *scopeBtn[3],*returnLink,*nextAngle,*useProfile,*supportProfile,*expandPhoto,*compareAction,*manageCatalog;
QComboBox *variants;
QLabel *productName,*productType,*matches,*cue,*pairHeading;
photos::View *picture;
QAction *editAction,*deleteAction,*addAction;
struct Location {int scope,id,profile;S text;};
QVector<Location> trail;
int entryId()const{
    return gallery->currentItem()?gallery->currentItem()->data(Qt::UserRole+3).toInt():-1;
}
int profileId()const{
    return gallery->currentItem()?gallery->currentItem()->data(Qt::UserRole).toInt():-1;
}
#include "model_choice.inc"
void showPhotos(const Model &m,bool pen=false){
    ensurePage(2);starredOnly=false;
    const int id=library.byProfile.value(m.id,-1);
    pinnedPen=-1;
    int target=id;
    if(pen)target=id>=0&&library.rows[id].links.size()==1?library.rows[id].links.first().target:-1;
    trail.clear();
    go(2);
    if(pen&&id>=0&&library.rows[id].links.size()>1)browse({1,id,m.id,{}});
    else browse({pen?2:1,target,pen?-1:m.id,{}});
}
void browse(Location loc){
    if(recentDelay)recentDelay->stop();
    QSignalBlocker q(search),r(removed);
    scope=loc.scope;
    search->setText(loc.text);removed->setChecked(false);
    filter(loc.id,loc.profile);
}
void followPair(int id){
    int from=entryId();
    if(from<0||id<0||id>=library.rows.size())return;
    for(auto pair:library.rows[from].links)if(pair.target==id){
        if(trail.size()>=32)trail.removeFirst();
        pinnedPen=-1;starredOnly=false;
        trail.append({scope,from,profileId(),search->text()});
        browse({library.rows[id].pen?2:1,id,-1,{}});
        return;
    }
}
void zoomCatalog(){
    if(photosShown.isEmpty())return;
    QDialog dlg(this);
    dlg.setWindowTitle(productName->text());dlg.setStyleSheet(theme());
    dlg.resize(width()-40,height()-55);
    auto box=col(&dlg,14);auto line=row(box);
    auto title=label(productName->text(),17,ink(),600);fix(title);line->addWidget(title,1);
    auto view=new photos::View;
    int i=angle;
    if(photosShown.size()>1)line->addWidget(btn(L("Next photo","الصورة التالية"),[&]{
        i=(i+1)%photosShown.size();view->showPhoto(photosShown[i]);
    }));
    line->addWidget(btn("−",[=]{view->zoom(.8);}));
    line->addWidget(btn(L("Fit","ملاءمة"),[=]{view->zoom(0);}));
    line->addWidget(btn("+",[=]{view->zoom(1.25);}));
    line->addWidget(btn(L("Close","إغلاق"),[&]{dlg.accept();}));
    box->addWidget(view,1);view->showPhoto(photosShown[i]);dlg.exec();
}
void compareProducts(){
    int id=entryId();
    if(id<0||removed->isChecked())return;
    const bool pens=library.rows[id].pen;
    if(pinnedPen<0||pinnedPen==id){
        pinnedPen=pinnedPen==id?-1:id;pinnedProfile=profileId();
        if(pinnedPen>=0){
            starredOnly=false;trail.clear();browse({pens?2:1,id,profileId(),{}});
            search->setFocus();
        }else filter();
        return;
    }
    QDialog dlg(this);dlg.setStyleSheet(theme());dlg.setObjectName("comparison");dlg.setWindowTitle(pens?L("Compare pens","مقارنة قلمين"):L("Compare devices","مقارنة جهازين"));
    dlg.resize(width()-70,height()-75);
    auto box=col(&dlg,16);auto head=row(box);
    head->addWidget(label(dlg.windowTitle(),19,ink(),600),1);
    head->addWidget(btn(L("Close","إغلاق"),[&]{dlg.accept();}));
    auto panes=row(box);box->setStretchFactor(panes,1);
    if(pens!=library.rows[pinnedPen].pen){pinnedPen=-1;filter();return;}
    for(int key:{pinnedPen,id}){
        auto pane=frame();panes->addWidget(pane,1);
        auto side=col(pane,14);
        const auto &e=library.rows[key];
        auto title=label(e.name,17,ink(),600);fix(title);title->setWordWrap(true);side->addWidget(title);
        auto files=e.files;S info=e.cue;
        if(!pens){
            auto profile=cat.get(key==id?profileId():pinnedProfile);
            if(profile.id>=0&&!profile.deleted){
                title->setText(profile.name);
                if(!profile.photo.isEmpty())files={profile.photo};
                info=L("Pressure levels  ","مستويات الضغط  ")+profile.levels()+"   ·   "+n(profile.keys)+L(" keys"," أزرار")+"   ·   "+n(profile.dials)+L(" dials"," بكرات");
                if(!profile.spec["detail"].toString().isEmpty())info+="\n"+profile.spec["detail"].toString();
            }else info=L("No test profile. Check the device revision.","مفيش ملف فحص. راجع إصدار الجهاز.");
            QStringList matches;
            for(auto link:e.links)matches<<library.rows[link.target].name+(link.retailer?L(" (retailer)"," (متجر)"):"");
            info+="\n"+L("Pens   ","الأقلام   ")+(matches.isEmpty()?na():matches.join("   ·   "));
        }
        auto view=new photos::View;side->addWidget(view,1);view->showPhoto(files.value(0));
        auto cues=label(info,14,ink());cues->setWordWrap(true);fix(cues);cues->setMinimumHeight(68);side->addWidget(cues);
        auto tools=row(side);
        auto next=btn(L("Next photo","صورة تانية"),[view,files]{
            int i=(view->property("angle").toInt()+1)%files.size();
            view->setProperty("angle",i);view->showPhoto(files[i]);
        });
        next->setVisible(files.size()>1);tools->addWidget(next);
        tools->addStretch();tools->addWidget(btn(L("Fit","ملاءمة"),[view]{view->zoom(0);}));
    }
    auto note=label(pens?L("Check the exact device revision. Similar pens may use different protocols.",
        "راجع إصدار التابلت قبل اختيار القلم. تشابه الشكل مش دليل على التوافق."):L("Confirm the model and revision before choosing a pen.","راجع كود الجهاز وإصداره قبل اختيار القلم."),13,muted());
    box->addWidget(note);dlg.exec();
    pinnedPen=-1;filter();
}
S angleCaption()const{
    return L("Next photo","صورة تانية")+"   "+n(angle+1)+L(" of "," من ")+n(photosShown.size());
}
void displayDetails(){
    const int id=entryId(),profile=profileId();
    const bool valid=id>=0, deleted=removed->isChecked();
    const auto e=valid?library.rows.at(id):photos::Entry();
    const auto m=cat.get(profile);
    const bool diagnostic=valid&&profile>=0&&!m.deleted&&!deleted;
    const bool admin=diagnostic&&!simpleMode;
    returnLink->setVisible(!trail.isEmpty());
    picture->setVisible(valid);
    pairHeading->setVisible(valid);
    productName->setText(valid?(profile>=0?m.name:e.name):L("No matches","مفيش نتائج"));
    productType->setText(!valid?(starredOnly?L("Use the star to save a favorite","اضغط على النجمة لحفظ موديل"):L("Try another name or code","جرّب اسم أو كود تاني")):e.pen?
        L("Pen identification","تمييز القلم"):deleted?L("Deleted profile","موديل محذوف"):
        diagnostic?L("Test profile available","له ملف فحص"):L("Reference only","للاستعلام فقط"));
    cue->setText(e.cue);cue->setVisible(!e.cue.isEmpty());
    photosShown=e.files;
    if(profile>=0&&!m.photo.isEmpty()){
        photosShown.removeAll(m.photo);
        // Do not mix the photo of a different colour with a chosen variant.
        if(e.profiles.size()>1)photosShown.clear();
        photosShown.prepend(m.photo);
    }
    angle=0;
    if(valid)picture->showPhoto(photosShown.value(0));
    expandPhoto->setVisible(!photosShown.isEmpty());
    nextAngle->setVisible(photosShown.size()>1);
    nextAngle->setText(angleCaption());
    starProduct->setVisible(valid&&!deleted);
    bool favorite=valid&&favorites().contains(e.stable);
    starProduct->setText(favorite?"★":"☆");starProduct->setChecked(favorite);
    starProduct->setToolTip(favorite?L("Remove favorite","إزالة من المفضلة"):L("Add favorite","إضافة للمفضلة"));
    starProduct->setAccessibleName(starProduct->toolTip());
    compareAction->setVisible(valid&&!deleted);
    compareAction->setText(pinnedPen<0?(e.pen?L("Compare pens","قارن بقلم تاني"):L("Compare","مقارنة")):
        pinnedPen==id?L("Cancel comparison","إلغاء المقارنة"):
        L("Compare now","قارن دلوقتي"));
    useProfile->setVisible(diagnostic&&(!simpleMode||devices.contains(active)));
    if(diagnostic&&devices.contains(active)&&now().model==profile)
        productType->setText(now().ambig?L("Possible match · check the code","تطابق محتمل · راجع الكود"):L("●  Connected device","●  الجهاز المتصل"));
    supportProfile->setVisible(admin);
    editAction->setEnabled(admin);deleteAction->setEnabled(profile>=0);
    deleteAction->setText(deleted?L("Restore","استعادة"):L("Move to deleted","نقل للمحذوفات"));
    addAction->setEnabled(!deleted);
    QSignalBlocker lock(variants);variants->clear();
    for(int p:e.profiles)if(cat.get(p).deleted==deleted)
        variants->addItem(cat.get(p).name,p);
    variants->setCurrentIndex(variants->findData(profile));
    variants->setVisible(variants->count()>1);
    pairHeading->setText((e.pen?L("Compatible devices","الأجهزة المتوافقة"):L("Compatible pens","الأقلام المتوافقة"))+
        (e.links.isEmpty()?S():"   ·   "+n(e.links.size())));
    S html;
    for(const auto &link:e.links){
        const auto &other=library.rows.at(link.target);
        html+="<p style='margin:4px 0 10px'><a style='color:"+teal()+"' href='match:"+n(link.target)+"'><b>"+
            escape(other.name)+"  ↗</b></a>";
        if(link.retailer)html+=" &nbsp; <b style='color:"+ink()+"'>"+L("Retailer only · verify first","ترشيح متجر فقط، راجع الإصدار")+"</b>";
        if(!link.note.isEmpty())html+="<br>"+escape(link.note);
        html+="</p>";
    }
    if(valid&&e.links.isEmpty())html+=profile>=0&&m.remote()?L("Standalone controller","وحدة تحكم مستقلة"):
        L("No confirmed match for this revision.","مفيش توافق مؤكد للإصدار ده.");
    if(admin)html+="<p style='color:"+muted()+"'>"+profileSpecs(m)+"</p>";
    details->setHtml("<div dir='"+S(ar?"rtl":"ltr")+"'>"+html+"</div>");
    details->verticalScrollBar()->setValue(0);
    details->setVisible(valid);
}
void clearCatalogFilters(){starredOnly=false;pinnedPen=-1;trail.clear();browse({0,-1,-1,{}});}
void catalogPage(){
    library.build(cat);
    starredOnly=false;trail.clear();pinnedPen=-1;scope=0;
    auto w=new QWidget;stack->addWidget(w);
    auto v=col(w,0);
    auto liveBar=row(v);
    connectedLink=btn("",[this]{if(connectedEntry()<0)pickModel();else openConnected();});
    connectedLink->setStyleSheet("color:"+successInk()+";background:"+wash()+";border-radius:8px;padding:6px;");
    connectedLink->setSizePolicy(QSizePolicy::Ignored,QSizePolicy::Fixed);
    liveBar->addWidget(connectedLink,1);
    changeDevice=btn(L("Change model","تغيير الموديل"),[this]{pickModel();});
    liveBar->addWidget(changeDevice);
    auto top=row(v);
    returnLink=btn(L("Back","رجوع"),[this]{if(!trail.isEmpty())browse(trail.takeLast());});
    top->addWidget(returnLink);
    search=new QLineEdit;
    search->setPlaceholderText(L("Search tablet, pen, model or USB ID","ابحث باسم الجهاز أو القلم أو كود الموديل أو USB"));
    search->setClearButtonEnabled(true);search->setMinimumWidth(110);top->addWidget(search,1);
    for(int i=0;i<3;++i){
        auto b=scopeBtn[i]=btn(i==0?L("All","الكل"):i==1?L("Devices","الأجهزة"):L("Pens","الأقلام"),[this,i]{
            scope=i;trail.clear();pinnedPen=-1;
            QSignalBlocker lock(removed);removed->setChecked(false);filter();
        });
        b->setCheckable(true);top->addWidget(b);
    }
    manageCatalog=btn(L("Manage","إدارة"),[]{});
    auto menu=new QMenu(manageCatalog);manageCatalog->setMenu(menu);
    addAction=menu->addAction(L("Add model","إضافة موديل"),[this]{editModel(-1);});
    editAction=menu->addAction(L("Edit profile","تعديل الموديل"),[this]{if(profileId()>=0)editModel(profileId());});
    deleteAction=menu->addAction("",[this]{
        int i=profileId();if(i<0)return;
        if(!removed->isChecked()&&!ask(this,L("Move profile to Deleted? History is kept.","تنقل ملف الفحص للمحذوفات؟ السجل هيفضل محفوظ.")))return;
        auto o=cat.edit[n(i)].toObject();o["deleted"]=!removed->isChecked();commitModel(i,o);
    });
    removed=new Toggle(L("Deleted profiles","المحذوفات"));removed->setParent(w);removed->hide();
    auto trash=menu->addAction(removed->text());trash->setCheckable(true);
    connect(trash,&QAction::toggled,removed,&QCheckBox::setChecked);
    connect(menu,&QMenu::aboutToShow,w,[=]{QSignalBlocker b(trash);trash->setChecked(removed->isChecked());});
    auto automatic=menu->addAction(L("Restore automatic detection","استعادة التعرّف التلقائي"),[this]{
        returnToAutomatic();
    });
    connect(menu,&QMenu::aboutToShow,w,[=]{automatic->setVisible(now().manual&&devices.contains(active));});
    top->addWidget(manageCatalog);manageCatalog->setVisible(!simpleMode);
    top->addWidget(btn(L("Back to test","رجوع للفحص"),[this]{go(0);}));
    auto body=row(v);body->setSpacing(12);v->setStretchFactor(body,1);
    auto results=new QVBoxLayout;body->addLayout(results,6);
    finderTools(results,menu);
    matches=label("",13,muted());fix(matches);results->addWidget(matches);
    gallery=new QListWidget;
    gallery->setViewMode(QListView::IconMode);gallery->setResizeMode(QListView::Adjust);
    gallery->setMovement(QListView::Static);gallery->setSpacing(0);
    gallery->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOn);
    gallery->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
    gallery->verticalScrollBar()->setSingleStep(36);gallery->setUniformItemSizes(true);
    gallery->setGridSize(QVector<QSize>{{231,179},{273,211},{323,248}}.value(pref.value("tileSize",0).toInt(),QSize(231,179)));
    gallery->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    gallery->setItemDelegate(new Tile(gallery));results->addWidget(gallery,1);
    auto panel=frame();body->addWidget(panel,4);panel->setMinimumWidth(320);
    auto box=col(panel,13);
    productName=label("",18,ink(),600);fix(productName);productName->setWordWrap(true);
    auto nameline=row(box);nameline->addWidget(productName,1);starProduct=btn("",[this]{toggleStar();});starProduct->setCheckable(true);
    starProduct->setFixedSize(40,35);starProduct->setStyleSheet("font-size:19px;padding:0;");nameline->addWidget(starProduct);
    productType=label("",13,teal(),600);box->addWidget(productType);
    variants=combo();variants->setSizePolicy(QSizePolicy::Ignored,QSizePolicy::Fixed);
    variants->setAccessibleName(L("Edition","الإصدار"));box->addWidget(variants);
    picture=new photos::View;box->addWidget(picture,5);
    auto tools=row(box);
    expandPhoto=btn(L("Enlarge","تكبير الصورة"),[this]{zoomCatalog();});
    nextAngle=btn("",[this]{
        if(photosShown.isEmpty())return;
        angle=(angle+1)%photosShown.size();picture->showPhoto(photosShown[angle]);
        nextAngle->setText(angleCaption());
    });
    tools->addWidget(expandPhoto);tools->addWidget(nextAngle);tools->addStretch();
    cue=label("",13,ink());fix(cue);cue->setWordWrap(true);box->addWidget(cue);
    pairHeading=label("",14,ink(),600);box->addWidget(pairHeading);
    details=new QTextBrowser;details->setOpenLinks(false);details->setMinimumHeight(90);
    details->setStyleSheet("QTextBrowser{border:0;padding:0;background:transparent;}");
    box->addWidget(details,3);
    connect(details,&QTextBrowser::anchorClicked,w,[this](QUrl url){
        if(url.scheme()=="match"){bool ok=false;int i=url.path().toInt(&ok);if(ok)followPair(i);return;}
        if(url.scheme()=="vendor"&&profileId()>=0){
            auto r=vendor_pages::get(profileId());if(!r||cat.get(profileId()).deleted)return;
            if(url.path()=="copy")qApp->clipboard()->setText(r->search);
            else if(url.path()=="open")openDriverPage(r->url);
            else if(url.path()=="centre")openDriverPage(r->centre);
        }else if(url.scheme()=="https")QDesktopServices::openUrl(url);
    });
    auto buttons=row(box);
    useProfile=btn(L("Use for test","اختيار للفحص"),[this]{chooseModel();},"primary");
    supportProfile=btn(L("Test support","دعم الفحص"),[this]{
        if(profileId()<0)return;
        catalogSupport=profileId();openDiagnostics(4);
    });
    compareAction=btn("",[this]{compareProducts();});
    compareAction->setStyleSheet("QPushButton{padding:0 5px;color:"+teal()+";font-weight:600;background:"+wash()+"}QPushButton:hover{border:1px solid "+teal()+"}");
    buttons->addWidget(useProfile,1);buttons->addWidget(supportProfile);buttons->addWidget(compareAction,1);
    for(auto b:{useProfile,supportProfile})b->setStyleSheet("padding:0 6px;font-size:13px;");
    connect(search,&QLineEdit::textChanged,w,[this]{trail.clear();filter();});
    connect(removed,&QCheckBox::toggled,w,[this]{starredOnly=false;scope=1;trail.clear();pinnedPen=-1;filter();});
    connect(gallery,&QListWidget::currentRowChanged,w,[this]{displayDetails();});
    connect(gallery,&QListWidget::itemDoubleClicked,w,[this]{zoomCatalog();});
    connect(variants,QOverload<int>::of(&QComboBox::currentIndexChanged),w,[this](int i){
        if(i<0||!gallery->currentItem())return;
        const int id=variants->itemData(i).toInt();auto m=cat.get(id);
        auto it=gallery->currentItem();it->setData(Qt::UserRole,id);it->setData(Qt::UserRole+1,m.photo);
        it->setData(Qt::UserRole+2,m.code);it->setText(m.name);it->setToolTip(m.name);displayDetails();
    });
}
void filter(int wanted=-1,int preferred=-1){
    QSignalBlocker lock(gallery);
    if(wanted<0){
        preferred=gallery->currentItem()?profileId():now().model;
        wanted=gallery->currentItem()?entryId():library.byProfile.value(preferred,-1);
    }
    gallery->clear();
    S term=photos::searchToken(search->text());
    if(term.isEmpty())term=search->text().trimmed();
    if(term=="G960PLUS"||term=="G960PLUSE")term="G960SPLUS";
    for(int i=0;i<3;++i)scopeBtn[i]->setChecked(scope==i);
    const auto marked=favorites();starFilter->setChecked(starredOnly);
    int selected=0;
    for(int id=0;id<library.rows.size();++id){
        const auto &e=library.rows.at(id);
        if(starredOnly&&!marked.contains(e.stable))continue;
        if((scope==1&&e.pen)||(scope==2&&!e.pen)||!e.matches(term))continue;
        int profile=-1,matched=-1;
        for(int p:e.profiles){
            const auto &m=cat.list.at(p);
            if(m.deleted!=removed->isChecked())continue;
            if(profile<0||preferred==p)profile=p;
            if(!term.isEmpty()&&(matched<0||p==preferred)&&e.profiles.size()>1&&
               photos::searchToken(m.name+" "+m.code+" "+m.usb).contains(term))matched=p;
        }
        if(matched>=0)profile=matched;
        if(profile<0&&(removed->isChecked()||(!e.profiles.isEmpty()&&e.links.isEmpty())))continue;
        auto m=cat.get(profile);
        if(id==wanted)selected=gallery->count();
        const S name=profile>=0&&e.profiles.size()==1?m.name:e.name;
        auto it=new QListWidgetItem(name,gallery);
        it->setData(Qt::UserRole,profile);
        it->setData(Qt::UserRole+1,profile>=0?m.photo:e.files.value(0));
        it->setData(Qt::UserRole+2,e.pen?L("Pen","قلم"):(profile>=0?m.code:e.code));
        it->setData(Qt::UserRole+3,id);it->setToolTip(name);
    }
    matches->setText((removed->isChecked()?L("Deleted profiles","المحذوفات"):pinnedPen>=0?
        L("Choose another to compare with ","اختار التاني للمقارنة مع ")+S("\u200e")+library.rows[pinnedPen].name:
        L("Results","نتائج البحث"))+(pinnedPen<0?"    ·    "+n(gallery->count()):S()));
    if(gallery->count()){gallery->setCurrentRow(selected);gallery->scrollToItem(gallery->currentItem());}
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
    clean.model = a.model;clean.penOverride=a.penOverride;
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
    applyDeviceModel(chosen);
}
void applyDeviceModel(int chosen) {
    if(chosen<0||chosen>=cat.list.size()||cat.get(chosen).deleted)return;
    auto key=active;
    if (chosen!=now().model && !resetSession())
        return;
    if(key!=active)return;
    auto &s = now();
    if(chosen!=s.model){
        cancelRoute();simpleReview=false;s.model=chosen;restorePen(s);
        if(model().remote())s.task=Controls;
    }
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
    library.build(cat);trail.clear();pinnedPen=-1;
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
