#pragma once
#include "core.h"

// The animated example is intentionally independent of the input stream.
// Every checkmark below reads actual session evidence. The animation cannot pass a step.
struct LessonLine { S text; bool recorded; };
using Lesson = QVector<LessonLine>;
static Lesson instructionsFor(const Session &a, const Model &m) {
    const int t=a.task;
    if(!Session::applicable(t,m)){
        if(t==Controls && m.map.contains("companion"))
            return {{L("Select the separate ACK05 in the device list.","اختار ريموت ACK05 المنفصل من قائمة الأجهزة."),false}};
        if(t==Controls)
            return {{L("No keys or dials on this model. Test the pen instead.","الموديل ده من غير أزرار أو بكرات على جسم الجهاز. اختبر أزرار القلم."),false}};
        return {{L("This check does not apply to this model. Choose another test.","الاختبار مش متاح للموديل ده. اختار اختبار تاني."),false}};
    }
    switch(t){
    case Dropouts: {
        const auto &d=a.continuity;
        int first=d.comparing?12:0;
        if(d.done())return {{d.assessment(),!d.flagged()}};
        return {{L("Start at the dot. Follow each arrow.","ابدأ من النقطة وامشِ مع السهم.") ,d.lines>first||d.crossing},
                {L("Lift after each row. Trace all six.","ارفع السن بين الصفوف الستة."),d.lines>=first+6},
                {L("Repeat in reverse. Orange shows possible gaps.","ارجع بالعكس. البرتقالي فجوات محتملة."),d.done()}};
    }
    case Pressure:
        return {{L("Touch lightly, below 35%.","المس بخفة بأقل من ٣٥٪."),a.light},
                {L("Keep drawing. Increase smoothly to 60%.","كمّل الخط وزوّد تدريجيًا لحد ٦٠٪."),a.rose},
                {L("Lift until pressure reaches zero.","ارفع السن لحد ما الضغط يرجع للصفر."),a.zero}};
    case Tilt:
        return {{L("Hold the nib just above the pad.","قرّب السن من السطح من غير لمس."),a.hover},
                {L("Lean the pen left by 10° or more.","ميّل القلم شمال ١٠ درجات أو أكتر."),a.tiltLeft},
                {L("Now lean right by 10° or more.","ميّله يمين ١٠ درجات أو أكتر."),a.tiltRight}};
    case PenKeys: {
        Lesson steps{{L("Tap the nib once, then hover.","المس بالسن مرة وارفعه مسافة صغيرة."),a.tipSeen}};
        if(!m.knownPen()){
            steps.append({L("Choose the pen layout above. Count only the side buttons.",
                            "اختار نوع القلم فوق. عُدّ الأزرار الجانبية بس."),false});
            return steps;
        }
        if(m.penTarget(1))steps.append({L("Press and release the first switch.","اضغط أول زر جانبي وسيبه."),a.side});
        if(m.penTarget(2))steps.append({L("Press the second switch alone.","اضغط الزر التاني لوحده."),a.side2});
        if(m.thirdSwitch())steps.append({L("Press the third switch alone.","اضغط الزر التالت لوحده."),a.side3});
        if(m.hasTail())steps.append({L("Flip the pen and tap the rear eraser.","اقلب القلم والمس بالاستيكة الخلفية."),a.eraser});
        if(a.penMismatch(m))steps.append({L("Extra signal. Check the layout, then retry.",
                                          "إشارة زيادة. راجع نوع القلم وأعد الاختبار."),false});
        return steps;
    }
    case Jitter:
        return {{L("Rest the nib on the crosshair.","حط السن على علامة المنتصف."),a.jitterN>0},
                {L("Stay still for 50 samples. Movement restarts the count.","ثبّت السن ٥٠ عينة. الحركة بتعيد العد."),a.jitterN>=50}};
    case Draw:
        return {{L("Start near the left edge.","ابدأ قريب من الطرف الشمال."),a.drawSamples>0},
                {L("Draw a wide loop in one stroke. Cover one canvas width in total.","ارسم دايرة متصلة بطول يساوي عرض اللوحة على الأقل."),a.drawComplete}};
    case Coverage:
        return {{L("Start at a corner. F11 expands the grid.","ابدأ من ركن. F11 بيكبّر الشبكة."),a.coverageSource>=0},
                {L("Sweep each row, alternating direction.","مرّ على كل صف واعكس الاتجاه في اللي بعده."),a.gridHits().size()==a.gridSize()},
                {L("Trace all four borders. Esc returns.","مرّ على الحواف الأربعة. اضغط Esc للرجوع."),a.edges.size()==4}};
    case Horizontal:case Diagonal:{
        int k=t==Diagonal;
        return {{t==Diagonal?L("Start in the top left corner.","ابدأ من الركن العلوي الشمال."):L("Start at the left end of the line.","ابدأ من الطرف الشمال للخط."),a.lineHits[k]>0},
                {L("Trace all ten segments slowly in one stroke, with 20 samples or more.","اتبع العشر أجزاء ببطء بخط متصل لحد ما تسجل ٢٠ عينة."),a.lineDone(k)}};
    }
    case Rate:
        return {{L("Draw continuous loops.","ارسم دواير متصلة."),a.rateIntervals>0},
                {L("Reach 100 intervals, then check gaps over 45 ms.","كمّل ١٠٠ فترة وراجع أي تأخير فوق ٤٥ مللي ثانية."),a.rateIntervals>=100}};
    case Photo:
        return {{L("Compare the casing and model code.","طابق شكل الجهاز وكود الموديل."),a.photoReviewed},
                {L("Confirm below or correct the model.","أكّد التطابق تحت أو غيّر الموديل."),a.photoReviewed}};
    case Controls:{
        Lesson steps;
        if(m.penTap())return {
            {L("Use the pen on the top strip.","المس الشريط العلوي بالقلم."),!a.tapped.isEmpty()},
            {L("Tap each zone and lift the tip.","المس كل منطقة وارفع السن."),a.tapped.size()==m.keys},
            {L("Check the shortcuts in the DigiDraw driver.","راجع تنفيذ الاختصارات في تعريف DigiDraw."),false}};
        if(m.keys>0)steps.append({L("Press each tablet key once and release it.","اضغط كل زر على الجهاز مرة وسيبه."),a.verifiedLayout==m.id&&a.up.size()>=m.keys&&a.down.isEmpty()});
        if(m.dials>0){
            bool ok=true;for(int k=1;k<=m.dials;++k)ok&=a.dir.value(k)==3;
            steps.append({L("Turn each dial both ways.","لف كل بكرة في الاتجاهين."),ok});
        }
        if(a.ambig && str(a.identity.name).contains("BOSTO",Qt::CaseInsensitive))
            steps.append({L("Check the suffix on the label before testing keys.","طابق الحروف على ملصق الجهاز قبل اختبار الأزرار."),false});
        if(steps.isEmpty())steps.append({L("Try each key and dial separately.","جرّب كل زر وبكرة لوحدهم."),!a.lastSignal.isEmpty()});
        if(!a.lastSignalMapped&&a.unplaced)
            steps.append({L("A signal arrived. Its physical location is unknown.","وصلت إشارة. مكان الزر لسه غير مؤكد."),false});
        else if(!a.complete(t,m)){
            if(a.ambig||!m.position())
                steps.append({L("Watch for signals. Check the driver panel if none arrive.","جرّب زر واحد. لو مفيش إشارة راجع لوحة التعريف."),!a.lastSignal.isEmpty()});
            else steps.append({L("Check each flash against the tablet.","طابق مكان الإضاءة مع الزر الفعلي."),false});
        }
        return steps;
    }
    case Parallax:
        return {{L("Use full screen on the pen display.","افتح ملء الشاشة على شاشة الرسم."),a.parallax>0},
                {L("Tap each of five centers. Lift between targets.","المس مراكز الأهداف الخمسة وارفع السن بينهم."),a.parallax==5}};
    case Touch:
        return {{L("Move the pen away. Touch one circle.","ابعد القلم والمس دايرة بإصبعك."),a.maxTouches>0},
                {L("Keep it down and add a second finger.","خليك لامس السطح وحط إصبع تاني."),a.maxTouches>=2}};
    case Palm:
        return {{L("Rest your palm and draw a line.","اسند كفك وارسم خط."),a.palmDrawn},
                {L("Check for stray marks and choose below.","راجع أي علامات زيادة واختار النتيجة تحت."),a.palmReviewed}};
    case Stress:
        return {{L("Keep the nib moving in loops.","حرّك السن في دواير باستمرار."),a.stress>0},
                {L("Reach 60 seconds of movement. Pauses do not count.","كمّل ٦٠ ثانية حركة. التوقف مش بيتحسب."),a.stress>=60000}};
    case Curve:
        return {{L("Vary pressure for 10 different readings.","غيّر الضغط عشان تسجّل ١٠ قراءات مختلفة."),a.curveValues.size()>=10},
                {L("Span at least 20% of the range.","خلّي الفرق ٢٠٪ من المدى على الأقل."),a.curveHigh-a.curveLow>=.2-1e-9}};
    default: return {};
    }
}

