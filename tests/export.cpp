#include "../core.h"
#include "../service_export.h"
#include <cassert>
int main(int argc,char **argv){
    QApplication app(argc,argv);
    QTemporaryDir tmp;auto dir=qEnvironmentVariable("EXPORT_TEST",tmp.path());
    assert(serviceExport::code("legacy").isNull());
    auto qr=serviceExport::code("261225134512073321");assert(!qr.isNull());
    assert(qr.save(dir+"/qr.png"));
    Obj o{{"id","261225134512073321"},{"model","قلم Example & Co."},{"service",Obj{{"complaint","=1+1"}}}};
    auto sheet=serviceExport::sheet({o},true);
    auto csv=serviceExport::sheet({o},false);
    assert(csv.contains("'=1+1")&&sheet.startsWith("PK"));
    assert(put(dir+"/sheet.xlsx",sheet));
    qInfo()<<"PASS exports, long IDs, CSV formula handling";
}
