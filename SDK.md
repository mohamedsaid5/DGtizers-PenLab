# XPPen adapter history

**Current release · 1.4.0 Beta** uses the existing pen stream, HID reports and shortcut previews. Opening Keys & dials no longer launches the vendor worker. The app does not load or ship libSign.dll. Controls available exclusively through that interface can remain unidentified. Test the pen before, during and after testing the panel.

The notes below document the retired integration for developers reading earlier reports or running the decoder tests.

## Historical integration through 1.3.0

[Official XPPen SDK](https://www.xp-pen.com/developer) V1.1.1.25 for Windows x64. The Windows package includes the unmodified runtime only. The source ZIP contains the adapter, tests and build instructions. Windows runtime SHA-256 is 748bbf518ab2929f479386316d145b617cc15f6198f78ddedabf287681e6f9e6. Input archive SHA-256 is 9f723a26acfb577f0718b862c80350f5791e07f4b6eb9ec88c8b5b4bfd7dfa76. Obtain any necessary permissions before distributing binaries or product artwork externally.

## What the operator sees

Select the detected tablet, use Automatic, start testing and select Keys & dials. Keep the window in the foreground. SDK ready indicates an open session. XPPen SDK indicates accepted switch transitions. HID indicates that the direct report path supplied the physical identity. Press, release and compare the highlighted location on the picture with the real switch. No manual binding is offered. If only a keyboard shortcut arrives, check the official driver and retry. Do not fail the hardware based on missing identity alone.

## Technical limits

* The bundled VC header and example pass DATAPACKET by value with 32-bit axes. The older PDF has conflicting declarations. The adapter checks ABI sizes and offsets. The guide section on physical keys describes a bit mask. Type 2, bit 0 is key 1. Only one in-range bit at a time is accepted. The virtual shortcut cannot choose a position. Type 4 has no wheel index. Direct HID continues to supply dial identity. Pen coordinates, pen buttons, pressure and tilt stay on the existing input paths.
* Only the foreground test for a non-manual, unambiguous XPPen product with matching USB identifier, panel and key count can request the SDK. No remote or speculative layout. The adapter currently admits 61 catalog rows including variants. Eligibility is independent of whether a specific driver actually emits key data. The vendor open function has no device selector. The worker stays off when another potential device is detected or a rescan is pending. It stops on target change, focus loss, sleep/disconnection, stop or parent exit. Hardware HID remains available. The first confirmed source owns the key transitions to avoid duplicates. A lost worker clears held state without inventing a release.
* A child of the same executable verifies the pinned file, loads it by absolute path, registers callbacks, unregisters and closes on shutdown. Only control metadata is forwarded to the parent. No serial, keyboard characters, coordinates, tablet configuration calls or driver installations are needed. A startup timeout or a missing, unexpected or busy runtime leaves the direct path available. There is no PowerShell update path.
* [UGEE](https://www.ugee.com/developer) distributes the same archive at SDK download 24. Its Windows support list specifies M708. That does not verify Q6 protocol or physical ordering. [Wacom](https://developer-docs.wacom.com/docs/icbt/windows/wintab/wintab-basics/) offers WinTab through the driver. This remains the optional pen path. [Huion](https://www.huion.com/b2b/supports) offers SDK customization. No private OEM SDK was used. The other changes use publicly documented device information and matching input evidence.

## Acceptance

tests/sdk_keys.cpp checks synthetic masks, conflict handling, fallback, disconnection, and the framed child protocol with a fake provider. tests/catalog_matrix.cpp exercises the HID routes independently. Run bash test.sh and see packaging/BUILD.md for the Windows package and export verification. These checks do not execute the real SDK on Windows. Repeat on hardware with and without the vendor driver, press 4, 2, 1, 3 on the G960S Plus, check that each highlight clears, then add another tablet and confirm no cross-device lights. Switch away while holding a key and confirm no false pass. Retry on reconnection.
