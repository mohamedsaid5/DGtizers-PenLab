// Product illustrations are bundled references. Never include uploaded workshop
// photos or technician-only notes on a customer's copy.
S caseCard(const Obj &o,bool print){
    const auto service=o.value("service").toObject();
    int id=o.value("referenceId").toInt(-1);
    if(id<0)for(const auto &m:cat.list)if(m.name==o["model"].toString()&&m.code==o["code"].toString()){id=m.id;break;}
    S photo;
    if(id>=0&&id<238&&cat.get(id).name==o["model"].toString()&&pref.value("reportModelPhoto",true).toBool()){
        auto im=artwork(catalogPhoto(id),480,false,{320,240}).toImage();
        if(!im.isNull())photo=photoHtml(im,108);
    }
    auto result=o["result"].toString();
    auto shade=result=="PASS"?S("#126747"):result=="FAIL"?S("#a62937"):S("#855211");
    S status=(result=="PASS"?S("✓  "):result=="FAIL"?S("×  "):S("!  "))+escape(reportState(result));
    auto complaint=service["complaint"].toString().trimmed();
    auto next=service["action"].toString().trimmed();
    if(next.isEmpty()){
        if(o["usbReview"].toBool())next=L("Repeat the USB check with a known-good data cable and a second port.","أعد فحص الاتصال بكابل بيانات سليم ومنفذ تاني.");
        else if(result=="FAIL")next=L("Confirm the recorded fault with a reference pen or controller before replacing parts.","أكّد العطل المُسجّل بقلم أو وحدة تحكم سليمة قبل تغيير القطع.");
        else if(result=="PASS")next=L("Keep this report as a reference if the symptom returns.","احتفظ بالتقرير للمقارنة لو المشكلة ظهرت تاني.");
        else next=L("Complete the missing checks and review the flagged readings.","أكمل الاختبارات الناقصة وراجع القراءات اللي عليها تنبيه.");
    }
    if(complaint.isEmpty())complaint=L("No complaint entered","لم تُسجّل شكوى");
    const bool night=dark&&!print;
    if(night)shade=result=="PASS"?successInk():result=="FAIL"?S("#ffaaa1"):alert();
    S html="<table width='98%' bgcolor='"+S(night?"#233440":"#edf4f6")+"' cellspacing='0' cellpadding='10'><tr>";
    if(!photo.isEmpty())html+="<td width='128' align='center' valign='middle'>"+photo+"<br><span style='font-size:8pt;color:"+S(night?"#bbd1df":"#485b69")+"'>"+L("Reference photo","صورة مرجعية")+"</span></td>";
    html+="<td valign='middle' style='color:"+S(night?"#edf6fa":"#162833")+"'><b style='color:"+shade+"'>"+status+"</b><p><b>"+
        L("Complaint","الشكوى")+"</b> &nbsp; "+escape(complaint)+"</p><p><b>"+L("Recommended action","الإجراء المقترح")+
        "</b> &nbsp; "+escape(next)+"</p></td></tr></table>";
    return html;
}
