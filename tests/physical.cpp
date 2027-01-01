// Synthetic Qt 5 tests only. Run from classic with QT_QPA_PLATFORM=offscreen.
// No Windows device, original executable, installer, or stored user settings are used.
#ifdef NDEBUG
#undef NDEBUG
#endif
#include "../surface.h"
#include <cassert>
#include <iostream>

static int foreground(const QImage &im, QRect area, int threshold) {
    int count = 0;
    area = area.intersected(im.rect());
    for (int y = area.top(); y <= area.bottom(); ++y)
        for (int x = area.left(); x <= area.right(); ++x)
            count += im.pixelColor(x, y).lightness() > threshold;
    return count;
}

int main(int argc, char **argv) {
    QApplication app(argc, argv);
    QTemporaryDir scratch;
    assert(scratch.isValid());
    storeDir = scratch.path();
    assets = "assets";
    Catalog catalog;
    catalog.load();
    assert(catalog.list.size() == 238);
    auto match = [&](const wchar_t *name, const wchar_t *id, int expected, bool uncertain = false,
                     const wchar_t *firmware = L"") {
        Device d;
        d.name = name;
        d.vidpid = id;
        d.firmware = firmware;
        bool ambiguous = false;
        int row = catalog.identify(d, ambiguous);
        assert(row == expected && uncertain == ambiguous);
    };
    match(L"USB", L"28BD:0918", 0);
    match(L"Star G960S+", L"", 0);
    match(L"Kamvas 13 (Gen 3)", L"256C:2008", 65);
    match(L"USB", L"256C:2008", 65, false, L"HUION_M22c_123456");
    match(L"USB", L"2FEB:0005", 125);
    match(L"USB", L"2FEB:0008", 17);
    match(L"VEIKK VK1060Pro",L"2FEB:0008",-1,true);
    match(L"VEIKK VK1061XV",L"2FEB:0008",-1,true);
    match(L"USB", L"2FEB:0009", 21, true);
    match(L"USB", L"2FEB:000B", 124);
    match(L"VEIKK VK1060PRO", L"2FEB:0007", -1);
    match(L"BOSTO T1060K", L"0000:0000", 15);
    match(L"BOSTO", L"0ED1:7821", -1, true);
    match(L"BOSTO T 1060 K V14",L"0ED1:7821",15);
    match(L"BOSTO T1060-KD",L"0ED1:7821",-1,true);
    match(L"BOSTO T1060_K_D",L"0ED1:7821",-1,true);
    match(L"BOSTO T1061XV",L"0ED1:7821",-1,true);
    match(L"BOSTO 16HD ? T0640 V14 00 1225 ?", L"0ED1:7821", -1,true);
    match(L"BOSTO T0640K V14", L"0ED1:7821",20);
    match(L"BOSTO T640KD", L"0ED1:7821",-1,true);
    match(L"BOSTO T-640KD", L"0ED1:7821",-1,true);
    match(L"BOSTO T430K", L"0ED1:7821",18);
    match(L"BOSTO BT-X7", L"", 227);
    match(L"VEIKK VK640 V2", L"2FEB:0005", 11);
    match(L"BOSTO BT-101C blue", L"", 228);
    assert(taskName(Pressure) == "Pressure & release" && taskName(Controls) == "Keys & dials");
    int basic = 0;
    for (int i = 0; i < Count; ++i) {
        basic += basicTask(i);
        for (bool arabic : {false, true}) {
            ar = arabic;
            assert(!taskName(i).isEmpty() && !taskHint(i).isEmpty());
        }
    }
    assert(basic == 6);
    ar = false;
    dark = true;
    Session s;
    Surface w;
    w.resize(460, 230);
    w.s = &s;
    auto idle = w.grab().toImage();
    assert(foreground(idle, idle.rect().adjusted(8, 8, -8, -8), 100) > 30);
    w.model = catalog.get(0);
    s.model = 0;
    s.running = true;
    s.changeTask(Pressure);
    Event e;
    e.contact = e.pen = e.raw = true;
    e.maximum = 16383;
    e.value = 129;
    s.record(e, .01, .01, true);
    e.value = 2500;
    s.record(e, .4, .4, true);
    e.value = 11000;
    s.record(e, .99, .99, true);
    assert(s.hasChange && s.change == 8500 && s.rose && s.current == 11000);
    e.contact = false;
    e.value = 0;
    s.record(e, .99, .99, true);
    assert(s.complete(Pressure, w.model));
    for (QSize size : {QSize(250, 210), QSize(1000, 240), QSize(300, 600)}) {
        w.resize(size);
        auto im = w.grab().toImage();
        assert(foreground(im, QRect(im.width() - 16, im.height() - 16, 16, 16), 175) > 3);
    }
    Session normalized;
    e.raw = false;
    e.contact = true;
    e.value = 640;
    e.maximum = 1024;
    normalized.record(e, .5, .5, false);
    assert(normalized.source == "Windows Ink" && normalized.max == 1024 && normalized.current == 640);
    e.raw = true;
    e.maximum = 16383;
    e.value = 920;
    normalized.record(e, .5, .5, true);
    assert(!normalized.hasChange && normalized.peak == 920 && normalized.current == 920);
    e.value = 16384;
    normalized.record(e, .5, .5, true);
    assert(normalized.current < 0 && normalized.pressure < 0 && !normalized.hasChange);
    s.changeTask(Controls);
    Event key;
    key.key = 1;
    key.pressed = key.mapped = true;
    key.reportId = L"28BD:0917";
    key.reportLength = 12;
    s.control(key);
    assert(s.down.isEmpty() && s.unplaced == 1 && s.verifiedLayout == -1);
    key.reportId = L"28BD:0918";
    s.control(key);
    assert(s.down.contains(1) && s.verifiedLayout == 0);
    key.pressed = false;
    s.control(key);
    assert(s.up.contains(1));
    w.grab();
    Session remote;
    remote.model = 79;
    key.reportId = L"28BD:0202";
    key.key = 11;
    key.pressed = true;
    remote.control(key);
    Event dial;
    dial.reportId = key.reportId;
    dial.reportLength = 12;
    dial.mapped = true;
    dial.dial = 1;
    dial.delta = 3;
    remote.control(dial);
    assert(remote.down.contains(11) && remote.spin.value(1) == 3);
    dial.delta = -1;
    remote.control(dial);
    assert(remote.dir.value(1) == 3 && remote.spin.value(1) == 2);
    dial.dial = 2;
    remote.control(dial);
    assert(!remote.dir.contains(2) && remote.unplaced == 1);
    remote.running = true;
    remote.changeTask(Controls);
    w.s = &remote;
    w.model = catalog.get(79);
    w.grab();
    w.s = &s;
    w.model = catalog.get(0);
    s.changeTask(Coverage);
    e.value = 1400;
    for (int j = 0; j < 6; ++j)
        for (int i = 0; i < 8; ++i)
            s.record(e, i / 7., j / 5., true);
    assert(s.complete(Coverage, w.model));
    s.record(e, 1.1, .4, true);
    assert(!s.havePoint);
    s.record(e, .5, .5, false);
    assert(s.cells.size() == 1 && !s.rawArea && s.result(w.model) == "REVIEW");
    w.grab();
    std::cout << "PASS: synthetic model matching, v18 tasks, pressure, resize, controls, coverage and idle text\n";
}
