// g++ -std=c++17 -O2 -Wall -Wextra sensor.cpp tests/sensor.cpp -o /tmp/testSensor && /tmp/testSensor
#include "../sensor_packets.h"
#include <cassert>
#include <iostream>
#include <random>
using namespace sensor::packet;
int main() {
#ifndef _WIN32
    sensor::Engine empty;
    empty.attach(nullptr);
    empty.select(L"unknown", true);
    assert(empty.scan().empty() && empty.events(nullptr).empty());
#endif
    State s;
    List out;
    assert(ratio(0, 0, 8191) == 0 && ratio(8191, 0, 8191) == 1 && ratio(8192, 0, 8191) < 0);
    assert(ratio(10, 10, 10) < 0 && ratio(-1, 0, 1024) < 0);
    sensor::Event fallback;
    pressure(fallback, 512, 0, 1024, false);
    assert(!fallback.raw && fallback.value == 512 && fallback.maximum == 1024 && fallback.pressure == 0.5);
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
        assert(controlLayout(c.id, c.size, c.firmware) == &c);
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
    assert(layouts == 56 && count == 217 && buttons == 461);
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
