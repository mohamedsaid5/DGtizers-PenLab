// V18 stores name/max/maxTilt, 48 ASCII flags, per-wheel masks, and a small
// base64 drawing. Keep both the previous files and the new measurements readable.
Obj normalizeReport(Obj o) const {
    auto copy=[&](const char *target,const char *source){
        if(!o.contains(target) && o.contains(source))o[target]=o.value(source);
    };
    copy("model","name");copy("maximum","max");copy("tilt","maxTilt");
    if(!o.contains("dials") && o.contains("dial1"))
        o["dials"]=Arr{o.value("dial1"),o.value("dial2"),o.value("dial3")};
    if(o.value("grid").isArray()){
        S text;
        for(auto v:o.value("grid").toArray())text+=v.toBool()?'1':'0';
        o["grid"]=text;
    }
    if(!o.contains("model") || !o.contains("date"))return {};
    return o;
}
S pngData(const QImage &image) const {
    QByteArray data;
    QBuffer buffer(&data);
    if(!buffer.open(QIODevice::WriteOnly) || !image.save(&buffer,"PNG"))return {};
    return S::fromLatin1(data.toBase64());
}
S strokeImage(const QVector<Point> &points) const {
    if(points.isEmpty())return {};
    QImage paper(960,380,QImage::Format_ARGB32_Premultiplied);
    paper.fill(Qt::transparent);
    QPainter p(&paper);
    p.setRenderHint(QPainter::Antialiasing);
    QPointF last;
    const int brush=qBound(1,pref.value("brush",6).toInt(),36);
    for(auto &sample:points){
        const QPointF current(sample.x*959,sample.y*379);
        const double width=sample.erase?30.:.8+(brush-.8)*qBound(0.,sample.p,1.);
        p.setCompositionMode(sample.erase?QPainter::CompositionMode_Clear:QPainter::CompositionMode_SourceOver);
        p.setPen(QPen(QColor("#182b33"),width,Qt::SolidLine,Qt::RoundCap,Qt::RoundJoin));
        if(sample.start || last==current)p.drawPoint(current);else p.drawLine(last,current);
        last=current;
    }
    p.setCompositionMode(QPainter::CompositionMode_DestinationOver);
    p.fillRect(paper.rect(),QColor("#f3f8fa"));
    p.end();
    return pngData(paper);
}
QImage readSavedInk(const S &encoded) const {
    if(encoded.isEmpty() || encoded.size()>3000000)return {};
    QByteArray data=QByteArray::fromBase64(encoded.toLatin1());
    QBuffer buffer(&data);
    if(!buffer.open(QIODevice::ReadOnly))return {};
    QImageReader reader(&buffer);
    auto type=reader.format().toLower();
    if(type!="jpeg" && type!="png" && type!="jpg")return {};
    QSize sz=reader.size();
    if(sz.isEmpty() || sz.width()>4096 || sz.height()>4096)return {};
    if(sz.width()>960 || sz.height()>380)reader.setScaledSize(sz.scaled(960,380,Qt::KeepAspectRatio));
    return reader.read();
}
S reportPictures(const Obj &o) const {
    S markup;
    auto add=[&](QImage image,int width) {
        if(image.isNull())return;
        auto data=pngData(image);
        if(data.isEmpty())return;
        markup+="<p><img width='"+n(width)+"' height='"+n(qRound(double(width)*image.height()/image.width()))+
                "' src='data:image/png;base64,"+data+"'></p>";
    };
    S grid=o.value("grid").toString();
    Arr values=o.value("curve").toArray();
    if(grid.size()==48 || !values.isEmpty()){
        Arr chart;
        double peak=0;
        for(auto x:values)peak=qMax(peak,x.toDouble());
        // Early beta snapshots stored fractions, while 18 stores per-mille display samples.
        bool fractions=!o.contains("name") && peak<=1;
        for(int i=0;i<values.size()&&i<2048;i++)
            chart.append(qRound(qBound(0.,values[i].toDouble()*(fractions?1000.:1.),1000.)));
        QImage graphs(816,990,QImage::Format_ARGB32_Premultiplied);
        graphs.fill(Qt::white);
        QPainter p(&graphs);
        p.setRenderHint(QPainter::Antialiasing);
        penlab18::visuals::drawReportCharts(p,graphs.width(),chart,grid,false);
        p.end();
        if(!chart.isEmpty())add(graphs.copy(24,524,768,169),312);
        const S detail=o.value("coverageBitmap").toString();
        if(detail.size()==192||detail.size()==768){
            const int cols=detail.size()==192?16:32, pitch=640/cols;
            QImage map(640,480,QImage::Format_RGB32);map.fill(Qt::white);
            QPainter cells(&map);
            for(int i=0;i<detail.size();++i)
                cells.fillRect(QRect((i%cols)*pitch,(i/cols)*pitch,pitch-2,pitch-2),
                               QColor(detail.at(i)=='1'?"#5059b9":"#e2e9ed"));
            cells.end();add(map,304);
        }else if(grid.size()==48 && (grid.contains('1') || o.value("coverageSource").toString()!="none"))
            add(graphs.copy(24,728,310,240),155);
    }
    auto ink=readSavedInk(o.value("ink").toString());
    if(!ink.isNull()){
        int task=o.value("inkStep").toInt(o.value("activeStep").toInt(-1));
        if(task>=0 && task<Count)markup+="<h4>"+L("Stroke sample","عينة رسم")+"   ·   "+escape(taskName(task))+"</h4>";
        add(ink,312);
    }
    return markup;
}
Obj snapshot() {return snapshotFor(active);}
Obj snapshotFor(const S &key) {
    auto &a = sessions[key];
    auto m = a.penModel(cat.get(a.model));
    auto d = devices.value(key, a.identity);
    S sn = a.serial.isEmpty() ? str(d.serial) : a.serial;
    Obj o{{"id", a.id},
          {"date", QDateTime::currentDateTime().toString("yyyy-MM-dd HH:mm:ss")},
          {"serial", sn},
          {"serialSource", !a.serial.isEmpty() ? "Manual" : d.serial.empty() ? "" : !d.hidSerial.empty() ? "HID?" : "USB?"},
          {"serialConflict", !d.hidSerial.empty() && !d.usbSerial.empty() && d.hidSerial!=d.usbSerial},
          {"verified", false},
          {"referenceId",m.id},{"model", m.id < 0 ? str(d.name) : m.name},
          {"usb", str(d.vidpid)},
          {"driver", str(d.driver)},{"driverProvider",str(d.driverProvider)},{"driverVersion",str(d.driverVersion)},
          {"driverDate",str(d.driverDate)},{"driverService",str(d.driverService)},
          {"padFunction",!a.applicable(Controls,m)?"NA":a.controlsPassed(m)?"PASS":"REVIEW"},
          {"layoutReview",m.position()?a.panel.code():S("unavailable")},{"mirrorEvents",a.echo.suppressed},
          {"firmware", str(d.firmware)},
          {"battery", a.battery},
          {"code", m.code},
          {"result", a.result(m,needsUsbReview(a,key))},
          {"reason", a.note},
          {"samples", a.samples},
          {"buttons", a.up.size()},
          {"penTapZonesTouched",a.tapped.size()},
          {"source", a.source},
          {"ratedLevels", m.rated},
          {"rawPressure", a.rawPressure},
          {"change", a.hasChange?QJsonValue(double(a.change)):QJsonValue()},
          {"current",a.current},
          {"sdkTransitions",a.sdkTransitions},{"unplaced",a.unplaced},{"hardwareTransitions",a.hardwareTransitions},
          {"shortcutTransitions",a.shortcutTransitions},{"lastHardware",a.lastHardware},
          {"map",m.map["code"]},
          {"profilePressureMax",d.profilePressureMax},
          {"pointerPressureMax",d.pointerPressureMax},
          {"pressureMax",d.pressureMax},
          {"maximum", a.max},
          {"minimum", a.low},
          {"peak", a.peak},
          {"first", a.first},
          {"distinctPressure", a.values.size()},
          {"coverage", a.cells.size()},
          {"tabletGridHits",a.physicalHits()},{"tabletEdges",a.physicalEdges.size()},
          {"tabletVerified",a.physicalCoverage()},
          {"coverageSource", a.coverageSource<0 ? "none" : a.rawArea ? "HID" : "Screen"},
          {"edges", a.edges.size()},
          {"fineCoverage", a.fine.size()},
          {"gridSize",a.gridSize()}, {"gridCovered",a.gridHits().size()},
          {"tipSeen",a.tipSeen},{"side3",a.side3},{"eraseModeSeen",a.eraseModeSeen},
          {"penSides",m.penSides()},{"penTail",m.hasTail()},{"penChoice",m.customPen()},
          {"noTail",m.knownPen()&&!m.hasTail()},{"layoutKnown",m.knownPen()},{"thirdSwitch",m.thirdSwitch()},
          {"strokesStarted",a.strokesStarted},{"continuousStroke",a.drawComplete},
          {"repeatMisses", a.repeat()},
          {"tilt", a.tilt},
          {"gaps", a.gaps},
          {"maxDelay", a.delay},
          {"rate", a.rate()},
          {"jitter", a.jitterN >= 2 ? num(a.jitter(), 3) + "%" : na()},
          {"side1", a.side},
          {"side2", a.side2},
          {"eraser", a.eraser},
          {"lift", a.zero},
          {"touch", a.maxTouches},
          {"palmOverlap", a.overlap},
          {"hover", a.hover},
          {"stressSec", int(a.stress / 1000)},
          {"held", a.down.size()},
          {"bounce", a.pulses},
          {"sourceURL", m.url},
          {"revisionNote", m.spec["note"]},
          {"parallax", a.parallax},
          {"signal", a.shortcutOnly()||a.lastSignalMapped?a.signalText():a.lastSignal}};
    for (int i = 0; i < 2; i++)
        o["rms" + n(i)] = a.lineN[i] ? num(100 * sqrt(a.error[i] / a.lineN[i]), 3) + "%" : na();
    Arr steps;
    for(int i=0;i<Count;i++){
        bool completed=a.complete(i,m);
        bool check=a.manualReview(i,m)||(i==Controls && ((completed && !a.controlsPassed(m)) || a.unplaced>0 || !a.down.isEmpty())) ||
                   (i==PenKeys && (!m.knownPen() || a.penMismatch(m) || (a.eraseModeSeen&&m.penTarget(2)&&!a.side2))) ||
                   (i==Dropouts && a.continuity.hasData() && (!a.continuity.done() || a.continuity.flagged())) ||
                   (i==Palm && a.palmReviewed && a.palmStray) ||
                   (i==Coverage && completed && !a.physicalCoverage()) ||
                   (i==Pressure && completed && (!a.rawPressure || (m.rated>0 && a.max-a.low+1!=m.rated)));
        steps.append(Obj{{"task",i},{"applicable",a.applicable(i,m)},{"shown",simpleMode?quickTask(i):profileTask(a,m,i,pref.value("showAll",true).toBool())},
                         {"progress",qBound(0,a.progress(i,m),100)},{"complete",completed},{"review",check},
                         {"manualComplete",a.manualDone(i,m)},{"manualFault",a.markedFault(i)}});
    }
    if(usb.belongsTo(key) && usb.revision>a.usbRevisionAtReset){
        o["usbCheck"]=usb.report();
        o["usbReview"]=needsUsbReview(a,key);
    }
    if(a.continuity.hasData())o["continuity"]=a.continuity.report();
    o["evidence"]=a.probe.json();
    o["service"]=a.service;o["profile"]=a.profile;
    Arr reasons;
    for(auto &finding:inspection::analyze(a,m,needsUsbReview(a,key)))reasons<<finding.json();
    o["findings"]=reasons;
    o["steps"]=steps;
    o["activeStep"]=a.task;
    o["palmReviewed"]=a.palmReviewed;
    o["palmStray"]=a.palmReviewed ? QJsonValue(a.palmStray):QJsonValue();
    o["photoReviewed"]=a.photoReviewed;
    o["stressSamples"]=a.stressSamples;
    o["rateIntervals"]=a.rateIntervals;
    o["stepRate"]=a.stepRate();
    o["stepDelay"]=a.stepDelay;
    o["rateGaps"]=a.rateGaps;
    o["name"]=o.value("model");
    o["max"]=a.max;
    o["maxTilt"]=a.tilt;
    o["scope"]=m.remote()?"controller":"tablet";
    const bool useFreeDrawing=!a.savedDrawing.isEmpty() && a.task!=Draw;
    o["inkStep"]=useFreeDrawing?int(Draw):a.task;
    o["ink"]=strokeImage(useFreeDrawing?a.savedDrawing:a.strokes);
    S grid;
    Arr curve, buttons, dials;
    for (int i = 0; i < 48; i++)
        grid += a.cells.contains(i)?'1':'0';
    o["curveSource"]=a.curveTrace.isEmpty()?"session":"curve-test";
    for (double d : (a.curveTrace.isEmpty()?a.curve:a.curveTrace))
        curve << qRound(1000*qBound(0.,d,1.));
    auto directions=[&](int i){
        const int source=a.panel.rawAt(100+i);
        const int bits=a.dir.value(qAbs(source)-100);
        return source<0?((bits&1)<<1)|((bits&2)>>1):bits;
    };
    for(int i=1;i<=3;i++)o["dial"+n(i)]=directions(i);
    for (int i = 1; i <= qMin(64, m.keys); i++){
        const int source=a.panel.rawAt(i);
        buttons << (a.up.contains(source) ? 2 : a.seen.contains(source) ? 1 : 0);
    }
    for (int i = 1; i <= qMin(16, m.dials); i++)
        dials << directions(i);
    o["grid"] = grid;
    if(a.gridMode!=0 && a.coverageSource>=0){
        S bitmap;
        for(int cell=0;cell<a.gridSize();cell++)bitmap+=a.gridHits().contains(cell)?'1':'0';
        o["coverageBitmap"]=bitmap;
    }
    o["curve"] = curve;
    Arr marks;
    for(auto i=a.operatorMarks.cbegin();i!=a.operatorMarks.cend();++i)
        marks<<Obj{{"id",i.key()},{"status",i.value()>0?"works":"fault"},{"source","operator"}};
    o["manualControls"]=marks;
    o["manualKeyCount"]=a.keyCount(m);o["manualDialCount"]=a.dialCount(m);
    o["manualLayoutChanged"]=a.changedLayout(m);
    Arr penChecks;
    for(auto i=a.penMarks.cbegin();i!=a.penMarks.cend();++i)
        penChecks<<Obj{{"id",i.key()},{"status",i.value()>0?"works":"fault"},{"source","operator"}};
    o["manualPen"]=penChecks;
    o["keys"] = buttons;
    o["dials"] = dials;
    branding::stamp(o);
    return o;
}
// Keep measurements, dates and identifiers ordered correctly in RTL runs.
S measurement(S value) const {
    return ar ? S(QChar(0x202a))+value+QChar(0x202c) : value;
}
S stepDescription(Obj step) const {
    if(!step["applicable"].toBool())return L("Not applicable","لا ينطبق");
    if(step["manualFault"].toBool())return L("Manual fault","عطل يدوي");
    if(step["manualComplete"].toBool()&&!step["complete"].toBool())return L("Manual","تأكيد يدوي");
    if(step["review"].toBool())return L("Review","مراجعة");
    if(step["complete"].toBool())return L("Recorded","تم الرصد");
    int pct=step["progress"].toInt();
    return pct ? n(pct)+"%" : L("Pending","لم يكتمل");
}
S stepSummary(Obj o, bool print) const {
    Arr steps=o["steps"].toArray();
    if(steps.isEmpty())return {};
    int done=0, total=0;
    S rows; QStringList pending;
    for(auto item:steps) {
        Obj step=item.toObject();
        int i=step["task"].toInt(-1);
        if(i<0 || i>=Count || !step["shown"].toBool() || !step["applicable"].toBool())continue;
        ++total;done+=step["complete"].toBool();
        if(!step["review"].toBool() && !step["progress"].toInt() && !step["complete"].toBool()) {
            pending<<escape(taskName(i));continue;
        }
        auto shade=step["review"].toBool()?(print?"#85480F":alert()):
                     step["complete"].toBool()?(print?"#087956":successInk()):(print?"#536875":muted());
        const S mark=step["review"].toBool()?"!":step["complete"].toBool()?"✓":"–";
        rows+="<tr><td width='63%'><b style='color:"+S(shade)+"'>"+mark+"</b> &nbsp; "+escape(taskName(i))+"</td><td style='color:"+shade+"'>"+stepDescription(step)+"</td></tr>";
    }
    if(!total)return {};
    S summary="<h3>"+L("Steps recorded","خطوات مسجّلة")+" &nbsp; "+measurement(n(done)+" / "+n(total))+"</h3>";
    if(!rows.isEmpty())summary+="<table cellspacing='0' cellpadding='3' width='98%'>"+rows+"</table>";
    if(!pending.isEmpty())summary+="<p style='color:"+(print?S("#536875"):muted())+"'><b>"+L("Pending","لم يكتمل")+"</b> &nbsp; "+pending.join(" · ")+"</p>";
    return summary;
}
S formatReport(Obj o,bool print=false,bool includeSteps=true) {
    auto f = [&](S k) {
        if (o[k].isBool())
            return answer(o[k].toBool());
        S s = o[k].toVariant().toString();
        return s.isEmpty() || (s == "-1" && k!="change") ? na() : escape(s);
    };
    const S result=o.value("result").toString();
    S shade=result=="PASS" ? (print?"#087956":successInk()) : result=="FAIL" ? (print||!dark?"#a53333":"#ffaaa1"):
            result=="REVIEW" ? (print?"#85480f":alert()) : (print?"#536875":muted());
    S b="<div dir='"+S(ar?"rtl":"ltr")+"'><h2 style='margin:0'>"+f("model")+"</h2>"
        "<p style='margin:5px 0'><b style='color:"+shade+"'>"+escape(reportState(result))+
        "</b> &nbsp; "+measurement(f("date")+" &nbsp; #"+f("id"))+"</p>";
    if(!print&&includeSteps&&pref.value("historySummary",true).toBool()&&o["scope"].toString()!="controller"&&o["samples"].toInt()>0){
        b+="<table width='96%' bgcolor='"+bg()+"' cellspacing='0' cellpadding='9'><tr>";
        auto stat=[&](S caption,S key,S unit=""){
            auto value=o.value(key).toInt(-1);
            b+="<td width='25%'><span style='font-size:12px;color:"+muted()+"'>"+caption+
               "</span><br><b style='font-size:16px'>"+measurement(value<0?na():n(value)+unit)+"</b></td>";
        };
        stat(L("Peak","أعلى ضغط"),"peak");stat(L("Rate","المعدل"),"rate"," Hz");
        stat(L("Samples","العينات"),"samples");stat(L("Gaps","الفجوات"),"gaps");
        b+="</tr></table>";
    }
    if(print)b=serviceHeader(o,false)+b;
    else if(!branding::company.isEmpty())
        b="<p dir='"+S(ar?"rtl":"ltr")+"' style='color:"+teal()+"'><b>"+escape(branding::company)+"</b></p>"+b;
    b+=serviceBody(o,false,print);
    if(o.value("interrupted").toBool())
        b+="<p><b>"+L("Device disconnected","الجهاز اتفصل")+"</b> &nbsp; "+
           L("Measurements taken before disconnection. Start a fresh test after reconnecting.",
             "دي القراءات قبل الفصل. ابدأ فحص جديد بعد إعادة التوصيل.")+"</p>";
    if(o.value("pendingWrite").toBool())
        b+="<p><b>"+L("Not yet saved on disk. Retry from Test before closing.",
                     "لسه ما اتحفظش على الجهاز. أعد محاولة الحفظ من صفحة الفحص قبل الإغلاق.")+"</b></p>";
    if(!o.value("reason").toString().isEmpty())
        b+="<p style='color:"+shade+"'><b>"+L("Confirmed fault","عطل مؤكد")+"</b> &nbsp; "+f("reason")+"</p>";
    auto item = [&](S title, S val) {
        if(!val.contains(QRegularExpression("[\\x{0600}-\\x{06ff}]")))val=measurement(val);
        b += "<div style='margin:5px 0'><b>" + title + "</b> &nbsp; " + val + "</div>";
    };
    auto pair = [&](S a, S c) { return f(a) + "   /   " + f(c); };
    item(L("Serial · unverified", "سيريال غير مؤكد"), pair("serial", "serialSource"));
    if(o["serialConflict"].toBool())item(L("Serial warning","تنبيه السيريال"),
        L("Different USB and HID readings. Check the label.","اختلاف قراءتي USB وHID. راجع الملصق."));
    item(L("Device · Driver", "الجهاز · التعريف"), pair("usb", "driver") + " " + f("firmware"));
    if(!o.value("driverProvider").toString().isEmpty()||!o.value("driverVersion").toString().isEmpty())
        item(L("Provider · Version","المزوّد · الإصدار"),pair("driverProvider","driverVersion"));
    if(includeSteps)b+=stepSummary(o,print);
    if(o.value("scope").toString()!="controller"){
    b+="<h3>"+L("Pen & surface","القلم والسطح")+"</h3>";
    if(o.value("ratedLevels").toInt()>0)
        item(L("Reference levels", "المستويات المرجعية"), f("ratedLevels") +
             (o.value("revisionNote").toString().isEmpty()?S():"  "+f("revisionNote")));
    if(!o.value("source").toString().isEmpty())item(L("Pressure source", "مصدر الضغط"), f("source") + "   [" + f("minimum") + " … " + f("maximum") + "]");
    if(o.contains("rawPressure") && !o.value("source").toString().isEmpty() && !o["rawPressure"].toBool())
        b+="<p>"+L("Windows scales these readings. They do not measure the pen’s native resolution.",
                   "القراءات على مقياس ويندوز ولا تقيس عدد مستويات القلم الفعلية.")+"</p>";
    if(o.value("current").toInt(-1)>=0)
        item(L("Current pressure   /   Change","الضغط الحالي   /   التغيّر"),pair("current","change"));
    item(L("First   /   Peak", "أول قراءة   /   أقصى قراءة"), pair("first", "peak"));
    item(L("Distinct values   /   Samples", "قراءات مختلفة   /   العينات"), pair("distinctPressure", "samples"));
    item(L("Rate   /   Gaps   /   Delay", "المعدل   /   الفجوات   /   التأخير"),
         f("rate") + " Hz   /   " + f("gaps") + "   /   " + f("maxDelay") + " ms");
    if(o.value("rateIntervals").toInt()>0)
        item(L("Rate test   /   Gaps   /   Delay","اختبار المعدل   /   الفجوات   /   التأخير"),
             f("stepRate")+" Hz   /   "+f("rateGaps")+"   /   "+f("stepDelay")+" ms");
    if(o.value("coverageSource").toString()!="none" || o.value("coverage").toInt()>0){
    if(o.contains("tabletGridHits")){
        item(L("Physical tablet","سطح التابلت"),o["tabletGridHits"].toInt()==0?
            L("Axes unavailable","المحاور مش متاحة"):
            f("tabletGridHits")+" / "+f("gridSize")+"   ·   "+L("Edges  ","الحواف  ")+f("tabletEdges")+" / 4");
    }
    if(o.contains("gridSize"))
        item(L("Selected grid","الشبكة المختارة"),f("gridCovered")+" / "+f("gridSize"));
    item(L("Coverage   /   Edges", "التغطية   /   الحواف"),
         f("coverage") + " / 48   ·   " + f("edges") + " / 4   ·   " + f("coverageSource"));
    item(L("Fine grid   /   Repeated misses", "الشبكة الدقيقة   /   الخانات المتكررة"),
         f("fineCoverage") + " / 768   ·   " + f("repeatMisses"));
    }
    if(f("jitter")!=na() || f("rms0")!=na() || f("rms1")!=na())
    item(L("Jitter   /   Line deviation", "الاهتزاز   /   انحراف الخط"),
         f("jitter") + "    ·    " + pair("rms0", "rms1"));
    if(o.value("tilt").toInt(-1)>=0)item(L("Maximum tilt","أقصى ميل"),f("tilt")+"°");
    if(o.value("touch").toInt()>0)item(L("Simultaneous touches","لمسات متزامنة"),f("touch"));
    if(o.value("stressSec").toInt()>0 || o.value("stressSamples").toInt()>0)
        item(L("Stress test   /   Samples","التحمّل   /   العينات"),f("stressSec")+" s   /   "+f("stressSamples"));
    if(o["usbCheck"].isObject())item(L("USB stability","ثبات اتصال USB"),escape(UsbCheckState::summary(o["usbCheck"].toObject())));
    if(o["continuity"].isObject()){
        auto d=o["continuity"].toObject();
        item(L("Pen dropouts","تقطيع القلم"),escape(d["finding"].toString())+" · "+n(d["lines"].toInt())+"/"+n(d["goal"].toInt()));
        item(L("Source","المصدر"),escape(d["channel"].toString())+" · "+
             (d["tabletCoordinates"].toBool()?L("Tablet","التابلت"):L("Screen","الشاشة")));
        int pass=0;
        for(auto check:d["passes"].toArray()){
            auto t=check.toObject();++pass;
            QStringList regions;
            for(auto c:t["review"].toArray()){
                int k=c.toInt();
                regions<<S(QChar('A'+k/12))+n(1+k%12);
            }
            item(L("Pass ","جولة ")+n(pass)+" · "+escape(t["pen"].toString()),
                 n(t["rows"].toInt())+"/6 · "+
                 (t["manualRowEnds"].toInt()>0?n(t["manualRowEnds"].toInt())+L(" manual row ends · "," نهاية يدوية · "):S())+
                 n(t["breaks"].toInt())+L(" lifts"," رفع")+" · "+
                 n(t["gapsOver120ms"].toInt())+L(" gaps"," فجوات")+" · "+n(t["maxGapMs"].toInt())+" ms"+
                 (regions.isEmpty()?S():" · "+regions.join(", ")));
        }
        item(L("Repeated cells","خلايا متكررة"),"A "+n(d["repeatA"].toInt())+
             (d["compared"].toBool()?" · B "+n(d["repeatB"].toInt())+" · "+L("Both ","مشتركة ")+n(d["overlap"].toInt()):S()));
    }
    if(o.contains("continuousStroke"))item(L("Continuous drawing","خط رسم متصل"),f("continuousStroke"));
    if(o.contains("tipSeen"))item(L("Nib","سن القلم"),f("tipSeen"));
    if(!o.contains("penSides")&&o.value("thirdSwitch").toBool())item(L("Third switch","الزر الثالث"),f("side3"));
    if(o.value("eraseModeSeen").toBool()&&!o.value("eraser").toBool())
        item(L("Erase mode","وضع المسح"),L("Reported by driver. Physical eraser unconfirmed.","التعريف أرسل وضع المسح. الممحاة الفعلية غير مؤكدة."));
    if(o.contains("penSides")){
        const int count=o["penSides"].toInt(-1);
        item(L("Pen layout","تجهيزات القلم"),count<0?L("Unconfirmed","غير مؤكدة"):
            (o["penChoice"].toBool()?L("Selected for this check","اختيار للفحص الحالي"):L("Catalog","الكتالوج"))+
            " · "+n(count)+L(" side switches"," أزرار جانبية")+
            (o["penTail"].toBool()?L(" + eraser"," وممحاة"):S()));
        for(int k=1;k<=3;++k){
            auto name="side"+n(k);
            if(k<=count || o[name].toBool())
                item(L("Side switch ","زر جانبي ")+n(k),f(name));
        }
        if(o["penTail"].toBool()||o["eraser"].toBool())item(L("Rear eraser","الممحاة الخلفية"),f("eraser"));
    }else if(o["thirdSwitch"].toBool()||o["noTail"].toBool())
        item(L("Side 1   /   Side 2","زر ١   /   زر ٢"),pair("side1","side2"));
    else item(L("Side 1   /   Side 2   /   Eraser", "زر ١   /   زر ٢   /   ممحاة"),
         pair("side1", "side2") + "   /   " + f("eraser"));
    if(o.value("palmReviewed").toBool())
        item(L("Palm check","اختبار راحة اليد"),o.value("palmStray").toBool()
               ?L("Stray marks reported","المستخدم لاحظ علامات زائدة"):L("No stray marks reported","المستخدم لم يلاحظ علامات زائدة"));
    }
    b+="<h3>"+L("Controls","الأزرار والبكرات")+"</h3>";
    if(o.contains("padFunction")&&o["padFunction"].toString()!="NA"){
        item(L("Functional response","استجابة الأزرار والبكرات"),o["padFunction"].toString());
        item(L("Position check","مطابقة المواضع"),PanelCheck::describe(o["layoutReview"].toString()));
        if(o["mirrorEvents"].toInt())item(L("Mirrored shortcut events","أحداث اختصارات مكررة"),f("mirrorEvents"));
    }
    if(o.value("photoReviewed").toBool())item(L("Device photo","صورة الجهاز"),L("Reviewed by user","راجعها المستخدم"));
    item(L("Keys released   /   Held   /   Repeats", "أزرار تم تحريرها   /   مضغوطة   /   متكررة"),
         pair("buttons", "held") + "   /   " + f("bounce"));
    Arr keys = o["keys"].toArray(), dial = o["dials"].toArray();
    S controls;
    for (int i = 0; i < keys.size(); ++i)
        controls += " K" + n(i + 1) + (keys[i].toInt() == 2 ? " ✓   " : keys[i].toInt() ? " ↓   " : " —   ");
    for (int i = 0; i < dial.size(); ++i)
        controls +=
            " D" + n(i + 1) + (dial[i].toInt() & 1 ? " ↻" : " —") + (dial[i].toInt() & 2 ? " ↺   " : " —   ");
    if (!controls.isEmpty())
        b += "<p>" + controls + "</p>";
    if (o["battery"].toInt(-1) >= 0)
        item(L("Battery", "البطارية"), f("battery") + "%");
    if(!o.value("signal").toString().isEmpty())item(L("Last signal", "آخر إشارة"), f("signal"));
    if(o.contains("hardwareTransitions")&&(o["hardwareTransitions"].toInt()||o["shortcutTransitions"].toInt())){
        item(L("Hardware events / shortcuts","إشارات مؤكدة / اختصارات"),pair("hardwareTransitions","shortcutTransitions"));
        if(!o.value("lastHardware").toString().isEmpty())
            item(L("Last hardware ID","آخر إشارة مؤكدة"),f("lastHardware"));
    }
    if(o["sdkTransitions"].toInt()>0)item(L("XPPen SDK · transitions","XPPen SDK · ضغط ورفع"),f("sdkTransitions"));
    if(o["unplaced"].toInt()>0)item(L("Signals without a confirmed location","إشارات بدون مكان مؤكد"),f("unplaced"));
    if(!o["metrics"].toString().isEmpty())b+="<p>"+escape(o["metrics"].toString()).replace("\n","<br>")+"</p>";

    b +=
        "<p>" +
        L("PASS covers the basic pen, drawing, coverage and known control checks, or the remote alone. "
          "Missing input is not proof of a defect.",
          "النجاح يخص فحوص القلم والرسم والتغطية والأزرار الأساسية، أو الريموت وحده. غياب الإشارة لا يثبت العطل.") +
        "</p>";
    return b+(pref.value("reportCharts",true).toBool()?reportPictures(o):S())+"</div>";
}
bool save() {
    if (now().id.isEmpty())
        return false;
    return saveReportObject(snapshot());
}
bool appendReport(const Obj &obj,bool automatic) {
    QLockFile lock(path("history.lock"));
    lock.setStaleLockTime(30000);
    if (!lock.tryLock(automatic?0:200)) {
        if(!automatic)info(this, L("History is busy. Try again.", "السجل مشغول. جرّب مرة تانية."));
        return false;
    }
    auto bytes = QJsonDocument(obj).toJson(QJsonDocument::Compact) + "\n";
    QFile out(path("tests.jsonl"));
    if (!out.open(QIODevice::WriteOnly | QIODevice::Append) || out.write(bytes) != bytes.size() || !out.flush()) {
        if(!automatic)info(this, L("Could not save report", "تعذر حفظ التقرير"));
        return false;
    }
    protectReport(obj);
    return true;
}
bool saveReportObject(const Obj &obj) {
    if(now().id.isEmpty() || obj.value("id").toString()!=now().id || !appendReport(obj,false))return false;
    logActivity(L("Report saved   #","تم حفظ التقرير   #")+now().id);
    now().dirty = false;
    savedClock.start();state->show();
    state->setText(L("Saved to history  #", "تم الحفظ في السجل  #") + now().id);
    return true;
}
// Reuse the History navigation slot. A live review is tied to one session,
// while opening History again always shows the saved records.
QStackedWidget *reviewStack=nullptr;
QListWidget *reviewSteps=nullptr;
QTextBrowser *reviewText=nullptr;
QLineEdit *reviewNote=nullptr;
QPushButton *reviewSave=nullptr,*reviewNext=nullptr;
QLabel *reviewCount=nullptr,*reviewHint=nullptr,*recordCount=nullptr;
QComboBox *historyStatus=nullptr,*historyPeriod=nullptr;
QLabel *reportCounts[4]={};
QStringList periodNames()const{
    return {L("All dates","كل الفترات"),L("Today","اليوم"),L("Last 7 days","آخر ٧ أيام"),L("Last 30 days","آخر ٣٠ يوم")};
}
QVector<QPushButton*> reportActions;
S reviewDevice,reviewId;
bool openingReview=false;
int nextReviewStep=-1;
Obj reviewSnapshot;

