// Driver-replay regressions. No device, global shortcut hook or desktop required.
#ifdef NDEBUG
#undef NDEBUG
#endif
#include "../core.h"
#include <cassert>
#include <iostream>

int main(){
    using sensor::packet::PenSwitches;
    PenSwitches pressed;
    for(unsigned usage:{0x42,0x43,0x45,0x3c,0x5b})
        assert(!pressed.barrelValue(usage,1,0,1,true));
    assert(!pressed.barrelValue(0x5a,1,0,1,false));
    assert(!pressed.barrelValue(0x5a,1,0,255,true));
    assert(!pressed.barrelValue(0x5a,2,0,1,true));
    assert(pressed.barrelValue(0x5a,0,0,1,true)&&!pressed.secondaryBarrel);
    assert(pressed.barrelValue(0x5a,1,0,1,true));
    assert(!pressed.barrel&&pressed.secondaryBarrel&&!pressed.erase&&!pressed.tip);
    Event second;
    pressed.apply(second,false);
    second.pen=second.penButtonsOnly=true;
    auto session=[]{
        Session a;
        a.running=true;a.changeTask(PenKeys);
        return a;
    };
    {
        auto x=session();Event sample;
        sample.pen=sample.genericBarrel=sample.side=sample.contact=true;sample.maximum=1024;sample.value=600;
        x.record(sample,.3,.6,false);assert(x.unassignedSeen&&!x.side&&!x.tipSeen&&!x.nibLive()&&!x.probe.nib.count);
        unsigned char vk[]={2,0x41,0xa5,0x70,0xc6,0,6,0x7c,0,0xff,0x1f,20,15};
        Event mixed;mixed.side=true;
        auto profile=sensor::packet::identify(L"2FEB:0008",13,L"");
        sensor::packet::mergeVK(mixed,profile,vk,9);assert(!mixed.side2);
        sensor::packet::mergeVK(mixed,profile,vk,13);assert(mixed.side2&&!mixed.side);
    }
    auto a=session();
    a.record(second,-1,-1,false);
    Event ink;
    ink.pen=ink.contact=ink.genericBarrel=ink.side=true;
    ink.value=940;ink.maximum=1024;
    a.record(ink,.2,.6,false);
    assert(a.side2&&!a.side&&!a.tipSeen&&!a.eraser&&!a.nibLive());
    assert(a.probe.nib.count==0&&a.probe.rubber.count==0&&a.values.isEmpty());
    // The two streams need not be released in the same order they arrived.
    Event released=second;released.side2=false;
    a.record(released,-1,-1,false);
    assert(!a.b2&&!a.b1&&!a.side&&!a.nibLive());
    ink.side=ink.genericBarrel=false;
    a.record(ink,.2,.6,false);
    assert(a.tipSeen&&a.nibLive()&&a.probe.nib.count==1);

    // Some drivers send a generic barrel flag with the eraser shortcut.
    // Neither a numbered button nor a physical tail can be inferred from that.
    auto b=session();
    ink.eraser=ink.eraseModeOnly=ink.side=ink.genericBarrel=true;
    b.record(ink,.2,.6,false);
    assert(b.eraseModeSeen&&b.provisionalErase&&!b.eraser&&!b.side&&!b.side2&&!b.tipSeen);
    b.record(second,-1,-1,false);
    b.record(ink,.2,.6,false);
    b.record(released,-1,-1,false);
    assert(b.side2&&!b.side&&!b.eraser&&!b.tipSeen&&!b.nibLive());
    assert(!b.probe.rubber.count&&!b.probe.nib.count);

    // Keep deliberate simultaneous presses if the primary usage is explicit.
    auto c=session();
    c.record(second,-1,-1,false);
    ink.eraser=ink.eraseModeOnly=ink.genericBarrel=false;
    c.record(ink,.2,.6,false);
    assert(c.b1&&c.b2&&c.side&&c.side2&&!c.eraser&&!c.tipSeen);
    c.record(released,-1,-1,false);
    assert(c.b1&&!c.b2);
    auto d=session();
    ink.side=false;
    ink.value=0;
    d.record(ink,.2,.6,false);
    assert(!d.tipSeen&&!d.nibLive());
    ink.eraser=true;ink.value=300;
    d.record(ink,.2,.6,false);
    assert(d.eraser&&d.rub&&!d.tipSeen&&d.probe.rubber.count==1);
    auto mixed=session();
    Event hid;
    hid.pen=hid.contact=hid.raw=hid.side2=true;
    hid.value=540;hid.maximum=8191;hid.x=hid.y=.5;hid.time=300;
    auto buttons=sensor::packet::switchSnapshot(hid);
    assert(buttons.penButtonsOnly&&buttons.side2&&buttons.time==300&&!buttons.contact);
    assert(buttons.x<0&&buttons.y<0&&buttons.value<0&&buttons.maximum<0);
    mixed.record(buttons,-1,-1,false);
    Event wt;
    wt.pen=wt.raw=wt.contact=wt.eraser=wt.eraseModeOnly=true;
    wt.maximum=2047;wt.value=510;wt.signalName=L"WinTab";
    mixed.record(wt,.5,.5,true);
    assert(mixed.side2&&!mixed.eraser&&!mixed.tipSeen&&mixed.probe.source=="WinTab"&&!mixed.probe.changes);
    hid.side2=false;
    mixed.record(sensor::packet::switchSnapshot(hid),-1,-1,false);
    assert(!mixed.b2&&mixed.provisionalErase&&!mixed.nibLive());
    std::cout<<"PASS explicit pen switches, release order, erase-mode ambiguity, independent pressure and rear eraser\n";
}
