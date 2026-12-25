# Wacom USB control evidence

These mappings describe USB reports exposed to the selected application. No firmware changes or feature writes are needed by the decoder. A driver may consume a report or deliver only a shortcut. A missing report by itself cannot establish that a switch failed. Software tests use synthetic samples. The physical positions and direction on the customer's particular device still require a bench check.

| Catalog rows | Model | USB product under 056A | Accepted input lengths | Physical controls |
|---|---|---|---|---|
| 42, 120 | PTH-660, 660P | 0357 | 44, 192 | 8 outer switches, center, 1 touch ring |
| 117, 119 | PTH-860, 860P | 0358 | 44, 192, 193 | 8 outer switches, center, 1 touch ring |
| 118 | PTH-460 | 0392 or 03DC | 44, 192, 193 for 0392 and 192 only for 03DC | 6 outer switches, center, 1 touch ring |
| 38 | PTK-470 | 03F5 | 9, 192 | 4 outer switches, center, 1 dial |
| 40 | PTK-670 | 03F7 | 9, 192 | 8 outer switches, 2 centers, 2 dials |
| 43 | PTK-870 | 03F9 | 9, 192 | 8 outer switches, 2 centers, 2 dials |
| 190 | Cintiq Pro 27 DTH-271 | 03C0 | 9, 192 | 4 rear switches per side |
| 76 | Movink 13 DTH-135 | 03F0 | 9, 192 | Left and right touch keys only |
| 193 | Cintiq Pro 16 DTH167 | 03B2 | Matching live descriptor required | Eight rear switches, conditional |

## Intuos Pro Gen 2

