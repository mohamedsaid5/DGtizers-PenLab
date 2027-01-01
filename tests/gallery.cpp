#define PENLAB_PREVIEW_FIXTURES
#include "visual_audit.cpp"
int main(int argc,char **argv){
    QApplication app(argc,argv);app.setStyle("Fusion");demo=true;assets=QDir::currentPath()+"/assets";
    installStudioFonts();
    for(bool rtl:{true,false}){
        QTemporaryDir dir;assert(dir.isValid());storeDir=dir.path();
        { QSettings options(path("preferences.ini"),QSettings::IniFormat);
          options.setValue("ar",rtl);options.setValue("dark",rtl);options.setValue("experience",0);
          options.setValue("fold",false); }
        Lab l;l.rescan.stop();l.resize(1440,890);l.show();flush();
        auto folder=qEnvironmentVariable("LAB_SHOTS");
        auto shot=[&](QWidget *w,S name){
            flush();if(folder.isEmpty())return;
            QEventLoop loop;QTimer::singleShot(name=="device"?1750:900,&loop,&QEventLoop::quit);loop.exec();
            assert(w->grab().save(folder+"/unified-"+name+(rtl?"-ar":"-en")+".png"));
        };
        auto modal=[&](S name){
            QTimer::singleShot(100,&l,[&,name]{
                auto w=qobject_cast<QDialog*>(QApplication::activeModalWidget());assert(w);shot(w,name);w->accept();
            });
        };
        l.now().strokes.push_back({.1,.1,.5,true,false});
        auto original=l.now().model;
        l.nav[2]->click();flush();assert(l.page==2&&l.simpleMode&&!l.manageCatalog->isVisible());
        assert(l.scope==1&&l.gallery->count()==381);
        int forward=0,reverse=0;
        for(int id=0;id<l.library.rows.size();++id){
            const auto &e=l.library.rows.at(id);
            for(const auto &a:e.links){
                const auto &other=l.library.rows.at(a.target);
                assert(e.pen!=other.pen);
                bool found=false;
                for(const auto &b:other.links)if(b.target==id&&b.note==a.note&&a.retailer==b.retailer)found=true;
                assert(found);
                if(e.pen)++reverse;else ++forward;
            }
        }
        assert(forward==602&&reverse==602);
        shot(&l,"all");
        l.search->setText("G960S+");flush();
        assert(l.gallery->count()==1&&l.profileId()==0&&l.details->toPlainText().contains("PH2"));
        assert(l.picture->sceneRect().width()==1024);
        l.details->anchorClicked(QUrl("match:370"));flush();assert(l.entryId()==370);
        assert(l.details->toPlainText().contains("Artist Pro 16TP"));
        assert(l.profileId()==-1&&!l.useProfile->isVisible());shot(&l,"pen");
        l.chooseModel();assert(l.page==2&&l.now().model==original);
        l.nextAngle->click();assert(l.angle==1);
        l.picture->zoom(2);assert(l.picture->magnification()==2);
        modal("zoom");l.expandPhoto->click();
        l.returnLink->click();assert(l.profileId()==0&&l.search->text()=="G960S+");
        l.search->setText("unmatched12345");flush();assert(!l.gallery->count()&&!l.picture->isVisible());
        l.search->setText(rtl?"PD١٦٢٠":"PD1620");flush();assert(l.picture->sceneRect().width()==1442);
        l.search->clear();l.scopeBtn[2]->click();assert(l.gallery->count()==105);
        l.search->setText("PH02");assert(l.entryId()==370);l.compareAction->click();
        l.search->setText("PH3");assert(l.entryId()==371);modal("compare");l.compareAction->click();assert(l.pinnedPen<0);
        l.showPhotos(l.cat.get(230));assert(l.profileId()==230&&l.library.rows[l.entryId()].links.isEmpty());
        l.showPhotos(l.cat.get(0),true);assert(l.entryId()==370);
        assert(l.now().model==original&&l.now().strokes.size()==1);
        l.useAdvanced->click();flush();assert(l.page==2&&!l.simpleMode);
        l.showPhotos(l.cat.get(2));assert(l.profileId()==2);shot(&l,"device");
        l.showPhotos(l.cat.get(109));assert(l.profileId()==109&&l.variants->count()==4);
        l.variants->setCurrentIndex(0);assert(l.profileId()==7);
        l.search->setText("PD1620");assert(l.profileId()<0&&!l.useProfile->isVisible());
        l.showPhotos(l.cat.get(0));assert(l.profileId()==0&&l.useProfile->isVisible());
        l.resize(1024,680);flush();shot(&l,"compact");
        l.showPhotos(l.cat.get(0),true);shot(&l,"smallpen");
        l.scopeBtn[0]->click();assert(l.gallery->count()==486);
        l.foldSidebar(true);l.resize(850,590);flush();assert(l.width()==850&&l.height()==590);
        assert(l.commitModel(0,Obj{{"deleted",true}}));
        l.removed->setChecked(true);assert(l.gallery->count()==1&&l.profileId()==0&&!l.useProfile->isVisible());
        assert(l.commitModel(0,Obj{{"deleted",false}}));
        l.removed->setChecked(false);
        assert(l.commitModel(238,Obj{{"name","Custom tablet"},{"code","LOCAL-XYZ"}}));
        l.search->setText("LOCAL-XYZ");assert(l.gallery->count()==1&&l.profileId()==238&&l.library.rows[l.entryId()].links.isEmpty());
    }
    qInfo()<<"PASS unified catalog, 602 links each way, zoom, pen comparison, session, variants, deletion, restore, custom device, RTL and LTR.";
}
