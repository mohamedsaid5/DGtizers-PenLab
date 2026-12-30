#define PENLAB_PREVIEW_FIXTURES
#include "visual_audit.cpp"
int main(int argc,char** argv){
 QApplication app(argc,argv);app.setStyle("Fusion");demo=true;assets=QDir::currentPath()+"/assets";
 for(bool rtl:{true,false}){
 QTemporaryDir dir;assert(dir.isValid());storeDir=dir.path();
 {QSettings p(path("preferences.ini"),QSettings::IniFormat);p.setValue("ar",rtl);p.setValue("dark",rtl);p.setValue("fold",false);p.setValue("experience",0);}
 Lab l;l.rescan.stop();l.show();l.resize(1440,884);l.go(8);flush();
 auto snap=[&](QWidget *w,S name){flush();if(!qEnvironmentVariable("LAB_SHOTS").isEmpty())assert(w->grab().save(qEnvironmentVariable("LAB_SHOTS")+"/"+name+(rtl?"-ar":"-en")+".png"));};
 snap(&l,"home-offline");
 l.devices["1"]=fixture(L"1",L"256C:2008",L"Kamvas 13 (Gen 3)",16383);l.populate();snap(&l,"home");
 l.resize(850,590);l.foldSidebar(true);snap(&l,"home-compact");qInfo()<<l.size();l.resize(1440,884);l.foldSidebar(false);
 QTimer::singleShot(80,[&]{auto w=qobject_cast<QDialog*>(QApplication::activeModalWidget());assert(w);w->findChild<QListWidget*>()->setCurrentRow(1);snap(w,"symptoms");w->accept();});
 l.symptoms();flush();assert(l.routeLive()&&l.now().task==Pressure);input(l.now(),Pressure);l.refreshMetrics();snap(&l,"guided");
 l.routeForward->click();flush();assert(l.routeLive()&&l.now().probe.trial.id==inspection::Activation);snap(&l,"guided-trial");
 l.nextSymptomStep();l.nextSymptomStep();assert(l.routeLive()&&l.now().task==Curve);l.nextSymptomStep();assert(!l.routeLive());
 l.go(0);l.cancelRoute();l.selectTask(Draw);input(l.now(),Draw);l.drawer->click();l.refreshMetrics();snap(&l,"wide");
 l.go(8);snap(&l,"home-advanced");
 }
 qInfo()<<"PASS symptom steps and home";
}
