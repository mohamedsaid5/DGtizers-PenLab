#pragma once
#include "usb_monitor.h"
#include "branding.h"
#include <functional>
#include "usb_guide.h"
#include "long_watch.h"

// Kept in Lab rather than a view so a language/theme change cannot retarget a run.
// Only these in-memory identifiers contain the raw USB instance key. Reports carry
// its VID/PID and event offsets, never the Windows device path or other USB IDs.
struct UsbCheckState {
    longwatch::State watch;
    using Result = usbcheck::Result;
    using Run = usbcheck::Run;
    using OtherPC = usbcheck::OtherPC;
    std::vector<Run> runs;
    QVector<S> dates, ids;
    S selected, labelText, displayName;
    bool chosen = false, configuring = true, manuallyChosen = false;
    bool illustrated=true;
    S labelArchive,previousActive;
    QSet<S> presentAtStart;
    bool archive(){
        if(runs.empty())return true;
        if(running())return false;
        const auto folder=longwatch::State::directory();
        const auto dest=folder+"/USB-"+QDateTime::currentDateTime().toString("yyyyMMdd-HHmmss")+"-"+fileId().left(8)+".json";
        if(storeDir.isEmpty()||!QDir().mkpath(folder)||!put(dest,report()))return false;
        labelArchive=dest;
        return true;
    }
    int stage = 0;
    quint64 revision=0;
    OtherPC peer = OtherPC::unknown;
    QTimer timer;
    usbcheck::Notifications notifications;
    int gapLimit=65;
    std::function<void(S)> bindInput;
    void receive(const S &key,const Event &event) {
        if(!running()||last().blind()||!last().connected||key!=str(last().key)||!event.pen||event.penButtonsOnly)return;
        if(event.cancelled){runs.back().stream.interrupt();return;}
        runs.back().stream.receive(int(clock.elapsed()),event.time,event.contact);
    }
    void leaveInput(){
        if(running()){runs.back().stream.interrupt();runs.back().stream.lostFocus=true;}
    }
    void releaseInput(){
        notifications.close();
        if(bindInput)bindInput({});
    }
    QElapsedTimer clock;
    std::function<usbcheck::Snapshot()> read = usbcheck::readPresent;

