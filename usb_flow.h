#pragma once
#include <algorithm>
#include <array>
#include <cstdint>
#include <vector>
#include <mutex>
#include <chrono>
#include <string>
#ifdef _WIN32
#include <windows.h>
#include <cfgmgr32.h>
#endif

namespace usbcheck {
inline int phase(int ms) { return ms<8000?0:ms<16000?1:ms<24000?2:3; }
struct Pause {int at, length;};
struct Stream {
    int packets=0, maxPause=0, gapCount=0, threshold=65, consecutive=0;
    std::array<int,4> counts{}, gaps{};
    std::vector<Pause> pauses;
    bool down=false, lostFocus=false;
    uint32_t lastStamp=0;
    int lastTime=-1;
    void interrupt() {down=false; consecutive=0;}
    void receive(int ms,uint32_t stamp,bool touching){
        if(ms<0||ms>30000)return;
        ++packets;
        if(!touching){interrupt();return;}
        ++counts[phase(ms)];
        // Source time, not repaint time. Exclude lifts, initial taps, delayed
        // out-of-order packets and gaps across focus or USB state changes.
        if(down){
            uint32_t dt=stamp-lastStamp;
            if(dt>0x7fffffffU)return;
            if(dt>=uint32_t(threshold)&&consecutive>=3){
                maxPause=std::max(maxPause,int(dt));
                ++gapCount;
                ++gaps[phase(lastTime)];
                if(pauses.size()<256)pauses.push_back({lastTime,int(dt)});
                consecutive=0;
            }
        }
        down=true; lastTime=ms; lastStamp=stamp; ++consecutive;
    }
    int pendingGap(int elapsed)const{
        if(!down||consecutive<3||lastTime<0||elapsed-lastTime<threshold)return 0;
        return elapsed-lastTime;
    }
    bool enough()const{
        return !lostFocus && std::all_of(counts.begin(),counts.end(),[](int x){return x>=20;});
    }
};
// A Windows PnP notification watches one instance, including brief removals
// between inventory samples. Only this mailbox is touched by the OS callback.
class Notifications {
    using Clock=std::chrono::steady_clock;
    Clock::time_point start;
    std::mutex lock;
    std::vector<std::pair<int,bool>> pending;
    bool overflow=false;
#ifdef _WIN32
    HCMNOTIFICATION subscription=nullptr;
    static DWORD CALLBACK event(HCMNOTIFICATION,void *context,CM_NOTIFY_ACTION action,
                                PCM_NOTIFY_EVENT_DATA,DWORD) {
        if(action!=CM_NOTIFY_ACTION_DEVICEINSTANCEREMOVED &&
           action!=CM_NOTIFY_ACTION_DEVICEINSTANCESTARTED)return ERROR_SUCCESS;
        auto &self=*static_cast<Notifications*>(context);
        std::lock_guard<std::mutex> guard(self.lock);
        auto ms=std::chrono::duration_cast<std::chrono::milliseconds>(Clock::now()-self.start).count();
        if(self.pending.size()<256)self.pending.emplace_back(int(ms),action==CM_NOTIFY_ACTION_DEVICEINSTANCESTARTED);
        else self.overflow=true;
        return ERROR_SUCCESS;
    }
#endif
public:
    ~Notifications(){close();}
    void close(){
#ifdef _WIN32
        if(subscription){CM_Unregister_Notification(subscription);subscription=nullptr;}
#endif
    }
    bool open(const std::wstring &key){
        close();pending.clear();overflow=false;start=Clock::now();
#ifdef _WIN32
        if(key.empty()||key.size()>=MAX_DEVICE_ID_LEN)return false;
        CM_NOTIFY_FILTER filter{};
        filter.cbSize=sizeof(filter);
        filter.FilterType=CM_NOTIFY_FILTER_TYPE_DEVICEINSTANCE;
        std::copy(key.begin(),key.end(),filter.u.DeviceInstance.InstanceId);
        pending.reserve(256);
        return CM_Register_Notification(&filter,this,event,&subscription)==CR_SUCCESS;
#else
        (void)key; return false;
#endif
    }
    template<class Trial> void drain(Trial &r){
        std::lock_guard<std::mutex> guard(lock);
        for(auto e:pending)if(e.first<=30000)r.edge(e.first,e.second);
        pending.clear();
        if(overflow){++r.errors;overflow=false;}
    }
};
}
