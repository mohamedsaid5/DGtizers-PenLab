#pragma once
#include "core.h"
#include "driver_pages.h"

// A generic HID/USB driver is not proof of an installed vendor utility.
// Only the connected device can select an allow-listed help page. Bus strings,
// catalog edits and stored reports are never treated as URLs or commands.
struct DriverHints {
    S maker, website, connection, advice;
    bool needsReview=false, conflict=false;
    vendor_pages::Page destination=vendor_pages::Centre;
    S status,code;
    static S company(const S &raw){
        const S v=norm(raw);
        for(const char *brand:{"XPPen","Huion","Wacom","BOSTO","VEIKK","DigiDraw","Xencelabs","ugee","GAOMON","TourBox"})
            if(v.contains(norm(brand)))return brand;
        return {};
    }
    static S serviceState(const Device &d){
        if(d.driverService.empty())return {};
#ifdef Q_OS_WIN
        SC_HANDLE scm=OpenSCManagerW(nullptr,nullptr,SC_MANAGER_CONNECT);
        if(scm){
            SC_HANDLE service=OpenServiceW(scm,d.driverService.c_str(),SERVICE_QUERY_STATUS);
            CloseServiceHandle(scm);
            if(service){
                SERVICE_STATUS state{};const bool ok=QueryServiceStatus(service,&state);
                CloseServiceHandle(service);
                if(ok&&state.dwCurrentState==SERVICE_RUNNING)return L("Running","تعمل");
                if(ok&&state.dwCurrentState==SERVICE_STOPPED)return L("Stopped","متوقفة");
            }
        }
#endif
        return L("Unknown","غير متاح");
    }
    static DriverHints describe(const Device &d, const Model &m, const Session *s){
        DriverHints h;
        if(!d.candidate || d.key.empty())return h;
        const S id=str(d.vidpid).toUpper();
        const S hw=str(d.name+L" "+d.hardware).toUpper();
        if(id.startsWith("056A:") || (id!="0ED1:7821"&&hw.contains("WACOM"))){
            h.maker="Wacom";
            h.website="https://www.wacom.com/en-us/support/product-support/Drivers";
        }else if(id=="0ED1:7821"||hw.contains("BOSTO")){
            h.maker="BOSTO";
            h.website="https://www.bostotablet.com/driver/";
        }
        const auto *r=vendor_pages::get(m.id);
        const bool uncertain=s&&(s->ambig||s->manual);
        S physical=id.startsWith("056A:")?S("Wacom"):id.startsWith("2FEB:")?S("VEIKK"):
                   id=="0ED1:7821"?S("BOSTO"):company(hw);
        if(physical.isEmpty() && id=="28BD:0918")physical="XPPen";
        if(r&&!m.deleted && (physical.isEmpty()||physical==r->maker)){
            h.maker=r->maker;h.website=uncertain?r->centre:r->url;
            h.destination=uncertain?vendor_pages::Centre:r->page;h.code=r->search;
        }else if(!physical.isEmpty()){
            for(auto &entry:vendor_pages::book)if(physical==entry.maker){
                h.maker=physical;h.website=entry.centre;break;
            }
        }
        const S provider=company(str(d.driverProvider)+ " "+str(d.driver));
        const bool generic=str(d.driverProvider).contains("Microsoft",Qt::CaseInsensitive)||
            str(d.driver).contains("HID",Qt::CaseInsensitive);
        h.conflict=!provider.isEmpty()&&!h.maker.isEmpty()&&provider!=h.maker;
        h.status=d.driverProblem?L("Setup issue","مشكلة في التعريف"):
            h.conflict?L("Check provider","راجع مزوّد التعريف"):
            !provider.isEmpty()&&provider==h.maker?L("Vendor driver","تعريف الشركة"):
            generic?L("Windows driver","تعريف ويندوز"):
            L("Vendor driver unconfirmed","تعريف الشركة غير مؤكّد");
        if(h.conflict){
            h.needsReview=true;
            h.advice=L("Provider differs from the brand. Check for shared OEM support before changing drivers. ",
                       "المزوّد مختلف عن العلامة. راجع توافق التعريف المشترك قبل تغييره. ");
        }
        const bool tested=s && s->samples>0;
        const bool interfaceOnly=!d.ink&&!d.direct&&!m.remote();
        if(d.driverProblem){
            h.connection=L("Windows reports an incomplete device setup","ويندوز أبلغ عن مشكلة في تثبيت الجهاز");
            h.needsReview=true;
        }else if(tested)h.connection=L("Pen samples recorded in this test","تم تسجيل عينات قلم في الفحص ده");
        else if(m.remote())h.connection=L("Controller selected","ريموت محدد");
        else if(interfaceOnly){
            h.connection=L("No direct pen input confirmed","مدخل القلم لسه غير مؤكد");
            h.needsReview=true;
        }else h.connection=L("Pen interface detected. Verify with a stroke.","مدخل قلم موجود. جرّب خط للتأكد.");
        if(h.maker=="BOSTO" && sensor::packet::bostoCode(d)==L"T640"){
            h.advice=L("Check T640 / T640K / T640KD on the back. T0640 alone does not identify the keys.",
                       "راجع الملصق لاختيار T640 أو T640K أو T640KD. كود T0640 وحده ما يحددش الأزرار.");
            h.needsReview=true;
        }else if(h.maker=="BOSTO" && m.id<0){
            h.advice=L("Check the exact suffix on the tablet before choosing a BOSTO driver.",
                       "راجع آخر حروف كود الموديل على الجهاز قبل اختيار تعريف BOSTO.");
        }
        if(!h.advice.isEmpty())h.advice+=" ";
        if(s && s->task==Controls && Session::applicable(Controls,m)){
            if(!d.controls&&s->lastSignal.isEmpty())
                h.advice+=L("No control endpoint confirmed. ","واجهة الأزرار غير مؤكدة. ");
            h.advice+=s->unplaced?
                L("A signal arrived without a verified key position. Check it in the vendor panel.",
                  "وصلت إشارة من غير مكان مؤكد. جرّب الزر في لوحة الشركة."):
                s->lastSignal.isEmpty()?
                L("Test each switch in the manufacturer's panel. Check that shortcuts are enabled.",
                  "جرّب كل زر في لوحة الشركة واتأكد إن الاختصارات مفعّلة."):
                L("Compare the reported positions with the actual switches.","طابق الأماكن الظاهرة مع الأزرار الفعلية.");
        }
        if(h.needsReview){
            h.advice+=L(" Check the data cable, then look for the Windows driver for the printed model. Refresh after setup.",
                        " راجع كابل البيانات وتعريف ويندوز للموديل المطبوع. حدّث القائمة بعد التثبيت.");
        }
        return h;
    }
};
