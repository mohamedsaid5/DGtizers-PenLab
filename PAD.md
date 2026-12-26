# Testing tablet controls

Choose a connected tablet and start **Keys & dials**. Keep PenLab in the foreground. Move the stylus away from the tablet, then press and release one tablet key at a time. Turn each wheel a few steps in each direction. Test wheel push switches separately. Select an independent remote as its own device.

A matching hardware report can light up a marked location on the drawing. A shortcut, consumer control, scroll step or unmatched packet shows that a signal reached PenLab. Several different switches may have the same shortcut. One combination can generate multiple transitions. For that reason these fallback observations cannot establish which physical key moved or complete a mapped check. Verify the positions and directions against the hardware before accepting a test.

**Position checks** use two prompted rounds and require unique repeatable signals. The hardware check also covers reverse dial motion. A local result is tied to the catalog layout and input source. The application checks model, firmware or device instance, driver and report metadata before using it again. No check data is sent to other stations. To repeat a check, choose **Recheck positions**.

**Shortcut previews** keep S1 and S2 as internal, session-only identifiers. A distinct shortcut can drive a temporary overlay after two consistent rounds. A duplicate shortcut that coincides with a matching hardware press and release can be counted once. Neither a shortcut nor a cached layout can complete the functional check on its own.

If nothing appears, confirm that the active unit has built-in controls and that a separate remote is paired and selected. Try the vendor's test panel. Check whether an assigned shortcut works outside PenLab. Some drivers convert signals to software events or own the HID stream. A missing or unplaced event alone cannot diagnose a faulty switch.

## Foreground input

- Windows Raw Input registration is by usage class. PenLab requests keyboard and mouse classes for this test only when it finds a qualifying endpoint under the selected device. No background listener, keyboard hook, text translation, typing simulation or exclusive capture is used. PenLab pauses local shortcuts, context actions and wheel selection while the selected device is being checked in Keys & dials or Pen switches. Use the mouse or click Shortcuts paused to enable them until the step changes. Escape exits full screen. System shortcuts, vendor actions, ordinary left clicks and commands outside PenLab may still run.
- A device must have a present USB or Bluetooth parent in a supported family and present a pen, a recognized remote identity or a verified BOSTO control collection. Device names, the manually selected photo and default system keyboard cannot authorize an endpoint. The foreground window, source handle, source type, active physical parent and current interface path are checked before requesting keyboard or mouse payloads.
- Held-state tokens suppress repeats. A bounded set of at most 64 temporary fingerprints compares combinations and consumer controls while the test is active. Neither the fingerprint nor the assignment is exported. Events expose a local label. No typed text, virtual-key values or scan codes are included in events or reports. Mouse clicks and motion are ignored. Wheel reports retain direction only. The selected HID collection can also report consumer usages, keypad activity or relative pan.
- The test observes input passively. It sends no commands to activate proprietary firmware modes. An ordinary keyboard, mouse, unidentified virtual driver or another connected tablet must produce no tablet observations. Include these negative controls in a Windows acceptance test. Repeat after switching the selected tablet, leaving the page, unplugging and restoring focus.

## Report evidence and limitations

### Composite interfaces and shortcut-only drivers

A Windows HID collection can contain several report IDs with different payload sizes. Its declared maximum can belong to a different report. While testing the selected tablet, the app can now recognize a shorter control report when the descriptor identifies exactly one vendor byte array for that ID. It verifies the VID/PID, applicable firmware, report marker, payload size, valid mask bits and layout. For a maximum-length packet, the HID parser must independently extract the same bytes and padding must be zero. A conflicting field, mismatched report, unsupported model or invalid trailer cannot establish a control location.

When preparsed data is missing, complete, recognized Wacom CTL and VEIKK VK640, VK1060 and VK430 key packets can also be parsed. VK430 requires the firmware discriminator. The selection, model and layout checks still apply. These paths reuse the physical control packet. **A driver that sends only a software shortcut has not exposed a physical switch index.** Repeating the shortcut cannot prove a button's location. No shortcut learning, activation commands or remapping occurs.

### BOSTO

Several models report the same 0ED1:7821 identifier. A product string such as `T0640 V14 00 1225` identifies the T640 family only. The trailing numbers are not a model suffix or a serial. Check the label before choosing a variant. T640K has eight keys and T640KD adds a dial. Neither the USB identifier nor the number of observed shortcuts identifies that layout.

The selected device's vendor page FF00, usage 01 can expose an eight-byte input report with ID 04. A matching packet reports logical button transitions and two possible scroll signals. The published 16HD trace shows that different physical buttons can emit identical values and the scroll direction can vary by side. The application therefore leaves positions and physical wheel direction unconfirmed. Devices with a different format still need a verified trace. The T640 family has not been verified on hardware.

