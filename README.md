# DGtizers PenLab

**Windows tablet diagnostics** · Windows 10 and 11 x64 · C++17 and Qt 5 · [Developed by Glitch](https://github.com/mohamedsaid5)

[**دليل الاستخدام بالعربي**](README-AR.md) · [1.5.0 Beta release](https://github.com/mohamedsaid5/DGtizers-PenLab/releases/tag/v1.5.0) · [Build from source](packaging/BUILD.md)

Test a drawing tablet, pen display or controller at the workbench. Follow a guided test, inspect the pressure and timing data, then save a local report for the next technician.

![PenLab recording a variable pressure stroke, with live readings and step guidance](docs/screens/drawing.png)

*The screenshots in this guide show the Qt application running with simulated devices and sample inputs.*

## Download one edition

| Windows x64 | When to use it |
| --- | --- |
| [**Setup** · 1.5.0 Beta](https://github.com/mohamedsaid5/DGtizers-PenLab/releases/download/v1.5.0/PenLab-Setup-1.5.0-Beta.exe) | Install or update PenLab for your Windows account. Existing Beta preferences and reports stay in place. |
| [**Portable** · 1.5.0 Beta](https://github.com/mohamedsaid5/DGtizers-PenLab/releases/download/v1.5.0/PenLab-1.5.0-Beta.exe) | Run without installing the app. Settings and history are still saved locally. |

Close PenLab before updating or switching editions. Both downloads are unsigned Beta builds. See [file checksums and test scope](tests/QA-1.5.0.md). Neither package installs a driver service or removes services from earlier editions. If Windows Security reports an active threat, leave the affected item blocked and have the workstation checked before using it.

## First test

1. Connect the tablet directly with a USB data cable. Open **Tablet test** and select the exact device. Check **Device status** if it is missing.
2. Choose **Basics** for a short inspection, **All** for the standard list or **Advanced** for individual diagnostic exercises. Press **Start test**. **How to test · On** shows the guide. Turning the guide off keeps the test running.
3. Follow the highlighted step. The arrows preview other movements. Use the center button to follow live readings again. Previewing a movement never advances the score.
4. In **Pen switches**, tap the nib and lift it. Hold the pen close to the tablet and press each side switch separately. Test the rear eraser only if fitted. In **Keys & dials**, press and release each hardware key and turn each dial both ways. Return to **Free drawing** and check that the pen still tracks.
5. Open **Diagnostics** to see unfinished checks and the evidence behind each finding. Use **Result**, then **Save report**. Reopen a saved test in **History**.

## Advanced tests and manual controls

Select **Advanced** in the test sidebar to switch to the twelve exercises. Select an exercise by name. You can also launch one from Diagnostics. Both paths open the same list, guide, and live counter. For **Edge response**, touch each physical edge with the pen. The four edge readings are counted separately from ordinary grid coverage. If tablet coordinates are unavailable, switch to a compatible input source before repeating the exercise.

Use **Next check** to continue after completing a target. To change exercises earlier, select another name in the sidebar. Use **All exercises** to return to the overview. **Basics** and **All** return to the regular tests.

![Edge response with a dedicated selector, active target and live readings](docs/screens/edge-150.png)

When the tablet reports a signal without a reliable location, open **Keys & dials**. In **Manual check**, select the physical key or a dial direction, test it in isolation and mark **Works** or **Fault**. The curved arrow clears that decision. The report labels these entries as manual observations. They cannot assign an unknown hardware signal, prove a position, or turn incomplete hardware detection into a pass.

![Manual control choices on a simulated tablet](docs/screens/manual-150.png)

## Check an intermittent USB connection

Select **USB check**, choose the tablet and start the 30-second check. Keep PenLab in front. Draw small continuous loops inside the window with light pressure. Move the cable gently without forcing either plug.

| Time | Action |
| --- | --- |
| 0–8 s | Hold both ends still to establish a baseline. |
| 8–16 s | Move the cable near the tablet only. |
| 16–24 s | Move the cable near the computer only. |
| 24–30 s | Hold both ends still and keep drawing. |

The four timed stages advance automatically. **Compare cable** and **Compare port** are optional new 30-second runs after an issue. Choose one only after changing the requested component on the same tablet. The illustrated guide can be hidden without pausing a measurement.

![Live timed cable check with a simulated USB interruption](docs/screens/quick-150.png)

Use **Save report** for a readable text file or JSON. The graph separates USB disconnects from gaps between pen samples. Windows device notifications supplement 250 ms presence checks when available. A brief interruption can still be missed. Pausing the pen can create a timing gap. PenLab does not measure electrical continuity or verify the movement you made.

| What changed | What to check next |
| --- | --- |
| Stable with a known-good cable on the same port | Retest the original cable. |
| Stable only after moving the good cable to another port | Check the original computer port or hub. |
| The same setup works on a second computer | Check the first computer's USB power, ports and driver setup. |
| The issue follows the tablet to another computer with a good cable | Have the tablet socket and electronics inspected. The test cannot confirm a broken socket by itself. |
| The device stays present but pen data pauses | Repeat while drawing continuously. Check the pen input source and run **Pen dropouts**. |

## Long watch and device changes

Choose **Long watch** if the fault occurs after extended use. Select the USB device, the display or both and set a duration. Use the illustrated steps to rehearse a symptom without saving a test event. Start the watch, use the device normally, and press **Mark now** if the picture freezes, turns black or the pen stops. Mark the recovery separately. Compare these timestamps with the Windows presence checks. The program checks presence once per second and does not inspect screen content.

Once a check is finished, a new tablet can start from a fresh setup. Prior reports are saved in **Connection-checks**. A running check keeps following its original target even when USB drops. If you deliberately switch tablets mid-test, use **Stop and switch to the new tablet**. If Windows reuses the same device identifier, save the report and start a new test manually. Short interruptions should stay in the same record. Select the correct tablet explicitly when several devices are present.

![Long watch guide](docs/screens/watch-150.png)

## Read the measurements

- **Coverage** counts the drawing area and physical tablet separately. F11 expands the canvas. Use 1, 2 or 3 for 48, 192 or 768 cells. Cover the four edges too. Gray means no sample was observed there. Check display mapping before treating a blank region as a dead area.
- **Advanced** offers twelve exercises. Follow the target and live counter. Review the measurement, repeat it, or continue to the next supported exercise. An incomplete test is left open.
- **Keys & dials** uses passive input. Opening this page keeps the XPPen SDK closed. A driver may expose only a shortcut or erase mode. Identical signals cannot reliably identify a physical button.

![Fast strokes exercise with three targets and a live counter](docs/screens/speed.png)

## Project resources

[Detailed user reference](docs/REFERENCE.md) · [Device discovery](SENSOR.md) · [Test plan](tests/QA-1.5.0.md) · [Source ZIP](https://github.com/mohamedsaid5/DGtizers-PenLab/archive/refs/tags/v1.5.0.zip) · [Resource provenance](tools/RECOVERY.md)

The [Windows packaging guide](packaging/BUILD.md) lists the Debian 13 toolchain and dependencies. From the source root, run the following checks after preparing Qt.

```bash
sha256sum --quiet -c SOURCE.sha256
bash test.sh
bash build.sh
python3 packaging/verify.py dist build/PenLab.exe
```

Catalog photos, product names and trademarks belong to their respective owners. See [third-party notices](notices/) and [libwacom attribution](assets/libwacom.txt).
