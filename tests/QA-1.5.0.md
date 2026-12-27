# PenLab 1.5.0 Beta · verification

[User guide](../README.md) · [دليل الاستخدام](../README-AR.md) · [Build instructions](../packaging/BUILD.md)

## Files

Download the two Windows x64 files from [the GitHub release](https://github.com/mohamedsaid5/DGtizers-PenLab/releases/tag/v1.5.0). Choose one edition to run. Both are unsigned.

| File | SHA-256 |
| --- | --- |
| PenLab-Setup-1.5.0-Beta.exe | `45b3bbf819c96a6b0371135139f656aa0bc7911b1185ceb6a3a74e2e46228381` |
| PenLab-1.5.0-Beta.exe | `9e18b4e4384a47781a12a033642bf87a8c02d96f9aacc641b6da709c5565ca58` |

A matching hash confirms the downloaded bytes match this build. It does not certify the publisher or rule out malware.

## Automated checks

[Build and test run](https://github.com/mohamedsaid5/DGtizers-PenLab/actions/runs/52109104462). The release source contains the tested program files, refreshed guides, interface screenshots and these verification notes.

- Verify source inventory, compile Windows x64 with Qt and MinGW, package Setup and Portable, and compare extracted application payloads and dependency lists.
- Check that the packages omit libSign.dll and script payloads. Inspect application entry points for PowerShell command markers.
- Exercise the Qt interface offscreen using synthetic devices and a temporary settings directory. Test English and Arabic, guide state changes during a run, contextual buttons, advanced exercises, coverage maps and catalog scrolling.
- Inject a 9 ms disconnect and reconnect between presence samples. Check reported timestamps and per-phase counts. Independently replay a 95 ms pen pause, a lift, missing coordinates, simultaneous barrel and secondary switch signals, and eraser pressure.
- Exercise the four timed USB phases, a 55 ms disconnect, an optional comparison, a handoff between two same-model device IDs and a temporary disconnect with the original device returning. Verify the old case is archived before using the new one.
- Rehearse a symptom in Long watch without creating an event. Start logging, record a real-time operator mark, switch target and verify the journal. Check for horizontal overflow at 820 × 568 with the Arabic interface.
- Open Edge response from both Test and Diagnostics, check the selector, full-screen label and next exercise, and confirm all four edges without completing any ordinary coverage cells.
- Replay a shortcut without a known physical location. Verify manual pass, fault, undo, retention after navigation, reset and export. Confirm an operator check does not certify a physical key mapping.
- See [release150.cpp](release150.cpp), [release140.cpp](release140.cpp), [long_watch.cpp](long_watch.cpp), [usb_check.cpp](usb_check.cpp) and [test.sh](../test.sh) for inputs and expectations.

## Physical acceptance still required

| Station check | Expected observation |
| --- | --- |
| Start each edition separately on a clean Windows 10 or 11 x64 station | Catalog opens, history survives a Beta update, no extra driver or service prompt. |
| With a two-button pen, tap the nib, then hover and press each switch in isolation. Flip the pen if it has a rear eraser. | Distinct hardware signals are identified independently. A shortcut alone leaves its physical source unconfirmed. |
| Draw, enter Keys & dials, move the pen while checking hardware keys, return to Free drawing three times | The pen continues tracking without reconnecting. Check whether the driver exposes real key events or shortcuts only. |
| Complete the window grid, then repeat in full screen with the tablet mapped to one display | Both cell counts and the four edges reflect the observed coordinates. Missing physical coordinates remain unmeasured. |
| Follow all four USB prompts, compare a good cable, another port and another PC if needed | Compare real disconnects against the report. A deliberate lift should not create a continuous-contact gap. |
| After a completed test, unplug the tablet and select a second one | A new case is ready. Check the earlier record in Connection-checks. If Windows reuses the same identifier, start a new check manually. |
| Select a dial direction and mark it by hand, undo, then record a fault | The report identifies the operator decision and the affected direction. No automatic hardware position is assigned. |
| Open Advanced, try Edge response in F11 and select another test | The active exercise name, four-edge count and selection match the target. Ordinary grid progress stays unchanged. |
| Scroll rapidly through the catalog in each language and open Device status with the sidebar expanded | Visible thumbnails load without blocking pen input. Device images stay inside their cards. |

Real hardware, vendor driver behavior, Windows installation, endpoint protection verdicts and actual USB notification latency require workstation testing. No physical device passed or failed on the basis of the simulated sessions.
