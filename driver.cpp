// On-demand Windows Update Agent integration for a single attached tablet.
// No background service, shell commands, private download hosts or forced updates.
#include "driver.h"
#include <QDialog>
#include <QMessageBox>
#include <QLabel>
#include <QVBoxLayout>
#include <QPushButton>
#include <QDesktopServices>
#include <QTimer>
#include <QUrl>
#include <QRegularExpression>
#include <QSet>
#include <QThreadPool>
#include <QRunnable>
#include <atomic>
#include <memory>
#ifdef Q_OS_WIN
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <setupapi.h>
#include <cfgmgr32.h>
#include <wuapi.h>
#include <oleauto.h>
#endif

namespace driver {
namespace {
QString trFor(bool arabic, const char *english, const char *arab) {
    return QString::fromUtf8(arabic ? arab : english);
}
#ifdef Q_OS_WIN
using Str = QString;
struct Offer {
    Str usbRoot, hardware, uid, name;
    LONG revision = 0;
    bool equals(const Offer &o) const {
        return usbRoot == o.usbRoot && hardware == o.hardware && uid == o.uid && revision == o.revision &&
               name == o.name;
    }
};
enum class State {
    Initial,
    OfferFound,
    NoMatch,
    Multiple,
    DeviceChanged,
    Terms,
    Locked,
    RebootFirst,
    Installed,
    Restart,
    Error,
    Cancelled
};
struct Job {
    std::atomic<bool> done{false};
    // A single atomic transition decides whether cancel or handoff to Windows wins.
    enum Phase { Query, Download, Commit, Cancel };
    std::atomic<int> phase{Query};
    State result = State::Initial;
    HRESULT hr = S_OK;
    Offer offer;
    void checkCancel() const {
        if (phase == Cancel)
            throw State::Cancelled;
    }
    bool cancel() {
        int old = phase.load();
        while (old != Commit && !phase.compare_exchange_weak(old, Cancel)) {
        }
        return old != Commit;
    }
};
std::atomic<bool> busy{false};

void require(HRESULT hr) {
    if (FAILED(hr))
        throw hr;
}
struct Apartment {
    Apartment() { require(CoInitializeEx(nullptr, COINIT_MULTITHREADED)); }
    ~Apartment() { CoUninitialize(); }
};
template <class T> struct Com {
    T *p = nullptr;
    Com() = default;
    Com(const Com &) = delete;
    Com &operator=(const Com &) = delete;
    T *operator->() const {
        if (!p)
            throw HRESULT(E_POINTER);
        return p;
    }
    T **out() {
        Q_ASSERT(!p);
        return &p;
    }
    ~Com() {
        if (p)
            p->Release();
    }
};
struct Text {
    BSTR p = nullptr;
    Text() = default;
    Text(const Text &) = delete;
    explicit Text(const wchar_t *s) : p(SysAllocString(s)) {
        if (!p)
            throw HRESULT(E_OUTOFMEMORY);
    }
    ~Text() { SysFreeString(p); }
    Str string() const { return p ? Str::fromWCharArray(p, int(SysStringLen(p))) : Str(); }
};
struct Devices {
    HDEVINFO h = SetupDiGetClassDevsW(nullptr, nullptr, nullptr, DIGCF_PRESENT | DIGCF_ALLCLASSES);
    ~Devices() {
        if (h != INVALID_HANDLE_VALUE)
            SetupDiDestroyDeviceInfoList(h);
    }
};
struct Snapshot {
    Str root;
    QSet<Str> ids;
};

// Compare with actual SPDRP_HARDWAREID strings, never SPDRP_COMPATIBLEIDS or
// a title substring. Require exactly one present USB parent for the VID:PID.
// A composite device may also offer interface-specific HID hardware IDs.
Snapshot snapshot(Str key) {
    Devices list;
    if (list.h == INVALID_HANDLE_VALUE)
        throw HRESULT(HRESULT_FROM_WIN32(GetLastError()));
    Str suffix = "VID_" + key.left(4) + "&PID_" + key.right(4);
    Str usb = "USB\\" + suffix, hid = "HID\\" + suffix;
    auto exact = [&](const Str &value) {
        return value == usb || value == hid || value.startsWith(usb + "&") || value.startsWith(hid + "&");
    };
    Snapshot snap;
    DEVINST root = 0;
    QVector<SP_DEVINFO_DATA> possible;
    for (DWORD i = 0;; i++) {
        SP_DEVINFO_DATA info{};
        info.cbSize = sizeof(info);
        if (!SetupDiEnumDeviceInfo(list.h, i, &info)) {
            DWORD err = GetLastError();
            if (err != ERROR_NO_MORE_ITEMS)
                throw HRESULT(HRESULT_FROM_WIN32(err));
            break;
        }
        wchar_t path[MAX_DEVICE_ID_LEN] = {};
        if (!SetupDiGetDeviceInstanceIdW(list.h, &info, path, MAX_DEVICE_ID_LEN, nullptr))
            continue;
        Str id = Str::fromWCharArray(path).toUpper();
        if (!exact(id.section('\\', 0, 1)))
            continue;
        possible.append(info);
        if (id.startsWith(usb + "\\")) {
            if (!snap.root.isEmpty())
                throw State::Multiple;
            snap.root = id;
            root = info.DevInst;
        }
    }
    if (snap.root.isEmpty())
        throw State::DeviceChanged;
    for (auto info : possible) {
        DEVINST current = info.DevInst;
        for (int hops = 0; hops < 12 && current != root; hops++) {
            DEVINST next;
            if (CM_Get_Parent(&next, current, 0) != CR_SUCCESS)
                break;
            current = next;
        }
        if (current != root)
            continue;
        wchar_t multi[4096] = {};
        DWORD type = 0, bytes = 0;
        if (!SetupDiGetDeviceRegistryPropertyW(list.h, &info, SPDRP_HARDWAREID, &type,
                                               reinterpret_cast<BYTE *>(multi), sizeof(multi) - sizeof(wchar_t),
                                               &bytes) ||
            type != REG_MULTI_SZ || bytes % sizeof(wchar_t))
            continue;
        for (auto s = multi; s < multi + bytes / sizeof(wchar_t) && *s; s += wcslen(s) + 1) {
            Str value = Str::fromWCharArray(s).toUpper();
            if (exact(value))
                snap.ids.insert(value);
        }
    }
    if (snap.ids.isEmpty())
        throw State::DeviceChanged;
    return snap;
}

// MinGW's wuapi.h lacks the derived dual interface. Use its documented
// IDispatch property, obtained on IWindowsDriverUpdate's own interface.
Str hardware(IUpdate *update) {
    static const IID driverIID = {0xb383cd1a, 0x5ce9, 0x4504, {0x9f, 0x63, 0x76, 0x4b, 0x12, 0x36, 0xf1, 0x91}};
    Com<IDispatch> drv;
    require(update->QueryInterface(driverIID, reinterpret_cast<void **>(drv.out())));
    wchar_t key[] = L"DriverHardwareID";
    LPOLESTR name = key;
    DISPID id;
    require(drv->GetIDsOfNames(IID_NULL, &name, 1, LOCALE_USER_DEFAULT, &id));
    DISPPARAMS noArgs{};
    VARIANT data;
    VariantInit(&data);
    HRESULT status =
        drv->Invoke(id, IID_NULL, LOCALE_USER_DEFAULT, DISPATCH_PROPERTYGET, &noArgs, &data, nullptr, nullptr);
    Str value;
    if (SUCCEEDED(status) && data.vt == VT_BSTR && data.bstrVal)
        value = Str::fromWCharArray(data.bstrVal, int(SysStringLen(data.bstrVal))).toUpper();
    VariantClear(&data);
    require(status);
    return value;
}
template <class T> void completed(T *result) {
    if (!result)
        throw HRESULT(E_POINTER);
    LONG code = 0;
    OperationResultCode status = orcNotStarted;
    require(result->get_HResult(&code));
    require(code);
    require(result->get_ResultCode(&status));
    if (status != orcSucceeded)
        throw HRESULT(E_FAIL);
}

void run(Job &j, const Str &key, const Offer &consent) {
    Apartment apt;
    bool installing = !consent.uid.isEmpty();
    Snapshot initial = snapshot(key);
    if (installing && (initial.root != consent.usbRoot || !initial.ids.contains(consent.hardware)))
        throw State::DeviceChanged;
    Com<IUpdateSession> session;
    require(CoCreateInstance(__uuidof(UpdateSession), nullptr, CLSCTX_INPROC_SERVER, __uuidof(IUpdateSession),
                             reinterpret_cast<void **>(session.out())));
    Text app(L"PenLab 2.1.0 Beta");
    require(session->put_ClientApplicationID(app.p));
    Com<IUpdateSearcher> search;
    require(session->CreateUpdateSearcher(search.out()));
    // The Windows/WSUS source and organization policy remain unchanged.
    Text filter(L"IsInstalled=0 and IsHidden=0 and Type='Driver'");
    Com<ISearchResult> result;
    j.checkCancel();
    require(search->Search(filter.p, result.out()));
    j.checkCancel();
    OperationResultCode status = orcNotStarted;
    require(result->get_ResultCode(&status));
    if (status != orcSucceeded)
        throw HRESULT(E_FAIL);
    Com<IUpdateCollection> list;
    require(result->get_Updates(list.out()));
    LONG count = 0;
    require(list->get_Count(&count));
    Com<IUpdate> selected;
    for (LONG i = 0; i < count; i++) {
        j.checkCancel();
        Com<IUpdate> update;
        require(list->get_Item(i, update.out()));
        UpdateType type = utSoftware;
        require(update->get_Type(&type));
        if (type != utDriver)
            continue;
        Str match = hardware(update.p);
        if (!initial.ids.contains(match))
            continue;
        if (selected.p)
            throw State::Multiple;
        Com<IUpdateIdentity> identity;
        require(update->get_Identity(identity.out()));
        Text name, id;
        require(update->get_Title(&name.p));
        require(identity->get_UpdateID(&id.p));
        LONG revision = 0;
        require(identity->get_RevisionNumber(&revision));
        if (name.string().isEmpty() || id.string().isEmpty() || revision < 0)
            throw HRESULT(E_UNEXPECTED);
        j.offer = {initial.root, match, id.string(), name.string(), revision};
        selected.p = update.p;
        selected.p->AddRef();
    }
    if (!selected.p)
        throw State::NoMatch;
    if (installing && !consent.equals(j.offer))
        throw State::DeviceChanged;
    auto verify = [&] {
        j.checkCancel();
        auto now = snapshot(key);
        if (now.root != j.offer.usbRoot || !now.ids.contains(j.offer.hardware))
            throw State::DeviceChanged;
    };
    verify();
    VARIANT_BOOL flag = VARIANT_FALSE;
    require(selected->get_EulaAccepted(&flag));
    if (!flag)
        throw State::Terms;
    require(selected->get_IsBeta(&flag));
    if (flag)
        throw State::Terms;
    Com<IInstallationBehavior> behavior;
    require(selected->get_InstallationBehavior(behavior.out()));
    require(behavior->get_CanRequestUserInput(&flag));
    if (flag)
        throw State::Terms;
    if (!installing) {
        j.result = State::OfferFound;
        return;
    }
    // Only after explicit consent. Reuse the exact driver whose ID, revision,
    // hardware ID and title were verified in this second search.
    static const CLSID collectionID = {
        0x13639463, 0x00db, 0x4646, {0x80, 0x3d, 0x52, 0x80, 0x26, 0x14, 0x0d, 0x88}};
    Com<IUpdateCollection> single;
    require(CoCreateInstance(collectionID, nullptr, CLSCTX_INPROC_SERVER, __uuidof(IUpdateCollection),
                             reinterpret_cast<void **>(single.out())));
    LONG index = -1;
    require(single->Add(selected.p, &index));
    if (index != 0)
        throw HRESULT(E_UNEXPECTED);
    Com<IUpdateInstaller> installer;
    require(session->CreateUpdateInstaller(installer.out()));
    require(installer->put_AllowSourcePrompts(VARIANT_FALSE));
    require(installer->put_Updates(single.p));
    auto ready = [&] {
        require(installer->get_IsBusy(&flag));
        if (flag)
            throw State::Locked;
        require(installer->get_RebootRequiredBeforeInstallation(&flag));
        if (flag)
            throw State::RebootFirst;
    };
    ready();
    int old = Job::Query;
    if (!j.phase.compare_exchange_strong(old, Job::Download))
        throw State::Cancelled;
    require(selected->get_IsDownloaded(&flag));
    if (!flag) {
        Com<IUpdateDownloader> dl;
        require(session->CreateUpdateDownloader(dl.out()));
        require(dl->put_Updates(single.p));
        Com<IDownloadResult> response;
        require(dl->Download(response.out()));
        completed(response.p);
        Com<IUpdateDownloadResult> item;
        require(response->GetUpdateResult(0, item.out()));
        completed(item.p);
    }
    verify();
    ready();
    old = Job::Download;
    if (!j.phase.compare_exchange_strong(old, Job::Commit))
        throw State::Cancelled;
    Com<IInstallationResult> applied;
    require(installer->Install(applied.out()));
    completed(applied.p);
    Com<IUpdateInstallationResult> item;
    require(applied->GetUpdateResult(0, item.out()));
    completed(item.p);
    require(applied->get_RebootRequired(&flag));
    j.result = flag ? State::Restart : State::Installed;
}

class Window final : public QDialog {
    bool ar;
    Str key;
    std::shared_ptr<Job> job;
    QLabel *message;
    QPushButton *action, *back;
    QTimer timer;
    Offer consent;
    Str say(const char *en, const char *arab) const { return trFor(ar, en, arab); }
    void begin() {
        if (busy.exchange(true)) {
            message->setText(say("Another check is finishing. Try again shortly.",
                                 "انتظر انتهاء الفحص السابق وحاول مرة أخرى."));
            action->hide();
            return;
        }
        action->hide();
        job = std::make_shared<Job>();
        back->setText(say("Cancel", "إلغاء"));
        // No widget pointers or cross-thread COM pointers leave this GUI object.
        auto work = [j = job, id = key, approved = consent] {
            try {
                run(*j, id, approved);
            } catch (State state) {
                j->result = state;
            } catch (HRESULT hr) {
                j->hr = hr;
                j->result = State::Error;
            } catch (...) {
                j->hr = E_FAIL;
                j->result = State::Error;
            }
            busy.store(false);
            j->done.store(true);
        };
        QThreadPool::globalInstance()->start(QRunnable::create(work));
        timer.start(180);
        poll();
    }
    void poll() {
        if (!job->done.load()) {
            switch (job->phase.load()) {
            case Job::Commit:
                back->setEnabled(false);
                message->setText(say("Windows is installing the approved driver. Keep the device connected.",
                                     "ويندوز يثبّت التعريف الموافق عليه. اترك الجهاز متصلاً."));
                break;
            case Job::Download:
                message->setText(say("Downloading the approved driver. Cancel prevents installation. Windows may "
                                     "finish caching the file.",
                                     "جارٍ تنزيل التعريف. الإلغاء يمنع التثبيت وقد يكمل ويندوز حفظ الملف."));
                break;
            default:
                message->setText(say("Checking Windows Update for an exact hardware ID match…",
                                     "جارٍ البحث في Windows Update عن تطابق كامل لمعرّف الجهاز…"));
            }
            return;
        }
        timer.stop();
        const Job &j = *job;
        Str text;
        bool settings = true;
        switch (j.result) {
        case State::OfferFound:
            consent = j.offer;
            text = consent.name + "\n" + consent.hardware + "\n" + consent.uid + "   ·   " +
                   Str::number(consent.revision) + "\n\n" +
                   say("Download and install only this driver? It may interrupt pen input and require a restart.",
                       "تنزيل هذا التعريف وحده وتثبيته؟ قد ينقطع اتصال القلم وقد يلزم إعادة التشغيل.");
            action->setText(say("Download and install", "تنزيل وتثبيت"));
            settings = false;
            break;
        case State::NoMatch:
            text = say("No applicable driver with this hardware ID was offered. Check the manufacturer's driver "
                       "if needed.",
                       "لم يعرض ويندوز تعريفاً مطابقاً لمعرّف الجهاز. راجع تعريف الشركة عند الحاجة.");
            break;
        case State::Multiple:
            text = say("Multiple devices or updates match. No driver was installed.",
                       "يوجد أكثر من جهاز أو تعريف مطابق. لم يتم التثبيت.");
            break;
        case State::DeviceChanged:
            text = say("The exact USB device or update could not be confirmed. Reconnect and check again.",
                       "تعذّر تأكيد الجهاز أو التحديث نفسه. أعد التوصيل والفحص.");
            break;
        case State::Terms:
            text = say("This update needs review in Windows Update. No terms were accepted.",
                       "هذا التحديث يحتاج للمراجعة داخل Windows Update. لم تُقبل أي شروط تلقائياً.");
            break;
        case State::Locked:
            text = say("Windows Update is busy. Try later.", "خدمة التحديث مشغولة. حاول لاحقاً.");
            break;
        case State::RebootFirst:
            text = say("Windows requires a restart before installation.", "يلزم إعادة تشغيل ويندوز قبل التثبيت.");
            break;
        case State::Installed:
        case State::Restart:
            text = j.result == State::Restart ? say("Windows installed the driver. Restart Windows when ready.",
                                                    "ثبّت ويندوز التعريف. أعد التشغيل عندما تكون مستعداً.")
                                              : say("Windows installed the driver. Refresh devices and retest.",
                                                    "ثبّت ويندوز التعريف. حدّث الأجهزة وأعد الفحص.");
            settings = false;
            break;
        case State::Cancelled:
            settings = false;
            text = say("Cancelled", "تم الإلغاء");
            break;
        default:
            text = say("Windows could not complete the operation. Check Windows Update or contact IT.",
                       "تعذّر إكمال العملية. راجع Windows Update أو مسؤول النظام.") +
                   "\nHRESULT 0x" + Str::number(quint32(j.hr), 16).toUpper().rightJustified(8, '0');
        }
        if (settings)
            action->setText(say("Open Windows Update", "فتح Windows Update"));
        action->setVisible(settings || j.result == State::OfferFound);
        message->setText(text);
        back->setEnabled(true);
        if (j.result != State::OfferFound)
            back->setText(say("Close", "إغلاق"));
        back->setFocus();
    }

