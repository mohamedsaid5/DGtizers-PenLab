# PenLab 1.4.0 Beta · verification

[User guide](../README.md) · [دليل الاستخدام](../README-AR.md) · [Build instructions](../packaging/BUILD.md)

## Files

Download the two Windows x64 files from [the GitHub release](https://github.com/mohamedsaid5/DGtizers-PenLab/releases/tag/v1.4.0). Choose one edition to run. Both are unsigned.

| File | SHA-256 |
| --- | --- |
| PenLab-Setup-1.4.0-Beta.exe | `9ea1f953d71e69d9e1b682351e674983fc519123d259957d759e9f0012c2d70a` |
| PenLab-1.4.0-Beta.exe | `44e22486643c9a39bbb1aed49ad02fab09c2a514f0e547d944fde7fef8d8e42f` |

A matching hash confirms the downloaded bytes match this build. It does not certify the publisher or rule out malware.

## Automated checks

[Build and test run](https://github.com/mohamedsaid5/DGtizers-PenLab/actions/runs/52096527201). The release source adds the documentation images and these verification notes to the tested program files.

- Verify source inventory, compile Windows x64 with Qt and MinGW, package Setup and Portable, and compare extracted application payloads and dependency lists.
- Check that the packages omit libSign.dll and script payloads. Inspect application entry points for PowerShell command markers.
- Exercise the Qt interface offscreen using synthetic devices and a temporary settings directory. Test English and Arabic, guide state changes during a run, contextual buttons, advanced exercises, coverage maps and catalog scrolling.
- Inject a 9 ms disconnect and reconnect between presence samples. Check reported timestamps and per-phase counts. Independently replay a 95 ms pen pause, a lift, missing coordinates, simultaneous barrel and secondary switch signals, and eraser pressure.
- Run the existing sensor, panel, history, screen, pressure, continuity, input mapping, report and localization tests. See [release140.cpp](release140.cpp), [evidence.cpp](evidence.cpp) and [test.sh](../test.sh).

## Physical acceptance still required

| Station check | Expected observation |
| --- | --- |
| Start each edition separately on a clean Windows 10 or 11 x64 station | Catalog opens, history survives a Beta update, no extra driver or service prompt. |
| With a two-button pen, tap the nib, then hover and press each switch in isolation. Flip the pen if it has a rear eraser. | Distinct hardware signals are identified independently. A shortcut alone leaves its physical source unconfirmed. |
| Draw, enter Keys & dials, move the pen while checking hardware keys, return to Free drawing three times | The pen continues tracking without reconnecting. Check whether the driver exposes real key events or shortcuts only. |
| Complete the window grid, then repeat in full screen with the tablet mapped to one display | Both cell counts and the four edges reflect the observed coordinates. Missing physical coordinates remain unmeasured. |
| Follow all four USB prompts, compare a good cable, another port and another PC if needed | Compare real disconnects against the report. A deliberate lift should not create a continuous-contact gap. |
| Scroll rapidly through the catalog in each language and open Device status with the sidebar expanded | Visible thumbnails load without blocking pen input. Device images stay inside their cards. |

Real hardware, vendor driver behavior, Windows installation, endpoint protection verdicts and actual USB notification latency require workstation testing. No physical device passed or failed on the basis of the simulated sessions.

## Visual check

Arabic device status at 1600 × 900 with two simulated devices and the navigation panel expanded.

![Arabic device status cards including the Deco Fun XS](../docs/screens/status.png)
