# Windows package build · PenLab 2.1.0 Beta

Build the Windows x64 app and both launchers on Debian 13 x86-64 using MinGW-w64 GCC 14 POSIX, Qt 5.15.2 and NSIS 3.11. Compilation and automated checks run on Linux. Use a Windows workstation for the installation and hardware checks below.

## Preparing a new workstation

Install the following Debian packages in the build environment.

    apt-get install build-essential g++-mingw-w64-x86-64-posix binutils-mingw-w64-x86-64 mingw-w64-x86-64-dev nsis 7zip qtbase5-dev qtbase5-dev-tools python3 python3-pefile python3-pil curl ca-certificates

From the source root with Bash, download and verify Qt's official Windows base distribution once.

    bash packaging/prepare-qt.sh
    export QTWIN="$HOME/.local/share/penlab-qtwin/5.15.2/mingw81_64"

The archive is pinned by SHA-256 in the preparation script. To use a local archive with the same digest, set QTBASE_ARCHIVE to its absolute path. A Qt distribution installed elsewhere can be selected with QTWIN. It must contain bin, include, lib, mkspecs and plugins.

## Tablet controls

The 2.1.0 packages use passive tablet input. No XPPen library, SDK download or DLL environment variable is required. See [historical adapter notes](../SDK.md) for the retired integration.

## Building

Open gui/test_guide.ui with Qt Designer to edit the interactive controls. If edited, run bash tools/compile-ui.sh before building. Set QT_UIC to a Qt 5 uic binary when using a non-standard path. The generated header is included with the form. Tests verify both correspond, then exercise the UI using the offscreen Qt platform. The portable package and Setup are Windows x64 builds of the same Qt application. Use bash test.sh with LAB_SHOTS set to a writable directory if you wish to retain diagnostic screenshots.

Run the following commands from the project root. The build creates PenLab-2.1.0-Beta-Source.zip and both uncompressed Windows packages in dist. The source backup follows the SOURCE.sha256 file inventory and recomputes the hashes of the source contents. When adding or deleting files, update the inventory before building. The verifier checks the 2.1.0.0 file versions and compares the two Windows payloads.

    sha256sum --quiet -c SOURCE.sha256
    bash test.sh
    bash build.sh
    python3 packaging/verify.py dist build/PenLab.exe

For the optional comparison against a separate archived installer, pass --original followed by its full path to test.sh. This statically compares the resources. The original application is never run.

To package an already compiled Windows x64 release, run the commands below from the source root and replace the example executable path.

    bash package.sh /path/to/compiled/PenLab.exe
    python3 packaging/verify.py dist /path/to/compiled/PenLab.exe

The two outputs in dist use uncompressed NSIS payloads. Each has its own set of Qt DLLs. A separate Qt installation on the user's computer is unnecessary. Neither package contains a Windows service, a driver installer or an automatic updater. There is no signing key in the source archive. Sign and test the final artifacts under your organization's release process before deployment.

## Installation scope

Setup installs for the current Windows user in `%LOCALAPPDATA%\Programs\PenLab Beta\current`. If only the previous Beta location has a valid marker, Setup upgrades it in place and reuses the existing uninstall entry. It stages the new files before replacing the application folder, then creates Start menu and Desktop shortcuts.

New profiles store preferences and reports under `%LOCALAPPDATA%\PenLab Beta`. PenLab reuses the earlier data directory when present if the new one does not yet exist. The company name is a display setting. Renaming it leaves the install path and data directory unchanged.

Uninstall removes the listed application files and empty application directories. User preferences, reports, older releases and services from earlier software stay in place.

The portable launcher uses a session-specific NSIS temporary directory and waits for the application to exit. Closing the application normally allows NSIS to clean its temporary files. It creates no setup entry.

## Testing on a clean Windows station

1. Start the portable package as a regular user. Check the UI, JPEG assets, input and PDF export. Close the program and verify that the temporary launcher exits.
2. Install Setup under the current Windows account. Also test installation over a previous Beta on a separate test station. Open PenLab via the Start menu and confirm version, settings and history on restart.
3. Close the application and rerun Setup. Confirm repair works and that user data is retained.
4. Verify the Windows uninstall entry and shortcuts, then run the uninstaller. Confirm only this Beta installation was removed.
5. Start in Simple mode, use the sidebar to switch to Advanced, then restart and check the saved choice. Apply a company name, export a report, clear the name and verify the report history is still available.
6. Change a manual list of eight tablet keys to ten. Mark a mix of working and faulty controls. Verify automatic progression, undo, the last two keys and both dial directions. Confirm the next device starts with its own controls.
7. Test a two-button pen and a physical eraser when available. Test a button assigned to erase and check that its action does not clear the current test. Verify manual observations and raw readings separately. Check that ordinary shortcuts work again after leaving the test.
8. Compare a USB quick check and a long watch against deliberate device changes. Confirm which tablet and display the report identifies. Verify the display patterns and timing on a real panel.

Static package checks cannot validate hardware, antivirus, installer or runtime behavior.

## Offline gallery

The repository contains the gallery assets. A normal build needs no downloads from product sites. To reimport the Match portion, check out [PenLab Match 1.2.1](https://github.com/mohamedsaid5/PenLab-Match/tree/v1.2.1) and run the following commands.

    python3 tools/import_gallery.py /path/to/PenLab-Match
    python3 tools/test_gallery.py

The importer checks all reused JPEGs against the original catalog bytes. The separate HD photos are listed in assets/gallery/hd.json. Update SOURCE.sha256 when changing the inventory. Keep the original recovery files and checks intact. New gallery entries never grant additional hardware support.