For a tablet without an exposed pen, a keyboard or mouse sibling is considered only if the same present USB parent has the exact 0ED1:7821 identifier and the matching vendor report descriptor. Windows must expose the control collection in the current scan. A standalone keyboard or an unconfigured USB device never qualifies through this route.

If only a USB device is visible, check Windows device status. Use the manufacturer's driver for the exact model and test the buttons in its panel. Reconnect, refresh, and repeat in PenLab. If the manufacturer's panel works but Windows exposes no corresponding tablet input here, record the test as inconclusive and note the driver version.

### XP-Pen Star G960S Plus

The 28BD:0918 profile expects a 12-byte report with four tablet keys. When the preparsed descriptor is unavailable, PenLab retries identification on a complete 02 F0 control packet from the same device. It rejects a conflicting descriptor length, truncated packets and unexpected mask bits. The same guarded retry is available to previously recognized XP-Pen and Huion control layouts. Replaying an identical held mask adds no extra press.

### Huion and Wacom

The supplementary table in `sensor_packets.h` links 15 Huion firmware signatures, 12 Wacom Intuos CTL signatures and one XP-Pen signature to existing layouts. Each requires an unambiguous input profile of the matching length. The Huion entries require the recovered firmware tag and model index. CTL reports use the existing offset-aware Wacom decoder. The simulated checks verify every key transition against the recovered model and point count. They cannot verify the physical order of the keys on a particular revision. Confirm the highlighted positions against the selected unit before accepting results.

### Other panels

Huion Kamvas 13 and 16 Gen 3 wheel reports can encode an explicit wheel index or separate signed channels. Both channels are handled independently. Matching requires the corresponding product ID and firmware discriminator. The long report uses the Linux HID patch convention of direction byte 1 for clockwise and 2 for counterclockwise. A community capture for the 13 reports the opposite labels, so confirm the direction on each revision. The short report uses signed steps. Press and release a single switch before pressing another because these tablets can report ambiguous simultaneous holds.

See [manufacturer and driver evidence](OEM.md) for the additional explicit layouts in build 9. The earlier fallback still reports unrecognized control positions as uncertain.

The portable test in [tests/pad.cpp](tests/pad.cpp) exercises real routing code with stub Windows calls and synthetic packets. It does not physically exercise a Windows tablet.

## References

- Microsoft documents the [collection maximum](https://learn.microsoft.com/en-us/windows-hardware/drivers/ddi/hidpi/ns-hidpi-_hidp_caps), [value capability fields](https://learn.microsoft.com/en-us/windows-hardware/drivers/ddi/hidpi/ns-hidpi-_hidp_value_caps) and [extraction of report-specific value arrays](https://learn.microsoft.com/en-us/windows-hardware/drivers/ddi/hidpi/nf-hidpi-hidp_getusagevaluearray).

- BOSTO [T640K specifications](https://bostotech.com/products/bosto-t640k-pen-tablet), [T640KD specifications](https://bostotech.com/products/bosto-t640-pen-tablet) and [official driver downloads](https://bostotech.com/pages/download).
- [BOSTO panel behavior](https://github.com/DIGImend/digimend-kernel-drivers/issues/518), [report descriptor](https://github.com/bonezinger/digimend-kernel-drivers/blob/master/hid_bosto16.txt) and [control trace](https://github.com/bonezinger/digimend-kernel-drivers/blob/master/hid_bosto_screenbuttons.txt) from a community hardware capture.
- [Raw Input overview](https://learn.microsoft.com/en-us/windows/win32/inputdev/about-raw-input), [registration](https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-registerrawinputdevices), [keyboard transitions](https://learn.microsoft.com/en-us/windows/win32/api/winuser/ns-winuser-rawkeyboard), [wheel flags](https://learn.microsoft.com/en-us/windows/win32/api/winuser/ns-winuser-rawmouse), [HID usages](https://learn.microsoft.com/en-us/windows-hardware/drivers/ddi/hidpi/nf-hidpi-hidp_getusages) and [USB HID usage tables](https://usb.org/sites/default/files/hut1_2.pdf).
- Linux HID report descriptions for [GS1333](https://lkml.rescloud.iu.edu/hypermail/linux/kernel/2511.2/10547.html) and [GS1563](https://lists.openwall.net/linux-kernel/2025/11/18/1685).
- OpenTabletDriver community reports for [Kamvas 13 long packets](https://github.com/OpenTabletDriver/OpenTabletDriver/issues/4265), [alternate short packets](https://github.com/OpenTabletDriver/OpenTabletDriver/pull/4788), [Kamvas 16](https://github.com/OpenTabletDriver/OpenTabletDriver/issues/4837) and [Artist 12](https://github.com/OpenTabletDriver/OpenTabletDriver/pull/4407).
