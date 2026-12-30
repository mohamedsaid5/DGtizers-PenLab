# PenLab 1.6.1 Beta · photo verification

[English guide](../README.md) · [دليل الاستخدام](../README-AR.md) · [Build guide](../packaging/BUILD.md)

## Coverage

- 191 diagnostic catalog entries use 1024 × 1024 photos. The TCL TAB 10 Gen 2 uses the larger Match photo. User photos retain priority. The original 238 device assets, 159 button maps, 66 pen diagrams and their calibration points are unchanged.
- The offline gallery contains 105 pen entries, 27 additional pen views, 366 photographed tablet entries and four explicit gaps across 370 tablet models and revisions. Some models share an image. The four without verified photos are Huion GT-190S, Huion 1060 Pro (8192), Huion Inspiroy Touch G10T V2 and DigiDraw Turing Pro 19.
- 227 of the 238 diagnostic entries open a corresponding Match record. Seven entries are controllers. Four other entries have unresolved revisions or identifiers. The original product photo remains accessible without associating a different pen by guesswork.
- [Photo validation](../tools/test_gallery.py) checks image decoding, references, dimensions, names and same-brand relationships for all 602 catalog pairs. [Recovery checks](../tools/test_recovery.py) validate the original 471 file hashes. The optional extraction from the historic binary was skipped.
- [Qt gallery tests](gallery.cpp) check opening from both modes, model and pen switching, Arabic and western digits, an unknown search, PD1620, PH2, extra angles, zoom and the active session. [Photo tests](photos.cpp) render the original mapped illustrations and updated catalog in light and dark modes.
- Targeted regression tests cover mode switching, manual actions, catalog and input mapping, preserving an active drawing when switching themes and languages, and the generated interface and sensor data.
- [Package verification](../packaging/verify.py) checks the versions, Windows import dependencies and identical installed content of the two unsigned editions.

Testing used Qt offscreen with simulated devices and Windows cross-compilation. Real Windows installation, physical device behavior and driver compatibility remain unverified. Before deployment, check installation over the previous version, open a photo on Windows, zoom and pan, then ensure physical pen and button responses align with the original test diagrams.
