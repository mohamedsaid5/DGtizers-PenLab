#define PENLAB_PREVIEW_FIXTURES
#include "visual_audit.cpp"
int main(int argc,char **argv){
 QApplication app(argc,argv);app.setStyle("Fusion");demo=true;assets=QDir::currentPath()+"/assets";
 for(bool rtl:{true,false}){
 QTemporaryDir dir;assert(dir.isValid());storeDir=dir.path();
 {QSettings p(path("preferences.ini"),QSettings::IniFormat);p.setValue("ar",rtl);p.setValue("dark",rtl);p.setValue("fold",false);p.setValue("experience",rtl?0:1);}
 Lab l;l.rescan.stop();l.resize(1440,884);l.show();l.go(8);flush();
 auto snap=[&](QWidget *w,S name){flush();if(!qEnvironmentVariable("LAB_SHOTS").isEmpty())assert(w->grab().save(qEnvironmentVariable("LAB_SHOTS")+"/preview-"+name+(rtl?"-ar":"-en")+".png"));};
 // Restore a user's correction of a non-specific bus label, then clear it.
 l.devices["1"]=fixture(L"1",L"0ED1:7821",L"BOSTO T1061XV",8191);l.populate();flush();
 assert(l.homeChange->isVisible()&&l.now().model<0);
 QTimer::singleShot(50,[&]{auto d=qobject_cast<QDialog*>(QApplication::activeModalWidget());assert(d);
    d->findChild<QLineEdit*>()->setText("T١٠٦٠K");assert(d->findChild<QListWidget*>()->count()==1);d->accept();});
 l.homeChange->click();flush();
 assert(l.now().manual&&l.now().model==15&&l.rememberedModel(l.devices["1"])==15);
 l.go(2);flush();assert(l.profileId()==15&&l.details->toPlainText().contains("W11"));
 l.returnToAutomatic();flush();assert(l.now().model<0&&!l.now().manual);
 l.go(8);l.devices["1"]=fixture(L"1",L"0ED1:7821",L"BOSTO T1060K",8191);l.populate();flush();
 assert(l.homeChange->isVisible()&&l.now().model==15);snap(&l,"home");
 l.homePens->click();flush();assert(l.scope==1&&l.profileId()==15);
 QEventLoop loop;QTimer::singleShot(700,&loop,&QEventLoop::quit);loop.exec();snap(&l,"catalog");
 QTimer::singleShot(100,[&]{auto d=qobject_cast<QDialog*>(QApplication::activeModalWidget());assert(d);d->findChild<QLineEdit*>()->setText("1060");snap(d,"model");d->reject();});
 l.changeDevice->click();flush();l.go(0);l.selectTask(PenKeys);l.start->click();flush();
 assert(l.manualBox->isVisible()&&l.manualControl->count()==3);
 l.manualGood->click();l.manualGood->click();
 Event signal;signal.pen=signal.genericBarrel=signal.side=true;l.now().record(signal,.2,.3,false);l.refreshMetrics();
 assert(!l.now().side&&!l.now().side2&&l.now().unassignedSeen);snap(&l,"unassigned");
 signal.genericBarrel=signal.side=false;l.now().record(signal,.2,.3,false);
 Event e;e.pen=e.penButtonsOnly=e.side2=true;l.now().record(e,.2,.3,false);l.refreshMetrics();snap(&l,"pen");
 assert(l.now().side2&&!l.now().side&&l.manualControl->currentData().toInt()==2);
 l.penLayoutChoice->setCurrentIndex(7);QMetaObject::invokeMethod(l.penLayoutChoice,"activated",Q_ARG(int,7));flush();
 assert(l.model().hasTail()&&l.manualControl->count()==4);
 auto copy=l.now();copy.penOverride=-1;l.restorePen(copy);assert(copy.penOverride==6);
 l.selectTask(Controls);flush();assert(l.manualControl->count()==8);
 l.manualGood->click();l.manualGood->click();l.manualBad->click();flush();
 assert(l.now().operatorFocus==4&&!l.model().position()&&l.now().verifiedLayout<0);
 snap(&l,"buttons");
 }
 qInfo()<<"PASS device and pen selection";
}
