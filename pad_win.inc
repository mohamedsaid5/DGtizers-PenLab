// Included inside sensor::win after Report. Keyboard/mouse collections use
// RAWKEYBOARD/RAWMOUSE, so collectHid and HidP_GetUsages alone miss them.
struct PadMonitor {
    struct Source {
        Text owner, path;
        DWORD type;
        pad::Chord chord;
    };
    bool active = false;
    pad::Signals labels;
    map<HANDLE,Source> sources;
    void clear() {
        labels.signatures.clear();
        for (auto &s : sources)
            s.second.chord = {};
    }

    void scan(Devices &items, Snapshot &snapshot, const set<Text> &bostoCollections = {}) {
        sources.clear();
        labels.signatures.clear();
        UINT count = 0;
        const UINT width = sizeof(RAWINPUTDEVICELIST);
        if (GetRawInputDeviceList(nullptr, &count, width) || !count || count > 4096)
            return;
        vector<RAWINPUTDEVICELIST> list(count);
        UINT n = GetRawInputDeviceList(list.data(), &count, width);
        if (n > list.size())
            return;
        for (UINT i = 0; i < n; ++i) {
            const auto &entry = list[i];
            if (!entry.hDevice || (entry.dwType != RIM_TYPEKEYBOARD && entry.dwType != RIM_TYPEMOUSE))
                continue;
            const auto path = pathOf(entry.hDevice);
            const auto identity = snapshot.locate(path, items);
            auto it = items.find(identity.key);
            if (identity.state != presence::State::ready || it == items.end() ||
                !pad::eligible(it->second, bostoCollections.count(identity.key) != 0))
                continue;
            sources.emplace(entry.hDevice, Source{identity.key, path, entry.dwType, {}});
            if (entry.dwType == RIM_TYPEKEYBOARD)
                it->second.controls = true;
        }
    }

    void subscribe(const Text &current, set<std::pair<USHORT, USHORT>> &wanted) const {
        if (!active || current.empty())
            return;
        for (const auto &pair : sources) {
            const auto &src = pair.second;
            if (src.owner == current)
                wanted.emplace(1, src.type == RIM_TYPEKEYBOARD ? 6 : 2);
        }
    }

    void raw(List &out, const MSG &msg, const Text &current, HWND hwnd, const RAWINPUTHEADER &header) {
        // Registration is by usage, never per unit. Check the source from
        // RID_HEADER before requesting a payload, even for foreground input.
        if (!active || !hwnd || hwnd != msg.hwnd || GetForegroundWindow() != hwnd ||
            GET_RAWINPUT_CODE_WPARAM(msg.wParam) != RIM_INPUT || current.empty() || !header.hDevice)
            return;
        auto it = sources.find(header.hDevice);
        if (it == sources.end())
            return;
        auto &src = it->second;
        const bool shortcut = src.type == RIM_TYPEKEYBOARD;
        const UINT minimum = sizeof(RAWINPUTHEADER) + (shortcut ? sizeof(RAWKEYBOARD) : sizeof(RAWMOUSE));
        if (src.owner != current || src.type != header.dwType || header.dwSize < minimum ||
            header.dwSize > sizeof(RAWINPUT) || src.path != pathOf(header.hDevice))
            return;
        RAWINPUT data{};
        UINT length = sizeof(data);
        if (GetRawInputData(reinterpret_cast<HRAWINPUT>(msg.lParam), RID_INPUT, &data, &length,
                            sizeof(RAWINPUTHEADER)) != header.dwSize ||
            data.header.hDevice != header.hDevice || data.header.dwType != header.dwType ||
            data.header.dwSize != header.dwSize)
            return;
        auto start = out.size();
        if (shortcut) {
            const auto &key = data.data.keyboard;
            if ((!key.MakeCode && !key.VKey) || key.MakeCode == 0xff || key.VKey >= 255 || key.Reserved)
                return;
            // Only a transient, endpoint-local identity is needed for repeats.
            unsigned token = key.MakeCode ? unsigned(key.MakeCode) | (unsigned(key.Flags & 6) << 16)
                                          : 0x80000000u | key.VKey;
            src.chord.change(out, token, !(key.Flags & RI_KEY_BREAK), labels, uintptr_t(header.hDevice));
        } else {
            const auto &mouse = data.data.mouse;
            // Mouse movement and ordinary clicks can be synthesized by the
            // pen itself. Restrict this fallback to actual scroll messages.
            auto flags = mouse.usButtonFlags & (RI_MOUSE_WHEEL | RI_MOUSE_HWHEEL);
            if (flags == RI_MOUSE_WHEEL || flags == RI_MOUSE_HWHEEL)
                pad::wheel(out, static_cast<SHORT>(mouse.usButtonData), flags == RI_MOUSE_HWHEEL);
        }
        for (size_t i = start; i < out.size(); ++i)
            out[i].time = msg.time;
    }
};

inline void padGeneric(pad::Signals &labels, uintptr_t endpoint, List &out, Report &r, Endpoint &ep) {
    // Distinct state per endpoint, report ID and usage page. These negative
    // slots cannot collide with the native report IDs in the 0..255 range.
    if (!r.pp || !r.length)
        return;
    for (USHORT page : {7, 12}) {
        bool valid = false;
        auto usages = r.usages(page, valid);
        if (!valid)
            continue;
        if (page == 7 && std::any_of(usages.begin(), usages.end(), [](USAGE u){return u >= 1 && u <= 3;}))
            continue; // keyboard rollover and error usages
        if (usages.size() > 32) continue;
        std::set<USAGE> pressed(usages.begin(),usages.end());
        pressed.erase(0);
        const int channel = int(page)*256 + static_cast<Byte>(r.data[0]);
        auto &state = ep.states[-channel];
        unsigned label = pressed.empty() ? 0 : labels.label(endpoint,unsigned(channel),pressed);
        pad::usageState(state, out, label, !pressed.empty(), page == 7 ? L"Tablet shortcut" : L"Consumer control");
    }
    auto pan = r.field(12, 0x238);
    if (pan.present && !pan.absolute && pan.v >= -4096 && pan.v <= 4096)
        pad::wheel(out, pan.v, true);
}
