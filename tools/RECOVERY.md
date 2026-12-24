# PenLab 18 data recovery

## What was recovered

The input was the user's archived PenLab-18.exe portable file, 94,051,840 bytes, SHA-256 `bb982db661a494af50454ac4443d81ff725cfd031273561123fbc712d2aeb21d`. The recovery script also accepts the matching uploaded PenLab-Setup-18.exe whose SHA-256 is 6cd4b4fb3d26e89ad3af315c0823eea539dcfe0d5d4564b69ba3857767c87eee. It checks the input hash before using fixed offsets. It never starts the old application, loads its DLLs or executes scripts. The new project includes the recovered data and builds independently of that file. The scripts and source in this project were reconstructed separately. The original C++ source was unavailable.

The embedded Qt tree supplied 467 unchanged records. Four more files were reconstructed from constant data in the same build. Their 471 SHA-256 digests are listed in `tools/recovery.sha256`, relative to `assets/`. The archive-level manifest also includes the reconstructed source.

| Assets | Origin and interpretation |
| --- | --- |
| data/models.json | 238 rows, each with display name, model code, USB identifiers, key count text and dial count text. The zero-based row index is the join key. Some rows describe a bundle, color or other variant. Several USB identifiers are shared. |
| data/0.jpg through data/237.jpg | Photographs associated with the 238 catalog rows. |
| coords.json | 193 records keyed by index as a decimal string. A row can contain several kinds of information. |
| map*.jpg | 159 layout images. Each matching coords entry has n keys, d dials or strips and a pts array. The first n normalized coordinate pairs locate keys and the next d locate dials or strips. A dial and its push button may share a center. |
| pen*.jpg | 66 pen illustrations matched to 66 pen arrays in coords.json. |
| brand.png and libwacom.txt | Original artwork and attribution. Keep the attribution with the resources. |
| specs.json | 238 records in catalog order from v18 integer and string tables. The levels field is the reference rating, with 231 nonzero entries and seven controllers. The optional detail field contains v18 dimensions, rate or pen details for 114 rows. The source field preserves 60 row associations with 37 distinct URLs. The links are archival references and were not revalidated for this extraction. |
| profiles.json | Hardware data constants from v18. 69 Huion records cover 43 catalog indices, along with 25 original XP-family pressure profiles and 56 controller entries. Device identifiers are decimal integers. Huion firmware marks must be used to disambiguate shared product IDs. The controls vendor field is derived from the profile family. A raw maximum of 8191 spans 8192 values when the minimum is zero. |
| base.qss and dark.qss | Qt style rule fragments preserved in their original sequence, with whitespace normalized. The base stylesheet uses right-aligned navigation. The reconstructed Qt helpers in qt-original restore the interleaved order of the original fragments. |

The display field retains the archived integer class. Positive values correspond to displays, negative values to screenless devices, with zero left unresolved. Verify the actual model and monitor setup. The revision flags and notes are conservative annotations assembled from legacy warnings for entries 21, 84, 134, 150 and 225 through 227. Entries 214 and 215 carry a compatible pen requirement. Pressure claims depend on the model revision. Reports should distinguish the model rating from the live input source.

## Limits of the maps

Eight records carry the original geometryOnly flag. They are 15, 18, 20, 86, 151, 156, 170 and 236. The images locate controls but do not establish the physical signal order. Eleven records refer to a separate ACK05 controller by companion index 79. A tablet bundle does not prove the controller is connected. Retain the fieldVerified, experimental, strip, soft and dialPush annotations when interpreting layouts. Position data alone cannot certify that real input matches a physical button. In particular, a pressure profile does not imply a matching button report, or vice versa.

Sixteen records retain source attribution in coords.json, including Huion, DigiDraw, Wacom, XP-Pen, TourBox and Xencelabs. For 21 rows whose code starts with LW-, the suffix is the legacy libwacom layout basename. The data files and license were recovered from PenLab 18. The upstream layout collection is available at [libwacom](https://github.com/linuxwacom/libwacom/tree/master/data/layouts). Eleven of twelve distinct basenames were present in the local libwacom checkout. Its xp-pen-deco02.svg was unavailable. No absent maps were inferred from similar model names. Treat product photography and trademarks as third-party material and retain the existing notices.

## Reproduce the checks

Run from the reconstructed source directory using Python 3. The first command uses only the standard library. For the second command, install Pillow and provide the archived portable file. The extraction for the comparison occurs in a temporary directory.

```sh
python3 -B tools/test_recovery.py
python3 -B tools/test_recovery.py --images --original /path/to/PenLab-18.exe
```

The full check validates the 471 digests, loads the pixels of all 463 JPEG images and the brand PNG, verifies joins and normalized point counts, checks controller and pressure profile bounds, and compares a fresh extraction against the archive. It does not test hardware input, Windows installation, update services or antivirus behavior.

To extract into a separate empty directory manually, run the following command. Existing names in that output directory can be overwritten.

```sh
python3 tools/extract.py /path/to/PenLab-18.exe recovered-copy
python3 -B tools/test_recovery.py --root recovered-copy --images
```
