#ifdef NDEBUG
#undef NDEBUG
#endif
#include "../surface.h"
#include "../xp_session.h"
#include <cassert>
#include <cstdio>
int main(int argc,char **argv) {
    QCoreApplication app(argc,argv);
    if(argc==2 && QByteArray(argv[1])=="--xppen-controls"){
        if(getchar()!='K')return 1;
        std::puts("k 2 1 8 0 0\nok\nwrong\nk 2 1 999999 0 0\nk 2 1 4 0 0\nk 2 0 4 0 0");
        fflush(stdout);getchar();return 0;
    }
    using namespace xpsdk;
    assert(eligible(L"28BD:0918",0));
    assert(!eligible(L"28BD:0918",73) && !eligible(L"28BD:0917",0));
    assert(!eligible(L"28BD:0202",79) && !eligible(L"28BD:0918",-1));
    Device d;d.vidpid=L"28BD:0918";
    Device peer;peer.name=L"UGEE";
    Device other;other.vidpid=L"056A:0331";
    assert(potential(d)&&potential(peer)&&!potential(other));
    Session s;s.running=true;s.task=::Controls;s.model=0;s.identity=d;s.sdkConnected(true);
    auto fire=[&](int key,int status){s.sdkPacket(2,status,1u<<(key-1),1,0);};
    s.ambig=true;fire(1,1);s.ambig=false;s.manual=true;fire(1,1);s.manual=false;
    s.direct=true;fire(1,1);s.direct=false;
    s.sdkPacket(1,1,1,0,0);s.sdkPacket(3,1,1,0,0);s.sdkPacket(2,1,0,1,0);s.sdkPacket(4,1,0,0,-1);
    assert(s.unplaced==2 && s.seen.empty() && s.dir.empty());
    for(int mask:{3,16}){s.sdkPacket(2,1,mask,0,0);s.sdkPacket(2,0,0,0,0);}
    assert(s.seen.empty());
    Event e;e.key=2;e.reportId=d.vidpid;e.reportLength=12;e.mapped=true;e.pressed=true;
    for(int key:{4,2,1,3}){
        fire(key,1);fire(key,1);s.control(e);
        assert(s.sdkOwn && s.lastKey==key && s.down.size()==1 && s.down.contains(key));
        if(key==2)s.sdkPacket(2,0,0,0,0);else fire(key,0);
        assert(s.down.empty() && s.up.contains(key));
    }
    assert(s.up.size()==4 && s.sdkTransitions==8 && s.hardwareTransitions==8);
    s.restartTask();fire(1,1);s.sdkConnected(false);
    assert(s.down.empty()&&s.up.empty());
    s.sdkConnected(true);s.control(e);fire(4,1);
    assert(s.hidOwn && s.lastKey==2 && !s.seen.contains(4));
    e.pressed=false;s.control(e);s.restartTask();s.sdkConnected(false);
    Channel c;int packets=0;
    c.state=[&](bool up){s.sdkConnected(up);};
    c.packet=[&](int t,int st,unsigned m,unsigned v,int w){
        s.sdkPacket(t,st,m,v,w);
        if(++packets==2)app.quit();
    };
    c.sync("one");auto first=c.child;c.sync("one");assert(first && c.child==first);
    QTimer::singleShot(3500,&app,&QCoreApplication::quit);
    app.exec();assert(packets==2 && s.up.contains(3));c.stop();
    assert(!s.sdkReady && !c.child && c.attempted.isEmpty());
    first->waitForFinished(1000);
    int total=0;
    for(int i=0;i<int(std::size(penlab18::devices));++i){
        for(auto &entry:{std::wstring(L"28BD:0918"),std::wstring(L"FFFF:FFFF")})
            if(eligible(entry,i))assert(i==0);
        bool found=false;
        auto replay=[&](const sensor::packet::Controls &v){
            if(!eligible(v.id,i))return;
            found=true;Session a;a.running=true;a.task=::Controls;a.model=i;a.identity.vidpid=v.id;a.sdkConnected(true);
            const int keys=penlab18::devices[i].nKeys;
            for(int k=keys;k;k--){a.sdkPacket(2,1,1u<<(k-1),0,0);a.sdkPacket(2,0,0,0,0);}
            assert(a.up.size()==keys && a.sdkTransitions==keys*2 && a.down.empty());
        };
        for(auto &v:sensor::packet::xpPanels)replay(v);
        for(auto &v:sensor::packet::additionalControls)replay(v);
        for(auto &v:sensor::packet::controls)replay(v);
        if(found)++total;
    }
    qInfo()<<"PASS simulated SDK key masks, ownership and isolated child protocol. Eligible catalog rows"<<total;
}
