# PenLab reference

[Quick start](../README.md) · [المرجع بالعربي](REFERENCE-AR.md)

## Modes and workshop identity

A new profile starts in **Simple**. Select a device in **Test**, press **Start test** and follow the current movement. The available checks cover pressure, pen buttons, drawing, surface coverage and tablet keys. **Summary** lets you repeat an individual check or save the report.

Choose **Advanced** in the sidebar to open device status, history, the catalog and diagnostics. Earlier Beta profiles default to Advanced on upgrade. The mode choice is saved locally.

Use **Settings → Appearance → Company name** and select **Apply**. Leave the field empty for the PenLab name alone. Printing a report uses the current workshop name. Previously saved records keep their original details.

## Manual checks for missing or ambiguous signals

- **Tablet keys** in Simple mode corresponds to **Keys & dials** in Advanced. Set the physical count for this session, up to 64 keys and 16 dials. If the diagram shows only eight keys on a ten-key device, set the count to ten. Keys 9 and 10 can now be checked in the list. Each dial has separate clockwise and counterclockwise checks.
- **Pen buttons** in Simple mode corresponds to **Pen switches** in Advanced. Start with the supplied pen profile. For a different pen, choose its physical layout, including zero to three side buttons and a rear eraser if fitted. Tap the nib and lift it. Hover and press each side button alone, then test the rear eraser separately. If the second button sends an erase command, judge the expected button action and leave the rear eraser unmarked until tested.
- Choose **Works** or **Fault** to move to the next unchecked control. Undo a decision with the curved arrow or select any control to correct it. Leave uncertain items unmarked. The report identifies manual observations separately. A manual decision cannot assign a signal to a location on the hardware map.

## Buttons and drivers

1. Select a connected device. Open **Keys & dials**, start the test and release each key before pressing another. Turn each dial both ways. A complete set of press and release events from a recognized device can pass the functional check independently of the position check. Other issues can still cause the full report to show REVIEW or FAIL.
2. On supported diagrams, choose **Check positions**. Follow the blue ring in two different orders. No manual assignment is needed. Consistent hardware results are saved in the local panel-checks.ini file for eligible automatic matches. PenLab checks the hardware, model, driver and input format again when reusing a layout. A stored layout never fills in a new test's results.
3. If the device sends only keyboard shortcuts, **Check shortcuts** provides a temporary preview for distinct shortcut signals. This does not prove the physical key identity. Leaving the check or changing focus clears the preview. Two controls sending the same shortcut cannot be separated reliably.
4. Open the driver link from the selected device, **Device status**, or **Catalog**. For the 238 built-in entries, 113 links lead to a product or family page, 115 to the manufacturer's download index, and 10 to a support page. Copy the model code when a search is needed. Check the printed revision before installation. After installing the driver yourself, select **Recheck driver** and repeat the test. The provider shown by Windows may be a generic driver even when manufacturer software is installed.

The application opens these pages on request. It does not download or launch vendor installers, use a company file share, or invoke PowerShell.

See the [release checks](../tests/QA-1.6.1.md) and the [replay results for each model](../tests/catalog-1.3.0.csv).

See [device evidence and acceptance tests](../OEM.md) for Wacom, XP-Pen, Huion, UGEE, VEIKK and DigiDraw changes. On Turing Smart S/M, tap each marked spot in the top strip and lift. The count measures locations only. Check shortcut execution separately.

## Measurements and advanced exercises

Choose **Test → Advanced tests** or start an exercise from **Diagnostics**. Each exercise opens directly with its own name, target, guidance and counter. **Edge response** counts the four physical edges independently of ordinary coverage. Use **Next check** when the current target is complete or **All exercises** to review the twelve exercises. Availability depends on the device.

- Start with **Automatic** and draw a small circle inside the window. When Windows sends a pen location, the stroke and the local tip ring use that same sample in canvas coordinates, with display scaling applied once. Native pressure is read separately. Moving outside the canvas ends the stroke.
- Coverage and Pen dropouts draw in the same coordinate system as free drawing. Physical tablet coverage, when available, is tracked independently. If the pen has no screen position, PenLab can project the axes onto a matching display rectangle. Without that rectangle, use full screen. Parallax always needs an actual screen sample.
- The guidance panel has a stable drawing area. Only the displayed readings refresh on the UI timer. The input path keeps the original samples.
- In **Keys & dials**, a matching HID report takes priority over an accompanying shortcut. Press keys in any order. On the G960S Plus, try 4, 2, 1, 3 from the bottom key first. Check for K4, K2, K1 and K3 on the photo. If only a shortcut arrives, the physical key is unconfirmed. Do not fail a switch for that reason.
- Use the arrows in **How to test** to preview movements. The center control returns to live guidance. Previewing never records a measurement.
- Check each control by itself. A matching hardware report can light a position. The interface keeps temporary shortcut identifiers internal. Shortcuts can be shared by several keys.
- In **Display test**, enable guided review and select click-through mode. Read the prompt and reveal the pattern. Click or press Space again to record what you saw, or skip. The page summarizes your observations. The timed slideshow does not certify a panel.
- Script updates are off. Device status can still use the native Windows Update interface on request, with separate installation approval. Old scheduled tasks and services installed by earlier software are not managed by this build.

