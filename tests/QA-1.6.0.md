# PenLab 1.6.0 Beta · verification

[English guide](../README.md) · [دليل الاستخدام](../README-AR.md) · [Windows build](../packaging/BUILD.md) · [Test run](https://github.com/mohamedsaid5/DGtizers-PenLab/actions/runs/52489435710)

## Windows x64 downloads

Both files come from the same verified build. Close PenLab before updating. The executables are unsigned.

| File | SHA-256 |
| --- | --- |
| [PenLab-Setup-1.6.0-Beta.exe](https://github.com/mohamedsaid5/DGtizers-PenLab/releases/download/v1.6.0/PenLab-Setup-1.6.0-Beta.exe) | `18c89063354b3b65be3e69edac02ca403e734a4f0ac085562fac902432a121b1` |
| [PenLab-1.6.0-Beta.exe](https://github.com/mohamedsaid5/DGtizers-PenLab/releases/download/v1.6.0/PenLab-1.6.0-Beta.exe) | `c4f4981679d44bdb2b072924b8fa6de3f1566f69085f2dc73678b617adaebdd4` |

## Automated coverage

- [Manual checks](release160.cpp) start with an eight-key catalog entry in both languages. Mark eight items, add two more, reach keys 9 and 10, undo and revise results, check both directions of a dial, and switch between devices. The underlying catalog and input readings stay unchanged.
- [Pen input](pen_input.cpp) replays secondary barrel switches, conflicting pointer reports, erase-only input, different release orders, rear-eraser pressure and WinTab with separate button reports. An operator-confirmed second button stays distinct from a hardware reading.
- [Simple mode](experience.cpp) covers switching modes, per-device results and settings. [Company name](branding.cpp) exercises optional identity in the window and reports, clearing the field and compatibility with the previous data directory.
- [Advanced tests](advanced_atomic.cpp) check the selected exercise, guidance, progress and canvas as the page appears, including transitions that share the same input route.
- [USB checks](usb_simple.cpp) replay the guided cable movements, a brief dropout, a stable comparison, a five-minute watch, an operator flag and recovery. [Long watch](long_watch.cpp) covers extended simulated monitoring.
- [Package verification](../packaging/verify.py) confirms product versions, extracted file equivalence, the embedded application, Qt dependencies, required fonts and absence of script payloads. The [test suite](../test.sh) also checks sensor profiles, input routing, reports, connection changes and UI regressions.

## Checks to repeat on a Windows workstation

| Action | Expected behavior |
| --- | --- |
| Start Portable and then test Setup separately under a regular account. | The app opens and existing settings and reports remain available. |
| Use a tablet with more keys than its catalog picture. | Adjust the count with + or −. The next unchecked item is selected after Works or Fault. Corrections are possible without repeating the whole list. |
| Hover the pen, press each side switch separately and then use the rear eraser, if present. | An explicit second switch can register independently. If the driver only requests erasing, verify the physical part manually. The report identifies the source of each manual result. |
| Switch from Keys & dials to Drawing. | Pen input resumes on the selected device. Check that the same stroke is visible without reconnecting. |
| Change the service name, reopen PenLab, and preview both reports. | The selected name appears. Removing it restores the neutral PenLab identity. |

Simulated checks cannot establish behavior on every tablet, Windows installer behavior, driver compatibility or a particular endpoint protection verdict. A recorded manual fault is an operator observation. Missing measurements alone do not establish a hardware failure.
