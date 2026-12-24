#include <QPainterPath>
#include <QStylePainter>
#include <QStyleOptionComboBox>
#include <QWindow>
#include "surface.h"
#include "wintab.h"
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
    return QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation) + "/DGtizers/PenLab12";
}
static S theme() {
    return penlab18::visuals::applicationQss({!ar,dark})+
        S("QScrollArea{border:none;background:transparent} QScrollArea>QWidget>QWidget{background:transparent}"
          "QComboBox QAbstractItemView{outline:0;selection-background-color:#08796f;selection-color:white}"
          "QLineEdit{min-height:32px;selection-background-color:#08796f;selection-color:white;}"
          "QToolTip{padding:5px} QHeaderView::section{background:%1;color:%2;padding:7px;border:none}"
          "QTableView{gridline-color:%3;selection-background-color:%4;selection-color:%2}"
          "QPushButton#scope{padding:0px 3px;font-size:12px;font-weight:600;border:0;border-radius:7px;background:transparent;color:%5}"
          "QPushButton#scope:hover{background:%1;color:%2}QPushButton#scope:checked,QPushButton#accept:checked{background:%4;color:%6}"
          "QPushButton#dispute:checked{border-color:%7;color:%7}QPushButton#dispute,QPushButton#accept{font-size:12px;padding:0 4px;}"
          "QPushButton:focus,QComboBox:focus{border-color:%6}QPushButton:pressed{background:%4;color:%2}"
          "QPushButton#nav,QPushButton#chosen{min-height:38px;border-radius:9px;}"
          "QComboBox{combobox-popup:0;}QComboBox::drop-down{border:none;width:1px}QComboBox::down-arrow{image:none;width:0;height:0;}"
          "QComboBox QAbstractItemView{border:1px solid %3;border-radius:10px;padding:5px; background:%8;}"
          "QFrame#pickerPopup{border:0;background:transparent;}"
          "QPushButton#chosen{background:#14574f;color:white;font-weight:600;}"
          "QPushButton#nav:hover{background:#23414b;color:white;}"
          "QScrollBar:vertical{width:11px;margin:3px 2px;} QScrollBar::handle:vertical{background:%9;border-radius:3px;min-height:36px;}"
          "QScrollBar::handle:vertical:hover{background:%6;}QTextBrowser{border:1px solid %3;border-radius:10px;background:%8;}"
          "QMenu{background:%8;color:%2;border-radius:9px;padding:5px;border:1px solid %3;}"
          "QMenu::item{padding:8px 14px;border-radius:6px;}QMenu::item:selected{background:%4;color:%6;}"
          "QFrame#card{border-radius:14px}QToolTip{border:1px solid %3;border-radius:4px;background:%1;color:%2}")
             .arg(bg(),ink(),edge(),wash(),muted(),teal(),alert(),card(),dark?"#476271":"#aec1c8");
}
static bool ask(QWidget *w, S s) {
    QMessageBox box(QMessageBox::Question,"PenLab",s,QMessageBox::Yes|QMessageBox::No,w);
    box.setStyleSheet(theme());box.setTextFormat(Qt::PlainText);
    box.setLayoutDirection(ar?Qt::RightToLeft:Qt::LeftToRight);
    box.button(QMessageBox::Yes)->setText(L("Yes","نعم"));box.button(QMessageBox::No)->setText(L("No","لا"));
    box.setDefaultButton(QMessageBox::No);
    return box.exec()==QMessageBox::Yes;
}
static void info(QWidget *w, S s) {
    QMessageBox box(QMessageBox::Information,"PenLab",s,QMessageBox::Ok,w);
    box.setStyleSheet(theme());box.setTextFormat(Qt::PlainText);
    box.setLayoutDirection(ar?Qt::RightToLeft:Qt::LeftToRight);
    box.button(QMessageBox::Ok)->setText(L("OK","موافق"));
    box.exec();
}
struct Lab : QWidget, QAbstractNativeEventFilter {
    sensor::Engine engine;
    sensor::WinTab wintab;
    bool wt = false;
    Catalog cat;
    QSettings pref{path("preferences.ini"), QSettings::IniFormat};
    QMap<S, Device> devices;
    QMap<S, Session> sessions;
    S active;
    Session &now() { return sessions[active]; }
    Model model() { return cat.get(now().model); }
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
#include "guided.inc"
    Lab() {
        setWindowTitle("PenLab 1 Beta   •   DGtizers");
        setWindowIcon(QIcon(assets + "/app.ico"));
        setObjectName("desk");
        setMinimumSize(820, 568);
        resize(1280, 788);
        clock.start();
        restoreLegacyPreferences();
        cat.load();
        auto root = new QVBoxLayout(this);
        root->setContentsMargins(0, 0, 0, 0);
        rebuild();
        restoreGeometry(pref.value("window").toByteArray());
        engine.attach((void *)winId());
        qApp->installNativeEventFilter(this);
        connect(&updateUi, &QTimer::timeout, this, [this] {
            if (page == 0 && now().running)
                refreshMetrics();
        });
        updateUi.start(70);
        rescan.setSingleShot(true);
        connect(&rescan, &QTimer::timeout, this, [this] { scan(); });
        rescan.start(5);
        new QShortcut(QKeySequence("Alt+Right"),this,[this]{advanceStep(ar?-1:1);});
        new QShortcut(QKeySequence("Alt+Left"),this,[this]{advanceStep(ar?1:-1);});
        new QShortcut(QKeySequence("Ctrl+R"),this,[this]{redoStep();});
        new QShortcut(QKeySequence(Qt::Key_F11), this, [this] {
            if (!page)
                full(!focusMode);
        });
        new QShortcut(QKeySequence(Qt::Key_Escape), this, [this] {
            if (focusMode)
                full(false);
        });
        new QShortcut(QKeySequence(Qt::Key_N), this, [this] {
            if (!page && now().task == Coverage && now().running && !qobject_cast<QLineEdit *>(focusWidget())) {
                redoStep();
            }
        });
    }
    ~Lab() { qApp->removeNativeEventFilter(this); }
    void paintEvent(QPaintEvent *) override {
        // On a cold start a newly applied style can leave the top-level palette unchanged.
        QPainter painter(this);
        painter.fillRect(rect(),QColor(bg()));
    }
    void closeEvent(QCloseEvent *e) override {
        for (auto &a : sessions)
            if (a.dirty && !demo) {
                if (!ask(this, L("Discard unsaved tests?", "تجاهل الفحوصات غير المحفوظة؟"))) {
                    e->ignore();
                    return;
                }
                break;
            }
        if (focusMode)
            full(false);
        pref.setValue("window", saveGeometry());
        pref.sync();
        e->accept();
    }
    int tabletCount=0;
    sensor::Diagnostics diagnostics;
    QPushButton *foldButton=nullptr;
    QLabel *brand=nullptr,*foot=nullptr;
    QCheckBox *settingsFold=nullptr;
    bool loaded[6]={};
    // Keep the live canvas, packet stream, all child pages and their focus intact.
    void foldSidebar(bool value) {
        fold=value;
        pref.setValue("fold",fold);
        side->setFixedWidth(fold?62:172);
        brand->setVisible(!fold);foot->setVisible(!fold);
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
        case 1:displayPage();break;
        case 2:catalogPage();break;
        case 3:historyPage();break;
        case 4:statePage();break;
        case 5:optionsPage();break;
        default:return;
        }
        auto *w=stack->widget(stack->count()-1);
        stack->removeWidget(w);
        stack->removeWidget(slot);
        delete slot;
        stack->insertWidget(i,w);
    }
    void rebuild() {
        const bool replacing=normal!=nullptr;
        if(focusMode)full(false);
        setUpdatesEnabled(false);
        prepared = false;
        ar = pref.value("ar", false).toBool();
        dark = pref.value("dark", false).toBool();
        fold = pref.value("fold", QGuiApplication::primaryScreen()->availableGeometry().width()<1080).toBool();
        extra=pref.value("showAll",true).toBool();
        if (normal) {
            layout()->removeWidget(normal);
            normal->hide();
            normal->deleteLater();
        }
        nav.clear();
        settingsAll=settingsFold=nullptr;
        allTestsAction=nullptr;
        showOther=pref.value("showOther",false).toBool();
        std::fill(std::begin(loaded),std::end(loaded),false);
        // Style just the new tree. Global stylesheet changes re-polish the retiring window,
        // hidden pages, popup lists and all previously created controls.
        setLayoutDirection(ar?Qt::RightToLeft:Qt::LeftToRight);
        normal=new QWidget;
        normal->setLayoutDirection(ar ? Qt::RightToLeft : Qt::LeftToRight);
        normal->setObjectName("workArea");
        normal->setAttribute(Qt::WA_StyledBackground);
        normal->setStyleSheet(theme()+"QWidget#workArea{background-color:"+bg()+";}");
        layout()->addWidget(normal);
        auto shell = new QHBoxLayout(normal);
        shell->setContentsMargins(0, 0, 0, 0);
        shell->setSpacing(0);
        auto panel = new QFrame;
        side = panel;
        side->setObjectName("side");
        shell->addWidget(side);
        auto panelCol=col(side,10);
        panelCol->setSpacing(6);
        side->setFixedWidth(fold?62:172);
        auto logo=new QLabel;
        logo->setPixmap(windowIcon().pixmap(38,38));
        logo->setAlignment(Qt::AlignCenter);
        panelCol->addSpacing(6);
        panelCol->addWidget(logo);
        brand=label("PenLab",21,"white",700);
        brand->setAlignment(Qt::AlignCenter);
        panelCol->addWidget(brand);
        panelCol->addSpacing(10);
        foldButton=btn("",[this]{foldSidebar(!fold);},"nav");
        foldButton->setIconSize({20,20});
        panelCol->addWidget(foldButton);
        S names[]={L("Test","الفحص"),L("Display test","اختبار الشاشة"),L("Catalog","الكتالوج"),
                   L("History","السجل"),L("Device status","حالة الأجهزة"),L("Settings","الإعدادات")};
        for(int i=0;i<6;++i){
            auto b=btn(fold?"":"  "+names[i],[this,i]{go(i);},"nav");
            b->setIcon(symbol(i+1,"#d9eeef"));
            b->setIconSize({21,21});
            b->setToolTip(names[i]);b->setAccessibleName(names[i]);
            nav<<b;
        }
        for(int i:{0,1,4,2,3,5})panelCol->addWidget(nav[i]);
        panelCol->addStretch();
        foot=label("DGtizers    /    1 Beta",12,"#a2b4c3");
        foot->setAlignment(Qt::AlignCenter);
        panelCol->addWidget(foot);
        foldSidebar(fold);
        stage = new QWidget;
        shell->addWidget(stage, 1);
        mainCol = col(stage, 0);
        mainCol->setSpacing(0);
        otherHead=new QWidget;
        mainCol->addWidget(otherHead);
        auto head=new QHBoxLayout(otherHead);
        head->setContentsMargins(17,12,17,7);
        title = label("", 23, ink(), 700);
        head->addWidget(title);
        head->addStretch();
        status = label("", 13, muted());
        head->addWidget(status);
        head->addWidget(iconBtn(8, L("Rescan devices", "تحديث الأجهزة"), [this] { scan(); }));
        stack = new QStackedWidget;
        mainCol->addWidget(stack, 1);
        testsPage();
        loaded[0]=true;
        for(int i=1;i<6;++i)stack->addWidget(new QWidget);
        prepared=true;
        fitPanels();
        populate(replacing);
        go(page);
        setUpdatesEnabled(true);
    }
    void go(int i) {
        if(focusMode && i!=0)full(false);
        if (page != i)
            now().endStroke();
        ensurePage(i);
        page = i;
        otherHead->setVisible(i!=0);
        mainCol->setContentsMargins(i?12:0,0,i?12:0,i?12:0);
        stack->setCurrentIndex(i);
        for (int j = 0; j < nav.size(); j++) {
            auto b = nav[j];
            const S style=i==j?"chosen":"nav";
            if(b->objectName()==style)continue;
            b->setObjectName(style);
            b->style()->unpolish(b);
            b->style()->polish(b);
        }
        title->setText(nav[i]->toolTip());
        if (!i)
            refresh();
        if (i == 1)
            displayInfo();
        if (i == 2)
            filter();
        if (i == 3)
            history();
        if (i == 4)
            deviceInfo();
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
        if (page == 4)
            deviceInfo();
        if (page == 1)
            displayInfo();
    }
    void populate(bool restyle=false) {
        QSignalBlocker b(deviceList);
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
                int last=qBound(0,pref.value("lastTask",0).toInt(),int(Count)-1);
                s.task=extra||basicTask(last)?last:Pressure;
                if(i>=0 && cat.get(i).remote())s.task=Controls;
            }
            s.identity = d;
            if (!s.manual && !s.running && !s.dirty) {
                s.model = i;
                s.manual=saved>=0;
                s.ambig = amb;
            }
            S title = s.model < 0 ? str(d.name) : cat.get(s.model).name;
            const bool drawing=d.candidate || i>=0 || (s.manual && s.model>=0);
            if(drawing)++tabletCount;
            else title=L("Other USB  ·  ","USB آخر  ·  ")+title;
            const auto name=title+(s.ambig?"   ?":"");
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
        for (auto it = sessions.begin(); it != sessions.end(); ++it)
            if (!devices.contains(it.key()) && !it.key().isEmpty() && it.key() != active && it->dirty) {
                it->running = false;
                it->endStroke();
                deviceList->addItem(cat.get(it->model).name + L(" · disconnected", " · مفصول"), it.key());
            }
        if (!devices.contains(active) && !active.isEmpty() && now().dirty) {
            deviceList->addItem(L("Disconnected · save results", "تم الفصل · احفظ النتائج"), active);
            now().running = false;
            now().endStroke();
        }
        int i = deviceList->findData(active);
        if (i < 0){
            i=0;
            for(int j=0;j<deviceList->count();++j){
                S key=deviceList->itemData(j).toString();
                if(devices.contains(key) && (devices[key].candidate || sessions[key].model>=0)){i=j;break;}
            }
        }
        if (!deviceList->count())
            deviceList->addItem(L("Waiting for a tablet", "في انتظار توصيل جهاز"), "");
        deviceList->setCurrentIndex(i);
        status->setText(n(tabletCount)+"  "+L("connected","متصل"));
        connection->setText(status->text());
        const S selected=deviceList->currentData().toString();
        if(restyle && selected==active){
            QSignalBlocker block(route);
            route->setCurrentIndex(wt ? 2 : now().direct ? 1 : 0);
            serial->setText(now().serial);
        }else selectDevice(selected);
    }
    void selectDevice(S key) {
        if(focusMode && (!devices.contains(key)||key!=active)) full(false);
        if (wt && active!=key) {
            wintab.close();
            wt = false;
            now().running = false;
        }
        now().endStroke();
        if(active!=key){
            now().running=false;now().down.clear();
        }
        active = key;
        auto &s = now();
        s.endStroke();
        if(!extra && !basicTask(s.task))s.changeTask(model().remote()?Controls:Pressure);
        engine.select(key.toStdWString(), s.direct);
        QSignalBlocker b(route);
        route->setCurrentIndex(wt ? 2 : s.direct ? 1 : 0);
        route->setEnabled(!active.isEmpty() && !s.running);
        serial->setText(s.serial);
        if (!page)
            refresh();
    }
