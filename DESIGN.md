# PenLab for Windows · 1.2.0 Beta

This is the desktop implementation guide for PenLab, a Qt 5 tablet diagnostic tool.

## Reference

[VoltAgent / awesome-design-md](https://github.com/VoltAgent/awesome-design-md) provided the [Linear design analysis](https://github.com/VoltAgent/awesome-design-md/blob/main/design-md/linear.app/DESIGN.md), read at GitHub blob 88bcd11faa4f050982c7e84ca70bdf43d660ed6a. We used the reference's inverse surfaces, near-black canvas, subtle borders, restrained periwinkle emphasis and medium-weight type. Windows controls, imagery, metrics, spacing and bilingual content use PenLab-specific decisions. The app needs no web assets or additional design runtime.

## Decisions

- The tablet name lives in the selector. During automatic testing, the canvas heading is the current test. The side panel explains what to do next. A manual or ambiguous selection retains its model identification.
- Use Inter for Latin and digits with Noto Sans Arabic for Arabic. Load the bundled faces through Qt without installing them on the workstation. Font notices are in notices/. Use 22 px page titles, 16 px section labels, 13 px controls and up to 32 px for live readings. Reserve adequate space for translation and five digits.
- Group testing and diagnostics near the top of the graphite sidebar. Keep settings and folding near the bottom. In Arabic, mirror navigation, interaction and instructions while retaining the order of digits, model codes and actual physical buttons.
- Foreground and canvas colors in light mode are #1c1d24 and #f5f6f8. In dark mode use #f7f8f8 and #101114. Use #545fc2 for primary actions, #aeb5ff for dark accents, and green checks for successful readings. Keep amber for physical activation and red for stopping or failures. Do not recolor actual display test patterns.
- Use 7 px control corners, 12 px panels and one-pixel boundaries. Detail actions on the drawing surface are borderless and gain a visible hover/focus state. Keep the native picker keyboard model. Provide a visible checkmark, hover and opening direction.
- Keep the frame of reference fixed for mapped photographs. Only remove edge-connected matte, never crop a key reference. The paper test includes a diagram that reaches the perimeter.
- Rebuild the original multiresolution nib mark from the project root with the Qt 5 Linux environment loaded, using the commands below.

~~~sh
source linuxenv.sh
qtlinux tools/mark.cpp -o /tmp/penlab-mark
/tmp/penlab-mark
~~~

## UI regression

Run bash test.sh with PHOTO_SHOTS set to an empty directory. Run tests/visual_audit.sh with UI_SHOTS pointing to a second empty directory. Check the device picker, catalog editor, live controls and full screen in both languages and themes. Keep device events synthetic during these checks. Use tools/review.py with the two directories and output ZIP, in that order.

## Settings and diagnostics preview

Run `UI_SHOTS=/tmp/penlab-preview bash tests/studio_preview.sh` with the Linux Qt test dependencies. The harness uses a temporary profile, synthetic hardware and history records. It captures 15 screens per language and theme, checks selection, applies preferences and verifies a new session. It does not produce a Windows package.

- Device status separates listed drawing devices, sessions with pen samples, devices needing review and system screens. A pen endpoint alone cannot establish a successful pen test. Only show actual model art, with a generic USB indicator when unavailable.
- Measurement refresh changes the UI timer only. The live strip reserves 54 px in larger windows. Full screen keeps the original canvas geometry. The side readout remains available on compact windows.
- History totals reflect the period and search before the result filter. The count next to the filters indicates visible reports versus all records. Hiding serials in the list leaves original reports unchanged.
- Settings contain 62 controls in eleven groups. Reset and import stage edits until Apply. JSON files keep the PenLabSettings1 format and the English flag for compatibility. Machine-specific window coordinates, display identity, per-device bindings, reports and catalog content stay local.
- Test with physical tablets and Windows display scaling before a release. Preview tests do not run an installer or update drivers.

## Interactive diagnostics preview

Run `UI_SHOTS=/tmp/penlab-diagnostics bash tests/inspection_preview.sh` on Linux in the Qt environment. It captures 27 views for each language and theme, exercises the live controllers and writes temporary customer and technician PDFs. No physical input, client history or Windows driver is used. The preview deliberately includes missing cells, repeated pauses and an unverified sample identifier. Do not interpret its sample faults as a finding against any product.

- Start the focused replay with `bash test.sh`. The evidence test exercises activation, lift, spikes, ramps, hover, accidental contact, edges, slow and fast strokes, repeat presses, pauses and rear eraser pressure. The long watch test advances a simulated clock with 28,801 readings and one resolution change.
- On a control report, check the selected device, endpoint, known panel and signal index before assigning a hotspot. A separate shortcut without a matching report is ambiguous. The optional signal buffer is excluded from routine reports.
- The 16 by 12 grid records occupancy only at sampled points. A gap belongs to the first point received after a delay. A second incident must occur on another stroke to change its classification. The physical grid remains separate from window coordinates and from the two 12 by 6 pass comparisons.
- Validate per-device pressure floors and ceilings on Windows with the appropriate driver. Capture zero, first touch, a rising ramp and lift with Windows Ink, HID and WinTab when supported. Reject mismatched ranges and test multiple connected tablets with identical models. Test that all four G960S Plus buttons release correctly even when pressed out of order.
- Check USB, video, deliberate pauses and reconnects with a known cable and the same port before replacing parts. A sampled presence timeline cannot detect every brief drop or see the physical image. Recheck any suspected issue on a reference station.
- PowerShell updates remain paused. This change adds no login, dashboard, network upload or Zoho integration.
