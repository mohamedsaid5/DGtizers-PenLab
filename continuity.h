#pragma once

// Diagnostic passes sample actual down events. Never infer a hit by drawing a
// line between reports. Each pen has two passes over identical tablet regions.
struct Continuity {
    static constexpr int rows=6, cols=12;
    struct Pass {
        QSet<int> visited, suspect;
        int delays=0, breaks=0, maxMs=0, partialRows=0;
    };
    Pass pass[4];
    int lines=0, coord=-1, lastColumn=-1, samples=0;
    bool crossing=false, lift=false, delayed=false, needLift=false, changed=false;
    unsigned lastMs=0;
    QElapsedTimer latest;
    S channel;
    bool comparing=false;
    int goal() const {return comparing?4*rows:2*rows;}
    int index() const {return qMin(lines/rows,comparing?3:1);}
    bool done() const {return lines==goal();}
    int row() const {return lines%rows;}
    bool reverse() const {return (index()%2)!=0;}
    int currentPen() const {return comparing?1:0;}
    int cell(int c)const{return row()*cols+c;}
    bool hasData()const{return coord>=0;}
    bool flagged()const{
        for(auto &p:pass)if(!p.suspect.isEmpty())return true;
        return false;
    }
    QSet<int> repeated(int pen)const{return pass[pen*2].suspect & pass[pen*2+1].suspect;}
    bool compare(){
        if(comparing||!done())return false;
        comparing=true;needLift=false;return true;
    }
    // Leaving the view or cancelling the stroke is not a failed measurement.
    void interrupt(){
        if(crossing){
            auto &p=pass[index()];
            for(int x=0;x<cols;++x){
                p.visited.remove(cell(x));p.suspect.remove(cell(x));
            }
            p.breaks=beforeBreaks;p.delays=beforeDelays;p.maxMs=beforeMax;
        }
        crossing=lift=needLift=delayed=false;lastColumn=-1;samples=0;latest.invalidate();
    }
    int beforeBreaks=0,beforeDelays=0,beforeMax=0;
    bool stale()const{return crossing&&!lift&&latest.isValid()&&latest.elapsed()>1100;}
    // An edge that never reports cannot close a row automatically. A manual
    // end records the missed area and is always highlighted for review.
    bool canFinishShort() const {
        return !done()&&crossing&&samples>=12&&
            (reverse()?lastColumn<=cols/2-1:lastColumn>=cols/2);
    }
    bool finishRow(bool manual){
        if(done()||!crossing || (manual&&!canFinishShort()))return false;
        auto &p=pass[index()];
        if(manual){
            ++p.partialRows;
            p.suspect.insert(cell(reverse()?0:cols-1));
        }
        for(int x=0;x<cols;++x)if(!p.visited.contains(cell(x)))p.suspect.insert(cell(x));
        ++lines;needLift=true;crossing=false;lastColumn=-1;samples=0;delayed=false;
        return true;
    }
    void feed(const Event &e,double u,double v,bool raw){
        if(!e.pen||e.penButtonsOnly||e.eraser||done())return;
        if(!e.contact){
            needLift=false;
            if(crossing)lift=true;
            return;
        }
        if(needLift || !(u>=0&&u<=1&&v>=0&&v<=1))return;
        const S incoming=e.signalName==L"WinTab" ? "WinTab" : e.raw ? "HID" : "Windows Ink";
        if(hasData()&&(coord!=int(raw)||channel!=incoming)){
            *this=Continuity{};changed=true;
        }
        int c=qMin(cols-1,int(u*cols));
        if(qMin(rows-1,int(v*rows))!=row())return;
        const int begin=reverse()?cols-1:0, end=reverse()?0:cols-1;
        // The second cell is only a fallback for a dead starting edge.
        // The missed first cell still counts as a suspect in finishRow.
        if(!crossing&&qAbs(c-begin)>1)return;
        coord=int(raw);channel=incoming;
        auto &p=pass[index()];
        if(!crossing){
            beforeBreaks=p.breaks;beforeDelays=p.delays;beforeMax=p.maxMs;
            crossing=true;lastColumn=c;samples=0;
        }else{
            const unsigned delta=e.time-lastMs;
            if(delta>unsigned(INT_MAX))return; // an older coalesced sample
            bool pause=delta>120&&!lift;
            if(pause){++p.delays;p.maxMs=qMax(p.maxMs,int(delta));}
            if(lift)++p.breaks;
            if(lift||pause){
                p.suspect.insert(cell(lastColumn));p.suspect.insert(cell(c));
            }
        }
        latest.restart();lastMs=e.time;lastColumn=c;lift=false;
        ++samples;p.visited.insert(cell(c));
        if(c!=end)return;
        if(samples<12){
            interrupt();delayed=true;needLift=true;return;
        }
        finishRow(false);
    }
    S assessment()const{
        if(!done()){
            if(stale())return L("No recent samples. Move the nib or check USB.","العينات وقفت. حرّك السن أو افحص USB.");
            if(delayed)return L("Too few samples. Lift and trace this row slowly.","عينات قليلة. ارفع السن وأعد الصف ببطء.");
            if(needLift)return L("Lift before the next row.","ارفع السن قبل الصف التالي.");
            if(lift)return L("Contact stopped. Continue the same row.","اللمس وقف. كمّل نفس الصف.");
            if(changed&&!lines)return L("Input changed. Restart from row 1.","المصدر اتغير. ابدأ من الصف الأول.");
            return reverse()?L("Trace the highlighted row from right to left.","اتبع الصف المضيء من اليمين للشمال."):
                             L("Trace the highlighted row from left to right.","اتبع الصف المضيء من الشمال لليمين.");
        }
        const auto a=repeated(0),b=repeated(1);
        if(comparing && a.intersects(b))
            return L("Same area with both pens. Check surface, mapping and driver.","نفس المنطقة مع القلمين. راجع السطح والتوجيه والتعريف.");
        if(comparing && !a.isEmpty() && pass[2].suspect.isEmpty() && pass[3].suspect.isEmpty())
            return L("Only pen A repeated the issue. Check its nib and pen.","التقطيع اتكرر مع القلم الأول بس. راجع السن والقلم.");
        if(!comparing&&!a.isEmpty())
            return L("Repeated area. Try a known-good compatible pen.","منطقة متكررة. جرّب قلم متوافق وسليم.");
        if(flagged())return L("Gaps or lifts. Retest slowly and check USB.","فجوات أو رفع للسن. كرّر ببطء وافحص USB.");
        return L("No gaps on these paths. Check other areas with Coverage.","المسارات دي من غير فجوات. راجع باقي السطح بالتغطية.");
    }
    Obj report()const{
        Arr checks;
        for(int i=0;i<(comparing?4:2);++i){
            const auto &p=pass[i];Arr hits,flags;
            for(int j=0;j<rows*cols;++j){
                if(p.visited.contains(j))hits.append(j);
                if(p.suspect.contains(j))flags.append(j);
            }
            checks.append(Obj{{"pen",i>=2?"B":"A"},{"reverse",bool(i%2)},{"rows",qBound(0,lines-i*rows,rows)},
                {"observed",hits},{"review",flags},{"breaks",p.breaks},{"manualRowEnds",p.partialRows},{"gapsOver120ms",p.delays},{"maxGapMs",p.maxMs}});
        }
        return {{"passes",checks},{"tabletCoordinates",coord==1},{"channel",channel},{"lines",lines},
                {"goal",goal()},{"columns",cols},{"rows",rows},{"compared",comparing},
                {"repeatA",repeated(0).size()},{"repeatB",repeated(1).size()},
                {"overlap",(repeated(0)&repeated(1)).size()},{"finding",done()?assessment():L("Incomplete","غير مكتمل")}};
    }
};
