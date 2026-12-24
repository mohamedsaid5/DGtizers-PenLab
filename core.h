#pragma once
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
    return dark ? "#101b24" : "#f1f5f6";
}
static S card() {
    return dark ? "#1b2b37" : "#ffffff";
}
static S ink() {
    return dark ? "#eff6fa" : "#162936";
}
static S muted() {
    return dark ? "#bbcfd9" : "#607683";
}
static S edge() {
    return dark ? "#324551" : "#e0e8eb";
}
static S teal() {
    return dark ? "#67dcc7" : "#08796f";
}
static S wash() {
    return dark ? "#153f40" : "#e1f6ef";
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
    bool position() const {
        return id != 232 && !layout.isEmpty() && !map["geometryOnly"].toBool() &&
               !map["experimental"].toBool() && map["pts"].toArray().size() == keys + dials;
    }
    bool fieldVerified() const { return position() && map["fieldVerified"].toBool(); }
    S levels() const {
        return (rated ? n(rated) : na()) + (revision ? L(" · check revision", " · راجع الإصدار") : "");
    }
};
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
            m.photo = assets + "/data/" + n(i) + ".jpg";
            S pic = o["image"].toString();
            if (pic.contains(QRegularExpression("^[0-9a-f]{32}\\.png$")) && QFile::exists(path(pic)))
                m.photo = path(pic);
            if (m.map.contains("pts"))
                m.layout = assets + "/map" + n(i) + ".jpg";
            if (m.map.contains("pen"))
                m.pen = assets + "/pen" + n(i) + ".jpg";
            m.keys = m.map["n"].toInt(a.at(3).toString().section(' ', 0, 0).toInt());
            m.dials = m.map["d"].toInt(a.at(4).toString().toInt());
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
        // Only disambiguate shared identifiers with actual model/revision evidence.
        // A USB-only BOSTO 16HD is not one of the catalogued T-series devices.
        if (id == "0ED1:7821" && !desc.contains("BTX7") && !desc.contains("BT101C") &&
            !desc.contains("T1060K") && !desc.contains("T430K") && !desc.contains("T640K")) {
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
            if (id == "256C:2008" && tag == "M22C") hardwareRow = 65;
            if ((id == "256C:0069" || id == "256C:8251") && tag == "T21H") hardwareRow = 233;
        }
        if (id == "28BD:5202" || id == "28BD:5203") hardwareRow = 237;
        if (id == "2FEB:0008") hardwareRow = 17;
        if (id == "2FEB:000B") hardwareRow = 124;
        if (id == "2FEB:0005") hardwareRow = desc.contains("VK640V2") ? 11 : 125;
        if (id == "2FEB:0009") hardwareRow = 21;
        int best = 0, result = -1;
        ambiguous = false;
        for (const Model &m : list) {
            if (m.deleted) continue;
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
            if (desc.contains("KEYDIALK30") && m.id == 232)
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
    Rate, Photo, Controls, Parallax, Touch, Palm, Stress, Curve, Count
};
static_assert(Count == penlab18::tasks.size(), "Original task count");
static S taskText(penlab18::Text value) {
    auto text = value.get(ar);
    return S::fromUtf8(text.data(), int(text.size()));
}
static S taskName(int i) {
    return i >= 0 && i < Count ? taskText(penlab18::tasks[i].label) : S();
}
static S taskHint(int i) {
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
    if (id == L"056A:0331" && length >= 13) return 234;
    if ((id == L"28BD:5202" || id == L"28BD:5203") && length >= 8) return 237;
    if (id == L"28BD:0202" && length >= 8) return 79;
    if ((id == L"256C:0069" || id == L"256C:8251") && tag == L"T21H" && length >= 7) return 233;
    const auto *c = sensor::packet::controlLayout(id, length, tag);
    if (c) {
        if (e.key > c->keys || e.dial > c->dials) return -1;
        return c->index;
    }
    const auto *profile = sensor::packet::identify(id, length, tag);
    if (!profile || (e.key && e.key > profile->buttons)) return -1;
    if (id == L"256C:2008" && tag == L"M22C") return 65;
    if (id == L"2FEB:0008") return 17;
    if (id == L"2FEB:0005") return 125;
    if (id == L"2FEB:0009") return 21;
    if (id == L"2FEB:000B") return 124;
    return -1;
}
struct Point {
    double x, y, p;
    bool start, erase;
};
struct Session {
    Device identity;
    int model = -1, task = Pressure;
    bool manual = false, ambig = false, running = false, dirty = false, direct = false;
    S id, source, note, serial, lastSignal;
    bool lastSignalMapped = false;
    S signalSource() const {
        if (lastSignal.isEmpty()) return {};
        return lastSignalMapped ? L("Matched report · verify position", "التقرير مطابق · راجع مكان الزر")
                                : L("Signal received · position unconfirmed", "وصلت الإشارة · المكان غير مؤكّد");
    }
    QVector<Point> strokes;
    // Keep just one additional bounded canvas per physical session. Navigating away
    // from free drawing must not discard the operator's drawing or mix devices.
    QVector<Point> savedDrawing;
    QVector<double> curve;
    QSet<int> cells, edges, oldMissing, fine, seen, up, down, touches;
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
    QVector<double> curveTrace;
    QHash<int,QPointF> touchPoints;
    int rateIntervals = 0, rateGaps = 0, stepDelay = 0, stressSamples = 0;
    qint64 rateElapsed = 0;
    double curveLow = 1., curveHigh = 0., palmTravel = 0., anchorX = 0., anchorY = 0.;
    bool photoReviewed = false, palmReviewed = false, palmStray = false, palmDrawn = false;
    bool jitterMoved = false;
    int stepRate() const { return rateElapsed ? int(qint64(rateIntervals) * 1000 / rateElapsed) : 0; }
    qint64 lastFlash = 0;
    void endStroke() {
        if (!zero) {
            light = rose = lifted = false;
            pressureValues.clear();
        }
        lineActive = contact = havePoint = b1 = b2 = rub = false;
        hasChange = false;
        change = 0;
        current = -1;
        pressure = -1;
        prev = 0;
        touches.clear();
        touchPoints.clear();
    }
    void changeTask(int i) {
        if (task == Controls && i != Controls) {
            // A release on a different screen cannot finish a pending switch check.
            down.clear();
            pressed.clear();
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
        dirty = true;
        if (task == Coverage) {
            retry();
            return;
        }
        changeTask(task);
        switch (task) {
        case Pressure: clearPressure(); break;
        case Tilt:
            tiltLeft = tiltRight = hover = false;
            tilt = -1;
            tiltX = tiltY = 0;
            break;
        case PenKeys: side = side2 = eraser = false; break;
        case Jitter: clearJitter(); break;
        case Draw: travel = 0.; drawSamples = 0; break;
        case Horizontal: case Diagonal: clearLine(task == Diagonal); break;
        case Rate:
            rateIntervals = rateGaps = stepDelay = 0;
            rateElapsed = 0;
            break;
        case Photo: photoReviewed = false; break;
        case Controls:
            verifiedLayout = -1;
            lastKey = lastDial = unplaced = signalDelta = pulses = 0;
            lastFlash = 0;
            lastSignalMapped = false;
            lastSignal.clear();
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
    void control(const Event &e) {
        if (!e.key && !e.dial && !e.signalName.size())
            return;
        dirty = true;
        lastFlash = QDateTime::currentMSecsSinceEpoch();
        lastSignal = str(e.signalName);
        signalDelta = e.delta;
        int actual = reportModel(e);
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
        lastSignalMapped = allow && hasReport;
        if (!lastSignalMapped)
            ++unplaced;
        if (e.key) {
            lastSignal += "  K" + n(e.key) + (e.pressed ? " ↓" : " ↑");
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
            lastSignal += "  D" + n(e.dial) + (e.delta > 0 ? " ↻ " : " ↺ ") + n(e.delta);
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
        if (e.cancelled) {
            down.clear();
            endStroke();
            return;
        }
        if (!e.pen) {
            if (task == Controls) control(e);
            return;
        }
        dirty = true;
        if (task == Coverage && e.contact && validPoint) {
            if (coverageSource >= 0 && rawArea != raw) {
                cells.clear(); fine.clear(); edges.clear(); oldMissing.clear();
                strokes.clear(); ++strokeRevision;
                lineActive = false;
            }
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
        b1 = e.side; b2 = e.side2; rub = e.eraser;
        if (task == PenKeys) {
            side |= b1;
            side2 |= b2;
            eraser |= rub;
        }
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
            peak = qMax(peak, current);
            if (e.contact) {
                values.insert(current);
                if (first < 0 && current > low)
                    first = current;
            }
            if (task == Pressure && !zero) {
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
            if (task == Curve && validPoint && (e.contact || contact)) {
                if (e.contact && current > low) {
                    if (curveValues.size() < 10) curveValues.insert(current);
                    curveLow = qMin(curveLow, pressure);
                    curveHigh = qMax(curveHigh, pressure);
                }
                curveTrace << pressure;
                if (curveTrace.size() > 900) curveTrace.remove(0, 200);
            }
            if (e.contact || contact) {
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
        contact = e.contact;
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
            if (task == Rate) {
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
        if (task == Diagonal || task == Horizontal) {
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
        if (task == Coverage) {
            // Only actual samples count. A skipped region stays visible even if the ink segment crosses it.
            {
                double a = u, b = v;
                cells.insert(qBound(0, int(a * 8), 7) + 8 * qBound(0, int(b * 6), 5));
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
            if (lineActive) travel += hypot(u - ox, v - oy);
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
        if (task != Photo && task != Controls && task != Curve)
            strokes.append(
                {u, v, pressure, !lineActive || strokes.isEmpty() || strokes.last().erase != e.eraser, e.eraser});
        lineActive = true;
    }
    static QPointF target(int i) {
        return QVector<QPointF>{{.12, .15}, {.88, .15}, {.5, .5}, {.12, .85}, {.88, .85}}.value(i);
    }
    int repeat() const {
        int cnt = 0;
        for (int c : oldMissing)
            if (!cells.contains(c))
                cnt++;
        return cnt;
    }
    void retry() {
        oldMissing.clear();
        for (int i = 0; i < 48; i++)
            if (!cells.contains(i))
                oldMissing << i;
        cells.clear();
        fine.clear();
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
        if (i == PenKeys) {
            auto markers = m.map["pen"].toArray();
            if (markers.size() >= 3) {
                for (int j = 1; j < qMin(4,markers.size()); ++j)
                    if (markers[j].toDouble(-1) >= 0) return true;
                return false;
            }
        }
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
            return qMin(int(qMin(1., travel) * 100), percent(drawSamples,12));
        case Controls: {
            if (ambig || verifiedLayout != m.id || !m.position()) return 0;
            int actions = 0;
            for (int j = 1; j <= m.keys; ++j)
                actions += int(seen.contains(j)) + int(up.contains(j) && !down.contains(j));
            for (int j = 1; j <= m.dials; ++j)
                actions += int(bool(dir.value(j) & 1)) + int(bool(dir.value(j) & 2));
            return percent(actions, 2LL * (m.keys + m.dials));
        }
        case Coverage: return percent(cells.size() + edges.size(), 52);
        case Tilt: return percent(int(tiltLeft) + int(tiltRight) + int(hover), 3);
        case PenKeys: {
            auto markers = m.map["pen"].toArray();
            int targets = 0, observed = 0;
            for (int k = 1; k < 4; ++k) {
                if (markers.size() >= 3 && (k >= markers.size() || markers[k].toDouble(-1) < 0)) continue;
                ++targets;
                observed += k == 1 ? side : k == 2 ? side2 : eraser;
            }
            return percent(observed,targets);
        }
        case Rate: return percent(rateIntervals,100);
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
    S result(const Model &m) const {
        if (!note.isEmpty())
            return "FAIL";
        if (palmReviewed && palmStray) return "REVIEW";
        if (!samples && seen.isEmpty() && dir.isEmpty() && lastSignal.isEmpty() &&
            !maxTouches && !photoReviewed && !hover && !side && !side2 && !eraser)
            return "NOT TESTED";
        const bool builtInControls = applicable(Controls,m) && m.keys + m.dials > 0;
        if (m.id < 0 || ambig || !down.isEmpty() || unplaced ||
            (builtInControls && !m.fieldVerified()) ||
            (!m.remote() && (!rawPressure || !rawArea)) ||
            (!m.remote() && m.rated > 0 && rawPressure && max > 0 && qint64(max) - low + 1 != m.rated) ||
            (builtInControls && !complete(Controls, m)))
            return "REVIEW";
        return (m.remote() ? complete(Controls, m) : complete(Pressure, m) && complete(Coverage, m)) ? "PASS"
                                                                                                     : "REVIEW";
    }
    S hint(const Model &m) const {
        if (m.remote() && task != Controls && task != Photo)
            return L("Select Keys & dials for this controller.", "اختار الأزرار والبكرات لاختبار الريموت.");
        if (task == Controls && m.map.contains("companion"))
            return L("Choose the separate ACK05 in the device list.", "اختار ريموت ACK05 من قائمة الأجهزة.");
        if (task == Controls && !applicable(task,m))
            return L("No built-in controls listed for this model.", "مفيش أزرار أو بكرات مدمجة مسجلة للموديل ده.");
        if (task == Parallax && !applicable(task,m))
            return L("This check needs a pen display.", "الاختبار ده محتاج شاشة رسم بالقلم.");
        if (task == PenKeys && !applicable(task,m))
            return L("No pen switches listed. Check the pen model.", "مفيش أزرار مسجلة للقلم ده. راجع الموديل.");
        if (task == Controls && !lastSignalMapped && unplaced && !lastSignal.isEmpty())
            return lastSignal + "   ·   " + signalSource();
        if (task == Controls && complete(task, m) && !m.fieldVerified())
            return L("All signals recorded. Check each position against the tablet.",
                     "تم رصد كل الإشارات. راجع مواضعها على الجهاز.");
        if (task == Coverage && complete(task, m) && !rawArea)
            return L("Drawing area covered. Native tablet coordinates unavailable.",
                     "اتغطت مساحة الرسم. إحداثيات التابلت الأصلية غير متاحة.");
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
            if (cells.size() < 48)
                return n(cells.size()) + L("/48   ·   Move through the unfilled squares.",
                                            "/48   ·   مرّر القلم على المربعات الفاضية.");
            return !edges.contains(0) ? L("Trace the left edge.", "مرّر السن على الحافة الشمال.")
                 : !edges.contains(1) ? L("Trace the right edge.", "مرّر السن على الحافة اليمين.")
                 : !edges.contains(2) ? L("Trace the top edge.", "مرّر السن على الحافة العلوية.")
                                      : L("Trace the bottom edge.", "مرّر السن على الحافة السفلية.");
        case Tilt:
            return !hover ? L("Hover without touching", "قرّب القلم من غير لمس")
                 : !tiltLeft ? L("Tilt left", "ميّل القلم للشمال")
                             : L("Tilt right", "ميّل القلم لليمين");
        case PenKeys: {
            auto markers = m.map["pen"].toArray();
            if (markers.size() < 3)
                return L("Try each available pen button and eraser.", "جرّب أزرار القلم والاستيكة لو موجودة.");
            if (!side && markers[1].toDouble(-1) >= 0)
                return L("Press side button 1 on the pen.", "اضغط زر القلم الجانبي الأول.");
            if (!side2 && markers[2].toDouble(-1) >= 0)
                return L("Press side button 2 on the pen.", "اضغط زر القلم الجانبي التاني.");
            return L("Use the eraser end.", "جرّب طرف الاستيكة.");
        }
        case Jitter:
            return (jitterMoved && jitterN < 12
                        ? L("Tip moved. Hold still again. ", "السن اتحرّك. ثبّته تاني. ")
                        : L("Hold the tip still on one point. ", "ثبّت السن على نقطة واحدة. ")) + n(jitterN) + "/50";
        case Controls: {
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
