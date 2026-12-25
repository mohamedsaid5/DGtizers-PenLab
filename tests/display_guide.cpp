#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#define main penlab_product_main
#include "../main.cpp"
#undef main
int main(int argc,char **argv){
    QApplication app(argc,argv);app.setStyle("Fusion");demo=true;
    QTemporaryDir dir;assert(dir.isValid());storeDir=dir.path();assets=QDir::currentPath()+"/assets";
    Lab l;l.rescan.stop();l.resize(820,568);l.show();
    auto flush=[](){for(int i=0;i<3;++i)qApp->processEvents();};
    auto snap=[&](QWidget *o,S name){
        flush();auto path=qEnvironmentVariable("LAB_SHOTS");
        if(!path.isEmpty())assert(o->grab().save(path+"/"+name+".png"));
    };
    auto press=[&](QWidget *w,int k){
        QKeyEvent e(QEvent::KeyPress,k,Qt::NoModifier);app.sendEvent(w,&e);flush();
    };
    for(bool rtl:{false,true}){
        l.pref.setValue("ar",rtl);l.pref.setValue("dark",rtl);l.rebuild();l.go(1);flush();
        auto review=l.stack->currentWidget()->findChild<QCheckBox*>("guidedReview");
        auto hint=l.stack->currentWidget()->findChild<QLabel*>("displayDirections");
        auto result=l.stack->currentWidget()->findChild<QLabel*>("displaySummary");
        assert(review&&review->isChecked()&&hint&&result);
        l.speed->setCurrentIndex(2);assert(!review->isEnabled());
        l.speed->setCurrentIndex(0);assert(review->isEnabled());
        for(int i=0;i<10;i++){
            l.pattern->setCurrentIndex(i);assert(hint->text().contains(patternLesson(i-1)));
        }
        l.pattern->setCurrentIndex(8);l.resize(820,568);
        const S suffix=rtl?"ar":"en";
        snap(&l,"display-page-"+suffix);
        assert(l.size()==QSize(820,568));
        auto name=L("Start full screen test","بدء الاختبار بملء الشاشة");
        for(auto b:l.stack->currentWidget()->findChildren<QPushButton*>())if(b->isVisible()&&b->accessibleName()==name)b->click();
        flush();GuidedPattern *g=nullptr;
        for(auto w:app.topLevelWidgets())if(w->isVisible()&&w->objectName()=="guidedPattern")g=dynamic_cast<GuidedPattern*>(w);
        assert(g&&g->mode==7);
        auto show=g->findChild<QPushButton*>("primary"), clear=g->findChild<QPushButton*>("accept");
        auto issue=g->findChild<QPushButton*>("dispute"), skip=g->findChild<QPushButton*>("skipPattern");
        assert(show&&clear&&skip&&issue);
        for(int i=0;i<9;i++){
            assert(!clear->isVisible()&&g->mode==(i+7)%9&&g->clean==qMax(0,i-2));
            if(!i)snap(g,"display-lesson-"+suffix);
            show->click();flush();
            assert(!show->isVisible()&&!issue->isVisible()&&g->cursor().shape()==Qt::BlankCursor);
            if(i==2)assert(g->grab().toImage().pixelColor(200,200)==QColor(Qt::white));
            press(g,Qt::Key_Space);assert(clear->isVisible());
            if(!i){
                snap(g,"display-vote-"+suffix);press(g,Qt::Key_Space);press(g,Qt::Key_Space);
                assert(clear->isVisible());issue->click();
            }else if(i==1)skip->click();else clear->click();
            flush();
        }
        assert(result->text().contains("8/9")&&result->text().contains(l.pattern->itemText(8)));
        snap(&l,"display-summary-"+suffix);
    }
    qInfo()<<"PASS guided display: unobstructed native pattern, per-pattern answers, skip, retry, nine steps, manual and timed options, Arabic and English";
}
