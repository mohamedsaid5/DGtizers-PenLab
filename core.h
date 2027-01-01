#pragma once
#include "pen_layouts.h"
#include <QtCore>
#include <QPrinter>
#include <QPrintDialog>
#include <QPainter>
#include <QIcon>
#include <QPixmapCache>
#include <QImageReader>
#include <QFontDatabase>
#include <QScreen>
#include <QDesktopServices>
#include <QClipboard>
#include <QCloseEvent>
#include <QTextDocument>
#include <QPagedPaintDevice>
#include <QApplication>
#include <QWidget>
#include <QFrame>
#include <QBoxLayout>
#include <QGridLayout>
#include <QFormLayout>
#include <QStackedWidget>
#include <QComboBox>
#include <QLabel>
#include <QCheckBox>
#include <QToolButton>
#include <QPushButton>
#include <QAbstractButton>
#include <QListWidget>
#include <QScrollBar>
#include <QScrollArea>
#include <QTableWidget>
#include <QHeaderView>
#include <QLineEdit>
#include <QSpinBox>
#include <QPlainTextEdit>
#include <QProgressBar>
#include <QTextBrowser>
#include <QMessageBox>
#include <QFileDialog>
#include <QInputDialog>
#include <QMenu>
#include <QStyleFactory>
#include <QSplitter>
#include <QStyledItemDelegate>
#include <QShortcut>
#include <QButtonGroup>
#include <QDialogButtonBox>
#include <QSlider>
#include <QPdfWriter>
#include <cmath>
#include "sensor_packets.h"
#include "huion_extra.h"
#include "xp_sdk.h"
#include "wacom_panel.h"
#include "original/catalog18.h"
#include "original/identification.h"
#include "gui/penlab18_text.h"
using std::wstring;
using S = QString;
using Obj = QJsonObject;
using Arr = QJsonArray;
using Device = sensor::Device;
using Event = sensor::Event;
static bool ar = false, dark = false;
static S assets, storeDir;
static S L(const char *en, const char *arab) {
    return S::fromUtf8(ar ? arab : en);
}
static S str(const wstring &w) {
    return S::fromStdWString(w);
}
static S n(int i) {
    return S::number(i);
}
static S num(double x, int p = 1) {
    return S::number(x, 'f', p);
}
static S norm(S s) {
    return penlab18::modelToken(s);
}
static S hx(int x) {
    return S::number(x, 16).toUpper().rightJustified(4, '0');
}
static S na() {
    return QString::fromUtf8("—");
}
static S answer(bool value) {
    return value ? L("Observed", "تم الرصد") : L("Not observed", "لم يُرصد");
}
static S bg() {
    return dark ? "#10161d" : "#f5f6f8";
}
static S card() {
    return dark ? "#1a222c" : "#ffffff";
}
static S ink() {
    return dark ? "#f7f8f8" : "#1c1d24";
}
static S muted() {
    return dark ? "#b3c0cf" : "#606373";
}
static S edge() {
    return dark ? "#303c49" : "#e3e4e9";
}
static S teal() {
    return dark ? "#72daca" : "#156c69";
}
static S successInk(){return dark?"#64d6ac":"#087956";}
static S wash() {
    return dark ? "#1c383b" : "#dff5f0";
}
static S alert() {
    return dark ? "#ffc581" : "#a75913";
}
static S readText(S file) {
    QFile f(file);
    if (!f.open(QFile::ReadOnly) || f.size() > 16000000)
        return {};
    return S::fromUtf8(f.readAll());
}
static QJsonDocument json(S file) {
    return QJsonDocument::fromJson(readText(file).toUtf8());
}
static bool put(S file, const QByteArray &bytes) {
    QSaveFile f(file);
    return f.open(QFile::WriteOnly) && f.write(bytes) == bytes.size() && f.commit();
}
static bool put(S file, Obj o) {
    return put(file, QJsonDocument(o).toJson());
}
static S fileId() {
    return QUuid::createUuid().toString(QUuid::Id128);
}
static S path(S name) {
    return storeDir + "/" + name;
}
struct Model {
    int id = -1;
    S name, code, usb, photo, layout, pen, url;
    int keys = 0, dials = 0, rated = 0;
    bool revision = false, deleted = false;
    Obj map, spec;
    bool screen() const {
        if (spec["display"].toInt())
            return spec["display"].toInt() > 0;
        return name.contains(
            QRegularExpression("kamvas|cintiq|artist|innovator|pen display|one display|dtu-|dth-|turing (pro "
                               "|ultra )?(1[234569]|2[1247])|movink|^Huion GT",
                               QRegularExpression::CaseInsensitiveOption));
    }
    bool remote() const {
        // "remote" in coords.json means a separate bundled controller for 11
        // XP-Pen tablets. The original catalog gives only stand-alone remotes
        // a zero pen rating. An edited name must not change their hardware type.
        if (id >= 0 && id < int(std::size(penlab18::devices)))
            return penlab18::devices[id].ratedLevels == 0;
        if (map.contains("companion") || rated > 0) return false;
        return map["remote"].toBool() ||
               name.contains(QRegularExpression("remote|tourbox|quick keys|keydial|ack05|K30",
                                                QRegularExpression::CaseInsensitiveOption));
    }
    int penChoice=penlayout::unknown;
    bool customPen() const { return penlayout::valid(penChoice); }
    int penLayout() const {
        if(customPen())return penChoice;
        const int supplied=penlayout::bundled(id);
        if(supplied!=penlayout::unknown)return supplied;
        // Existing pen photos contain four landmarks. The fourth landmark on
        // a PW600L is switch 3. Never reinterpret it as a tail eraser.
        const auto z=map["pen"].toArray();
        if(z.size()<4)return penlayout::unknown;
        const bool fourth=z.at(3).toDouble(-1)>=0;
        if(fourth && (id==51||id==65||id==220))return penlayout::encode(3,false);
        const bool first=z.at(1).toDouble(-1)>=0,second=z.at(2).toDouble(-1)>=0;
        if(second&&!first)return penlayout::unknown;
        return penlayout::encode(int(first)+int(second),fourth);
    }
    int penSides() const {return penlayout::sides(penLayout());}
    bool hasTail() const {return penlayout::rear(penLayout());}
    bool thirdSwitch() const {return penSides()==3;}
    bool knownPen() const {return penlayout::valid(penLayout());}
    // Logical 0 = nib, 1..3 = barrel, 4 = physical tail. These are
    // independent of any landmark index on the original pen photograph.
    bool penTarget(int k) const {
        return k==0 || (k>0&&k<=penSides()) || (k==4&&hasTail());
    }
    bool penTap()const {
        return (id==10 || id==14) && map["soft"].toBool() &&
            map["band"].toArray().size()==4 && keys==(id==10?16:10) && !dials;
    }
    bool position() const {
        return id != 232 && !layout.isEmpty() && !map["geometryOnly"].toBool() &&
               !map["experimental"].toBool() && map["pts"].toArray().size() == keys + dials;
    }
    bool fieldVerified() const { return position() && map["fieldVerified"].toBool(); }
    S levels() const {
        return (rated ? n(rated) : na()) + (revision ? L(" · check revision", " · راجع الإصدار") : "");
    }
};
// Full-size gallery assets never replace the calibrated button/pen maps.
static S catalogPhoto(int id) {
    const auto hd=assets+"/gallery/hd-"+n(id)+".jpg";
    if(QFileInfo(hd).isFile())return hd;
    const auto png=assets+"/gallery/hd-"+n(id)+".png";
    if(QFileInfo(png).isFile())return png;
    // Same physical edition and code as the desktop catalog.
    if(id==215 && QFileInfo(assets+"/gallery/1127.jpg").isFile())
        return assets+"/gallery/1127.jpg";
    return assets+"/data/"+n(id)+".jpg";
}
struct Catalog {
    QVector<Model> list;
    Obj edit;
    S file = path("catalog-beta.json");
    void load() {
        list.clear();
        auto models = json(assets + "/data/models.json").array(), specs = json(assets + "/specs.json").array();
        auto coords = json(assets + "/coords.json").object();
        edit = json(file).object();
        for (int i = 0; i < models.size() || (i < 2000 && edit.contains(n(i))); i++) {
            Arr a = models.at(i).toArray();
            Obj o = edit[n(i)].toObject(), spec = specs.at(i).toObject();
            Model m;
            m.id = i;
            m.spec = spec;
            m.map = coords[n(i)].toObject();
            m.name = o["name"].toString(a.at(0).toString());
            m.code = o["code"].toString(a.at(1).toString());
            m.usb = i < models.size() ? a.at(2).toString() : o["usb"].toString();
            if (i==130 && m.usb.isEmpty())m.usb="28BD:2901";
            if (i==187 && m.usb.isEmpty()) m.usb="28BD:520A 28BD:520D";
            if (m.usb.isEmpty())
                for (auto &c:sensor::packet::xpPanels)
                    if (c.index==i) m.usb=S::fromWCharArray(c.id);
            m.photo = catalogPhoto(i);
            S pic = o["image"].toString();
            if (pic.contains(QRegularExpression("^[0-9a-f]{32}\\.png$")) && QFile::exists(path(pic)))
                m.photo = path(pic);
            if (m.map.contains("pts"))
                m.layout = assets + "/map" + n(i) + ".jpg";
            if (m.map.contains("pen"))
                m.pen = assets + "/pen" + n(i) + ".jpg";
            m.keys = m.map["n"].toInt(a.at(3).toString().section(' ', 0, 0).toInt());
            m.dials = m.map["d"].toInt(a.at(4).toString().toInt());
            // Last pre-strip point in these two v18 maps is the display
            // function key. It has no independent programmable switch bit.
            if((i==62 || i==202) && m.dials==1 && m.keys==(i==62?5:7) && m.map["strip"].toBool()){
                auto pts=m.map["pts"].toArray();
                if(pts.size()==m.keys+1){
                    pts.removeAt(m.keys-1);m.map["pts"]=pts;m.map["n"]=--m.keys;
                }
            }
            // The v18 map double-counts each Inspiroy 2 scroller as a key.
            // Drop only the duplicate center point, retaining the actual wheel.
            if(sensor::packet::inspiroy2(i) && m.dials==1 && m.keys==(i==26?7:12)){
                auto pts=m.map["pts"].toArray();
                if(pts.size()==m.keys+1){
                    pts.removeAt(m.keys-1);m.map["pts"]=pts;m.map["n"]=--m.keys;
                }
            }
            // DigiDraw lists 11 shortcuts and two dials. The archived 12th
            // target is the first dial center. Keep this map reference-only.
            if(i==232 && m.keys==12 && m.dials==2){
                auto points=m.map["pts"].toArray();
                if(points.size()==14 && m.map["dialPush"].toArray()==Arr{12}){
                    points.removeAt(11);m.keys=11;m.map["n"]=11;
                    m.map["pts"]=points;m.map.remove("dialPush");
                }
            }
            m.deleted = o["deleted"].toBool();
            m.rated = o["levels"].toInt(spec["levels"].toInt());
            m.url = spec["source"].toString();
            m.revision = spec["revision"].toBool();
            list.append(m);
        }
    }
    Model get(int i) const { return list.value(i); }
    int identify(const Device &d, bool &ambiguous) const {
        const S id = str(d.vidpid).trimmed().toUpper();
        const S label = norm(str(d.name)), hardware = norm(str(d.hardware)), profile = norm(str(d.profileName));
        const S desc = label + " " + hardware + " " + profile;
        const S fw = norm(str(d.firmware));
        // Xencelabs Pen Display 24 firmware variants. Never infer controls
        // from a pen packet, product ID alone or a manually assigned profile.
        if (id=="28BD:520D" || id=="28BD:520A") {
            static const QRegularExpression model(
                R"((?:^|[^A-Z0-9])(?:LPH[-_ ]?2412(?:U(?:[-_ ]?A)?)?|XENCELABS[ _-]*PEN[ _-]*DISPLAY[ _-]*24)(?![A-Z0-9]|[ _-]*(?:[+]|PLUS)))");
            const bool match=str(d.name).toUpper().contains(model) || str(d.hardware).toUpper().contains(model)
                             || str(d.firmware).toUpper().contains(model);
            ambiguous=!match || list.size()<=187 || list.at(187).deleted;
            return ambiguous?-1:187;
        }
        // T0640 alone does not distinguish plain, K and KD revisions.
        const auto bosto=sensor::packet::bostoCode(d);
        if(!bosto.empty()){
            const int row=bosto==L"T640K"?20:bosto==L"T430K"?18:bosto==L"T1060K"?15:-1;
            ambiguous=row<0 || row>=list.size() || list.at(row).deleted;
            return ambiguous?-1:row;
        }
        // Only disambiguate shared identifiers with actual model/revision evidence.
        // A USB-only BOSTO 16HD is not one of the catalogued T-series devices.
        if (id == "0ED1:7821" && !desc.contains("BTX7") && !desc.contains("BT101C")) {
            ambiguous = true;
            return -1;
        }
        S tag = str(d.firmware).toUpper();
        if (tag.startsWith("HUION_")) tag = tag.section('_', 1, 1);
        int hardwareRow = -1;
        if (id.startsWith("256C:") && !tag.isEmpty()) {
            for (const auto &row : penlab18::huion)
                if (id == "256C:" + hx(row.product) &&
                    tag == S::fromLatin1(row.firmware.data(), int(row.firmware.size())).toUpper())
                    hardwareRow = row.modelIndex;
            for(const auto &c:sensor::packet::huionPanels)
                if(id==S::fromWCharArray(c.id) && tag==S::fromWCharArray(c.firmware))hardwareRow=c.index;
            if (id == "256C:2008" && tag == "M22C") hardwareRow = 65;
            if (id == "256C:2009" && tag == "M22D") hardwareRow = 51;
            if ((id == "256C:0069" || id == "256C:8251") && tag == "T21H") hardwareRow = 233;
        }
        if(const int extra=sensor::huion_extra::model(d);extra>=0)hardwareRow=extra;
        if(id.startsWith("256C:") && (desc.contains("FREGOM") || desc.contains("L610")))hardwareRow=29;
        if(id.startsWith("256C:") && (desc.contains("FREGOS") || desc.contains("L310")))hardwareRow=28;
        if (id == "28BD:0935") {
            // Same VID/PID for Deco L and LW. Require actual variant evidence.
            if (desc.contains("DECOLW") || desc.contains("IT1060B")) hardwareRow=103;
            else if (desc.contains("DECOL") || desc.contains("IT1060")) hardwareRow=104;
        }
        if (id == "28BD:5202" || id == "28BD:5203") hardwareRow = 237;
        // A contradictory printed revision takes precedence over a shared PID.
        if(id=="2FEB:0008" && (label+" "+hardware).contains(QRegularExpression("VK1060(PRO|PLUS|V[2-9])|VO1060|VK106[1-9]"))){
            ambiguous=true;return -1;
        }
        if (id == "2FEB:0008") hardwareRow = 17;
        if (id == "2FEB:000B") hardwareRow = 124;
        if (id == "2FEB:0005") hardwareRow = desc.contains("VK640V2") ? 11 : 125;
        if (id == "2FEB:0009") hardwareRow = 21;
        int best = 0, result = -1;
        ambiguous = false;
        for (const Model &m : list) {
            if (m.deleted) continue;
            if(m.id==15||m.id==18||m.id==20)continue; // T-series variants are matched above
            if (id.startsWith("2FEB:") && m.id != hardwareRow && m.id < int(std::size(penlab18::devices))) continue;
            if ((desc.contains("BOSTO") || id == "0ED1:7821") && !m.name.contains("BOSTO", Qt::CaseInsensitive)) continue;
            S code = norm(m.code), sig = norm(m.map["code"].toString());
            int score = m.id == hardwareRow ? 350 : 0;
            if (m.id != hardwareRow && !id.isEmpty() && !m.usb.isEmpty() && !m.usb.contains(id, Qt::CaseInsensitive))
                continue;
            if (!id.isEmpty() && m.usb.contains(id, Qt::CaseInsensitive))
                score += 60;
            if (sig.size() >= 5 && fw.startsWith(sig))
                score += 100;
            if (code.size() >= 4 && desc.contains(code))
                score += 30 + qMin(25, code.size());
            S name = norm(m.name);
            if (!name.isEmpty() && (name == label || name == hardware || name == profile))
                score += 100;
            if (desc.contains("KAMVAS13GEN3") && name.contains("KAMVAS13GEN3"))
                score += 95;
            if ((desc.contains("KEYDIALK30") || desc.contains("KDIALK30") ||
                 desc.contains("DIGIDRAWTURINGK30")) && m.id == 232)
                score += 95;
            if (m.id == 74 && desc.contains("BOSTO") && desc.contains("P70"))
                score += 80;
            if (desc.contains("BT101C") && ((m.id == 50 && (desc.contains("GRAY") || desc.contains("GREY"))) ||
                                          (m.id == 228 && desc.contains("BLUE"))))
                score += 80;
            if (desc.contains("BTX7") && m.id == 227)
                score += 80;
            if (m.id == 0 && (desc.contains("G960SPLUS") || id == "28BD:0918"))
                score += 110;
            if (id.startsWith("2FEB:") && m.name.contains("VEIKK", Qt::CaseInsensitive) && desc.contains(code) &&
                !code.isEmpty())
                score += 50;
            if (score > best) {
                best = score;
                result = m.id;
                ambiguous = false;
            } else if (score && score == best)
                ambiguous = true;
        }
        if ((str(d.name).contains("?") && d.profileName.empty()) ||
            (id == "2FEB:0009" && d.profileName.empty()) ||
            (id == "256C:2008" && hardwareRow < 0 && !desc.contains("KAMVAS13GEN3")))
            ambiguous = true;
        return result;
    }
};
// Task identifiers are also the persisted v18 lastTask row indices.
enum Task {
    Pressure, Tilt, PenKeys, Jitter, Draw, Coverage, Horizontal, Diagonal,
    Rate, Photo, Controls, Parallax, Touch, Palm, Stress, Curve, Dropouts, Count
};
static_assert(Dropouts == penlab18::tasks.size(), "Original task count");
static S taskText(penlab18::Text value) {
    auto text = value.get(ar);
    return S::fromUtf8(text.data(), int(text.size()));
}
#include "continuity.h"
static S taskName(int i) {
    if(i==Dropouts)return L("Pen dropouts","تقطيع القلم");
    return i >= 0 && i < Count ? taskText(penlab18::tasks[i].label) : S();
}
static S taskHint(int i) {
    if(i==Dropouts)return L("Trace six rows twice in opposite directions. Lift between rows.",
                            "اتبع الصفوف الستة مرتين في اتجاهين عكس بعض. ارفع السن بين الصفوف.");
    return i >= 0 && i < Count ? taskText(penlab18::tasks[i].hint) : S();
}
static bool basicTask(int i) {
    return i == Pressure || i == Tilt || i == PenKeys || i == Draw || i == Coverage || i == Controls;
}

