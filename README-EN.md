# PenLab 2.1.0 Beta · User guide

[Overview](README.md) · **Windows 10 / 11 x64** · [Developed by Glitch](https://github.com/mohamedsaid5) · [العربية](README-AR.md)

[**Setup · Install or update**](https://github.com/mohamedsaid5/DGtizers-PenLab/releases/download/v2.1.0/PenLab-Setup-2.1.0-Beta.exe)　 ·　 [**Portable · Run without installing**](https://github.com/mohamedsaid5/DGtizers-PenLab/releases/download/v2.1.0/PenLab-2.1.0-Beta.exe)

[PenLab Web](https://mohamedsaid5.github.io/DGtizers-PenLab/) · [Windows releases](https://github.com/mohamedsaid5/DGtizers-PenLab/releases)

## Select the tablet and check its buttons

Connect the tablet. Home shows the selected model and matching pens. If Windows reports an unfamiliar name, choose **Change model** in Simple or Advanced, type the exact code on the back and confirm. Choose **Automatic** in the same dialog to clear the override.

- The **BOSTO T1060K** entry lists the **W11**. Check the suffix before buying a replacement. A **KD** label identifies a different revision.
- In **Keys & dials**, try the highlighted control and mark its result to advance. The numbers show the manual check order. A generic signal alone cannot prove which key generated it.
- In **Pen switches**, adjust the button count and rear eraser setting for the pen you have. If the driver sends only an erase command or a generic barrel signal, confirm the physical control you used manually.

2.1 downloads · [Arabic gallery](https://github.com/mohamedsaid5/DGtizers-PenLab/releases/download/v2.1.0/PenLab-2.1-Gallery-AR.pdf) · [English gallery](https://github.com/mohamedsaid5/DGtizers-PenLab/releases/download/v2.1.0/PenLab-2.1-Gallery-EN.pdf) · [Sources](https://github.com/mohamedsaid5/DGtizers-PenLab/releases/download/v2.1.0/Sources.txt) · [Source code](https://github.com/mohamedsaid5/DGtizers-PenLab/releases/download/v2.1.0/PenLab-2.1.0-Beta-Source.zip)

Close PenLab and choose one edition. Use Setup to update an installed copy. Both Beta executables are unsigned. Gallery screenshots use simulated devices and sample data.

![Home with a simulated tablet](docs/screens/v21-home-en.png)

[![Choose the tablet model](docs/screens/v21-model-en.png)](docs/screens/v21-model-en.png)

## Start here

- Choose **Test device** or **Choose a symptom**. Symptom routes show the relevant tests before switching to Advanced when required. Skipped checks stay incomplete. Use **Tests** to collapse the list and **Metrics** for details.
- Open **Find a pen → Identify pen** and select known features. Missing information is separated from matching features. Always check the precise device revision.
- Star any model, revisit the last 12 searches or clear the list locally. Select a device, press **Compare**, select another device and choose **Compare now**.
- Enter a ticket, complaint and action under **Diagnostics → Service** before saving. The customer report can include a reference photo and a recommendation. Review both before sharing. Technician notes and private repair photos remain on the technical report.

![Pen finder](docs/screens/finder-en.png)

## Offline catalog updates

In Advanced, use **Catalog → Manage → Update from Match folder** and select an extracted PenLab Match project or its web folder. It needs catalog.json, guide.json and images. Check the counts before importing. Data is staged in a new local directory before switching. Use **Use bundled catalog** to revert. This is a manual import. It never writes to the mobile application or changes diagnostic profile mappings.

[Data and test notes](tests/QA-2.0.md) · [Build instructions](packaging/BUILD.md)

## Unified catalog

Open **Catalog** in either mode, even with no hardware connected.

The catalog opens on Devices. Check the connected device and its compatible pens before starting a new search.

1. Search for a tablet, pen, model or USB ID. Try `G960S+`, follow **XPPen PH2** under compatible pens and select a device on the pen card. Use **Back** to restore your search.
2. Select **Pens** to narrow a search. Double-click a card or use **Enlarge**, then zoom with the wheel, pan by dragging and select **Next photo** when available.
3. Choose **Compare pens**, select the second pen and click the comparison button. Try `PH2` and `PH3`. Check the precise revision and any retailer warning before ordering.
4. Use **Change model** on Home in either mode. In the Advanced catalog, select the edition if needed and choose **Use for test** to change the active profile. Use **Manage** to add, edit, remove or restore profiles. Browsing alone leaves the current selection intact.

The local Match snapshot has 370 tablet entries, 105 pens, and 602 bidirectional pairings. All pens and 366 tablet entries have photos. The diagnostic layer has 238 profiles including 227 mapped to Match and 11 standalone entries for controllers or unresolved revisions. Reference-only records cannot be applied as test profiles.

[![Connected device and compatible pen](docs/screens/v21-catalog-en.png)](docs/screens/v21-catalog-en.png)

![PH2 pen photo for Star G960S Plus](docs/screens/gallery-pen-en.png)

## First test

1. Connect the tablet with a USB data cable. Select **Simple → Test** and check the device name. If it is missing, use **Advanced → Device status**.
2. Press **Start test** and follow the movement shown. Choose **Next** or select a check directly. The available checks depend on the device and can include **Pressure**, **Pen buttons**, **Drawing**, **Surface** and **Tablet keys**.
3. Open **Summary** to see which responses were recorded. Use **Check** to repeat a step, then **Save report**. Reopen reports in **Advanced → History**.

To put your workshop name on the app and reports, go to **Settings → Appearance → Company name** and select **Apply**. Clear the field and apply again to remove the name. The field starts blank.

## Service reports

In Advanced mode, open **Diagnostics → Service** and enter the ticket, complaint and proposed action before saving. Review the recommendation and the reference photo before sharing the customer PDF. Workshop notes and repair photos stay in the technical report.

## Check buttons when the map is wrong

### Tablet keys and dials

Open **Tablet keys** in Simple mode or **Keys & dials** in Advanced mode. Start the test and use the manual check if a key lights up in the wrong place or the driver reports only a shortcut.

1. Count the physical keys. If the list shows eight and your tablet has ten, change the key count to **10**. The list now includes keys 9 and 10. The count applies to this session and supports up to 64 keys and 16 dials.
2. Press and release the selected key. Choose **Works** or **Fault** based on what you observed. PenLab advances to the next unchecked control automatically. Test each dial in both directions if present.
3. Use the undo arrow to reverse a decision, or select an earlier item to correct it. Leave uncertain items unmarked. After testing, try a stroke in **Drawing**.

![Manual checks for tablet keys, including keys beyond the original map](docs/screens/v21-buttons-en.png)

### Pen buttons and eraser

Open **Pen buttons** in Simple mode or **Pen switches** in Advanced mode. If the supplied pen profile differs from your pen, choose the matching number of side buttons and rear eraser in the layout picker. Check the nib first, then lift it slightly while keeping the pen in range. Press and release each side button separately. Flip the pen to test the rear eraser if fitted.

If button 2 activates erase mode or appears as the nib, select the second side button in the manual check. Choose **Works** or **Fault** for that button, then follow the next prompt. Check the physical eraser separately. An erase command alone cannot identify which part of the pen fired.

[![Unassigned pen signal](docs/screens/v21-unassigned-en.png)](docs/screens/v21-unassigned-en.png)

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

[Detailed reference](docs/REFERENCE.md) · [Device discovery](SENSOR.md) · [Test scope](tests/QA-2.0.md) · [Resource provenance](tools/RECOVERY.md)

Prepare Qt and the Debian 13 toolchain using the [Windows packaging guide](packaging/BUILD.md), then run these commands from the source root.

```bash
sha256sum --quiet -c SOURCE.sha256
bash test.sh
bash build.sh
python3 packaging/verify.py dist build/PenLab.exe
```

Catalog photos, product names and trademarks belong to their respective owners. See [third-party notices](notices/) and [libwacom attribution](assets/libwacom.txt).
