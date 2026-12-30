#define PENLAB_PREVIEW_FIXTURES
#include "visual_audit.cpp"
int main(int argc,char **argv){
    QApplication app(argc,argv);app.setStyle("Fusion");demo=true;assets=QDir::currentPath()+"/assets";
    for(bool rtl:{true,false}){
        QTemporaryDir dir;assert(dir.isValid());storeDir=dir.path();
        { QSettings options(path("preferences.ini"),QSettings::IniFormat);
          options.setValue("ar",rtl);options.setValue("dark",rtl);options.setValue("experience",0);
          options.setValue("fold",false); }
        Lab lab;lab.rescan.stop();lab.resize(1366,810);lab.show();flush();
        auto folder=qEnvironmentVariable("LAB_SHOTS");
        auto shot=[&](QWidget *w,S name){
            flush();
            if(!folder.isEmpty())assert(w->grab().save(folder+"/gallery-"+name+(rtl?"-ar":"-en")+".png"));
        };
        assert(lab.nav[2]->isVisible()&&lab.simpleMode);
        auto original=lab.now().model;
        bool opened=false;
        QTimer::singleShot(70,[&]{
            auto w=qobject_cast<QDialog*>(QApplication::activeModalWidget());assert(w);
            assert(w->findChild<QListWidget*>()->count()==370);opened=true;w->reject();
        });
        lab.nav[2]->click();assert(opened&&lab.now().model==original);
        lab.useAdvanced->click();lab.go(2);flush();lab.search->setText("G960S+");flush();
        assert(lab.gallery->currentItem()->data(Qt::UserRole).toInt()==0);
        auto button=[&](QWidget *w,S text)->QPushButton*{
            for(auto b:w->findChildren<QPushButton*>())if(b->text()==text)return b;
            qFatal("button missing");
        };
        QTimer::singleShot(100,[&]{
            auto w=qobject_cast<QDialog*>(QApplication::activeModalWidget());assert(w);
            auto selector=w->findChild<QComboBox*>();assert(selector->count()==2);
            auto v=static_cast<photos::View*>(w->findChild<QGraphicsView*>());
            assert(v->sceneRect().width()==1024);shot(w,"device");
            selector->setCurrentIndex(1);flush();assert(selector->currentText().contains("PH2"));
            assert(qMax(v->sceneRect().width(),v->sceneRect().height())>=1000);
            v->zoom(2);assert(v->magnification()==2);v->zoom(0);shot(w,"pen");
            auto q=w->findChild<QLineEdit*>();q->setText("unmatched12345");flush();
            assert(!v->isVisible()&&!selector->isVisible());
            q->setText(rtl?"PD١٦٢٠":"PD1620");flush();assert(v->sceneRect().width()==1442);
            button(w,L("Pens","الأقلام"))->click();flush();assert(w->findChild<QListWidget*>()->count()==105);
            q->setText("Pro Pen Slim");flush();
            assert(!selector->isVisible());button(w,L("Next photo","صورة تانية"))->click();flush();
            w->resize(790,510);flush();assert(w->width()<=790&&w->height()<=510);
            shot(w,"angle");w->reject();
        });
        button(&lab,L("Device & pen photos","صور الأجهزة والأقلام"))->click();
        assert(lab.now().model==original&&!lab.now().running);
        photos::Browser ambiguous(&lab,lab.cat.get(230));
        assert(ambiguous.findChild<QComboBox*>()->count()==1);
        photos::Browser firstPen(&lab,lab.cat.get(0),true);
        assert(firstPen.findChild<QComboBox*>()->currentText().contains("PH2"));
        photos::Browser custom(&lab,Model(),true);
        assert(custom.findChild<QListWidget*>()->count()==105);
    }
    qInfo()<<"Gallery, model links, pen details, alternate views, zoom and session isolation passed.";
}