    UsbCheckState() {
        timer.setTimerType(Qt::PreciseTimer);
        timer.setInterval(Run::period);
        QObject::connect(&timer,&QTimer::timeout,&timer,[this] {
            auto sample = read();
            sampleAt(int(qMin<qint64>(clock.elapsed(),INT_MAX)), sample);
        });
    }
    bool running() const {return !runs.empty() && runs.back().running();}
    const Run &last() const {
        static const Run empty;
        return runs.empty() ? empty : runs.back();
    }
    void reset() {
        timer.stop();
        if(running())releaseInput();
        runs.clear(); dates.clear(); ids.clear();presentAtStart.clear();
        chosen=manuallyChosen=false; selected.clear(); displayName.clear(); labelText.clear();
        peer=OtherPC::unknown; stage=0; configuring=true;
    }
    bool canCompare() const {
        return !runs.empty() && runs.size()<3 &&
            (last().result==Result::interrupted || last().result==Result::absent || (last().result==Result::stable && last().stream.gapCount));
    }
    bool differentModel(S vid) const {
        for (int i=0;i<stage && i<ids.size();++i)
            if (!ids[i].isEmpty() && !vid.isEmpty() && ids[i]!=vid) return true;
        return false;
    }
    bool begin(S vid, bool verified) {
        if (running() || !configuring || stage<0 || stage>2 ||
            stage>int(runs.size()) || differentModel(vid) || !chosen ||
            (stage>0 && !verified)) return false;
        Run r;
        if (!r.start(selected.toStdWString(),read(),verified)) return false;
        runs.resize(stage); ids.resize(stage); dates.resize(stage);
        ++revision;
        runs.push_back(std::move(r));
        ids<<vid; dates<<QDateTime::currentDateTime().toString(Qt::ISODate);
        peer=OtherPC::unknown; configuring=false;
        if(bindInput&&!selected.isEmpty())bindInput(selected);
        clock.start();
        runs.back().stream.threshold=gapLimit;
        runs.back().eventsAvailable=notifications.open(runs.back().key);
        timer.start();
        return true;
    }
    void sampleAt(int ms,const usbcheck::Snapshot &s) {
        if (!running()) return;
        if(ms>=Run::duration)notifications.close();
        notifications.drain(runs.back());
        runs.back().sample(ms,s);
        if (!running()) { timer.stop();releaseInput(); }
    }
    void stop() {
        if(!running()) return;
        timer.stop();
        notifications.close();notifications.drain(runs.back());
        runs.back().result=Result::incomplete;releaseInput();
        runs.back().initial.clear();
    }
    bool belongsTo(const S &key) const {
        return !key.isEmpty() && !running() && !runs.empty() && str(last().key)==key;
    }
    static S stageName(int i) {
        if (i==1) return L("Known-good cable","كابل بيانات سليم");
        if (i==2) return L("Another port","منفذ تاني");
        return L("First check","الفحص الأول");
    }
    static S status(S code) {
        if (code=="stable") return L("Stable for 30 s","ثابت لمدة ٣٠ ثانية");
        if (code=="interrupted") return L("Connection lost","انقطع الاتصال");
        if (code=="not_detected") return L("Device not identified","الجهاز لم يظهر");
        if (code=="unassigned") return L("New USB device","ظهر جهاز USB جديد");
        if (code=="incomplete") return L("Incomplete","رصد غير مكتمل");
        if (code=="watching") return L("Monitoring","جاري المتابعة");
        return L("Ready","جاهز");
    }
    static S findings(usbcheck::Advice a) {
        using A=usbcheck::Advice;
        switch(a) {
        case A::stable:
            return L("Windows kept the USB device in its list. Check pen input separately.",
                     "الجهاز فضل ظاهر في ويندوز. اختبر استجابة القلم بشكل منفصل.");
        case A::cable:
            return L("Stable with the replacement cable. Check the original cable first.",
                     "الاتصال استقر مع الكابل البديل. راجع الكابل الأصلي الأول.");
        case A::port:
            return L("Stable on the other port. Recheck the original computer port.",
                     "الاتصال استقر على المنفذ التاني. راجع منفذ الكمبيوتر الأصلي.");
        case A::station:
            return L("The device worked on another computer. Check this computer’s USB ports, power and drivers.",
                     "الجهاز اشتغل على كمبيوتر تاني. راجع منافذ الكمبيوتر ده والطاقة والتعريفات.");
        case A::inspect:
            return L("The issue followed the tablet. Ask a technician to inspect its USB socket, power and electronics. A socket fault is unconfirmed.",
                     "المشكلة اتكررت على كمبيوتر تاني. خلّي فنّي يراجع السوكت والطاقة ودائرة الجهاز. عطل السوكت غير مؤكد.");
        case A::compare:
            return L("Repeat the check and change just one thing at a time. A drop alone cannot identify a faulty socket.",
                     "كرّر الفحص وغيّر حاجة واحدة كل مرة. الفصل وحده ما يحددش إن السوكت تالف.");
        case A::uncertain:
            return L("Try the same tablet and good data cable on another computer for 30 s. Record what you saw.",
                     "جرّب نفس الجهاز وكابل البيانات السليم على كمبيوتر تاني لمدة ٣٠ ثانية. سجّل النتيجة بنفسك.");
        default:
            return L("Refresh, select the correct USB device and repeat this check.",
                     "حدّث القائمة واختار جهاز USB الصحيح وأعد الفحص.");
        }
    }
    static S phaseName(int i){
        switch(i){
        case 0:return L("Cable still","الكابل ثابت");
        case 1:return L("Tablet end","طرف التابلت");
        case 2:return L("PC end","طرف الكمبيوتر");
        default:return L("Recovery","استقرار بعد الحركة");
        }
    }
    static S movement(int ms){
        const int p=usbcheck::phase(ms);
        S instruction;
        if(p==0)instruction=L("Keep the cable still. Draw small continuous loops with light pressure.",
            "ثبّت الكابل وارسم دوائر صغيرة متصلة بضغط خفيف.");
        if(p==1)instruction=L("Keep drawing. Gently move the cable near the tablet. Do not twist the plug.",
            "كمّل الدوائر وحرّك السلك برفق قرب التابلت من غير ضغط على السوكت.");
        if(p==2)instruction=L("Keep drawing. Move only the cable near the computer, gently.",
            "كمّل الرسم وحرّك السلك برفق عند الكمبيوتر بس.");
        if(p==3)instruction=L("Hold both ends still and keep drawing until the timer ends.",
            "ثبّت الطرفين وكمّل الرسم لحد نهاية الوقت.");
        return n(p+1)+"/4  ·  "+n((qMax(0,qMin(30000,(p+1)*8000)-ms)+999)/1000)+L(" s   "," ث   ")+instruction;
    }
    bool hasLoss()const{
        return std::any_of(runs.begin(),runs.end(),[](const Run& t){
            return t.result==Result::absent||t.drops>0;
        });
    }
    S conclusion()const{
        if(runs.empty())return {};
        const auto &r=last();
        if(!usbcheck::comparable(r.result))return findings(usbcheck::Advice::retry);
        const bool priorLoss=hasLoss();
        const bool priorGap=std::any_of(runs.begin(),runs.end(),[](const Run& t){return t.stream.gapCount>0;});
        S line;
        if(r.result==Result::stable&&!priorLoss&&priorGap){
            if(r.stream.gapCount)line=L("Pen data paused while USB stayed present. Repeat with continuous contact and compare the input driver.",
                "بيانات القلم اتقطعت والجهاز فضل ظاهر. كرّر من غير رفع السن وراجع التعريف.");
            else if(!r.stream.enough())line=L("Insufficient pen activity to compare data. Repeat the test.","بيانات القلم مش كفاية للمقارنة. كرر الجولة.");
            else line=L("Pen gaps did not repeat. Repeat the same movement to confirm. USB loss was not observed.",
                "فجوات القلم ما اتكررتش. أعد نفس الحركة للتأكد. ما رصدناش فصل USB.");
        } else if(!priorLoss)line=L("USB remained present.","الجهاز فضل متصل بالـ USB.");
        else line=findings(usbcheck::advice(runs,peer));
        int nearTab=0,nearPc=0;
        for(const auto &t:runs)for(const auto &c:t.changes)if(!c.present){
            nearTab+=usbcheck::phase(c.ms)==1;nearPc+=usbcheck::phase(c.ms)==2;
        }
        if(nearTab||nearPc)line+=L("  Drops near tablet  ","  فصل عند التابلت  ")+n(nearTab)+
            L("  ·  Near PC  ","  ·  عند الكمبيوتر  ")+n(nearPc)+".";
        if(r.stream.pendingGap(r.elapsed)>0)line+=L("  No further reports after contact. Repeat while moving.","  العينات وقفت قبل نهاية الوقت. كرّر مع الحركة.");
        if(!r.blind()&&!r.stream.enough())line+=L("  Pen stream not fully tested.","  رصد القلم غير مكتمل.");
        if(priorLoss&&r.result==Result::stable&&r.stream.gapCount)line+=L("  Pen pauses still need review.","  راجع فجوات القلم كمان.");
        return line;
    }
    Obj report() const {
        Arr trials;
        for (int i=0;i<int(runs.size());++i) {
            const auto &r=runs[i];
            Arr events,periods,pauses;
            for(int j=0;j<4;++j){
                int drops=0;
                for(auto c:r.changes)if(!c.present&&usbcheck::phase(c.ms)==j)++drops;
                periods.append(Obj{{"prompt",phaseName(j)},{"startMs",j*8000},{"contactSamples",r.stream.counts[j]},
                                   {"penGaps",r.stream.gaps[j]},{"usbDrops",drops}});
            }
            for(auto g:r.stream.pauses)pauses.append(Obj{{"ms",g.at},{"lengthMs",g.length}});
            for(const auto &c:r.changes)
                events.append(Obj{{"ms",c.ms},{"present",c.present}});
            trials.append(Obj{{"stage",i},{"date",dates.at(i)},{"vidPid",ids.at(i)},
                              {"operatorConfirmedMissing",r.blind()},{"result",usbcheck::code(r.result)},
                              {"elapsedMs",r.elapsed},{"samples",r.reads},{"errors",r.errors},
                              {"maxPollGapMs",r.longestGap},{"drops",r.drops},{"returns",r.returns},
                              {"events",events},{"pnpNotifications",r.eventsAvailable},{"phases",periods},
                              {"penSamples",r.stream.packets},{"gapThresholdMs",r.stream.threshold},
                              {"unresolvedPauseMs",r.stream.pendingGap(r.elapsed)},{"continuousGapCount",r.stream.gapCount},{"maxPenGapMs",r.stream.maxPause},
                              {"penPauses",pauses},{"penEvidence",r.stream.enough()},{"focusLost",r.stream.lostFocus}});
        }
        Obj out{{"type","PenLab USB observations"},{"reference",labelText},
                   {"intervalMs",Run::period},{"trials",trials},
                   {"otherPCReported",peer==OtherPC::works?"works":peer==OtherPC::issue?"same_issue":"unknown"},
                   {"finding",conclusion()},
                   {"limits",L("Presence and pen timing only. Brief drops may be missed. Pauses can be voluntary. Movement is prompted, not measured.",
                               "الحركة حسب التعليمات. ممكن تفوت انقطاعات قصيرة أو تظهر فجوات لو وقفت الرسم. القياس مش كهربائي.")}};
        branding::stamp(out);
        return out;
    }
    S readable() const {
        const auto o=report();
        QStringList lines={branding::title("PenLab  •  USB"),labelText,conclusion(),"",summary(o)};
        for(auto v:o["trials"].toArray()){
            auto t=v.toObject();
            lines<<""<<stageName(t["stage"].toInt())+"   "+t["date"].toString()+"   "+t["vidPid"].toString();
            lines<<L("Pen samples   ","عينات القلم   ")+n(t["penSamples"].toInt())+
                L("   •   Gap threshold   ","   •   حد الفجوة   ")+n(t["gapThresholdMs"].toInt())+" ms";
            if(t["unresolvedPauseMs"].toInt())lines<<L("No new reports at end   ","توقفت العينات في النهاية   ")+n(t["unresolvedPauseMs"].toInt())+" ms";
            if(!t["penEvidence"].toBool())lines<<L("Incomplete pen data. Draw through all four steps with the test focused.","عيّنات القلم ناقصة. ارسم في كل المراحل وخلي الاختبار مفتوح قدّامك.");
            if(!t["pnpNotifications"].toBool())lines<<L("Polling only. Short USB interruptions may be missed.","رصد دوري فقط. ممكن تفوت انقطاعات USB سريعة.");
            for(auto part:t["phases"].toArray()){
                auto p=part.toObject();int from=p["startMs"].toInt();
                if(from>=t["elapsedMs"].toInt())break;
                lines<<n(from/1000)+" – "+n(qMin(from+8000,t["elapsedMs"].toInt())/1000)+" s   "+p["prompt"].toString()+
                    L("   •   Contact samples ","   •   عينات لمس ")+n(p["contactSamples"].toInt())+
                    L("   •   Pen gaps ","   •   فجوات القلم ")+n(p["penGaps"].toInt())+
                    L("   •   USB drops ","   •   فصل USB ")+n(p["usbDrops"].toInt());
            }
            for(auto ev:t["events"].toArray()){
                auto c=ev.toObject();lines<<n(c["ms"].toInt())+" ms   "+(c["present"].toBool()?L("USB returned","الـUSB رجع"):L("USB lost","الـUSB فصل"));
            }
        }
        lines<<""<<o["limits"].toString();
        return lines.join("\r\n");
    }
    static S summary(const Obj &o) {
        QStringList notes;
        for (auto v:o["trials"].toArray()) {
            Obj r=v.toObject();
            notes<<stageName(r["stage"].toInt())+" · "+status(r["result"].toString())+
                   " · "+n(r["drops"].toInt())+L(" drops"," فصل")+
                   " · "+n(r["returns"].toInt())+L(" returns"," رجوع")+
                   L(" · Pen pauses "," · فجوات القلم ")+n(r["continuousGapCount"].toInt())+" · "+n(r["maxPenGapMs"].toInt())+" ms";
        }
        auto other=o["otherPCReported"].toString();
        if (other=="works" || other=="same_issue")
            notes<<L("Other PC (reported)","كمبيوتر تاني حسب المستخدم")+" · "+
                (other=="works"?L("Worked","اشتغل"):L("Same issue","نفس المشكلة"));
        return notes.join("   /   ");
    }
};

