#include <QPainterPath>
#include <QStylePainter>
#include <QStyleOptionComboBox>
#include <QWindow>
#include "surface.h"
#include "branding.h"
#include "wintab.h"
#include "xp_sdk.h"
#include "qt-original/v18_test_page.h"
#include "gui/penlab18_text.h"
#include "original/identification.h"
#include "graph.h"
#include "interface.h"
#ifdef DRIVER_CHECK
#include "driver.h"
#endif
#ifdef Q_OS_WIN
#include <qt_windows.h>
#endif
static bool demo = false;
static QLabel *label(S text, int size = 14, S color = {}, int weight = 400) {
    auto l = new QLabel(text);
    l->setTextFormat(Qt::PlainText);
    l->setStyleSheet("background:transparent;font-size:" + n(size) +
                     "px;color:" + (color.isEmpty() ? ink() : color) + ";font-weight:" + n(weight) + ";");
    return l;
}
static QIcon symbol(int i, S c) {
    QPixmap pic(52, 52);
    pic.fill(Qt::transparent);
    QPainter p(&pic);
    p.scale(2, 2);
    p.setRenderHint(QPainter::Antialiasing);
    p.setPen(QPen(QColor(c), 1.7, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    auto line = [&](int x, int y, int u, int v) { p.drawLine(x, y, u, v); };
    auto box = [&](int x, int y, int w, int h) { p.drawRoundedRect(x, y, w, h, 2, 2); };
    switch (i) {
    case 0:
        box(3, 4, 20, 18);
        line(10, 5, 10, 21);
        break;
    case 1:
        line(5, 21, 7, 15);
        line(5, 21, 11, 19);
        line(7, 15, 18, 4);
        line(18, 4, 22, 8);
        line(22, 8, 11, 19);
        line(8, 15, 11, 18);
        break;
    case 2:
        box(3, 4, 20, 14);
        line(13, 18, 13, 22);
        line(8, 22, 18, 22);
        break;
    case 3:
        for (int x : {4, 15})
            for (int y : {4, 15})
                box(x, y, 7, 7);
        break;
    case 4:
        p.drawArc(3, 3, 20, 20, 160 * 16, -308 * 16);
        line(3, 5, 3, 10);
        line(3, 10, 8, 10);
        line(13, 7, 13, 13);
        line(13, 13, 18, 15);
        break;
    case 5:
        line(2, 14, 7, 14);
        line(7, 14, 11, 5);
        line(11, 5, 15, 21);
        line(15, 21, 19, 12);
        line(19, 12, 24, 12);
        break;
    case 6:
        for (int x : {6, 13, 20}) {
            line(x, 4, x, 22);
            p.setBrush(QColor(c));
            p.drawEllipse(QPoint(x, x == 13 ? 16 : 9), 2, 2);
        }
        break;
    case 7:
        for (int x : {4, 22})
            for (int y : {4, 22}) {
                line(x, y, x == 4 ? 10 : 16, y);
                line(x, y, x, y == 4 ? 10 : 16);
            }
        break;
    case 12:
        line(3,12,13,3);line(13,3,23,12);line(6,10,6,22);line(20,10,20,22);line(6,22,20,22);box(11,15,4,7);break;
    case 8:
        p.drawArc(4, 4, 18, 18, 120 * 16, 296 * 16);
        line(16, 3, 20, 6);
        line(20, 6, 15, 9);
        break;
    case 9:
        box(4, 4, 18, 18);
        line(6, 19, 12, 12);
        line(12, 12, 16, 16);
        line(16, 16, 20, 12);
        p.drawEllipse(15, 7, 3, 3);
        break;
    case 11:
        line(13,22,13,4);line(10,7,13,4);line(16,7,13,4);
        line(13,17,6,11);line(6,11,6,8);p.drawEllipse(4,5,4,4);
        line(13,15,20,10);line(20,10,20,7);box(18,4,4,4);
        p.setBrush(QColor(c));p.drawEllipse(11,20,4,4);
        break;
    case 10:
        line(6, 6, 20, 20);
        line(6, 20, 20, 6);
        break;
    }
    p.end();
    pic.setDevicePixelRatio(2);
    return QIcon(pic);
}
template <typename F> static QPushButton *btn(S text, F click, S style = {}) {
    auto b = new QPushButton(text);
    b->setObjectName(style);
    b->setMinimumHeight(34);
    b->setCursor(Qt::PointingHandCursor);
    b->setAutoDefault(false);
    QObject::connect(b, &QPushButton::clicked, b, [click] { click(); });
    return b;
}
template <typename F> static QPushButton *iconBtn(int i, S tip, F f) {
    auto b = btn("", f);
    b->setIcon(symbol(i, ink()));
    b->setIconSize({21, 21});
    b->setToolTip(tip);
    b->setAccessibleName(tip);
    b->setFixedWidth(42);
    return b;
}
static QFrame *frame() {
    auto f = new QFrame;
    f->setObjectName("card");
    return f;
}
static QVBoxLayout *col(QWidget *w, int m = 12) {
    auto b = new QVBoxLayout(w);
    b->setContentsMargins(m, m, m, m);
    b->setSpacing(9);
    return b;
}
static QHBoxLayout *row(QBoxLayout *v) {
    auto r = new QHBoxLayout;
    r->setSpacing(8);
    v->addLayout(r);
    return r;
}
#include "widgets.h"
static void fix(QLabel *l) {
    l->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
    l->setMinimumWidth(1);
}
static S escape(S s) {
    return s.toHtmlEscaped();
}
static S legacy() {
    return QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation) + "/" + branding::previousPublisher() + "/PenLab12";
}
#include "studio.h"
static S theme() {return studioTheme();}
static bool ask(QWidget *w, S s) {
    QMessageBox box(QMessageBox::Question,branding::title(),s,QMessageBox::Yes|QMessageBox::No,w);
    box.setStyleSheet(theme());box.setTextFormat(Qt::PlainText);
    box.setLayoutDirection(ar?Qt::RightToLeft:Qt::LeftToRight);
    box.button(QMessageBox::Yes)->setText(L("Yes","نعم"));box.button(QMessageBox::No)->setText(L("No","لا"));
    box.setDefaultButton(QMessageBox::No);
    return box.exec()==QMessageBox::Yes;
}
static void info(QWidget *w, S s) {
    QMessageBox box(QMessageBox::Information,branding::title(),s,QMessageBox::Ok,w);
    box.setStyleSheet(theme());box.setTextFormat(Qt::PlainText);
    box.setLayoutDirection(ar?Qt::RightToLeft:Qt::LeftToRight);
    box.button(QMessageBox::Ok)->setText(L("OK","موافق"));
    box.exec();
}
#include "usb_check.h"
#include "display_guide.h"
#include "coach.h"
#include "guided_steps.h"
#include "driver_hints.h"
#include "shortcut_guard.h"
#include "readouts.h"
#include "findings.h"
#include "service_export.h"
#include <QMenu>
#include "photo_browser.h"
struct Lab : QWidget, QAbstractNativeEventFilter {
    UsbCheckState usb;
    UsbCheckPage *usbPage=nullptr;
    bool needsUsbReview(const Session &a) const {return needsUsbReview(a,active);}
    bool needsUsbReview(const Session &a,const S &key) const {
        if(!usb.belongsTo(key) || usb.revision<=a.usbRevisionAtReset)return false;
        for(const auto &trial:usb.runs)
            if(trial.result!=usbcheck::Result::stable||trial.stream.gapCount||trial.stream.pendingGap(trial.elapsed))return true;
        return false;
    }
    S monitoredPanel,usbInput;
    void routePen(){
        const bool testingUsb=!usbInput.isEmpty()&&page==6;
        engine.select((testingUsb?usbInput:active).toStdWString(),testingUsb?false:now().direct);
    }
    bool controlsActive(){
        return prepared && page==0 && now().running && now().task==Controls &&
            devices.contains(active) && Session::applicable(Controls,model()) &&
            !qobject_cast<QLineEdit *>(focusWidget()) && QApplication::activeWindow()==this;
    }
    void syncPad() {
        const bool on=controlsActive();
        if(!on && !monitoredPanel.isEmpty()){
            auto it=sessions.find(monitoredPanel);
            if(it!=sessions.end())it->leavePanel();
        }
        monitoredPanel=on?active:S();
        // Keep passive Raw Input subscriptions. An SDK open can switch some
        // devices into proprietary mode even after the worker exits.
        engine.monitorPad(on);
    }
    sensor::Engine engine;
    sensor::WinTab wintab;
    bool wt = false;
    Catalog cat;
    QSettings pref{path("preferences.ini"), QSettings::IniFormat};
    QMap<S, Device> devices;
    QMap<S, Session> sessions;
    S active;
    bool awaitingChoice=false;
    QVector<Obj> pendingReports;
    S lastInterrupted;
    QPushButton *interruptionAction=nullptr;
    Session &now() { return sessions[active]; }
    Model model() { auto &a=now();return a.penModel(cat.get(a.model)); }
    QWidget *side = nullptr, *stage = nullptr, *testBody = nullptr, *tools = nullptr, *metrics = nullptr,
            *focusBar = nullptr, *normal = nullptr;
    QVBoxLayout *body = nullptr, *mainCol = nullptr;
    QVector<QPushButton *> nav;
    QStackedWidget *stack = nullptr;
    QLabel *title = nullptr, *subtitle = nullptr, *mode = nullptr, *tips = nullptr, *status = nullptr,
           *pressure = nullptr, *stats = nullptr, *source = nullptr, *state = nullptr, *displayHelp = nullptr,
           *mini = nullptr;
    QComboBox *deviceList = nullptr, *route = nullptr, *screens = nullptr, *pattern = nullptr, *speed = nullptr;
    QListWidget *tasks = nullptr, *gallery = nullptr, *past = nullptr;
    QLineEdit *search = nullptr, *historySearch = nullptr, *serial = nullptr;
    QProgressBar *bar = nullptr;
    QPushButton *start = nullptr, *expand = nullptr, *next = nullptr, *again = nullptr, *saveBtn = nullptr,
                *backTest = nullptr;
    QCheckBox *removed = nullptr;
    QTextBrowser *details = nullptr, *reportView = nullptr, *inventory = nullptr;
    Surface *canvas = nullptr;
    QVector<Obj> records;
    int page = 0;
    LiveReadout *meter=nullptr;
    bool showOther = false, extra = false, fold = false, focusMode = false, maximized = false, refreshSoon = false,
         prepared = false;
    QTimer updateUi, rescan;
    QElapsedTimer clock,savedClock;
    QRect normalRect;
    QLabel *connection=nullptr,*taskTitle=nullptr,*instruction=nullptr,*delta=nullptr,*summary=nullptr,
           *pressureNote=nullptr,*verdict=nullptr,*thumb=nullptr;
    QScrollArea *detailsArea=nullptr,*panelScroll=nullptr;
    QPushButton *metricsButton=nullptr,*newTest=nullptr;
    SignalGraph *graph=nullptr;
    QWidget *otherHead=nullptr;
    bool detailsOpen=false;
#include "home.inc"
#include "experience.inc"
#include "draw_tools.inc"
#include "manual.inc"
#include "advanced.inc"
#include "guided.inc"
    Lab() {
        installStudioFonts();
        usb.bindInput=[this](S key){
            usbInput=key;
            routePen();
        };
        setWindowIcon(QIcon(assets + "/studio.ico"));
        setObjectName("desk");
        setMinimumSize(820, 568);
        resize(1280, 788);
        clock.start();
        // New users start with guidance. Preserve the full workspace on an upgrade.
        if(!pref.contains("experience"))pref.setValue("experience",demo||pref.contains("legacyChecked")?1:0);
        restoreLegacyPreferences();
        usb.watch.open=pref.value("usbMode",0).toInt()==1;
        usb.watch.minutes=QVector<int>{5,15,30,60,120,240,480}.value(pref.value("watchDuration",1).toInt(),15);
        cat.load();
        auto root = new QVBoxLayout(this);
        root->setContentsMargins(0, 0, 0, 0);
        rebuild();
        if(pref.value("rememberWindow",true).toBool())restoreGeometry(pref.value("window").toByteArray());
        go(demo?0:(simpleMode?8:qBound(0,pref.value("startPage",8).toInt(),8)));
        engine.attach((void *)winId());
        qApp->installNativeEventFilter(this);
        qApp->installEventFilter(this);
        connect(&updateUi, &QTimer::timeout, this, [this] {
            if (page == 0 && now().running) {
                auto &t=now().probe.trial;
                if(t.sinceMotion.isValid()&&t.checkSilence(int(t.sinceMotion.elapsed()))){
                    now().dirty=true;
                    logActivity(deviceList->currentText()+L("   ·   No pen samples for 1.2 seconds. Check for a deliberate pause.","   ·   مفيش عينات قلم لمدة ١٫٢ ثانية. راجع لو وقفت بإيدك."));
                }
                refreshMetrics();
                if(now().task==Dropouts&&now().continuity.stale())canvas->update();
            }
        });
        connect(qApp,&QApplication::focusChanged,this,[this](QWidget*,QWidget*){if(prepared)syncPad();});
        // Throttle numeric readouts only. Packet processing and canvas updates remain immediate.
        updateUi.start(readoutPeriod());
        connect(&safetySave,&QTimer::timeout,this,[this]{checkpoint();});
        safetySave.start(1000*qBound(15,pref.value("recoverySeconds",60).toInt(),600));
        rescan.setSingleShot(true);
        connect(&rescan, &QTimer::timeout, this, [this] { scan(); });
        rescan.start(5);
        new QShortcut(QKeySequence("Alt+Right"),this,[this]{advanceStep(ar?-1:1);});
        new QShortcut(QKeySequence("Alt+Left"),this,[this]{advanceStep(ar?1:-1);});
        new QShortcut(QKeySequence("Ctrl+R"),this,[this]{redoStep();});
        new QShortcut(QKeySequence(Qt::Key_F11), this, [this] {
            if (!page && !simpleReview)
                full(!focusMode);
        });
        new QShortcut(QKeySequence(Qt::Key_Escape), this, [this] {
            if (focusMode)
                full(false);
        });
        for(int i=0;i<3;++i){
            auto action=new QShortcut(QKeySequence(Qt::Key_1+i),canvas,[this,i]{
                if(!simpleMode && focusMode && now().task==Coverage && now().probe.trial.id<0)density->setCurrentIndex(i);
            });
            action->setContext(Qt::WidgetShortcut);
        }
        new QShortcut(QKeySequence(Qt::Key_N), this, [this] {
            if (!page && now().task == Coverage && now().running && !qobject_cast<QLineEdit *>(focusWidget())) {
                redoStep();
            }
        });
    }
    ~Lab() {usb.bindInput={};usb.stop();prepared=false;  qApp->removeEventFilter(this); qApp->removeNativeEventFilter(this); }
    void paintEvent(QPaintEvent *) override {
        // On a cold start a newly applied style can leave the top-level palette unchanged.
        QPainter painter(this);
        painter.fillRect(rect(),QColor(bg()));
    }
    void closeEvent(QCloseEvent *e) override {
        flushInterrupted();
        if(!pendingReports.isEmpty() && !demo &&
           !ask(this,L("Some disconnected tests could not be saved. Close and discard them?",
                       "في فحوصات لأجهزة اتفصلت ولسه ما اتحفظتش. تقفل وتتجاهلها؟"))){
            e->ignore();
            return;
        }
        for (auto &a : sessions)
            if (a.dirty && !demo) {
                if (!ask(this, L("Discard unsaved tests?", "تجاهل الفحوصات غير المحفوظة؟"))) {
                    e->ignore();
                    return;
                }
                break;
            }
        if(!demo){
            safetySave.stop();
            for(const auto &a:sessions)if(a.dirty)dropDraft(a.id);
        }
        if (focusMode)
            full(false);
        if(pref.value("rememberWindow",true).toBool())pref.setValue("window", saveGeometry());
        else pref.remove("window");
        pref.sync();
        e->accept();
    }
    int tabletCount=0;
    sensor::Diagnostics diagnostics;
    QPushButton *foldButton=nullptr;
    QLabel *brand=nullptr,*companyCaption=nullptr;
    QPushButton *foot=nullptr;
    static QPushButton *glitchLink(bool sidebar){
        auto b=btn("Developed by Glitch   ↗",[]{
            QDesktopServices::openUrl(QUrl("https://github.com/mohamedsaid5"));
        },"glitchProfile");
        b->setAccessibleName("Developed by Glitch · GitHub");
        b->setToolTip(L("Open Glitch on GitHub","افتح حساب Glitch على GitHub")+"   ↗   github.com/mohamedsaid5");
        b->setLayoutDirection(Qt::LeftToRight);b->setCursor(Qt::PointingHandCursor);
        b->setFocusPolicy(Qt::StrongFocus);b->setMinimumHeight(sidebar?27:38);
        b->setStyleSheet("QPushButton#glitchProfile{font-size:"+n(sidebar?12:16)+"px;font-weight:600;text-decoration:underline;"
            "color:"+(sidebar?S("#b9d8ff"):teal())+";background:transparent;border:1px solid transparent;border-radius:6px;padding:0 2px;}"
            "QPushButton#glitchProfile:hover,QPushButton#glitchProfile:focus{background:"+(sidebar?S("#303849"):wash())+
            ";border:1px solid "+(sidebar?S("#99bbff"):teal())+";}");
        return b;
    }
    QCheckBox *settingsFold=nullptr;
    bool loaded[9]={};
    // Keep the live canvas, packet stream, all child pages and their focus intact.
    void foldSidebar(bool value) {
        fold=value;
        pref.setValue("fold",fold);
        side->setFixedWidth(fold?62:182);
        compactModeSwitch();
        if(companyCaption)companyCaption->setVisible(!fold&&!branding::company.isEmpty());
        brand->setVisible(!fold);foot->setText(fold?S("↗"):S("Developed by Glitch   ↗"));
        foldButton->setText(fold?S():L("  Collapse","  طي القائمة"));
        const S caption=fold?L("Expand sidebar","فتح القائمة"):L("Collapse sidebar","طي القائمة");
        foldButton->setToolTip(caption);foldButton->setAccessibleName(caption);
        foldButton->setIcon(ui::icon(fold?ui::Next:ui::Previous,"#bdd0d8"));
        for(auto *b:nav)b->setText(fold?S():"  "+b->accessibleName());
        if(settingsFold)settingsFold->setChecked(fold);
        fitPanels();
    }
    // Only instantiate a page on first use. Keep stable indexes for navigation and shortcuts.
    void ensurePage(int i) {
        if(loaded[i])return;
        loaded[i]=true;
        QWidget *slot=stack->widget(i);
        switch(i) {
        case 8:homePage();break;
        case 1:displayPage();break;
        case 2:catalogPage();break;
        case 3:historyPage();break;
        case 4:statePage();break;
        case 5:optionsPage();break;
        case 7:diagnosticPage();break;
        case 6:
            usbPage=new UsbCheckPage(usb,[this]{return devices;},[this]{return active;},[this]{scan();},simpleMode);
            stack->addWidget(usbPage);break;
        default:return;
        }
        auto *w=stack->widget(stack->count()-1);
        stack->removeWidget(w);
        stack->removeWidget(slot);
        delete slot;
        stack->insertWidget(i,w);
    }
    void rebuild() {
        plan={};routeStrip=nullptr;homeName=nullptr;drawer=nullptr;
        const bool replacing=normal!=nullptr;
        if(focusMode)full(false);
        setUpdatesEnabled(false);
        prepared = false;
        applyExperience();
        branding::load(pref);
        setWindowTitle(branding::title("PenLab 2.1.0 Beta"));
        ar = pref.value("ar", false).toBool();
        dark = pref.value("followOS",false).toBool()?qApp->palette().color(QPalette::Window).lightness()<128:pref.value("dark", false).toBool();
        fold = pref.value("fold", QGuiApplication::primaryScreen()->availableGeometry().width()<1080).toBool();
        extra=pref.value("showAll",true).toBool();
        if (normal) {
            layout()->removeWidget(normal);
            normal->hide();
            normal->deleteLater();
        }
        usbPage=nullptr;applySettings=nullptr;modeSwitch=nullptr;
        syncPreferences={};preferencesBook=nullptr;
        nav.clear();
        settingsAll=settingsFold=nullptr;
        allTestsAction=nullptr;
        showOther=!simpleMode&&pref.value("showOther",false).toBool();
        std::fill(std::begin(loaded),std::end(loaded),false);
        // Style just the new tree. Global stylesheet changes re-polish the retiring window,
        // hidden pages, popup lists and all previously created controls.
        setLayoutDirection(ar?Qt::RightToLeft:Qt::LeftToRight);
        normal=new QWidget;
        normal->setLayoutDirection(ar ? Qt::RightToLeft : Qt::LeftToRight);
        normal->setObjectName("workArea");
        normal->setAttribute(Qt::WA_StyledBackground);
        S sheet=theme();int fontPx=qBound(12,pref.value("fontPx",14).toInt(),16);
        int controls=pref.value("densityUI",0).toInt();
        sheet.replace("font-size:14px;color:"+ink()+";}","font-size:"+n(fontPx)+"px;color:"+ink()+";}");
        if(controls==2)sheet+="QComboBox,QLineEdit,QSpinBox,QPushButton#nav,QPushButton#chosen{min-height:40px;} QPushButton{padding:0 14px;}";
        if(controls==1)sheet+="QComboBox,QLineEdit,QSpinBox{min-height:27px;} QPushButton{padding:0 6px;}";
        normal->setStyleSheet(sheet+"QWidget#workArea{background-color:"+bg()+";}");
        layout()->addWidget(normal);
        auto shell = new QHBoxLayout(normal);
        shell->setContentsMargins(0, 0, 0, 0);
        shell->setSpacing(0);
        auto panel = new QFrame;
        side = panel;
        side->setObjectName("side");
        shell->addWidget(side);
        auto panelCol=col(side,10);
        panelCol->setSpacing(4);
        side->setFixedWidth(fold?62:182);
        auto logo=new QLabel;
        logo->setPixmap(windowIcon().pixmap(34,34));
        logo->setAlignment(Qt::AlignCenter);
        panelCol->addSpacing(6);
        auto wordmark=row(panelCol); wordmark->setSpacing(9);wordmark->addWidget(logo);
        brand=label("PenLab",19,"white",600);
        brand->setAlignment(Qt::AlignCenter);
        wordmark->addWidget(brand);brand->setAlignment(Qt::AlignVCenter|(ar?Qt::AlignRight:Qt::AlignLeft));wordmark->setStretchFactor(brand,1);
        companyCaption=label("",12,"#bdc9ec",500);
        companyCaption->setObjectName("companyName");fix(companyCaption);
        companyCaption->setAlignment(Qt::AlignCenter);companyCaption->ensurePolished();
        companyCaption->setText(companyCaption->fontMetrics().elidedText(branding::company,Qt::ElideRight,156));
        companyCaption->setAccessibleName(branding::company);
        const auto tip=Qt::convertFromPlainText(branding::company);
        companyCaption->setToolTip(tip);logo->setToolTip(tip);
        panelCol->addWidget(companyCaption);
        panelCol->addSpacing(6);
        makeModeSwitch(panelCol);
        foldButton=btn("",[this]{foldSidebar(!fold);},"nav");
        foldButton->setIconSize({20,20});
        auto divide=[&]{panelCol->addSpacing(6);auto sep=new QFrame;sep->setObjectName("divider");panelCol->addWidget(sep);panelCol->addSpacing(6);};
        divide();
        S names[]={L("Test","الفحص"),L("Display test","اختبار الشاشة"),L("Catalog","الكتالوج"),
                   L("History","السجل"),L("Device status","حالة الأجهزة"),L("Settings","الإعدادات"),L("USB check","فحص USB"),L("Diagnostics","التشخيص"),L("Home","الرئيسية")};

        for(int i=0;i<9;++i){
            auto b=btn(fold?"":"  "+names[i],[this,i]{
                go(i);
            },"nav");
            b->setIcon(symbol(i==8?12:i==7?5:i==6?11:i+1,"#b4b5c3"));
            b->setIconSize({20,20});
            b->setToolTip(names[i]);b->setAccessibleName(names[i]);
            nav<<b;
        }
        for(int i:{8,0,7,6,1,4})panelCol->addWidget(nav[i]);
        if(!simpleMode)divide();
        for(int i:{2,3})panelCol->addWidget(nav[i]);
        if(simpleMode)for(int i:{7,4})nav[i]->hide();
        panelCol->addStretch();
        panelCol->addWidget(nav[5]);panelCol->addWidget(foldButton);
        divide();foot=glitchLink(true);
        panelCol->addWidget(foot);
        foldSidebar(fold);
        stage = new QWidget;
        shell->addWidget(stage, 1);
        mainCol = col(stage, 0);
        mainCol->setSpacing(0);
        otherHead=new QWidget;
        mainCol->addWidget(otherHead);
        auto head=new QHBoxLayout(otherHead);
        head->setContentsMargins(5,15,5,11);
        title = label("", 22, ink(), 600);
        head->addWidget(title);
        head->addStretch();
        status = label("", 13, muted());
        head->addWidget(status);
        head->addWidget(iconBtn(8, L("Rescan devices", "تحديث الأجهزة"), [this] { scan(); }));
        stack = new QStackedWidget;
        mainCol->addWidget(stack, 1);
        testsPage();
        interruptionAction=btn("",[this]{
            flushInterrupted();
            const S id=lastInterrupted;
            go(3);
            historyPeriod->setCurrentIndex(0);historyStatus->setCurrentIndex(0);
            historySearch->clear();
            for(int i=0;i<past->count();++i){
                const int row=past->item(i)->data(Qt::UserRole).toInt();
                if(records.at(row)["id"].toString()==id){past->setCurrentRow(i);break;}
            }
        });
        interruptionAction->setMinimumHeight(34);
        interruptionAction->setStyleSheet("font-size:12px;padding:2px 4px");
        auto panelActions=static_cast<QVBoxLayout *>(state->parentWidget()->layout());
        panelActions->insertWidget(0,interruptionAction);
        updateInterruptionAction();
        loaded[0]=true;
        for(int i=1;i<9;++i)stack->addWidget(new QWidget);
        prepared=true;
        fitPanels();
        populate(replacing);
        go(page);
        setUpdatesEnabled(true);
    }
    void go(int i) {
        if(page==6&&i!=6&&usb.running())usb.stop();
        if(i==6)usb.gapLimit=qBound(25,pref.value("gapMs",65).toInt(),1000);
        if(focusMode && i!=0)full(false);
        if(page!=i)canvas->retirePointer();
        if (page != i)
            now().endStroke();
        ensurePage(i);
        page = i;
        if(i!=0)resetGuard();
        otherHead->setVisible(i!=0);
        mainCol->setContentsMargins(i?12:0,0,i?12:0,i?12:0);
        stack->setCurrentIndex(i);
        for (int j = 0; j < nav.size(); j++) {
            auto b = nav[j];
            const S style=i==j?"chosen":"nav";
            if(b->objectName()==style)continue;
            b->setObjectName(style);
            b->setIcon(symbol(j==8?12:j==7?5:j==6?11:j+1,i==j?"#c5cbff":"#b4b5c3"));
            b->style()->unpolish(b);
            b->style()->polish(b);
        }
        title->setText(nav[i]->toolTip());
        if (!i)
            refresh();
        if (i == 1)
            displayInfo();
        if (i == 2)openConnected();
        if (i == 3){
            history();
            if(!openingReview && pendingReports.isEmpty()){
                lastInterrupted.clear();updateInterruptionAction();
            }
        }
        if (i == 4)
            deviceInfo();
        if(i==8)updateHome();
        if(i==7)populateDiagnostic();
        if(i==6)usbPage->sync();
        if(i==5&&syncPreferences)syncPreferences();
        syncPad();
    }
    void scan() {
        
        if (wt) {
            wintab.close();
            wt = false;
            now().running = false;
            now().endStroke();
        }
        auto all = engine.scan(&diagnostics);
        devices.clear();
        for (auto &d : all)
            if (!d.key.empty())
                devices[str(d.key)] = d;
        populate();
        if(usbPage)usbPage->sync();
        if (page == 4)
            deviceInfo();
        if (page == 1)
            displayInfo();
    }
    void updateInterruptionAction(){
        if(!interruptionAction)return;
        const bool pending=!pendingReports.isEmpty();
        interruptionAction->setVisible(pending || !lastInterrupted.isEmpty());
        auto caption=pending ? L("Retry saving","أعد محاولة الحفظ")
                            : L("View interrupted test","افتح الفحص المتوقف");
        interruptionAction->setText(caption);
        interruptionAction->setToolTip(pending ?
            L("History is unavailable. Keep PenLab open and retry saving.",
              "تعذر الحفظ في السجل. سيب البرنامج مفتوح وأعد المحاولة."):
            L("Disconnected. Saved in History  #","الجهاز اتفصل. اتحفظ في السجل  #")+lastInterrupted);
    }
    void flushInterrupted(){
        while(!pendingReports.isEmpty() && appendReport(pendingReports.first(),true))
            pendingReports.removeFirst();
        if(!pendingReports.isEmpty())lastInterrupted=pendingReports.first()["id"].toString();
        updateInterruptionAction();
    }
    static S pickerName(const Device &d){
        S title=str(d.name);
        // Keep the original USB descriptor available in the tooltip and report.
        title.replace(QRegularExpression("[?\\x{fffd}]+")," · ");
        return title.simplified().remove(QRegularExpression("^(?:· *)+|(?: *·)+$"));
    }
    void populate(bool restyle=false) {
        QSignalBlocker b(deviceList);
        const bool lost=!active.isEmpty() && !devices.contains(active);
        QStringList removedKeys;
        bool interrupted=false;
        for(auto it=sessions.begin();it!=sessions.end();++it){
            if(it.key().isEmpty() || devices.contains(it.key()))continue;
            if(pref.value("soundEvents",false).toBool())QApplication::beep();
            logActivity(L("Device unplugged   ·   ","الجهاز اتفصل   ·   ")+str(it->identity.name));
            removedKeys.append(it.key());
            // Capture each unit separately, before clearing pressure or held keys.
            if(it->dirty && !it->id.isEmpty()){
                auto o=snapshotFor(it.key());
                o["interrupted"]=true;
                if(o["result"].toString()!="FAIL")o["result"]="REVIEW";
                pendingReports<<o;
                if(!interrupted || it.key()==active)lastInterrupted=it->id;
                interrupted=true;
            }
            it->running=false;
            it->endStroke();
        }
        flushInterrupted();
        if(lost){
            sessions[S()]=Session{};
            detailsOpen=false;
        }
        if(deviceList->view()->isVisible())deviceList->hidePopup();
        deviceList->clear();
        QMap<S,QVector<int>> matchingRows;
        tabletCount=0;
        for (auto it = devices.cbegin(); it != devices.cend(); ++it) {
            const Device &d = it.value();
            bool amb = false;
            int i = cat.identify(d, amb);
            const int saved=rememberedModel(d);
            if(saved>=0){i=saved;amb=false;}
            if (!d.candidate && i < 0 && !(showOther && d.usb))
                continue;
            bool fresh=!sessions.contains(it.key());
            auto &s = sessions[it.key()];
            if(fresh){
                configure(s);s.direct=s.direct&&d.direct;
                if(pref.value("soundEvents",false).toBool())QApplication::beep();
                logActivity(L("Device connected   ·   ","جهاز اتوصل   ·   ")+str(d.name));
                s.usbRevisionAtReset=usb.revision;
                s.gridMode=qBound(0,pref.value("gridStart",0).toInt(),2);
                int last=pref.value("resumeLastTask",true).toBool()?qBound(0,pref.value("lastTask",0).toInt(),int(Count)-1):Pressure;
                s.task=simpleMode?Pressure:(extra||basicTask(last)?last:Pressure);
                if(i>=0 && cat.get(i).remote())s.task=Controls;
            }
            if(!fresh && s.task==Controls)s.leavePanel();
            if(!fresh&&s.hardwareTransitions&&(s.identity.firmware!=d.firmware||s.identity.vidpid!=d.vidpid||
                 s.identity.driverVersion!=d.driverVersion || s.identity.driverProvider!=d.driverProvider)){
                const int oldTask=s.task;
                s.task=Controls;s.restartTask();s.task=oldTask;
            }
            s.identity = d;
            if (!s.manual && !s.running && !s.dirty) {
                if(s.model!=i||fresh){s.resetManualLayout();s.model=i;restorePen(s);}
                s.manual=saved>=0;
                s.ambig = amb;
            }
            S title = s.model < 0 ? pickerName(d) : cat.get(s.model).name;
            if(title.isEmpty())title=str(d.vidpid);
            const bool drawing=d.candidate || i>=0 || (s.manual && s.model>=0);
            if(drawing)++tabletCount;
            else title=L("Other USB  ·  ","USB آخر  ·  ")+title;
            const auto name=title+(s.ambig?L("   ·   Check model","   ·   راجع الموديل"):"");
            const int row=deviceList->count();
            matchingRows[name].append(row);
            deviceList->addItem(symbol(2,drawing?teal():muted()),name,it.key());
            auto tip=str(d.name)+"    "+str(d.vidpid);
            if(!d.serial.empty())tip+=L("    ·    Unverified serial  ","    ·    سيريال غير مؤكد  ")+str(d.serial);
            deviceList->setItemData(row,tip,Qt::ToolTipRole);
        }
        // Number all matching units, including the first. Never key a session by the serial.
        for(auto it=matchingRows.cbegin();it!=matchingRows.cend();++it){
            const auto &rows=it.value();
            if(rows.size()>1)
                for(int j=0;j<rows.size();++j)
                    deviceList->setItemText(rows[j],it.key()+L("    ·    Unit ","    ·    جهاز ")+n(j+1));
        }
        // Never choose another tablet on an operator's behalf after a loss.
        // With an empty list the next arrival can be selected, but never started.
        awaitingChoice=(lost || awaitingChoice) && deviceList->count()>0;
        deviceList->setPlaceholderText(awaitingChoice?
            L("Select a connected device","اختار جهاز متصل"):
            L("Waiting for a tablet", "في انتظار توصيل جهاز"));
        deviceList->setEnabled(deviceList->count()>0);
        int i = deviceList->findData(active);
        if (i < 0 && !awaitingChoice && deviceList->count()){
            i=0;
            for(int j=0;j<deviceList->count();++j){
                S key=deviceList->itemData(j).toString();
                if(devices.contains(key) && (devices[key].candidate || sessions[key].model>=0)){i=j;break;}
            }
        }
        deviceList->setCurrentIndex(i);
        status->setText(n(tabletCount)+"  "+L("connected","متصل"));
        connection->setText((tabletCount ? "●  " : "")+status->text());
        connection->setStyleSheet("background:transparent;font-size:12px;font-weight:600;color:"+(tabletCount?successInk():muted()));
        const S selected=deviceList->currentData().toString();
        if(restyle && selected==active){
            QSignalBlocker block(route);
            route->setCurrentIndex(wt ? 2 : now().direct ? 1 : 0);
            serial->setText(now().serial);
        }else selectDevice(selected);
        if(!removedKeys.isEmpty()){
            // Even on another page the hidden canvas must not point at an
            // erased session. A later reconnect at this path starts clean.
            canvas->s=&now();canvas->model=model();canvas->invalidate();
        }
        for(const auto &key:removedKeys)sessions.remove(key);
        if(page==8)updateHome();
        if(page==7&&!restyle)populateDiagnostic();
        if(page==3 && !restyle && (lost || (interrupted && reviewStack->currentIndex()==0)))
            history();
    }
    void selectDevice(S key) {
        if(key!=active&&plan.symptom>=0)cancelRoute();
        if(!key.isEmpty() && (!devices.contains(key)||deviceList->findData(key)<0))return;
        if(!key.isEmpty())awaitingChoice=false;
        if(deviceList->currentData().toString()!=key){
            QSignalBlocker b(deviceList);
            deviceList->setCurrentIndex(deviceList->findData(key));
        }
        if(focusMode && (!devices.contains(key)||key!=active)) full(false);
        if (wt && active!=key) {
            wintab.close();
            wt = false;
            now().running = false;
        }
        // An unrelated arrival/removal also triggers a rescan. Preserve the
        // current stroke when its own unit and input source are unchanged.
        if(active!=key){
            canvas->zoom=1.;meter->release();
            now().endStroke();
            now().running=false;now().down.clear();now().cancelTap();
            active=key;
            now().endStroke();
            if(profilePicker)fillTasks();
        }
        auto &s = now();
        if(s.probe.trial.id<0 && !extra && !basicTask(s.task))s.changeTask(model().remote()?Controls:Pressure);
        routePen();
        QSignalBlocker b(route);
        route->setCurrentIndex(wt ? 2 : s.direct ? 1 : 0);
        route->setEnabled(!active.isEmpty() && !s.running);
        serial->setText(s.serial);
        if(page==2&&loaded[2]&&(lastCatalogOwner!=active||lastCatalogModel!=s.model))openConnected();
        if(page==8)updateHome();
        if (!page)
            refresh();
        else syncPad();
    }
#include "classic-page.inc"
    void full(bool on) {
        if (focusMode == on)
            return;
        canvas->forgetMapping();
        now().endStroke();
        if (on) {
            if (!now().running) {
                if (active.isEmpty() || !devices.contains(active))
                    return;
                beginEnd(false);
                if (!now().running)
                    return;
            }
            if (now().task == Photo)
                selectTask(Draw);
            focusMode = true;
            maximized = isMaximized();
            normalRect = normalGeometry();
            auto parent = canvas->parentWidget();
            parent->layout()->removeWidget(canvas);
            canvas->setParent(this);
            normal->hide();
            layout()->addWidget(canvas);
            canvas->full = true;
            canvas->show();
            showFullScreen();
            canvas->setFocus();
            auto exit = btn(L("Exit   Esc", "رجوع   Esc"), [this] { full(false); });
            exit->setParent(canvas);
            exit->setStyleSheet(theme());
            focusBar = exit;
            exit->resize(102, 35);
            exit->move(12, 10);
            exit->show();
            mini = label("", 13, teal(), 600);
            mini->setParent(canvas);
            mini->setAttribute(Qt::WA_TransparentForMouseEvents);
            mini->move(126, 16);
            mini->show();
        } else {
            focusMode = false;
            canvas->full = false;
            focusBar->hide();
            focusBar->deleteLater();
            focusBar = nullptr;
            delete mini;
            mini = nullptr;
            layout()->removeWidget(canvas);
            drawingCol->insertWidget(drawingCol->indexOf(sketchTools)+1, canvas, 1);
            normal->show();
            fitPanels();
            canvas->show();
            if (maximized)
                showMaximized();
            else {
                showNormal();
                if (normalRect.isValid())
                    setGeometry(normalRect);
            }
        }
        canvas->invalidate();
        refreshMetrics();
    }
    // Change only the input route. The caller commits either a standard
    // task or an exercise before publishing any UI state.
    void prepareCanvas(int i) {
        if(now().task==Controls&&i!=Controls){
            engine.monitorPad(false);
            canvas->retirePointer();
            routePen();
        }
        meter->release();
        now().changeTask(i);
        panelScroll->verticalScrollBar()->setValue(0);
        detailsOpen=false;
    }
    void selectTask(int i) {
        if(!keepRoute&&plan.symptom>=0)cancelRoute();
        previewIndex=-1;
        if(i<0 || i>=Count)return;
        now().probe.finish();
        if(!simpleMode&&now().profile&&!showTask(i)){now().profile=0;fillTasks();}
        if(now().task!=i)prepareCanvas(i);
        if(!simpleMode)pref.setValue("lastTask",i);
        if(!simpleMode&&!extra&&!basicTask(i)){
            pref.setValue("showAll",true);
            fillTasks();
        }
        refresh();
    }
    void beginEnd(bool allowFull = true) {
        auto &a = now();
        if (a.running) {
            if (wt) {
                wt = false;
                wintab.close();
            }
            a.running = false;
            a.endStroke();
            refresh();
            return;
        }
        if (!devices.contains(active))
            return;
        auto m = model();
        if (route->currentIndex() == 2) {
            if (tabletCount != 1 || !devices.value(active).candidate || m.remote() || !wintab.open((void *)winId())) {
                route->setCurrentIndex(0);
                info(this,
                     L("WinTab needs a single connected pen tablet and a compatible driver. Auto is selected.",
                       "يتطلب WinTab تابلت واحدًا وتعريفًا متوافقًا. تم اختيار الوضع التلقائي."));
                return;
            }
            wt = true;
        }
        if(!Session::applicable(a.task,m)){
            auto i=visibleIndex(0,1);if(i>=0)a.changeTask(i);
        }
        logActivity(L("Started   ·   ","بدأ الفحص   ·   ")+deviceList->currentText());
        a.running = true;
        a.endStroke();
        if (a.id.isEmpty())
            // Fast reconnects can create several records in one second.
            // Keep numeric label codes while reducing collisions in History.
            a.id = QDateTime::currentDateTime().toString("yyMMddHHmmsszzz") +
                   n(QRandomGenerator::global()->bounded(100, 999));
        refresh();
        if (!simpleMode && allowFull && a.task!=Palm && a.task!=Photo && pref.value("wide", false).toBool())
            full(true);
    }
    void refresh() {
        auto &a = now();
        if(profilePicker&&a.probe.trial.id<0&&profilePicker->currentIndex()!=a.profile){QSignalBlocker b(profilePicker);profilePicker->setCurrentIndex(a.profile);}
        if(profilePicker&&a.probe.trial.id<0&&(a.profile||simpleMode))fillTasks();
        auto m = model();
        bool live = devices.contains(active);
        savedClock.invalidate();
        canvas->s = &a;
        canvas->waitingForSelection=awaitingChoice;
        canvas->model = m;
        if(live && a.task==Controls)
            a.panel.configure(a.identity,m,a.manual,a.ambig,!demo);
        if(!a.running || !a.havePoint)canvas->retirePointer();
        canvas->invalidate();
        QSignalBlocker block(tasks);
        tasks->setCurrentRow(a.task);
        subtitle->setText(m.id < 0 ? (live ? pickerName(devices.value(active))
                                           : (awaitingChoice||!lastInterrupted.isEmpty())?L("Device disconnected","الجهاز اتفصل")
                                           : L("No device selected", "لسه ما اخترتش جهاز"))
                                   : m.name);
        subtitle->setToolTip(subtitle->text());
        if(vendorQuick){
            const auto h=activeDriverHints();
            vendorQuick->setVisible(live&&!h.website.isEmpty()&&(!a.running || a.task==Controls || h.needsReview));
            vendorQuick->setText(vendor_pages::caption(h.destination)+" ↗");
            vendorQuick->setToolTip(h.status+"\n"+h.code+"\n"+h.website);
            if(live&&!a.running&&!h.status.isEmpty()){
                vendorQuick->setText(h.status+" ↗");
                vendorQuick->setAccessibleName(h.status+" · "+vendor_pages::caption(h.destination));
            }
        }
        mode->setVisible(live || m.id>=0);
        mode->setText((a.manual  ? L("Manual", "يدوي")
                       : a.ambig ? L("Possible match", "تطابق محتمل")
                       : live    ? L("Automatic", "تلقائي")
                                 : L("Preview", "معاينة")) +
                      "   " + str(devices.value(active).vidpid));
        start->setEnabled(live);
        mode->setMaximumWidth(qBound(142,(width()-side->width()-425)/3,260));
        mode->setToolTip(mode->text());
        mode->setText(mode->fontMetrics().elidedText(mode->text(),Qt::ElideRight,mode->maximumWidth()));
        start->setText(a.running ? L("End test", "إنهاء الفحص")
                       : a.dirty ? L("Resume", "استكمال")
                                 : L("Start test", "بدء الفحص"));
        saveBtn->setEnabled(!a.id.isEmpty());
        route->setEnabled(live && !a.running);
        again->setEnabled(live);
        newTest->setVisible(!a.running&&!a.id.isEmpty());
        serial->setText(a.serial);
        penlab18::SerialCandidate candidate;
        candidate.offer(str(a.identity.usbSerial),"USB");
        candidate.offer(str(a.identity.hidSerial),"HID");
        if(candidate.value.isEmpty())candidate.offer(str(a.identity.serial),"USB");
        bool inconsistent=!a.identity.usbSerial.empty() && !a.identity.hidSerial.empty() && a.identity.hidSerial!=a.identity.usbSerial;
        serial->setPlaceholderText(inconsistent?L("Serial mismatch • verify label","الأرقام مختلفة، راجع الملصق"):
                    !candidate.value.isEmpty()?candidate.value+L("  •  Unverified","  •  غير مؤكد"):L("Serial unavailable","السيريال غير متاح"));
        serial->setToolTip(L("Verify this serial on the device label. Type the printed value to correct it.",
                "الرقم غير مؤكد. راجعه على ملصق الجهاز واكتب الرقم المطبوع للتصحيح."));
        taskTitle->setText(a.probe.trial.id>=0?inspection::name(a.probe.trial.id):a.task==PenKeys ? L("Pen switches","أزرار القلم") : taskName(a.task));
        syncPad();
        {QSignalBlocker b(density); density->setCurrentIndex(a.gridMode);}
        density->setVisible(a.task==Coverage&&a.probe.trial.id<0);
        syncExercises(true);
        if(a.task==Controls && !Session::applicable(Controls,m))
            taskTitle->setText(L("No built-in keys","بدون أزرار مدمجة"));
        if(a.probe.trial.id<0 && live && m.id>=0 && a.running && !a.manual && !a.ambig && Session::applicable(a.task,m)) {
            subtitle->setText(taskTitle->text());
            taskTitle->setText(L("Test guide","خطوات الفحص"));
        }
        redrawTools();
        fitReadout(a.task);
        taskTitle->setWordWrap(true);
        instruction->setText(a.probe.trial.id>=0?inspection::lesson(a.probe.trial.id):taskHint(a.task));
        state->setText(awaitingChoice ? L("Select a connected tablet above.","اختار تابلت متصل من القائمة فوق.")
                       : !live        ? L("Connect a tablet with a data cable.", "وصّل التابلت بكابل بيانات.")
                       : devices.value(active).driverProblem ? L("Device setup incomplete. Open Device status.",
                                                              "تثبيت الجهاز ناقص. افتح حالة الأجهزة.")
                       : a.ambig    ? L("Confirm the model in Catalog before judging the result.",
                                        "أكّد الموديل من الكتالوج قبل اعتماد النتيجة.")
                       : !a.running ? L("Ready. Choose Start test.", "جاهز. اضغط بدء الفحص.")
                                    : L("Only the selected device is being tested.", "الفحص للجهاز المختار فقط."));
        refreshMetrics();
    }
    void refreshMetrics() {
        auto &a = now();
        auto m = model();
        detailsArea->setVisible(detailsOpen);
        route->setVisible(detailsOpen);
        metricsButton->setText(gridTools[0]->text().isEmpty()?S():detailsOpen?L("Back","رجوع"):L("Metrics","القياسات"));
        state->setVisible(!a.running || detailsOpen || (savedClock.isValid() && savedClock.elapsed()<3300));
        if(detailsOpen){
            QBitArray bits(48);
            for(int cell:a.cells)if(cell>=0&&cell<48)bits.setBit(cell);
            if(!thumb->property("grid").isValid() || thumb->property("grid").toBitArray()!=bits){
                thumb->setProperty("grid",bits);
                thumb->setPixmap(penlab18::visuals::coverageThumbnail(bits,dark));
                thumb->setAlignment(Qt::AlignCenter);
            }
        }
        S tip = a.running ? a.hint(m) : m.spec["detail"].toString();
        if (!a.running && a.task != Photo && devices.contains(active))
            tip = a.id.isEmpty()?taskHint(a.task):L("Choose Resume to continue.","اضغط استكمال لمواصلة الفحص.");
        if(a.task==Photo&&!a.running)tip=L("Catalog photo","صورة الكتالوج");
        if (!a.running && tip.isEmpty())
            tip = L("Select a device, then start the test.", "اختار الجهاز واضغط بدء الفحص.");
        if(focusBar)focusBar->setVisible(a.task!=Coverage&&a.task!=Dropouts);
        if (mini) {
            const auto src=a.source.isEmpty()?L("Waiting for pressure","في انتظار الضغط"):
                a.source+"    "+n(a.low)+" – "+n(a.max);
            auto message=(a.current<0?na():n(a.current))+"   "+src+"     "+tip;
            if(a.probe.trial.id>=0){
                const auto &t=a.probe.trial;
                message=inspection::name(t.id)+"   "+inspection::progressText(t)+"    "+t.feedback()+L("    Esc to return","    رجوع Esc");
            }
            mini->setText(mini->fontMetrics().elidedText(message,Qt::ElideRight,qMax(50,canvas->width()-158)));
            mini->adjustSize();
            mini->setVisible(!a.contact && (a.probe.trial.id>=0 || (a.task!=Coverage && a.task!=Parallax && a.task!=Dropouts)));
        }
        updateGuide(m,tip);
        if(active.isEmpty() && m.id<0 && (awaitingChoice || !lastInterrupted.isEmpty())){
            const S feedback=!pendingReports.isEmpty()?
                L("Unsaved test. Retry saving before closing.","الفحص لسه ما اتحفظش. جرّب الحفظ قبل الإغلاق."):
                !lastInterrupted.isEmpty()?
                L("Measurements saved in History for review.","القراءات اتحفظت في السجل للمراجعة."):
                L("No test is running.","مفيش فحص شغال دلوقتي.");
            tips->setText(feedback);tips->setToolTip(feedback);
        }
        bool showMeter=!simpleMode&&height()>=690&&width()-side->width()>=930&&a.running&&
            a.task!=Photo&&a.task!=Palm&&a.task!=Controls&&a.task!=PenKeys&&a.task!=Touch&&pref.value("liveStrip",true).toBool();
        meter->setVisible(showMeter);
        if(showMeter)meter->setSession(a);
        updateCoach(a,m);
        if(trialRow)trialTick();
        if(simpleMode)simpleReadout(m);
        if(!simpleMode&&stageHint){
            const bool show=howTo->isChecked()&&!detailsOpen&&a.running&&height()>=670&&a.probe.trial.id<0;
            stageHint->setVisible(show);
            if(show){
                auto msg=taskHint(a.task);
                for(const auto &step:instructionsFor(a,m))if(!step.recorded){msg=step.text;break;}
                if(stageHint->text()!=msg)stageHint->setText(msg);
            }
        }
        refreshRoute();
        serial->setEnabled((!active.isEmpty()||a.model>=0) && !guarded());
        if(page==0 && a.task==Controls)syncPad();
        if(a.task==Controls || a.task==PenKeys)canvas->update();
        if(!detailsOpen)return;
        auto d=devices.value(active,a.identity);
        S html;
        auto metric = [&](S k, S val) {
            html += "<table cellspacing='0' cellpadding='6' width='96%' bgcolor='"+bg()+"'><tr><td>"
                  "<span style='color:"+muted()+"'>"+escape(k)+"</span><br><b style='font-size:14px;color:"+
                  ink()+"'>"+measurement(escape(val))+"</b></td></tr></table><p style='font-size:4px;margin:0'>&nbsp;</p>";
        };
        metric(L("Model levels", "مستويات الموديل"), m.levels());
        if (a.source == "Windows Ink")
            metric(L("System scale", "مقياس النظام"), L("Normalized · not raw", "قراءة نسبية"));
        if (a.max > 0 && a.rawPressure && m.rated && a.max - a.low + 1 != m.rated)
            metric(L("Check revision", "راجع الإصدار"), L("Different HID range", "مدى HID مختلف"));
        metric(L("Peak   /   First", "أقصى   /   أول ضغط"),
               (a.peak < 0 ? na() : n(a.peak)) + "   /   " + (a.first < 0 ? na() : n(a.first)));
        if (a.rawPressure && a.max > 0)
            metric(L("Reported range size", "عدد قيم المدى"), n(a.max - a.low + 1));
        if (a.task == Controls)
            metric(L("Keys   /   Released", "ضغط   /   تحرير"), n(a.seen.size()) + "   /   " + n(a.up.size()));
        if (a.task == Coverage)
            metric(L("Fine grid", "الشبكة الدقيقة"),
                   n(a.fine.size()) + " / 768   ·   " + a.coverageHint());
        if (a.task == Jitter)
            metric(L("Jitter · relative", "اهتزاز نسبي"), num(a.jitter(), 3) + "%");
        metric(L("Tilt   X   /   Y", "الميل   X   /   Y"),
               a.tilt < 0 ? na() : n(a.tiltX) + "°    /    " + n(a.tiltY) + "°");
        metric(L("Samples   /   Gaps", "العينات   /   الفجوات"), n(a.samples) + "    /    " + n(a.gaps));
        metric(L("Rate   /   Max delay", "المعدل   /   أكبر تأخير"),
               n(a.rate()) + " Hz    /    " + n(a.delay) + " ms");
        if (a.battery >= 0)
            metric(L("Battery", "البطارية"), n(a.battery) + "%");
        metric(L("Serial · unverified", "السيريال · غير مؤكد"), d.serial.empty() ? na() : str(d.serial));
        if (stats->property("last").toString() != html) {
            stats->setProperty("last", html);
            stats->setText(html);
        }
    }
    bool nativeEventFilter(const QByteArray &type, void *msg, long *result) override {
        Q_UNUSED(result);
#ifdef Q_OS_WIN
        if (!prepared || demo || !type.startsWith("windows"))
            return false;
        auto m = (MSG *)msg;
        if((m->message==WM_APPCOMMAND ||
            (m->message==WM_SYSKEYDOWN && m->wParam==VK_F4 && (m->lParam & (1L<<29)))) &&
            guarded() && shortcut_guard::foreground(this) &&
            (m->hwnd==(HWND)winId() || IsChild((HWND)winId(),m->hwnd))){
            if(result)*result=1;
            return true;
        }
        if(m->message==WM_DISPLAYCHANGE || m->message==WM_DPICHANGED ||
           m->message==WM_ENTERSIZEMOVE || m->message==WM_EXITSIZEMOVE){
            if(!page && now().running){canvas->forgetMapping();now().endStroke();}
            if(m->message==WM_DISPLAYCHANGE)rescan.start(300);
        }
        if((m->message==WM_POINTERLEAVE||m->message==WM_POINTERCAPTURECHANGED) &&
           !page && now().running && now().pointerLeft(GET_POINTERID_WPARAM(m->wParam))){
            if(!now().havePoint)canvas->retirePointer();
            canvas->update();
            return false;
        }
        if (m->message == WM_DEVICECHANGE || m->message == WM_INPUT_DEVICE_CHANGE) {
            
            rescan.start(650);
            if (wt) {
                wintab.close();
                wt = false;
                now().running = false;
                now().endStroke();
                route->setCurrentIndex(0);
                refresh();
            }
        }
        if (m->message == WM_KILLFOCUS || m->message == WM_ACTIVATEAPP || m->message == WM_CANCELMODE) {
            
            if(m->message!=WM_ACTIVATEAPP||!m->wParam)usb.leaveInput();
            engine.events(msg);
            canvas->retirePointer();
            now().endStroke();
            now().down.clear();now().cancelTap();
            return false;
        }
        if(page==6 && usb.running() && !usbInput.isEmpty() &&
           QApplication::activeWindow()==this && devices.contains(usbInput)){
            if(m->message==WM_INPUT||m->message==WM_POINTERUPDATE||m->message==WM_POINTERDOWN||m->message==WM_POINTERUP)
                for(const auto &event:engine.events(msg))usb.receive(usbInput,event);
            return false;
        }
        if (page || !now().running || QApplication::activeWindow() != this ||
            (now().task==Controls && qobject_cast<QLineEdit*>(focusWidget())))
            return false;
        if (m->message != WM_INPUT && m->message != WM_POINTERUP && m->message != WM_POINTERUPDATE &&
            m->message != WM_POINTERDOWN && m->message != WM_TIMER && m->message != WM_SETFOCUS && !wt)
            return false;
        auto input = engine.events(msg);
        if (wt) {
            // A tablet without an Ink endpoint sends complete HID reports.
            // Keep its switches during the pen test even if WinTab maps a
            // barrel button to an eraser shortcut. Never mix pressure sources.
            if (m->message == WM_INPUT && now().task == PenKeys)
                for (auto &e : input)
                    if (e.pen && !e.penButtonsOnly && !e.cancelled)
                        e = sensor::packet::switchSnapshot(e);
            input.erase(std::remove_if(input.begin(), input.end(), [](const Event &e) { return e.pen&&!e.penButtonsOnly; }),
                        input.end());
            auto packets = wintab.events(msg);
            input.insert(input.end(), packets.begin(), packets.end());
        }
        if(input.empty())return false;
        auto &session=now();
        const auto origin=canvas->mapTo(this,QPoint(0,0));
        const auto ratio=devicePixelRatioF();
        canvas->prepareInput(session);
        POINT topLeft{};
        const bool haveWindow=ClientToScreen((HWND)winId(),&topLeft);
        const auto display=wt?wintab.displayMap():session.identity.display;
        for(const auto &e:input){
            if(!e.pen && !e.touch){
                if(controlsActive())session.record(e,-1.,-1.,false);
                continue;
            }
            if(e.pen && session.task==Controls){
                if(session.model==10 || session.model==14)session.penTap(canvas->model,e);
                if(!e.penButtonsOnly&&!e.cancelled){
                    session.panelPenTime=clock.elapsed();++session.panelPenPackets;
                    session.panelPenPressure=e.value;
                }
                continue;
            }
            if(e.penButtonsOnly || (e.pen && session.task==PenKeys)){
                session.record(e,e.x,e.y,false);
                continue;
            }
            auto pt=canvas_input::locate(e,session.task,canvas->size(),origin,ratio,
                                               display,haveWindow,QPointF(topLeft.x,topLeft.y));
            if(session.task==Draw&&!pt.outside&&canvas->zoom!=1.){
                pt.u=.5+(pt.u-.5)/canvas->zoom;pt.v=.5+(pt.v-.5)/canvas->zoom;
                pt.tablet=false;
            }
            canvas_input::apply(session,e,pt);
            if(e.pen && session.task!=Controls && session.task!=Photo && session.task!=Touch &&
               session.task!=Curve)
                canvas->trackPointer(session.havePoint && !e.cancelled);
        }
        canvas->update();
#endif
        return false;
    }
    void configure(Session &s){
        s.probe.gap=qBound(25,pref.value("gapMs",65).toInt(),1000);
        s.probe.spike=qBound(10,pref.value("spikePct",35).toInt(),95);
        s.probe.bounce=qBound(5,pref.value("bounceMs",30).toInt(),100);
        s.direct=pref.value("preferredPen",0).toInt()==1;
        s.profile=qBound(0,pref.value("defaultProfile",0).toInt(),5);
        if(!pref.value("showAll",true).toBool())s.profile=0;
    }
#include "diagnostic_page.inc"
#include "pages.inc"
#include "service.inc"
#include "reports.inc"
};
#include "start.inc"
