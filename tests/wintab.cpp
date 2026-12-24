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
    assert(a.eraser && a.side && !a.side2 && a.contact && a.time == 101 && a.signalName == L"WinTab");
    assert(sample(b, 8000, 0, 8000, 6000, 5, 16383, 5, 0, 4, 102));
    assert(b.x == 1 && b.y == 1 && b.pressure == 0 && !b.contact && b.side2);
    assert(!sample(b, 4, 5, 0, 20, 0, 5, 4, 0, 0, 5));
    assert(!sample(b, -1, 5, 20, 20, 0, 5, 4, 0, 0, 5));
    assert(!sample(b, 4, 5, 20, 20, 0, 5, 6, 0, 0, 5));
    assert(!sample(b, 4, 5, 20, 20, 5, 5, 5, 0, 0, 5));
    std::cout << "WinTab pressure bounds, orientation, flags and stubs passed\n";
}
