#pragma once
#include "xp_sdk.h"
#include <QtCore>
#include <functional>
#ifdef Q_OS_WIN
#include <qt_windows.h>
#include <atomic>
#endif
namespace xpsdk {
// Run the vendor runtime outside the window process. The only messages allowed
// back to the UI are status and numeric tablet-control signals.
#ifdef Q_OS_WIN
namespace worker {
inline std::atomic<bool> lost{false};
inline bool writeFrame(const QByteArray &b){
    DWORD n=0;
    return WriteFile(GetStdHandle(STD_OUTPUT_HANDLE),b.constData(),DWORD(b.size()),&n,nullptr)&&int(n)==b.size();
}
inline int WINAPI report(Packet p){
    if((p.type==2||p.type==4) && !lost.load()){
        if(!writeFrame("k "+QByteArray::number(p.type)+" "+QByteArray::number(p.type==2?p.status:0)+
           " "+QByteArray::number(p.type==2?p.physical:0)+" "+QByteArray::number(int(p.type==2&&p.virtualKey))+
           " "+QByteArray::number(p.type==4?p.wheel:0)+"\n"))lost=true;
    }
    return 0;
}
inline int WINAPI notify(Notification p){
    if(p.status==0||p.status==2)lost=true;
    return 0;
}
inline int run(){
    static_assert(sizeof(void*)==8 && sizeof(long)==4);
    auto in=GetStdHandle(STD_INPUT_HANDLE);
    char start=0;DWORD n=0;
    if(GetFileType(in)!=FILE_TYPE_PIPE || GetFileType(GetStdHandle(STD_OUTPUT_HANDLE))!=FILE_TYPE_PIPE ||
       !ReadFile(in,&start,1,&n,nullptr)||n!=1||start!='K')return 2;
    const auto path=QDir::toNativeSeparators(QCoreApplication::applicationDirPath()+"/sdk/libSign.dll");
    const auto wide=reinterpret_cast<LPCWSTR>(path.utf16());
    // Hold a non-writable, non-deletable handle until the module is loaded.
    HANDLE f=CreateFileW(wide,GENERIC_READ,FILE_SHARE_READ,nullptr,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,nullptr);
    if(f==INVALID_HANDLE_VALUE)return 3;
    QByteArray bytes(408680,'\0');
    bool valid=GetFileSize(f,nullptr)==DWORD(bytes.size()) && ReadFile(f,bytes.data(),DWORD(bytes.size()),&n,nullptr)
        && n==DWORD(bytes.size()) && QCryptographicHash::hash(bytes,QCryptographicHash::Sha256).toHex()==dllHash;
    HMODULE mod=valid ? LoadLibraryExW(wide,nullptr,LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR|LOAD_LIBRARY_SEARCH_SYSTEM32) : nullptr;
    CloseHandle(f);
    if(!mod)return 4;
    using Start=int (WINAPI*)();
    using Clean=void (WINAPI*)();
    using Read=int (WINAPI*)(Info*);
    using Register=long (WINAPI*)(decltype(&report));
    using Watch=long (WINAPI*)(decltype(&notify));
    using Remove=void (WINAPI*)(long);
#define PENLAB_BIND(Type,Name) auto Name=reinterpret_cast<Type>(GetProcAddress(mod,#Name));if(!Name)return 5
    PENLAB_BIND(Start,signInitialize);
    PENLAB_BIND(Start,signOpenDevice);
    PENLAB_BIND(Read,signGetDeviceInfo);
    PENLAB_BIND(Register,signRegisterDataCallBack);
    PENLAB_BIND(Watch,signRegisterDevNotifyCallBack);
    PENLAB_BIND(Remove,signUnregisterDataCallBack);
    PENLAB_BIND(Remove,signUnregisterDevNotifyCallBack);
    PENLAB_BIND(Start,signCloseDevice);
    PENLAB_BIND(Clean,signClean);
#undef PENLAB_BIND
    if(signInitialize()!=0)return 6;
    int code=7;
    if(signOpenDevice()==0){
        Info info{};
        if(signGetDeviceInfo(&info)==0 && info.xmax>info.xmin && info.ymax>info.ymin){
            long status=signRegisterDevNotifyCallBack(notify);
            long data=status>=0?signRegisterDataCallBack(report):-1;
            if(data>=0){
                if(!lost.load() && writeFrame("ok\n")){
                    QTimer watch;
                    QObject::connect(&watch,&QTimer::timeout,[in]{
                        DWORD pending=0;
                        if(lost.load() || !PeekNamedPipe(in,nullptr,0,nullptr,&pending,nullptr)||pending)
                            QCoreApplication::quit();
                    });
                    watch.start(40);
                    code=QCoreApplication::exec();
                }
                lost=true;
                signUnregisterDataCallBack(data);
            }
            if(status>=0)signUnregisterDevNotifyCallBack(status);
        }
        signCloseDevice();
    }
    signClean();
    // Process exit unloads the module after all callbacks have stopped.
    return code;
}
}
#endif

struct Channel : QObject {
    QProcess *child=nullptr;
    QString attempted;
    bool ready=false;
    std::function<void(bool)> state;
    std::function<void(int,int,unsigned,unsigned,int)> packet;
    void stop(bool reset=true){
        if(reset)attempted.clear();
        auto *p=child;
        child=nullptr;
        ready=false;
        if(!p)return;
        p->disconnect(this);
        if(state)state(false);
        p->closeWriteChannel();
        if(p->state()==QProcess::NotRunning)p->deleteLater();
        else {
            connect(p,qOverload<int,QProcess::ExitStatus>(&QProcess::finished),p,&QObject::deleteLater);
            QTimer::singleShot(1200,p,[p]{if(p->state()!=QProcess::NotRunning)p->kill();});
        }
    }
    ~Channel(){state={};stop();}
    void sync(const QString &target){
        if(target==attempted)return;
        stop();
        if(target.isEmpty())return;
        // Wait for the old worker to relinquish the SDK on device changes.
        for(auto p:findChildren<QProcess*>())if(p->state()!=QProcess::NotRunning)return;
        attempted=target;
        auto *p=child=new QProcess(this);
        p->setStandardErrorFile(QProcess::nullDevice());
        connect(p,&QProcess::started,this,[this,p]{if(child==p)p->write("K",1);});
        connect(p,&QProcess::readyReadStandardOutput,this,[this,p]{
            while(child==p&&p->canReadLine()){
                const auto line=p->readLine(80).trimmed();
                if(!ready && line=="ok"){ready=true;if(state)state(true);continue;}
                if(!ready)continue;
                const auto parts=line.split(' ');
                if(parts.size()!=6 || parts[0]!="k")continue;
                int v[5]={};bool good=true;
                for(int i=0;i<5;++i){bool ok=false;v[i]=parts[i+1].toInt(&ok);good=good&&ok;}
                if(good && (v[0]==2||v[0]==4) && v[2]>=0 && v[2]<=65535 && (v[3]==0||v[3]==1) && packet)
                    packet(v[0],v[1],v[2],v[3],v[4]);
            }
            if(child==p&&p->bytesAvailable()>4096)stop(false);
        });
        connect(p,&QProcess::errorOccurred,this,[this,p](QProcess::ProcessError){if(p==child)stop(false);});
        connect(p,qOverload<int,QProcess::ExitStatus>(&QProcess::finished),this,[this,p]{if(p==child)stop(false);});
        QTimer::singleShot(5500,p,[this,p]{if(p==child&&!ready)stop(false);});
        p->start(QCoreApplication::applicationFilePath(),QStringList{"--xppen-controls"});
    }
};
}
