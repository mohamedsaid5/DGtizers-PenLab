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
 assert(html.count("data:image/png")==3);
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
 l.go(0);l.devices.clear();l.populate();assert(l.tabletCount==0 && !l.start->isEnabled());
 Device extra;extra.key=L"stick";extra.usb=true;extra.name=L"Storage";extra.vidpid=L"9944:0101";
 l.devices["stick"]=extra;l.showOther=true;l.populate();assert(l.tabletCount==0);
 l.diagnostics.software=2;l.diagnostics.unbound=1;l.go(4);
 assert(l.inventory->toPlainText().contains("Excluded input endpoints"));
 assert(l.inventory->toPlainText().contains("No drawing tablet detected"));
 qDebug()<<"PASS independent selection of four devices with the same model and USB IDs";
 qDebug()<<"PASS classic manual selection, display warning, ink preview, grid, history updates, legacy fields, inventory and showAll";return 0;
}
