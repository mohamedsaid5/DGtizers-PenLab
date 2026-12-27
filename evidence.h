#pragma once
// Per-device observations. Never infer a hit between two packets or turn a
// nominal level count into a measured pressure value.
namespace inspection {
enum Exercise {Activation,Release,Spike,Ramp,Hover,Ghost,Edge,Slow,Fast,Bounce,Freeze,Rubber,Exercises};
inline int target(int i){
    static const int tasks[]={Pressure,Pressure,Pressure,Curve,Tilt,Rate,Coverage,Horizontal,Rate,Controls,Rate,PenKeys};
    return i>=0&&i<Exercises?tasks[i]:Pressure;
}
inline S name(int i){
    switch(i){
    case Activation:return L("First contact","بداية الضغط");
    case Release:return L("Pressure after lift","بقاء الضغط بعد الرفع");
    case Spike:return L("Pressure spikes","قفزات الضغط");
    case Ramp:return L("Pressure ramp","تدرّج الضغط");
    case Hover:return L("Hover drift","ثبات التحويم");
    case Ghost:return L("Unintended input","الإدخال غير المقصود");
    case Edge:return L("Edge response","استجابة الحواف");
    case Slow:return L("Slow line","خط بطيء");
    case Fast:return L("Fast strokes","خطوط سريعة");
    case Bounce:return L("Button bounce","تكرار ضغطة الزر");
    case Freeze:return L("Pen pauses","توقف القلم");
    case Rubber:return L("Eraser pressure","ضغط الاستيكة");
    default:return {};
    }
}
inline S lesson(int i){
    switch(i){
    case Activation:return L("Touch very lightly, then lift. Repeat three times.","المس السطح بأخف ضغط وارفع القلم. كرر ٣ مرات.");
    case Release:return L("Press and lift, then hover until a reading arrives. Repeat three times.","اضغط وارفع السن وخلّيه قريب لحد ما تظهر قراءة. كرّر ٣ مرات.");
    case Spike:return L("Draw evenly with steady pressure for 100 samples.","ارسم بخط متصل وبضغط ثابت لحد ١٠٠ عينة.");
    case Ramp:return L("Increase pressure gradually in one stroke, passing through 8 bands.","زوّد الضغط تدريجيًا في خط واحد وعدّي على ٨ مستويات.");
    case Hover:return L("Hold the tip still above one point. Keep it off the surface for 50 samples.","ثبّت السن فوق نقطة واحدة من غير لمس لحد ٥٠ عينة.");
    case Ghost:return L("Hover without touching for 5 seconds. Contact will be flagged.","حرّك القلم فوق السطح من غير لمسه ٥ ثوانٍ. أي تلامس هيتسجل.");
    case Edge:return L("Trace the perimeter, reaching all four physical edges.","امشِ على محيط التابلت لحد ما تلمس الحواف الأربعة.");
    case Slow:return L("Trace a horizontal line across the board in 3 seconds or more.","ارسم خط أفقي من طرف للتاني في ٣ ثواني على الأقل.");
    case Fast:return L("Draw three long, quick strokes. Lift between strokes.","ارسم ٣ خطوط سريعة وطويلة. ارفع السن بعد كل خط.");
    case Bounce:return L("Press and release the same mapped key five times slowly.","اضغط وسيب نفس الزر المعروف ٥ مرات ببطء.");
    case Freeze:return L("Keep moving continuously for five seconds to measure gaps.","حرّك القلم باستمرار لمدة ٥ ثواني لرصد الفجوات.");
    case Rubber:return L("Use the physical tail. Vary pressure, then lift.","اقلب القلم واستخدم الاستيكة الخلفية. غيّر الضغط وارفعها.");
    default:return {};
    }
}
struct Measure {
    int count=0,first=-1,peak=-1,lo=INT_MAX;
    qint64 total=0;
    void add(int x){if(count==0)first=x;++count;peak=qMax(peak,x);lo=qMin(lo,x);total+=x;}
    int avg()const{return count?int(total/count):-1;}
    Obj json()const{return {{"count",count},{"minimum",count?lo:-1},{"average",avg()},{"first",first},{"peak",peak}};}
};
struct Cell {
    int hits=0,pauses=0,incidents=0,maxMs=0,motion=0,stroke=-1,pressSamples=0;
    double force=0;
};
struct Map {
    static constexpr int columns=16,rows=12;
    QVector<Cell> cells=QVector<Cell>(columns*rows);
    int seq=0,last=-1,covered=0,repeated=0;
    unsigned time=0;
    double x=0,y=0;
    void stop(){last=-1;}
    void feed(double u,double v,uint t,double force,int gap){
        if(!(u>=0&&u<=1&&v>=0&&v<=1)){stop();return;}
        int index=qMin(rows-1,int(v*rows))*columns+qMin(columns-1,int(u*columns));
        Cell &c=cells[index];
        if(last<0)++seq;
        else{
            unsigned dt=t-time;
            if(dt>INT_MAX)return;
            if(dt>unsigned(gap)){
                ++c.pauses;c.maxMs=qMax(c.maxMs,int(dt));
                if(c.stroke!=seq){c.stroke=seq;if(++c.incidents==2)++repeated;}
            }
            if(dt>0 && dt<40 && last==index)c.motion=qMax(c.motion,qRound(10000*std::hypot(x-u,y-v)));
        }
        if(!c.hits++)++covered;
        if(force>=0){c.force+=force;++c.pressSamples;}
        last=index;time=t;x=u;y=v;
    }
    Arr json()const{
        Arr a;
        for(int i=0;i<cells.size();++i){
            auto &c=cells[i];if(!c.hits)continue;
            a<<Arr{i,c.hits,c.pauses,c.incidents,c.maxMs,c.pressSamples?qRound(1000*c.force/c.pressSamples):-1,c.motion};
        }
        return a;
    }
};
struct Trial {
    int id=-1,value=0,goal=1,alerts=0,highest=0,lowest=INT_MAX,key=0,mask=0;
    QElapsedTimer sinceMotion;
    bool waiting=false,modeOnly=false,missingCoords=false;
    bool checkSilence(int ms){
        if(id!=Freeze||complete()||!down||waiting||!value||ms<1200)return false;
        ++alerts;waiting=true;highest=qMax(highest,ms);return true;
    }
    S feedback()const{
        if(complete())return alerts?L("Check the observations and repeat.","راجع الملاحظات وكرّر التجربة."):L("Reading recorded. Review the result.","اتسجّلت القراءة. راجع النتيجة.");
        switch(id){
        case Activation:case Release:return hasOrigin?L("Lift the tip and keep it nearby.","ارفع السن وخلّيه قريب من السطح."):L("Touch the surface lightly.","المس السطح برفق.");
        case Spike:return L("Keep your pressure steady.","حافظ على ضغط ثابت من غير رفع القلم.");
        case Ramp:return L("Increase pressure in one stroke.","كمّل بنفس الخط وزوّد الضغط تدريجيًا.");
        case Hover:return L("Keep the pen still and off the surface.","ثبّت القلم فوق السطح من غير لمس.");
        case Ghost:return L("Any unexpected contact is recorded.","أي لمسة غير مقصودة هتتسجّل.");
        case Edge:
            if(missingCoords)return L("No tablet coordinates. Check the pen source.","إحداثيات السطح مش متاحة. راجع مصدر القلم.");
            return !(mask&1)?L("Reach the left edge.","وصّل السن للحافة الشمال."):!(mask&2)?L("Reach the right edge.","وصّل السن للحافة اليمين."):!(mask&4)?L("Reach the top edge.","وصّل السن للحافة العلوية."):L("Reach the bottom edge.","وصّل السن للحافة السفلية.");
        case Slow:return L("Follow the horizontal guide slowly.","اتبع الخط الأفقي ببطء.");
        case Fast:return hasOrigin?L("Lift before starting the next line.","ارفع القلم قبل ما تبدأ الخط التالي."):L("Draw one long stroke quickly.","ارسم خط طويل بسرعة.");
        case Bounce:return key?L("Use only key K","كرّر على نفس الزر K")+n(key):L("Press a recognized physical key.","اضغط على زر معروف المكان في الجهاز.");
        case Freeze:return waiting?L("Samples paused. Were you still moving?","العينات توقفت. كنت لسه بتحرك القلم؟"):L("Keep moving without lifting.","استمر في الحركة من غير ما ترفع القلم.");
        case Rubber:
            if(modeOnly)return L("Only erase mode arrived. Try a direct pen source.","وصل وضع المسح بس. جرّب القراءة المباشرة.");
            return L("Use the rear eraser if available.","استخدم الاستيكة الخلفية لو موجودة.");
        default:return {};
        }
    }
    bool down=false,started=false,hasOrigin=false;
    uint at=0,prev=0;
    double x=0,y=0,prior=-1,before=-1;
    int pct()const{return qBound(0,100*value/goal,100);}
    bool complete()const{return value>=goal;}
    void begin(int kind){
        *this=Trial{};id=kind;
        static const int goals[]={3,3,100,8,50,5000,4,1,3,5,5000,20};
        if(kind>=0&&kind<Exercises)goal=goals[kind];
    }
    void interrupt(){
        down=started=hasOrigin=waiting=false;sinceMotion.invalidate();prior=before=-1;
        if(!complete()&&(id==Hover||id==Ghost||id==Freeze||id==Ramp||id==Spike)){mask=0;value=0;}
    }
    void sample(const Event &e,double u,double v,double ratio,int gap,int spike){
        if(id<0||complete()||id==Bounce)return;
        if(id!=Rubber&&(e.eraser||e.eraseModeOnly)){interrupt();return;}
        if(id!=Rubber&&!(u>=0&&v>=0&&u<=1&&v<=1)){interrupt();return;}
        if(!started){at=e.time;started=true;}
        uint dt=e.time-prev,ms=e.time-at;
        if(ms>INT_MAX)return;
        bool onset=e.contact&&!down;
        if(onset&&id!=Ghost){x=u;y=v;at=e.time;ms=0;before=prior=-1;}
        switch(id){
        case Activation:
            if(e.contact&&ratio>0&&!hasOrigin){hasOrigin=true;lowest=qMin(lowest,e.value);highest=qMax(highest,e.value);}
            if(!e.contact&&hasOrigin){++value;hasOrigin=false;}
            break;
        case Release:
            if(e.contact&&ratio>0)hasOrigin=true;
            if(!e.contact&&hasOrigin&&ratio>=0){
                if(!ratio){++value;hasOrigin=false;}
                else if(ms>0&&e.time-prev<=1000){
                    if(down)at=e.time;
                    else if(ms>=150){++alerts;++value;hasOrigin=false;}
                }
            }
            break;
        case Spike:
            if(!e.contact||ratio<0){value=0;break;}
            if(down&&dt<=40&&before>=0&&std::abs(prior-before)>spike/100.&&std::abs(ratio-before)<.12)++alerts;
            before=prior;prior=ratio;++value;break;
        case Ramp:
            if(!e.contact){mask=0;value=0;break;}
            if(ratio>=0){
                if(prior>=0&&ratio<prior-.12)++alerts;
                prior=ratio;
                mask|=1<<qMin(9,int(ratio*10));value=int(qPopulationCount(uint(mask)));
            }break;
        case Hover:
            if(e.contact){interrupt();return;}
            if(!hasOrigin){x=u;y=v;hasOrigin=true;}
            highest=qMax(highest,qRound(10000*std::hypot(x-u,y-v)));++value;break;
        case Ghost:
            if(onset)++alerts;
            if(ms>0&&dt>500){at=e.time;value=0;}else value=qMin(5000,int(ms));break;
        case Edge:
            if(e.contact)missingCoords=!(e.x>=0&&e.x<=1&&e.y>=0&&e.y<=1);
            if(e.contact&&e.x>=0&&e.x<=1&&e.y>=0&&e.y<=1){
                if(e.x<=.025)mask|=1;if(e.x>=.975)mask|=2;
                if(e.y<=.025)mask|=4;if(e.y>=.975)mask|=8;
                value=int(qPopulationCount(uint(mask)));
            }break;
        case Slow:
        case Fast:
            if(down&&e.contact){
                if(dt>unsigned(gap))++alerts;
                if(id==Slow&&ms>=3000&&std::abs(u-x)>.66&&std::abs(v-y)<.10)++value;
                if(id==Fast&&!hasOrigin&&ms>0&&ms<=750&&std::hypot(x-u,y-v)>.36){++value;hasOrigin=true;}
            }
            if(!e.contact)hasOrigin=false;
            break;
        case Freeze:
            if(!e.contact){value=0;waiting=false;sinceMotion.invalidate();break;}
            if(down&&dt>unsigned(gap)&&dt<=INT_MAX){if(!waiting)++alerts;highest=qMax(highest,int(dt));}
            if(down&&dt<=unsigned(gap)&&std::hypot(x-u,y-v)>.00001)value=qMin(goal,value+int(dt));
            sinceMotion.start();waiting=false;
            x=u;y=v;break;
        case Rubber:
            modeOnly=e.eraseModeOnly||e.side||e.side2||e.side3;
            if(e.contact&&e.eraser&&!e.eraseModeOnly&&!e.side&&!e.side2&&!e.side3&&ratio>=0){
                ++value;highest=qMax(highest,e.value);lowest=qMin(lowest,e.value);
            }break;
        default:break;
        }
        prev=e.time;down=e.contact;
    }
    Obj json()const{return {{"test",id},{"value",value},{"goal",goal},{"alerts",alerts},{"highest",highest},{"lowest",lowest==INT_MAX?-1:lowest}};}
};
struct Evidence {
    Map surface,window;
    Measure nib,rubber,ab[2];
    int gap=65,spike=35,bounce=30,invalid=0,changes=0;
    int repeatedKeys=0,duplicateDown=0,dangling=0;
    QHash<int,uint> released;
    QHash<int,int> clicks;
    QMap<int,Obj> runs;
    Trial trial;
    Arr signalLog;
    bool capture=false;
    QString source;
    int low=0,high=-1;
    void stop(){surface.stop();window.stop();trial.interrupt();released.clear();}
    void clearButtons(){released.clear();clicks.clear();repeatedKeys=duplicateDown=dangling=0;signalLog={};runs.remove(Bounce);}
    void input(const Event &e,double u,double v,bool tablet,int task,const Continuity &continuity){
        const bool ok=e.value>=0&&sensor::packet::plausible(e.value,e.minimum,e.maximum);
        double p=ok?sensor::packet::ratio(e.value,e.minimum,e.maximum):-1;
        if(e.value>=0&&!ok)++invalid;
        if(ok){
            S type=e.signalName==L"WinTab"?"WinTab":e.raw?"HID":"Windows Ink";
            if(high>=0&&(low!=e.minimum||high!=e.maximum||source!=type)){
                ++changes;nib={};rubber={};ab[0]={};ab[1]={};surface=Map{};window=Map{};
                if(trial.id>=0&&trial.id!=Bounce)trial.begin(trial.id);
            }
            source=type;low=e.minimum;high=e.maximum;
        }
        // A pen switch report may have pressure but no coordinates. Neither
        // the eraser count nor the pressure statistics require a position.
        if(task!=PenKeys&&!(u>=0&&u<=1&&v>=0&&v<=1)){stop();return;}
        if(e.contact&&ok){
            if(e.eraser&&!e.eraseModeOnly&&!e.side&&!e.side2&&!e.side3)rubber.add(e.value);
            else if(!e.eraser){
                nib.add(e.value);
                if(task==Dropouts&&!continuity.done())ab[continuity.currentPen()].add(e.value);
            }
        }
        if(e.contact&&!e.eraser&&(task==Coverage||task==Dropouts||task==Draw)){
            if(tablet){window.stop();surface.feed(u,v,e.time,p,gap);}
            else if(e.x>=0&&e.x<=1&&e.y>=0&&e.y<=1){window.feed(u,v,e.time,p,gap);surface.feed(e.x,e.y,e.time,p,gap);}
            else{surface.stop();window.feed(u,v,e.time,p,gap);}
        }else {surface.stop();window.stop();}
        if(trial.id>=0&&target(trial.id)==task){
            if(tablet&&trial.id==Edge){
                Event hit=e;hit.x=u;hit.y=v;trial.sample(hit,u,v,p,gap,spike);
            }else trial.sample(e,u,v,p,gap,spike);
        }
    }
    void signal(const Event &e,bool placed,bool wasDown,bool sdk){
        if(capture&&(e.key||e.dial||!e.signalName.empty())){
            if(signalLog.size()>=256)signalLog.removeFirst();
            signalLog.append(Obj{{"t",double(e.time)},{"key",e.key},{"dial",e.dial},{"delta",e.delta},{"down",e.pressed},
                {"mapped",placed},{"via",sdk?"SDK":"HID"},{"endpoint",str(e.reportId)},{"length",e.reportLength},{"tag",str(e.reportTag)}});
        }
        if(!placed||e.key<=0)return;
        if(e.pressed){
            if(wasDown){++duplicateDown;return;}
            if(released.contains(e.key)&&e.time-released[e.key]<unsigned(bounce)){
                ++repeatedKeys;
                if(trial.id==Bounce&&!trial.complete()&&trial.key==e.key)++trial.alerts;
            }
            if(trial.id==Bounce&&!trial.key)trial.key=e.key;
        }else if(wasDown){
            released[e.key]=e.time;++clicks[e.key];
            if(trial.id==Bounce&&!trial.complete()&&trial.key==e.key)++trial.value;
        }else ++dangling;
    }
    void finish(){
        if(trial.id>=0){
            if(!trial.started&&!trial.key&&!trial.value&&!trial.alerts){trial.begin(-1);return;}
            auto o=trial.json();o["source"]=source;o["range"]=high;runs[trial.id]=o;trial.begin(-1);
        }
    }
    Obj json()const{
        Obj tests;
        for(auto it=runs.begin();it!=runs.end();++it)tests[n(it.key())]=it.value();
        if(trial.id>=0)tests[n(trial.id)]=trial.json();
        return {{"tablet",surface.json()},{"canvas",window.json()},{"source",source},{"sourceChanges",changes},
            {"nib",nib.json()},{"tail",rubber.json()},{"penA",ab[0].json()},{"penB",ab[1].json()},
            {"invalid",invalid},{"bounce",repeatedKeys},{"duplicates",duplicateDown},{"orphanRelease",dangling},
            {"gapThreshold",gap},{"exercises",tests}};
    }
};
}
