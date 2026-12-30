#define PENLAB_PREVIEW_FIXTURES
#include "visual_audit.cpp"
int main(int argc,char**argv){
    QApplication app(argc,argv);app.setStyle("Fusion");demo=true;assets=QDir::currentPath()+"/assets";installStudioFonts();
    auto folder=qEnvironmentVariable("LAB_SHOTS");
    QPixmapCache::setCacheLimit(62000);
    for(bool rtl:{true,false}){
        QTemporaryDir dir;assert(dir.isValid());storeDir=dir.path();
        {QSettings p(path("preferences.ini"),QSettings::IniFormat);p.setValue("ar",rtl);p.setValue("dark",rtl);p.setValue("experience",1);p.setValue("fold",false);}
        Lab l;l.rescan.stop();l.show();l.resize(1440,884);l.go(8);flush();
        auto snap=[&](QWidget *w,S name,int delay=240){
            if(folder.isEmpty())return;
            flush();QEventLoop loop;QTimer::singleShot(delay,&loop,&QEventLoop::quit);loop.exec();flush();
            assert(w->grab().save(folder+"/"+name+(rtl?"-ar":"-en")+".png"));
        };
        assert(!l.symptomSteps(4).isEmpty()&&l.symptomSteps(2).isEmpty());
        l.homeActions[1]->click();flush();assert(l.page==2&&l.scope==2&&l.gallery->count()==105);
        l.search->setText("PH2");l.rememberQuery();assert(l.entryId()==370);
        assert(l.library.rows.at(370).traits.contains("eraser"));
        l.starProduct->click();assert(!l.favorites().isEmpty());
        l.scopeBtn[0]->click();l.search->setText("G960S+");l.rememberQuery();l.starProduct->click();
        l.starFilter->click();assert(l.gallery->count()==2);snap(&l,"favorites",1100);
        l.starFilter->click();assert(l.gallery->count()==486);
        auto history=l.recentButton->menu();
        history->popup(l.recentButton->mapToGlobal(QPoint(0,35)));flush();
        assert(history->actions().size()>=3&&history->actions().first()->text()=="G960S+");
        snap(history,"recent");history->actions().first()->trigger();history->hide();assert(l.profileId()==0);
        QTimer::singleShot(150,&l,[&]{
            auto dlg=qobject_cast<QDialog*>(QApplication::activeModalWidget());assert(dlg);
            auto combos=dlg->findChildren<QComboBox*>();assert(combos.size()==5);
            combos[0]->setCurrentIndex(combos[0]->findData("XPPen"));
            combos[2]->setCurrentIndex(combos[2]->findData("eraser"));
            auto list=dlg->findChild<QListWidget*>();assert(list->count()>0&&list->currentItem()->data(Qt::UserRole).toInt()==370);
            for(int j=0;j<list->count();++j)assert(list->item(j)->data(Qt::UserRole).toInt()!=371);
            snap(dlg,"finder",2600);dlg->accept();
        });
        l.identifyBtn->click();assert(l.entryId()==370);
        l.showPhotos(l.cat.get(0));l.compareAction->click();l.search->setText("Star G960S");
        for(int i=0;i<l.gallery->count();++i)if(l.gallery->item(i)->data(Qt::UserRole).toInt()==81)l.gallery->setCurrentRow(i);
        assert(l.profileId()==81);
        QTimer::singleShot(100,&l,[&]{
            auto dlg=qobject_cast<QDialog*>(QApplication::activeModalWidget());assert(dlg);
            assert(dlg->findChildren<QGraphicsView*>().size()==2);snap(dlg,"tablets");dlg->accept();
        });
        l.compareAction->click();
        l.search->setText("BOSTO");snap(&l,"bosto",2300);
        l.search->setText("GT-190S");snap(&l,"missing");
        l.search->setText("PD1620");snap(&l,"reference");
        auto menu=l.manageCatalog->menu();
        menu->popup(l.manageCatalog->mapToGlobal(QPoint(0,32)));flush();snap(menu,"manage");menu->hide();
        l.devices["1"]=fixture(L"1",L"256C:2008",L"Kamvas 13 (Gen 3)",16383);l.populate();
        for(int i=0;i<7;++i)assert(!l.symptomSteps(i).isEmpty());
        l.startSymptom(6);assert(l.routeLive()&&l.now().task==Coverage);
        l.nextSymptomStep();assert(l.routeLive()&&l.now().probe.trial.id==inspection::Edge);
        l.devices.clear();l.populate();assert(!l.routeLive());
        if(!rtl)continue;
        QTemporaryDir pack;S src=pack.path();QDir().mkpath(src+"/images");
        for(S f:{"catalog.json","guide.json"})assert(QFile::copy(assets+"/match/"+f,src+"/"+f));
        QSet<int> photos;auto database=matchdata::read(src,&photos);
        assert(photos.size()==486&&database["desktop"].toObject().size()==227);
        assert(!matchdata::install(src)&&matchdata::current().isEmpty());
        for(int i:photos){
            S source=assets+(i<238?"/data/":"/gallery/")+n(i)+".jpg";
            assert(QFile::copy(source,src+"/images/"+n(i)+".jpg"));
        }
        assert(matchdata::install(src));l.reloadLibrary();
        assert(l.library.rows.size()==486&&l.favorites().size()==2&&!l.library.folder.isEmpty());
        const S first=matchdata::current();
        assert(QFile::remove(src+"/images/1573.jpg"));assert(!matchdata::install(src));
        assert(first==matchdata::current());assert(put(path("match-active.json"),Obj{}));l.reloadLibrary();
        assert(l.library.folder.isEmpty());
    }
    qInfo()<<"PASS Match import, missing file rollback, traits, device comparison, favorites, recent, symptom routing and disconnect";
}
