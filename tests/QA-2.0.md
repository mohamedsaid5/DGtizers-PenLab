# PenLab 2.0 Beta

The new dashboard and the 7 symptom paths are tested using synthetic sessions. Test code runs against Qt 5 offscreen on Linux. Windows x64 packages are cross-compiled with MinGW. The packaging check compares the two extracted payloads, application version, resources and binary imports. Installation, USB behavior and pen readings on physical Windows hardware still need a hardware test.

## Shared data

The bundled assets/match/catalog.json and guide.json are the web files from mohamedsaid5/PenLab-Match 1.2.1. The Git blob IDs are 72dd6e19c7cfc6d7af2dc27ab698ff88844b37ea and 2f8afa152f0981f57b2ee3a75e3d11ce92164d5d. The desktop reuses bundled photos, preferring existing high resolution desktop images. The previous gallery snapshot provides the curated desktop profile bridge by brand and exact model, plus a fallback. Missing pictures and unknown traits remain explicitly unknown. A manually imported folder is local to this profile. Old data folders are retained. Import only a trusted Match checkout.

## Checks

- home20.cpp covers both locales, Home, the pressure route, result navigation and wide drawing.
- studio20.cpp checks the shared schema, all 486 referenced images, a failed import before and after a good import, pen filtering, device comparison, favorites, recent searches, device disconnect and symptom routing.
- gallery.cpp verifies 602 relationships both ways, precise variants, 105 pens, 370 compatibility entries, 11 standalone entries, local edits, session isolation, comparison and zoom.
- Test real Windows devices, scaling, PDF printing and driver behavior separately before distributing a release.
