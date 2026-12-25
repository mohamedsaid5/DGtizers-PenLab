#include "../wintab.h"
#include <cassert>
#include <iostream>
int main() {
    sensor::WinTab w;
    assert(!w.open(nullptr));
    assert(w.events(nullptr).empty());
    w.close();
    w.close();
    sensor::Event a, b;
    using sensor::wt_detail::sample;
    assert(sample(a, 0, 6000, 8000, 6000, 0, 8191, 8191, 16, 2, 101));
    assert(a.x == 0 && a.y == 0 && a.pressure == 1 && a.value == 8191 && a.maximum == 8191 && a.raw);
    assert(a.eraser && a.eraseModeOnly && a.side && !a.side2 && a.contact && a.time == 101 && a.signalName == L"WinTab");
    assert(sample(b, 8000, 0, 8000, 6000, 5, 16383, 5, 0, 4, 102));
    assert(b.x == 1 && b.y == 1 && b.pressure == 0 && !b.contact && b.side2);
    using sensor::wt_detail::ButtonMap;
    ButtonMap mapped{4, 0, {0, 7, 1, 3}};
    assert(sample(b, 4, 5, 20, 20, 0, 5, 0, 0, 2, 5, mapped));
    assert(!b.side && b.side2 && !b.side3 && !b.eraser && !b.contact);
    assert(sample(b, 4, 5, 20, 20, 0, 5, 0, 0, 8, 5, mapped));
    assert(!b.side && !b.side2 && b.side3 && !b.eraser);
    assert(mapped.sides(1) == 0 && mapped.sides(128) == 2);
    assert(ButtonMap{}.sides(8) == 0); // no inference of a third unverified switch
    ButtonMap aliases{3, 1, {2, 0, 2}};
    assert(aliases.sides(4) == 0);
    ButtonMap disabled{3, 1, {255, 1, 2}};
    assert(disabled.sides(~0u) == 4);
    ButtonMap highBit{3, 1, {31, 0, 1}};
    assert(highBit.sides(0x80000000u) == 2 && highBit.sides(2) == 4 && highBit.sides(1) == 0);
    assert(!sample(b, 4, 5, 0, 20, 0, 5, 4, 0, 0, 5));
    assert(!sample(b, -1, 5, 20, 20, 0, 5, 4, 0, 0, 5));
    assert(!sample(b, 4, 5, 20, 20, 0, 5, 6, 0, 0, 5));
    assert(!sample(b, 4, 5, 20, 20, 5, 5, 5, 0, 0, 5));
    std::cout << "WinTab pressure bounds, orientation, flags and stubs passed\n";
}
