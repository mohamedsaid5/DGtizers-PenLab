#include <cassert>
#define main old_lab_entry
#include "../main.cpp"
#undef main

int main(int argc, char **argv) {
    QApplication app(argc,argv);
    demo=true;
    QTemporaryDir dir;
    assert(dir.isValid());
    storeDir=dir.path();
    assets=QDir::currentPath()+"/assets";
    Lab l;
    l.rescan.stop();
    l.resize(1210,720);
    l.show();
    qApp->processEvents();
    auto snap=[&](S filename) {
        for(int i=0;i<4;i++)qApp->processEvents();
        auto target=qEnvironmentVariable("REPORT_SHOTS");
        if(!target.isEmpty())assert(l.grab().save(target+"/"+filename+".png"));
    };
    Device d;
    d.key=L"usb-a";d.name=L"Star G960S Plus";d.vidpid=L"28BD:0918";
    d.serial=L"EXAMPLE-0424";d.pen=d.candidate=true;
    l.devices["usb-a"]=d;
    l.populate();
    l.selectDevice("usb-a");
    l.go(0);
    l.resultPage();
    assert(l.page==3 && !l.reviewSave->isEnabled());
    l.go(0); l.beginEnd();
    l.selectTask(Pressure);
    Event e;
    e.pen=e.raw=e.contact=true;e.maximum=8191;
    for(int i=0;i<100;i++){
        e.time+=5;e.value=80*i;
        l.now().record(e,.2+i*.006,.5-.3*std::sin(i*.08),true);
    }
    l.resultPage();
    assert(l.page==3 && l.reviewSave->isEnabled() && l.reviewStack->currentIndex()==1);
    auto source=l.reviewSnapshot;
    assert(source["steps"].toArray().size()==Count);
    assert(source["current"].toInt()==7920);
    assert(l.reviewSteps->count()>4 && l.reviewNext->isEnabled());
    int next=l.nextReviewStep;
    snap("review");
    l.reviewNext->click();
    assert(l.page==0 && l.now().task==next);
    l.resultPage();
    l.setReviewNote("<b>Check key 2</b>");
    assert(l.now().note=="<b>Check key 2</b>" && l.reviewSnapshot["result"].toString()=="FAIL");
    assert(l.reviewText->toPlainText().contains("<b>Check key 2</b>"));
    l.setReviewNote({});
    assert(l.now().note.isEmpty() && l.reviewSnapshot["result"].toString()!="FAIL");
    l.reviewSave->click();
    assert(l.reviewStack->currentIndex()==0 && l.past->count()==1);
    snap("history");
    l.historyStatus->setCurrentIndex(l.historyStatus->findData("FAIL"));
    assert(l.past->count()==0 && l.selectedReport().isEmpty());
    l.historyStatus->setCurrentIndex(0);
    assert(l.past->count()==1 && !l.selectedReport().isEmpty());
    l.resultPage();l.go(3);
    assert(l.reviewStack->currentIndex()==0);
    l.pref.setValue("dark",true);
    l.pref.setValue("ar",true);
    l.rebuild();
    l.resize(950,600);
    l.go(0);
    l.resultPage();
    snap("review-ar");
    l.go(3);
    snap("history-ar");
    l.resultPage();
    d.key=L"usb-b";
    l.devices["usb-b"]=d;
    l.populate();l.selectDevice("usb-b");
    assert(!l.sameReview() && !l.reviewSave->isEnabled());
    l.go(3);
    assert(l.records.size()==1);
    qDebug()<<"PASS inline reviews, step navigation, active-session protection, history filters, note and bilingual layouts";
    return 0;
}