#include "classic-page.inc"
    void full(bool on) {
        if (focusMode == on)
            return;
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
            drawingCol->insertWidget(1, canvas, 1);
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
    }
    void selectTask(int i) {
        if(i<0 || i>=Count)return;
        if(now().task!=i)now().changeTask(i);
        pref.setValue("lastTask",i);
        if(!extra&&!basicTask(i)){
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
        a.running = true;
        a.endStroke();
        if (a.id.isEmpty())
            a.id = QDateTime::currentDateTime().toString("yyMMddHHmmss") +
                   n(QRandomGenerator::global()->bounded(100, 999));
        refresh();
        if (allowFull && a.task!=Palm && a.task!=Photo && pref.value("wide", false).toBool())
            full(true);
    }
    void refresh() {
        auto &a = now();
        auto m = model();
        bool live = devices.contains(active);
        savedClock.invalidate();
        canvas->s = &a;
        canvas->model = m;
        canvas->invalidate();
        QSignalBlocker block(tasks);
        tasks->setCurrentRow(a.task);
        subtitle->setText(m.id < 0 ? (live ? str(devices.value(active).name)
                                           : L("Select a model from the catalog", "اختار موديل من الكتالوج"))
                                   : m.name);
        subtitle->setToolTip(subtitle->text());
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
        taskTitle->setText(taskName(a.task));
        pressure->setStyleSheet("font-size:"+n(a.task==Photo?19:32)+"px;font-weight:700;color:"+ink()+";background:transparent");
        taskTitle->setWordWrap(true);
        instruction->setText(taskHint(a.task));
        state->setText(!live        ? L("Connect a tablet with a data cable.", "وصّل التابلت بكابل بيانات.")
                       : a.ambig    ? L("Confirm the model in Catalog before judging the result.",
                                        "أكّد الموديل من الكتالوج قبل اعتماد النتيجة.")
                       : !a.running ? L("Ready. Choose Start test.", "جاهز. اضغط بدء الفحص.")
                                    : L("Only the selected device is being tested.", "الفحص للجهاز المختار فقط."));
        refreshMetrics();
    }
    void refreshMetrics() {
        auto &a = now();
        auto m = model();
        auto d = devices.value(active, now().identity);
        S val = a.current < 0 ? na() : n(a.current);
        if (pressure->text() != val)
            pressure->setText(val);
        pressure->setToolTip(val);
        auto deltaValue=a.hasChange?QString("Δ  %1%2").arg(a.change>0?"+":"").arg(qlonglong(a.change)):QString("Δ  —");
        delta->setText(deltaValue+"     "+L("Peak ","أقصى ")+(a.peak<0?na():n(a.peak)));
        graph->trace=a.curve;graph->update();
        bool scale=a.source=="Windows Ink";
        summary->setText(L("Model levels   ","مستويات الموديل   ")+m.levels());
        S note=scale?L("Windows Ink • normalized reading","Windows Ink • قراءة مُطبّعة"):
                  (a.max>0?L("Reported range   ","مدى الإشارة   ")+QChar(0x2066)+n(a.low)+" – "+n(a.max)+QChar(0x2069):L("Waiting for pen","في انتظار القلم"));
        if(!scale && a.max>0 && m.rated && a.max-a.low+1!=m.rated)note+=L(" • Check revision"," • راجع الإصدار");
        if(a.task==Controls)
            note=(a.lastSignal.isEmpty()?L("Press any key or turn a dial.","اضغط زر أو لف بكرة."):a.lastSignal+"  "+a.signalSource());
        else if(a.task==Coverage)note=n(a.cells.size())+"/48   •   "+n(a.edges.size())+"/4 "+L("edges","حواف");
        pressureNote->setText(note+"\n"+n(a.rate())+L(" Hz   •   "," هرتز   •   ")+n(a.samples)+L(" samples"," عينة"));
        bool done=a.complete(a.task,m);
        verdict->setText(done ? L("Recorded","تم الرصد") : a.running ? L("In progress","جاري الفحص") : L("Not tested","لم يُفحص"));

        detailsArea->setVisible(detailsOpen);
        route->setVisible(detailsOpen);
        graph->setVisible(!detailsOpen);
        pressureNote->setVisible(!detailsOpen);
        instruction->setVisible(!detailsOpen);
        metricsButton->setText(gridTools[0]->text().isEmpty()?S():detailsOpen?L("Pressure","الضغط"):L("Metrics","القياسات"));
        state->setVisible(!a.running || detailsOpen || (savedClock.isValid() && savedClock.elapsed()<3300));
        if(detailsOpen){
            QBitArray bits(48);
            for(int cell:a.cells)if(cell>=0&&cell<48)bits.setBit(cell);
            thumb->setPixmap(penlab18::visuals::coverageThumbnail(bits,dark));
            thumb->setAlignment(Qt::AlignCenter);
        }
        auto src = a.source.isEmpty() ? L("Waiting for pressure", "في انتظار الضغط")
                                      : a.source + "    " + n(a.low) + " – " + n(a.max);
        source->setText(a.source.isEmpty()?L("Current pressure","الضغط الحالي"):src);
        source->setToolTip(src);
        serial->setEnabled(!active.isEmpty()||a.model>=0);
        S tip = a.running ? a.hint(m) : m.spec["detail"].toString();
        if (!a.running && a.task != Photo && devices.contains(active))
            tip = a.id.isEmpty()?taskHint(a.task):L("Choose Resume to continue.","اضغط استكمال لمواصلة الفحص.");
        if(!a.running && !a.id.isEmpty())verdict->setText(a.result(m));
        if(a.task==Photo&&!a.running)tip=L("Catalog photo","صورة الكتالوج");
        if (!a.running && tip.isEmpty())
            tip = L("Select a device, then start the test.", "اختار الجهاز واضغط بدء الفحص.");
        if (mini) {
            auto message=val + "   " + src + "     " + tip;
            mini->setText(mini->fontMetrics().elidedText(message,Qt::ElideRight,qMax(50,canvas->width()-158)));
            mini->adjustSize();
            mini->setVisible(!a.contact && a.task!=Coverage && a.task!=Parallax);
        }
        updateGuide(m,tip);
        S html;
        auto metric = [&](S k, S val) {
            html += "<p style='margin-top:6px;margin-bottom:3px;color:" + muted() + "'>" + escape(k) +
                    "<br><b style='color:" + ink() + "'>" + escape(val) + "</b></p>";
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
                   n(a.fine.size()) + " / 768   ·   " + (a.rawArea ? "HID" : "Screen"));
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

        if(a.task==Controls || a.task==PenKeys)canvas->update();
    }
    bool nativeEventFilter(const QByteArray &type, void *msg, long *) override {
#ifdef Q_OS_WIN
        if (!prepared || demo || !type.startsWith("windows"))
            return false;
        auto m = (MSG *)msg;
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
            engine.events(msg);
            now().endStroke();
            now().down.clear();
            return false;
        }
        if (page || !now().running || QApplication::activeWindow() != this)
            return false;
        if (m->message != WM_INPUT && m->message != WM_POINTERUP && m->message != WM_POINTERUPDATE &&
            m->message != WM_POINTERDOWN && m->message != WM_TIMER && m->message != WM_SETFOCUS && !wt)
            return false;
        auto input = engine.events(msg);
        if (wt) {
            input.erase(std::remove_if(input.begin(), input.end(), [](const Event &e) { return e.pen; }),
                        input.end());
            auto packets = wintab.events(msg);
            input.insert(input.end(), packets.begin(), packets.end());
        }
        for (const auto &e : input) {
            double u = e.x, v = e.y;
            bool raw = u >= 0 && v >= 0;
            if (e.screenX != INT_MIN && e.screenY != INT_MIN) {
                POINT p{e.screenX, e.screenY};
                ScreenToClient((HWND)winId(), &p);
                auto pt =
                    canvas->mapFrom(this, QPoint(int(p.x / devicePixelRatioF()), int(p.y / devicePixelRatioF())));
                if (!focusMode && !canvas->rect().contains(pt) && e.contact &&
                    (!raw || now().task==Parallax || (canvas->model.screen() && now().task!=Coverage))) {
                    if(e.touch) now().record(e,-1,-1,false);
                    else now().endStroke();
                    continue;
                }
                if (!raw || now().task == Parallax || (canvas->model.screen() && now().task != Coverage)) {
                    raw = false;
                    u = pt.x() / double(qMax(1, canvas->width() - 1));
                    v = pt.y() / double(qMax(1, canvas->height() - 1));
                    if(focusMode&&pt.x()>=-1&&pt.y()>=-1&&pt.x()<=canvas->width()&&pt.y()<=canvas->height()){
                        u=qBound(0.,u,1.);v=qBound(0.,v,1.);
                    }
                }
            }
            now().record(e,u,v,raw);
            canvas->update();
        }
#endif
        return false;
    }
#include "pages.inc"
#include "reports.inc"
};
#include "start.inc"
