# DGtizers PenLab

Windows x64 workstation app for testing graphics tablets, pen displays and remotes. PenLab 1.3.0 Beta uses C++17 and Qt 5. It continues the reconstruction of the v18 interface, based on the verified build 4 source archive. The original v18 C++ project was unavailable.

[دليل الاستخدام بالعربي](README-AR.md) · [Windows build](packaging/BUILD.md) · [Device discovery](SENSOR.md) · [Resource provenance](tools/RECOVERY.md)

## Buttons and drivers in 1.3.0

1. Select a connected device. Open **Keys & dials**, start the test and release each key before pressing another. Turn each dial both ways. A complete set of press and release events from a recognized device can pass the functional check independently of the position check. Other issues can still cause the full report to show REVIEW or FAIL.
2. On supported diagrams, choose **Check positions**. Follow the blue ring in two different orders. No manual assignment is needed. Consistent hardware results are saved in the local panel-checks.ini file for eligible automatic matches. PenLab checks the hardware, model, driver and input format again when reusing a layout. A stored layout never fills in a new test's results.
3. If the device sends only keyboard shortcuts, **Check shortcuts** provides a temporary preview for distinct shortcut signals. This does not prove the physical key identity. Leaving the check or changing focus clears the preview. Two controls sending the same shortcut cannot be separated reliably.
4. Open the driver link from the selected device, **Device status**, or **Catalog**. For the 238 built-in entries, 113 links lead to a product or family page, 115 to the manufacturer's download index, and 10 to a support page. Copy the model code when a search is needed. Check the printed revision before installation. After installing the driver yourself, select **Recheck driver** and repeat the test. The provider shown by Windows may be a generic driver even when manufacturer software is installed.

The application opens these pages on request. It does not download or launch vendor installers, use a company file share, or invoke PowerShell.

See the [release checks](tests/QA-1.3.0.md) and the [replay results for each model](tests/catalog-1.3.0.csv).

## Diagnostics

This release keeps the diagnostics workspace, local history and preferences of 1.2.0 Beta. Close the first edition before launching the other one. Setup updates the installed edition in place.

Select one connected device and start testing. Diagnostics groups conditional findings, independent surface and window maps, pen comparison, advanced exercises, compatibility, service notes and events. The eight presets include three shortcuts to dedicated screen, USB and long-watch workflows. New technical reports retain the observations and the input scale. Customer reports omit internal notes and photos. A QR carries a numeric local record identifier. A follow-up preserves the original record and starts fresh measurements.

Read the [preview test notes](DESIGN.md) before validating a workstation. A model profile or simulated packet test cannot verify a connected tablet's physical key order. A normalized pressure range cannot prove the pen's advertised sensitivity.

## PenLab 1.3.0 Beta (1.3.0.0)

Use one of the two Windows 10 or 11 x64 downloads. For a regular workstation, close PenLab and run **PenLab-Setup-1.3.0-Beta.exe** under the same Windows account. It updates the previous Beta installation in place and preserves settings and reports. **PenLab-1.3.0-Beta.exe** is the portable alternative. Both include Qt and the catalog. The source ZIP is for developers.

Keep Windows protection enabled. These builds are unsigned. If Defender has flagged an earlier update, leave the item quarantined or removed and review it with IT before using the station. See [the driver guide](IT/Drivers-EN.txt).

## Design in 1.3.0 Beta

The [PenLab desktop design](DESIGN.md) introduces new typography, foreground and background colors, sidebar organization, button states, product compositing and live-test hierarchy. The app ships its fonts and works offline.

## Hardware support retained from build 10

[Official XPPen controls integration](SDK.md) now supplements HID in Automatic mode for a single eligible device. A driver shortcut alone never assigns an on-screen position. The new [Huion and GAOMON](HUION_EXTRA.md), [Wacom](WACOM_PANEL.md) and [UGEE and VEIKK](MV_PANEL.md) routes take 9 of the previous 17 unexercised layouts to full simulated coverage and 5 to partial. Three still lack individual switch evidence. This is a simulation result. For Windows packaging, set PENLAB_XPPEN_DLL per [the build guide](packaging/BUILD.md).

## Using 1.3.0 Beta

