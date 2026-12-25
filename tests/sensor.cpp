// g++ -std=c++17 -O2 -Wall -Wextra sensor.cpp tests/sensor.cpp -o /tmp/testSensor && /tmp/testSensor
#include "../sensor_packets.h"
#include "../pen_history.h"
#include <cassert>
#include <iostream>
#include <random>
using namespace sensor::packet;
int main() {
#ifndef _WIN32
    sensor::Engine empty;
    empty.attach(nullptr);
    empty.select(L"unknown", true);
    empty.monitorPad(true);
    empty.monitorPad(false);
    assert(empty.scan().empty() && empty.events(nullptr).empty());
#endif
    State s;
    List out;
    {
        List samples(3);
        unsigned stamp=1;
        for(auto &e:samples){e.pen=e.raw=e.contact=true;e.pointerId=2;e.time=stamp--;e.maximum=8191;}
        assert(sensor::replayHistory(out,samples) && out.size()==3);
        assert(out.front().time==UINT_MAX && out.back().time==1);
        out.clear();
        samples[1].pointerId=3;assert(!sensor::replayHistory(out,samples));
        samples[1].pointerId=2;samples.back().cancelled=true;
        assert(!sensor::replayHistory(out,samples));
        samples.back().cancelled=false;samples[1].maximum=1024;
        assert(!sensor::replayHistory(out,samples) && out.empty());
    }
    assert(ratio(0, 0, 8191) == 0 && ratio(8191, 0, 8191) == 1 && ratio(8192, 0, 8191) < 0);
    assert(ratio(10, 10, 10) < 0 && ratio(-1, 0, 1024) < 0);
    sensor::Event fallback;
    pressure(fallback, 512, 0, 1024, false);
    assert(!fallback.raw && fallback.value == 512 && fallback.maximum == 1024 && fallback.pressure == 0.5);
    // Secondary Tip is distinct from Secondary Barrel except on matching
    // Huion pen descriptors whose switch usage is known to be mislabeled.
    PenSwitches shape;
    for (unsigned u : {0x42, 0x44, 0x43, 0x3c})
        shape.include(u);
    assert(!shape.mislabelledBarrel(L"256C:2012", L""));
    shape.include(0x45);
    assert(shape.mislabelledBarrel(L"256C:2012", L""));
    assert(shape.mislabelledBarrel(L"256C:8251", L""));
    assert(shape.mislabelledBarrel(L"256C:2008", L"M22C"));
    assert(shape.mislabelledBarrel(L"256C:2009", L"M22D"));
    assert(!shape.mislabelledBarrel(L"256C:2008", L""));
    assert(!shape.mislabelledBarrel(L"28BD:0918", L""));
    shape.include(0x5a);
    assert(!shape.mislabelledBarrel(L"256C:2012", L""));
    auto hidSwitch = [](std::initializer_list<unsigned> active, bool fix = false) {
        PenSwitches keys;
        for (unsigned code : active)
            keys.include(code);
        sensor::Event e;
        keys.apply(e, fix);
        return e;
    };
    auto barrel = hidSwitch({0x44});
    assert(barrel.side && !barrel.contact && !barrel.side2 && !barrel.eraser);
    auto second = hidSwitch({0x5a});
    assert(!second.side && !second.contact && second.side2 && !second.eraser);
    auto frego = hidSwitch({0x43}, true);
    assert(!frego.side && !frego.contact && frego.side2 && !frego.eraser);
    assert(!hidSwitch({0x43}).side2);
    auto eraseMode = hidSwitch({0x3c});
    assert(!eraseMode.contact && !eraseMode.side && !eraseMode.side2 && eraseMode.eraser && eraseMode.eraseModeOnly);
    auto erasing = hidSwitch({0x45, 0x3c});
    assert(erasing.eraser && erasing.contact && erasing.eraseModeOnly && !erasing.side2);
    State switches, other;
    switches.pen(out, hidSwitch({0x42}), true);
    assert(out.empty());
    switches.pen(out, frego, true);
    switches.pen(out, frego, true);
    other.pen(out, hidSwitch({}), true);
    assert(out.size() == 1 && out.front().penButtonsOnly && out.front().side2);
    switches.pen(out, hidSwitch({}), true);
    switches.leave(out);
    assert(out.size() == 2 && !out.back().side2 && out.back().penButtonsOnly);
    out.clear();
    {
        sensor::Device b;
        b.vidpid = L"0ED1:7821";
        b.hardware = b.name = L"T0640 V14 00 1225";
        assert(bostoCode(b) == L"T640");
        noteBosto(b);
        noteBosto(b);
        assert(b.name == L"BOSTO T640" && b.hardware == L"T0640 V14 00 1225");
        assert(b.profileName.empty() && b.pressureMax == -1 && !b.pen && !b.controls);
        b.name = L"BOSTO 16HD ? · T0640 V14 00 1225 ?";
        noteBosto(b);
        assert(b.name == L"BOSTO T640" && bostoCode(b) == L"T640");
        b.hardware = L"T0640 V14 00 1225";
        b.name = L"BYX · t640kd";
        assert(bostoCode(b) == L"T640KD");
        b.hardware = L"T0640K";
        assert(bostoCode(b) == L"?");
        b.name = L"T1060K";
        assert(bostoCode(b) == L"?");
        b.hardware.clear();
        for (auto code : {L"T640K",L"T640KD",L"T430",L"T430K",L"T430KD",L"T1060",L"T1060K",L"T1060KD"}) {
            b.name=code;
            assert(bostoCode(b)==code);
        }
        b.name=L"T0430K V2";
        assert(bostoCode(b)==L"T430K");
        b.name=L"T0640KX";
        assert(bostoCode(b)==L"?");
        b.name=L"T-0640KD";
        assert(bostoCode(b)==L"T640KD");
        b.name=L"T640K-D";
        assert(bostoCode(b)==L"?");
        b.name=L"BYX Tablet Device";
        b.serial=L"T0640K";
        noteBosto(b);
        assert(bostoCode(b).empty() && b.name==L"BYX Tablet Device");
        b.name=L"T0640 V14 00 1225";
        b.vidpid=L"1234:5678";
        assert(bostoCode(b).empty());
        b.name=L"BOSTO T640K Graphics Tablet";
        assert(bostoCode(b)==L"T640K");
    }
    sensor::Device d;
    d.name = L"USB";
    d.pressureMax = 8191;
    d.pointerPressureMax = 1024;
    auto kamvas = identify(L"256C:2008", 14, L"M22C");
    assert(kamvas);
    noteProfile(d, *kamvas);
    assert(d.profilePressureMax == 16383 && d.pressureMax == 8191 && d.pointerPressureMax == 1024);
    sensor::Device vk;
    auto rev2 = identify(L"2FEB:0009", 13, L"2022/12/9");
    assert(rev2);
    noteProfile(vk, *rev2);
    noteProfile(vk, *rev2);
    assert(vk.name == L"VEIKK VK430 V2" && vk.name == vk.profileName && vk.pressureMax == -1);
    auto pen = [&](View id, View fw, std::vector<Byte> r) {
        out.clear();
        auto p = identify(id, int(r.size()), fw);
        assert(p);
        assert(vendor(s, out, *p, r.data(), int(r.size()), true));
        assert(out.size() == 1 && out[0].pen && out[0].raw);
        return out[0];
    };
    auto xp = pen(L"28BD:0918", L"", {2, 0xa3, 0x4c, 0x59, 0x88, 0x3b, 0xff, 0x1f, 0x1c, 0xe8, 0, 0});
    assert(xp.pressure == 1 && xp.maximum == 8191 && xp.side && xp.x == 1 && xp.y == 1 && xp.tiltX == 28 &&
           xp.tiltY == -24);
    auto xp16 = pen(L"28BD:0943", L"", {2, 0xa9, 0, 0, 0, 0, 255, 31, 0, 0, 0, 0, 0, 1});
    assert(xp16.pressure == 1 && xp16.value == 16383 && xp16.eraser);
    out.clear();
    s.leave(out);
    s.leave(out);
    assert(out.size() == 1 && out.front().pen && !out.front().contact && !out.front().eraser);
    assert(!out.front().raw && out.front().value == -1 && out.front().maximum == -1 && out.front().pressure < 0);
    auto hu = pen(L"256C:2008", L"M22C", {8, 0x81, 0, 0, 0, 0, 255, 63, 0, 0, 0xff, 1, 0, 0});
    assert(hu.value == 16383 && hu.pressure == 1 && hu.tiltX == -1 && hu.tiltY == 1);
    auto third = pen(L"256C:2008", L"M22C", {8, 0x88, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0});
    assert(third.side3 && !third.eraser && !third.side2 && !third.side && !third.contact);
    auto hu16 = pen(L"256C:2009", L"M22D", {8, 0x89, 0x20, 0x11, 0xac, 0x99, 255, 63, 1, 0, 0, 1, 0, 0});
    assert(hu16.side3 && hu16.contact && hu16.x == 1 && hu16.y == 1 && hu16.pressure == 1 && !hu16.eraser);
    assert(!identify(L"256C:2009", 14, L"M22C") && !identify(L"256C:2009", 14, L""));
    // In Auto, vendor switches supplement Ink without duplicating samples.
    out.clear();
    Byte huSwitch[14] = {8, 0x85, 42, 1, 25, 0, 40, 0, 0, 0, 12, 3, 0, 0};
    State autoHu;
    assert(vendor(autoHu, out, *kamvas, huSwitch, 14, true, true));
    assert(vendor(autoHu, out, *kamvas, huSwitch, 14, true, true));
    assert(out.size() == 1 && out[0].pen && out[0].penButtonsOnly && out[0].side2 && !out[0].eraser);
    assert(!out[0].contact && out[0].x == -1 && out[0].y == -1 && out[0].value == -1 && out[0].pressure == -1);
    huSwitch[1] = 0x89;
    assert(vendor(autoHu, out, *kamvas, huSwitch, 14, true, true));
    assert(out.size() == 2 && out[1].side3 && !out[1].side2 && out[1].penButtonsOnly);
    huSwitch[1] = 0;
    assert(vendor(autoHu, out, *kamvas, huSwitch, 14, true, true));
    assert(out.size() == 3 && out[2].penButtonsOnly && !out[2].side3);
    huSwitch[0] = 7;
    huSwitch[1] = 0x88;
    assert(!vendor(autoHu, out, *kamvas, huSwitch, 14, true, true) && out.size() == 3);
    auto v = pen(L"2FEB:0008", L"", {2, 0x41, 0xa5, 0x70, 0xc6, 0, 0x06, 0x7c, 0, 0xff, 0x1f, 20, 15});
    assert(v.value == 8191 && v.x == 1 && v.y == 1 && v.side2);
    std::vector<Byte> wacom(192);
    wacom[0] = 16;
    wacom[1] = 33;
    wacom[8] = 255;
    wacom[9] = 15;
    auto w = pen(L"056A:0374", L"", wacom);
    assert(w.value == 4095 && w.pressure == 1);
    wacom[0] = 17;
    wacom[1] = 4;
    out.clear();
    assert(vendor(s, out, *identify(L"056A:0374", 192, L""), wacom.data(), 192, false));
    assert(out.size() == 1 && out[0].key == 3);
    assert(!identify(L"256C:2008", 14, L"UNKNOWN") && !identify(L"2FEB:0009", 13, L""));
    assert(!identify(L"28BD:0918", 8, L"") && !identify(L"1234:5678", 12, L""));
    // A pressure beyond an older revision's bounds is not clipped or promoted.
    Byte outOfRange[13] = {2, 0x41, 0xa1, 0, 0, 0, 0, 0, 0, 255, 63, 0, 0};
    out.clear();
    assert(!vendor(s, out, *identify(L"2FEB:0008", 13, L""), outOfRange, 13, true));
    assert(out.empty());
    State independent;
    int count = 0, layouts = 0, buttons = 0, turns = 0;
    for (auto &p : profiles) {
        assert(identify(p.id, p.length, p.tag) == &p);
        assert(p.mx > 0 && p.my > 0 && p.mp > 0);
        count++;
    }
    for (auto &c : controls) {
        auto *active=controlLayout(c.id,c.size,c.firmware);
        assert(active && active->keys==c.keys && active->index==c.index &&
               (active==&c || (active->dials>0 && !c.dials)));
        bool huion = View(c.id).substr(0, 4) == L"256C";
        std::vector<Byte> pkt(c.size, 0);
        pkt[0] = huion ? 8 : 2;
        pkt[1] = huion ? 0xe0 : 0xf0;
        unsigned offset = huion ? 4 : 2;
        for (int i = 0; i < c.keys; i++) {
            s = {};
            out.clear();
            pkt[offset + i / 8] = Byte(1u << (i % 8));
            assert(panel(s, out, c, pkt.data(), c.size));
            assert(out.size() == 1 && out[0].key == i + 1 && out[0].pressed && out[0].mapped == (c.index != 86));
            assert(panel(s, out, c, pkt.data(), c.size) && out.size() == 1);
            pkt[offset + i / 8] = 0;
            assert(panel(independent, out, c, pkt.data(), c.size) && out.size() == 1);
            assert(panel(s, out, c, pkt.data(), c.size) && out.size() == 2 && !out[1].pressed);
            buttons++;
        }
        if (c.dials) {
            pkt[1] = huion ? 0xf1 : 0xf0;
            for (int i = 1; i <= c.dials; i++)
                for (int sign : {1, -1}) {
                    pkt[huion ? 5 : 7] = Byte((i == 1 ? 1 : 16) * (sign == 1 ? 1 : 2));
                    out.clear();
                    assert(panel(s, out, c, pkt.data(), c.size));
                    assert(out.size() == 1 && out[0].dial == i && out[0].delta == sign);
                    turns++;
                }
            if (c.dials == 1) {
                pkt[huion ? 5 : 7] = 16;
                out.clear();
                assert(panel(s, out, c, pkt.data(), c.size) && out.empty());
            }
        }
        layouts++;
    }
    assert(layouts == 56 && count == 218 && buttons == 461);
    out.clear();
    s = {};
    Byte remoteData[16] = {17, 0, 0, 77, 2, 0, 0, 0, 0, 1, 0, 0, 200};
    assert(remote(s, out, L"056A:0331", L"", remoteData, 16) && out.size() == 1 && out[0].key == 1);
    remoteData[12] = 129;
    assert(remote(s, out, L"056A:0331", L"", remoteData, 16) && out.size() == 2 && out[1].delta == 1);
    remoteData[3] = 56;
    remoteData[9] = 2;
    assert(remote(s, out, L"056A:0331", L"", remoteData, 16) && out.size() == 2);
    out.clear();
    s = {};
    Byte q[8] = {2, 240, 0, 1, 0, 0, 0, 0};
    assert(remote(s, out, L"28BD:5202", L"", q, 8) && out.size() == 1 && out[0].key == 9);
    q[7] = 2;
    assert(remote(s, out, L"28BD:5202", L"", q, 8) && out.size() == 2 && out[1].delta == -1);
    q[7] = 16;
    for (auto id : {L"28BD:0202", L"28BD:5202", L"28BD:5203"})
        assert(remote(s, out, id, L"", q, 8) && out.size() == 2);
    out.clear();
    s = {};
    Byte h[12] = {8, 224, 0, 0, 0, 0, 4};
    assert(!remote(s, out, L"256C:0069", L"", h, 12));
    assert(remote(s, out, L"256C:0069", L"T21H", h, 12) && out.size() == 1 && out[0].key == 19);
    h[1] = 0xf1;
    h[5] = 32;
    assert(remote(s, out, L"256C:0069", L"T21H", h, 12) && out.size() == 1);
    out.clear();
    s = {};
    neo(s, out, 1);
    neo(s, out, 129);
    neo(s, out, 73);
    neo(s, out, 4);
    neo(s, out, 15);
    assert(out.size() == 5 && out[0].key == 1 && !out[1].pressed && out[2].dial == 1 && out[3].dial == 2 &&
           out[4].dial == 3);
    // Vary report lengths and bytes. Ensure the decoder cannot emit a pen with
    // impossible coordinates and cannot read past a short buffer.
    std::mt19937 rng(5710);
    for (auto &p : profiles)
        for (int i = 0; i <= p.length + 2; i++) {
            std::vector<Byte> bytes(i);
            for (auto &b : bytes)
                b = Byte(rng());
            State x;
            out.clear();
            vendor(x, out, p, bytes.data(), i, true);
            if (i != p.length)
                assert(out.empty());
            for (auto &e : out)
                if (e.pen) {
                    assert(e.x >= 0 && e.x <= 1 && e.y >= 0 && e.y <= 1 && e.pressure >= 0 && e.pressure <= 1);
                }
        }
    std::cout << count << " profile identities, " << layouts << " panel reports, " << buttons
              << " key press/release cases, " << turns
              << " panel dial turns, pressure, malformed packets and isolated controllers passed\n";
}