// A picture picked in the catalog never determines the identity of an input packet.
static int reportModel(const Event &e) {
    if (!e.mapped || e.reportLength < 1 || e.reportId.empty()) return -1;
    const auto &id = e.reportId;
    const auto &tag = e.reportTag;
    const auto length = e.reportLength;
    if(const auto *h=sensor::huion_extra::layout(id,length,tag))
        return e.key<=h->keys && e.dial<=h->dials ? h->index : -1;
    if(tag==sensor::wacom_panel::descriptorTag && sensor::wacom_panel::descriptorControls(id,length))
        return e.key>=1 && e.key<=8 && !e.dial ? 193 : -1;
    if(const auto *wc=sensor::wacom_panel::layout(id,length))
        return e.key<=wc->keys && e.dial<=wc->dials ? wc->index : -1;
    if (id == L"056A:0331" && length >= 13) return 234;
    if ((id == L"28BD:5202" || id == L"28BD:5203") && length >= 8) return 237;
    if (id == L"28BD:0202" && length >= 8) return 79;
    if ((id == L"256C:0069" || id == L"256C:8251") && tag == L"T21H" && length >= 7) return 233;
    if (id == L"256C:2008" && tag == L"M22C" && (length==7 || length==14)) return 65;
    if (id == L"256C:2009" && tag == L"M22D" && (length==7 || length==14)) return 51;
    const auto *c = sensor::packet::controlLayout(id, length, tag);
    if (c) {
        if (e.key > c->keys || e.dial > c->dials) return -1;
        return c->index;
    }
    const auto *profile = sensor::packet::identify(id, length, tag);
    if (!profile || (e.key && e.key > profile->buttons)) return -1;
    if (id == L"256C:2008" && tag == L"M22C") return 65;
    if (id == L"2FEB:0008") return 17;
    if (id == L"2FEB:0005" && length==13 && e.key>=1 && e.key<=6 && !e.dial) return 125;
    if (id == L"2FEB:0009") return 21;
    if (id == L"2FEB:000B" && length==13 && e.key<=4 && e.dial<=1) return 124;
    return -1;
}
// The V2 uses the same six photo coordinates. A manual choice of photo
// does not supply the hardware revision. Never use this for pen scaling.
static int selectedReportModel(const Event &e, const Device &d) {
    const int row=reportModel(e);
    if(row==125 && d.vidpid==L"2FEB:0005" &&
        (norm(str(d.hardware)).contains("VK640V2") ||
         norm(str(d.name)).contains("VK640V2")))return 11;
    return row;
}
struct Point {
    double x, y, p;
    bool start, erase;
};
#include "evidence.h"
#include "panel_check.h"
struct Session {
    inspection::Evidence probe;
    PanelCheck panel;
    PadEcho echo;
    void leavePanel(){
        panel.interrupt();echo.clear();down.clear();pressed.clear();cancelTap();
        panelPenTime=-1;panelPenPackets=0;panelPenPressure=-1;
    }
    Obj service;
    int profile=0;
    QVector<Point> undone;
    QStringList notices;
    void notify(S msg){if(notices.size()>=50)notices.removeFirst();notices.prepend(QTime::currentTime().toString("HH:mm:ss")+"   "+msg);}

