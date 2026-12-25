#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#define main penlab_product_main
#include "../main.cpp"
#undef main

int main(int argc,char **argv){
    QApplication app(argc,argv);app.setStyle("Fusion");demo=true;
    QTemporaryDir temp;assert(temp.isValid());storeDir=temp.path();
    using namespace longwatch;
    const std::wstring a=L"USB\\VID_256C&PID_2009\\A",b=L"USB\\VID_256C&PID_2009\\B";
    const S x="monitor-private-1",y="monitor-private-2";
    const usbcheck::Snapshot both{true,{a,b}},other{true,{b}};
    const Screens two{true,{{x,"DISPLAY2 · Kamvas 16"},{y,"DISPLAY1 · Kamvas 16"}}};
    const Screens one{true,{{y,"DISPLAY1 · Kamvas 16"}}};
    UsbCheckState owner;
    auto &s=owner.watch;
    s.readUsb=[=]{return both;};s.readScreens=[=]{return two;};
    Device d;d.name=L"Huion Kamvas 16 (Gen 3)";d.usb=true;d.vidpid=L"256C:2009";d.key=a;
    auto d2=d;d2.key=b;
    S active=str(a);
    QMap<S,Device> devices{{str(a),d},{str(b),d2}};
    auto make=[&]{
        auto p=new UsbCheckPage(owner,[&]{return devices;},[&]{return active;},[]{});
        p->setLayoutDirection(ar?Qt::RightToLeft:Qt::LeftToRight);
        p->setAttribute(Qt::WA_StyledBackground);
        p->setStyleSheet(theme()+"QWidget#usbCheckPage{background-color:"+bg()+";}");
        p->resize(700,540);p->show();app.processEvents();return p;
    };
    std::unique_ptr<UsbCheckPage> p(make());
    auto snap=[&](S file){
        for(int i=0;i<4;++i)app.processEvents();
        auto dir=qEnvironmentVariable("LAB_SHOTS");
        if(!dir.isEmpty())assert(p->grab().save(dir+"/"+file+".png"));
        assert(p->findChild<QScrollArea*>("longWatch")->horizontalScrollBar()->maximum()==0);
    };
    auto button=[&](S name){return p->findChild<QPushButton*>(name);};
    auto picker=[&](S name){return p->findChild<QComboBox*>(name);};
    assert(!s.open && !s.running);
    for(auto b:p->findChildren<QPushButton*>("scope"))if(b->accessibleName()=="Long watch")b->click();
    assert(s.open && s.usbKey==str(a) && s.screenKey.isEmpty());
    assert(picker("watchMinutes")->count()==7 && picker("watchMinutes")->itemData(6).toInt()==480 && picker("watchMinutes")->currentData().toInt()==15);
    picker("watchMinutes")->setCurrentIndex(0);
    picker("watchScreen")->setCurrentIndex(picker("watchScreen")->findData(x));
    assert(s.screenKey==x && s.minutes==5);
    snap("watch-setup");
    for(int i=0;i<5;++i){
        picker("watchSymptom")->setCurrentIndex(i);
        auto practice=p->findChild<QLabel*>("watchPractice");
        assert(practice&&practice->isVisible()&&practice->text().contains("Try a symptom"));
        button("watchMark")->click();
        assert(practice->text().contains(picker("watchSymptom")->currentText()));
        assert(s.events.isEmpty()&&!s.started()&&!s.flags&&s.journal.isEmpty());
    }
    snap("watch-practice");
    button("watchStart")->click();s.timer.stop();
    assert(s.running && !owner.running() && !picker("watchUsb")->isEnabled() && !s.writeFailed);
    s.sample(1000,both,two);
    s.sample(2000,other,two);
    s.sample(3000,both,one);
    s.sample(4000,both,two);
    assert(s.data.drops==1 && s.data.returns==1 && s.video.drops==1 && s.video.returns==1);
    active=str(b);devices.remove(str(a));p->sync();
    assert(picker("watchUsb")->currentData().toString()==str(a));
    picker("watchSymptom")->setCurrentIndex(1);
    button("watchMark")->click();
    assert(s.flags==1 && s.events.back().event==longwatch::Event::Frozen);
    snap("watch-running");
    ar=dark=true;p.reset(make());p->resize(600,465);
    assert(s.running && s.open && picker("watchScreen")->currentData().toString()==x);
    snap("watch-running-ar");
    for(int i=5000;i<=300000;i+=1000)s.sample(i,both,two);
    p->sync();
    assert(!s.running && s.status()=="review" && s.reads==301);
    auto report=json(s.journal).object();
    assert(report["status"]=="review"&&report["events"].toArray().size()==7);
    assert(report["events"].toArray()[5].toObject()["source"]=="operator");
    auto encoded=QJsonDocument(report).toJson();
    assert(!encoded.contains("VID_")&&!encoded.contains("monitor-private"));
    snap("watch-finished-ar");
    button("watchStart")->click();
    assert(!s.running&&!s.started());
    s.usbKey.clear();s.screenKey=x;s.minutes=5;
    assert(s.start("","","Screen"));s.timer.stop();
    s.sample(1000,{},{});s.sample(7000,{},two);s.sample(300000,{},two);
    assert(!s.video.drops && s.video.errors==1 && s.status()=="incomplete");
    assert(!s.report().contains("usb"));
    s.clear();s.usbKey=str(a);
    assert(s.start("256C:2009","Tablet",""));s.timer.stop();
    for(int i=1000;i<=300000;i+=1000)s.sample(i,both,{});
    assert(!s.report().contains("display")&&s.status()=="no_change_observed");
    s.clear();s.usbKey=str(a);s.readUsb=[=]{return other;};
    assert(!s.start("256C:2009","Tablet",""));
    s.usbKey.clear();s.screenKey=x;s.readScreens=[=]{return one;};
    assert(!s.start("","","Screen"));
    s.clear();s.usbKey=str(a);s.readUsb=[=]{return both;};
    assert(s.start("256C:2009","Tablet",""));
    QElapsedTimer timeout;timeout.start();
    while(s.reads<2&&timeout.elapsed()<4500){
        app.processEvents();QThread::msleep(10);
    }
    assert(s.reads>=2);
    s.stop();assert(s.status()=="incomplete"&&!s.timer.isActive());
    State duration;duration.minutes=480;duration.screenKey=x;
    auto monitors=two;monitors.resolution[x]=QSize(1920,1080);
    duration.readScreens=[&]{return monitors;};
    assert(duration.start("","","screen"));duration.timer.stop();duration.journal.clear();
    assert(duration.duration()==28800000);
    for(int t=1000;t<=duration.duration();t+=1000){
        if(t==2000)monitors.resolution[x]=QSize(1280,720);
        duration.sample(t,{},monitors);
    }
    assert(!duration.running&&duration.status()=="review"&&duration.reads==28801);
    auto sizes=duration.report()["resolutionChanges"].toArray();assert(sizes.size()==1);
    assert(sizes[0].toObject()["oldWidth"]==1920&&sizes[0].toObject()["height"]==720);
    qInfo()<<"PASS 8-hour simulated display watch and resolution change";
    qInfo()<<"PASS long USB/display observation, explicit selection, manual symptoms, missing data, spooled logs and bilingual page";
}
