#include <cassert>
#define main old_lab_entry
#include "../main.cpp"
#undef main
int main(int argc,char**argv) {
 QApplication app(argc,argv);
 demo=true;
 QTemporaryDir dir;
 assert(dir.isValid());
 storeDir=dir.path();assets=QDir::currentPath()+"/assets";
 Lab l;l.rescan.stop();l.show();qApp->processEvents();
 Device d;d.key=L"usb-a";d.name=L"Star G960S Plus";d.vidpid=L"28BD:0918";d.pen=d.candidate=true;
 l.devices["usb-a"]=d;l.populate();l.selectDevice("usb-a");l.go(2);l.search->setText("G960+");assert(l.gallery->count()==1);l.chooseModel();
 assert(l.rememberedModel(d)==0);d.key=L"usb-b";assert(l.rememberedModel(d)<0);
 l.go(1);assert(l.pattern->count()==10 && l.displayHelp->text().contains("no screen"));
 l.go(0);l.beginEnd();auto &a=l.now();
 a.strokes.push_back({.1,.1,.5,true,false});a.strokes.push_back({.8,.9,.9,false,false});a.cells.insert(4);
 a.curve={.1,.4,.9,.21};a.max=16383;a.peak=15301;
 auto record=l.snapshot();
 assert(record["grid"].toString().at(4)=='1' && record["name"].toString()=="XPPen Star G960S Plus");
 assert(record["ink"].toString().size()>50);
 auto html=l.formatReport(record);
 // The three original images are independent of the catalog photo.
 assert(html.count("data:image/png")==4 && html.contains("Reference photo"));
 l.pref.setValue("reportModelPhoto",false);
 auto withoutPhoto=l.formatReport(record);
 assert(withoutPhoto.count("data:image/png")==3 && !withoutPhoto.contains("Reference photo"));
 l.pref.remove("reportModelPhoto");
 assert(l.save());a.peak=16101;assert(l.save());l.history();assert(l.records.size()==1&&l.records[0]["peak"].toInt()==16101);
 auto old=l.normalizeReport({{"date","2026-09-09"},{"name","ABC"},{"max",8191},{"grid","00"},{"maxTilt",22},{"dial1",3}});
 assert(old["maximum"].toInt()==8191 && old["tilt"].toInt()==22 && old["model"].toString()=="ABC" && old["dials"].toArray()[0].toInt()==3);
 l.go(4);assert(l.inventory->toPlainText().contains("8192"));
 l.pref.setValue("showAll",false);l.rebuild();l.go(0);assert(l.tasks->item(Stress)->isHidden());
 l.go(0);
 for(int k=2;k<=4;++k) {
     auto name=QString("usb-%1").arg(k);d.key=name.toStdWString();l.devices[name]=d;
 }
 l.populate();
 assert(l.deviceList->count()==4);
 for (int i=0;i<4;i++) {
    assert(l.deviceList->itemText(i).count('#')<=1);
    // setCurrentIndex alone does not simulate a user choosing an entry.
    // Send physical navigation events to the same combo box the operator uses.
    auto key = i ? Qt::Key_Down : Qt::Key_Home;
    QKeyEvent press(QEvent::KeyPress, key, Qt::NoModifier);
    QKeyEvent release(QEvent::KeyRelease, key, Qt::NoModifier);
    QApplication::sendEvent(l.deviceList, &press);
    QApplication::sendEvent(l.deviceList, &release);
    qApp->processEvents();
    assert(l.deviceList->currentIndex()==i);
    assert(l.active==l.deviceList->itemData(i).toString());
    if(l.active!="usb-a")assert(l.now().peak==-1);
    else assert(l.now().peak==16101);
 }
 assert(l.tabletCount==4);
 QSet<QString> names;for(int i=0;i<4;++i)names.insert(l.deviceList->itemText(i));
 assert(names.size()==4);
 // Three different cases: selected unplug, inactive unplug, and last unplug.
 auto snap=[&](const QString &name){
    for(int i=0;i<4;++i)qApp->processEvents();
    auto output=qEnvironmentVariable("LAB_SHOTS");
    if(!output.isEmpty())assert(l.grab().save(output+"/disconnect-"+name+".png"));
 };
 l.go(0);
 l.selectDevice("usb-2");l.beginEnd(false);l.selectTask(Draw);
 l.now().serial="DETACHED-A";l.now().dirty=true;l.now().peak=2200;
 const auto previous=l.now().id;
 l.full(true);
 l.devices.remove("usb-2");l.populate();
 assert(!l.focusMode && !l.start->isEnabled() && !l.saveBtn->isEnabled());
 assert(l.deviceList->count()==3 && l.deviceList->findData("usb-2")<0 && l.deviceList->currentIndex()<0);
 assert(l.active.isEmpty() && l.awaitingChoice && l.model().id<0 && !l.now().running);
 assert(!l.sessions.contains("usb-2") && l.serial->text().isEmpty());
 assert(l.lastInterrupted==previous && l.pendingReports.isEmpty());
 assert(l.canvas->s==&l.now() && l.canvas->model.id<0 && l.canvas->waitingForSelection);
 l.populate();l.rebuild();
 assert(!l.start->isEnabled() && l.awaitingChoice);
 snap("pick");
 // Explicitly choosing a remaining device binds it and keeps its own samples.
 l.deviceList->setCurrentIndex(l.deviceList->findData("usb-a"));
 l.deviceList->activated(l.deviceList->currentIndex());
 assert(l.active=="usb-a" && !l.awaitingChoice && l.now().peak==16101 && !l.now().running);
 l.interruptionAction->click();
 assert(l.page==3 && l.past->count()==2 && l.records.size()==2 && l.historySearch->text().isEmpty());
 auto detached=l.selectedReport();
 assert(detached["id"].toString()==previous && detached["serial"].toString()=="DETACHED-A");
 assert(detached["peak"].toInt()==2200 && detached["interrupted"].toBool() && detached["result"]=="REVIEW");
 assert(l.formatReport(detached).contains("Device disconnected"));
 snap("report");
 l.historySearch->clear();l.go(0);
 // A temporarily locked history leaves a report available to view and retry.
 QLockFile historyLock(path("history.lock"));
 assert(historyLock.tryLock(0));
 l.selectDevice("usb-3");l.beginEnd(false);
 l.now().serial="DETACHED-B";l.now().dirty=true;l.now().peak=3300;
 l.selectDevice("usb-a");
 l.beginEnd(false);
 l.now().lineActive=l.now().contact=true;
 l.devices.remove("usb-3");l.populate();
 assert(l.active=="usb-a" && l.now().peak==16101 && l.start->isEnabled());
 assert(l.now().lineActive && l.now().contact && l.now().running);
 assert(l.pendingReports.size()==1 && !l.sessions.contains("usb-3"));
 assert(l.deviceList->count()==2 && l.deviceList->findData("usb-3")<0);
 l.interruptionAction->click();
 assert(l.selectedReport()["pendingWrite"].toBool() && l.selectedReport()["peak"].toInt()==3300);
 historyLock.unlock();
 l.go(0);l.interruptionAction->click();
 assert(l.pendingReports.isEmpty() && !l.selectedReport().contains("pendingWrite"));
 assert(l.selectedReport()["serial"]=="DETACHED-B");
 l.go(0);l.devices.clear();l.populate();assert(l.tabletCount==0 && !l.start->isEnabled());
 assert(l.deviceList->count()==0 && !l.deviceList->isEnabled());
 assert(l.active.isEmpty() && l.model().id<0 && !l.canvas->waitingForSelection);
 assert(l.now().id.isEmpty() && l.now().serial.isEmpty() && l.now().peak<0 && l.now().identity.key.empty());
 // The OS can reuse a path. Even then, no former session is resumed.
 d.key=L"usb-2";l.devices["usb-2"]=d;l.populate();
 assert(l.active=="usb-2" && !l.now().running && l.now().id.isEmpty() && l.now().peak<0 && l.now().serial.isEmpty());
 l.beginEnd(false);assert(l.now().id!=previous);
 l.devices.clear();l.populate();
 l.historySearch->clear();l.go(3);assert(l.records.size()==3);l.go(0);
 Device unclear;
 unclear.name=L"Example ? V14 ?";unclear.vidpid=L"0ED1:7821";unclear.candidate=true;unclear.key=L"unclear";
 assert(l.pickerName(unclear)=="Example · V14");
 l.devices["unclear"]=unclear;l.populate();
 assert(!l.deviceList->currentText().contains('?'));
 if(l.now().ambig)assert(l.deviceList->currentText().contains("Check model"));
 l.devices.clear();l.populate();
 qDebug()<<"PASS clean unplug, explicit selection, per-device interrupted history, lock retry and fresh reconnect";
 Device extra;extra.key=L"stick";extra.usb=true;extra.name=L"Storage";extra.vidpid=L"9944:0101";
 l.devices["stick"]=extra;l.showOther=true;l.populate();assert(l.tabletCount==0);
 l.diagnostics.software=2;l.diagnostics.unbound=1;l.go(4);
 assert(l.inventory->toPlainText().contains("Excluded input endpoints"));
 assert(l.inventory->toPlainText().contains("No drawing tablet detected"));
 qDebug()<<"PASS independent selection of four devices with the same model and USB IDs";
 qDebug()<<"PASS classic manual selection, display warning, ink preview, grid, history updates, legacy fields, inventory and showAll";return 0;
}
