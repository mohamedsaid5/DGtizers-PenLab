#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#define main penlab_product_main
#include "../main.cpp"
#undef main

int main(int argc,char **argv){
    QApplication app(argc,argv);app.setStyle("Fusion");demo=true;
    QTemporaryDir temp;assert(temp.isValid());assets=QDir::currentPath()+"/assets";
    const S local=temp.path()+"/PenLab Beta",prior=temp.path()+"/"+branding::previousPublisher()+"/PenLab Beta";
    assert(branding::dataDirectory(local)==local);
    assert(QDir().mkpath(prior)&&branding::dataDirectory(local)==prior);
    assert(QDir().mkpath(local)&&branding::dataDirectory(local)==local);
    storeDir=local;
    Lab w;w.rescan.stop();w.resize(1200,790);w.show();w.foldSidebar(false);
    auto flush=[](){for(int j=0;j<4;++j)qApp->processEvents();};
    auto apply=[&](const S &name){
        w.go(5);flush();
        auto settings=w.stack->currentWidget();
        auto editor=settings->findChild<QLineEdit*>("pref_serviceBrand");assert(editor);
        auto previous=w.windowTitle();editor->setText(name);assert(previous==w.windowTitle());
        auto applyButton=settings->findChild<QPushButton*>("primary");assert(applyButton);
        applyButton->click();flush();
        assert(w.pref.value("serviceBrand").toString()==branding::clean(name));
    };
    assert(!w.windowTitle().contains(branding::previousPublisher()));
    assert(w.companyCaption->isHidden()&&!w.snapshot().contains("company"));
    assert(!w.usb.report().contains("company")&&!w.usb.watch.report().contains("company"));
    const S first="Fix <Lab> & Co";
    apply("   "+first+"  ");
    assert(branding::company==first&&w.windowTitle().contains(first));
    assert(!w.companyCaption->isHidden()&&w.companyCaption->accessibleName()==first);
    auto o=w.snapshot();assert(o["company"]==first);
    assert(w.usb.report()["company"]==first&&w.usb.readable().contains(first));
    assert(w.usb.watch.report()["company"]==first);
    assert(w.customerReport(o).contains(escape(first))&&w.formatReport(o,true).contains(escape(first)));
    assert(w.formatReport(o).contains(escape(first))&&!w.formatReport(o).contains(first));
    assert(w.writeServicePdf(temp.path()+"/customer.pdf",o,true));
    assert(w.writeServicePdf(temp.path()+"/technical.pdf",o,false));
    auto sheet=serviceExport::sheet({o},true,first);
    assert(sheet.contains("A1:P2")&&sheet.contains(escape(first).toUtf8()));
    auto csv=serviceExport::sheet({o},false,"=1+1");assert(csv.contains("'=1+1"));
    w.pref.setValue("ar",true);w.rebuild();flush();
    const S second="ورشة صيانة";
    apply(second);
    assert(w.windowTitle().contains(second)&&w.companyCaption->accessibleName()==second);
    assert(w.formatReport(o).contains(second)&&!w.customerReport(o).contains(escape(first)));
    assert(o["company"]==first&&w.snapshot()["company"]==second);
    w.foldSidebar(true);assert(w.companyCaption->isHidden());
    w.foldSidebar(false);assert(!w.companyCaption->isHidden());
    apply("  ");
    assert(branding::company.isEmpty()&&w.companyCaption->isHidden());
    assert(!w.windowTitle().contains(second)&&!w.snapshot().contains("company"));
    assert(!w.customerReport(o).contains(second)&&!w.customerReport(o).contains(escape(first)));
    assert(!w.usb.report().contains("company")&&!w.usb.watch.report().contains("company"));
    assert(storeDir==local);
    qInfo()<<"PASS optional company, live identity, print and exports, reset, legacy data directory";
}