[Wacom specifications](https://estore.wacom.com/media/sebwite/productdownloads/i/n/intuos_pro_factsheet_en_weg_31_2.pdf#page=2) identify the tablet family. The two Paper Edition rows reuse the corresponding device photo and button coordinates. The report cannot differentiate the retail packaging.

The [OpenTabletDriver configurations](https://github.com/OpenTabletDriver/OpenTabletDriver/tree/3b3c521252996ec7a11c9f69d603b70c85efba21/OpenTabletDriver.Configurations/Configurations/Wacom) for PTH-460, PTH-660 and PTH-860 specify endpoint lengths and the [IntuosV2 report formats](https://github.com/OpenTabletDriver/OpenTabletDriver/tree/3b3c521252996ec7a11c9f69d603b70c85efba21/OpenTabletDriver.Configurations/Parsers/Wacom/IntuosV2). The 193-byte format has a one-byte prefix. In report 0x11 the outer keys are in byte 1 and the center is in byte 3 bit 0. The finger-present flag and absolute ring position share byte 4. Positions run from 0 to 71. Lifting the finger resets tracking. The [Linux Wacom driver](https://github.com/torvalds/linux/blob/master/drivers/hid/wacom_wac.c) reverses the direction for 0357, 0358 and 0392. For 03DC we follow the normal HID direction, subject to bench verification. The [libwacom layouts](https://github.com/linuxwacom/libwacom/tree/06e34fbd444346b8a3161e1ce4b7ebc45b8c48b2/data) list the center last, after both outer banks.

## Intuos Pro Gen 3

[Wacom](https://www.wacom.com/en-us/products/wacom-intuos-pro) identifies the dial and key arrangement. Device-reported HID descriptors archived by Linux Wacom for [PTK-470](https://github.com/linuxwacom/wacom-hid-descriptors/blob/3dd4a3d41d86a9a51c57d7424af26208d51b9097/Wacom%20Intuos%20Pro%20S%20%283rd-gen%29/sysinfo.vS9sFVLdTW/0003%3A056A%3A03F5.0008.hid.txt), [PTK-670](https://github.com/linuxwacom/wacom-hid-descriptors/blob/3dd4a3d41d86a9a51c57d7424af26208d51b9097/Wacom%20Intuos%20Pro%20M%20%283rd-gen%29/sysinfo.BSaGepftZP/0003%3A056A%3A03F7.0008.hid.txt) and [PTK-870](https://github.com/linuxwacom/wacom-hid-descriptors/blob/3dd4a3d41d86a9a51c57d7424af26208d51b9097/Wacom%20Intuos%20Pro%20L%20%283rd-gen%29/sysinfo.oLBtuiyfKd/0003%3A056A%3A03F9.0005.hid.txt) specify report 17. The report occupies nine bytes including its ID. The collection can expose a 192-byte input buffer. The signed seven-bit relative dial fields in bytes 4 and 5 have a logical range of −12 to +12. The small model exposes only the first dial. The numbered overlays match libwacom order, with all perimeter switches in byte 1 before the center switches in byte 3. The [OpenTabletDriver IntuosV3 parser](https://github.com/OpenTabletDriver/OpenTabletDriver/tree/3b3c521252996ec7a11c9f69d603b70c85efba21/OpenTabletDriver.Configurations/Parsers/Wacom/IntuosV3) groups each center with its four neighbors, so its array indices cannot be used as the photo indices.

## Cintiq Pro 27 and remaining limits

The DTH-271 public configuration lists four auxiliary buttons. The [device descriptor](https://github.com/linuxwacom/wacom-hid-descriptors/blob/3dd4a3d41d86a9a51c57d7424af26208d51b9097/Wacom%20Cintiq%20Pro%2027/sysinfo.rLRz2hqrEy/0003%3A056A%3A03C0.0001.hid.txt) defines eight distinct switch bits in report 17 with usages 0910–0917, plus seven constant bytes. The [libwacom layout](https://github.com/linuxwacom/libwacom/blob/master/data/wacom-cintiq-pro-27.tablet) puts A through D on the left and E through H on the right. The decoder uses this direct device evidence for the complete mask.

## Movink 13

[Wacom's manual](https://101.wacom.com/UserHelp/en/ExpressKeys_DTH135.htm) identifies two touch keys and two tablet buttons. Only one of the physical tablet buttons can be assigned as an ExpressKey. The [DTH-135 HID descriptor](https://github.com/linuxwacom/wacom-hid-descriptors/blob/master/Wacom%20Movink%20DTH135K0C/sysinfo.4XIn8KkXzp/0003%3A056A%3A03F0.000D.hid.txt) has three switch bits in report 17, vendor page FF0D usages 0910 through 0912. The complete report is nine bytes. Report 172 makes the collection maximum 192 bytes. The [libwacom mapping](https://github.com/linuxwacom/libwacom/blob/master/data/wacom-movink-13.tablet) places touch A on the left and touch B on the right. The third bit C may refer to either physical tablet button depending on firmware settings. Its transitions are displayed without a position. They never light the top-center placeholder on the legacy artwork, and the test remains partial.

## Cintiq Pro 16, conditional on the connected device

[Wacom](https://support.wacom.com/hc/en-us/articles/4405476689175-What-are-the-buttons-on-the-underside-of-the-Wacom-Cintiq-Pro-16-2021) describes eight rear buttons. The [DTH167 layout](https://github.com/linuxwacom/libwacom/blob/master/data/wacom-cintiq-pro-16-2.tablet) identifies 03B2 and the A–D left and E–H right banks. The paired interface 03B3 is excluded. We lack a public raw capture for this model. To prevent misassignment, PenLab tests a strict condition at runtime. Windows must expose report 17 with exactly eight absolute button usages 0910 through 0917 on FF0D in a single linked collection, without conflicting or alias entries. Only then are named usages converted to key numbers. The program never assumes a byte offset for this model.

The synthetic replay exercises this contract with a simulated descriptor. It does not establish that any particular DTH167 exposes these fields in Windows. [Button capabilities](https://learn.microsoft.com/en-us/windows-hardware/drivers/ddi/hidpi/ns-hidpi-_hidp_button_caps) and [active usage lists](https://learn.microsoft.com/en-us/windows-hardware/drivers/ddi/hidpi/nf-hidpi-hidp_getusages) come from the selected endpoint. A failed read cannot release a held key. The internal tag FF0D:11:0910-0917 indicates descriptor evidence, not firmware.

## Other vendor interfaces

[Wacom's Windows developer kit](https://github.com/Wacom-Developer/wacom-device-kit-windows/tree/master/Wintab%20Tablet%20Controls) contains a WinTab Extended API example for ExpressKeys, rings and strips. That example requires a supported tablet and Wacom's driver. This HID path does not request a driver override. Bluetooth IDs and unknown layouts remain unconfirmed.

## Xencelabs Pen Display 24 identification

A [Linux input mailing list report](https://lore-kernel.gnuweeb.org/linux-input/P7RKrQc--F-9@tutamail.com/T/) identifies the model string `UG902_LPH2412_P10` at USB string index 4 on 28BD:520D. The same unit reportedly changed to 28BD:520A after service. On these IDs PenLab queries that string read-only and requires specific LPH2412 or Xencelabs Pen Display 24 evidence from the device. An ID or a selected image alone cannot identify this display. A reported 16-byte pen frame supplies no evidence about the three bezel controls. They remain unplaced.