## Shortcut protection

Keep PenLab in the foreground. Select the connected unit and start **Keys & dials**. Press and release each key separately, then turn each dial both ways. For pen buttons, open **Pen switches** and hover near the surface. Use the mouse to move between tests while shortcut protection is active. The protection applies to PenLab. Windows shortcuts, vendor-assigned actions and other programs can still respond. Save any unrelated work before testing a custom macro. A shortcut alone cannot identify a physical key.

## USB and interrupted strokes

- **Quick check** takes 30 seconds. Keep drawing small circles. Hold both cable ends still, then follow the prompts to move the tablet end gently, then the computer end, then hold both still. A USB loss and a pause between pen readings are separate observations. If needed, repeat with a known-good cable on the original port, then with the same replacement cable on another port.
- **Long watch** starts with five minutes in Simple mode. Select **Change time or add a screen** for a different duration or display. Use the tablet normally. Select **I noticed a problem** when the fault appears and **Working again** when it clears.
- In Advanced mode, choose the symptom and use **Mark now**. The available durations are 5, 15 or 30 minutes, or 1, 2, 4 or 8 hours. The watch checks the chosen USB device or display, or both, every second. Compare the timeline in `Connection-checks` with your observations. A frozen picture can remain visible to Windows as an active display.
- A running USB check keeps following the same device through a temporary drop. For a deliberate change, use **Stop and switch to the new tablet** if offered. Save the report and start a new check if Windows reuses the same identifier.
- **All → Pen dropouts** follows six rows of twelve cells in each direction, first with pen A, then optionally with a known-good compatible pen B. Lift between rows. Missed cells, interruptions in contact and intervals above 120 ms within a stroke are observations for review. A normal lift within a row or a pause can also trigger a flag. A manual early row end keeps the far edge marked. Screen coordinates depend on driver mapping. Repeat the full area Coverage exercise for regions between the lines.
- Disconnected units leave the picker. Unsaved sessions are saved as interrupted reports. A pending write stays in memory for retry. Reconnecting starts a fresh session. If other units remain when the active one disappears, explicitly select one.
- Device status distinguishes a Windows setup problem from a lack of samples. The BOSTO and Wacom buttons open official support sites. Confirm the label and OS before installing. Windows Update still needs operator approval. The app does not run PowerShell or remove earlier versions' services.

Automated tests use simulated input. Verify pen switches, wheel direction, control positions and USB events against physical units on Windows before deployment.

## Hardware and interface

- The picker requires an active Windows device path linked to present hardware. USB-backed input also requires a matching entry in the current USB inventory. Generic USB hardware does not increase the drawing-device count.
- Folding the sidebar preserves the current canvas. Theme and language changes scope styling to the replacement view and defer construction of unused pages.
- Native Qt pickers, selection marks, directional arrows, switches and number controls work in both reading directions. Cached device art preserves map coordinates. Original photos are unchanged.

## Reproducible checks

Follow the [dependency instructions](../packaging/BUILD.md). Run these commands from the project root.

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
python3 tools/review.py /tmp/penlab-ui /tmp/penlab-photos dist/PenLab-1.6.1-Beta-UI.zip
```

The tests run native Qt widgets with synthetic USB identities, pen input and saved reports in isolated test directories. They cover four language/theme combinations, all test modes and open selectors. The optional byte comparison with the old executable needs an original binary. No original executable, private reports, workstation preferences or demo input is shipped in the Windows application.

## Windows acceptance checks

- With tablet drivers installed and no tablet connected, refresh the list. Expect zero external drawing devices, except any genuine built-in digitizer. Inspect excluded endpoints under Device status.
- Plug and unplug a tablet while testing. Verify that an interrupted report appears in History after removal. Reconnect and check the choice of active unit.
- Test a ten-key tablet with an eight-key map. Confirm that increasing the count makes both extra keys accessible. Check automatic progression after both verdicts, undo and report attribution. Repeat with a two-button pen whose second button is assigned to erase.
- Assign a harmless shortcut to a tablet key. During the button check, confirm it cannot navigate or reset the test. Confirm that normal navigation returns after leaving the check.
- Try two identical devices and one other brand. Compare input sources, physical controls, pressure, serials and report attribution. Check a USB-only tablet without its vendor driver.
- Toggle the sidebar, theme and language during a stroke and after a test. Verify device identity and the drawing are preserved. Review photos on a high-DPI monitor.
- A receiver or a Bluetooth driver may continue to report an active connection while its pen sleeps. Windows-only actions and real hardware require validation on a workstation.

## Attribution

Catalog photos, product names and trademarks belong to their respective owners. This repository makes no separate license grant for third-party material. The recovered libwacom data notice is in assets/libwacom.txt. Runtime and packaging notices are under notices/.

## Reproduce the control audit

Run `MATRIX_PATH="$PWD/controls.csv" bash test.sh` and then `python3 tools/coverage_report.py controls.csv controls.html`. The report separates complete and partial synthetic replays, missing data, bundles and controls that do not apply. Model variants have separate rows. Each replay uses generated report bytes and the bundled image layout. It cannot validate a button order against physical hardware, prove that the vendor driver exposes that report, or replace Windows acceptance testing.