See [device evidence and acceptance tests](OEM.md) for the new Wacom, XP-Pen, Huion, UGEE, VEIKK and DigiDraw changes. On Turing Smart S/M, tap each marked spot in the top strip and lift. The count measures locations only. Check shortcut execution separately.

- Start with **Automatic** and draw a small circle inside the window. When Windows sends a pen location, the stroke and the local tip ring use that same sample in canvas coordinates, with display scaling applied once. Native pressure is read separately. Moving outside the canvas ends the stroke.
- Coverage and Pen dropouts draw in the same coordinate system as free drawing. Physical tablet coverage, when available, is tracked independently. If the pen has no screen position, PenLab can project the axes onto a matching display rectangle. Without that rectangle, use full screen. Parallax always needs an actual screen sample.
- The guidance panel has a stable drawing area. Only the displayed readings refresh on the UI timer. The input path keeps the original samples.
- In **Keys & dials**, a matching HID report takes priority over an accompanying shortcut. Press keys in any order. On the G960S Plus, try 4, 2, 1, 3 from the bottom key first. Check for K4, K2, K1 and K3 on the photo. If only a shortcut arrives, the physical key is unconfirmed. Do not fail a switch for that reason.
- Use the arrows in **How to test** to preview movements. The center control returns to live guidance. Previewing never records a measurement.
- **Pen switches** starts with the supplied pen profile when known. Select a different physical combination only when the attached pen differs, or its layout is unknown. The choice applies to this session. A button mapped to erase does not prove the presence of a rear eraser.
- Check each control by itself. A matching hardware report can light a position. The interface keeps temporary shortcut identifiers internal. Shortcuts can be shared by several keys.
- Follow the three steps in **USB check**. Long watch offers a practice mode for recording symptoms without changing the real log.
- In **Display**, enable guided review and select click-through mode. Read the prompt and reveal the pattern. Click or press Space again to record what you saw, or skip. The page summarizes your observations. The timed slideshow does not certify a panel.
- Script updates are off. Device status can still use the native Windows Update interface on request, with separate installation approval. Old scheduled tasks and services installed by earlier software are not managed by this build.

## Testing tablet buttons

Keep PenLab in the foreground. Select the connected unit and start **Keys & dials**. Press and release each key separately, then turn each dial both ways. For pen buttons, open **Pen switches** and hover near the surface. Use the mouse to move between tests while shortcut protection is active. The protection applies to PenLab. Windows shortcuts, vendor-assigned actions and other programs can still respond. Save any unrelated work before testing a custom macro. A shortcut alone cannot identify a physical key.

## Diagnostic changes

- **How to test** shows illustrated instructions and independent progress for the 17 exercises. Follow the gestures with your own pen. A skipped basic check, fragmented freehand strokes or unresolved switch evidence require review.
- Test the nib and each side switch separately while hovering. A driver erase command alone cannot confirm the tail. Select a separate remote as its own device. See [pen input](SENSOR.md) and [tablet controls](PAD.md) for supported reports, limitations and retest steps.
- Coverage tracks real hits in all three grids. Use F11, select 1, 2 or 3 for 48, 192 or 768 cells, trace every row and all four edges, then press Esc. Press N for another pass. Check the reported coordinate source before drawing conclusions about the physical surface.
- **USB check** observes device presence every 250 ms for 30 seconds. A missing tablet can be checked without selecting a detected unit. Compare with a known data cable, another port, then another computer. Change only one variable between trials. Save the observations separately, especially if device identity is uncertain. Short interruptions can be missed. Confirm any socket or circuit fault with a technician.

- **USB check → Long watch** monitors the selected USB instance and/or Windows display path once per second for 5, 15 or 30 minutes, or 1, 2, 4 or 8 hours. Mark a visual freeze, black screen, stalled pen, an intentional reconnection or restored response at the time it occurs. The timeline is saved separately under Connection-checks in the app's data folder. A display can remain active in Windows while the actual picture freezes.
- **All → Pen dropouts** follows six rows of twelve cells in each direction, first with pen A, then optionally with a known-good compatible pen B. Lift between rows. Missed cells, interruptions in contact and intervals above 120 ms within a stroke are observations for review. A normal lift within a row or a pause can also trigger a flag. A manual early row end keeps the far edge marked. Screen coordinates depend on driver mapping. Repeat the full area Coverage exercise for regions between the lines.
- Disconnected units leave the picker. Unsaved sessions are saved as interrupted reports. A pending write stays in memory for retry. Reconnecting starts a fresh session. If other units remain when the active one disappears, explicitly select one.
- Device status distinguishes a Windows setup problem from a lack of samples. The BOSTO and Wacom buttons open official support sites. Confirm the label and OS before installing. Windows Update still needs operator approval. The app does not run PowerShell or remove earlier versions' services.

