#ifdef NDEBUG
#undef NDEBUG
#endif
#include "../surface.h"
#include "../pad_packets.h"
#include <cassert>
int main(int argc,char **argv){
    QApplication app(argc,argv);
    QTemporaryDir dir;assert(dir.isValid());storeDir=dir.path();assets="assets";
    Catalog catalog;catalog.load();
    auto m=catalog.get(0);assert(m.keys==4 && m.position());
    Surface pane;pane.model=m;pane.resize(920,580);pane.show();
    const auto pic=artwork(m.layout,1600,true);
    assert(!pic.isNull());
    const auto area=fit(pic.size(),QRectF(pane.rect()).adjusted(12,14,-12,-76));
    auto lights=[&](int expected){
        const auto image=pane.grab().toImage();
        const auto points=m.map["pts"].toArray();
        for(int i=0;i<4;++i){
            auto xy=points[i].toArray();
            const QPointF center=area.topLeft()+QPointF(area.width()*xy[0].toDouble(),area.height()*xy[1].toDouble());
            bool amber=false;
            for(int dx=-13;dx<=13;++dx)for(int dy=-13;dy<=13;++dy){
                auto pixel=image.pixelColor(((center+QPointF(dx,dy))*image.devicePixelRatio()).toPoint());
                if(pixel==QColor("#ffb345"))amber=true;
            }
            assert(amber==(expected==i+1));
        }
    };
    for(int mode=0;mode<2;++mode){
        ar=dark=bool(mode);
        Session session;session.model=0;session.running=true;session.changeTask(Controls);
        session.identity.name=L"XP-Pen Star G960S Plus";session.identity.vidpid=L"28BD:0918";
        session.identity.direct=session.identity.usb=session.identity.ink=true;
        bool uncertain=false;
        assert(catalog.identify(session.identity,uncertain)==0&&!uncertain);
        pane.s=&session;
        sensor::packet::State hw;
        const auto *profile=sensor::packet::controlLayout(L"28BD:0918",12,L"");
        assert(profile);
        auto send=[&](int key){
            sensor::packet::Byte report[12]={2,0xf0};
            if(key)report[2]=1u<<(key-1);
            std::vector<Event> out;
            assert(sensor::packet::panel(hw,out,*profile,report,12) && out.size()==1);
            auto e=out.front();e.reportId=session.identity.vidpid;e.reportLength=12;
            session.record(e,-1,-1,false);
        };
        int serial=0;
        for(int physical:{4,2,1,3}){
            session.keyFlash.clear();
            Event key;key.pressed=true;
            key.signalName=L"Tablet shortcut S"+std::to_wstring(++serial)+L" ↓";
            session.record(key,-1,-1,false);
            assert(session.up.size()==serial-1 && session.down.isEmpty());lights(0);
            send(physical);
            assert(session.down.contains(physical));
            key.pressed=false;key.signalName=L"Tablet shortcut S"+std::to_wstring(serial)+L" ↑";
            session.record(key,-1,-1,false);
            assert(session.shortcutOnly() && !session.lastSignalMapped && session.lastHardware.startsWith("K"+n(physical)));
            assert(session.signalText()==session.hardwareLabel() && !session.signalText().contains("S"+n(serial)));
            lights(physical);
            if(serial==1 && !qEnvironmentVariable("LAB_SHOTS").isEmpty())
                pane.grab().save(qEnvironmentVariable("LAB_SHOTS")+"/real-key-"+n(mode)+".png");
            send(0);assert(session.up.contains(physical)&&session.down.isEmpty());
        }
        assert(session.hardwareTransitions==8&&session.shortcutTransitions==8 && session.complete(Controls,m));
        session.restartTask();assert(session.hardwareLabel().isEmpty()&&!session.hardwareTransitions&&!session.shortcutTransitions);
        session.sdkConnected(true);
        for(int key:{4,2,1,3}){
            session.keyFlash.clear();
            session.sdkPacket(2,1,1u<<(key-1),0,0);
            assert(session.sdkOwn && session.down.contains(key));lights(key);
            if(key==4 && !qEnvironmentVariable("LAB_SHOTS").isEmpty())
                pane.grab().save(qEnvironmentVariable("LAB_SHOTS")+"/sdk-key-"+n(mode)+".png");
            session.sdkPacket(2,0,0,0,0);
            assert(session.up.contains(key) && session.down.empty());
        }
        assert(session.complete(Controls,m) && session.sdkTransitions==8);
        pane.s=nullptr;
    }
    qInfo()<<"PASS XP-Pen G960S Plus 4 2 1 3 (separate S1 S2 S3 S4), verified amber position on photo, release, no false lights, both themes";
}
