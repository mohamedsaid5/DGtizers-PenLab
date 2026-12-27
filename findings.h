#pragma once
namespace inspection {
inline S confidence(int level){return level==3?L("Repeated","اتكرّر في الفحص"):level==2?L("Observed","رصد مباشر"):L("Check needed","يحتاج تحقق");}
struct Finding{
    int level,task;
    S title,reason,next;
    Obj json()const{return {{"level",level},{"task",task},{"title",title},{"reason",reason},{"next",next}};}
};
inline QVector<Finding> analyze(const Session &a,const Model &m,bool usb){
    QVector<Finding> out;
    const auto &d=a.continuity;const auto &p=a.probe;
    auto add=[&](int level,int task,S title,S reason,S next){out.push_back({level,task,title,reason,next});};
    if(usb)add(2,-1,L("USB session needs review","اتصال USB محتاج مراجعة"),
        L("A check did not finish with stable readings. This does not isolate the socket.","فحص الاتصال ما انتهـاش بقراءة مستقرة. ده لوحده ما يحددش إن العطل في السوكت."),
        L("Repeat with a known-good cable, then change only the port.","جرّب كابل سليم وبعده غيّر المنفذ بس."));
    if(a.identity.driverProblem||(!a.identity.ink&&!a.identity.direct&&a.identity.usb&&!m.remote()&&!a.samples))
        add(1,-2,L("Pen input unavailable","مدخل القلم غير متاح"),L("USB is listed without a usable pen input.","الجهاز ظاهر في USB ولسه مفيش مدخل قلم متاح."),
            L("Check the driver for the exact model.","راجع تعريف الموديل من صفحة حالة الأجهزة."));
    if(d.done()&&d.flagged()){
        auto shared=d.repeated(0)&d.repeated(1);
        if(d.comparing&&!shared.isEmpty())add(3,Coverage,L("Check the same area on the tablet","راجع المنطقة نفسها على التابلت"),
            shared.size()==1?L("One cell showed interruptions with both pens in both directions.","نفس الخانة ظهر فيها تقطيع بالقلمين في الاتجاهين."):n(shared.size())+L(" cells showed interruptions with both pens in both directions."," خانات ظهر فيها تقطيع بالقلمين في الاتجاهين."),
            L("Check mapping. Trace these cells again on another computer.","راجع تعيين الشاشة وكرّر التغطية على كمبيوتر تاني."));
        else if(d.comparing&&!d.repeated(0).isEmpty()&&d.pass[2].suspect.empty()&&d.pass[3].suspect.empty())
            add(3,Dropouts,L("Inspect pen A and its nib","راجع القلم الأول والسن"),d.assessment(),
                L("Swap only the nib and repeat with the same cable.","غيّر السن بس وكرّر بنفس الكابل."));
        else if(!d.repeated(0).isEmpty())add(3,Dropouts,L("Repeated interruption","تقطيع متكرر في نفس المنطقة"),
            n(d.repeated(0).size())+L(" cells flagged in two directions. Lifts can cause this too."," خانات اتكررت في الاتجاهين. رفع السن ممكن يسبب نفس النتيجة."),
            L("Compare with a known-good pen on the same paths.","جرّب قلم تاني سليم على نفس المسارات."));
        else add(2,Dropouts,L("Interrupted paths","مسارات متقطعة"),d.assessment(),L("Retest slowly without lifting.","أعد المسار ببطء من غير رفع السن."));
    }
    const Map &map=p.surface.covered?p.surface:p.window;
    int repeat=map.repeated;
    if(repeat)add(3,Dropouts,L("Repeated timing gaps","فجوات زمنية متكررة"),n(repeat)+L(" cells with pauses on separate strokes."," خانات حصل فيها توقف في خطوط منفصلة."),
        L("Check the same area with the two-pass test.","افحص المنطقة باختبار التقطيع في الاتجاهين."));
    if(p.changes||p.invalid)add(2,Pressure,L("Pressure samples need review","قراءات الضغط محتاجة مراجعة"),
        L("Range or source changes  ","تغيّر المصدر أو المدى  ")+n(p.changes)+L("   •   Invalid samples  ","   •   عينات غير صالحة  ")+n(p.invalid),
        L("Retest on one input source. Values from different scales stay separate.","أعد الفحص بمصدر واحد. كل مقياس بيتحسب بشكل مستقل."));
    if(!a.source.isEmpty()&&(!a.rawPressure||(m.rated&&qint64(a.max)-a.low+1!=m.rated)))
        add(2,Pressure,L("Check the pressure scale","راجع مقياس الضغط"),
            a.source+"    "+n(a.low)+" – "+n(a.max)+L("    •    Model levels  ","    •    مستويات الموديل  ")+m.levels(),
            L("Try Direct HID. A system scale does not measure tablet resolution.","جرّب HID مباشر. مقياس النظام ما يثبتش دقة حساس الجهاز."));
    if(a.unplaced||a.penMismatch(m))add(2,a.unplaced?Controls:PenKeys,L("Unconfirmed button identity","موضع زر غير مؤكّد"),
        a.unplaced?n(a.unplaced)+L(" changes without a verified position."," تغيّر في الإشارة من غير تحديد موضع موثوق."):
        L("Pen switches differ from the selected layout.","إشارات القلم مختلفة عن تجهيزات الموديل."),
        L("Check the exact revision and driver mappings.","راجع إصدار الجهاز وتعيين الأزرار في التعريف."));
    if(p.repeatedKeys)add(2,Controls,L("Possible repeated presses","احتمال تكرار ضغطة"),
        n(p.repeatedKeys)+L(" rapid release and press pairs."," ضغطة بعد تحرير سريع."),L("Press the same key slowly five times.","اضغط نفس الزر خمس مرات ببطء."));
    auto runs=p.runs;if(p.trial.id>=0)runs[p.trial.id]=p.trial.json();
    for(auto run:runs){
        const auto i=run["test"].toInt(-1);int alerts=run["alerts"].toInt();
        if(alerts&&i!=Bounce)add(2,target(i),name(i),n(alerts)+L(" observations require a repeat."," ملاحظات محتاجة إعادة."),lesson(i));
    }
    if(!a.source.isEmpty()&&!m.remote()&&!a.physicalCoverage())add(1,Coverage,L("Surface coverage incomplete","تغطية السطح غير مكتملة"),
        L("Physical cells tested   ","خانات اتفحصت من سطح التابلت   ")+QChar(0x2066)+n(a.physicalHits())+" / "+n(a.gridSize())+QChar(0x2069),
        L("Trace the untouched cells including the corners.","مرّر السن على الخانات الفاضية والزوايا."));
    if(out.isEmpty())add(1,m.remote()?Controls:Pressure,a.samples||a.hardwareTransitions?L("No specific alert yet","مفيش تنبيه محدد لحد دلوقتي"):L("Start gathering readings","ابدأ تجميع القراءات"),
        L("Only recorded measurements are reviewed.","التشخيص بيعتمد على القياسات المسجلة بس."),L("Complete the relevant tests before deciding.","كمّل الاختبارات المطلوبة قبل الحكم على الجهاز."));
    return out;
}
inline QColor tileColor(int level){
    switch(level){
    case 1:return QColor(dark?"#258872":"#4cb9a1");
    case 2:return QColor(dark?"#e3a25b":"#e8aa51");
    case 3:return QColor(dark?"#ee6b74":"#db5965");
    default:return QColor(dark?"#2b2d36":"#e9eaf0");
    }
}
struct Grid {
    struct Entry{int hits=0,gaps=0,runs=0,delay=0,force=-1,motion=0;};
    int cols=16,rows=12,mode=0;
    QVector<Entry> cells;
    explicit Grid(Arr a={},int style=0):mode(style),cells(192){
        for(auto value:a){
            auto v=value.toArray();if(v.size()!=7)continue;int i=v[0].toInt(-1);if(i<0||i>=192)continue;
            cells[i]={v[1].toInt(),v[2].toInt(),v[3].toInt(),v[4].toInt(),v[5].toInt(-1),v[6].toInt()};
        }
    }
    void passes(const Continuity &d,int pen){
        cols=12;rows=6;cells.fill({},72);mode=0;
        for(int k=0;k<2;++k){
            auto &p=d.pass[pen*2+k];
            for(auto i:p.visited)if(i>=0&&i<72)++cells[i].hits;
            for(auto i:p.suspect)if(i>=0&&i<72){++cells[i].runs;++cells[i].gaps;}
        }
    }
    int level(const Entry &c)const{return c.runs>=2?3:c.gaps?2:c.hits?1:0;}
    QColor color(const Entry&c)const{
        if(!mode)return tileColor(level(c));
        if(!c.hits||(mode==1&&c.force<0))return tileColor(0);
        double t=qBound(0.,mode==1?c.force/1000.:mode==2?c.motion/500.:c.hits/35.,1.);
        return QColor::fromHslF(.675,.56,dark?.27+t*.45:.91-t*.49);
    }
    void paint(QPainter &p,QRectF r,int selected=-1)const{
        p.setRenderHint(QPainter::Antialiasing);
        double w=r.width()/cols,h=r.height()/rows;
        for(int i=0;i<cells.size();++i){
            QRectF tile(r.x()+i%cols*w,r.y()+i/cols*h,w,h);
            p.setPen(i==selected?QPen(QColor(ink()),2):QPen(Qt::NoPen));p.setBrush(color(cells[i]));
            double pad=qMin(2.,qMin(w,h)*.18);
            p.drawRoundedRect(tile.adjusted(pad,pad,-pad,-pad),qMin(5.,w*.14),qMin(5.,h*.14));
            if(!mode&&cells[i].gaps&&w>18&&h>17){
                p.setPen(QColor("#241a23"));p.drawText(tile,Qt::AlignCenter,cells[i].runs>1?"!":"·");
            }
        }
    }
};
class MapWidget final:public QWidget{
public:
    Grid grid;int selected=-1;
    std::function<void(int)> change;
    MapWidget(){setMinimumSize(220,160);setMouseTracking(true);setCursor(Qt::PointingHandCursor);setFocusPolicy(Qt::StrongFocus);}
    void select(int i){if(i>=0&&i<grid.cells.size()){selected=i;update();if(change)change(i);}}
    void mouseMoveEvent(QMouseEvent*e)override{select((e->y()*grid.rows/height())*grid.cols+e->x()*grid.cols/width());}
    void mousePressEvent(QMouseEvent*e)override{mouseMoveEvent(e);}
    void keyPressEvent(QKeyEvent *e)override{
        int d=e->key()==Qt::Key_Left?-1:e->key()==Qt::Key_Right?1:e->key()==Qt::Key_Down?grid.cols:e->key()==Qt::Key_Up?-grid.cols:0;
        if(d)select(qBound(0,selected+d,grid.cells.size()-1));else QWidget::keyPressEvent(e);
    }
    void paintEvent(QPaintEvent*)override{QPainter p(this);grid.paint(p,rect(),selected);}
};
}
