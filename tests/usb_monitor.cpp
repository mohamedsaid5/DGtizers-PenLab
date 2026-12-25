#ifdef NDEBUG
#undef NDEBUG
#endif
#include "../usb_monitor.h"
#include <cassert>
#include <iostream>
using namespace usbcheck;

int main() {
    const std::wstring a=L"USB\\VID_256C&PID_2008\\A",b=L"USB\\VID_256C&PID_2008\\B";
    Snapshot both{true,{a,b}}, onlyB{true,{b}}, none{true,{}}, failed;
    auto finish=[](Run &r,const Snapshot &s){
        for(int ms=r.elapsed+250;ms<=30000;ms+=250)r.sample(ms,s);
        assert(!r.running());
    };
    Run steady;
    assert(!steady.start(a, failed, true) && !steady.start(a, onlyB, true));
    assert(steady.start(a, both, false));
    assert(!steady.start(b, both, false));
    steady.sample(250,{true,{a}});
    steady.sample(500,both);
    finish(steady, both);
    assert(steady.result==Result::stable && steady.drops==0 && steady.reads==121);
    steady.sample(30500,onlyB);
    assert(steady.result==Result::stable && steady.drops==0);
    Run unstable;
    assert(unstable.start(a, both, false));
    unstable.sample(250,onlyB);
    unstable.sample(500,onlyB);
    unstable.sample(750,both);
    unstable.sample(1000,both);
    unstable.sample(1250,onlyB);
    finish(unstable,onlyB);
    assert(unstable.result==Result::interrupted && unstable.drops==2 && unstable.returns==1);
    assert(unstable.changes.size()==3 && unstable.changes.back().ms==1250);
    Run absent;
    assert(!absent.start({},none,false));
    assert(absent.start({},none,true));
    finish(absent,none);
    assert(absent.result==Result::absent && !absent.connected);
    Run unknown;
    assert(unknown.start({},onlyB,true));
    unknown.sample(250,both);
    finish(unknown,onlyB);
    assert(unknown.result==Result::unassigned && unknown.key.empty());
    Run uncertain;
    assert(uncertain.start(a,both,false));
    uncertain.sample(250,failed);
    finish(uncertain,both);
    assert(uncertain.result==Result::incomplete && uncertain.errors==1 && !uncertain.drops);
    assert(uncertain.start(a,both,false));
    uncertain.sample(35000,both);
    assert(uncertain.result==Result::incomplete);
    assert(uncertain.start({},none,true));
    uncertain.sample(30000,none);
    assert(uncertain.result==Result::incomplete);
    assert(advice({unstable},OtherPC::issue)==Advice::compare);
    assert(advice({unstable,steady},OtherPC::issue)==Advice::cable);
    assert(advice({unstable,absent,steady},OtherPC::issue)==Advice::port);
    assert(advice({unstable,absent,unknown},OtherPC::issue)==Advice::retry);
    assert(advice({unstable,absent,unstable},OtherPC::unknown)==Advice::uncertain);
    assert(advice({unstable,absent,unstable},OtherPC::works)==Advice::station);
    assert(advice({unstable,absent,unstable},OtherPC::issue)==Advice::inspect);
    std::cout<<"PASS USB target identity, unplug, missing, unknown arrival, timing, failed polls and comparisons\n";
}