// Elapsed time runs left to right in either UI language, like the pressure graph.
class UsbTrace final : public QWidget {
    UsbCheckState &state;
public:
    int lesson=0;
    QTimer animate;
    int tick=0;
    void showEvent(QShowEvent *) override {if(state.configuring)animate.start();}
    void hideEvent(QHideEvent *) override {animate.stop();}
    explicit UsbTrace(UsbCheckState &s):state(s) {
        animate.setInterval(52);
        connect(&animate,&QTimer::timeout,this,[this]{tick=(tick+1)%60;update();});
        setMinimumHeight(76); setMaximumHeight(230);
        setAccessibleName(L("USB presence over 30 seconds","متابعة اتصال USB لمدة ٣٠ ثانية"));
        setSizePolicy(QSizePolicy::Expanding,QSizePolicy::Expanding);
    }
    void paintEvent(QPaintEvent *) override {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        const QRectF r=QRectF(rect()).adjusted(1,1,-1,-1);
        p.setBrush(QColor(dark?"#141519":"#f6f6f9")); p.setPen(Qt::NoPen);
        p.drawRoundedRect(r,10,10);
        auto x=[&](int ms){return 24.+qBound(0,ms,30000)*(width()-48.)/30000.;};
        auto f=font(); f.setPixelSize(11);p.setFont(f);
        for(int i=0;!state.configuring && i<=30;i+=5) {
            p.setPen(QPen(QColor(edge()),1,Qt::DashLine));
            double u=x(i*1000);
            p.drawLine(QPointF(u,10),QPointF(u,height()-24));
            p.setPen(QColor(muted()));
            p.drawText(QRectF(u-20,height()-22,40,20),Qt::AlignCenter,n(i)+L(" s"," ث"));
        }
        const auto &t=state.last();
        auto piece=[&](int start,int end,bool connected){
            const bool blind=t.blind();
            const qreal y=(height()-20)*(blind?.5:connected?.30:.72);
            p.setPen(QPen(QColor(blind?muted():connected?teal():alert()),3,
                          blind?Qt::DotLine:Qt::SolidLine,Qt::RoundCap));
            p.drawLine(QPointF(x(start),y),QPointF(x(end),y));
        };
        if (state.configuring) {
            // Sketch a USB data cable between a tablet and computer.
            const qreal cy=height()*.5,cx=width()/2.;
            const double k=qBound(1.,height()/94.,1.9);
            p.translate(cx,cy);p.scale(k,k);p.translate(-cx,-cy);
            p.setPen(QPen(QColor(teal()),1.7,Qt::SolidLine,Qt::RoundCap));
            p.setBrush(QColor(wash()));
            p.drawRoundedRect(QRectF(cx-105,cy-15,48,30),4,4);
            p.drawLine(QPointF(cx-96,cy-15),QPointF(cx-96,cy+15));
            for (int j=-1;j<2;++j) p.drawPoint(QPointF(cx-100.5,cy+6*j));
            p.drawRoundedRect(QRectF(cx+57,cy-16,48,29),4,4);
            p.drawLine(QPointF(cx+81,cy+13),QPointF(cx+81,cy+17));
            p.drawLine(QPointF(cx+70,cy+17),QPointF(cx+92,cy+17));
            if(lesson==1){
                p.setPen(QPen(QColor(teal()),1.6,Qt::SolidLine,Qt::RoundCap));
                for(int i=0;i<3;++i){
                    p.drawLine(QPointF(cx+71,cy-9+6*i),QPointF(cx+96,cy-9+6*i));
                    p.drawPoint(QPointF(cx+64,cy-9+6*i));
                }
                p.setBrush(Qt::NoBrush);
                const int item=(tick/20)%3;
                p.drawRoundedRect(QRectF(cx+61,cy-12+6*item,39,6),2,2);
            }
            if(lesson==2){
                p.setBrush(Qt::NoBrush);
                p.drawEllipse(QPointF(cx+81,cy-1),10,10);
                p.drawLine(QPointF(cx+81,cy-1),QPointF(cx+81,cy-8));
                p.translate(cx+81,cy-1);p.rotate(6*tick);
                p.drawLine(QPointF(),QPointF(0,-8));p.rotate(-6*tick);p.translate(-cx-81,-cy+1);
            }
            p.drawRoundedRect(QRectF(cx-57,cy-4,10,8),1,1);
            p.drawRoundedRect(QRectF(cx+47,cy-4,10,8),1,1);
            QPainterPath link; link.moveTo(cx-47,cy);
            link.cubicTo(cx-10,cy+32,cx+10,cy-32,cx+47,cy);
            p.setBrush(Qt::NoBrush);p.drawPath(link);
            if(lesson==0 && state.stage==1){
                p.setPen(QPen(QColor(muted()),1.2,Qt::DashLine));
                p.translate(0,14);p.drawPath(link);p.translate(0,-14);
            }
            if(lesson==0 && state.stage==2){
                p.setPen(QPen(QColor(teal()),1.8));
                p.drawRect(QRectF(cx+68,cy-11,24,7));p.drawRect(QRectF(cx+68,cy+2,24,7));
                p.fillRect(QRectF(cx+70,cy+4,20,3),QColor(teal()));
            }
            if(lesson==0){
                p.setBrush(QColor(teal()));p.setPen(Qt::NoPen);
                p.drawEllipse(link.pointAtPercent(tick/60.),3.7,3.7);
            }
            return;
        }
        int start=0; bool on=true;
        for(auto c:t.changes) {
            piece(start,c.ms,on);
            p.setPen(QPen(QColor(alert()),2));
            p.drawLine(QPointF(x(c.ms),(height()-20)*.30),QPointF(x(c.ms),(height()-20)*.72));
            start=c.ms; on=c.present;
        }
        piece(start,t.elapsed,on);
        p.setPen(QPen(QColor(muted()),1,Qt::DashLine));
        for(int ms:{8000,16000,24000})p.drawLine(QPointF(x(ms),4),QPointF(x(ms),height()-23));
        p.setPen(QPen(QColor("#dd8c19"),3));
        for(auto pause:t.stream.pauses)p.drawLine(QPointF(x(pause.at),height()-27),QPointF(x(pause.at+pause.length),height()-27));
    }
};

