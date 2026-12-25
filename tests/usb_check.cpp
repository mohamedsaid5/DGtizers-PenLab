#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#define main penlab_product_main
#include "../main.cpp"
#undef main
#include "../usb_check.h"

int main(int argc, char **argv) {
    QApplication app(argc,argv);
    demo=true;
    using namespace usbcheck;
    const std::wstring a=L"USB\\VID_256C&PID_2008\\A", b=L"USB\\VID_256C&PID_2008\\B";
    auto key=str(a);
    Snapshot both{true,{a,b}}, other{true,{b}}, none{true,{}};
    auto sample=both;
    Device d;
    d.usb=true; d.name=L"Huion Inspiroy Frego M"; d.key=a;d.vidpid=L"256C:2008";
    auto second=d;second.key=b;
    QMap<S,Device> list{{key,d},{str(b),second}};
    S active=key;
    UsbCheckState state;
    state.read=[&]{return sample;};
    auto makePage=[&]{
        auto p=new UsbCheckPage(state,[&]{return list;},[&]{return active;},[]{});
        p->setLayoutDirection(ar?Qt::RightToLeft:Qt::LeftToRight);
        p->setAttribute(Qt::WA_StyledBackground);
        p->setStyleSheet(theme()+"QWidget#usbCheckPage{background-color:"+bg()+";}");
        p->resize(602,460);p->show();app.processEvents();
        return p;
    };
    std::unique_ptr<UsbCheckPage> p(makePage());
    auto snap=[&](S name) {
        for(int i=0;i<4;++i)app.processEvents();
        auto path=qEnvironmentVariable("LAB_SHOTS");
        if(!path.isEmpty())assert(p->grab().save(path+"/"+name+".png"));
        assert(p->findChild<QScrollArea*>()->horizontalScrollBar()->maximum()==0);
    };
    auto picker=[&]{return p->findChild<QComboBox*>("usbDevice");};
    auto confirm=[&]{return p->findChild<QCheckBox*>("usbConfirm");};
    auto action=[&]{return p->findChild<QPushButton*>("primary");};
    auto finish=[&](const Snapshot &s){
        state.timer.stop();
        for(int ms=state.last().elapsed+250;ms<=30000;ms+=250)state.sampleAt(ms,s);
        p->sync(); app.processEvents();
    };
    assert(picker()->count()==3 && picker()->currentData().toString()==key);
    assert(!confirm()->isVisible() && action()->isEnabled());
    snap("usb-cable");
    auto next=p->findChild<QPushButton*>("usbNextStep"),back=p->findChild<QPushButton*>("usbPrevStep");
    auto lesson=p->findChild<QLabel*>("usbLesson");
    assert(next&&back&&lesson&&!back->isEnabled());
    next->click();assert(back->isEnabled()&&lesson->text().contains("Refresh"));
    next->click();assert(!next->isEnabled()&&lesson->text().contains("30 s")&&state.runs.empty());
    back->click();back->click();assert(!back->isEnabled());
    action()->click();
    state.timer.stop();
    assert(state.running() && !picker()->isEnabled());
    for(int ms=250;ms<=16000;ms+=250)
        state.sampleAt(ms,(ms>=2250&&ms<=4000)||(ms>=9000&&ms<=13250)?other:both);
    active=str(b); list.remove(key);p->sync();
    assert(state.running() && picker()->currentData().toString()==key);
    snap("usb-monitor");
    ar=true;dark=true;
    p.reset(makePage());
    assert(state.running() && !picker()->isEnabled());
    finish(both);
    assert(state.belongsTo(key) && !state.belongsTo(str(b)));
    assert(state.canCompare() && state.last().drops==2 && state.last().returns==2);
    snap("usb-ar-interrupted");
    action()->click();
    assert(state.configuring && state.stage==1);
    assert(confirm()->isVisible()&&!action()->isEnabled());
    list.insert(key,d);p->sync();
    confirm()->click();assert(action()->isEnabled());action()->click();
    assert(state.running());
    finish(other);
    assert(state.canCompare() && state.last().drops==1 && !state.last().returns);
    action()->click();
    assert(state.stage==2 && !action()->isEnabled());
    picker()->setCurrentIndex(0);
    sample=none;list.clear();p->sync();
    assert(!action()->isEnabled());
    confirm()->click();action()->click();
    finish(none);
    assert(state.last().result==Result::absent && !state.belongsTo(key));
    auto peer=p->findChild<QComboBox*>("usbOtherPC");
    assert(peer->isVisible());peer->setCurrentIndex(2);
    assert(advice(state.runs,state.peer)==Advice::inspect);
    auto report=state.report();
    assert(report["trials"].toArray().size()==3);
    assert(report["trials"].toArray()[0].toObject()["events"].toArray().size()==4);
    assert(!QJsonDocument(report).toJson().contains("VID_256C"));
    assert(UsbCheckState::summary(report).contains(UsbCheckState::stageName(2)));
    snap("usb-ar-review");
    state.reset();p.reset(makePage());
    assert(picker()->count()==1 && !action()->isEnabled());
    confirm()->click();action()->click();
    assert(state.running());
    state.timer.stop();
    state.sampleAt(250,other);
    finish(none);
    assert(state.last().result==Result::unassigned&&!state.canCompare());
    state.reset();p.reset(makePage());
    confirm()->click();action()->click();action()->click();
    assert(state.last().result==Result::incomplete&&!state.timer.isActive());
    qDebug()<<"PASS USB guided cable/port checks, manual no-detection, target lock, evidence and bilingual view";
}
