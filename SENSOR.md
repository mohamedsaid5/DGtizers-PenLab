# Windows input engine

The Windows backend is built by compiling `sensor.cpp` with C++17 and linking `setupapi`, `hid`, `cfgmgr32` and `user32`. Keep `sensor_win.inc`, `presence.h`, `sensor_packets.h`, `sensor_profiles.inc` and `sensor_controls.inc` next to `sensor.h`. Other platforms have a no-device backend so UI exercises and format tests can run without pretending to have real pens.

## How a reading is chosen

1. Each scan obtains a fresh list of present USB devices. An enabled Windows input interface must lead through the live hardware tree to a matching device instance. Windows Ink and Raw Input share the same resolution and rejection rules. Serial values are candidates from the HID descriptor or a unique USB instance and must be checked against the printed label. Port-dependent identities can change after replugging.
2. The current selection limits all events by source handle. Auto takes Windows pen samples when an associated source exists. Direct takes foreground HID pen reports. Touch follows the selected pointer source. Controls can operate in both modes. The engine never registers for keyboard or mouse reports and does not capture typed shortcuts.
3. Windows pen pressure is normalized to 0–1024. When available the engine reads the raw logical value and range reported for tip pressure. In Direct mode it also handles standard HID pen fields and selected, uniquely identified vendor formats. Normalized pressure controls stroke rendering. No rescaling is presented as a raw sample. A 0–8191 range has 8192 possible integer values, which does not imply every value was observed. Some drivers compress or alter input before handing it to Windows.
   The inventory exposes `Device::pressureMax` for the standard HID descriptor, `Device::pointerPressureMax` for the Windows pointer descriptor and `Device::profilePressureMax` for the report profile. Each can independently be unknown (−1). Use `Event::value`, `minimum`, `maximum` and `raw` for live samples. The Windows Ink fallback is flagged `raw == false`.
4. Position from the digitizer is normalized independently on X and Y. It spans the reported tablet range, even for a non-matching canvas aspect ratio. The screen pointer uses physical desktop coordinates instead. Raw axes may follow the device's native orientation. No unobserved edges are filled in to make a test pass.
5. Standard HID usage changes without a known physical order are reported as unconfirmed. A protocol index is evidence of a signal, not proof its physical position is correct. Remotes supplied with tablets are often independent USB devices and should be selected separately. Keyboard-only shortcuts require a vendor interface or a verified vendor mode. The application does not switch those modes.

## Physical presence and diagnostics

- USB inventory requires a present USB device instance, a USB root hub and a started PCI or ACPI host. A physically attached USB device awaiting its driver can still be inspected or identified by its hardware ID. Driver descriptions are metadata only.
- Input endpoints must resolve to an enabled interface and a running PnP chain. An unplug, removal, driver error or software-only parent prevents the endpoint from registering as an input. A USB pen, express keys, touch and Ink interfaces are grouped by the actual USB parent in that scan. When present, the USB-style hardware IDs of child interfaces must agree with that parent. Two identical models on different ports stay separate.
- Bluetooth uses a live Bluetooth device or classic HID profile instance. An active onboard pen can resolve through ACPI, I²C or SPI. The USB radio is never used to merge Bluetooth devices. Windows can keep a paired device or a wireless receiver enumerated after the remote itself sleeps. A receiver or an interface without a disconnect flag does not prove the pen is powered on. Verify a live sample in the test.
- A pointer-only handle with no hardware ancestry, an inaccessible interface or an unrecognized transport stays out of the inventory and picker. This can hide real hardware on unsupported stacks. Check that Windows exposes a live interface, connect directly and rescan. No input is routed by guessing the model, reading a driver name or assuming only one tablet is connected.
- `Engine::scan(&diagnostics)` returns the hardware inventory and resets three counters for rejected input handles. `software` counts recognized virtual or software-only nodes, `offline` counts inactive, missing or removing endpoints, and `unbound` counts unresolved or conflicting identities. Counts are per input handle per scan. No device is created from these counters.

### Hardware check on Windows

1. Install the tablet driver without a tablet attached. Rescan and verify that the installed driver alone creates no entry in the picker. An integrated pen may still be present.
2. Connect a tablet directly and through a dock. Verify that each connection resolves to one device, that pressing the pen and hardware controls updates that device only, and that another identical model gets a separate entry.
3. Unplug the selected tablet. Verify that drawing stops and the connected count falls after the rescan. An unsaved session may remain marked disconnected. Reconnect and repeat.
4. Test a paired Bluetooth tablet while active, asleep and disconnected. Record whether the vendor stack reports disconnection. Test a real USB-only device awaiting a driver and verify that it exposes no invented pressure samples.

## Hardware limits