Automated tests use simulated input. Verify pen switches, wheel direction, control positions and USB events against physical units on Windows before deployment.

## Running a test

1. Connect the tablet with a data cable. Open **Test**, choose the physical unit and select **Start test**.
2. Follow the on-screen instructions. Use **Basics** for six common checks or **All** for all seventeen. F11 switches the canvas to full screen and Esc returns.
3. Confirm serial numbers against the label. Multiple identical tablets are numbered within the current list. The hardware instance identifies the session.
4. Check **Device status** for excluded input endpoints, USB devices, reported pressure limits and driver information. **Windows Update** requires operator action. This project has no unattended driver service.
5. Save the report and open **History**. Reports, edits to the catalog and user preferences are local to the Windows account.

## Hardware and interface

- The picker requires an active Windows device path linked to present hardware. USB-backed input also requires a matching entry in the current USB inventory. Generic USB hardware does not increase the drawing-device count.
- Folding the sidebar preserves the current canvas. Theme and language changes scope styling to the replacement view and defer construction of unused pages.
- Native Qt pickers, selection marks, directional arrows, switches and number controls work in both reading directions. Cached device art preserves map coordinates. Original photos are unchanged.

## Reproducible checks

Follow the dependency instructions in packaging/BUILD.md. Run these commands from the project root.

```bash
sha256sum --quiet -c SOURCE.sha256
bash test.sh
UI_SHOTS=/tmp/penlab-ui bash tests/visual_audit.sh
bash build.sh
python3 packaging/verify.py dist build/PenLab.exe
```

To reproduce the review album, set PHOTO_SHOTS to a separate directory when running test.sh. Then use the following commands.

```bash
PHOTO_SHOTS=/tmp/penlab-photos bash test.sh
python3 tools/review.py /tmp/penlab-ui /tmp/penlab-photos dist/PenLab-1.3.0-Beta-UI.zip
```

The tests run native Qt widgets with synthetic USB identities, pen input and saved reports in isolated test directories. They cover four language/theme combinations, all test modes and open selectors. The optional byte comparison with the old executable needs an original binary. No original executable, private reports, workstation preferences or demo input is shipped in the Windows application.

## Windows acceptance checks

- With tablet drivers installed and no tablet connected, refresh the list. Expect zero external drawing devices, except any genuine built-in digitizer. Inspect excluded endpoints under Device status.
- Plug and unplug a tablet while testing. Verify that an interrupted report appears in History after removal. Reconnect and check the choice of active unit.
- Assign a harmless shortcut to a tablet key. During the button check, confirm it cannot navigate or reset the test. Confirm that normal navigation returns after leaving the check.
- Try two identical devices and one other brand. Compare input sources, physical controls, pressure, serials and report attribution. Check a USB-only tablet without its vendor driver.
- Toggle the sidebar, theme and language during a stroke and after a test. Verify device identity and the drawing are preserved. Review photos on a high-DPI monitor.
- A receiver or a Bluetooth driver may continue to report an active connection while its pen sleeps. Windows-only actions and real hardware require validation on a workstation.

## Attribution

Catalog photos, product names and trademarks belong to their respective owners. This repository makes no separate license grant for third-party material. The recovered libwacom data notice is in assets/libwacom.txt. Runtime and packaging notices are under notices/.

## Reproduce the control audit

Run `MATRIX_PATH="$PWD/controls.csv" bash test.sh` and then `python3 tools/coverage_report.py controls.csv controls.html`. The report separates complete and partial synthetic replays, missing data, bundles and controls that do not apply. Model variants have separate rows. Each replay uses generated report bytes and the bundled image layout. It cannot validate a button order against physical hardware, prove that the vendor driver exposes that report, or replace Windows acceptance testing.
