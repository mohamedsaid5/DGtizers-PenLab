#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#define main penlab_product_main
#include "../main.cpp"
#undef main

// Inspect the first frame users can see, including the synchronous Qt signals
// during a switch. Checking only the settled widgets would miss a brief grid.
struct ExerciseFrames final: QObject {
    Lab &l;
    int expected=-1,shown=0,revealed=0,painted=0;
    explicit ExerciseFrames(Lab &lab):l(lab){
        l.canvas->installEventFilter(this);
        l.tasks->installEventFilter(this);
        l.density->installEventFilter(this);
        connect(l.stack,&QStackedWidget::currentChanged,this,[this](int index){
            if(index==0&&expected>=0){++revealed;verify();}
        });
    }
    void verify(){
        auto &s=l.now();
        if(!l.trialTitle->text().contains(inspection::name(expected))||
           l.graph->amount!=s.probe.trial.pct()||l.trialPercent->value()!=s.probe.trial.pct())
            qWarning()<<"Exercise mismatch"<<expected<<l.trialTitle->text()<<l.bar->value()<<l.trialPercent->value()<<l.graph->amount<<shown<<revealed<<painted;
        assert(s.probe.trial.id==expected&&s.task==inspection::target(expected));
        assert(l.tasks->isHidden()&&l.density->isHidden());
        assert(!l.trialRow->isHidden()&&!l.advancedList->isHidden());
        assert(l.advancedList->currentRow()==expected);
        assert(l.profilePicker->currentIndex()==9&&l.profilePicker->currentText()==inspection::name(expected));
        assert(l.taskTitle->text()==inspection::name(expected));
        assert(l.trialTitle->text().contains(inspection::name(expected)));
        assert(l.instruction->text()==inspection::lesson(expected));
        assert(l.bar->accessibleName()==inspection::name(expected));
        assert(l.bar->value()==s.probe.trial.pct()&&l.trialPercent->value()==s.probe.trial.pct());
        assert(l.graph->amount==s.probe.trial.pct());
    }
    bool eventFilter(QObject *obj,QEvent *e)override{
        if(expected>=0&&(e->type()==QEvent::Show||e->type()==QEvent::Paint)){
            assert(obj==l.canvas);
            if(e->type()==QEvent::Show)++shown;else ++painted;
            verify();
        }
        return false;
    }
};

int main(int argc,char **argv){
    QApplication app(argc,argv);app.setStyle("Fusion");demo=true;
    QTemporaryDir tmp;assert(tmp.isValid());storeDir=tmp.path();assets="assets";
    Lab l;l.rescan.stop();l.resize(1366,806);l.show();l.activateWindow();
    auto flush=[](){for(int i=0;i<5;i++)qApp->processEvents();};
    Device d;d.key=L"tablet";d.vidpid=L"28BD:0918";d.name=L"XPPen Star G960S Plus";
    d.candidate=d.ink=d.usb=d.pen=d.direct=true;
    l.devices["tablet"]=d;l.populate();flush();
    auto &s=l.now();
    l.chooseProfile(1);assert(l.tasks->item(Coverage)->isHidden()&&!s.running);
    auto last=l.pref.value("lastTask");
    l.openDiagnostics(3);flush();
    ExerciseFrames frames(l);
    QPushButton *start=nullptr;
    for(auto b:l.diagnosticBody->findChildren<QPushButton*>())
        if(b->property("exerciseId").isValid()&&b->property("exerciseId").toInt()==inspection::Edge)start=b;
    assert(start&&start->isEnabled());
    frames.expected=inspection::Edge;
    start->click();flush();frames.verify();
    assert(frames.shown>=1&&frames.revealed==1&&frames.painted>=1&&s.running);
    assert(s.profile==1&&l.pref.value("lastTask")==last);
    Event pen;pen.pen=pen.contact=true;pen.time=100;pen.value=300;pen.maximum=8191;
    s.record(pen,.01,.4,true);l.refreshMetrics();flush();frames.verify();
    assert(s.gridHits().isEmpty()&&l.bar->value()==25);

    // Test all the direct list switches, including several sharing one source.
    for(int id=0;id<inspection::Exercises;++id){
        if(!l.exerciseAvailable(id,l.model()))continue;
        frames.expected=id;
        l.advancedList->setCurrentRow(id);flush();frames.verify();
        assert(s.profile==1&&l.pref.value("lastTask")==last);
    }
    assert(s.probe.runs.value(inspection::Edge)["value"].toInt()==1);
    l.howTo->click();flush();frames.verify();
    l.openDiagnostics(3);flush();
    frames.expected=inspection::Edge;
    l.launch(Coverage,inspection::Edge);flush();frames.verify();
    assert(frames.revealed==2&&frames.shown>=2);
    assert(l.instruction->isVisible()&&l.instruction->text()==inspection::lesson(inspection::Edge));
    frames.expected=-1;l.allSwitch->click();flush();
    assert(s.probe.trial.id<0&&l.tasks->isVisible()&&l.density->isVisible());
    // Opening the advanced category previews an exercise, preserving the
    // ordinary profile, running state and hidden-grid preference.
    l.start->click();l.basicSwitch->click();flush();
    assert(!s.running&&!l.pref.value("showAll").toBool());
    frames.expected=inspection::Activation;
    l.chooseProfile(9);flush();frames.verify();
    assert(!s.running&&!l.pref.value("showAll").toBool());
    assert(l.tips->text()==inspection::prepare(inspection::Activation));
    qInfo()<<"PASS atomic exercise reveal, live guide, independent profile and progress, shared input routes";
}
