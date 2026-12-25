#include <windows.h>
#include "xp_sdk.h"
#include "libSign.h"
#include <type_traits>
using namespace UG_LIBSIGN;
static_assert(sizeof(DATAPACKET)==sizeof(xpsdk::Packet));
static_assert(sizeof(TABLET_DEVICEINFO)==sizeof(xpsdk::Info));
static_assert(sizeof(STATUSPACKET)==sizeof(xpsdk::Notification));
static_assert(std::is_same_v<PACKDATAPROC,int (__stdcall *)(DATAPACKET)>);
static_assert(std::is_same_v<DEVNOTIFYPROC,int (__stdcall *)(STATUSPACKET)>);
static_assert(KeyStatus_Up==0 && KeyStatus_Down==1 && EventType_Key==2 && EventType_Wheel==4);
static_assert(offsetof(TABLET_DEVICEINFO,serialnum)==offsetof(xpsdk::Info,serial));
static_assert(offsetof(STATUSPACKET,status)==offsetof(xpsdk::Notification,status));
#define CHECK(a,b) static_assert(offsetof(DATAPACKET,a)==offsetof(xpsdk::Packet,b))
CHECK(eventtype,type);CHECK(physical_key,physical);CHECK(virtual_key,virtualKey);
CHECK(keystatus,status);CHECK(penstatus,penStatus);CHECK(x,x);CHECK(y,y);
CHECK(pressure,pressure);CHECK(wheel_direction,wheel);CHECK(button,penButton);
CHECK(tiltX,tiltX);CHECK(tiltY,tiltY);
