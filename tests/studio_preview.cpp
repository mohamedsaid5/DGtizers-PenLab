// Compile in place of visual_audit.cpp. Runs only with a temporary profile.
#define PENLAB_PREVIEW_FIXTURES
#include "visual_audit.cpp"

void preview(QString root,bool rtl,bool night) {
    QTemporaryDir dir;assert(dir.isValid());storeDir=dir.path();
    {
        QSettings settings(path("preferences.ini"),QSettings::IniFormat);
        settings.setValue("ar",rtl);settings.setValue("dark",night);settings.setValue("fold",false);
    }
    Lab l;l.rescan.stop();l.resize(1366,812);l.show();
    Album album(root,QString(rtl?"ar-":"en-")+(night?"dark":"light"));
    auto snap=[&](QString name){album.capture(name,l);};
    l.devices["1"]=fixture(L"1",L"256C:2008",L"Kamvas 13 (Gen 3)",16383);
    l.devices["2"]=fixture(L"2",L"28BD:0918",L"Star G960S Plus",8191);
    auto unknown=fixture(L"3",L"FFFF:1234",L"USB Pen Tablet",0);
    unknown.direct=unknown.pen=unknown.hid=unknown.controls=false;unknown.driver.clear();unknown.serial.clear();
    l.devices["3"]=unknown;l.populate();l.start->click();assert(l.now().running);
    l.selectTask(Pressure);input(l.now(),Pressure);l.refreshMetrics();snap("pressure");
    assert(l.meter->isVisible());l.metricsButton->click();snap("metrics");l.metricsButton->click();
    l.selectTask(Draw);input(l.now(),Draw);l.refreshMetrics();snap("draw");
    l.now().serial="SAMPLE-0001";assert(l.save());
    l.go(4);snap("devices");assert(l.deviceCounts[0]->text()=="3"&&l.deviceCounts[1]->text()=="1"&&l.deviceCounts[2]->text()=="1");l.technicalInfo->click();snap("technical");
    l.go(3);assert(l.records.size()==1);
    QStringList models={"XPPen Star G960S Plus","Huion Inspiroy Frego M","XPPen Artist Pro 19","Wacom Intuos S","Huion Kamvas 13 (Gen 3)","XPPen Deco 01 V2"};
    for(int j=0;j<models.size();++j){
        auto sample=l.records.first();
        sample["model"]=models[j];sample["serial"]="SAMPLE-000"+n(j+2);
        sample["date"]=QDate::currentDate().addDays(-j-1).toString("yyyy-MM-dd")+" 14:30:00";
        sample["result"]=QStringList{"PASS","PASS","FAIL","REVIEW","PASS","PASS"}[j];
        sample["id"]="5000"+n(j);l.records<<sample;
    }
    l.filterHistory();snap("history");l.historyPeriod->setCurrentIndex(1);assert(l.past->count()==1);
    l.historyPeriod->setCurrentIndex(0);assert(l.past->count()==7);
    l.go(5);
    int i=0;
    for(auto k:QStringList{"appearance","pen","readings","usb","display","archive"}){
        l.preferencesBook->setCurrentIndex(i++);snap(k);
    }
    assert(l.preferencesBook->count()==11);
    auto editorCount=0;
    for(auto field:l.stack->currentWidget()->findChildren<QWidget*>())if(field->objectName().startsWith("pref_"))++editorCount;
    assert(editorCount==62);
    l.resize(940,600);l.preferencesBook->setCurrentIndex(0);snap("compact");
    l.go(4);snap("compact-devices");l.go(3);snap("compact-history");
    l.go(5);auto b=l.preferencesBook;
    b->setCurrentIndex(2);
    b->findChild<QComboBox*>("pref_readoutPeriod")->setCurrentIndex(3);
    b->findChild<QCheckBox*>("pref_liveStrip")->setChecked(false);
    b->findChild<QComboBox*>("pref_gridStart")->setCurrentIndex(2);
    b->findChild<QComboBox*>("pref_watchDuration")->setCurrentIndex(3);
    b->findChild<QComboBox*>("pref_usbMode")->setCurrentIndex(1);
    b->findChild<QComboBox*>("pref_tileSize")->setCurrentIndex(2);
    b->findChild<QCheckBox*>("pref_historyTotals")->setChecked(false);
    auto apply=l.stack->currentWidget()->findChild<QPushButton*>("primary");assert(apply);apply->click();flush();
    assert(l.updateUi.interval()==500&&l.preferencesBook->currentIndex()==2);
    l.resize(1366,812);l.go(0);l.refreshMetrics();assert(!l.meter->isVisible());
    l.devices["4"]=fixture(L"4",L"28BD:0918",L"Star G960S Plus",8191);l.populate();
    assert(l.sessions["4"].gridMode==2);
    l.go(6);assert(l.usb.watch.open&&l.usb.watch.minutes==60);
    l.go(2);assert(l.gallery->gridSize()==QSize(323,248));
    l.go(3);flush();assert(!l.reportCounts[0]->isVisible());
    l.go(5);assert(l.preferencesBook->findChild<QComboBox*>("pref_ar")->currentIndex()==int(rtl));
    l.go(0);if(l.now().running)l.beginEnd(false);
    l.go(4);l.inventory->anchorClicked(QUrl("inspect:1"));
    assert(l.active=="2"&&l.page==0);
    qInfo()<<"PASS"<<album.mode<<album.names.size()<<"screens, period filter, preferences and new device defaults";
}
int main(int argc,char **argv){
    QApplication app(argc,argv);QApplication::setStyle("Fusion");
    QPixmapCache::setCacheLimit(62000);demo=true;assets=QDir::currentPath()+"/assets";
    auto root=qEnvironmentVariable("UI_SHOTS");assert(!root.isEmpty());
    for(bool rtl:{true,false})for(bool night:{true,false})preview(root,rtl,night);
}