class UsbCheckPage final : public QWidget {
    using Result=usbcheck::Result;
    using OtherPC=usbcheck::OtherPC;
    UsbCheckState &s;
    const bool simple;
    std::function<QMap<S,Device>()> inventory;
    std::function<S()> active;
    QComboBox *picker=nullptr,*peer=nullptr;
    QLineEdit *reference=nullptr;
    QCheckBox *confirm=nullptr;
    QLabel *flow=nullptr;
    QPushButton *guide=nullptr,*archives=nullptr,*switchTarget=nullptr;
    ConnectionSketch *sketch=nullptr;
    QProgressBar *progress=nullptr;
    S pendingDevice;
    QLabel *roundTitle=nullptr,*stages[4]={}, *heading=nullptr,*message=nullptr,*stats=nullptr,*feedback=nullptr;
    QPushButton *action=nullptr,*again=nullptr,*clear=nullptr,*save=nullptr,*refresh=nullptr;
    UsbTrace *trace=nullptr;
    QPushButton *previousStep=nullptr,*nextStep=nullptr;
    QTimer redraw;
    longwatch::WatchPage *watchPage=nullptr;
    QPushButton *quickMode=nullptr,*longMode=nullptr;
    QStackedWidget *sections=nullptr;
    void showMode(bool extended){
        if(s.running()&&extended)return;
        if(simple&&s.watch.running&&!s.running())extended=true;
        s.watch.open=extended;
        quickMode->setChecked(!extended);
        longMode->setChecked(extended);
        sections->setCurrentIndex(extended?1:0);
        sync();
    }
    bool wasRunning=false;
    static QLabel *para(int size,S tone,int weight=400) {
        auto l=label("",size,tone,weight);
        l->setWordWrap(true); fix(l);
        return l;
    }
    void showNote(const S &text) {
        feedback->setText(text);feedback->setVisible(!text.isEmpty());
    }
    void saveReport() {
        S format;
        auto name=QFileDialog::getSaveFileName(this,L("Save USB observations","حفظ نتيجة اختبار USB"),
              "PenLab-USB-"+QDateTime::currentDateTime().toString("yyyyMMdd-HHmmss"),
              L("Text report (*.txt);;JSON (*.json)","تقرير نصي (*.txt);;JSON (*.json)"),&format);
        if(name.isEmpty())return;
        bool ok=false;
        if(name.endsWith(".json",Qt::CaseInsensitive)||(!name.endsWith(".txt",Qt::CaseInsensitive)&&format.contains("*.json"))){
            if(!name.endsWith(".json",Qt::CaseInsensitive))name+=".json";
            ok=put(name,s.report());
        }else{
            if(!name.endsWith(".txt",Qt::CaseInsensitive))name+=".txt";
            QSaveFile f(name);
            const auto data=QByteArray::fromHex("efbbbf")+s.readable().toUtf8();
            ok=f.open(QIODevice::WriteOnly)&&f.write(data)==data.size()&&f.commit();
        }
        showNote(ok?L("Report saved","تم حفظ التقرير"):L("Could not save. Choose another folder.","تعذر الحفظ. اختار مجلد تاني."));
    }
    bool beginDevice(S key,bool manual){
        if(s.running())return false;
        const bool hadResult=!s.runs.empty();
        if(hadResult&&!s.archive()){
            showNote(L("Save the current result before switching. Automatic backup failed.","الحفظ التلقائي فشل. احفظ النتيجة قبل تغيير الجهاز."));
            return false;
        }
        s.reset();pendingDevice.clear();
        s.selected=key;s.chosen=true;s.manuallyChosen=manual;
        reference->clear();trace->lesson=0;
        {QSignalBlocker b(confirm);confirm->setChecked(false);}
        {QSignalBlocker b(peer);peer->setCurrentIndex(0);}
        showNote(hadResult?L("Ready for the new device. The prior report is in Logs.","جاهز للجهاز الجديد. التقرير السابق محفوظ في السجلات."):S());
        return true;
    }
    void edit(int index) {
        s.stage=index;s.configuring=true;trace->lesson=0;
        confirm->setChecked(false);
        showNote({});
        sync();
    }
    void handleAction() {
        if (s.running()) {s.stop();paintState();return;}
        if (!s.configuring) {
            if(s.canCompare())edit(int(s.runs.size()));
            else edit(s.stage);
            return;
        }
        const auto devices=inventory();
        const auto d=devices.value(s.selected);
        if ((!s.selected.isEmpty() && !d.usb) ||
            !s.begin(str(d.vidpid),confirm->isChecked())) {
            showNote(L("Could not confirm this USB device. Refresh the list and check your selection.",
                       "تعذر تأكيد ظهور الجهاز. حدّث القائمة وراجع اختيارك."));
            return;
        }
        s.presentAtStart.clear();
        for(auto i=devices.cbegin();i!=devices.cend();++i)if(i->usb)s.presentAtStart.insert(i.key());
        s.displayName=picker->currentText();
        showNote({});
        paintState();
    }
    S fractionStep(int i)const{return L("Guide ","شرح ")+n(i+1)+L(" of 3"," من ٣");}
    S task() const {
        if(trace->lesson==1)
            return L("Refresh the list and select the tablet. If it stays missing, choose Device missing and confirm it is plugged in.",
                     "حدّث القائمة واختار التابلت. لو ما ظهرش، اختار «الجهاز مش ظاهر» وأكّد إنك موصّله.");
        if(trace->lesson==2)
            return L("Start the 30 s test. Draw continuously. Move only the cable when prompted, never pull or twist the connector.",
                     "ابدأ فحص ٣٠ ثانية. ارسم باستمرار وحرّك السلك وقت الطلب فقط، من غير شد أو لَيّ الفيشة.");
        if (s.stage==1)
            return L("Keep the same tablet and computer port. Replace only the cable with a proven data cable. Refresh and select the tablet again.",
                     "سيب نفس الجهاز ونفس منفذ الكمبيوتر. بدّل الكابل بس بكابل جرّبت نقل البيانات بيه، وحدّث القائمة واختار الجهاز.");
        if (s.stage==2)
            return L("Keep the same tablet and good cable. Use a different port directly on this computer, then refresh and check your selection.",
                     "استخدم نفس الجهاز وكابل البيانات السليم. وصّله بمنفذ تاني في نفس الكمبيوتر مباشرة، وحدّث القائمة وراجع الاختيار.");
        return L("Connect the tablet by USB, select it and press Start. Keep drawing circles and move the cable only when prompted.",
                 "وصّل التابلت بكابل بيانات، اختاره واضغط ابدأ. ارسم دواير باستمرار وحرّك السلك وقت الطلب بس.");
    }
    // Both views share begin/stop, the snapshots and the same saved report.
    // Simple shows only the current movement and one recommended next action.
    void simpleInstructions(){
        const auto &r=s.last();
        const bool setup=s.configuring,running=s.running();
        const bool missing=s.selected.isEmpty();
        const auto unit=inventory().value(s.selected);
        const bool disconnected=setup&&!missing&&!unit.usb;
        const bool measuring=running&&!r.blind()&&r.connected;
        const bool comparing=setup&&s.stage>0;
        roundTitle->hide();
        reference->hide();trace->hide();
        previousStep->hide();nextStep->hide();
        picker->setVisible(!running);refresh->setVisible(!running);
        const bool illustrate=(setup&&!missing&&!disconnected)||measuring;
        guide->setVisible(!s.watch.open&&illustrate);
        sketch->setVisible(s.illustrated&&illustrate);
        if(setup)sketch->change(ConnectionSketch::Still);
        S title,detail;
        stats->setVisible(running);
        if(setup){
            if(disconnected){
                title=L("Reconnect the tablet","وصّل التابلت تاني");
                detail=L("Plug it back in, then refresh the list.","وصّله بكابل بيانات واضغط تحديث.");
            }else if(comparing){
                title=s.stage==1?L("Change the cable only","غيّر الكابل بس"):L("Change the computer port only","غيّر منفذ الكمبيوتر بس");
                detail=s.stage==1?
                    L("Use a data cable you know works. Keep the same tablet and computer port.",
                      "جرّب كابل بيانات متأكد إنه شغّال. خلّي التابلت ومنفذ الكمبيوتر زي ما هم."):
                    L("Keep the same tablet and replacement cable. Plug it into a different port on this computer.",
                      "سيب نفس التابلت والكابل البديل. وصّله بمنفذ تاني في نفس الكمبيوتر.");
            }else if(missing){
                title=L("Connect your tablet","وصّل التابلت");
                detail=L("Use a USB data cable. Choose the tablet above. If it still does not appear, confirm below.",
                         "وصّله بكابل بيانات واختاره من فوق. لو لسه مش ظاهر أكّد تحت إنك موصّله.");
            }else{
                title=L("Check the cable in 30 seconds","جرّب الكابل في ٣٠ ثانية");
                detail=L("Press Start and draw small circles here. Keep drawing. We’ll tell you when to gently move each end of the cable.",
                         "اضغط ابدأ وارسم دواير صغيرة هنا من غير ما ترفع القلم. هنقولك إمتى تحرّك كل طرف من السلك برفق.");
            }
        }else if(running){
            stats->setText(longwatch::stamp(qMax(0,30000-r.elapsed+999)));
            if(r.blind()){
                title=L("Looking for your tablet","بندور على التابلت");
                detail=L("Leave it plugged in until the timer ends.","سيبه متوصّل لحد ما العدّاد يخلص.");
            }else if(!r.connected){
                title=L("USB disconnected","الجهاز فصل");
                detail=L("Hold the cable still. We’re waiting for the same tablet.","ثبّت الكابل. مستنيين نفس التابلت يرجع.");
            }else{
                int phase=usbcheck::phase(r.elapsed);
                title=phase==0?L("Start drawing circles","ابدأ ارسم دواير"):
                    phase==1?L("Move the cable at the tablet","حرّك السلك عند التابلت"):
                    phase==2?L("Move the cable at the computer","حرّك السلك عند الكمبيوتر"):
                             L("Hold the cable still again","ثبّت الكابل تاني");
                detail=phase==0?L("Keep the cable still. Draw small circles on the tablet without lifting the pen.",
                                   "سيب الكابل ثابت. ارسم دواير صغيرة على التابلت من غير ما ترفع القلم."):
                    phase==3?L("Keep drawing until the timer ends.","كمّل الدواير لحد ما العدّاد يخلص."):
                    L("Keep drawing. Gently move only this end of the cable. Do not push or twist the plug.",
                      "كمّل الرسم وحرّك الطرف ده بس برفق من غير ضغط على الفيشة أو لَيّها.");
            }
            S pen=r.stream.down&&!r.stream.pendingGap(r.elapsed)?L("Pen responding","القلم بيستجيب"):
                r.stream.packets?L("Keep the tip moving","كمّل تحريك السن"):L("Waiting for your pen","مستنيين القلم");
            flow->setText((r.connected?pen:S())+(r.drops?L("    USB drops  ","    مرات الفصل  ")+n(r.drops):S()));
        }else{
            const bool gaps=r.stream.gapCount||r.stream.pendingGap(r.elapsed);
            title=r.result==Result::stable?L("USB stayed connected","اتصال USB فضل ثابت"):s.status(usbcheck::code(r.result));
            if(r.result==Result::interrupted)
                detail=s.stage==0?L("Try a different data cable in the same port. The drop alone cannot identify the cause.",
                                    "جرّب كابل بيانات تاني في نفس المنفذ. الفصل لوحده ما يحدّدش السبب."):
                       s.stage==1?L("Keep the replacement cable and try another port on this computer.",
                                    "سيب الكابل البديل وجرّب منفذ تاني في الكمبيوتر ده."):s.findings(usbcheck::advice(s.runs,s.peer));
            else if(r.result==Result::stable){
                if(s.stage>0&&s.hasLoss()){
                    detail=s.findings(usbcheck::advice(s.runs,s.peer));
                    if(gaps||!r.stream.enough())detail+=L(" Repeat the pen test with continuous contact.",
                                                          " أعد اختبار القلم من غير ما ترفع السن.");
                }else if(s.stage>0)detail=s.conclusion();
                else if(gaps)detail=L("Pen data paused. Try again while drawing continuously.","بيانات القلم وقفت شوية. أعد الفحص مع رسم متواصل.");
                else if(!r.stream.enough())detail=L("We need more pen data. Repeat while drawing throughout the check.",
                                                     "عينات القلم قليلة. أعد الفحص وارسم طول الوقت.");
                else detail=L("No USB loss or pen gaps were observed. If the issue appears later, try Long watch.",
                              "ما رصدناش فصل ولا تقطيع في القلم. لو المشكلة بتظهر بعد شوية جرّب المتابعة الطويلة.");
            }else if(r.result==Result::absent)detail=s.stage==2?s.findings(usbcheck::advice(s.runs,s.peer)):
                s.stage==1?L("Try another USB port on this computer.","جرّب منفذ تاني في الكمبيوتر ده."):
                L("Check the power and use a working data cable.","راجع الكهرباء وجرّب كابل بيانات سليم.");
            else if(r.result==Result::unassigned)detail=L("A USB device appeared. Select your tablet above, then try again.",
                                                            "ظهر جهاز USB. اختار التابلت من فوق وجرّب تاني.");
            else detail=L("Repeat the check and wait for the timer to finish.","أعد الفحص واستنى العدّاد يخلص.");
            S evidence=(s.stage>0?L("This check  ·  ","الفحص الحالي  ·  "):S())+
                          L("USB drops  ","مرات الفصل  ")+n(r.drops)+L("    Pen pauses  ","    تقطيع القلم  ")+
                          (r.stream.pendingGap(r.elapsed)?L("Paused at end","البيانات وقفت في النهاية"):
                           r.stream.enough()||r.stream.gapCount?n(r.stream.gapCount):L("Not measured","بيانات غير كافية"));
            if(!r.changes.empty()){
                const int first=r.changes.front().ms;
                evidence+="\n"+L("First drop at ","أول فصل عند ")+longwatch::stamp(first)+
                    L("  ·  Prompt at that time: ","  ·  المطلوب وقتها ")+s.phaseName(usbcheck::phase(first));
            }
            flow->setText(evidence);
        }
        heading->setText(title);message->setText(detail);
    }
    void paintState() {
        if(wasRunning&&!s.running()&&!pendingDevice.isEmpty()&&!s.last().connected&&
           inventory().value(pendingDevice).usb&&!s.presentAtStart.contains(pendingDevice)){
            const S target=pendingDevice;
            if(beginDevice(target,false)){wasRunning=false;sync();return;}
        }
        const auto &r=s.last();
        const bool setup=s.configuring,running=s.running(),done=!setup&&!running;
        if (wasRunning && !running) confirm->setChecked(false);
        wasRunning=running;
        if(running && !redraw.isActive())redraw.start(250);
        if(!running)redraw.stop();

        if(!simple)guide->setVisible(!s.watch.open);
        styleConnectionGuide(guide,s.illustrated);
        const bool measuring=!r.blind()||setup;
        auto labelText=s.stage>0?L("Optional comparison · ","مقارنة اختيارية · ")+s.stageName(s.stage):
            L("One 30-second check","فحص واحد مدته ٣٠ ثانية");
        roundTitle->setText(labelText);
        progress->setVisible(!setup);
        progress->setValue(setup?0:r.elapsed);
        for(int j=0;j<4;j++){
            auto tile=stages[j];tile->setVisible(!simple&&measuring&&(!setup||s.illustrated));
            if(tile->isHidden())continue;
            const int end=qMin(30000,(j+1)*8000);
            const bool current=running&&usbcheck::phase(r.elapsed)==j;
            const bool recorded=!setup&&r.elapsed>=end;
            const S phase=j==0?L("Hold still","ثبّت الكابل"):j==1?L("Tablet end","طرف التابلت"):
                j==2?L("PC end","طرف الكمبيوتر"):L("Hold still","ثبّت تاني");
            const auto timing=QChar(0x2066)+n(j*8)+"–"+n(end/1000)+" s"+QChar(0x2069);
            const S caption=(recorded?S("✓ "):current?S("● "):S())+phase+"\n"+timing;
            if(tile->text()!=caption){
                tile->setText(caption);
                auto tone=current?teal():recorded?successInk():muted();
                tile->setStyleSheet("font-size:12px;font-weight:600;color:"+tone+";background:"+
                    (current?wash():card())+";border-radius:8px;padding:7px 2px;border:1px solid "+(current?teal():edge())+";");
            }
        }
        previousStep->setVisible(!simple&&setup&&s.illustrated);nextStep->setVisible(!simple&&setup&&s.illustrated);
        if(!simple)sketch->setVisible(running&&!r.blind()&&s.illustrated);
        if(running)sketch->change(ConnectionSketch::Scene(r.connected?usbcheck::phase(r.elapsed):0));
        trace->setVisible(!simple&&(!setup||s.illustrated));
        archives->setVisible(!running&&!s.labelArchive.isEmpty());
        switchTarget->setVisible(running&&!pendingDevice.isEmpty());
        previousStep->setEnabled(trace->lesson>0);nextStep->setEnabled(trace->lesson<2);
        if(setup&&s.illustrated&&trace->isVisible()&&!trace->animate.isActive())trace->animate.start();
        if(!setup||!s.illustrated)trace->animate.stop();
        const S title=trace->lesson==0?L("Connect","التوصيل"):trace->lesson==1?
            L("Select device","اختار الجهاز"):L("Watch","راقب الاتصال");
        if(!simple)heading->setText(setup?(s.illustrated?L("Before starting · ","قبل البدء · ")+title:L("Ready","جاهز")):
            running?(r.blind()?L("Watching for USB changes","متابعة تغيّرات USB"):
                     r.connected?L("Connected","متصل"):L("Connection lost","انقطع الاتصال")):
                    (r.result==Result::stable?L("USB stayed connected","اتصال USB مستمر"):s.status(usbcheck::code(r.result))));
        S note=setup?task():running?
            (r.blind()?L("Keep the device plugged in. Wait for Windows to detect it.","سيب الجهاز متوصل واستنى ظهوره في ويندوز."):
             !r.connected?L("Stop moving the cable. Waiting for the same device.","ثبّت السلك. في انتظار رجوع نفس الجهاز."):
             s.movement(r.elapsed)):s.conclusion();
        if(!simple&&!setup&&!r.blind()){
            flow->setText(L("Pen samples  ","عينات القلم  ")+n(r.stream.packets)+L("    ·    Pauses  ","    ·    فجوات  ")+
                n(r.stream.gapCount)+L("    ·    Longest  ","    ·    أطول فجوة  ")+n(r.stream.maxPause)+" ms"+
                (running&&r.stream.pendingGap(r.elapsed)?
                    L("  •  No new sample for ","  •  آخر عينة من ")+n(r.stream.pendingGap(r.elapsed))+" ms":
                running&&r.elapsed>2200&&!r.stream.down?L("  •  Draw over this window","  •  ارسم فوق النافذة دي"):""));
        }
        flow->setVisible(!setup&&!r.blind());
        longMode->setEnabled(!running);
        if(done && r.result==Result::unassigned)
            note=L("A USB device appeared. Refresh and select yours before repeating. Its identity was not assumed.",
                   "ظهر جهاز USB جديد. حدّث القائمة واختار جهازك وأعد الفحص عشان نتأكد من هويته.");
        if(done && r.result==Result::absent && s.canCompare())
            note=L("No new USB device appeared while watching. Check the data cable, power and port before suspecting the socket.",
                   "ما ظهرش جهاز USB جديد وقت المتابعة. راجع كابل البيانات والطاقة والمنفذ قبل ما تشتبه في السوكت.");
        if (setup && !s.selected.isEmpty() && s.differentModel(str(inventory().value(s.selected).vidpid)))
            note=L("The USB model changed. Choose the same tablet or start a new check.",
                   "كود الموديل اتغيّر. اختار نفس التابلت أو ابدأ فحص جديد.");
        if(setup && !s.selected.isEmpty() && !inventory().value(s.selected).usb)
            note=L("The chosen tablet disappeared. Refresh and select it again, or choose Device missing.",
                   "التابلت المختار اختفى. حدّث القائمة واختاره من جديد أو اختار «الجهاز مش ظاهر».");
        if(setup&&!s.illustrated&&!s.stage&&!s.selected.isEmpty()&&inventory().value(s.selected).usb)
            note=L("Press Start and draw small loops. Follow the live prompts.","اضغط ابدأ وارسم دواير صغيرة واتبع التعليمات المباشرة.");
        if(done&&s.canCompare())note+="  "+L("Optional · repeat with one change only.","اختياري · أعد الفحص مع تغيير حاجة واحدة بس.");
        if(!simple)message->setText(note);
        if(!simple)stats->setText(setup?(s.illustrated?fractionStep(trace->lesson):S()):
                       n(qMin(30,r.elapsed/1000))+L(" / 30 s"," من ٣٠ ث")+
                       (r.blind()?"    ·    "+n(r.reads)+L(" scans"," قراءة"):
                        "    ·    "+n(r.drops)+L(" drops"," فصل")+"    ·    "+n(r.returns)+L(" returns"," رجوع")));
        trace->update();
        const bool needConfirm=setup&&(s.selected.isEmpty()||s.stage>0);
        confirm->setVisible(needConfirm);
        confirm->setText(s.selected.isEmpty()?
              L("It’s plugged in but missing from the list","الجهاز متوصّل ومش ظاهر في القائمة"):
              L("Same tablet, with the change above","نفس التابلت وغيّرت المطلوب بس"));
        picker->setEnabled(!running); refresh->setEnabled(!running);
        reference->setReadOnly(!setup);
        const bool comparable=done&&s.runs.size()==3&&r.result!=Result::stable&&usbcheck::comparable(r.result);
        peer->setVisible(comparable);
        const S primary=setup?L("Start 30 s check","ابدأ فحص ٣٠ ثانية"):
                     running?L("Stop","إيقاف"):
                     s.canCompare()?(s.stage==0?L("Compare cable","قارن بكابل تاني"):L("Compare port","قارن بمنفذ تاني")):
                     L("Repeat check","أعد الفحص");
        action->setText(primary);action->setAccessibleName(primary);
        action->setEnabled(!setup || (s.chosen && (!needConfirm||confirm->isChecked()) &&
              (s.selected.isEmpty() || (inventory().value(s.selected).usb &&
                !s.differentModel(str(inventory().value(s.selected).vidpid))))));
        ui::adorn(action,running?ui::Stop:setup?ui::Play:s.canCompare()?ui::Next:ui::Restore,"white",16);
        again->setVisible(done && s.canCompare());
        clear->setVisible(!running && !s.runs.empty());
        save->setVisible(!running && !s.runs.empty());
        if(simple)simpleInstructions();
    }
public:
    void pickMode(bool longer){showMode(longer);}
    UsbCheckPage(UsbCheckState &state,std::function<QMap<S,Device>()> list,
                 std::function<S()> current,std::function<void()> rescan,bool easy=false)
        :s(state),simple(easy),inventory(std::move(list)),active(std::move(current)) {
        setObjectName("usbCheckPage");
        auto scroll=new QScrollArea;scroll->setWidgetResizable(true);
        auto outer=col(this,0);
        auto modes=row(outer);
        quickMode=btn(L("Quick check · 30 s","فحص سريع · ٣٠ ثانية"),[this]{showMode(false);},"scope");
        longMode=btn(L("Long watch · USB && display","متابعة طويلة · USB والشاشة"),[this]{showMode(true);},"scope");
        if(simple){
            quickMode->setText(L("Cable moves · Quick check","لما أحرّك الكابل · فحص سريع"));
            longMode->setText(L("Stops later · Long watch","بعد شوية · متابعة طويلة"));
        }
        quickMode->setObjectName("scope");longMode->setObjectName("scope");
        quickMode->setAccessibleName(L("Quick check","فحص سريع"));
        for(auto b:{quickMode,longMode}){b->setCheckable(true);modes->addWidget(b,1);}
        longMode->setAccessibleName(L("Long watch","متابعة طويلة"));
        guide=btn("",[this]{s.illustrated=guide->isChecked();paintState();});
        guide->setCheckable(true);guide->setObjectName("quickGuide");if(!simple)modes->addWidget(guide);
        auto chooser=para(12,muted());
        chooser->setText(L("Quick check for a cable problem now. Use Long watch if the pen or screen stops after a while.",
            "لو المشكلة مع حركة الكابل اختار الفحص السريع. لو القلم أو الشاشة بيعلقوا بعد فترة اختار متابعة طويلة."));
        if(simple)chooser->setText(L("When does the tablet stop responding?","إمتى التابلت بيعلّق أو بيفصل؟"));
        if(simple)outer->insertWidget(0,chooser);else outer->addWidget(chooser);
        sections=new QStackedWidget;outer->addWidget(sections,1);
        sections->addWidget(scroll);
        auto page=new QWidget;scroll->setWidget(page);
        auto content=col(page,2);
        roundTitle=para(13,teal(),600);roundTitle->setObjectName("quickRound");
        content->addWidget(roundTitle);
        auto top=row(content);
        for(int j=0;j<4;++j) {
            stages[j]=label("",12,ink(),600);
            stages[j]->setObjectName("quickPhase"+n(j));
            stages[j]->setAlignment(Qt::AlignCenter);
            stages[j]->setSizePolicy(QSizePolicy::Ignored,QSizePolicy::Preferred);
            top->addWidget(stages[j],1);
        }
        auto shell=frame();content->addWidget(shell,1);
        auto v=col(shell,15);
        auto pick=row(v);
        picker=combo();picker->setObjectName("usbDevice");picker->setMinimumWidth(120);
        picker->setAccessibleName(L("USB device to check","جهاز USB المراد فحصه"));
        pick->addWidget(picker,3);
        refresh=iconBtn(8,L("Refresh USB list","تحديث أجهزة USB"),[this,rescan]{
            confirm->setChecked(false);showNote({});rescan();sync();
        });
        pick->addWidget(refresh);
        reference=new QLineEdit;
        reference->setPlaceholderText(L("Case ID","رقم الفحص"));
        reference->setToolTip(L("Optional case reference for the USB report","رقم فحص اختياري لتقرير USB"));
        reference->setAccessibleName(reference->placeholderText());reference->setMinimumWidth(100);
        reference->setText(s.labelText);reference->setMaxLength(70);
        pick->addWidget(reference,1);
        auto title=row(v);
        heading=label("",18,ink(),700);fix(heading);title->addWidget(heading,1);
        heading->setObjectName("quickTitle");if(simple)heading->setWordWrap(true);
        if(simple)title->addWidget(guide);
        stats=label("",simple?22:13,teal(),600);stats->setObjectName("quickClock");title->addWidget(stats);
        previousStep=iconBtn(8,L("Previous instruction","الشرح السابق"),[this]{trace->lesson=qMax(0,trace->lesson-1);paintState();});
        nextStep=iconBtn(8,L("Next instruction","الشرح التالي"),[this]{trace->lesson=qMin(2,trace->lesson+1);paintState();});
        previousStep->setObjectName("usbPrevStep");nextStep->setObjectName("usbNextStep");
        previousStep->setIcon(ui::icon(ui::Previous,ink()));
        nextStep->setIcon(ui::icon(ui::Next,ink()));
        title->addWidget(previousStep);title->addWidget(nextStep);
        message=para(simple?16:14,ink());message->setObjectName("usbLesson");v->addWidget(message);
        flow=para(13,teal(),600);flow->setObjectName("usbPenFlow");v->addWidget(flow);
        sketch=new ConnectionSketch;sketch->setObjectName("cableMotion");if(!simple)v->addWidget(sketch);
        progress=new QProgressBar;progress->setFixedHeight(6);progress->setTextVisible(false);progress->setRange(0,30000);
        progress->setStyleSheet("QProgressBar{border:0;background:"+edge()+";border-radius:3px}QProgressBar::chunk{background:"+teal()+";border-radius:3px}");
        v->addWidget(progress);
        trace=new UsbTrace(s);v->addWidget(trace,1);
        switchTarget=btn(L("Stop and switch to the new tablet","أوقف الرصد وانتقل للتابلت الجديد"),[this]{
            const S target=pendingDevice;
            if(target.isEmpty()||!inventory().value(target).usb)return;
            s.stop();wasRunning=false;beginDevice(target,true);sync();
        });
        switchTarget->setObjectName("switchUsb");v->addWidget(switchTarget);
        confirm=new Toggle("");confirm->setObjectName("usbConfirm");v->addWidget(confirm);
        peer=combo();peer->setObjectName("usbOtherPC");
        peer->addItem(L("Other computer · not tried","كمبيوتر تاني · لم يُجرّب"));
        peer->addItem(L("Other computer · worked","كمبيوتر تاني · اشتغل"));
        peer->addItem(L("Other computer · same problem","كمبيوتر تاني · نفس المشكلة"));
        peer->setCurrentIndex(int(s.peer));
        v->addWidget(peer);
        auto actions=row(v);
        action=btn("",[this]{handleAction();},"primary");action->setAccessibleName(L("USB check","فحص USB"));
        action->setStyleSheet("QPushButton#primary{font-size:13px;padding:0 12px;}");
        actions->addWidget(action);
        again=btn(L("Retry","إعادة"),[this]{edit(s.stage);});
        actions->addWidget(again);
        actions->addStretch(1);
        archives=btn(L("Logs","السجلات"),[]{QDesktopServices::openUrl(QUrl::fromLocalFile(longwatch::State::directory()));});
        actions->addWidget(archives);
        clear=btn(L("New","فحص جديد"),[this]{
            if(!ask(this,L("Start a new USB check? Save the current results first if you need them.",
                           "تبدأ فحص USB جديد؟ لو محتاج النتائج الحالية احفظها الأول.")))return;
            s.reset();reference->clear();
            {QSignalBlocker block(peer);peer->setCurrentIndex(0);}
            edit(0);
        });
        actions->addWidget(clear);
        save=btn(L("Save report","حفظ التقرير"),[this]{saveReport();});
        ui::adorn(save,ui::Disk,ink(),16);actions->addWidget(save);
        feedback=para(13,muted(),600);v->addWidget(feedback);feedback->hide();
        if(simple){
            sketch->setMaximumHeight(185);sketch->setMinimumHeight(112);
            sketch->setSizePolicy(QSizePolicy::Expanding,QSizePolicy::Expanding);
            v->addWidget(sketch,1);v->addStretch();
        }
        auto limits=para(12,muted());
        limits->setText(L("Draw loops for 30 s. Orange marks pen pauses, dips mark USB drops. Timing alone cannot prove a socket fault.",
                          "ارسم دوائر لمدة ٣٠ ثانية. البرتقالي فجوات القلم والنزلة فصل USB. التوقيت وحده ما يثبتش عطل السوكت."));
        if(simple)limits->setText(L("Do not pull the plug. Short interruptions can be missed.","ما تشدّش الفيشة. الفصل السريع ممكن ما يظهرش."));
        content->addWidget(limits);
        connect(&redraw,&QTimer::timeout,this,[this]{paintState();});
        connect(reference,&QLineEdit::textChanged,this,[this](S value){s.labelText=value.trimmed();});
        connect(confirm,&QCheckBox::toggled,this,[this](bool checked){if(checked)trace->lesson=2;paintState();});
        connect(peer,QOverload<int>::of(&QComboBox::currentIndexChanged),this,[this](int i){
            s.peer=OtherPC(i);paintState();
        });
        connect(picker,QOverload<int>::of(&QComboBox::currentIndexChanged),this,[this](int i){
            if(i<0||s.running())return;
            const S key=picker->currentData().toString();
            if(!s.configuring||(s.stage>0&&!key.isEmpty()&&s.differentModel(str(inventory().value(key).vidpid)))){
                if(!beginDevice(key,true)){QSignalBlocker b(picker);picker->setCurrentIndex(picker->findData(s.selected));return;}
                paintState();return;
            }
            s.selected=key;s.chosen=s.manuallyChosen=true;trace->lesson=1;
            confirm->setChecked(false);showNote({});paintState();
        });
        watchPage=new longwatch::WatchPage(s.watch,inventory,active,rescan,simple,
            [this](bool running){if(simple)quickMode->setEnabled(!running);});
        sections->addWidget(watchPage);
        showMode(s.watch.open);
    }
    void sync() {
        if(s.watch.open||s.watch.running)watchPage->sync();
        const auto list=inventory();
        const S owner=active(),candidate=nextUsbDevice(list,owner,s.selected);
        const bool changed=!owner.isEmpty()&&owner!=s.previousActive;
        const bool gone=!s.selected.isEmpty()&&!list.value(s.selected).usb;
        s.previousActive=owner;
        if(s.running()){
            // A transient loss must be counted for the original device.
            pendingDevice=gone&&!candidate.isEmpty()&&candidate!=s.selected?candidate:S();
        }else if(!s.chosen){
            s.selected=candidate;s.chosen=true;
        }else if(!candidate.isEmpty()&&candidate!=s.selected){
            bool comparing=s.configuring&&s.stage>0;
            if(comparing&&!s.differentModel(str(list.value(candidate).vidpid))){
                if(gone&&!s.presentAtStart.contains(candidate)){s.selected=candidate;QSignalBlocker guard(confirm);confirm->setChecked(false);}
            }else if((gone&&!s.presentAtStart.contains(candidate)) || (changed&&!gone&&!s.selected.isEmpty()) ||
                    (s.runs.empty()&&!s.manuallyChosen&&!confirm->isChecked())){
                beginDevice(candidate,false);
            }
        }
        QSignalBlocker block(picker);
        picker->clear();
        picker->addItem(L("Device missing","الجهاز مش ظاهر"),S());
        int index=0;
        for(auto i=list.cbegin();i!=list.cend();++i) {
            const auto &d=i.value();
            if(!d.usb)continue;
            picker->addItem(usbPickerCaption(d,++index,simple),i.key());
        }
        int selected=picker->findData(s.selected);
        if (selected<0) {
            selected=picker->count();
            picker->addItem(s.configuring?L("Disconnected · select a device","مفصول · اختار جهاز"):s.displayName,s.selected);
        }
        picker->setCurrentIndex(selected);
        paintState();
    }
};
