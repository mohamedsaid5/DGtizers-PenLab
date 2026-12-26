# PenLab 1.3.0 Beta · 26 December 2026

## Catalog and input

The [per-model replay results](catalog-1.3.0.csv) cover 238 catalog entries. Colors, bundles and revisions may share one physical design. These results were collected with simulated input. The physical hardware column is empty of approvals by design.

| Replay outcome | Entries |
| --- | ---: |
| Every catalog control matched a synthetic report and diagram location | 122 |
| Some controls matched | 21 |
| Diagram present, no matching test report available | 3 |
| Soft pen zones tested separately | 2 |
| Reference image only | 11 |
| Unknown controls | 28 |
| Separate controller | 11 |
| No applicable controls | 40 |

To regenerate the table, run `MATRIX_PATH="$PWD/replay.csv" bash test.sh` from the source root using the Linux Qt environment described in [the build notes](../packaging/BUILD.md). The optional extraction comparison requires a separately supplied historical executable. The standard suite ran without that optional input.

The position check covered 146 eligible diagrams and 2,828 synthetic prompts across two rounds, including reversed button order and reversed wheel direction. This measures the guide and stored mapping logic independently of hardware report coverage. The G960S Plus scenario exercised shuffled key codes, shortcut echoes in both event orders, loss of focus, persistence, driver and firmware changes, and incomplete input.

The tests checked 238 built-in driver destinations across 11 brands. The catalog uses 113 model or family links, 115 manufacturer download indexes and 10 support links. All 85 distinct HTTPS destinations including fallbacks were retrieved during release review. Availability can change. No vendor installer was executed in these checks.

## Workstation check

1. Choose the physically connected unit. Verify the selected model, USB identity and printed revision. On a second device of the same model, confirm that actions on the inactive unit do not advance the active test.
2. In **Keys & dials**, press and release each key separately and turn each dial in both directions. Compare functional response and position evidence in the saved report.
3. Run **Check positions** following the active ring. Verify that a deliberate mismatch between rounds is rejected. Retry consistently. Start a new test and confirm that the saved map applies only to a matching input source. The new functional counts must start at zero.
4. With shortcut-only input, confirm the preview resets on focus loss and never passes the hardware check. Keyboard and consumer shortcuts can be shared by several keys.
5. Open the manufacturer's page through **Catalog** and verify the printed model. Recheck after any driver installation. Continue testing with Windows protection enabled. The EXEs in this build are unsigned.
6. On Windows, check the pen and display on the intended station. Recheck pressure, the full tablet surface and the cable before making a service decision.

## Distribution

Both EXEs contain the same 507 payload files with NSIS copy storage. The packaging checks verify product version 1.3.0.0, x64 dependency resolution, the pinned XPPen runtime and its nine required exports. Neither package includes an automated vendor installer or PowerShell update script.

These SHA-256 digests apply to the two original unsigned downloads. Rebuilding the installers can change their digests.

```text
6e4524f9ca32cbd98e99f38325e3a918209bf5973a9e9228ceeb9da29aefbf45  PenLab-Setup-1.3.0-Beta.exe
6e9859d3cdf693019d9f0439527eb942bb64d9db3d27e8480184a67fdf10370a  PenLab-1.3.0-Beta.exe
```
