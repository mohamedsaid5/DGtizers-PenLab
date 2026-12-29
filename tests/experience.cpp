#define PENLAB_PREVIEW_FIXTURES
#include "visual_audit.cpp"
int main(int argc,char**argv){
    QApplication app(argc,argv);app.setStyle("Fusion");demo=true;
    assets=QDir::currentPath()+"/assets";
    for(int rtl:{1,0}){
        QTemporaryDir store;assert(store.isValid());storeDir=store.path();
        {QSettings pref(path("preferences.ini"),QSettings::IniFormat);
        pref.setValue("experience",0);pref.setValue("ar",rtl);pref.setValue("dark",bool(rtl));pref.setValue("fold",false);}
        Lab l;l.rescan.stop();l.resize(1366,810);l.show();l.activateWindow();flush();
        auto snap=[&](S name){
            flush();const auto folder=qEnvironmentVariable("LAB_SHOTS");
            if(!folder.isEmpty())assert(l.grab().save(folder+(rtl?"/ar-":"/en-")+name+".png"));
        };
        assert(l.simpleMode&&l.useSimple->isChecked()&&!l.rail->isVisible()&&l.nav[7]->isHidden());
        snap("start");
        l.devices["1"]=fixture(L"1",L"256C:2008",L"Kamvas 13 (Gen 3)",16383);l.populate();flush();
        assert(l.now().task==Pressure&&l.simpleStrip->isVisible()&&!l.now().running);
        snap("ready");
        l.start->click();flush();assert(l.now().running);
        auto &s=l.now();
        Event pen;pen.pen=pen.raw=pen.contact=true;pen.maximum=16383;pen.time=1;pen.value=3000;
        s.record(pen,.18,.45,true);l.refreshMetrics();snap("pressure");
        pen.time+=10;pen.value=10770;s.record(pen,.26,.45,true);
        pen.time+=10;pen.value=0;pen.contact=false;s.record(pen,.30,.45,true);l.refreshMetrics();
        l.next->click();assert(s.task==PenKeys);
        input(s,PenKeys);l.refreshMetrics();snap("pen");
        l.next->click();assert(s.task==Draw);
        input(s,Draw);l.refreshMetrics();snap("draw");
        l.next->click();assert(s.task==Coverage);
        input(s,Coverage);l.refreshMetrics();snap("coverage");
        l.next->click();assert(s.task==Controls);
        input(s,Controls);l.refreshMetrics();
        l.manualControl->setCurrentIndex(1);l.manualGood->click();snap("controls");
        l.next->click();flush();assert(l.simpleReview&&l.simpleSummary->isVisible()&&!s.running);
        snap("summary");
        l.saveBtn->click();assert(!s.dirty&&l.savedClock.isValid());
        auto obj=l.snapshot();int shown=0;
        for(auto r:obj["steps"].toArray())shown+=r.toObject()["shown"].toBool();
        assert(shown==5);
        l.summaryButtons[Draw]->click();assert(s.running&&s.task==Draw);
        l.resize(850,590);l.foldSidebar(true);snap("compact");assert(l.width()==850);
        l.resize(1366,810);l.foldSidebar(false);l.go(5);snap("plain-settings");
        auto org=l.preferencesBook->findChild<QLineEdit*>("pref_serviceBrand");assert(org);
        org->setText("unapplied");
        l.useAdvanced->click();flush();
        assert(l.simpleMode&&l.useSimple->isChecked()&&branding::company.isEmpty()&&org->text()=="unapplied");
        l.preferencesBook->findChild<QComboBox*>("pref_experience")->setCurrentIndex(0);
        org->setText(rtl?S("مركز القلم للصيانة"):S("Pen Service Center"));l.applySettings->click();flush();
        assert(l.companyCaption->isVisible());snap("settings");
        l.go(0);assert(l.now().running&&l.now().task==Draw);snap("brand");
        l.go(1);snap("screen");l.go(6);snap("usb");
        l.usbPage->pickMode(true);snap("watch");
        l.go(0);
        const auto id=l.now().id;l.useAdvanced->click();flush();assert(!l.simpleMode&&l.useAdvanced->isChecked()&&l.nav[7]->isVisible()&&id==l.now().id);
        l.openDiagnostics(3);l.launch(Coverage,inspection::Edge);flush();assert(l.now().probe.trial.id==inspection::Edge);
        l.useSimple->click();flush();assert(l.simpleMode&&!l.now().running&&l.now().probe.trial.id<0&&l.now().id==id);
        l.devices.clear();l.populate();flush();assert(!l.simpleReview&&!l.start->isVisible());
        l.devices["2"]=fixture(L"2",L"28BD:0930",L"XPPen Deco Fun XS (Black)",8191);
        l.populate();flush();assert(l.now().id.isEmpty());snap("swap");
    }
    qInfo()<<"PASS Simple navigation, mode switch, per-device summary, settings, Arabic and English";
}
