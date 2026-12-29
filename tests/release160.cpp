// Offscreen replay of operator decisions. No vendor driver or user data required.
#define PENLAB_PREVIEW_FIXTURES
#include "visual_audit.cpp"
int main(int argc,char **argv){
    QApplication app(argc,argv);app.setStyle("Fusion");demo=true;assets=QDir::currentPath()+"/assets";
    for(bool rtl:{false,true}){
        QTemporaryDir dir;assert(dir.isValid());storeDir=dir.path();
        {QSettings settings(path("preferences.ini"),QSettings::IniFormat);
          settings.setValue("ar",rtl);settings.setValue("dark",rtl);settings.setValue("fold",false);settings.setValue("experience",0);}
        Lab l;l.rescan.stop();l.resize(1366,810);l.show();l.activateWindow();flush();
        auto snap=[&](S file){
            flush();const auto path=qEnvironmentVariable("LAB_SHOTS");
            if(!path.isEmpty())assert(l.grab().save(path+"/v160-"+file+(rtl?"-ar":"")+".png"));
        };
        l.devices["A"]=fixture(L"A",L"28BD:0928",L"XPPen Deco mini7",8191);l.populate();flush();
        l.selectTask(Controls);l.start->click();flush();
        auto &s=l.now();
        assert(l.simpleMode&&s.running&&l.manualBox->isVisible()&&l.model().keys==8&&l.manualControl->count()==8);
        auto selected=[&]{return l.manualControl->currentData().toInt();};
        for(int i=1;i<=8;++i){
            assert(selected()==i);(i==4?l.manualBad:l.manualGood)->click();
        }
        assert(s.manualDone(Controls,l.model())&&s.markedFault(Controls));
        l.more[0]->click();l.more[0]->click();flush();
        assert(l.model().keys==8&&s.keyCount(l.model())==10&&l.manualControl->count()==10);
        assert(selected()==9&&s.operatorMarks.size()==8);
        l.manualGood->click();assert(selected()==10);
        l.manualUndo->click();assert(selected()==9&&!s.operatorMarks.contains(9));
        snap("manual");
        l.manualGood->click();l.manualBad->click();
        assert(s.operatorMarks.value(10)==-1&&s.result(l.model())=="FAIL"&&s.manualDone(Controls,l.model()));
        auto record=l.snapshot();
        assert(record["manualKeyCount"].toInt()==10&&record["manualControls"].toArray().size()==10);
        assert(record["manualLayoutChanged"].toBool()&&!s.controlsPassed(l.model())&&s.up.isEmpty());
        assert(l.formatReport(record,true).contains(L("Key 10","زر 10")));
        l.manualGood->click();l.manualControl->setCurrentIndex(3);l.manualGood->click();
        assert(s.result(l.model())=="REVIEW"&&!s.markedFault(Controls));
        l.manualUndo->click();assert(selected()==4&&s.operatorMarks.value(4)==-1);
        l.manualGood->click();
        l.more[1]->click();assert(selected()==101);l.manualGood->click();assert(selected()==201);
        l.manualGood->click();assert(s.manualDone(Controls,l.model()));
        l.fewer[1]->click();assert(s.operatorMarks.size()==10&&!s.operatorMarks.contains(101)&&!s.operatorMarks.contains(201));
        l.selectTask(PenKeys);flush();
        assert(l.manualBox->isVisible()&&l.penLayoutChoice->isVisible()&&!l.manualSizes->isVisible());
        auto layout=[&](int i){
            l.penLayoutChoice->setCurrentIndex(i);
            assert(QMetaObject::invokeMethod(l.penLayoutChoice,"activated",Q_ARG(int,i)));flush();
        };
        layout(7);assert(l.manualControl->count()==4&&selected()==0&&l.model().hasTail());
        l.manualGood->click();assert(selected()==1);l.manualGood->click();assert(selected()==2);
        Event erase;erase.pen=erase.eraser=erase.eraseModeOnly=true;erase.time=500;
        s.record(erase,.3,.4,false);l.refreshMetrics();flush();
        assert(!s.side2&&!s.eraser&&!s.tipSeen&&s.eraseModeSeen&&selected()==2);
        snap("pen");
        l.manualGood->click();assert(selected()==4&&!s.side2);
        l.manualBad->click();assert(s.penMarks.value(4)==-1&&s.result(l.model())=="FAIL"&&!s.eraser);
        record=l.snapshot();
        assert(record["manualPen"].toArray().size()==4&&record["manualControls"].toArray().size()==10);
        assert(l.customerReport(record).contains(L("Pen button 2","زر القلم 2")));
        assert(l.formatReport(record,true).contains(L("Rear eraser","الاستيكة الخلفية")));
        l.manualUndo->click();assert(selected()==4&&!s.penMarks.contains(4));
        l.manualGood->click();assert(s.manualDone(PenKeys,l.model())&&!s.complete(PenKeys,l.model())&&s.result(l.model())=="REVIEW");
        l.useAdvanced->click();flush();assert(l.manualBox->isVisible()&&l.manualControl->count()==4);
        l.selectTask(Controls);flush();assert(l.manualControl->count()==10&&s.operatorMarks.size()==10);
        l.redoStep();assert(s.operatorMarks.isEmpty()&&selected()==1&&s.penMarks.size()==4);
        l.manualGood->click();assert(selected()==2);
        l.selectTask(PenKeys);flush();assert(s.penMarks.size()==4);
        layout(3);assert(l.manualControl->count()==3&&s.penMarks.isEmpty());
        l.manualGood->click();l.redoStep();assert(s.penMarks.isEmpty()&&s.operatorMarks.size()==1);
        l.devices["B"]=fixture(L"B",L"28BD:0918",L"XPPen Star G960S Plus",8191);
        l.populate();l.selectDevice("B");l.selectTask(Controls);
        if(!l.now().running)l.start->click();
        flush();assert(l.now().operatorMarks.isEmpty()&&l.now().penMarks.isEmpty()&&l.manualControl->count()==4);
        l.selectDevice("A");l.selectTask(Controls);assert(!l.now().running);l.start->click();flush();
        assert(l.manualControl->count()==10&&selected()==2);
        l.resize(880,610);l.foldSidebar(true);flush();snap("buttons-compact");
        assert(l.panelScroll->horizontalScrollBar()->maximum()==0&&l.manualGood->isVisible());
    }
    qInfo()<<"PASS 8-to-10 keys, sequential works/fault, undo, dials, pen and eraser, reports, modes, device isolation and RTL";
}