- USB VID and PID are insufficient to establish a firmware revision for shared devices. The 217 report signatures include multiple versions for the same hardware. Recovered data includes 69 Huion entries, 25 XP/UGEE entries, and 56 control layouts. The generator checks all 94 earlier pen bounds.
- VEIKK models can be recognized by a known HID report signature or USB identifier. The VK430 family also uses revision metadata. BOSTO detection checks product names and marks 0ED1:7821 as a possible 16HD. Standard HID and Windows Ink remain necessary for BOSTO models that expose no verified vendor format. There is no assumption that this USB identifier covers every BOSTO device.
- ACK05, Quick Keys, ExpressKey Remote and K20 rely on a matching passive report. The K20 requires T21H metadata. The ExpressKey receiver locks to the first transmitting remote until a new scan or selection. DigiDraw K30 has no verified physical switch and wheel assignment here. Device discovery and a layout do not verify the signal order.
- TourBox Neo legacy Direct mode additionally requires a TourBox-labelled 0483:5710 interface with exactly one 10C4:EA60 sibling on the same USB hub. Selecting Direct configures that port to 115200 baud, 8N1, and reads incoming bytes. It sends no commands. Use this mode only on a known legacy controller. Other revisions, multiple matching bridges, and a port already held by another application can prevent the test.
- Hardware access, driver coexistence, latency, packet behavior on a live USB stack and physical button order must be validated on Windows. The Linux tests cover the decoder and its state transitions. They do not exercise Windows APIs.

## Reproducibility

The generated tables are included. No network is needed during the build. Run the following commands from the root of the source archive. The checker uses `assets/profiles.json` inside that directory. It compares all 94 prior pen bounds and 56 prior control layouts with the checked-in tables.

```sh
python3 tools/sensor_profiles.py --check
g++ -std=c++17 -O2 -Wall -Wextra sensor.cpp tests/sensor.cpp -o /tmp/testSensor
/tmp/testSensor
g++ -std=c++17 -O2 -Wall -Wextra sensor.cpp tests/presence.cpp -o /tmp/testPresence
/tmp/testPresence
```

To regenerate both tables, run `python3 tools/sensor_profiles.py /path/to/OpenTabletDriver` with the pinned upstream source snapshot. This replaces the checked-in files after checking the counts and prior bounds. It is optional. See [packaging/BUILD.md](packaging/BUILD.md) and the assertions in the tests directory for build commands and coverage.

The presence tests simulate PnP state, USB parent identity, composite devices, stale handles, virtual inputs, Bluetooth and onboard pens. The packet tests use synthetic samples and independently verify endpoints, missing data, malformed packets, key transitions and the first and second wheel. All 461 recovered button indices are exercised through a press, a repeated report and a release on isolated state objects. This count is not the number of different physical buttons or tablets tested.

## References

- [Windows interface property lookup](https://learn.microsoft.com/en-us/windows/win32/api/cfgmgr32/nf-cfgmgr32-cm_get_device_interface_propertyw), [interface enabled state](https://learn.microsoft.com/en-us/windows-hardware/drivers/install/devpkey-deviceinterface-enabled), [PnP status](https://learn.microsoft.com/en-us/windows/win32/api/cfgmgr32/nf-cfgmgr32-cm_get_devnode_status), [Bluetooth hardware IDs](https://learn.microsoft.com/en-us/windows-hardware/drivers/bluetooth/installing-a-bluetooth-device).
- [Microsoft pointer and raw device metadata](https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-getrawpointerdevicedata), [raw input device information](https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-getrawinputdeviceinfow), [pen packet](https://learn.microsoft.com/en-us/windows/win32/api/winuser/ns-winuser-pointer_pen_info).
- [OpenTabletDriver configuration snapshot](https://github.com/OpenTabletDriver/OpenTabletDriver/tree/1cad28e3f6bc1616d4f01fbea127b105cddc0bbe/OpenTabletDriver.Configurations) for numeric report lengths, bounds, firmware discriminators and signal formats. The tables are regenerated from configuration facts only. No external initialization strings, output commands or binaries are imported.
- [Linux UC-Logic dial encoding](https://github.com/torvalds/linux/blob/master/drivers/hid/hid-uclogic-core.c), [Wacom ring protocol](https://github.com/torvalds/linux/blob/master/drivers/hid/wacom_wac.c), [BOSTO 16HD reports](https://github.com/DIGImend/digimend-kernel-drivers/issues/518).
- [Quick Keys](https://github.com/julusian/node-xencelabs-quick-keys), [TourBox legacy USB descriptors](https://github.com/raleighlittles/Tourbox_Neo_Linux_Driver/tree/main/docs/lsusb), [TourBox Neo 0.2 serial events](https://pypi.org/project/tourboxneo/0.2/).
