// Synthetic decoder-to-layout audit of the bundled catalog. No live USB, pen,
// driver or station is consulted. MATRIX_PATH optionally names a UTF-8 CSV.
#ifdef NDEBUG
#undef NDEBUG
#endif
#include "../core.h"
#include "../pad_packets.h"
#include <cassert>
#include <iostream>

namespace {
using namespace sensor::packet;
struct Audit {
    QStringList accepted, attempted;
    int most=0, autoResolved=0;
};
QString quote(S text){
    if(!text.isEmpty() && S("=+-@\t\r").contains(text[0]))text.prepend('\'');
    return '"'+text.replace("\"","\"\"")+'"';
}
void exercise(const Catalog &catalog, const Model &m, Audit &a, const sensor::packet::Controls &c){
    const wstring id=c.id,tag=c.firmware;
    const auto *layout=controlLayout(id,c.size,tag);
    const auto *profile=identify(id,c.size,tag);
    const auto name=str(id)+"/"+n(c.size)+(tag.empty()?S():"/"+str(tag));
    if(a.attempted.contains(name))return;
    a.attempted.append(name);
    const bool xp=id.substr(0,4)==L"28BD", vk=id.substr(0,4)==L"2FEB";
    const bool express=id==L"056A:0331", ctl=!express&&id.substr(0,4)==L"056A";
    const bool kamvas=pw600l(id,tag);
    const bool descriptor=tag==sensor::wacom_panel::descriptorTag;
    const auto *pro=sensor::wacom_panel::layout(id,c.size);
    const auto *extra=sensor::huion_extra::layout(id,c.size,tag);
    const int offset=ctl&&profile&&profile->proto==Proto::WacOffset?1:0;
    State state;
    Session s;s.identity.vidpid=id;s.model=m.id;s.task=::Controls;s.running=true;
    if(m.id==11 && c.index==11)s.identity.hardware=L"VEIKK VK640 V2";
    unsigned stamp=0;
    auto feed=[&](int key,int dial,int step){
        std::vector<Byte> b(c.size);
        assert(c.size>=7);
        b[0]=xp||vk?2:kamvas&&c.size==7?9:8;
        int first=xp?2:4;
        if(express){b[0]=17;first=9;b[12]=Byte(dial?128+step:0);}
        else if(pro){
            const int off=c.size==193?1:0;
            b[off]=0x11;
            const int side=sensor::wacom_panel::expressKeys(c.index);
            if(key)b[off+(key>side?3:1)]=Byte(1<<((key-1)%side));
            if(dial){
                if(sensor::wacom_panel::generation3(c.index))b[off+3+dial]=Byte(step&127);
                else b[off+4]=Byte(128+step);
            }
            key=0;
        }
        else if(ctl){b[offset]=0x11;first=offset+1;}
        else if(vk&&dial){b[1]=0x42;b[2]=3;b[3]=1;b[4]=step>0?2:1;}
        else if(vk){b[1]=0x42;b[2]=1;b[3]=key?1:0;}
        else if(id==L"5543:004A"){b[1]=0xe0;b[3]=1;}
        else if(xp){b[1]=0xf0;if(dial)b[7]=Byte((step>0?1:2)*(dial==1?1:
            (id==L"28BD:097D" || id==L"28BD:097E")?4:16));}
        else if(extra){b[0]=c.size==8?7:8;b[1]=dial?0xf0:0xe0;if(dial)b[5]=Byte(step);}
        else if(gianoPanel(c.index)&&dial){
            b[1]=0xf1;b[3]=Byte(dial);b[5]=Byte(step>0?1:2);
        }
        else if(kamvas&&dial){
            b[1]=0xf0;
            if(c.size==7)b[4+dial]=Byte(step>0?1:255);
            else {b[3]=Byte(dial);b[5]=step>0?1:2;}
        }else{
            b[1]=dial?0xf1:0xe0;
            if(dial)b[5]=Byte((step>0?1:2)*(dial==1?1:16));
        }
        if(key&&!descriptor){const int i=first+(key-1)/8;
            assert(i<c.size);b[i]=Byte(1<<((key-1)%8));}
        List events;
        if(descriptor){
            const unsigned short usage=0x90f+key;
            assert(sensor::wacom_panel::descriptorInput(state,events,id,c.size,0x11,&usage,key?1:0));
            for(const auto &e:events)assert(e.reportTag==tag);
        }else if(!sensor::huion_extra::decode(state,events,id,tag,b.data(),c.size) &&
           !sensor::wacom_panel::decode(state,events,id,b.data(),c.size) &&
           !remote(state,events,id,tag,b.data(),c.size) &&
           !(layout&&panel(state,events,*layout,b.data(),c.size)) &&
           !(!layout&&sensor::pad::auxiliary(state,events,id,profile,b.data(),c.size,tag)) &&
           profile)vendor(state,events,*profile,b.data(),c.size,false);
        for(auto &e:events){
            e.time=(stamp+=80);
            if(e.mapped){e.reportId=id;e.reportLength=c.size;e.reportTag=tag;}
            s.control(e);
        }
    };
    bool correct=true;
    for(int k=1;k<=c.keys;++k){
        feed(k,0,0);correct&=s.down.contains(k);
        feed(0,0,0);correct&=s.up.contains(k)&&!s.down.contains(k);
    }
    for(int j=1;j<=c.dials;++j){
        if(extra){feed(0,j,3);feed(0,j,5);feed(0,j,3);}
        else if(express || (pro&&!sensor::wacom_panel::generation3(c.index))){feed(0,j,23);feed(0,j,24);feed(0,j,23);}
        else {feed(0,j,1);feed(0,j,-1);}
        correct&=s.dir.value(j)==3;
    }
    a.most=qMax(a.most,s.steps(m));
    if(correct && m.position() && s.verifiedLayout==m.id && s.complete(::Controls,m) &&
       m.keys==c.keys && m.dials==c.dials && !s.unplaced){
        a.accepted.append(name);
        // Independently exercise the automatic picker with packet metadata
        // alone. No user-selected model, edited catalog, or remembered choices.
        Device detected;detected.vidpid=id;detected.firmware=tag;
        if(descriptor)detected.firmware.clear();
        if(m.id==11 && c.index==11)detected.hardware=s.identity.hardware;
        if(profile)noteProfile(detected,*profile);
        // A wired Deco LW shares its VID/PID with Deco L.
        if(id==L"28BD:0935" && c.size==12)detected.name=L"Deco LW";
        if(extra && c.index==152){detected.firmware.clear();detected.h420Descriptor=true;}
        else if(extra && c.index==153)detected.firmware=L"OEM02_T195_210120";
        else if(id.substr(0,5)==L"256C:"&&!tag.empty())detected.firmware=L"HUION_"+tag+L"_210120";
        bool ambiguous=false;
        int picked=catalog.identify(detected,ambiguous);
        Event probe;probe.mapped=true;probe.reportId=id;probe.reportLength=c.size;probe.reportTag=tag;
        probe.key=1;
        const int canonical=selectedReportModel(probe,detected);
        if(!ambiguous && picked>=0 && canonical>=0 &&
           (picked==canonical || samePanel(canonical,picked)))++a.autoResolved;
    }
}
}
int main(int argc,char**argv){
    QCoreApplication app(argc,argv);
    QTemporaryDir tmp;assert(tmp.isValid());
    assets="assets";storeDir=tmp.path();
    Catalog cat;cat.load();assert(cat.list.size()==238);
    for(const auto *id:{L"28BD:520D",L"28BD:520A"}){
        bool ambiguous=false;
        Device d;d.vidpid=id;d.profileName=L"Xencelabs Pen Display 24";
        assert(cat.identify(d,ambiguous)==-1 && ambiguous);
        for(const auto *other:{L"Xencelabs Pen Display 24+",L"Xencelabs Pen Display 24 Plus",
                              L"Xencelabs Pen Display 16",L"LPH24122",L"XLPH2412",L"LPH2412V"}){
            d.name=other;
            assert(cat.identify(d,ambiguous)==-1 && ambiguous);
        }
        for(const auto *name:{L"Xencelabs Pen Display 24",L"LPH2412U-A",L"LPH2412"}){
            d.name=name;assert(cat.identify(d,ambiguous)==187 && !ambiguous);
        }
        d.name=L"USB";d.firmware=L"UG902_LPH2412_P10";
        assert(cat.identify(d,ambiguous)==187 && !ambiguous);
        d.vidpid=L"28BD:5203";assert(cat.identify(d,ambiguous)!=187);
    }
    QVector<Audit> rows(cat.list.size());
    auto check=[&](const sensor::packet::Controls &c){
        assert(c.index>=0&&c.index<rows.size());
        for(const auto &m:cat.list)
            if(m.id==c.index||sensor::packet::samePanel(c.index,m.id))exercise(cat,m,rows[m.id],c);
    };
    for(auto &c:sensor::packet::xpPanels)check(c);
    for(auto &c:sensor::packet::controls)check(c);
    for(auto &c:sensor::packet::additionalControls)check(c);
    for(auto &c:sensor::packet::huionPanels)check(c);
    for(auto &c:sensor::wacom_panel::layouts)check(c);
    for(auto &c:sensor::huion_extra::layouts)check(c);
    check({L"056A:03B2",192,sensor::wacom_panel::descriptorTag,8,0,193});
    assert(rows.at(76).most==2 && rows.at(76).accepted.isEmpty());
    assert(!rows.at(193).accepted.isEmpty());
    check({L"2FEB:0005",13,L"",6,0,11});
    check({L"2FEB:000B",13,L"",4,1,124});
    // Exercise non-table routes with the same report markers handled by the
    // native parser. Length variants here are examples, not an exhaustive list.
    for(auto c:std::initializer_list<sensor::packet::Controls>{
        {L"056A:0331",13,L"",18,1,234},
        {L"28BD:5202",8,L"",10,1,237},{L"28BD:5203",8,L"",10,1,237},
        {L"28BD:0202",8,L"",11,1,79},
        {L"256C:0069",7,L"T21H",19,1,233},{L"256C:8251",7,L"T21H",19,1,233}
    })check(c);
    for(int length:{7,14}){
        check({L"256C:2008",length,L"M22C",7,2,65});
        check({L"256C:2009",length,L"M22D",8,2,51});
    }
    for(auto &p:sensor::packet::profiles){
        if(sensor::wacom_panel::layout(p.id,p.length) || sensor::packet::View(p.id)==L"2FEB:000B")continue;
        if(p.buttons<1||controlLayout(p.id,p.length,p.tag)||pw600l(p.id,p.tag))continue;
        Event probe;probe.key=1;probe.mapped=true;probe.reportLength=p.length;
        probe.reportId=p.id;probe.reportTag=p.tag;
        int row=reportModel(probe);
        if(row>=0)check({p.id,p.length,p.tag,p.buttons,0,row});
    }

    QByteArray csv="\xef\xbb\xbfID,Model,Keys,Dials,Layout points,Layout image available,Status,Reason,Best simulated key and dial count,Successful synthetic fixtures,Attempted synthetic fixtures,Catalog field verified,Physical hardware tested,Catalog USB IDs,Shared USB IDs with button profiles only (not a match)\r\n";
    QMap<S,int> counts;
    int autoRows=0,autoFixtures=0;
    int positions=0,testable=0,hardwareFlags=0,knownPens=0,total=0;
    for(auto &m:cat.list){
        auto &a=rows[m.id];
        const auto pts=m.map["pts"].toArray();
        bool available=!m.layout.isEmpty()&&QImageReader(m.layout).canRead();
        bool valid=m.position()&&available;
        for(auto xy:pts){
            const auto pair=xy.toArray();valid&=pair.size()>=2;
            for(int i:{0,1})valid&=pair.at(i).toDouble(-1)>=0&&pair.at(i).toDouble(-1)<=1;
        }
        S status,reason;
        const bool applicable=Session::applicable(::Controls,m);
        testable+=applicable;positions+=applicable&&valid;
        hardwareFlags+=m.fieldVerified();knownPens+=m.knownPen();
        if(!applicable){
            if(m.map.contains("companion")){status="separate_remote";reason="Select the bundled controller as a separate unit";}
            else {status="not_applicable";reason="No built-in controls listed";}
        }else if(m.penTap()){status="pen_zones";reason="Top pen zones only. No physical switch or shortcut delivered claim.";}
        else if(!m.keys&&!m.dials){status="unknown_controls";reason="Catalog count unavailable";}
        else if(!available){status="no_image";reason="No control overlay image";}
        else if(!valid){status="reference_only";reason="Geometry, ordering or revision not confirmed";}
        else if(!a.accepted.isEmpty()){
            status="synthetic_match";reason="All control transitions reached matching photo coordinates in simulation";
            if(m.id==193)reason="Simulated eight HID usages. Requires matching live Windows descriptor";
            total+=m.keys+m.dials;
            if(a.autoResolved!=a.accepted.size())qCritical()<<"Automatic mapping mismatch on catalog row"<<m.id;
            assert(a.autoResolved==a.accepted.size());
            ++autoRows;autoFixtures+=a.autoResolved;
        }else if(a.attempted.isEmpty()){status="no_fixture";reason="No matched report route in this replay";}
        else if(a.most>0){status="partial";reason="Only some catalog controls reached matching coordinates";}
        else {status="unconfirmed";reason="No physical key position reached in replay";}
        QStringList common;
        if(status=="no_fixture")for(auto &profile:sensor::packet::profiles){
            const S usb=str(profile.id);
            if(profile.buttons>0&&m.usb.contains(usb,Qt::CaseInsensitive)&&!common.contains(usb))
                common.append(usb);
        }
        ++counts[status];
        QStringList fields{n(m.id),m.name,n(m.keys),n(m.dials),n(pts.size()),available?"yes":"no",status,reason,
            n(a.most),a.accepted.join(" | "),a.attempted.join(" | "),m.fieldVerified()?"yes":"no","no",m.usb,common.join(" | ")};
        for(auto &v:fields)v=quote(v);
        csv+=(fields.join(",")+"\r\n").toUtf8();
    }
    assert(counts["synthetic_match"]>0 && !rows.at(0).accepted.isEmpty());
    qInfo()<<"Catalog rows"<<rows.size()<<"applicable"<<testable<<"eligible layouts"<<positions
           <<"matched controls"<<total<<"catalog field flags"<<hardwareFlags<<"pen profiles"<<knownPens;
    qInfo()<<counts;
    assert(autoRows>=113 && autoRows==counts["synthetic_match"]);
    qInfo()<<"PASS simulated metadata selected the canonical or equivalent panel for"<<autoRows<<"full rows and"<<autoFixtures<<"row/fixture pairs";
    if(!qEnvironmentVariableIsEmpty("MATRIX_PATH")){
        QSaveFile f(qEnvironmentVariable("MATRIX_PATH"));
        if(!f.open(QFile::WriteOnly)||f.write(csv)!=csv.size()||!f.commit())return 2;
    }
    qInfo()<<"PASS synthetic catalog audit only. No physical device or Windows driver was tested.";
}