class MotionGuide final : public QWidget {
    QTimer tick;
    int step=0, task=Pressure, phase=0;
public:
    MotionGuide() {
        setFixedHeight(78);setSizePolicy(QSizePolicy::Ignored,QSizePolicy::Fixed);
        tick.setInterval(55);
        connect(&tick,&QTimer::timeout,this,[this]{phase=(phase+1)%64;update();});
        setAccessibleName(L("Example movement only","مثال توضيحي للحركة فقط"));
    }
    void follow(int t,int k){
        if(t!=task||k!=step){phase=0; task=t;step=k;update();}
    }
    void showEvent(QShowEvent *) override {tick.start();}
    void hideEvent(QHideEvent *) override {tick.stop();}
    void paintEvent(QPaintEvent*) override {
        QPainter p(this);p.setRenderHint(QPainter::Antialiasing);
        p.setPen(Qt::NoPen);p.setBrush(QColor(bg()));p.drawRoundedRect(rect(),10,10);
        p.translate(width()/2.,height()/2.);
        double scale=qMin(width()/190.,height()/78.);p.scale(scale,scale);
        QColor fg(ink()), hi(teal()), grey(muted()), dim(edge()),paper(card());
        constexpr double pi=3.141592653589793;
        const double t=phase/63.,f=.5-.5*std::cos(t*2*pi),u=qMin(1.,t*1.16);
        auto pen=[&](QColor c,double w=1.6){p.setPen(QPen(c,w,Qt::SolidLine,Qt::RoundCap,Qt::RoundJoin));p.setBrush(Qt::NoBrush);};
        auto ring=[&](QPointF v,double r,QColor c){pen(c,1.8);p.drawEllipse(v,r,r);};
        auto dot=[&](QPointF v,double r,QColor c){p.setPen(Qt::NoPen);p.setBrush(c);p.drawEllipse(v,r,r);};
        auto stylus=[&](QPointF pt,double ang){
            p.save();p.translate(pt);p.rotate(ang);pen(fg,1.5);p.setBrush(paper);
            QPainterPath z;z.moveTo(0,0);z.lineTo(7,-3);z.lineTo(35,-3);
            z.cubicTo(40,-3,40,3,35,3);z.lineTo(7,3);z.closeSubpath();p.drawPath(z);
            pen(hi,2);p.drawLine(12,0,19,0);p.restore();
        };
        if(task==PenKeys){
            pen(fg);p.setBrush(paper);
            QPainterPath body;body.moveTo(-75,1);body.lineTo(-60,-6);body.lineTo(61,-6);
            body.cubicTo(72,-6,72,8,61,8);body.lineTo(-60,8);body.closeSubpath();p.drawPath(body);
            pen(grey);p.drawLine(-59,-6,-59,8);
            int buttons=qBound(0,property("buttons").toInt(),3);
            if(property("tail").toBool()){pen(step==4?hi:grey,2);p.drawLine(59,-5,59,7);}
            for(int j=1;j<=buttons;++j){
                pen(j==step?hi:grey,3.5);p.drawLine(-48+(j-1)*20,0,-36+(j-1)*20,0);
            }
            if(step<0 || (step>buttons && !(step==4&&property("tail").toBool())))return;
            QPointF at(step==0?-74:step==4?63:-42+(step-1)*20,1);
            ring(at,9+f*5,hi);
            pen(hi,2);p.translate(at.x(),-22+f*4);p.drawLine(0,-7,0,6);p.drawLine(-4,2,0,6);p.drawLine(4,2,0,6);
            return;
        }
        if(task==Controls && property("penTap").toBool()){
            pen(grey);p.setBrush(paper);p.drawRoundedRect(QRectF(-68,-14,136,45),5,5);
            for(int i=0;i<10;++i)dot(QPointF(-54+i*12,-6),2.4,dim);
            double x=-54+12*int(t*9.9);
            ring({x,-6},5+f*2,hi);stylus({x,-6.-5*f},-45);
            return;
        }
        if(task==Controls||task==Photo){
            pen(grey);p.setBrush(paper);p.drawRoundedRect(QRectF(-66,-28,132,56),6,6);
            pen(dim);p.drawRoundedRect(QRectF(-40,-22,99,44),3,3);
            for(int j=0;j<3;++j){QPointF at(-53,1+9*j);dot(at,3,grey);if(int(t*6)==j)ring(at,5,hi);}
            ring({-53,-14},8,hi);double ang=6.2*f;pen(hi,2.2);
            p.drawLine(QPointF(-53,-14),QPointF(-53+6*std::cos(ang),-14+6*std::sin(ang)));
            if(task==Photo){pen(hi,2.5);p.drawLine(-9,0,-1,8);p.drawLine(-1,8,16,-9);}
            return;
        }
        if(task==Tilt ||task==Jitter){
            pen(grey);p.drawLine(-61,19,61,19);ring({0,19},6,hi);
            stylus({0,task==Tilt?11-f*4:19.},task==Jitter?-60:-90+(step==1?-1:step==2?1:0)*f*37);
            return;
        }
        if(task==Touch||task==Parallax){
            const int count=task==Touch?2:5;
            for(int j=0;j<count;++j){
                auto center=count==2?QPointF(j?28:-28,0):QPointF((Session::target(j).x()-.5)*150,(Session::target(j).y()-.5)*66);
                ring(center,8,grey);
                if(count==2?(j==0||f>.3):j==qMin(4,int(t*5)))dot(center,3+3*f,hi);
            }
            return;
        }
        QPainterPath path;
        if(task==Coverage) {
            for(int y=0;y<4;y++)for(int x=0;x<8;x++){
                int index=8*y+(y%2?7-x:x);pen(dim,1);if(index<32*t)p.setBrush(QColor(wash()));
                p.drawRoundedRect(QRectF(-68+x*17,-28+y*14,16,13),2,2);
            }
            path.moveTo(-60,-22);path.lineTo(60,-22);path.lineTo(60,-8);path.lineTo(-60,-8);
            path.lineTo(-60,6);path.lineTo(60,6);path.lineTo(60,20);path.lineTo(-60,20);
        }else if(task==Dropouts){
            pen(dim,1);
            for(int i=0;i<6;i++)p.drawLine(-67,-22+i*9,67,-22+i*9);
            double from=step==2?65:-65;
            path.moveTo(from,-4);path.lineTo(-from,-4);
        }else if(task==Horizontal||task==Diagonal){
            path.moveTo(-68,task==Diagonal?-23:4);path.lineTo(68,task==Diagonal?23:4);
        }else if(task==Draw||task==Rate||task==Stress){
            path.moveTo(-64,8);path.cubicTo(-64,-33,58,-29,58,5);path.cubicTo(58,37,-53,31,-64,8);
        }else{
            path.moveTo(-72,13);path.cubicTo(-14,13,-44,-27,4,2);path.cubicTo(37,23,41,-7,63,-4);
            if(task==Palm){pen(grey);p.setBrush(paper);p.drawRoundedRect(QRectF(16,11,36,19),9,9);}
        }
        p.setPen(QPen(grey,1.2,Qt::DashLine));p.drawPath(path);
        QPointF pos=path.pointAtPercent(0);
        for(int i=1;i<=int(u*80);i++){
            auto q=path.pointAtPercent(i/80.);
            pen(hi,task==Pressure||task==Curve?1+i/15.:2.6);p.drawLine(pos,q);pos=q;
        }
        dot(pos,3.5,hi);
        if(task!=Coverage)stylus(pos-QPointF(0,t>.88?12.:0.),pos.x()>50?-126:-50);
    }
};
