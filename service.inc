S safeId(S id)const{return QRegularExpression("^[0-9]{1,41}$").match(id).hasMatch()?id:S();}
S localSnapshot(S kind,S id)const{
    if(safeId(id).isEmpty())return {};
    auto dir=path(kind);if(!QDir().mkpath(dir))return {};
    return dir+"/"+id+".json";
}
void dropDraft(S id)const {
    if(id.isEmpty())return;
    auto file=localSnapshot("Drafts",id);
    if(!file.isEmpty())QFile::remove(file);
}
QTimer safetySave;
void checkpoint(){
    if(!pref.value("autoRecovery",true).toBool())return;
    for(auto i=sessions.begin();i!=sessions.end();++i){
        if(!i->dirty||i->id.isEmpty()||!devices.contains(i.key()))continue;
        auto o=snapshotFor(i.key());o["draft"]=true;
        if(o["result"]!="FAIL")o["result"]="REVIEW";
        auto file=localSnapshot("Drafts",i->id);
        if(file.isEmpty()||!put(file,o))logActivity(L("Recovery save failed","تعذر حفظ مسودة الاسترجاع"));
    }
}
void protectReport(const Obj &o){
    auto id=safeId(o.value("id").toString());if(id.isEmpty())return;
    dropDraft(id);
    if(pref.value("backupReports",true).toBool()){
        auto file=localSnapshot("Backups",id);
        if(file.isEmpty()||!put(file,QJsonDocument(o).toJson(QJsonDocument::Compact)))logActivity(L("Report backup failed","تعذر حفظ النسخة الاحتياطية"));
    }
}
void appendDrafts(QSet<S> &ids){
    QDir dir(path("Drafts"));
    for(auto file:dir.entryInfoList({"*.json"},QDir::Files|QDir::NoSymLinks)){
        auto obj=json(file.absoluteFilePath()).object();S id=safeId(obj.value("id").toString());
        if(id.isEmpty()||ids.contains(id)||!obj.value("draft").toBool()||id!=file.completeBaseName())continue;
        bool activeDraft=false;for(const auto &a:sessions)if(a.id==id)activeDraft=true;
        if(!activeDraft){ids.insert(id);records<<obj;}
    }
}
S photoHtml(QImage im,int w){
    if(im.isNull())return {};
    return "<img width='"+n(w)+"' height='"+n(qMax(1,int(double(w)*im.height()/im.width())))+"' src='data:image/png;base64,"+pngData(im)+"'>";
}
S serviceHeader(const Obj &o,bool customer){
    // Reprints use the current display identity. Saved evidence remains unchanged.
    const auto stamp=branding::company.isEmpty()?S("PenLab"):escape(branding::company);
    const auto product=branding::company.isEmpty()?S():S("PenLab   ·   ");
    S qr=pref.value("qr",true).toBool()?photoHtml(serviceExport::code(o.value("id").toString()),88):S();
    return "<table width='96%' cellpadding='6'><tr><td valign='middle'>"+photoHtml(windowIcon().pixmap(80,80).toImage(),40)+
        " <b style='font-size:19pt'>"+stamp+"</b><br>"+product+
        (customer?L("Customer report","تقرير العميل"):L("Technical inspection","تقرير الفحص الفني"))+
        "</td><td align='right'>"+qr+"</td></tr></table><hr>";
}
S serviceBody(const Obj &o,bool customer,bool print){
    auto s=o.value("service").toObject();auto e=o.value("evidence").toObject();
    const S heading=print?"#353961":teal();
    S html;
    auto item=[&](S key,S name){
        auto value=s.value(key).toString().trimmed();if(!value.isEmpty())html+="<p><b>"+name+"</b>  "+escape(value)+"</p>";
    };
    if(o.value("draft").toBool())html+="<p><b>"+L("Recovery draft · incomplete","مسودة استرجاع · فحص غير مكتمل")+"</b></p>";
    item("case",L("Ticket","رقم الطلب"));item("technician",L("Technician","الفني"));
    item("labelSerial",L("Printed serial","سيريال الملصق"));item("complaint",L("Complaint","الشكوى"));
    item("action",L("Recommended action","الإجراء المقترح"));
    for(bool pen:{false,true}){
        auto marks=o.value(pen?"manualPen":"manualControls").toArray();
        if(marks.isEmpty()&&(pen||!o["manualLayoutChanged"].toBool()))continue;
        QStringList good,bad;
        for(auto v:marks){
            const auto mark=v.toObject();const int id=mark["id"].toInt(-1);
            if(pen?(id<0||id>4):!((id>=1&&id<=64)||(id>=101&&id<=116)||(id>=201&&id<=216)))continue;
            const S name=pen?penCaption(id):controlCaption(id);
            if(mark["status"]=="fault")bad<<name;
            else if(mark["status"]=="works")good<<name;
        }
        html+="<h3>"+(pen?L("Pen · manual check","القلم · التأكيد اليدوي"):L("Tablet · manual check","الجهاز · التأكيد اليدوي"))+"</h3>";
        if(!pen&&o.contains("manualKeyCount")){
            html+="<p>"+L("Keys   ","الأزرار   ")+n(o["manualKeyCount"].toInt())+
                L("   ·   Dials   ","   ·   البكرات   ")+n(o["manualDialCount"].toInt())+"</p>";
            if(o["manualLayoutChanged"].toBool())html+="<p>"+L("The physical count differs from the catalog.","العدد الفعلي مختلف عن الكتالوج.")+"</p>";
        }
        if(!good.isEmpty())html+="<p><b>"+L("Manual · works","سليم بتأكيد يدوي")+"</b>  "+good.join("  ·  ")+"</p>";
        if(!bad.isEmpty())html+="<p><b>"+L("Manual · fault","عطل بتأكيد يدوي")+"</b>  "+bad.join("  ·  ")+"</p>";
    }
    if(!customer)item("notes",L("Technician notes","ملاحظات الفني"));
    if(!customer&&!o["findings"].toArray().isEmpty()&&pref.value("includeFindings",true).toBool()){
        html+="<h3 style='color:"+heading+"'>"+L("Diagnostic evidence","ملاحظات التشخيص")+"</h3>";
        for(auto finding:o["findings"].toArray()){
            auto f=finding.toObject();html+="<p><b>"+escape(f.value("title").toString())+"</b>   ·   "+inspection::confidence(f["level"].toInt())+
                "<br>"+escape(f["reason"].toString())+"<br>"+escape(f["next"].toString())+"</p>";
        }
    }
    auto runs=e["exercises"].toObject();
    if(!customer&&!runs.isEmpty()){
        html+="<h3>"+L("Advanced tests","الاختبارات المتقدمة")+"</h3>";
        for(auto k:runs.keys()){
            auto t=runs[k].toObject();
            html+="<p><b>"+inspection::name(t["test"].toInt(-1))+"</b>   "+n(t["value"].toInt())+" / "+n(t["goal"].toInt())+
                L("   ·   Flags  ","   ·   ملاحظات  ")+n(t["alerts"].toInt())+"</p>";
        }
    }
    if(!customer&&pref.value("reportHeat",true).toBool())for(auto key:{S("tablet"),S("canvas")}){
        Arr cells=e.value(key).toArray();if(cells.isEmpty())continue;
        QImage picture(720,430,QImage::Format_RGB32);picture.fill(QColor(print?"#ffffff":card()));
        QPainter painter(&picture);inspection::Grid(cells).paint(painter,picture.rect());painter.end();
        html+="<h3>"+(key=="tablet"?L("Tablet surface","سطح التابلت"):L("Drawing window","نافذة الرسم"))+"</h3>"+
          photoHtml(picture,print?345:290)+"<p>"+L("Gray · untested    Green · observed    Amber · review    Red · repeated",
          "رمادي غير مفحوصة   •   أخضر مرصودة   •   برتقالي للمراجعة   •   أحمر متكررة")+"</p>";
    }
    if(!customer&&pref.value("reportPhotos",true).toBool())for(auto key:{S("before"),S("after")}){
        auto im=readSavedInk(s[key].toString());if(im.isNull())continue;
        html+="<h3>"+(key=="before"?L("Before repair","قبل الصيانة"):L("After repair","بعد الصيانة"))+"</h3>"+photoHtml(im,260);
    }
    return html;
}
S customerReport(const Obj &o){
    S title=escape(o.value("model").toString());
    return "<div dir='"+S(ar?"rtl":"ltr")+"'>"+serviceHeader(o,true)+"<h2>"+title+"</h2><p>"+
        escape(o["date"].toString())+"   #"+escape(o["id"].toVariant().toString())+
        "</p><h3>"+reportState(o["result"].toString())+"</h3>"+serviceBody(o,true,true)+stepSummary(o,true)+
        "<p>"+L("Results apply only to the checks recorded above.","النتيجة تخص الاختبارات المسجلة في التقرير بس.")+"</p></div>";
}
bool writeServicePdf(const S &name,const Obj &o,bool customer){
    QSaveFile f(name);if(!f.open(QFile::WriteOnly))return false;
    {
        QPdfWriter pdf(&f);pdf.setResolution(144);pdf.setPageSize(QPageSize(QPageSize::A4));
        pdf.setTitle(branding::title());
        QTextDocument doc;doc.setDefaultFont(QFont(ar?"Noto Sans Arabic":"Inter",10));
        doc.setHtml(customer?customerReport(o):formatReport(o,true));doc.print(&pdf);
    }
    return f.commit();
}
void followUp(Obj o){
    if(o.isEmpty()||!devices.contains(active)){info(this,L("Select a connected tablet first.","اختار تابلت متصل الأول."));return;}
    if(o["model"].toString()!=model().name){info(this,L("Select the same model first.","اختار نفس الموديل الأول."));return;}
    auto serial=o["service"].toObject()["labelSerial"].toString();
    if(serial.isEmpty())serial=o["serial"].toString();
    const S key=active;
    if(!ask(this,L("Check the physical label first. Carry over the case and resume at the next outstanding test? Previous readings stay in the original report.  ",
        "راجع الملصق الأول. تكمّل من أول اختبار ناقص بنفس بيانات الصيانة؟ القراءات السابقة هتفضل في التقرير الأصلي.  ")+serial))return;
    if(key!=active||!resetSession()||key!=active)return;
    auto &a=now();a.service=o["service"].toObject();a.service["previousId"]=o["id"];
    a.service.remove("after");a.serial=str(a.identity.serial);
    a.profile=qBound(0,o["profile"].toInt(),5);fillTasks();go(0);
    for(auto entry:o["steps"].toArray()){
        auto step=entry.toObject();int i=step["task"].toInt(-1);
        if(step["shown"].toBool()&&!step["complete"].toBool()&&i>=0&&i<Count&&Session::applicable(i,model())){
            selectTask(i);break;
        }
    }
}
void historyTools(QBoxLayout *b){
    auto more=btn(L("More","المزيد"),[]{});
    auto menu=new QMenu(more);more->setMenu(menu);
    auto action=[&](S text,std::function<void()> f){menu->addAction(text,more,f);};
    action(L("Customer PDF","تقرير العميل PDF"),[this]{pdf(true);});
    action(L("Preview customer report","معاينة تقرير العميل"),[this]{auto o=selectedReport();if(!o.isEmpty())reportView->setHtml(customerReport(o));});
    action(L("Continue inspection","استكمال الفحص"),[this]{followUp(selectedReport());});
    action(L("Show matching records","عرض الفحوصات المرتبطة"),[this]{
        auto o=selectedReport();auto s=o["service"].toObject();S key=s["case"].toString();
        if(key.isEmpty())key=s["labelSerial"].toString();
        if(key.isEmpty()){info(this,L("Use a ticket or a serial read from the label.","استخدم رقم الطلب أو سيريال الملصق الأول."));return;}
        historyStatus->setCurrentIndex(0);historyPeriod->setCurrentIndex(0);historySearch->setText(key);
    });
    menu->addSeparator();
    for(int i:{0,1,2})action(QStringList{L("Export Excel","تصدير Excel"),L("Export CSV","تصدير CSV"),L("Back up visible records","نسخ التقارير الظاهرة")}[i],[this,i]{
        QVector<Obj> selected;
        for(int j=0;j<past->count();j++)selected<<records.value(past->item(j)->data(Qt::UserRole).toInt());
        if(selected.isEmpty())return;
        S ext=QStringList{"xlsx","csv","jsonl"}[i];S f=QFileDialog::getSaveFileName(this,"","PenLab."+ext,"*."+ext);
        if(f.isEmpty())return;
        QByteArray data;
        if(i<2)data=serviceExport::sheet(selected,i==0,branding::company);
        else for(auto o:selected)data+=QJsonDocument(o).toJson(QJsonDocument::Compact)+"\n";
        if(!put(f,data))info(this,L("Export failed","تعذّر التصدير"));
    });
    action(L("Restore backup","استرجاع نسخة احتياطية"),[this]{
        auto paths=QFileDialog::getOpenFileNames(this,"",path("Backups"),"PenLab (*.json *.jsonl)");
        if(paths.isEmpty())return;
        QSet<S> ids;for(auto report:records)ids<<report["id"].toString();
        int added=0;
        for(auto file:paths){
            QFile f(file);if(!f.open(QFile::ReadOnly))continue;
            while(!f.atEnd()){
                auto line=f.readLine(4500000);if(!line.endsWith('\n')&&!f.atEnd())break;
                auto o=normalizeReport(QJsonDocument::fromJson(line).object());auto id=safeId(o["id"].toString());
                if(id.isEmpty()||ids.contains(id)||o["pendingWrite"].toBool())continue;
                if(!appendReport(o,true)){info(this,L("Restore stopped. Check the history folder.","الاسترجاع اتوقف. راجع مجلد السجل."));history();return;}
                ids<<id;++added;
            }
        }
        history();info(this,L("New records restored   ","تم استرجاع تقارير جديدة   ")+n(added));
    });
    b->addWidget(more);
}