    Device identity;
    int model = -1, task = Pressure;
    int penOverride=penlayout::unknown;
    Model penModel(Model m) const {
        if(!m.remote()&&penlayout::valid(penOverride)){
            if(m.penLayout()!=penOverride)m.pen.clear();
            m.penChoice=penOverride;
        }
        return m;
    }
    // Physical input, the catalog geometry and manual observations are independent.
    // Counts and cursors belong to this tablet's current inspection only.
    QMap<int,int> operatorMarks,penMarks;
    bool penSelected=false;
    int operatorFocus=1,penFocus=0,operatorKeys=-1,operatorDials=-1;
    struct ManualChange {int id,prior;};
    QVector<ManualChange> keyHistory,penHistory;
    int keyCount(const Model &m) const {return qBound(0,operatorKeys<0?m.keys:operatorKeys,64);}
    int dialCount(const Model &m) const {return qBound(0,operatorDials<0?m.dials:operatorDials,16);}
    bool changedLayout(const Model &m) const {return keyCount(m)!=m.keys||dialCount(m)!=m.dials;}
    const QMap<int,int>& marksFor(int i) const {return i==PenKeys?penMarks:operatorMarks;}
    bool markedFault(int i) const {
        return (i==PenKeys||i==Controls)&&marksFor(i).values().contains(-1);
    }
    int manualTotal(int i,const Model &m) const {
        if(i==Controls)return keyCount(m)+2*dialCount(m);
        if(i!=PenKeys)return 0;
        return m.knownPen()?1+m.penSides()+int(m.hasTail()):5;
    }
    bool manualDone(int i,const Model &m)const{
        const int count=manualTotal(i,m);
        return count>0&&marksFor(i).size()==count;
    }
    bool manualReview(int i,const Model &m) const {
        if(i==Controls)return changedLayout(m)||markedFault(i)||(!operatorMarks.isEmpty()&&!controlsPassed(m));
        if(i==PenKeys)return markedFault(i)||(!penMarks.isEmpty()&&!complete(PenKeys,m));
        return false;
    }
    void clearPenMarks(){penMarks.clear();penHistory.clear();penFocus=0;penSelected=false;}
    void clearKeyMarks(){operatorMarks.clear();keyHistory.clear();operatorFocus=1;}
    void resetManualLayout(){clearKeyMarks();clearPenMarks();operatorKeys=operatorDials=-1;}
    bool manual = false, ambig = false, running = false, dirty = false, direct = false;
    S id, source, note, serial, lastSignal;
    bool lastSignalMapped = false;
    bool sdkReady=false, sdkOwn=false, hidOwn=false;
    int sdkTransitions=0;
    xpsdk::Decoder sdkDecoder;
    void sdkConnected(bool ready) {
        if(sdkOwn){down.clear();echo.clear();if(!ready)panel.interrupt();}
        sdkDecoder={};sdkOwn=false;sdkReady=ready;
    }
    // A soft-key zone is location evidence only. Never synthesize electronics,
    // shortcut delivery or a hardware switch pass from the coordinates.
    int tapHeld=0,tapPointer=-1,tapRecent=0;
    qint64 tapAt=0;
    QSet<int> tapped;
    void cancelTap(){tapHeld=0;tapPointer=-1;}
    void penTap(const Model &m,const Event &e){
        if(!running || task!=Controls || !e.pen || e.penButtonsOnly ||
           !m.penTap() || !m.position() || ambig || model!=m.id)return;
        const auto fw=str(identity.firmware).toUpper();
        const auto desc=norm(str(identity.hardware)+str(identity.name));
        const bool fwMatches=fw==m.map["code"].toString() || fw.startsWith(m.map["code"].toString()+"_");
        if(fw.startsWith("TURING_")&&!fwMatches)return;
        if(!fwMatches && !desc.contains(m.id==10?"TW610":"TW410") &&
           !desc.contains(m.id==10?"TURINGSMARTM":"TURINGSMARTS"))return;
        if(e.cancelled){cancelTap();return;}
        if(!e.contact){
            if(e.pointerId==tapPointer){
                if(tapHeld && !e.eraser){tapped.insert(tapHeld);dirty=true;}
                cancelTap();
            }
            return;
        }
        int zone=0;
        if(!e.eraser && e.x>=0 && e.y>=0 && e.x<=1 && e.y<=1){
            const auto band=m.map["band"].toArray();
            const double x0=band.at(0).toDouble(),x1=band.at(1).toDouble();
            if(x1>x0 && e.x>=x0 && e.x<x1 && e.y>=band.at(2).toDouble() && e.y<=band.at(3).toDouble()){
                const double cell=m.keys*(e.x-x0)/(x1-x0);
                // Ignore ambiguous margins between zones.
                if(cell-int(cell)>.1 && cell-int(cell)<.9)zone=1+int(cell);
            }
        }
        if(tapPointer>=0){
            if(tapPointer==e.pointerId && zone!=tapHeld)tapHeld=0;
            return;
        }
        tapPointer=e.pointerId;tapHeld=zone;
        if(zone){tapAt=QDateTime::currentMSecsSinceEpoch();tapRecent=zone;}
    }
    int hardwareTransitions=0, shortcutTransitions=0;
    S lastHardware;
    bool shortcutOnly()const{
        return !lastSignalMapped && (lastSignal.startsWith("Tablet shortcut") ||
            lastSignal.startsWith("Tablet combo") || lastSignal.startsWith("Consumer control"));
    }
    S hardwareLabel()const{
        if(lastHardware.isEmpty() || verifiedLayout!=model || ambig)return {};
        return L("Last hardware ID   ","آخر إشارة مؤكدة   ")+lastHardware;
    }
    S signalText() const {
        if(panel.temporary&&panel.verified&&panel.preview)
            return L("Shortcut preview · K","معاينة الاختصار · K")+n(panel.preview);
        if(shortcutOnly() && !hardwareLabel().isEmpty())return hardwareLabel();
        if(shortcutOnly())return L("Shortcut received","تم رصد اختصار");
        if(lastSignalMapped&&!lastHardware.isEmpty())return lastHardware;
        if(!ar)return lastSignal;
        S text=lastSignal;
        return text.replace("GT-221 Pro paired keys","GT-221 Pro · زوج الأزرار").replace("BOSTO · signal","BOSTO · إشارة")
            .replace("BOSTO · scroll","BOSTO · تمرير").replace("Tablet shortcut","اختصار التابلت").replace("Tablet combo","اختصار مركّب")
            .replace("Consumer control","تحكّم وسائط").replace("Tablet wheel","تمرير رأسي")
            .replace("Tablet pan","تمرير أفقي");
    }
    S signalSource() const {
        if (lastSignal.isEmpty()) return {};
        if(panel.testing||panel.verified||panel.failed)return panel.instruction();
        if(shortcutOnly()&&echo.suppressed>0&&!unplaced)return L("Hardware + shortcut counted once","الإشارة والاختصار اتحسبوا مرة واحدة");
        if(shortcutOnly())return lastHardware.isEmpty()?
            L("Shortcut only. No physical button ID.","وصل اختصار بس. رقم الزر الفعلي مش ظاهر."):
            L("Separate shortcut. Last hardware ID kept.","اختصار منفصل. آخر رقم مؤكد محفوظ.");
        return lastSignalMapped ? L("Matched report · verify position", "التقرير مطابق · راجع مكان الزر")
                                : L("Signal received · position unconfirmed", "وصلت الإشارة · المكان غير مؤكّد");
    }
    QVector<Point> strokes;
    // Keep just one additional bounded canvas per physical session. Navigating away
    // from free drawing must not discard the operator's drawing or mix devices.
    QVector<Point> savedDrawing;
    QVector<double> curve;
    QSet<int> cells, edges, oldMissing, fine, medium, seen, up, down, touches;
    int gridMode=0;
    int priorSource=-1;
    quint64 usbRevisionAtReset=0;
    int gridCols() const {return 8<<qBound(0,gridMode,2);}
    int gridRows() const {return 6<<qBound(0,gridMode,2);}
    int gridSize() const {return gridCols()*gridRows();}
    const QSet<int> &gridHits() const {return gridMode==2?fine:gridMode==1?medium:cells;}
    // Count the window and the hardware independently. A complete small
    // window never proves that every corner of the physical pad was reached.
    QSet<int> physicalCells[3],physicalEdges;
    int physicalHits() const { return physicalCells[qBound(0,gridMode,2)].size(); }
    bool physicalCoverage() const {return physicalHits()==gridSize()&&physicalEdges.size()==4;}
    void resetPhysical(){
        for(auto &grid:physicalCells)grid.clear();
        physicalEdges.clear();
    }
    void samplePhysical(double px,double py){
        if(!(px>=0 && px<=1 && py>=0 && py<=1))return;
        for(int i=0;i<3;++i){
            const int cols=8<<i,rows=6<<i;
            physicalCells[i].insert(qMin(cols-1,int(px*cols))+cols*qMin(rows-1,int(py*rows)));
        }
        if(px<=.02)physicalEdges<<0;
        if(px>=.98)physicalEdges<<1;
        if(py<=.02)physicalEdges<<2;
        if(py>=.98)physicalEdges<<3;
    }
    S coverageHint()const {
        if(coverageSource<0)return L("Trace the grid with your pen.","مرّر القلم على الشبكة.");
        if(!physicalHits())return L("Canvas only. Tablet axes unavailable.","لوحة الرسم فقط. محاور التابلت مش متاحة.");
        return L("Tablet   ","سطح التابلت   ")+n(physicalHits())+"/"+n(gridSize())+
               L("   ·   edges   ","   ·   الحواف   ")+n(physicalEdges.size())+"/4";
    }
    QSet<int> priorMedium, priorFine;
    const QSet<int> &misses() const {return gridMode==2?priorFine:gridMode==1?priorMedium:oldMissing;}
    bool side3=false, b3=false, eraseModeSeen=false, tipSeen=false;
    bool rawB1=false,rawB2=false,rawB3=false,rawRub=false;
    bool pointB1=false,pointB2=false,pointB3=false,pointRub=false;
    qint64 panelPenTime=-1;
    int panelPenPackets=0,panelPenPressure=-1;
    bool rawEraseMode=false,pointEraseMode=false,genericSide=false;
    bool provisionalErase=false,unknownContact=false,unassignedSeen=false;
    bool nibLive()const{return contact&&!rub&&!b1&&!b2&&!b3&&!genericSide&&!provisionalErase&&!unknownContact;}
    bool liveSide(int i) const {return i==1?b1:i==2?b2:i==3&&b3;}
    bool switchSeen(int i) const {return i==1?side:i==2?side2:i==3&&side3;}
    bool penDone(const Model &,int k) const {
        return k==0?tipSeen:k==4?eraser:switchSeen(k);
    }
    bool penMismatch(const Model &m) const {
        return m.knownPen()&&((side&&!m.penTarget(1))||(side2&&!m.penTarget(2))||
                              (side3&&!m.penTarget(3))||(eraser&&!m.hasTail()));
    }
    // Independent switch and pointer streams. A pressure sample must never
    // release a held raw button, or vice versa.
    void switches(const Event &e) {
        bool &s1=e.penButtonsOnly?rawB1:pointB1, &s2=e.penButtonsOnly?rawB2:pointB2;
        bool &s3=e.penButtonsOnly?rawB3:pointB3, &end=e.penButtonsOnly?rawRub:pointRub;
        if(!e.penButtonsOnly)genericSide=e.genericBarrel&&e.side;
        s1=e.side; s2=e.side2; s3=e.side3; end=e.eraser && !e.eraseModeOnly;
        b2=pointB2||rawB2; b3=pointB3||rawB3;
        if(e.penButtonsOnly)rawEraseMode=e.eraser&&e.eraseModeOnly;
        else pointEraseMode=e.eraser&&e.eraseModeOnly;
        provisionalErase=pointEraseMode||rawEraseMode;
        // Ink can echo the same secondary switch as BARREL and/or erase
        // mode. Discard that generic echo, so a later HID release cannot
        // turn it into a new primary press. An explicit primary still wins.
        if(genericSide){
            pointB1=false;
            if(!e.penButtonsOnly&&!rawB1&&!b2&&!b3&&!provisionalErase&&!pointRub&&!rawRub)
                unassignedSeen=true;
        }
        b1=rawB1||pointB1;
        rub=(rawRub||pointRub) && !(b1||b2||b3);
        side|=b1; side2|=b2; side3|=b3;
        eraseModeSeen |= e.eraser && e.eraseModeOnly;
        if(!e.penButtonsOnly && e.contact) {
            unknownContact=e.maximum>e.minimum && (e.value<=e.minimum||e.value>e.maximum);
            if(!unknownContact){
                if(rub)eraser=true;
                else if(!genericSide&&!provisionalErase&&!b1&&!b2&&!b3)tipSeen=true;
            }
        }
    }
    QHash<int, int> dir, spin;
    QHash<int, uint> pressed;
    int battery = -1;
    int verifiedLayout = -1, unplaced = 0, signalDelta = 0;
    bool hasChange = false, tiltLeft = false, tiltRight = false;
    qint64 change = 0;
    quint64 strokeRevision = 0;
    QHash<int, qint64> keyFlash, dialFlash;
    QHash<int, int> dialDelta;
    bool rawPressure = false;
    Continuity continuity;
    int coverageSource = -1;
    int current = -1, low = 0, max = -1, peak = -1, first = -1, samples = 0, tilt = -1, tiltX = 0, tiltY = 0,
        gaps = 0, delay = 0, maxTouches = 0, pulses = 0;
    int lastKey = 0, lastDial = 0, parallax = 0;
    QSet<int> values;
    uint prev = 0;
    qint64 elapsed = 0, stress = 0;
    int intervals = 0;
    bool contact = false, hover = false, side = false, side2 = false, eraser = false, b1 = false, b2 = false,
         rub = false, light = false, rose = false, lifted = false, zero = false, overlap = false;
    bool lineActive = false, rawArea = false, havePoint = false;
    int activePointer=0;
    bool pointerLeft(int id){
        if(id<=0)return false;
        if(touches.remove(id)){touchPoints.remove(id);return true;}
        if(id!=activePointer)return false;
        endPenStroke();return true;
    }
    int jitterN = 0;
    double jx = 0, jy = 0, jm = 0;
    double error[2] = {};
    int lineN[2] = {};
    double x = .5, y = .5, pressure = -1, travel = 0;
    // A session retains its live pressure graph and overall performance counters.
    // Exercise evidence is separate so drawing never finishes an unrelated step.
    static constexpr int lineBands = 10;
    static constexpr double lineTolerance = .055;
    QSet<int> lineSteps[2], pressureValues, curveValues;
    int lineHits[2] = {}, drawSamples = 0;
    int strokeSamples=0, longestSamples=0, strokesStarted=0;
    double strokeTravel=0, longestStroke=0;
    bool drawComplete=false;
    QVector<double> curveTrace;
    QHash<int,QPointF> touchPoints;
    int rateIntervals = 0, rateGaps = 0, stepDelay = 0, stressSamples = 0;
    qint64 rateElapsed = 0;
    double curveLow = 1., curveHigh = 0., palmTravel = 0., anchorX = 0., anchorY = 0.;
    bool photoReviewed = false, palmReviewed = false, palmStray = false, palmDrawn = false;
    bool jitterMoved = false;
    int stepRate() const { return rateElapsed ? int(qint64(rateIntervals) * 1000 / rateElapsed) : 0; }
    qint64 lastFlash = 0;
    void endPenStroke() {
        probe.stop();
        activePointer=0;
        if(task==Dropouts)continuity.interrupt();
        if (!zero) {
            light = rose = lifted = false;
            pressureValues.clear();
        }
        lineActive = contact = havePoint = b1 = b2 = b3 = rub = false;
        rawB1=rawB2=rawB3=rawRub=pointB1=pointB2=pointB3=pointRub=false;
        unassignedSeen=provisionalErase=unknownContact=rawEraseMode=pointEraseMode=genericSide=false;
        hasChange = false;
        change = 0;
        current = -1;
        pressure = -1;
        prev = 0;
    }
    void endStroke(){
        endPenStroke();
        touches.clear();
        touchPoints.clear();
    }
    void changeTask(int i) {
        if(i!=task)probe.finish();
        if(task==Draw)undone.clear();
        if (task == Controls && i != Controls) {
            // A release on a different screen cannot finish a pending switch check.
            leavePanel();
        }
        endStroke();
        const int dest=i>=0&&i<Count?i:Pressure;
        if(task==Draw){
            savedDrawing.clear();
            if(dest!=Draw)savedDrawing.swap(strokes);
        }
        strokes.clear();
        if(dest==Draw && task!=Draw)strokes.swap(savedDrawing);
        ++strokeRevision;
        task=dest;
    }
    void clearLine(int i) {
        lineN[i] = lineHits[i] = 0;
        error[i] = 0.;
        lineSteps[i].clear();
    }
    void clearJitter() {
        jitterN = 0;
        jm = jx = jy = 0.;
        jitterMoved = false;
    }
    void clearCurve() {
        curveTrace.clear();
        curveValues.clear();
        curveLow = 1.;
        curveHigh = 0.;
    }
    void clearPressure() {
        current = peak = first = -1;
        hasChange = false;
        change = 0;
        pressure = -1.;
        curve.clear();
        values.clear();
        pressureValues.clear();
        light = rose = lifted = zero = false;
    }
    void restartTask() {
        if(probe.trial.id>=0)probe.trial.begin(probe.trial.id);
        dirty = true;
        if (task == Coverage) {
            retry();
            return;
        }
        changeTask(task);
        switch (task) {
        case Pressure: clearPressure(); probe.nib={}; break;
        case Tilt:
            tiltLeft = tiltRight = hover = false;
            tilt = -1;
            tiltX = tiltY = 0;
            break;
        case PenKeys: clearPenMarks();probe.rubber={};side = side2 = side3 = eraser = tipSeen = eraseModeSeen = false; break;
        case Jitter: clearJitter(); break;
        case Dropouts: probe.ab[0]={};probe.ab[1]={};continuity=Continuity{}; break;
        case Draw: drawComplete=false; travel=strokeTravel=longestStroke=0.; drawSamples=strokeSamples=longestSamples=strokesStarted=0; break;
        case Horizontal: case Diagonal: clearLine(task == Diagonal); break;
        case Rate:
            rateIntervals = rateGaps = stepDelay = 0;
            rateElapsed = 0;
            break;
        case Photo: photoReviewed = false; break;
        case Controls:
            clearKeyMarks();
            panel.reset();echo={};
            probe.clearButtons();sdkDecoder={};sdkOwn=hidOwn=false;sdkTransitions=0;
            verifiedLayout = -1;
            cancelTap();tapped.clear();tapAt=0;tapRecent=0;
            lastKey = lastDial = unplaced = signalDelta = pulses = 0;
            lastFlash = 0;
            lastSignalMapped = false;
            lastSignal.clear();lastHardware.clear();hardwareTransitions=shortcutTransitions=0;
            seen.clear(); up.clear(); down.clear(); pressed.clear();
            dir.clear(); spin.clear(); keyFlash.clear(); dialFlash.clear(); dialDelta.clear();
            break;
        case Parallax: parallax = 0; break;
        case Touch: maxTouches = 0; break;
        case Palm:
            palmTravel = 0.;
            overlap = palmDrawn = palmReviewed = palmStray = false;
            break;
        case Stress: stress = stressSamples = 0; break;
        case Curve: clearCurve(); break;
        default: break;
        }
    }
    bool sdkAllowed()const{
        return running && task==Controls && !manual && !direct && !ambig &&
               xpsdk::eligible(identity.vidpid,model);
    }
    void sdkPacket(int type,int status,unsigned mask,unsigned vk,int wheel){
        if(!sdkReady||!sdkAllowed()||hidOwn)return;
        using D=xpsdk::Decoder;
        int value=0;
        auto action=sdkDecoder.consume(type,status,mask,vk,wheel,penlab18::devices[model].nKeys,value);
        if(action==D::Ignore)return;
        Event e;
        e.reportId=identity.vidpid;
        e.time=uint32_t(QDateTime::currentMSecsSinceEpoch());
        if(action==D::Press||action==D::Release){
            e.signalName=L"XPPen SDK";e.key=value;e.mapped=true;e.pressed=action==D::Press;
        }else{
            if(action==D::Cancel&&sdkOwn)down.clear();
            e.signalName=action==D::Turn?L"Tablet wheel · SDK":action==D::Virtual?L"Tablet shortcut · SDK":L"XPPen SDK · ?";
            e.delta=action==D::Turn?value:0;
        }
        control(e,true);
    }
    void control(const Event &e, bool sdk=false) {
        if(e.key>0 && ((sdk && hidOwn)||(!sdk && sdkOwn)))return;
        if (!e.key && !e.dial && !e.signalName.size())
            return;
        dirty = true;
        lastFlash = QDateTime::currentMSecsSinceEpoch();
        lastSignal = str(e.signalName);
        signalDelta = e.delta;
        int actual = sdk ? (sdkReady && sdkAllowed() && e.key>0 && !e.dial ? model:-1)
                         : selectedReportModel(e,identity);
        if(sensor::packet::samePanel(actual,model))actual=model;
        bool hasReport = e.reportLength > 0 || !e.reportId.empty();
        bool allow = e.mapped && !ambig && ((e.key > 0) != (e.dial > 0)) && e.key >= 0 && e.dial >= 0 &&
                     e.key <= 64 && e.dial <= 16 && (!e.dial || e.delta);
        if (hasReport) {
            allow = allow && actual >= 0 && actual == model && model < int(std::size(penlab18::devices)) &&
                    (identity.vidpid.empty() || identity.vidpid == e.reportId);
            if (allow) {
                const auto &row = penlab18::devices[model];
                allow = !row.geometryOnly && !row.experimental && model != 232 &&
                        e.key <= row.nKeys && e.dial <= row.nDials &&
                        (e.key ? e.key : row.nKeys + e.dial) <= row.pointCount;
            }
        }
        // Legacy events without the endpoint metadata are allowed numeric feedback only.
        if (allow && hasReport && verifiedLayout != actual) {
            // Never promote earlier unidentified presses into a confirmed switch position.
            seen.clear(); up.clear(); down.clear(); pressed.clear();
            dir.clear(); spin.clear(); keyFlash.clear(); dialFlash.clear(); dialDelta.clear();
            lastKey = lastDial = 0;
            verifiedLayout = actual;
        }
        if(allow && hasReport && !panel.source(e,sdk)){
            // Do not stitch two different packet formats into a single pass.
            seen.clear();up.clear();down.clear();dir.clear();pressed.clear();
            echo.clear();allow=false;
        }
        lastSignalMapped = allow && hasReport;
        probe.signal(e,lastSignalMapped,down.contains(e.key),sdk);
        if (!lastSignalMapped){
            ++unplaced;
            if(shortcutOnly()){
                ++shortcutTransitions;
                const int token=PadEcho::token(lastSignal);
                if(token){
                    if(echo.update(false,token,e.pressed))unplaced=qMax(0,unplaced-2);
                    if(!hardwareTransitions)panel.firstShortcut(token,e.pressed);
                    panel.shortcut(token,e.pressed);
                }
            }
        }else{
            if(e.key>0){
                if(sdk){sdkOwn=true;++sdkTransitions;}
                else hidOwn=true;
            }
            ++hardwareTransitions;
            if(e.key&&echo.update(true,e.key,e.pressed))unplaced=qMax(0,unplaced-2);
            if(panel.testing&&!panel.temporary)
                panel.feed(e.key?e.key:100+e.dial,e.pressed,e.dial?e.delta:0);
            const int location=panel.index(e.key?e.key:100+e.dial);
            lastHardware=e.key ? S("K")+n(location)+(e.pressed?" ↓":" ↑"):
                                   S("D")+n(qAbs(location)-100)+((e.delta>0)==(location>0)?" ↻":" ↺");
        }
        if (e.key) {
            if(lastSignalMapped)lastSignal += "  K" + n(e.key) + (e.pressed ? " ↓" : " ↑");
            if (allow && (hasReport || verifiedLayout < 0)) {
                keyFlash[e.key] = lastFlash;
                lastKey = e.key;
                if (e.pressed) {
                    if (pressed.contains(e.key) && e.time - pressed.value(e.key) < 30)
                        ++pulses;
                    pressed[e.key] = e.time;
                    seen.insert(e.key);
                    down.insert(e.key);
                } else if (down.remove(e.key))
                    up.insert(e.key);
            }
        }
        if (e.dial && e.delta) {
            // A system scroll axis is not a physical wheel number.
            lastSignal += (lastSignalMapped ? "  D"+n(e.dial) : S()) + (e.delta > 0 ? " ↻ " : " ↺ ") + n(e.delta);
            if (allow && (hasReport || verifiedLayout < 0)) {
                dialFlash[e.dial] = lastFlash;
                dialDelta[e.dial] = e.delta;
                lastDial = e.dial;
                dir[e.dial] |= e.delta > 0 ? 1 : 2;
                spin[e.dial] = int((qint64(spin.value(e.dial)) + e.delta) % 36000);
            }
        }
    }
    void record(const Event &e, double u, double v, bool raw) {
        const bool validPoint = u >= 0 && u <= 1 && v >= 0 && v <= 1;
        if (e.touch) {
            // Pointer cancellation is per finger. Do not terminate an unrelated pen stroke.
            if (task != Touch && task != Palm) return;
            if (e.cancelled || !e.contact || !validPoint) {
                touches.remove(e.pointerId);
                touchPoints.remove(e.pointerId);
            } else {
                touches.insert(e.pointerId);
                touchPoints.insert(e.pointerId, QPointF(u,v));
                if (task == Touch) maxTouches = qMax(touches.size(), maxTouches);
                if (task == Palm) overlap |= contact;
                dirty = true;
            }
            return;
        }
        if(e.pen && task==Touch)return;
        if (e.cancelled) {
            down.clear();
            endPenStroke();
            return;
        }
        if (e.penButtonsOnly) {
            if(task==PenKeys){switches(e);dirty=true;}
            return;
        }
        if (!e.pen) {
            if (task == Controls) control(e);
            return;
        }
        dirty = true;
        activePointer=e.pointerId;
        if(task==Draw&&e.contact&&!undone.empty())undone.clear();
        // The pointer stream can say "tip" while the vendor stream is
        // holding a physical tail or a barrel key. Keep pressure provenance.
        if(task==PenKeys){
            switches(e);
            Event logical=e;
            logical.side=b1;logical.side2=b2;logical.side3=b3;
            logical.eraser=rub||provisionalErase;
            logical.eraseModeOnly=!rub&&provisionalErase;
            if(b1||b2||b3||genericSide||unknownContact)logical.contact=false;
            probe.input(logical,u,v,raw,task,continuity);
        }else probe.input(e,u,v,raw,task,continuity);
        if(task==Dropouts)continuity.feed(e,u,v,raw);
        if (task == Coverage && probe.trial.id<0 && e.contact && validPoint) {
            if(coverageSource<0 && priorSource>=0 && priorSource!=int(raw)){
                oldMissing.clear();priorFine.clear();priorMedium.clear();
            }
            if (coverageSource >= 0 && rawArea != raw) {
                resetPhysical();
                cells.clear(); fine.clear(); medium.clear(); edges.clear(); oldMissing.clear();
                priorFine.clear(); priorMedium.clear();
                strokes.clear(); ++strokeRevision;
                lineActive = false;
            }
            samplePhysical(raw?u:e.x,raw?v:e.y);
            rawArea = raw;
            coverageSource = int(raw);
        }
        if (e.battery >= 0)
            battery = e.battery;
        if ((e.tiltX != INT_MIN || e.tiltY != INT_MIN) &&
            (e.tiltX == INT_MIN || (e.tiltX >= -90 && e.tiltX <= 90)) &&
            (e.tiltY == INT_MIN || (e.tiltY >= -90 && e.tiltY <= 90))) {
            tiltX = e.tiltX == INT_MIN ? 0 : e.tiltX;
            tiltY = e.tiltY == INT_MIN ? 0 : e.tiltY;
            if (task == Tilt && validPoint) {
                tilt = qMax(tilt, qMax(abs(tiltX), abs(tiltY)));
                tiltLeft |= tiltX <= -10;
                tiltRight |= tiltX >= 10;
            }
        }
        if (task == Tilt) hover |= !e.contact && !contact && validPoint;
        if (task != PenKeys) { b1=e.side; b2=e.side2; b3=e.side3; rub=e.eraser; }
        if (e.value >= 0 && sensor::packet::plausible(e.value, e.minimum, e.maximum)) {
            S type = e.signalName == L"WinTab" ? "WinTab" : e.raw ? "HID" : "Windows Ink";
            if (type != source || e.maximum != max || e.minimum != low || rawPressure != e.raw) {
                rawPressure = e.raw;
                lineActive = false;
                source = type;
                max = e.maximum;
                low = e.minimum;
                clearPressure();
                clearCurve();
            }
            hasChange = current >= 0;
            change = hasChange ? qint64(e.value) - current : 0;
            current = e.value;
            pressure = sensor::packet::ratio(current, low, max);
            const bool tipReading=!e.eraser &&
                (task!=PenKeys||(!b1&&!b2&&!b3&&!rub&&!genericSide&&!provisionalErase&&!unknownContact));
            if (e.contact&&tipReading) {
                peak=qMax(peak,current);
                values.insert(current);
                if (first < 0 && current > low)
                    first = current;
            }
            if (task == Pressure && probe.trial.id<0 && !zero&&!e.eraser) {
                if (e.contact) {
                    if (!contact || !validPoint) {
                        light = rose = lifted = false;
                        pressureValues.clear();
                    }
                    if (validPoint && pressure > 0) {
                        light |= pressure <= .35;
                        if (light) {
                            if (pressureValues.size() < 3) pressureValues.insert(current);
                            rose |= pressureValues.size() >= 3 && pressure >= .60;
                        }
                    }
                } else {
                    if (contact) lifted = rose && pressureValues.size() >= 3;
                    zero = lifted && current == low;
                    if (!lifted) {
                        light = rose = false;
                        pressureValues.clear();
                    }
                }
            }
            if (task == Curve && probe.trial.id<0 && !e.eraser && validPoint && (e.contact || contact)) {
                if (e.contact && current > low) {
                    if (curveValues.size() < 10) curveValues.insert(current);
                    curveLow = qMin(curveLow, pressure);
                    curveHigh = qMax(curveHigh, pressure);
                }
                curveTrace << pressure;
                if (curveTrace.size() > 900) curveTrace.remove(0, 200);
            }
            if (tipReading && (e.contact || contact)) {
                curve << pressure;
                if (curve.size() > 900)
                    curve.remove(0, 200);
            }
        } else {
            current = -1;
            pressure = -1;
            hasChange = false;
            change = 0;
            if (task == Pressure && !zero) {
                light = rose = lifted = false;
                pressureValues.clear();
            }
        }
        contact = e.contact && (task!=PenKeys||(!b1&&!b2&&!b3&&!genericSide&&!provisionalErase&&!unknownContact));
        if (task == Palm) overlap |= contact && !touches.isEmpty();
        if (!contact) {
            lineActive = false;
            prev = 0;
        }
        if (!validPoint) {
            prev = 0;
            havePoint = lineActive = false;
            return;
        }
        havePoint = true;
        double ox = x, oy = y;
        x = u;
        y = v;
        if (!contact)
            return;
        samples++;
        if (task == Stress) ++stressSamples;
        // A timestamp of zero is valid. Unsigned subtraction handles the Windows tick rollover.
        uint dt = e.time - prev;
        if (lineActive && dt && dt <= uint(INT_MAX)) {
            int diff = int(dt);
            if (diff > 45)
                gaps++;
            delay = qMax(delay, diff);
            elapsed += diff;
            intervals++;
            if (task == Rate && probe.trial.id<0) {
                rateElapsed += diff;
                rateIntervals++;
                if (diff > 45) ++rateGaps;
                stepDelay = qMax(stepDelay, diff);
            }
            if (task == Stress && diff < 300 && (u != ox || v != oy))
                stress += diff;
        }
        prev = e.time;
        if (task == Jitter && jitterN < 50) {
            // A single stationary hold. A lifted or displaced tip begins a new attempt.
            const bool moved = jitterN && hypot(u - anchorX, v - anchorY) > .025;
            if (!lineActive || moved || !jitterN) {
                clearJitter();
                jitterMoved = moved;
                anchorX = u;
                anchorY = v;
            }
            ++jitterN;
            double dx = u - jx, dy = v - jy;
            jx += dx / jitterN;
            jy += dy / jitterN;
            jm += dx * (u - jx) + dy * (v - jy);
        }
        if (probe.trial.id<0 && (task == Diagonal || task == Horizontal)) {
            int i = task == Diagonal;
            if (!lineDone(i)) {
                if (!lineActive) clearLine(i);
                double offset = i ? v - u : v - .5;
                double dist = i ? offset / sqrt(2.) : offset;
                error[i] += dist * dist;
                lineN[i]++;
                if (std::abs(offset) <= lineTolerance) {
                    ++lineHits[i];
                    lineSteps[i].insert(qBound(0, int(u * lineBands), lineBands - 1));
                }
            }
        }
        if (task == Parallax && parallax < 5 && !lineActive) {
            auto p = target(parallax);
            if (hypot(u - p.x(), v - p.y()) < .04)
                ++parallax;
        }
        if (task == Coverage && probe.trial.id<0) {
            // Only actual samples count. A skipped region stays visible even if the ink segment crosses it.
            {
                double a = u, b = v;
                cells.insert(qBound(0, int(a * 8), 7) + 8 * qBound(0, int(b * 6), 5));
                medium.insert(qBound(0, int(a * 16), 15) + 16 * qBound(0, int(b * 12), 11));
                fine.insert(qBound(0, int(a * 32), 31) + 32 * qBound(0, int(b * 24), 23));
                if (a <= .02)
                    edges << 0;
                if (a >= .98)
                    edges << 1;
                if (b <= .02)
                    edges << 2;
                if (b >= .98)
                    edges << 3;
            }
        }
        if (task == Draw) {
            ++drawSamples;
            if(!lineActive || dt>250 || (!strokes.isEmpty() && strokes.last().erase!=e.eraser)){
                ++strokesStarted; strokeSamples=0; strokeTravel=0.; lineActive=false;
            }
            if(lineActive && !e.eraser){
                double distance=hypot(u-ox,v-oy);
                travel+=distance; strokeTravel+=distance;
            }
            if(!e.eraser){
                ++strokeSamples;
                longestStroke=qMax(longestStroke,strokeTravel);
                longestSamples=qMax(longestSamples,strokeSamples);
                // Both targets must have been reached on the same stroke.
                if(strokeSamples>=12 && strokeTravel>=1.) drawComplete=true;
            }
        }
        if (task == Palm && lineActive) {
            palmTravel += hypot(u - ox, v - oy);
            palmDrawn |= palmTravel >= .08;
        }
        if (strokes.size() >= 200000) {
            strokes.clear();
            ++strokeRevision;
            lineActive = false;
        }
        if (task != Dropouts && task != Photo && task != Controls && task != Curve && task != PenKeys)
            strokes.append(
                {u, v, pressure, !lineActive || strokes.isEmpty() || strokes.last().erase != e.eraser, e.eraser});
        lineActive = true;
    }
    static QPointF target(int i) {
        return QVector<QPointF>{{.12, .15}, {.88, .15}, {.5, .5}, {.12, .85}, {.88, .85}}.value(i);
    }
    int repeat() const {
        int cnt = 0;
        for (int c : misses())
            if (!gridHits().contains(c))
                cnt++;
        return cnt;
    }
    void retry() {
        auto previous=[](QSet<int>&hit,QSet<int>&missing,int count){
            missing.clear();
            if(!hit.isEmpty())for(int i=0;i<count;++i)if(!hit.contains(i))missing.insert(i);
            hit.clear();
        };
        resetPhysical();
        priorSource=coverageSource;
        previous(cells,oldMissing,48);
        previous(medium,priorMedium,192);
        previous(fine,priorFine,768);
        edges.clear();
        coverageSource = -1;
        rawArea = false;
        dirty = true;
        changeTask(Coverage);
    }
    int rate() const { return elapsed ? int(qint64(intervals) * 1000 / elapsed) : 0; }
    double jitter() const { return jitterN ? sqrt(qMax(0., jm / jitterN)) * 100 : 0; }
    int steps(const Model &m) const {
        int res = 0;
        for (int i = 1; i <= m.keys; i++)
            res += up.contains(i);
        for (int i = 1; i <= m.dials; i++)
            res += (dir.value(i) == 3);
        return res;
    }
    bool lineDone(int i) const {
        return lineSteps[i].size() == lineBands && lineHits[i] >= 20;
    }
    static bool applicable(int i, const Model &m) {
        if (i < 0 || i >= Count) return false;
        if (m.remote()) return i == Controls || i == Photo;
        if (i == Parallax && m.spec["display"].toInt() < 0) return false;
        if (i == Controls) {
            if (m.map.contains("companion")) return false;
            if (m.id >= 0 && m.id < int(std::size(penlab18::devices))) {
                const auto &row = penlab18::devices[m.id];
                // Explicit zeros mean no built-in controls. Blank metadata stays testable.
                if (!m.keys && !m.dials && row.keyText == "0" && row.dialText == "0") return false;
            }
        }
        // A stylus with no barrel buttons can still be checked for tip contact.
        // Unknown or missing capabilities are never counted as successfully tested.
        return true;
    }
    static int percent(qint64 have, qint64 goal) {
        return goal > 0 ? int(100 * qBound(qint64(0),have,goal) / goal) : 0;
    }
    int progress(int i, const Model &m) const {
        if (!applicable(i,m)) return 0;
        switch (i) {
        case Pressure:
            return zero ? 100 : lifted ? 90 : rose ? 67 : light ? 33 : 0;
        case Draw:
            return drawComplete?100:qMin(99,qMin(int(qMin(1.,longestStroke)*100),percent(longestSamples,12)));
        case Controls: {
            if (ambig || verifiedLayout != m.id || !m.position()) return 0;
            int actions = 0;
            for (int j = 1; j <= m.keys; ++j)
                actions += int(seen.contains(j)) + int(up.contains(j) && !down.contains(j));
            for (int j = 1; j <= m.dials; ++j)
                actions += int(bool(dir.value(j) & 1)) + int(bool(dir.value(j) & 2));
            return percent(actions, 2LL * (m.keys + m.dials));
        }
        case Coverage: return percent(gridHits().size() + edges.size(), gridSize()+4);
        case Tilt: return percent(int(tiltLeft) + int(tiltRight) + int(hover), 3);
        case PenKeys: {
            int targets=0,observed=0;
            for(int k=0;k<=4;++k) if(m.penTarget(k)) {
                ++targets;
                observed+=int(penDone(m,k));
            }
            // One pending step for an unconfirmed or contradictory layout.
            // A missing signal is not proof a switch does not exist.
            return percent(observed,targets+int(!m.knownPen()||penMismatch(m)));
        }
        case Rate: return percent(rateIntervals,100);
        case Dropouts: return percent(continuity.lines,continuity.goal());
        case Parallax: return percent(parallax,5);
        case Stress: return percent(stress,60000);
        case Horizontal:
        case Diagonal: {
            int which = i == Diagonal;
            return qMin(percent(lineSteps[which].size(),lineBands),percent(lineHits[which],20));
        }
        case Jitter: return percent(jitterN,50);
        case Touch: return percent(maxTouches,2);
        case Palm: return palmDrawn && palmReviewed ? 100 : int(qMin(1.,palmTravel/.08)*70.);
        case Photo: return photoReviewed ? 100 : 0;
        case Curve:
            return qMin(percent(curveValues.size(),10),percent(qMax(0,int(10000*(curveHigh-curveLow)+1e-7)),2000));
        default: return 0;
        }
    }
    bool complete(int i, const Model &m) const { return progress(i,m) == 100; }
    bool controlsPassed(const Model &m)const{
        return !ambig && !identity.key.empty() && !identity.vidpid.empty() && identity.candidate &&
           !identity.driverProblem && !unplaced && down.isEmpty() && !probe.repeatedKeys &&
           hardwareTransitions>0 && complete(Controls,m);
    }
    S layoutState(const Model &m)const{
        if(!applicable(Controls,m))return na();
        if(m.penTap())return L("Pen zones","مناطق قلم");
        if(!m.position())return L("No reliable layout","الخريطة غير مؤكدة");
        return m.fieldVerified()?L("Catalog verified","مؤكد بالكتالوج"):panel.state();
    }
    S result(const Model &m, bool usbReview=false) const {
        if (!note.isEmpty() || markedFault(Controls) || markedFault(PenKeys))
            return "FAIL";
        if(manualReview(Controls,m)||manualReview(PenKeys,m))return "REVIEW";
        if (palmReviewed && palmStray) return "REVIEW";
        if(probe.surface.repeated||probe.window.repeated||probe.changes||probe.repeatedKeys||probe.invalid||probe.trial.alerts||penMismatch(m))return "REVIEW";
        for(const auto &t:probe.runs)if(t["alerts"].toInt())return "REVIEW";
        if(continuity.hasData()&&(!continuity.done()||continuity.flagged()))return "REVIEW";
        if (!samples && !side3 && !eraseModeSeen && seen.isEmpty() && dir.isEmpty() && lastSignal.isEmpty() &&
            !maxTouches && !photoReviewed && !hover && !side && !side2 && !eraser)
            return "NOT TESTED";
        const bool builtInControls = applicable(Controls,m) && m.keys + m.dials > 0;
        if (m.id < 0 || ambig || usbReview || !down.isEmpty() || unplaced ||
            (applicable(Tilt,m) && !complete(Tilt,m)) ||
            (!m.remote() && applicable(PenKeys,m) && (!complete(PenKeys,m) || !m.knownPen())) ||
            (builtInControls && !controlsPassed(m)) ||
            (!m.remote() && (!rawPressure || !physicalCoverage() || !drawComplete)) ||
            (!m.remote() && m.rated > 0 && rawPressure && max > 0 && qint64(max) - low + 1 != m.rated) ||
            (m.remote() && !controlsPassed(m)))
            return "REVIEW";
        return (m.remote() ? complete(Controls, m) : complete(Pressure, m) && complete(Coverage, m)) ? "PASS"
                                                                                                     : "REVIEW";
    }
    S hint(const Model &m) const {
        if(task==Dropouts&&!m.remote())return continuity.assessment();
        if (m.remote() && task != Controls && task != Photo)
            return L("Select Keys & dials for this controller.", "اختار الأزرار والبكرات لاختبار الريموت.");
        if(task==Controls && m.penTap() && !ambig)
            return tapped.size()==m.keys ? L("All zones touched. Confirm the actions in DigiDraw.",
                "لمست كل المناطق. راجع تنفيذ الاختصارات في تعريف DigiDraw."):
                L("Tap the top strip with the nib. Lift after each zone.","المس الشريط العلوي بسن القلم وارفعه بعد كل منطقة.");
        if(task==Controls && m.id==130 && identity.vidpid==L"28BD:2901")
            return L("Q6 detected. The signal order of the six keys is unverified.",
                     "اتعرفنا على Q6. ترتيب إشارات الأزرار الستة لسه غير مؤكد.");
        if(task==Controls && m.id==187 && !ambig)
            return L("The three display keys need separate evidence. Test Quick Keys as a separate device.",
                     "أماكن إشارات أزرار الشاشة الثلاثة لسه غير مؤكدة. اختبر Quick Keys كجهاز منفصل.");
        if(task==Controls && m.id==205 && sensor::huion_extra::tagFor(identity)==L"M167")
            return L("Both sides share key IDs. Test each side separately. The signal cannot identify the side.",
                     "الناحيتين بيبعتوا نفس رقم الزر. جرّب كل ناحية لوحدها. الإشارة مش بتحدد الناحية.");
        if(task==Controls && (m.id==136 || m.id==150) && !ambig && verifiedLayout==m.id)
            return L("Only physical keys are mapped. The 16 pen zones need a separate check.",
                     "البرنامج بيحدد الأزرار الفعلية بس. مناطق القلم الـ 16 محتاجة فحص منفصل.");
        if(task==Controls && (m.id==199 || m.id==200) && !ambig && verifiedLayout==m.id)
            return L("Check each touch strip separately. Its side is unconfirmed.",
                     "جرّب كل شريط لمس لوحده. الإشارة مش بتأكد ناحية الشريط.");
        if (task == Controls && m.map.contains("companion"))
            return L("Choose the separate ACK05 in the device list.", "اختار ريموت ACK05 من قائمة الأجهزة.");
        if (task == Controls && !applicable(task,m))
            return L("No built-in controls listed for this model.", "مفيش أزرار أو بكرات مدمجة مسجلة للموديل ده.");
        if (task == Parallax && !applicable(task,m))
            return L("This check needs a pen display.", "الاختبار ده محتاج شاشة رسم بالقلم.");
        if (task == PenKeys && !applicable(task,m))
            return L("No pen switches listed. Check the pen model.", "مفيش أزرار مسجلة للقلم ده. راجع الموديل.");
        if (task==PenKeys && !m.knownPen())
            return L("Select the pen's side buttons and rear eraser, then tap the nib.",
                     "اختار عدد أزرار القلم ووجود استيكة خلفية، وبعدها المس بالسن.");
        if (task==PenKeys && penMismatch(m))
            return L("Extra signal. Check the pen layout and retry with one pen.",
                     "وصلت إشارة زيادة. راجع نوع القلم وأعد الاختبار بقلم واحد.");
        if (task == Controls && (panel.testing||panel.failed))return panel.instruction();
        if (task == Controls && !lastSignalMapped && unplaced && !lastSignal.isEmpty())
            return signalText() + "   ·   " + signalSource();
        if(task==Controls&&controlsPassed(m))
            return L("Function passed · ","الاستجابة سليمة · ")+layoutState(m);
        if (task == Coverage && complete(task, m) && !physicalCoverage())
            return physicalHits()?L("Canvas complete. Use F11 and trace the tablet edges.",
                                    "لوحة الرسم اكتملت. افتح F11 ومرّر على أطراف التابلت."):coverageHint();
        if (task == Pressure && complete(task, m) && !rawPressure)
            return L("Pressure recorded on the Windows scale. Native levels unavailable.",
                     "اتسجّل الضغط بمقياس ويندوز. مستويات الجهاز الفعلية غير متاحة.");
        if (complete(task,m)) {
            if (task == Palm && palmStray)
                return L("Stray marks reported. Review the drawing.", "اتسجلت علامات زيادة. راجع الرسم.");
            if (task == Rate) return n(stepRate()) + L(" Hz   ·   gaps ", " هرتز   ·   فجوات ") + n(rateGaps);
            if (task == Jitter)
                return L("Measured tip spread ", "تشتت السن المقاس ") + num(jitter(),3) + "%";
            if (task == Horizontal || task == Diagonal) {
                int i = task == Diagonal;
                return L("Guide traced. RMS deviation ", "تم تتبّع الخط. مقدار الانحراف ") +
                       num(100 * sqrt(error[i] / qMax(1,lineN[i])),3) + "%";
            }
            return L("Step recorded. Continue or choose another test.",
                     "اتسجلت الخطوة. كمّل أو اختار اختبار تاني.");
        }
        switch (task) {
        case Pressure:
            if (contact && current < 0) return L("No pressure reading. Check the input source.",
                "مفيش قراءة ضغط. راجع مصدر القلم.");
            if (lifted) return L("Keep the tip lifted. Waiting for the minimum reading.",
                                 "خلي السن مرفوع لحد ما الضغط يرجع لأقل قراءة.");
            if (!light) return contact ? L("Ease the pressure below 35%.", "خفّف الضغط لأقل من ٣٥٪.")
                                       : L("Start with a light stroke.", "ابدأ بلمسة خفيفة.");
            if (!rose && pressure >= .60)
                return L("Vary pressure a little before lifting.", "غيّر الضغط شوية قبل ما ترفع السن.");
            if (!rose) return L("Increase pressure gradually to 60%.", "زوّد الضغط تدريجيًا لـ٦٠٪.");
            return L("Lift the pen to finish.", "ارفع القلم عشان تكمّل.");
        case Coverage:
            if (gridHits().size() < gridSize())
                return n(gridHits().size()) + "/" + n(gridSize()) +
                    L("   ·   Trace the empty cells.","   ·   مرّر القلم على الخانات الفاضية.");
            return !edges.contains(0) ? L("Trace the left edge.", "مرّر السن على الحافة الشمال.")
                 : !edges.contains(1) ? L("Trace the right edge.", "مرّر السن على الحافة اليمين.")
                 : !edges.contains(2) ? L("Trace the top edge.", "مرّر السن على الحافة العلوية.")
                                      : L("Trace the bottom edge.", "مرّر السن على الحافة السفلية.");
        case Tilt:
            return !hover ? L("Hover without touching", "قرّب القلم من غير لمس")
                 : !tiltLeft ? L("Tilt left", "ميّل القلم للشمال")
                             : L("Tilt right", "ميّل القلم لليمين");
        case PenKeys: {
            if(!tipSeen)return L("Tap once with the nib, then lift it.","المس السطح بالسن مرة وارفعه.");
            if(!side && m.penTarget(1))return L("Hover and press the first side button.","قرّب السن من غير لمس واضغط الزر الأول.");
            if(!side2 && m.penTarget(2))return eraseModeSeen?
                L("Erase mode only. Try Direct HID in Metrics.","وصل وضع المسح فقط. جرّب HID مباشر من القياسات."):
                L("Release the first button. Press the second.","سيب الزر الأول واضغط التاني.");
            if(m.thirdSwitch()&&!side3)return L("Press the third side button.","اضغط الزر الجانبي الثالث.");
            if(m.hasTail() && eraseModeSeen&&!eraser)
                return L("Erase mode detected. Try Direct HID to verify the tail.",
                         "وصل وضع المسح. جرّب HID مباشر للتأكد من الاستيكة الخلفية.");
            return L("Flip the pen and tap with the eraser.","اقلب القلم والمس بالممحاة.");
        }
        case Draw:
            if(strokesStarted>=3 && longestSamples<12)
                return L("Short marks only. Draw one loop or check USB.","نقط متفرقة. ارسم دايرة متصلة أو افحص USB.");
            return L("Draw a large loop without lifting the nib.","ارسم دايرة كبيرة من غير ما ترفع السن.");
        case Jitter:
            return (jitterMoved && jitterN < 12
                        ? L("Tip moved. Hold still again. ", "السن اتحرّك. ثبّته تاني. ")
                        : L("Hold the tip still on one point. ", "ثبّت السن على نقطة واحدة. ")) + n(jitterN) + "/50";
        case Controls: {
            if (ambig && (identity.vidpid==L"0ED1:7821"||str(identity.name).contains("BOSTO",Qt::CaseInsensitive)))
                return L("Read the model suffix on the back. Check the BOSTO driver in Device status.",
                         "طابق الموديل على الضهر وراجع التعريف في حالة الأجهزة.");
            if (ambig) return L("Confirm the model before checking the control positions.",
                                "أكّد الموديل قبل ما تراجع أماكن الأزرار.");
            if (!m.position()) return L("Watch signal numbers. Positions are unconfirmed.",
                                        "راقب أرقام الإشارات. ترتيب الأزرار غير مؤكد.");
            if (!down.isEmpty())
                return L("Release button ", "ارفع إيدك عن الزر ") + n(*std::min_element(down.cbegin(),down.cend()));
            for (int i = 1; i <= m.keys; ++i)
                if (!up.contains(i)) return L("Press and release button ", "اضغط وسيب الزر ") + n(i);
            for (int i = 1; i <= m.dials; ++i) {
                int mask = dir.value(i);
                if (mask != 3) return L("Turn dial ", "لفّ البكرة ") + n(i) +
                    (mask ? L(" the other way.", " في الاتجاه التاني.") : L(" in both directions.", " في الاتجاهين."));
            }
            return L("Waiting for a matching device report.", "في انتظار إشارة مطابقة للجهاز.");
        }
        case Horizontal:
        case Diagonal: {
            int which = task == Diagonal;
            if (!contact && lineN[which])
                return L("Trace the whole guide again in one stroke.", "اتبع الخط كله تاني من غير ما ترفع السن.");
            if (lineSteps[which].size() == lineBands)
                return L("Move more slowly along the guide.", "حرّك السن ببطء على الخط.");
            return n(lineSteps[which].size()) + L("/10   ·   Trace the guide in one stroke.",
                                                   "/10   ·   اتبع الخط من غير ما ترفع السن.");
        }
        case Stress:
            {
                // Use the recovered v18 time, sample count and gap counter in either language.
                constexpr auto msg = []() constexpr {
                    for (const auto &item : penlab18::messages)
                        if (item.enOffset == 385008) return item.text;
                    return penlab18::Text{};
                }();
                static_assert(!msg.en.empty() && !msg.ar.empty(), "Stress test text missing");
                return taskText(msg).arg(stress / 1000).arg(stressSamples).arg(gaps);
            }
        case Parallax:
            return L("Tap the center of each target. ", "المس مركز كل هدف. ") + n(parallax) + "/5";
        case Palm:
            return palmDrawn ? L("Did your palm leave extra marks?", "راحة إيدك سابت علامات زيادة؟")
                             : L("Rest your palm on the surface and draw a line.",
                                 "اسند إيدك على السطح وارسم خط.");
        case Touch:
            return touches.isEmpty() ? L("Touch the surface with two fingers.", "المس السطح بإصبعين مع بعض.")
                                     : L("Keep one finger down and add another.", "سيب إصبعك مكانه وضيف إصبع تاني.");
        case Curve:
            if (curveValues.size() < 10)
                return n(curveValues.size()) + L("/10   ·   Draw with gradually changing pressure.",
                                                  "/10   ·   ارسم وغيّر الضغط بالتدريج.");
            return L("Vary pressure over at least 20% of the range.", "غيّر الضغط بمقدار ٢٠٪ على الأقل من المدى.");
        case Rate:
            return n(rateIntervals) + L("/100   ·   Draw continuously to measure the rate.",
                                         "/100   ·   ارسم باستمرار لقياس معدل العينات.");
        case Photo:
            return L("Compare the shape and controls to your device.", "قارن الشكل والأزرار بجهازك.");
        default:
            return L("Draw a long stroke or loop.", "ارسم خط طويل أو دايرة.");
        }
    }
};