  public:
    Window(QWidget *p, Str id, bool arabic) : QDialog(p), ar(arabic), key(id) {
        setAttribute(Qt::WA_DeleteOnClose);
        setWindowTitle("Windows Update   ·   " + key);
        setWindowModality(Qt::ApplicationModal);
        setMinimumWidth(440);
        auto v = new QVBoxLayout(this);
        v->setContentsMargins(22, 22, 22, 22);
        v->setSpacing(18);
        message = new QLabel;
        message->setWordWrap(true);
        message->setTextFormat(Qt::PlainText);
        message->setTextInteractionFlags(Qt::TextSelectableByMouse);
        v->addWidget(message);
        auto row = new QHBoxLayout;
        v->addLayout(row);
        back = new QPushButton;
        action = new QPushButton;
        row->addWidget(back);
        row->addWidget(action);
        for (auto b : {action, back}) {
            b->setMinimumHeight(38);
            b->setAutoDefault(false);
        }
        back->setText(say("Close", "إغلاق"));
        back->setDefault(true);
        connect(&timer, &QTimer::timeout, this, [this] { poll(); });
        connect(back, &QPushButton::clicked, this, [this] { reject(); });
        connect(action, &QPushButton::clicked, this, [this] {
            if (!job || !job->done.load())
                return;
            if (job->result == State::OfferFound)
                begin();
            else
                QDesktopServices::openUrl(QUrl("ms-settings:windowsupdate"));
        });
        begin();
    }
    ~Window() override {
        if (job && !job->done.load())
            job->cancel();
    }
    void reject() override {
        if (job && !job->done.load() && !job->cancel())
            return;
        timer.stop();
        QDialog::reject();
    }
};
#endif
} // namespace
void check(QWidget *parent, QString vidpid) {
    const bool arabic = parent && parent->layoutDirection() == Qt::RightToLeft;
#ifdef Q_OS_WIN
    const QString id = vidpid.trimmed().toUpper();
    if (!QRegularExpression("^[0-9A-F]{4}:[0-9A-F]{4}$").match(id).hasMatch() || id == "0000:0000") {
        QMessageBox::information(
            parent, "Windows Update",
            trFor(arabic, "Select a connected USB tablet first.", "اختر أولاً جهاز رسم متصلاً عبر USB."));
        return;
    }
    auto box = new Window(parent, id, arabic);
    box->show();
#else
    Q_UNUSED(vidpid);
    QMessageBox::information(
        parent, "Windows Update",
        trFor(arabic, "Windows Update is available only on Windows.", "هذه الوظيفة متاحة فقط على ويندوز."));
#endif
}
} // namespace driver
