# UGEE and VEIKK control evidence

This change reads input already delivered by the OS. It sends no device commands, installs no drivers and changes no pressure ranges. The public driver packages and the issue attachment are not distributed with this project.

## UGEE UE12 Plus · row 73

The [manufacturer specifications](https://shop.ugee.com/pages/ue12-plus-specification) and the E12PLUS section of both UGEE driver tables below identify eight keys and one wheel. [OpenTabletDriver contribution 4690](https://github.com/OpenTabletDriver/OpenTabletDriver/pull/4690/files) supplies the community USB profile, 28BD:290B with 12-byte input and the XP-Pen report parser. The [associated control parser](https://github.com/OpenTabletDriver/OpenTabletDriver/blob/0.6.x/OpenTabletDriver.Configurations/Parsers/XP_Pen/XP_PenAuxReport.cs) uses byte 2 for the first eight keys and byte 7 for wheel direction, counting from zero.

PenLab accepts the matching control frames through the existing XP-Pen panel decoder. A driver or a firmware mode that delivers only keyboard shortcuts may provide no such frames. The community profile is not manufacturer certification.

## VEIKK VK640 V2 · row 11

The [VK640 product page](https://veikk.com/products/creator-vk640) advertises six keys. The [VK640 profile](https://github.com/OpenTabletDriver/OpenTabletDriver/blob/0.6.x/OpenTabletDriver.Configurations/Configurations/VEIKK/VK640.json) and [VEIKK control parser](https://github.com/OpenTabletDriver/OpenTabletDriver/blob/0.6.x/OpenTabletDriver.Configurations/Parsers/Veikk/VeikkAuxReport.cs) document the existing VK640 protocol. The archived VK640 and VK640 V2 panels have identical reference images and six identical coordinates.

V2 compatibility is conditional. The device must identify as VK640 V2 on 2FEB:0005 and emit a matching 13-byte six-key frame. A manually selected image cannot authorize this mapping. Generic VK640 hardware stays on row 125. No separate V2 wire capture was available to confirm which production revisions emit that signature.

## UGEE Q6 · row 130

The public device descriptors attached to [OpenTabletDriver issue 4678](https://github.com/OpenTabletDriver/OpenTabletDriver/issues/4678) identify 28BD:2901. The [manufacturer manual](https://www.ugee.com/user-manual/q6) and both driver tables distinguish six keys from other functions. The Q6 table declares DeviceKeyDirection 1 and associates K1 through K6 with Motid 6 through 1 in reverse order. The USB descriptor provides report sizes but does not relate each physical key to a bit. PenLab therefore identifies the device automatically and leaves its physical key positions unverified.

## Manufacturer tables and tests

The [official UGEE downloads](https://www.ugee.com/download/q6.html) were inspected offline as data only.

| Package | Table | Archive SHA-256 |
| --- | --- | --- |
| [Windows 4.3.9.261121](https://www.ugee.com/download/file/id/985/pid/493/ext/zip) | app/config/Ugee_Tablet.xml | 37eda4f67b51310a0ee2eb8d78d8d945ec22bcd8e6f58716dcda282841b9e8bc |
| [Linux 4.3.5-241031](https://www.ugee.com/download/file/id/925/pid/493/ext/deb) | usr/lib/ugeeTablet/conf/Ugee_Tablet.xml | eebe9c252f86fa43160e88c7a1b334024ff4e10049b6c88503583d1e1172b673 |

The automated checks in tests/catalog_matrix.cpp and tests/oem.cpp exercise simulated transitions, identity resolution, the V2 photo match and rejection of an unverified Q6 mapping. Physical key order, actual driver delivery and wheel direction still require hardware testing.
