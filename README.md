# DGtizers PenLab

Windows x64 workstation app for testing graphics tablets, pen displays and remotes. PenLab 1 Beta build 5 uses C++17 and Qt 5. It continues the reconstruction of the v18 interface, based on the verified build 4 source archive. The original v18 C++ project was unavailable.

[دليل الاستخدام بالعربي](README-AR.md) · [Windows build](packaging/BUILD.md) · [Device discovery](SENSOR.md) · [Resource provenance](tools/RECOVERY.md)

## Running a test

Use either **PenLab-Setup-1-Beta-5.exe** to install for the current Windows user or **PenLab-1-Beta-5.exe** to run the portable build. Close earlier Beta sessions first. They share the same user reports. Keep Windows protection enabled. These builds are unsigned.

1. Connect the tablet with a data cable. Open **Test**, choose the physical unit and select **Start test**.
2. Follow the on-screen instructions. Use **Basics** for six common checks or **All** for all sixteen. F11 switches the canvas to full screen and Esc returns.
3. Confirm serial numbers against the label. Multiple identical tablets are numbered within the current list. The hardware instance identifies the session.
4. Check **Device status** for excluded input endpoints, USB devices, reported pressure limits and driver information. **Windows Update** requires operator action. This project has no unattended driver service.
5. Save the report and open **History**. Reports, edits to the catalog and user preferences are local to the Windows account.

## Changes in build 5

- The picker requires an active Windows device path linked to present hardware. USB-backed input also requires a matching entry in the current USB inventory. Generic USB hardware does not increase the drawing-device count. Unplugged tests can still be saved.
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
python3 tools/review.py /tmp/penlab-ui /tmp/penlab-photos dist/PenLab-1-Beta-5-UI.zip
```

The tests run native Qt widgets with synthetic USB identities, pen input and saved reports in isolated test directories. They cover four language/theme combinations, all test modes and open selectors. The optional byte comparison with the old executable needs an original binary. No original executable, private reports, workstation preferences or demo input is shipped in the Windows application.

## Windows acceptance checks

- With tablet drivers installed and no tablet connected, refresh the list. Expect zero external drawing devices, except any genuine built-in digitizer. Inspect excluded endpoints under Device status.
- Plug and unplug a tablet while testing. Verify unsaved data can be saved after removal. Reconnect and check the choice of active unit.
- Try two identical devices and one other brand. Compare input sources, physical controls, pressure, serials and report attribution. Check a USB-only tablet without its vendor driver.
- Toggle the sidebar, theme and language during a stroke and after a test. Verify device identity and the drawing are preserved. Review photos on a high-DPI monitor.
- A receiver or a Bluetooth driver may continue to report an active connection while its pen sleeps. Windows-only actions and real hardware require validation on a workstation.

## Attribution

Catalog photos, product names and trademarks belong to their respective owners. This repository makes no separate license grant for third-party material. The recovered libwacom data notice is in assets/libwacom.txt. Runtime and packaging notices are under notices/.
