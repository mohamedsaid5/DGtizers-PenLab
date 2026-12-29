#pragma once
#include "usb_monitor.h"
#include "branding.h"
#include "usb_guide.h"
#include <QToolTip>
#include <atomic>
#include <functional>
#include <memory>

// Monitor only the USB instance and/or active monitor path the operator chose.
// No display capture, probe packets, global hooks, synthetic input or power changes.
namespace longwatch {
struct Screens {
    bool valid=false;
    QMap<S,S> names;
    QMap<S,QSize> resolution;
};
inline Screens activeScreens() {
#ifdef Q_OS_WIN
    // Query active paths, including clones. Display numbers and friendly names
    // can move between monitors, so neither one serves as a device identifier.
    // https://learn.microsoft.com/windows/win32/api/winuser/nf-winuser-querydisplayconfig
    for(int pass=0;pass<3;++pass) {
        UINT32 count=0, modes=0;
        if(GetDisplayConfigBufferSizes(QDC_ONLY_ACTIVE_PATHS,&count,&modes)!=ERROR_SUCCESS ||
           count>4096 || modes>32768)return {};
        std::vector<DISPLAYCONFIG_PATH_INFO> paths(count+1);
        std::vector<DISPLAYCONFIG_MODE_INFO> info(modes+1);
        ++count;++modes;
        LONG rc=QueryDisplayConfig(QDC_ONLY_ACTIVE_PATHS,&count,paths.data(),&modes,info.data(),nullptr);
        if(rc==ERROR_INSUFFICIENT_BUFFER)continue;
        if(rc!=ERROR_SUCCESS)return {};
        Screens out{true,{}};
        for(UINT32 i=0;i<count;++i){
            const auto &p=paths[i];
            DISPLAYCONFIG_TARGET_DEVICE_NAME dest{};
            dest.header.type=DISPLAYCONFIG_DEVICE_INFO_GET_TARGET_NAME;
            dest.header.size=sizeof(dest);
            dest.header.adapterId=p.targetInfo.adapterId;
            dest.header.id=p.targetInfo.id;
            if(DisplayConfigGetDeviceInfo(&dest.header)!=ERROR_SUCCESS || !dest.monitorDevicePath[0]){
                out.valid=false; // No negative decision from an incomplete inventory.
                continue;
            }
            DISPLAYCONFIG_SOURCE_DEVICE_NAME src{};
            src.header.type=DISPLAYCONFIG_DEVICE_INFO_GET_SOURCE_NAME;
            src.header.size=sizeof(src);
            src.header.adapterId=p.sourceInfo.adapterId;
            src.header.id=p.sourceInfo.id;
            S caption=S::fromWCharArray(dest.monitorFriendlyDeviceName).trimmed();
            if(DisplayConfigGetDeviceInfo(&src.header)==ERROR_SUCCESS){
                auto name=S::fromWCharArray(src.viewGdiDeviceName).section('\\',-1);
                if(!name.isEmpty())caption=name+(caption.isEmpty()?S():"  ·  "+caption);
            }
            if(caption.isEmpty())caption="Display "+n(int(i+1));
            S path=S::fromWCharArray(dest.monitorDevicePath).toUpper();
            out.names.insert(path,caption);
            const UINT mi=p.sourceInfo.modeInfoIdx;
            if(mi<modes && info[mi].infoType==DISPLAYCONFIG_MODE_INFO_TYPE_SOURCE){
                auto &s=info[mi].sourceMode;
                if(s.width&&s.height)out.resolution.insert(path,QSize(int(s.width),int(s.height)));
            }
        }
        return out;
    }
#endif
    return {};
}
inline S stamp(int ms){
    S mmss=S("%1:%2").arg(ms/60000%60,2,10,QChar('0')).arg(ms/1000%60,2,10,QChar('0'));
    return ms>=3600000?n(ms/3600000)+":"+mmss:mmss;
}
enum class Event {Start, UsbOff, UsbOn, VideoOff, VideoOn, Failed, Gap, Blank, Frozen, Pen, Replug, Back, Stopped, Done, Resolution, Problem};
inline const char *code(Event e) {
    static const char *const names[]={"start","usb_lost","usb_returned","display_lost","display_returned",
        "read_error","poll_gap","blank_screen","frozen_image","pen_stalled","manual_replug","recovered","stopped","end","resolution_changed","problem_noted"};
    return names[int(e)];
}
inline bool observed(Event e){return (e>=Event::Blank && e<=Event::Back)||e==Event::Problem;}
inline S describe(Event e) {
    switch(e){
    case Event::Start:return L("Monitoring started","بدأت المتابعة");
    case Event::UsbOff:return L("USB device left the Windows list","الجهاز اختفى من قائمة USB في ويندوز");
    case Event::UsbOn:return L("USB device returned","جهاز USB ظهر تاني");
    case Event::VideoOff:return L("Display left the active list","الشاشة اختفت من الشاشات النشطة");
    case Event::VideoOn:return L("Display returned","الشاشة ظهرت تاني");
    case Event::Failed:return L("A reading was unavailable","قراءة غير متاحة");
    case Event::Gap:return L("Sampling paused for over 3 seconds","توقفت القراءات أكتر من ٣ ثواني");
    case Event::Blank:return L("Screen went black","الشاشة اسودّت");
    case Event::Frozen:return L("Image froze","الصورة علّقت");
    case Event::Pen:return L("Pen stopped responding","القلم وقف");
    case Event::Replug:return L("I reconnected USB","فصلت USB ووصلته");
    case Event::Back:return L("Response restored","الاستجابة رجعت");
    case Event::Resolution:return L("Display resolution changed","دقة الشاشة اتغيّرت");
    case Event::Problem:return L("You noticed a problem","لاحظت مشكلة");
    case Event::Stopped:return L("Stopped early","المتابعة اتوقفت بدري");
    default:return L("Time elapsed","انتهت المدة");
    }
}
struct Entry { int ms; Event event; };
struct Channel {
    int drops=0,returns=0,errors=0;
    bool present=true,unknown=false;
};
struct Sample {
    usbcheck::Snapshot usb;
    Screens screens;
    std::atomic_bool ready{false};
};
struct State {
    static constexpr int interval=1000;
    std::function<Screens()> readScreens=activeScreens;
    std::function<usbcheck::Snapshot()> readUsb=usbcheck::readPresent;
    bool open=false, running=false, stopped=false, picked=false;
    bool illustrated=true;
    S previousActive;
    QSet<S> presentAtStart;
    S usbKey,screenKey,vidPid,usbCaption,screenCaption;
    S startDate,journal;
    QSize lastSize;
    Arr sizeChanges;
    int minutes=15,elapsed=0,widestGap=0,reads=0,flags=0;
    QVector<Entry> events;
    Channel data,video;
    QTimer timer;
    QElapsedTimer clock;
    std::shared_ptr<Sample> pending;
    int due=0,lastSave=0;
    bool writeFailed=false;
    // The short default in Simple does not overwrite a technician’s preferred duration.
    int simpleMinutes=5,restoreMinutes=0;
    bool awaitingRecovery()const{
        for(auto it=events.crbegin();it!=events.crend();++it){
            if(observed(it->event))return it->event!=Event::Back&&it->event!=Event::Replug;
        }
        return false;
    }
    static S directory(){return path("Connection-checks");}
    State() {
        timer.setInterval(100);
        QObject::connect(&timer,&QTimer::timeout,&timer,[this]{tick();});
    }
    ~State(){
        timer.stop();
        if(running)stop();
    }
    bool started() const {return !events.isEmpty();}
    int duration() const {return minutes*60000;}
    int timeNow() const {
        return running?qMax(elapsed,int(qMin<qint64>(clock.elapsed(),INT_MAX))):elapsed;
    }
    void clear(){
        if(running)return;
        if(restoreMinutes){minutes=restoreMinutes;restoreMinutes=0;}
        pending.reset();
        elapsed=widestGap=reads=flags=lastSave=due=0;
        sizeChanges={};lastSize={};writeFailed=stopped=picked=false;
        data=Channel{};video=Channel{};
        journal.clear();events.clear();presentAtStart.clear();
        usbKey.clear();screenKey.clear();
        usbCaption.clear();screenCaption.clear();
        vidPid.clear();startDate.clear();
    }
    bool start(const S &vid, const S &tablet, const S &display) {
        if(started() || (usbKey.isEmpty() && screenKey.isEmpty()) ||
           !(minutes==5 || minutes==15 || minutes==30 || minutes==60 || minutes==120 || minutes==240 || minutes==480))return false;
        if(!usbKey.isEmpty()){
            auto u=readUsb();
            if(!u.valid || !u.present.count(usbKey.toStdWString()))return false;
        }
        sizeChanges={};lastSize={};
        if(!screenKey.isEmpty()){
            auto view=readScreens();
            if(!view.names.contains(screenKey))return false;
            lastSize=view.resolution.value(screenKey);
        }
        usbCaption=tablet;screenCaption=display;vidPid=vid;
        running=true;reads=1;due=interval;
        events.push_back({0,Event::Start});
        startDate=QDateTime::currentDateTime().toString(Qt::ISODate);
        if(!storeDir.isEmpty()){
            journal=directory()+"/PenLab-"+QDateTime::currentDateTime().toString("yyyyMMdd-HHmmss")+"-"+fileId().left(8)+".json";
        }
        clock.start();
        save();
        timer.start();
        return true;
    }
    void note(Event e){
        if(!running || !observed(e))return;
        if(e!=Event::Back)++flags;
        events.push_back({timeNow(),e});save();
    }
    void stop(){
        if(!running)return;
        elapsed=timeNow();
        stopped=true;running=false;timer.stop();pending.reset();
        events.push_back({elapsed,Event::Stopped});save();
    }
    void sample(int ms,const usbcheck::Snapshot &u,const Screens &v){
        if(!running || ms<=elapsed)return;
        const int before=events.size(), gap=ms-elapsed;
        widestGap=qMax(widestGap,gap);
        elapsed=ms;++reads;
        if(gap>3*interval)events.push_back({ms,Event::Gap});
        bool error=false;
        auto record=[&](Channel &c,bool valid,bool present,Event on,Event off){
            if(!valid){
                if(!c.unknown)error=true;
                c.unknown=true;++c.errors;
                return;
            }
            c.unknown=false;
            if(c.present==present)return;
            c.present=present;
            if(present)++c.returns;else ++c.drops;
            events.push_back({ms,present?on:off});
        };
        if(!usbKey.isEmpty())
            record(data,u.valid,u.present.count(usbKey.toStdWString()),Event::UsbOn,Event::UsbOff);
        if(!screenKey.isEmpty()){
            const bool found=v.names.contains(screenKey);
            if(found&&v.resolution.contains(screenKey)){
                QSize next=v.resolution.value(screenKey);
                if(lastSize.isValid()&&lastSize!=next){
                    ++flags;events.push_back({ms,Event::Resolution});
                    sizeChanges.append(Obj{{"ms",ms},{"oldWidth",lastSize.width()},{"oldHeight",lastSize.height()},
                                           {"width",next.width()},{"height",next.height()}});
                }
                lastSize=next;
            }
            record(video,v.valid||found,found,Event::VideoOn,Event::VideoOff);
        }
        if(error)events.push_back({ms,Event::Failed});
        if(ms>=duration()){
            running=false;timer.stop();pending.reset();
            events.push_back({ms,Event::Done});
        }
        if(before!=events.size() || ms-lastSave>=30000)save();
    }
    void tick(){
        if(!running)return;
        const int ms=timeNow();
        if(pending && pending->ready.load()){
            auto r=std::move(pending);
            sample(ms,r->usb,r->screens);
        }
        if(!running)return;
        if(ms>duration()+3*interval){
            // Never infer a disconnect or a clean run from a stalled worker.
            events.push_back({ms,Event::Gap});
            widestGap=qMax(widestGap,ms-elapsed);
            stop();return;
        }
        if(pending || ms<due)return;
        due=ms+interval;
        auto result=pending=std::make_shared<Sample>();
        auto usb=usbKey.isEmpty()?decltype(readUsb){}:readUsb;
        auto screens=screenKey.isEmpty()?decltype(readScreens){}:readScreens;
        // The worker owns only its probes and result. Closing the window or
        // starting another run cannot deliver a late answer to the new test.
        QThreadPool::globalInstance()->start(QRunnable::create([usb,screens,result]{
            if(usb)result->usb=usb();
            if(screens)result->screens=screens();
            result->ready.store(true);
        }));
    }
    S status()const{
        if(!started())return "idle";
        if(running)return "monitoring";
        if(stopped || data.errors || video.errors || widestGap>3*interval ||
           reads<duration()/interval*8/10)return "incomplete";
        if(data.drops || video.drops || flags)return "review";
        return "no_change_observed";
    }
    S finding() const {
        if(running&&timeNow()-elapsed>3*interval)return L("Monitoring delayed. Check the log after stopping.",
                                    "القراءات متأخرة. راجع السجل بعد الإيقاف.");
        if(running)return L("Keep working. Mark any symptom before touching the cable.",
                            "استخدم الجهاز بشكل عادي. سجّل العَرَض قبل ما تلمس الكابل.");
        if(!started())return L("Choose the USB device, the pen display or both. Confirm the correct screen before starting.",
                               "اختار جهاز USB أو شاشة الرسم أو الاتنين. اتأكد إنك اخترت الشاشة الصح قبل البدء.");
        if(status()=="incomplete")return L("Incomplete evidence. Review any logged events and repeat the check.",
                                         "الرصد ناقص. راجع الأحداث المسجلة وكرّر الفحص.");
        if(data.drops&&video.drops)return L("Both paths changed. Check the timing, power, cables and ports separately.",
                                           "ظهر تغيّر في الاتنين. قارن التوقيت وراجع الطاقة والكابلات والمنافذ كل واحد لوحده.");
        if(data.drops)return L("USB disappeared. Compare another data cable, port and computer in the quick check.",
                               "جهاز USB اختفى. جرّب كابل بيانات ومنفذ وكمبيوتر تاني من الفحص السريع.");
        if(video.drops)return L("The display left the active list. Check video cable, power and Windows display settings.",
                                "الشاشة خرجت من القائمة النشطة. راجع كابل الصورة والطاقة وإعدادات العرض في ويندوز.");
        if(!sizeChanges.isEmpty())return L("Resolution changed. Review the time and check Windows display mapping.","الدقة اتغيّرت. راجع التوقيت وتعيين الشاشة في ويندوز.");
        if(flags)return L("Symptoms were noted while detection stayed unchanged. Check the image, pen and drivers separately.",
                          "اتسجّلت ملاحظات من غير تغيّر في الرصد. راجع الصورة والقلم والتعريفات كل واحد لوحده.");
        return L("No change detected in this period. A frozen picture or pen can still occur.",
                 "ما ظهرش تغيّر في المدة دي. ده ما يستبعدش تعليق الصورة أو القلم.");
    }
    Obj report() const {
        Arr timeline;
        for(auto e:events)timeline.append(Obj{{"ms",e.ms},{"event",code(e.event)},
            {"source",observed(e.event)?"operator":"monitor"}});
        auto metrics=[](const Channel &c){
            return Obj{{"losses",c.drops},{"returns",c.returns},{"failedReads",c.errors},
                       {"lastKnownPresent",c.present},{"latestReadUnknown",c.unknown}};
        };
        Obj out{{"type","PenLab connection watch"},{"start",startDate},{"status",status()},
            {"durationMs",duration()},{"observedMs",qMax(elapsed,events.isEmpty()?0:events.last().ms)},{"intervalMs",interval},
            {"resolutionChanges",sizeChanges},{"samples",reads},{"maxPollGapMs",widestGap},{"events",timeline},
            {"limits","Presence of the selected USB instance and/or active display path. Brief changes may be missed. Visual and pen symptoms are marked manually."}};
        if(!usbKey.isEmpty()){out["usb"]=metrics(data);out["vidPid"]=vidPid;}
        if(!screenKey.isEmpty()){out["display"]=metrics(video);out["displayName"]=screenCaption;}
        branding::stamp(out);
        return out;
    }
    void save(){
        lastSave=elapsed;
        if(journal.isEmpty())return;
        writeFailed=!QDir().mkpath(directory()) || !put(journal,report());
    }
};

// Show only observed events. The track between samples does not certify uptime.
class ObservationStrip final:public QWidget {
    const State &state;
    int channel(Event e)const{
        return e==Event::UsbOn||e==Event::UsbOff?0:
            e==Event::VideoOn||e==Event::VideoOff||e==Event::Resolution?1:observed(e)?2:-1;
    }
    int pos(int ms)const{
        double t=qBound(0.,double(ms)/qMax(1,state.timeNow()),1.);
        return ar?width()-118-qRound((width()-143)*t):118+qRound((width()-143)*t);
    }
    void paintEvent(QPaintEvent*) override {
        QPainter p(this);p.setRenderHint(QPainter::Antialiasing);QFont f=font();f.setPixelSize(12);p.setFont(f);
        p.setPen(Qt::NoPen);p.setBrush(QColor(bg()));p.drawRoundedRect(rect(),9,9);
        QStringList labels{"USB",L("Display","الشاشة"),L("Operator","الموظف")};
        for(int i=0;i<3;++i){
            int y=18+25*i;
            p.setPen(QColor(muted()));p.drawText(QRect(ar?width()-103:10,y-10,94,20),Qt::AlignVCenter|Qt::AlignLeading,labels[i]);
            p.setPen(QPen(QColor(edge()),2));p.drawLine(pos(0),y,pos(state.timeNow()),y);
        }
        for(auto &e:state.events){
            const int row=channel(e.event),x=pos(e.ms);
            if(row<0){
                if(e.event==Event::Gap||e.event==Event::Failed){p.setPen(QPen(QColor(alert()),1,Qt::DashLine));p.drawLine(x,9,x,76);}
                continue;
            }
            const bool returned=e.event==Event::UsbOn||e.event==Event::VideoOn||e.event==Event::Back;
            p.setPen(Qt::NoPen);p.setBrush(QColor(returned?successInk():row==2?teal():alert()));
            const int y=18+25*row;
            if(returned)p.drawEllipse(QPointF(x,y),4.5,4.5);else p.drawRoundedRect(QRectF(x-4,y-5,8,10),2,2);
        }
        p.setPen(QColor(muted()));
        for(int i=0;i<=4;++i){
            auto ms=state.timeNow()*i/4;
            p.drawText(QRect(pos(ms)-28,78,56,20),Qt::AlignCenter,stamp(ms));
        }
    }
    void mouseMoveEvent(QMouseEvent *e)override{
        int best=12;const Entry *nearestEvent=nullptr;
        for(const auto &item:state.events){
            int y=channel(item.event);if(y<0)continue;
            int delta=qAbs(e->x()-pos(item.ms))+qAbs(e->y()-18-25*y);
            if(delta<best){best=delta;nearestEvent=&item;}
        }
        if(nearestEvent)QToolTip::showText(e->globalPos(),stamp(nearestEvent->ms)+"  "+describe(nearestEvent->event),this);
        else QToolTip::hideText();
    }
public:
    explicit ObservationStrip(const State &s):state(s){setFixedHeight(104);setMouseTracking(true);}
};
class WatchPage final:public QScrollArea {
    const bool simple;
    std::function<void(bool)> onRunning;
    QLabel *title=nullptr,*usbLabel=nullptr,*screenLabel=nullptr,*durationLabel=nullptr;
    QPushButton *options=nullptr;
    ObservationStrip *timeline=nullptr;
    State &s;
    std::function<QMap<S,Device>()> inventory;
    std::function<S()> current;
    QComboBox *usb=nullptr,*screen=nullptr,*duration=nullptr,*symptom=nullptr;
    QLabel *intro=nullptr,*feedback=nullptr,*readout=nullptr,*clock=nullptr,*journal=nullptr;
    QPushButton *primary=nullptr,*mark=nullptr,*refresh=nullptr,*save=nullptr,*folder=nullptr;
    QListWidget *entries=nullptr;
    QProgressBar *bar=nullptr;
    QWidget *instructions=nullptr;
    QLabel *practice=nullptr;
    bool rehearsed=false;
    ConnectionSketch *sketch=nullptr;
    QLabel *guideText=nullptr,*guideTitle=nullptr;
    QPushButton *back=nullptr,*forward=nullptr,*illustrate=nullptr,*changeDevice=nullptr;
    QWidget *cardGuide=nullptr;
    S pendingDevice;
    int lesson=0;
    void simpleLesson(){
        const bool setup=!s.started(),running=s.running;
        const bool hasTablet=!s.usbKey.isEmpty(),hasScreen=!s.screenKey.isEmpty();
        const bool choose=setup&&(options->isChecked()||hasScreen||!hasTablet);
        usb->setVisible(setup);refresh->setVisible(setup);usbLabel->setVisible(setup);
        screen->setVisible(choose);screenLabel->setVisible(choose);
        duration->setVisible(choose);durationLabel->setVisible(choose);
        options->setVisible(setup&&!hasScreen&&hasTablet);
        options->setText(choose?L("Fewer options","إخفاء الخيارات"):L("Change time or add a screen","تغيير المدة أو إضافة شاشة"));
        illustrate->setVisible(setup||running);
        cardGuide->setVisible(s.illustrated&&(setup||running));
        instructions->hide();back->hide();forward->hide();
        bool recovery=running&&s.awaitingRecovery();
        auto delay=running&&s.timeNow()-s.elapsed>3*State::interval;
        S heading=setup?L("Watch for a problem","متابعة التقطيع"):
                running?L("Watching now","المتابعة شغّالة"):
                s.status()=="incomplete"?L("Watch incomplete","المتابعة ما اكتملتش"):
                s.data.drops?L("USB disconnected","اتصال USB فصل"):
                s.video.drops?L("Display disconnected","الشاشة فصلت"):
                s.flags?L("Changes to review","في ملاحظات للمراجعة"):
                L("No change detected","ما رصدناش تغيير");
        title->setText(heading);
        S how;
        if(setup){
            if(!hasTablet&&!hasScreen)how=L("Connect your tablet, or choose a screen to watch. Then press Start.",
                                           "وصّل التابلت أو اختار شاشة تتابعها، وبعدها اضغط ابدأ.");
            else how=L("Press Start, then use the tablet normally. Tap “I noticed a problem” if the pen or picture freezes.",
                       "اضغط ابدأ واستخدم التابلت عادي. لو القلم أو الصورة علّقوا اضغط «حصلت مشكلة».");
        }else if(running){
            how=recovery?L("Marked. When the pen or picture works again, tap “Working again”.",
                           "سجّلنا الوقت. أول ما القلم أو الصورة يرجعوا اضغط «اشتغل تاني»."):
                         L("Keep working normally. Tap below only if something stops responding.",
                           "كمّل استخدامك عادي. لو حاجة علّقت اضغط «حصلت مشكلة» وقتها.");
        }else if(s.status()=="incomplete")how=s.stopped?
            L("Monitoring stopped early. Start a new watch and let the timer finish.",
              "المتابعة اتوقفت بدري. ابدأ متابعة جديدة وسيب العدّاد يكمّل."):
            L("Some readings were missing. Try again with the computer awake.",
              "بعض القراءات ناقصة. جرّب تاني وخلي الكمبيوتر شغّال طول الوقت.");
        else if(s.data.drops&&!s.video.drops)
            how=L("Try Quick check with another data cable in the same port.",
                  "جرّب الفحص السريع بكابل بيانات تاني في نفس منفذ الكمبيوتر.");
        else how=s.finding();
        // The timing and the next instruction stay visible when illustrations are hidden.
        intro->setText(how);intro->show();
        guideTitle->hide();guideText->hide();
        sketch->change(recovery?ConnectionSketch::Mark:ConnectionSketch::Time);
        if(setup)return;
        const int elapsed=s.timeNow();
        clock->setText(running?stamp(qMax(0,s.duration()-elapsed)):stamp(elapsed));
        S live;
        if(running&&(delay||s.data.unknown||s.video.unknown))live=L("Waiting for a reading","مستنيين قراءة جديدة");
        else if(running&&hasTablet&&!s.data.present)live=L("USB lost. Waiting for the tablet.","الاتصال فصل. مستنيين رجوع التابلت.");
        else if(running&&hasScreen&&!s.video.present)live=L("Waiting for the display to return.","مستنيين رجوع الشاشة.");
        else if(running)live=hasTablet&&hasScreen?L("USB and display connected","الجهاز والشاشة متصلين"):
                    hasTablet?L("USB connected","الجهاز متصل"):L("Display connected","الشاشة متصلة");
        QStringList facts;
        if(!live.isEmpty())facts<<live;
        if(hasTablet&&(!running||s.data.drops))facts<<L("USB drops  ","مرات فصل الجهاز  ")+n(s.data.drops);
        if(hasScreen&&(!running||s.video.drops))facts<<L("Display drops  ","مرات فصل الشاشة  ")+n(s.video.drops);
        if(running)for(auto it=s.events.crbegin();it!=s.events.crend();++it){
            if(observed(it->event)){
                facts<<describe(it->event)+"  "+stamp(it->ms);
                break;
            }
        }
        readout->setText(facts.join("    ·    "));readout->setVisible(!facts.isEmpty());
        mark->setText(recovery?L("Working again","اشتغل تاني"):L("I noticed a problem","حصلت مشكلة"));
    }
    void updateLesson(){
        const bool setup=!s.started();
        styleConnectionGuide(illustrate,s.illustrated);
        if(simple){simpleLesson();return;}
        cardGuide->setVisible(s.illustrated);
        instructions->setVisible(setup&&s.illustrated);
        if(!s.illustrated)return;
        const int step=setup?lesson:!s.running?3:s.flags?3:2;
        const QStringList titles={
            L("Choose what to monitor","اختار اللي هتراقبه"),L("Set a duration","حدّد المدة"),
            L("Mark a symptom","سجّل المشكلة وقت حدوثها"),L("Check the timeline","راجع التوقيتات")};
        const QStringList help={
            L("Check the selected tablet and press Start watch. Use it normally. If the picture is the problem, select your drawing display too.",
              "راجع اسم التابلت واضغط ابدأ المتابعة واستخدمه عادي. لو المشكلة في الصورة اختار شاشة الرسم كمان."),
            L("Choose 5 minutes for a short trial or 15 minutes for an intermittent fault. Press Start watch and use your tablet normally.",
              "اختار ٥ دقايق للتجربة أو ١٥ دقيقة لو العطل بيظهر كل شوية. اضغط ابدأ المتابعة واستخدم التابلت عادي."),
            setup?L("Use Practice mark below. During the watch, choose what stopped and mark it as soon as you notice it.",
                    "جرّب «تجربة التسجيل» تحت. أثناء المتابعة اختار اللي وقّف وسجّله أول ما يحصل."):
                  L("Keep using your tablet. If it freezes, choose the symptom and click Mark now before changing the cable.",
                    "استخدم التابلت عادي. لو علّق اختار العَرَض واضغط «سجّل دلوقتي» قبل ما تلمس الكابل."),
            s.running?L("Mark the recovery when it works again. You can log further symptoms until the timer ends.",
                         "لما يرجع يشتغل اختار رجوع الاستجابة وسجّله. تقدر تسجّل أي مشكلة تانية لحد نهاية الوقت."):
                      L("Compare your marks with USB and display events. A mark alone does not mean the device disconnected.",
                        "قارن ملاحظاتك بتوقيت فصل USB أو الشاشة. تسجيل العَرَض لوحده ما يثبتش إن الجهاز فصل.")};
        guideTitle->setText((setup?L("Guide ","شرح ")+n(step+1)+L(" of 4   "," من ٤   "):S())+titles.at(step));
        guideText->setText(help.at(step));
        sketch->change(ConnectionSketch::Scene(int(ConnectionSketch::Pick)+step));
        back->setVisible(setup);forward->setVisible(setup);
        back->setEnabled(step>0);forward->setEnabled(step<3);
    }
    void pageLesson(int i){
        if(s.started())return;
        lesson=qBound(0,i,3);updateLesson();
    }
    bool useNewDevice(S key){
        if(s.running||key.isEmpty())return false;
        const bool saved=s.started();
        if(saved&&(s.journal.isEmpty()||s.writeFailed)){
            message(L("Save your current log before switching devices.","احفظ السجل الحالي قبل تغيير الجهاز."));return false;
        }
        s.clear();s.usbKey=key;s.picked=true;shown=0;entries->clear();
        pendingDevice.clear();rehearsed=false;lesson=0;
        {QSignalBlocker b(symptom);symptom->setCurrentIndex(0);}
        message(saved?L("Ready for the new tablet. The previous watch is in Logs.","الجهاز الجديد جاهز. المتابعة السابقة محفوظة في السجلات."):S());
        return true;
    }
    void practiceStep(bool tryNow){
        if(s.started())return;
        auto e=Event(symptom->currentData().toInt());
        S hint;
        switch(e){
        case Event::Blank:hint=L("Use this if the picture disappears, even if Windows still lists the screen.",
                                "لو الصورة اختفت، سجّل ده حتى لو ويندوز لسه شايف الشاشة.");break;
        case Event::Frozen:hint=L("If the picture stops moving, check whether the other monitor responds.",
                                  "لو الصورة وقفت، راقب لو الشاشة التانية لسه بتستجيب.");break;
        case Event::Pen:hint=L("If the picture moves but the pen stops, mark it before touching the cable.",
                               "لو الصورة بتتحرك والقلم علّق، سجّل ده قبل ما تلمس الكابل.");break;
        case Event::Replug:hint=L("Use this only if you unplugged and reconnected the USB cable yourself.",
                                  "اختار دي بس لو إنت اللي فصلت كابل USB ووصّلته تاني.");break;
        case Event::Back:hint=L("As soon as the image or pen works again, mark the return too.",
                                "أول ما الصورة أو القلم يرجع يشتغل، سجّل الرجوع كمان.");break;
        default:return;
        }
        rehearsed=tryNow;
        practice->setText(tryNow?L("Practice only · 00:12    ","تجربة فقط · ٠٠:١٢    ")+describe(e)+"\n"+
            L("Nothing saved. During a watch, choose the symptom and press Mark now to log its time.",
              "مفيش حاجة اتحفظت. أثناء المتابعة اختار العَرَض واضغط «سجّل دلوقتي» عشان تحفظ توقيته."):
            L("Optional · Try a symptom above, then click Practice mark. ","اختياري · جرّب اختيار عَرَض من فوق واضغط «تجربة التسجيل». ")+hint);
    }
    QTimer repaintTimer;
    int shown=0;
    static QLabel *paragraph(S text,int size=13) {
        auto p=label(text,size,ink());p->setWordWrap(true);fix(p);return p;
    }
    void message(S text) {feedback->setText(text);feedback->setVisible(!text.isEmpty());}
    void saveAs() {
        auto filename=QFileDialog::getSaveFileName(this,L("Save observations","حفظ الملاحظات"),
            "PenLab-watch-"+QDateTime::currentDateTime().toString("yyyyMMdd-HHmmss")+".json","JSON (*.json)");
        if(filename.isEmpty())return;
        if(!filename.endsWith(".json",Qt::CaseInsensitive))filename+=".json";
        message(put(filename,s.report())?L("Report saved","تم حفظ التقرير"):
                                        L("Could not save. Try another folder.","تعذر الحفظ. جرّب مجلد تاني."));
    }
    void toggle(){
        message({});
        if(s.running){s.stop();paintState();return;}
        if(s.started()){
            if((s.writeFailed || s.journal.isEmpty()) &&
               !ask(this,L("Clear these observations? Save a copy first if needed.",
                           "تمسح الرصد؟ احفظ نسخة الأول لو محتاجها.")))return;
            s.clear();entries->clear();shown=0;lesson=0;pendingDevice.clear();
            {QSignalBlocker b(symptom);symptom->setCurrentIndex(0);}
            practiceStep(false);sync();return;
        }
        const auto list=inventory();
        s.presentAtStart.clear();
        for(auto i=list.cbegin();i!=list.cend();++i)if(i->usb)s.presentAtStart.insert(i.key());
        auto unit=list.value(s.usbKey);
        if(simple){s.restoreMinutes=s.minutes;s.minutes=s.simpleMinutes;}
        if((!s.usbKey.isEmpty()&&!unit.usb) ||
           !s.start(str(unit.vidpid),usb->currentText(),screen->currentText())){
            if(simple){s.minutes=s.restoreMinutes;s.restoreMinutes=0;}
            message(L("Selection unavailable. Refresh and choose the unit or screen again.",
                      "الاختيار مش متاح. حدّث القائمة واختار الجهاز أو الشاشة من جديد."));
        }
        paintState();
    }
    void paintState(){
        if(s.started()&&!s.running&&!pendingDevice.isEmpty()&&!s.data.present&&
           !s.presentAtStart.contains(pendingDevice)&&inventory().value(pendingDevice).usb&&useNewDevice(pendingDevice)){
            sync();return;
        }
        bool setup=!s.started();
        if(onRunning)onRunning(s.running);
        changeDevice->setVisible(s.running&&!pendingDevice.isEmpty());
        if(s.running && !repaintTimer.isActive())repaintTimer.start(250);
        if(!s.running)repaintTimer.stop();
        for(auto box:{usb,screen,duration})box->setEnabled(setup);
        refresh->setEnabled(setup);
        if(!simple){
            intro->setText(s.finding());
            intro->setVisible(!setup||!s.illustrated);
        }
        bar->setVisible(!setup);
        clock->setVisible(!setup);
        mark->setVisible(s.running||(!simple&&setup&&s.illustrated));
        symptom->setVisible(!simple&&(s.running||(setup&&s.illustrated)));
        int now=s.timeNow();
        if(!simple)clock->setText(stamp(now)+"  /  "+stamp(s.duration()));
        bar->setRange(0,s.duration());bar->setValue(now);
        primary->setText(setup?(simple?L("Start · ","ابدأ · ")+duration->currentText():L("Start watch","ابدأ المتابعة")):
                         s.running?L("Stop","إيقاف"):L("New watch","متابعة جديدة"));
        if(simple&&primary->property("stopping").toBool()!=s.running){
            primary->setProperty("stopping",s.running);
            primary->style()->unpolish(primary);primary->style()->polish(primary);
        }
        primary->setEnabled(!setup||!s.screenKey.isEmpty()||!s.usbKey.isEmpty());
        save->setVisible(!setup&&!s.running);
        folder->setVisible((!simple||(!setup&&!s.running))&&QDir(State::directory()).exists()&&!storeDir.isEmpty());
        mark->setEnabled(setup||s.running);symptom->setEnabled(setup||s.running);
        if(!simple)mark->setText(setup?L("Practice mark","تجربة التسجيل"):L("Mark now","سجّل دلوقتي"));
        if(!simple&&setup&&!rehearsed)practiceStep(false);
        QStringList lines;
        auto add=[&](S name,const Channel &c){
            lines<<name+"   ·   "+(c.unknown?L("Unknown","غير مؤكد"):c.present?L("Present","ظاهر"):L("Missing","اختفى"))+
                "   ·   "+L("Losses ","فصل ")+n(c.drops)+"   ·   "+L("Returns ","رجوع ")+n(c.returns);
        };
        if(!setup&&!s.usbKey.isEmpty())add("USB",s.data);
        if(!setup&&!s.screenKey.isEmpty())add(L("Display","الشاشة"),s.video);
        if(!simple)readout->setText(lines.join("          "));
        readout->setVisible(!setup);updateLesson();
        timeline->setVisible(!simple&&!setup);if(!simple&&!setup)timeline->update();

        // In Simple, keep the observations for the result so a user can compare
        // when they noticed the problem with any measured USB/display changes.
        while((!simple||!s.running)&&shown<s.events.size()){
            auto e=s.events[shown++];
            if(simple&&(e.event==Event::Start||e.event==Event::Done||e.event==Event::Stopped))continue;
            auto row=new QListWidgetItem(stamp(e.ms)+"     "+(observed(e.event)?L("You","تسجيل يدوي"):L("Monitor","متابعة"))+
                                         "     ·     "+describe(e.event));
            row->setForeground(QColor(observed(e.event)?teal():ink()));
            entries->insertItem(0,row);
            if(entries->count()>100)delete entries->takeItem(100);
        }
        entries->setVisible(!setup&&(!simple||(!s.running&&entries->count()>0)));
        journal->setVisible(!setup&&!s.journal.isEmpty()&&(!simple||s.writeFailed));
        journal->setText(s.writeFailed?L("Autosave failed. Stop and save the log before leaving.",
                                         "الحفظ التلقائي فشل. أوقف المتابعة واحفظ السجل قبل الخروج."):
                                  L("Automatic log in Connection-checks. The latest 100 events appear here.",
                                    "السجل بيتحفظ تلقائيًا في Connection-checks. هنا آخر ١٠٠ حدث."));
    }
public:
    WatchPage(State &st,std::function<QMap<S,Device>()> list,std::function<S()> active,
              std::function<void()> rescan,bool easy=false,std::function<void(bool)> runningChanged={})
        :simple(easy),onRunning(std::move(runningChanged)),s(st),inventory(std::move(list)),current(std::move(active)){
        setObjectName("longWatch");setWidgetResizable(true);
        auto body=new QWidget;setWidget(body);
        auto outer=col(body,2);
        auto panel=frame();outer->addWidget(panel,1);
        auto v=col(panel,15);
        auto head=row(v);
        title=label(L("Intermittent faults","الأعطال المتقطعة"),18,ink(),700);fix(title);
        title->setObjectName("watchTitle");if(simple)title->setWordWrap(true);
        head->addWidget(title,1);
        illustrate=btn("",[this]{s.illustrated=illustrate->isChecked();paintState();});
        illustrate->setObjectName("watchGuide");illustrate->setCheckable(true);head->addWidget(illustrate);
        clock=label("",simple?22:15,teal(),600);clock->setLayoutDirection(Qt::LeftToRight);head->addWidget(clock);
        clock->setObjectName("watchClock");
        intro=paragraph("",simple?16:14);
        intro->setObjectName("watchInstruction");v->addWidget(intro);
        intro->setSizePolicy(QSizePolicy::Ignored,QSizePolicy::Maximum);
        auto captions=row(v);
        usbLabel=label(L("USB device","جهاز USB"),12,muted(),600);
        screenLabel=label(L("Pen display · optional","شاشة الرسم · اختياري"),12,muted(),600);
        durationLabel=label(L("Duration","المدة"),12,muted(),600);
        for(auto t:{usbLabel,screenLabel,durationLabel}){fix(t);captions->addWidget(t,t==durationLabel?2:4);}
        captions->addSpacing(37);
        auto pick=row(v);
        usb=combo();screen=combo();duration=combo();
        usb->setObjectName("watchUsb");screen->setObjectName("watchScreen");duration->setObjectName("watchMinutes");
        usb->setAccessibleName(L("USB device","جهاز USB"));screen->setAccessibleName(L("Display","الشاشة"));
        duration->setAccessibleName(L("Duration","المدة"));
        for(int m:{5,15,30,60,120,240,480})duration->addItem(n(m)+L(" min"," دقيقة"),m);
        duration->setCurrentIndex(duration->findData(simple&&!s.started()?s.simpleMinutes:s.minutes));duration->setMinimumWidth(102);
        pick->addWidget(usb,4);pick->addWidget(screen,4);pick->addWidget(duration,2);
        refresh=iconBtn(8,L("Refresh devices and displays","تحديث الأجهزة والشاشات"),[this,rescan]{
            message({});rescan();sync();
        });pick->addWidget(refresh);
        if(simple){
            options=btn("",[this]{paintState();},"watchOptions");
            options->setCheckable(true);
            auto extra=row(v);extra->addWidget(options);extra->addStretch();
        }
        changeDevice=btn(L("Stop and switch to the new tablet","أوقف المتابعة وانتقل للتابلت الجديد"),[this]{
            S target=pendingDevice;
            if(target.isEmpty()||!inventory().value(target).usb)return;
            s.stop();useNewDevice(target);sync();
        });
        changeDevice->setObjectName("switchWatch");v->addWidget(changeDevice);
        cardGuide=frame();auto cardLayout=col(cardGuide,8);cardLayout->setSpacing(5);
        if(!simple)v->addWidget(cardGuide);
        auto titleRow=row(cardLayout);
        guideTitle=label("",14,teal(),600);fix(guideTitle);titleRow->addWidget(guideTitle,1);
        back=btn(L("Previous","السابق"),[this]{pageLesson(lesson-1);});
        forward=btn(L("Next","التالي"),[this]{pageLesson(lesson+1);});
        back->setObjectName("watchPrev");forward->setObjectName("watchNext");
        for(auto b:{back,forward}){b->setFixedHeight(28);b->setStyleSheet("font-size:12px;padding:0 9px;");titleRow->addWidget(b);}
        auto line=row(cardLayout);
        sketch=new ConnectionSketch;sketch->setObjectName("watchDrawing");sketch->setFixedHeight(simple?115:90);
        guideText=paragraph("",13);guideText->setObjectName("watchLesson");line->addWidget(sketch,4);line->addWidget(guideText,5);
        bar=new QProgressBar;bar->setTextVisible(false);bar->setFixedHeight(7);v->addWidget(bar);
        bar->setStyleSheet("QProgressBar{border:0;border-radius:3px;background:"+edge()+
                           ";}QProgressBar::chunk{background:"+teal()+";border-radius:3px;}");
        readout=paragraph("");v->addWidget(readout);
        timeline=new ObservationStrip(s);timeline->setAccessibleName(L("Event times","توقيتات الأحداث"));v->addWidget(timeline);
        auto report=row(v);
        symptom=combo();symptom->setObjectName("watchSymptom");symptom->setAccessibleName(L("Symptom","العَرَض"));
        for(auto e:{Event::Blank,Event::Frozen,Event::Pen,Event::Replug,Event::Back})
            symptom->addItem(describe(e),int(e));
        report->addWidget(symptom,1);
        mark=btn(L("Mark now","سجّل دلوقتي"),[this]{
            if(!s.started()){practiceStep(true);pageLesson(2);return;}
            if(s.running){
                auto kind=simple?(s.awaitingRecovery()?Event::Back:Event::Problem):Event(symptom->currentData().toInt());
                s.note(kind);
            }
            paintState();
        },"watchMark");report->addWidget(mark);
        if(simple){
            mark->setStyleSheet("QPushButton#watchMark{background:#5059b9;color:white;border:0;border-radius:8px;font-size:16px;font-weight:600;min-height:43px;}");
        }
        instructions=new QWidget;
        auto help=col(instructions,0);help->addStretch();
        practice=paragraph("");practice->setObjectName("watchPractice");
        practice->setStyleSheet("font-size:13px;border-radius:8px;padding:10px;color:"+teal()+";background:"+wash()+";");
        help->addWidget(practice);
        connect(symptom,QOverload<int>::of(&QComboBox::currentIndexChanged),practice,[this]{practiceStep(false);});
        help->addStretch();
        v->addWidget(instructions,1);
        entries=new QListWidget;entries->setAccessibleName(L("Timeline","سجل التوقيتات"));entries->setMinimumHeight(84);
        entries->setSizePolicy(QSizePolicy::Ignored,QSizePolicy::Ignored);
        entries->setStyleSheet("QListWidget{background:"+bg()+";border:0;border-radius:8px;font-size:13px;}"
                               "QListWidget::item{padding:5px 8px;}");
        entries->setSelectionMode(QAbstractItemView::NoSelection);
        entries->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
        auto actions=row(v);
        primary=btn("",[this]{toggle();},"watchStart");
        primary->setStyleSheet(simple?S("QPushButton#watchStart:enabled{background:#5059b9;color:white;border:0;border-radius:8px;padding:0 14px;min-height:40px;font-weight:600;}"
                                        "QPushButton#watchStart[stopping=true]:enabled{background:transparent;color:"+ink()+";border:1px solid "+edge()+";}"):
            S("QPushButton#watchStart{background:#5059b9;color:white;border:0;border-radius:8px;padding:0 14px;}"));
        actions->addWidget(primary);actions->addStretch();
        folder=btn(L("Logs folder","مجلد السجلات"),[this]{
            if(!QDesktopServices::openUrl(QUrl::fromLocalFile(State::directory())))message(State::directory());
        });actions->addWidget(folder);
        save=btn(L("Save copy","حفظ نسخة"),[this]{saveAs();});actions->addWidget(save);
        feedback=paragraph("");feedback->hide();v->addWidget(feedback);
        if(simple){v->addWidget(cardGuide);v->addStretch();}
        v->addWidget(entries,1);
        journal=paragraph("",12);v->addWidget(journal);
        auto limits=paragraph(L("Once per second we check Windows presence. Brief drops may be missed. Mark a black or frozen screen or an unresponsive pen yourself. The monitor cannot see the image.",
                                "بنتابع ظهور الجهاز والشاشة في ويندوز كل ثانية. ممكن يفوتنا فصل سريع. سجّل اسوداد الشاشة أو تعليق الصورة أو القلم يدويًا. البرنامج ما بيشوفش الصورة المعروضة."),12);
        if(simple)limits->setText(L("Windows checks the connection every second. Short drops can be missed. Mark pen and picture problems yourself.",
                                      "بنتابع الاتصال كل ثانية. ممكن يفوتنا فصل سريع. لو القلم أو الصورة علّقوا سجّل ده بنفسك."));
        outer->addWidget(limits);
        connect(&repaintTimer,&QTimer::timeout,this,[this]{paintState();});
        connect(usb,QOverload<int>::of(&QComboBox::currentIndexChanged),this,[this](int i){
            if(!s.started()&&i>=0){s.usbKey=usb->currentData().toString();s.picked=true;lesson=1;paintState();}
        });
        connect(screen,QOverload<int>::of(&QComboBox::currentIndexChanged),this,[this](int i){
            if(!s.started()&&i>=0){s.screenKey=screen->currentData().toString();s.picked=true;lesson=1;paintState();}
        });
        connect(duration,QOverload<int>::of(&QComboBox::currentIndexChanged),this,[this](int i){
            if(!s.started()&&i>=0){
                if(simple)s.simpleMinutes=duration->currentData().toInt();else s.minutes=duration->currentData().toInt();
                lesson=2;paintState();
            }
        });
        connect(qApp,&QGuiApplication::screenAdded,this,[this]{if(isVisible()&&!s.started())sync();});
        connect(qApp,&QGuiApplication::screenRemoved,this,[this]{if(isVisible()&&!s.started())sync();});
    }
    void sync(){
        const auto list=inventory();
        const S owner=current(),candidate=nextUsbDevice(list,owner,s.usbKey);
        const bool changed=!owner.isEmpty()&&owner!=s.previousActive;
        const bool gone=!s.usbKey.isEmpty()&&!list.value(s.usbKey).usb;
        s.previousActive=owner;
        if(s.running){
            pendingDevice=gone&&!candidate.isEmpty()&&candidate!=s.usbKey?candidate:S();
        }else if(!s.usbKey.isEmpty()&&!candidate.isEmpty()&&candidate!=s.usbKey&&
                 ((gone&&!s.presentAtStart.contains(candidate))||(changed&&!gone))){
            useNewDevice(candidate);
        }
        QSignalBlocker durationLock(duration);duration->setCurrentIndex(duration->findData(simple&&!s.started()?s.simpleMinutes:s.minutes));
        QSignalBlocker a(usb),b(screen);
        usb->clear();screen->clear();
        auto noUsb=L("No USB tracking","بدون متابعة USB");
        auto noVideo=L("No display tracking","بدون متابعة الشاشة");
        if(s.started()){
            usb->addItem(s.usbKey.isEmpty()?noUsb:s.usbCaption,s.usbKey);
            screen->addItem(s.screenKey.isEmpty()?noVideo:s.screenCaption,s.screenKey);
        }else{
            const auto devices=inventory();
            if(!s.picked)s.usbKey=candidate;
            usb->addItem(noUsb,S());
            for(auto it=devices.cbegin();it!=devices.cend();++it){
                const auto &d=it.value();
                if(d.usb)usb->addItem(usbPickerCaption(d,usb->count(),simple),it.key());
            }
            screen->addItem(noVideo,S());
            const auto displays=s.readScreens();
            for(auto it=displays.names.cbegin();it!=displays.names.cend();++it)
                screen->addItem(it.value(),it.key());
            if(screen->count()==1)screen->setItemText(0,L("No display available","مفيش شاشة متاحة"));
            if(usb->findData(s.usbKey)<0){
                s.usbKey.clear();s.picked=!s.screenKey.isEmpty();
            }
            if(screen->findData(s.screenKey)<0)s.screenKey.clear();
            usb->setCurrentIndex(usb->findData(s.usbKey));
            screen->setCurrentIndex(screen->findData(s.screenKey));
        }
        paintState();
    }
};
} // namespace longwatch
