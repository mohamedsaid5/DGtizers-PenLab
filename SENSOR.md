# Windows input engine

The Windows backend is built by compiling `sensor.cpp` with C++17 and linking `setupapi`, `hid`, `cfgmgr32` and `user32`. Keep `sensor_win.inc`, `sensor_packets.h`, `sensor_profiles.inc` and `sensor_controls.inc` next to `sensor.h`. Other platforms have a no-device backend so UI exercises and format tests can run without pretending to have real pens.

## How a reading is chosen

1. SetupAPI lists present USB devices. The hardware tree links HID interfaces to a physical USB node or a Bluetooth endpoint. Collections without a reliable common parent stay separate. This can show an extra Windows Ink entry. Serial values are candidates from the HID descriptor or a unique USB instance and must be checked against the printed label. Port-dependent identities can change after replugging.
2. The current selection limits all events by source handle. Auto takes Windows pen samples when an associated source exists. Direct takes foreground HID pen reports. Touch follows the selected pointer source. Controls can operate in both modes. The engine never registers for keyboard or mouse reports and does not capture typed shortcuts.
3. Windows pen pressure is normalized to 0–1024. When available the engine reads the raw logical value and range reported for tip pressure. In Direct mode it also handles standard HID pen fields and selected, uniquely identified vendor formats. Normalized pressure controls stroke rendering. No rescaling is presented as a raw sample. A 0–8191 range has 8192 possible integer values, which does not imply every value was observed. Some drivers compress or alter input before handing it to Windows.
   The inventory exposes `Device::pressureMax` for the standard HID descriptor, `Device::pointerPressureMax` for the Windows pointer descriptor and `Device::profilePressureMax` for the report profile. Each can independently be unknown (−1). Use `Event::value`, `minimum`, `maximum` and `raw` for live samples. The Windows Ink fallback is flagged `raw == false`.
4. Position from the digitizer is normalized independently on X and Y. It spans the reported tablet range, even for a non-matching canvas aspect ratio. The screen pointer uses physical desktop coordinates instead. Raw axes may follow the device's native orientation. No unobserved edges are filled in to make a test pass.
5. Standard HID usage changes without a known physical order are reported as unconfirmed. A protocol index is evidence of a signal, not proof its physical position is correct. Remotes supplied with tablets are often independent USB devices and should be selected separately. Keyboard-only shortcuts require a vendor interface or a verified vendor mode. The application does not switch those modes.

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
```

To regenerate both tables, run `python3 tools/sensor_profiles.py /path/to/OpenTabletDriver` with the pinned upstream source snapshot. This replaces the checked-in files after checking the counts and prior bounds. It is optional. See [packaging/BUILD.md](packaging/BUILD.md) and the assertions in the tests directory for build commands and coverage.

The tests use synthetic samples and independently verify endpoints, missing data, malformed packets, key transitions and the first and second wheel. All 461 recovered button indices are exercised through a press, a repeated report and a release on isolated state objects. This count is not the number of different physical buttons or tablets tested.

## References

- [Microsoft pointer and raw device metadata](https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-getrawpointerdevicedata), [raw input device information](https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-getrawinputdeviceinfow), [pen packet](https://learn.microsoft.com/en-us/windows/win32/api/winuser/ns-winuser-pointer_pen_info).
- [OpenTabletDriver configuration snapshot](https://github.com/OpenTabletDriver/OpenTabletDriver/tree/1cad28e3f6bc1616d4f01fbea127b105cddc0bbe/OpenTabletDriver.Configurations) for numeric report lengths, bounds, firmware discriminators and signal formats. The tables are regenerated from configuration facts only. No external initialization strings, output commands or binaries are imported.
- [Linux UC-Logic dial encoding](https://github.com/torvalds/linux/blob/master/drivers/hid/hid-uclogic-core.c), [Wacom ring protocol](https://github.com/torvalds/linux/blob/master/drivers/hid/wacom_wac.c), [BOSTO 16HD reports](https://github.com/DIGImend/digimend-kernel-drivers/issues/518).
- [Quick Keys](https://github.com/julusian/node-xencelabs-quick-keys), [TourBox legacy USB descriptors](https://github.com/raleighlittles/Tourbox_Neo_Linux_Driver/tree/main/docs/lsusb), [TourBox Neo 0.2 serial events](https://pypi.org/project/tourboxneo/0.2/).
