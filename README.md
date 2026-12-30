# PenLab

**Drawing tablet diagnostics** · Windows 10 and 11 x64 · C++17 and Qt 5 · [Developed by Glitch](https://github.com/mohamedsaid5)

[**دليل الاستخدام بالعربي**](README-AR.md) · [1.6.1 Beta release](https://github.com/mohamedsaid5/DGtizers-PenLab/releases/tag/v1.6.1) · [Build from source](packaging/BUILD.md)

Check a pen, drawing tablet or pen display. **Simple** walks you through the essentials. **Advanced** adds live measurements, diagnostic exercises, the device catalog and report history. Switch modes from the sidebar.

![Simple mode with a connected drawing tablet and a guided first test](docs/screens/simple.png)

*Screenshots show the Qt application with simulated devices and sample inputs.*

## Download one edition

| Windows x64 | When to use it |
| --- | --- |
| [**Setup** · 1.6.1 Beta](https://github.com/mohamedsaid5/DGtizers-PenLab/releases/download/v1.6.1/PenLab-Setup-1.6.1-Beta.exe) | Install or update PenLab for your Windows account. Existing Beta preferences and reports stay in place. |
| [**Portable** · 1.6.1 Beta](https://github.com/mohamedsaid5/DGtizers-PenLab/releases/download/v1.6.1/PenLab-1.6.1-Beta.exe) | Run without installation. Settings and history are still saved locally. |

Close PenLab before updating or switching editions. Both downloads are unsigned Beta builds. See the [release checks and test scope](tests/QA-1.6.1.md). Neither package installs drivers or removes services from earlier editions. If Windows Security reports an active threat, leave the affected item blocked and have the workstation checked before using it.

## Device and pen photos

In Simple mode, open **Photos**. In Advanced mode, select a **Catalog** entry and open **Device & pen photos**. You can also click a tablet image in **Device status** or use **Pen photos** during the pen switch test.

1. Search for a model, such as `G960S+`. Use the menu above the photo to select `PH2` and read the identification notes.
2. For a loose pen, choose **Pens**, search for its code and look for **Next photo**. Try `Pro Pen Slim` to see grip and button differences.
3. Use the mouse wheel or the zoom buttons, drag to pan, then select **Fit** to reset.

The offline gallery includes photos of all 105 pens and 366 of 370 device entries. The diagnostic catalog retains 238 entries, 192 with updated photos. Gallery entries do not add USB detection or testing support. Check the exact revision before choosing a replacement pen.

![PH2 pen photo for Star G960S Plus](docs/screens/gallery-pen-en.png)

## First test

1. Connect the tablet with a USB data cable. Select **Simple → Test** and check the device name. If it is missing, use **Advanced → Device status**.
2. Press **Start test** and follow the movement shown. Choose **Next** or select a check directly. The available checks depend on the device and can include **Pressure**, **Pen buttons**, **Drawing**, **Surface** and **Tablet keys**.
3. Open **Summary** to see which responses were recorded. Use **Check** to repeat a step, then **Save report**. Reopen reports in **Advanced → History**.

To put your workshop name on the app and reports, go to **Settings → Appearance → Company name** and select **Apply**. Clear the field and apply again to remove the name. The field starts blank.

## Check buttons when the map is wrong

### Tablet keys and dials

Open **Tablet keys** in Simple mode or **Keys & dials** in Advanced mode. Start the test and use the manual check if a key lights up in the wrong place or the driver reports only a shortcut.

1. Count the physical keys. If the list shows eight and your tablet has ten, change the key count to **10**. The list now includes keys 9 and 10. The count applies to this session and supports up to 64 keys and 16 dials.
2. Press and release the selected key. Choose **Works** or **Fault** based on what you observed. PenLab advances to the next unchecked control automatically. Test each dial in both directions if present.
3. Use the undo arrow to reverse a decision, or select an earlier item to correct it. Leave uncertain items unmarked. After testing, try a stroke in **Drawing**.

![Manual checks for tablet keys, including keys beyond the original map](docs/screens/manual.png)

### Pen buttons and eraser

Open **Pen buttons** in Simple mode or **Pen switches** in Advanced mode. If the supplied pen profile differs from your pen, choose the matching number of side buttons and rear eraser in the layout picker. Check the nib first, then lift it slightly while keeping the pen in range. Press and release each side button separately. Flip the pen to test the rear eraser if fitted.

If button 2 activates erase mode or appears as the nib, select the second side button in the manual check. Choose **Works** or **Fault** for that button, then follow the next prompt. Check the physical eraser separately. An erase command alone cannot identify which part of the pen fired.

![Manual checks for the pen tip, side buttons and eraser](docs/screens/pen.png)

The report keeps manual observations separate from device readings. A manual choice does not change the device map. A missing reading alone does not prove a hardware fault.

## Choose a USB check

### The connection drops when the cable moves

Open **USB check → Cable moves · Quick check** in Simple mode, choose the tablet and press **Start 30 s check**. Draw small continuous circles inside PenLab with light pressure. The timer changes the instructions automatically.

| Time | What to do while drawing |
| --- | --- |
| 0–8 s | Keep both ends still. |
| 8–16 s | Gently move the cable near the tablet. |
| 16–24 s | Gently move the cable near the computer. |
| 24–30 s | Hold both ends still again. |

Avoid pushing or twisting the plugs. The result distinguishes USB disconnects from pauses in pen data. If the device stays connected and pen data pauses, repeat with continuous pen contact.

![Quick check showing which end of the cable to move and the remaining time](docs/screens/quick.png)

If the connection drops, change one thing per comparison. Each optional comparison starts a fresh 30-second run on the same tablet.

| What changed | What to check next |
| --- | --- |
| **Compare cable** is stable with a known-good data cable in the same port | Retest the original cable. |
| **Compare port** is stable with the replacement cable in a different port | Check the original computer port or hub. |
| The same setup works on a second computer | Check the first computer's USB power, ports and drivers. |
| The issue follows the tablet to a second computer with a good cable | Have the tablet socket and electronics inspected. |

Use **Save report** for text or JSON. Windows device notifications supplement 250 ms presence checks when available. Short interruptions may be missed. PenLab cannot measure electrical continuity or confirm a broken socket on its own.

### The pen or picture freezes after a while

In Simple mode, choose **USB check → Stops later · Long watch**. Select the tablet and start the five-minute watch. For a longer test or a display problem, use **Change time or add a screen** before starting.

1. Use the tablet normally.
2. Select **I noticed a problem** when the fault occurs. Select **Working again** when the response returns.
3. Compare your timestamps with USB and display drops in the result. PenLab checks device presence once per second. It cannot see the contents of the display.

![Long watch with the one-click symptom marker](docs/screens/watch.png)

Advanced mode also lets you choose a symptom and select **Mark now**. Check logs are stored locally in `Connection-checks`. A running check follows its original tablet through a brief disconnect. When deliberately swapping devices, choose **Stop and switch to the new tablet** if offered. If Windows reuses the same identifier, save the report and start a new test manually.

## Advanced tests

In **Advanced** mode, open **Test → Advanced tests** or launch an exercise from **Diagnostics**. Each exercise opens directly with its own name, instructions and progress. The list offers twelve exercises. Choose one supported by your device or use **Next check** when a target is complete. **All exercises** returns to the overview. **Basics** and **All** return to the regular tests.

For **Edge response**, touch the four physical edges. The counter is independent of the coverage grid. If tablet coordinates are unavailable, check the input source and display mapping.

![Edge response with its own selector, target and live readings](docs/screens/edge.png)

**Coverage** tracks drawing-window cells and physical tablet samples separately. You can complete the window grid while some physical edges remain gray. Check the tablet driver's display mapping and try F11 to expand the canvas. In full-screen coverage, press 1, 2 or 3 for 48, 192 or 768 cells.

## Project resources

[Detailed reference](docs/REFERENCE.md) · [Device discovery](SENSOR.md) · [Source ZIP](https://github.com/mohamedsaid5/DGtizers-PenLab/archive/refs/tags/v1.6.1.zip) · [Resource provenance](tools/RECOVERY.md)

Prepare Qt and the Debian 13 toolchain using the [Windows packaging guide](packaging/BUILD.md), then run these commands from the source root.

```bash
sha256sum --quiet -c SOURCE.sha256
bash test.sh
bash build.sh
python3 packaging/verify.py dist build/PenLab.exe
```

Catalog photos, product names and trademarks belong to their respective owners. See [third-party notices](notices/) and [libwacom attribution](assets/libwacom.txt).
