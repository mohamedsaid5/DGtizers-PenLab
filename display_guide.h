#pragma once

// A visual inspection requires an explicit observation. A timed preview or a
// visit to a pattern can never count as "clear". Keep every pixel visible
// during inspection, including the area normally occupied by the guide.
inline S patternLesson(int mode) {
    switch(mode){
    case 0:return L("On white, scan from corner to corner in rows. Look for tiny dark or colored points.",
                    "على الأبيض، حرّك عينك صف ورا صف من ركن للتاني. راقب أي نقطة غامقة أو ملوّنة.");
    case 1:return L("On black, look for bright dots or patches. Check the four edges for uneven glow.",
                    "على الأسود، دوّر على نقط أو بقع منوّرة. راجع الحواف الأربعة وشوف لو النور مش متساوي.");
    case 2:return L("Scan the red field for a dark dot or a point that stays a different color.",
                    "راجع اللون الأحمر من فوق لتحت. دور على نقطة غامقة أو ثابتة بلون تاني.");
    case 3:return L("Scan the green field in rows. Check for a spot that stays dark or changes color.",
                    "راجع الأخضر صف صف. ركّز على أي نقطة ضلمت أو لونها مختلف.");
    case 4:return L("Check the blue field, including the corners. Look for dark spots or a different color.",
                    "راجع الأزرق لحد الأركان. شوف لو فيه نقط غامقة أو بلون مختلف.");
    case 5:return L("On gray, compare the center with the edges. Look for tinted patches or shadows.",
                    "على الرمادي، قارن النص بالحواف. دور على ظل أو بقع فيها لون مختلف.");
    case 6:return L("Follow the gradient from black to white. Look for abrupt stripes or a color tint.",
                    "تابع التدرّج من الأسود للأبيض. راقب أي شرايط مفاجئة أو لون داخل على الرمادي.");
    case 7:return L("Follow each grid line to the edge. Check for bent or missing lines and cropped borders.",
                    "تابع خطوط الشبكة لحد الأطراف. راجع أي خط مقطوع أو معوّج وأي حافة مش ظاهرة.");
    case 8:return L("Compare neighboring squares and the four corners. Look for missing blocks or blurred edges.",
                    "قارن المربعات جنب بعض وعند الأركان. راقب أي مربع ناقص أو حواف مش واضحة.");
    default:return L("Inspect nine patterns one at a time. Start with white and scan the whole screen in rows.",
                     "راجع تسعة أنماط بالترتيب. ابدأ بالأبيض وامسح الشاشة كلها بعينك صف صف.");
    }
}

class GuidedPattern final: public Pattern {
    QFrame *panel=nullptr;
    QLabel *counter=nullptr,*lesson=nullptr,*cue=nullptr;
    QPushButton *inspect=nullptr,*clear=nullptr,*flag=nullptr,*skip=nullptr;
    QStringList names;
    int first=0,count=0;
    void setPanel(bool reviewed){
        setCursor(Qt::ArrowCursor);
        counter->setText(n(count+1)+L(" / 9"," من ٩")+"    ·    "+names.value(mode));
        lesson->setText(patternLesson(mode));
        cue->setText(reviewed?
            L("Record what you saw. Skip leaves this pattern unchecked.",
              "سجّل اللي شفته. لو ضغطت تخطّي هيفضل النمط من غير تقييم."):
            L("Show the whole image. Click anywhere when ready to record your observation.",
              "اعرض الصورة كاملة. لما تخلص المراجعة اضغط في أي مكان عشان تسجّل اللي شفته."));
        inspect->setText(reviewed?L("Look again","راجع تاني"):L("Show pattern","اعرض النمط"));
        for(auto b:{clear,flag,skip})b->setVisible(reviewed);
        panel->show();panel->raise();
        setFocus();
    }
    void view(){
        setCursor(Qt::BlankCursor);
        panel->hide();setFocus();update();
    }
    void answer(int value){
        if(!panel->isVisible() || !clear->isVisible())return;
        if(value==1) ++clean;
        if(value==2) issues<<names.value(mode);
        ++count;
        if(onObservation)onObservation(clean,issues,count);
        if(count==9){close();return;}
        mode=(first+count)%9;setPanel(false);update();
    }
public:
    int clean=0;
    QStringList issues;
    std::function<void(int,const QStringList&,int)> onObservation;
    explicit GuidedPattern(int initial,QStringList labels):names(std::move(labels)),first(qBound(0,initial,8)){
        mode=first;
        setObjectName("guidedPattern");
        setLayoutDirection(ar?Qt::RightToLeft:Qt::LeftToRight);
        setStyleSheet(theme());
        auto outer=col(this,8);
        panel=frame();panel->setMaximumWidth(580);
        outer->addWidget(panel,0,Qt::AlignCenter);
        auto content=col(panel,16);
        auto head=row(content);
        counter=label("",17,ink(),700);head->addWidget(counter,1);
        auto leave=btn(L("Exit · Esc","خروج · Esc"),[this]{close();});
        head->addWidget(leave);
        lesson=label("",15,ink(),600);lesson->setObjectName("patternLesson");
        cue=label("",13,muted());
        for(auto l:{lesson,cue}){l->setWordWrap(true);content->addWidget(l);}
        inspect=btn("",[this]{view();},"primary");
        inspect->setAccessibleName(L("Show pattern","اعرض النمط"));
        ui::adorn(inspect,ui::Play,"white",15);content->addWidget(inspect);
        auto answers=row(content);
        clear=btn(L("Looks clear","مفيش مشكلة"),[this]{answer(1);},"accept");
        flag=btn(L("Issue seen","لاحظت مشكلة"),[this]{answer(2);},"dispute");
        skip=btn(L("Skip","تخطّي"),[this]{answer(0);},"skipPattern");
        ui::adorn(clear,ui::Success,teal(),15);ui::adorn(flag,ui::Info,alert(),15);
        for(auto b:{clear,flag,skip})answers->addWidget(b,1);
        setPanel(false);
    }
    void keyPressEvent(QKeyEvent *e) override {
        if(e->isAutoRepeat())return;
        if(e->key()==Qt::Key_Escape || e->key()==Qt::Key_F11){close();return;}
        if(e->key()==Qt::Key_Space || e->key()==Qt::Key_Return){
            if(panel->isVisible())view();else setPanel(true);
        }
    }
    void mousePressEvent(QMouseEvent *e) override {
        if(e->button()==Qt::RightButton)close();
        else if(e->button()==Qt::LeftButton && !panel->isVisible())setPanel(true);
    }
};
