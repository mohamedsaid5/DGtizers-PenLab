#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#define main penlab_product_main
#include "../main.cpp"
#undef main

// Replay only public widgets and simulated presence data. Captures show the real Qt pages.
int main(int argc,char **argv){
    QApplication app(argc,argv);app.setStyle("Fusion");demo=true;
    QTemporaryDir temp;assert(temp.isValid());storeDir=temp.path();
    for(bool arabic:{false,true}){
        ar=dark=arabic;
        UsbCheckState owner;auto &watch=owner.watch;
        Device d;d.name=L"XPPen Star G960S Plus";d.usb=d.candidate=d.pen=true;
        d.vidpid=L"28BD:0918";d.key=L"tablet-a";
        auto key=str(d.key);
        usbcheck::Snapshot present{true,{d.key}},missing{true,{}};
        owner.read=watch.readUsb=[=]{return present;};
        watch.readScreens=[](){return longwatch::Screens{true,{{"screen1","DISPLAY 1"}}};};
        QMap<S,Device> devices{{key,d}};
        auto make=[&](bool simple){
            auto p=new UsbCheckPage(owner,[&]{return devices;},[&]{return key;},[]{},simple);
            p->setLayoutDirection(ar?Qt::RightToLeft:Qt::LeftToRight);
            p->setAttribute(Qt::WA_StyledBackground);
            p->setStyleSheet(theme()+"QWidget#usbCheckPage{background-color:"+bg()+";}");
            p->resize(980,575);p->show();app.processEvents();return p;
        };
        std::unique_ptr<UsbCheckPage> p(make(true));
        auto button=[&](S name){auto b=p->findChild<QPushButton*>(name);assert(b);return b;};
        auto labels=[&](S name){auto l=p->findChild<QLabel*>(name);assert(l);return l;};
        auto box=[&](S name){auto b=p->findChild<QComboBox*>(name);assert(b);return b;};
        auto snap=[&](S file){
            p->sync();
            for(int i=0;i<4;++i)app.processEvents();
            auto dir=qEnvironmentVariable("LAB_SHOTS");
            if(!dir.isEmpty())assert(p->grab().save(dir+"/v160-"+(arabic?"ar":"en")+"-usb-"+file+".png"));
            for(auto sc:p->findChildren<QScrollArea*>())if(sc->isVisible())assert(sc->horizontalScrollBar()->maximum()==0);
        };
        auto check=[&](int from,int to,bool interrupt=true){
            for(int i=from;i<=to;i+=250){
                if(interrupt&&i==10250){owner.runs.back().edge(10100,false);owner.runs.back().edge(10155,true);}
                for(int k=0;k<25;k++)owner.runs.back().stream.receive(i-250+k*10,i-250+k*10,true);
                owner.sampleAt(i,present);
            }
        };
        snap("quick-ready");
        assert(owner.selected==key&&button("primary")->isEnabled());
        assert(!labels("quickPhase0")->isVisible()&&!button("usbNextStep")->isVisible());
        button("primary")->click();owner.timer.stop();
        check(250,3500);snap("quick-draw");
        assert(labels("quickClock")->text()=="00:27");
        check(3750,12000);snap("quick-live");
        assert(owner.running()&&labels("quickClock")->text()=="00:18"&&owner.last().drops==1);
        assert(p->findChild<QWidget*>("cableMotion")->isVisible());
        button("quickGuide")->click();assert(owner.running()&&!p->findChild<QWidget*>("cableMotion")->isVisible());
        button("quickGuide")->click();check(12250,17500);snap("quick-computer");
        check(17750,26000);snap("quick-still");
        check(26250,30000);snap("quick-result");
        assert(owner.canCompare()&&!owner.running());
        assert(!button("quickGuide")->isVisible()&&labels("usbPenFlow")->text().contains("00:10"));
        button("primary")->click();snap("quick-compare");
        assert(owner.stage==1&&!button("primary")->isEnabled());
        p->pickMode(true);snap("watch-ready");
        assert(watch.usbKey==key&&box("watchMinutes")->currentData().toInt()==5&&watch.minutes==15);
        assert(!box("watchMinutes")->isVisible()&&!button("watchMark")->isVisible());
        button("watchOptions")->click();snap("watch-options");assert(box("watchMinutes")->isVisible());
        button("watchOptions")->click();button("watchStart")->click();watch.timer.stop();
        assert(watch.running&&watch.minutes==5);p->pickMode(false);assert(watch.open);
        for(int ms=1000;ms<=87000;ms+=1000)watch.sample(ms,present,{});
        snap("watch-live");assert(button("watchMark")->isVisible()&&!box("watchSymptom")->isVisible());
        button("watchMark")->click();assert(watch.events.back().event==longwatch::Event::Problem&&watch.flags==1);
        assert(watch.report()["events"].toArray()[1].toObject()["source"]=="operator");
        snap("watch-marked");
        p.reset(make(false));assert(watch.running&&watch.minutes==5&&watch.awaitingRecovery());
        p.reset(make(true));assert(watch.awaitingRecovery());
        for(int ms=88000;ms<=93000;ms+=1000)watch.sample(ms,present,{});
        button("watchMark")->click();
        assert(!watch.awaitingRecovery()&&watch.events.back().event==longwatch::Event::Back);
        for(int ms=94000;ms<=300000;ms+=1000)watch.sample(ms,ms==150000?missing:present,{});
        snap("watch-result");
        assert(watch.status()=="review"&&watch.data.drops==1&&watch.data.returns==1&&!button("watchGuide")->isVisible());
        button("watchStart")->click();assert(!watch.started()&&watch.minutes==15);
        p->resize(605,450);button("watchOptions")->click();
        snap("watch-compact");
        assert(!button("watchStart")->visibleRegion().isEmpty());
        p->pickMode(false);snap("quick-compact");
        assert(!button("primary")->visibleRegion().isEmpty());
        p->resize(980,575);p->findChild<QCheckBox*>("usbConfirm")->click();
        button("primary")->click();owner.timer.stop();assert(owner.running());
        check(250,30000,false);snap("quick-stable");
        assert(owner.last().stream.enough()&&!owner.canCompare());
        assert(usbcheck::advice(owner.runs,owner.peer)==usbcheck::Advice::cable);
        owner.reset();devices.clear();p->sync();
        assert(!button("primary")->isEnabled());
        snap("quick-missing");
    }
    qInfo()<<"PASS simple USB check, comparison, five-minute watch, one-click observations, mode changes and RTL";
}