S reportState(S value) const {
    if(value=="PASS")return L("Pass","اجتاز");
    if(value=="FAIL")return L("Fault recorded","عطل مسجّل");
    if(value=="REVIEW")return L("Review needed","يحتاج مراجعة");
    if(value=="NOT TESTED")return L("Not tested","لم يُفحص");
    return value.isEmpty()?na():value;
}
bool sameReview() {
    if(active==reviewDevice && now().id==reviewId)return true;
    reviewHint->setText(L("The device changed. Open its test again.","اتغيّر الجهاز. افتح الفحص من جديد."));
    reviewSave->setEnabled(false);
    reviewSteps->setEnabled(false);
    reviewNext->setEnabled(false);
    return false;
}
void returnToStep(int task) {
    if (!sameReview() || task<0 || task>=Count)return;
    go(0);
    selectTask(task);
    tasks->scrollToItem(tasks->item(task));
}
void setReviewNote(S note) {
    if(!sameReview() || reviewId.isEmpty())return;
    auto &a=now();
    if(note!=a.note) {
        a.note=note;
        a.dirty=true;
    }
    reviewSnapshot["reason"]=note;
    reviewSnapshot["result"]=a.result(model(),reviewSnapshot["usbReview"].toBool());
    reviewText->setHtml(formatReport(reviewSnapshot,false,false));
    reviewHint->setText(note.isEmpty()?L("Fault removed. Save to update history.","اتلغى العطل. احفظ لتحديث السجل."):
                                        L("Fault recorded. Save to update history.","اتسجّل العطل. احفظ لتحديث السجل."));
}
void resultPage() {
    if(focusMode)full(false);
    reviewDevice=active;reviewId=now().id;
    // Capture the last pressure and delta before changing pages ends the stroke.
    reviewSnapshot=snapshot();
    openingReview=true;
    go(3);
    openingReview=false;
    title->setText(L("Test results","نتيجة الفحص"));
    reviewStack->setCurrentIndex(1);
    reviewSteps->clear();
    reviewSteps->setEnabled(true);
    reviewNote->setText(now().note);
    reviewNote->setEnabled(!reviewId.isEmpty());
    reviewSave->setEnabled(!reviewId.isEmpty());
    auto steps=reviewSnapshot["steps"].toArray();
    int done=0, count=0;
    nextReviewStep=-1;
    for(auto item:steps) {
        auto step=item.toObject();
        int i=step["task"].toInt(-1);
        if(i<0 || i>=Count || !step["shown"].toBool() || !step["applicable"].toBool())continue;
        ++count;
        bool complete=step["complete"].toBool();
        done+=complete;
        if(!complete && nextReviewStep<0)nextReviewStep=i;
        const auto description=stepDescription(step);
        auto rowItem=new QListWidgetItem(reviewSteps);
        rowItem->setData(Qt::UserRole,i);
        rowItem->setData(Qt::AccessibleTextRole,taskName(i)+"  "+description);
        rowItem->setToolTip(taskName(i)+"  •  "+taskHint(i));
        rowItem->setSizeHint({140,39});
        auto cell=new QWidget;
        cell->setAttribute(Qt::WA_TransparentForMouseEvents);
        auto line=new QHBoxLayout(cell);
        line->setContentsMargins(4,0,4,0);
        line->setSpacing(8);
        auto number=label(complete?"✓":n(count).rightJustified(2,'0'),13,complete?successInk():muted(),600);
        number->setFixedWidth(21);
        line->addWidget(number);
        auto text=label(taskName(i),13,ink(),500);
        fix(text);
        line->addWidget(text,1);
        const bool inspect=step["review"].toBool();
        int value=step["progress"].toInt();
        auto progress=new QProgressBar;
        progress->setAccessibleName(taskName(i));
        progress->setTextVisible(false);
        progress->setFixedSize(42,4);
        progress->setValue(value);
        progress->setStyleSheet("QProgressBar{background:"+edge()+";border:0;border-radius:2px;}"
                                "QProgressBar::chunk{border-radius:2px;background:"+(inspect?alert():teal())+";}");
        if(width()>1080)line->addWidget(progress);else delete progress;
        auto pct=label(inspect?L("Check","راجع"):value>0?n(value)+"%":na(),
                       12,inspect?alert():value?teal():muted(),600);
        pct->setMinimumWidth(40);
        pct->setAlignment((ar?Qt::AlignLeft:Qt::AlignRight)|Qt::AlignVCenter|Qt::AlignAbsolute);
        line->addWidget(pct);
        reviewSteps->setItemWidget(rowItem,cell);
    }
    reviewCount->setText(L("Steps recorded   ","خطوات مسجّلة   ")+measurement(n(done)+" / "+n(count)));
    reviewNext->setEnabled(nextReviewStep>=0);
    reviewNext->setText(nextReviewStep>=0 ? L("First unfinished step","أول خطوة ناقصة"):L("Steps recorded","اتسجّلت الخطوات"));
    reviewHint->setText(reviewId.isEmpty()?L("Start a test to save its report.","ابدأ الفحص عشان تحفظ التقرير."):
                        L("Select a step to return to it.","اختار خطوة عشان ترجع لها."));
    reviewText->setHtml(formatReport(reviewSnapshot,false,false));
}
void buildReview() {
    auto w=new QWidget;
    reviewStack->addWidget(w);
    auto v=col(w,0);
    auto panels=row(v);
    v->setStretch(0,1);
    auto checklist=frame();
    auto left=col(checklist,10);
    reviewCount=label("",15,ink(),600);
    left->addWidget(reviewCount);
    reviewSteps=new QListWidget;
    reviewSteps->setObjectName("reviewSteps");
    reviewSteps->setCursor(Qt::PointingHandCursor);
    reviewSteps->setAccessibleName(L("Review steps","مراجعة الخطوات"));
    reviewSteps->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    reviewSteps->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
    reviewSteps->setStyleSheet("QListWidget{border:none;padding:0;outline:none}"
                               "QListWidget::item{padding:0;border-radius:7px}"
                               "QListWidget::item:hover,QListWidget::item:selected{background:"+wash()+";}");
    left->addWidget(reviewSteps,1);
    auto jump=[this](QListWidgetItem *it){if(it && page==3 && reviewStack->currentIndex()==1)returnToStep(it->data(Qt::UserRole).toInt());};
    connect(reviewSteps,&QListWidget::itemClicked,this,jump);
    connect(reviewSteps,&QListWidget::itemActivated,this,jump);
    reviewNext=btn("",[this]{returnToStep(nextReviewStep);});
    left->addWidget(reviewNext);
    checklist->setMinimumWidth(272);
    panels->addWidget(checklist,2);
    reviewText=new QTextBrowser;
    styleReportView(reviewText);
    panels->addWidget(reviewText,3);
    auto fault=row(v);
    reviewNote=new QLineEdit;
    reviewNote->setPlaceholderText(L("Describe a confirmed fault only","اكتب العطل المؤكد فقط"));
    reviewNote->setMaxLength(600);
    fault->addWidget(reviewNote,1);
    fault->addWidget(btn(L("Apply fault","تسجيل العطل"),[this]{setReviewNote(reviewNote->text().trimmed());}));
    fault->addWidget(btn(L("Undo fault","إلغاء العطل"),[this]{
        reviewNote->clear();
        setReviewNote({});
    }));
    auto actions=row(v);
    actions->addWidget(btn(L("Back to test","رجوع للفحص"),[this]{go(0);}));
    reviewHint=label("",12,muted());
    reviewHint->setWordWrap(true);
    fix(reviewHint);
    actions->addWidget(reviewHint,1);
    reviewSave=btn(L("Save report","حفظ التقرير"),[this]{
        if(!sameReview() || reviewId.isEmpty())return;
        setReviewNote(reviewNote->text().trimmed());
        if(saveReportObject(reviewSnapshot)) {
            {QSignalBlocker b(historySearch),c(historyStatus);
             historySearch->clear();historyStatus->setCurrentIndex(0);historyPeriod->setCurrentIndex(0);}
            go(3);
            for(int i=0;i<past->count();++i){
                if(records.value(past->item(i)->data(Qt::UserRole).toInt()).value("id").toString()==reviewId){
                    past->setCurrentRow(i);break;
                }
            }
        }
    },"primary");
    actions->addWidget(reviewSave);
}
void styleReportView(QTextBrowser *view) {
    view->setOpenLinks(false);
    view->setOpenExternalLinks(false);
    view->setStyleSheet("QTextBrowser{border:1px solid "+edge()+";border-radius:14px;padding:10px;background:"+card()+";}");
    view->document()->setDocumentMargin(7);
}
void history() {
    ensurePage(3);
    if(openingReview)return;
    reviewStack->setCurrentIndex(0);
    reviewSnapshot={};
    records.clear();
    past->clear();
    reportView->clear();
    QSet<S> ids;
    // A locked or full history must not discard a detached session, nor
    // let an older saved revision masquerade as its latest measurements.
    for(auto obj:pendingReports){
        ids.insert(obj["id"].toString());
        obj["pendingWrite"]=true;
        records<<obj;
    }
    appendDrafts(ids);
    QStringList files = {path("tests.jsonl"), legacy() + "/tests.jsonl",
                         QDir::homePath() + "/AppData/Local/" + branding::previousPublisher() + "/PenLab12/tests.jsonl"};
    files << pref.value("legacyFile").toString();
    files.removeDuplicates();
    for (S file : files) {
        if (file.isEmpty())
            continue;
        QFile f(file);
        if (!f.open(QFile::ReadOnly)) continue;
        // Keep the newest revision of a test. Streaming avoids the former 64 MB file cutoff.
        QHash<S,int> current;
        while(!f.atEnd()){
            QByteArray line=f.readLine(4500000);
            if(!line.endsWith('\n') && !f.atEnd()){
                while(!f.atEnd() && !f.readLine(65536).endsWith('\n')) {}
                continue;
            }
            auto o=normalizeReport(QJsonDocument::fromJson(line).object());
            if(o.isEmpty())continue;
            S id=o.value("id").toVariant().toString();
            if(id.isEmpty()){
                records<<o;
            }else if(!ids.contains(id)){
                if(current.contains(id))records[current[id]]=o;
                else {current.insert(id,records.size());records<<o;}
            }
        }
        for(auto i=current.cbegin();i!=current.cend();++i) ids.insert(i.key());
    }
    std::stable_sort(records.begin(), records.end(),
                     [](Obj a, Obj b) { return a["date"].toString() > b["date"].toString(); });
    filterHistory();
}
void filterHistory() {
    past->clear();
    reportView->clear();
    const S stateKey=historyStatus->currentData().toString();
    int counts[4]={};
    const int days=QVector<int>{0,1,7,30}.value(historyPeriod->currentIndex());
    const bool ascending=pref.value("oldestFirst",false).toBool();
    const auto today=QDate::currentDate();
    for (int j = 0; j < records.size(); j++) {
        int i=ascending?records.size()-1-j:j;
        auto a = records[i];
        if(days){
            auto date=QDate::fromString(a["date"].toString().left(10),Qt::ISODate);
            if(!date.isValid()||date>today||date.daysTo(today)>=days)continue;
        }
        S line = a["model"].toString()+"\n"+a["date"].toString()+"   ·   "+reportState(a["result"].toString())+"\n"+
                 a["serial"].toString() + "   #" + a["id"].toVariant().toString();
        if (!(line+" "+a["service"].toObject()["case"].toString()+" "+a["service"].toObject()["labelSerial"].toString()+" "+a["result"].toString()+" "+a["usb"].toString()).contains(historySearch->text().trimmed(), Qt::CaseInsensitive))
            continue;
        auto code=a["result"].toString();
        ++counts[0];
        if(code=="PASS")++counts[1];
        if(code=="REVIEW")++counts[2];
        if(code=="FAIL")++counts[3];
        if(!stateKey.isEmpty()&&code!=stateKey)continue;
        auto sn=pref.value("historySerial",true).toBool()?a["serial"].toString():S();
        line=a["model"].toString()+"\n"+measurement(a["date"].toString())+"   ·   "+reportState(a["result"].toString())+"\n"+
             measurement(sn+"   #"+a["id"].toVariant().toString());
        auto it = new QListWidgetItem(line, past);
        it->setData(Qt::UserRole, i);
        it->setData(Qt::UserRole+1,QStringList{a["model"].toString(),measurement(a["date"].toString()),
                    reportState(code),measurement(sn.isEmpty()?"#"+a["id"].toVariant().toString():sn),code});
        it->setToolTip(line);
    }
    for(int j=0;j<4;++j)reportCounts[j]->setText(n(counts[j]));
    recordCount->setText(measurement(n(past->count())+" / "+n(records.size())));
    for(auto action:reportActions)action->setEnabled(past->count()>0);
    if (past->count())
        past->setCurrentRow(0);
    else
        reportView->setPlainText(records.isEmpty()? L("Save a test to see its results here.","احفظ فحص عشان تشوف نتائجه هنا."):
                         L("No matching tests. Try another filter.","لا توجد نتائج مطابقة. جرّب تصفية مختلفة."));
}
Obj selectedReport() {
    return past->currentItem() ? records.value(past->currentItem()->data(Qt::UserRole).toInt()) : Obj{};
}
void compare() {
    auto a = selectedReport();
    if (a.isEmpty())
        return;
    S sn = a["serial"].toString();
    auto service=a["service"].toObject();
    S previous=service["previousId"].toString(),sticker=service["labelSerial"].toString();
    if(!previous.isEmpty()||!sticker.isEmpty()){
        for(const auto &older:records){
            auto data=older.value("service").toObject();
            if(older.value("model")!=a["model"]||older.value("date").toString()>=a["date"].toString())continue;
            if(!previous.isEmpty()?older.value("id").toString()!=previous:data["labelSerial"].toString()!=sticker)continue;
            S table="<h3>"+L("Before and after service","قبل وبعد الصيانة")+"</h3><table width='96%' cellpadding='6'>";
            for(S key:QStringList{"date","result","source","maximum","peak","rate","gaps","unplaced"}){
                if(key=="peak"&&(older.value("source")!=a["source"]||older.value("maximum")!=a["maximum"]||older.value("minimum")!=a["minimum"]))continue;
                table+="<tr><td>"+key+"</td><td>"+escape(older.value(key).toVariant().toString())+"</td><td>"+escape(a.value(key).toVariant().toString())+"</td></tr>";
            }
            reportView->setHtml(table+"</table>"+formatReport(a));return;
        }
    }
    if (sn.isEmpty()) {
        reportView->setHtml("<p><b>"+L("A serial is required for comparison.","المقارنة محتاجة سيريال.")+"</b></p>"+formatReport(a));
        return;
    }
    for (auto b : records)
        if (a["model"] == b["model"] && b["serial"] == sn && b["date"].toString() < a["date"].toString()) {
            S head = L("Older test   ", "فحص سابق   ") + escape(b["date"].toString()) + "    ·   " +
                     L("Verify the serial on the device", "راجع السيريال على الجهاز");
            if (a["source"] != b["source"] || a["maximum"] != b["maximum"] || a["minimum"] != b["minimum"] ||
                a.value("maximum").toInt(-1)<=0 || a.value("source").toString().isEmpty()
                || a.value("peak").toInt(-1)<0 || b.value("peak").toInt(-1)<0)
                head += "<br>" + L("Ranges differ or are unknown. Peaks cannot be compared.",
                                   "المدى مختلف أو غير معروف. المقارنة بين أقصى ضغطين غير دقيقة.");
            else
                head +=
                    "<br>" + L("Peak change   ", "تغيّر أعلى ضغط   ") + n(a["peak"].toInt() - b["peak"].toInt());
            if (a.value("coverageSource")==b.value("coverageSource") &&
                !a["coverageSource"].toString().isEmpty() && a["coverageSource"].toString()!="none")
                head+="<br>"+L("Cells covered, previous → selected   ","الخلايا المغطاة، السابق ← المحدد   ")+
                    n(b["coverage"].toInt())+" → "+n(a["coverage"].toInt());
            else head+="<br>"+L("Coverage sources differ or are unknown","مصدر التغطية مختلف أو غير متاح");
            reportView->setHtml("<b>" + head + "</b>" + formatReport(a) + "<hr>" + formatReport(b));
            return;
        }
    reportView->setHtml("<p><b>"+L("No older report for this model and serial.","مفيش تقرير أقدم لنفس الموديل والسيريال.")+"</b></p>"+formatReport(a));
}
void pdf(bool customer=false) {
    auto o=selectedReport();if(o.isEmpty())return;
    auto file=QFileDialog::getSaveFileName(this,"",customer?"PenLab-customer.pdf":"PenLab-technical.pdf","PDF (*.pdf)");
    if(!file.isEmpty()&&!writeServicePdf(file,o,customer))info(this,L("Export failed","تعذّر التصدير"));
}
void printLabel() {
    auto o = selectedReport();
    if (o.isEmpty())
        return;
    QPrinter printer(QPrinter::HighResolution);
    QPrintDialog dlg(&printer, this);
    if (dlg.exec() != QDialog::Accepted)
        return;
    QPainter p(&printer);
    if (!p.isActive()) {
        info(this, L("Printer unavailable", "الطابعة غير متاحة"));
        return;
    }
    p.setWindow(0, 0, 600, 800);
    textAt(p, {10, 10, 580, 46}, o["model"].toString(), "black", 20);
    textAt(p, {10, 54, 580, 36}, "SN ?    " + o["serial"].toString() + "   " + o["result"].toString(), "black",
           18);
    S id = o["id"].toVariant().toString();
    if (id.contains(QRegularExpression("^[0-9]{1,24}$"))) {
        S code = "*" + id + "*";
        const char *bars[] = {"nnnwwnwnn", "wnnwnnnnw", "nnwwnnnnw", "wnwwnnnnn", "nnnwwnnnw", "wnnwwnnnn",
                              "nnwwwnnnn", "nnnwnnwnw", "wnnwnnwnn", "nnwwnnwnn", "nwnnwnwnn"};
        double unit = 510. / (code.size() * 13), x = 45;
        for (auto c : code) {
            auto seq = bars[c == '*' ? 10 : c.digitValue()];
            for (int i = 0; i < 9; i++) {
                double width = unit * (seq[i] == 'w' ? 2 : 1);
                if (!(i % 2))
                    p.fillRect(QRectF(x, 96, width, 82), Qt::black);
                x += width;
            }
            x += unit;
        }
    }
    textAt(p, {10, 184, 580, 38}, id, "black", 16);
}
void historyPage() {
    auto w = new QWidget;
    reviewStack=new QStackedWidget;
    stack->addWidget(reviewStack);
    reviewStack->addWidget(w);
    reportActions.clear();
    auto v = col(w, 0);
    auto r = row(v);
    reportCounts[0]=summaryTile(r,4,L("Reports","التقارير"),ink());
    reportCounts[1]=summaryTile(r,5,L("Passed","ناجح"),successInk());
    reportCounts[2]=summaryTile(r,1,L("Needs review","يحتاج مراجعة"),alert());
    reportCounts[3]=summaryTile(r,6,L("Failed","عطل مؤكد"),dark?"#ffaaa1":"#b93333");
    if(!pref.value("historyTotals",true).toBool())for(auto count:reportCounts)count->parentWidget()->hide();
    r=row(v);
    historySearch = new QLineEdit;
    historySearch->setPlaceholderText(L("Scan a barcode or search by ID, serial or model",
                                        "امسح الباركود أو ابحث برقم الفحص أو السيريال أو الموديل"));
    historySearch->setClearButtonEnabled(true);
    r->addWidget(historySearch, 1);
    historyStatus=combo();
    historyStatus->setAccessibleName(L("Result filter","تصفية حسب النتيجة"));
    historyStatus->setFixedWidth(138);
    historyPeriod=combo();historyPeriod->addItems(periodNames());historyPeriod->setFixedWidth(136);
    historyPeriod->setAccessibleName(L("Inspection date","تاريخ الفحص"));
    historyPeriod->setCurrentIndex(qBound(0,pref.value("historyRange",0).toInt(),3));
    r->addWidget(historyPeriod);
    connect(historyPeriod,QOverload<int>::of(&QComboBox::currentIndexChanged),this,[this]{filterHistory();});
    historyStatus->addItem(L("All results","كل النتائج"),"");
    for(auto code:QStringList{"REVIEW","PASS","FAIL","NOT TESTED"})
        historyStatus->addItem(reportState(code),code);
    r->addWidget(historyStatus);
    recordCount=label("",12,muted(),500);
    r->addWidget(recordCount);
    r->addWidget(btn(L("Open old history", "فتح سجل قديم"), [this] {
        auto file = QFileDialog::getOpenFileName(this, "", legacy(), "JSON lines (*.jsonl)");
        if (!file.isEmpty()) {
            pref.setValue("legacyFile", file);
            history();
        }
    }));
    auto middle = row(v);
    v->setStretch(2, 1);
    past = new QListWidget;
    past->setItemDelegate(new HistoryRow(past));past->setMouseTracking(true);
    past->setMinimumWidth(250);
    past->setWordWrap(true);
    past->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
    past->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    past->setStyleSheet("QListWidget{padding:7px;border:1px solid "+edge()+";border-radius:14px;outline:none}"
                        "QListWidget::item{padding:10px 8px;margin:1px;border-radius:9px}"
                        "QListWidget::item:selected{background:"+wash()+";color:"+ink()+";}");
    middle->addWidget(past, 4);
    reportView = new QTextBrowser;
    middle->addWidget(reportView, 7);
    styleReportView(reportView);
    connect(historyStatus,QOverload<int>::of(&QComboBox::currentIndexChanged),this,[this](int){filterHistory();});
    connect(historySearch, &QLineEdit::textChanged, this, [this] { filterHistory(); });
    connect(past, &QListWidget::currentItemChanged, this, [this] {
        auto o = selectedReport();
        if (!o.isEmpty())
            reportView->setHtml(formatReport(o));
    });
    auto b = row(v);
    b->addWidget(btn(L("Export PDF", "تصدير PDF"), [this] { pdf(); }, "primary"));
    b->addWidget(btn(L("Print label", "طباعة ملصق"), [this] { printLabel(); }));
    b->addWidget(btn(L("Compare", "مقارنة"), [this] { compare(); }));
    b->addWidget(btn(L("Details","التفاصيل"), [this] {
        const auto o=selectedReport();
        if(!o.isEmpty())reportView->setHtml(formatReport(o));
    }));
    for(int i=0;i<b->count();++i){
        auto *p=qobject_cast<QPushButton*>(b->itemAt(i)->widget());
        if(p)reportActions<<p;
    }
    historyTools(b);
    b->addStretch();
    b->addWidget(btn(L("New test", "فحص جديد"), [this] {
        if (resetSession())
            go(0);
    }));
    buildReview();
}
