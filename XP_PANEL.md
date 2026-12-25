# XP-Pen and UGEE controls

The linked driver configurations are from [OpenTabletDriver revision 3b3c521](https://github.com/OpenTabletDriver/OpenTabletDriver/tree/3b3c521252996ec7a11c9f69d603b70c85efba21/OpenTabletDriver.Configurations). The table records protocol facts, and PenLab uses its existing tablet images and control coordinates. Configuration evidence and simulated packets do not establish the physical switch order for a particular unit, driver version or firmware. The decoder is passive. It sends no initialization commands, including those specified in the linked configurations. A vendor driver can hide raw reports or supply only shortcuts.

| Configuration | VID/PID | Input bytes | Buttons | Dials declared | PenLab scope |
| --- | --- | ---: | ---: | ---: | --- |
| [XP-Pen Deco mini7 V2](https://github.com/OpenTabletDriver/OpenTabletDriver/blob/3b3c521252996ec7a11c9f69d603b70c85efba21/OpenTabletDriver.Configurations/Configurations/XP-Pen/Deco%20mini7%20V2.json) | 28BD:0948 | 12 | 8 | 0 | Matched keys and any declared wheels. |
| [XP-Pen Deco 640 (IT640)](https://github.com/OpenTabletDriver/OpenTabletDriver/blob/3b3c521252996ec7a11c9f69d603b70c85efba21/OpenTabletDriver.Configurations/Configurations/XP-Pen/Deco%20640%20(IT640).json) | 28BD:2904 | 12 | 8 | 0 | Matched keys and any declared wheels. |
| [XP-Pen Deco 01 V3](https://github.com/OpenTabletDriver/OpenTabletDriver/blob/3b3c521252996ec7a11c9f69d603b70c85efba21/OpenTabletDriver.Configurations/Configurations/XP-Pen/Deco%2001%20V3.json) | 28BD:0947 | 12 | 8 | 0 | Controls only. The two revisions differ in axis bounds. |
| [XP-Pen Deco 01 V3 (Variant 2)](https://github.com/OpenTabletDriver/OpenTabletDriver/blob/3b3c521252996ec7a11c9f69d603b70c85efba21/OpenTabletDriver.Configurations/Configurations/XP-Pen/Deco%2001%20V3%20(Variant%202).json) | 28BD:0947 | 12 | 8 | 0 | Controls only. The two revisions differ in axis bounds. |
| [XP-Pen Artist 15.6 Pro V2](https://github.com/OpenTabletDriver/OpenTabletDriver/blob/3b3c521252996ec7a11c9f69d603b70c85efba21/OpenTabletDriver.Configurations/Configurations/XP-Pen/Artist%2015.6%20Pro%20V2.json) | 28BD:096F | 14 | 8 | 1 | Matched keys and any declared wheels. |
| [XP-Pen Artist 13.3 Pro V2](https://github.com/OpenTabletDriver/OpenTabletDriver/blob/3b3c521252996ec7a11c9f69d603b70c85efba21/OpenTabletDriver.Configurations/Configurations/XP-Pen/Artist%2013.3%20Pro%20V2.json) | 28BD:096E | 14 | 8 | 1 | Matched keys and any declared wheels. |
| [UGEE UE16](https://github.com/OpenTabletDriver/OpenTabletDriver/blob/3b3c521252996ec7a11c9f69d603b70c85efba21/OpenTabletDriver.Configurations/Configurations/UGEE/UE16.json) | 28BD:290C | 12 | 9 | 1 | Keys only. The [compatibility table](https://github.com/OpenTabletDriver/OpenTabletDriver/blob/3b3c521252996ec7a11c9f69d603b70c85efba21/TABLETS.md) marks wheel support as missing. |
| [XP-Pen Artist 16 (3rd Gen)](https://github.com/OpenTabletDriver/OpenTabletDriver/blob/3b3c521252996ec7a11c9f69d603b70c85efba21/OpenTabletDriver.Configurations/Configurations/XP-Pen/Artist%2016%20(3rd%20Gen).json) | 28BD:097E | 14 | 8 | 2 | Matched keys and any declared wheels. |
| [XP-Pen Deco LW](https://github.com/OpenTabletDriver/OpenTabletDriver/blob/3b3c521252996ec7a11c9f69d603b70c85efba21/OpenTabletDriver.Configurations/Configurations/XP-Pen/Deco%20LW.json) | 28BD:0935 | 12 | 8 | 0 | Distinguish from Deco L using the product name and packet size. |
| [XP-Pen Innovator 16](https://github.com/OpenTabletDriver/OpenTabletDriver/blob/3b3c521252996ec7a11c9f69d603b70c85efba21/OpenTabletDriver.Configurations/Configurations/XP-Pen/Innovator%2016.json) | 28BD:092C | 12 | 8 | 2 | Matched keys and any declared wheels. |
| [XP-Pen Artist 15.6 Pro](https://github.com/OpenTabletDriver/OpenTabletDriver/blob/3b3c521252996ec7a11c9f69d603b70c85efba21/OpenTabletDriver.Configurations/Configurations/XP-Pen/Artist%2015.6%20Pro.json) | 28BD:090D | 10 | 8 | 1 | Matched keys and any declared wheels. |
| [XP-Pen Artist 13.3 Pro](https://github.com/OpenTabletDriver/OpenTabletDriver/blob/3b3c521252996ec7a11c9f69d603b70c85efba21/OpenTabletDriver.Configurations/Configurations/XP-Pen/Artist%2013.3%20Pro.json) | 28BD:092B | 12 | 8 | 1 | Matched keys and any declared wheels. |
| [XP-Pen Artist 10S](https://github.com/OpenTabletDriver/OpenTabletDriver/blob/3b3c521252996ec7a11c9f69d603b70c85efba21/OpenTabletDriver.Configurations/Configurations/XP-Pen/Artist%2010S.json) | 5543:004A | 8 | 6 | 0 | UC-Logic V1 key subtype only. |
| [XP-Pen Star G960S Plus](https://github.com/OpenTabletDriver/OpenTabletDriver/blob/3b3c521252996ec7a11c9f69d603b70c85efba21/OpenTabletDriver.Configurations/Configurations/XP-Pen/Star%20G960S%20Plus.json) | 28BD:0918 | 12 | 4 | 0 | Existing four-key route. Ignore idle and wake reports. |
| [XP-Pen Artist 12 3rd](https://github.com/OpenTabletDriver/OpenTabletDriver/pull/4407) | 28BD:097D | 14 | 8 | 2 | Community capture and [manufacturer specifications](https://www.xp-pen.com/product/artist-12-3rd.html). |

## Decoder evidence

- The XP-Pen vendor control reports accepted here have the 02 F0 prefix. Keys start in byte 2. Wheel one uses the two low bits of byte 7. Wheel two uses bits 4 and 5 on the classic variant and bits 2 and 3 on the third-generation Artist 12 and Artist 16. Indexing starts at byte zero.
- The [Deco LW device log](https://github.com/OpenTabletDriver/OpenTabletDriver/issues/4289) shows manufacturer Hanvon Ugee and a 12-byte vendor interface. A shared USB ID alone cannot distinguish Deco L and Deco LW.
- The [Linux Deco 01 V3 driver](https://kernel.googlesource.com/pub/scm/linux/kernel/git/hid/hid/%2B/6533b49f0cdf9e6dee6f487fbb34064ce147f81e/drivers/hid/bpf/progs/XPPen__Deco01V3.bpf.c) documents default key combinations on a separate interface. PenLab does not infer physical key positions from these shortcuts.
- The UC-Logic V1 Artist 10S test accepts only eight-byte reports with report ID 08, marker E0, subtype 01 in byte 3 and a six-key bitmap in byte 4.
- The original generated table is retained for recovery checks. The extended contracts in `xpPanels` take precedence at runtime. Run `tests/pad.cpp` for malformed, idle and direction cases and `tests/catalog_matrix.cpp` for synthetic picker and layout checks.

### Parser references

- [XP_PenAuxGen2Report.cs](https://github.com/OpenTabletDriver/OpenTabletDriver/blob/3b3c521252996ec7a11c9f69d603b70c85efba21/OpenTabletDriver.Configurations/Parsers/XP_Pen/XP_PenAuxGen2Report.cs)
- [XP_PenReportParser.cs](https://github.com/OpenTabletDriver/OpenTabletDriver/blob/3b3c521252996ec7a11c9f69d603b70c85efba21/OpenTabletDriver.Configurations/Parsers/XP_Pen/XP_PenReportParser.cs)
- [XP_PenAuxReport.cs](https://github.com/OpenTabletDriver/OpenTabletDriver/blob/3b3c521252996ec7a11c9f69d603b70c85efba21/OpenTabletDriver.Configurations/Parsers/XP_Pen/XP_PenAuxReport.cs)
- [UCLogicV1ReportParser.cs](https://github.com/OpenTabletDriver/OpenTabletDriver/blob/3b3c521252996ec7a11c9f69d603b70c85efba21/OpenTabletDriver.Configurations/Parsers/UCLogic/UCLogicV1ReportParser.cs)
- [UCLogicAuxReport.cs](https://github.com/OpenTabletDriver/OpenTabletDriver/blob/3b3c521252996ec7a11c9f69d603b70c85efba21/OpenTabletDriver.Configurations/Parsers/UCLogic/UCLogicAuxReport.cs)
- [XP_PenOffsetPressureReportParser.cs](https://github.com/OpenTabletDriver/OpenTabletDriver/blob/3b3c521252996ec7a11c9f69d603b70c85efba21/OpenTabletDriver.Configurations/Parsers/XP_Pen/XP_PenOffsetPressureReportParser.cs)
- [XP_PenGen2ReportParser.cs](https://github.com/OpenTabletDriver/OpenTabletDriver/blob/3b3c521252996ec7a11c9f69d603b70c85efba21/OpenTabletDriver.Configurations/Parsers/XP_Pen/XP_PenGen2ReportParser.cs)
