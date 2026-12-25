# Windows package build · PenLab 1.2.0 Beta

The Qt launcher and installer use Debian 13 x86-64, MinGW-w64 GCC 14 POSIX, Qt 5.15.2 and NSIS 3.11. No Windows host is needed to compile. Use the main project's build instructions for the application source list, resources and tests.

## Preparing a new workstation

Install the following Debian packages in the build environment.

    apt-get install build-essential g++-mingw-w64-x86-64-posix binutils-mingw-w64-x86-64 mingw-w64-x86-64-dev nsis 7zip qtbase5-dev qtbase5-dev-tools python3 python3-pefile python3-pil curl ca-certificates

From the source root with Bash, download and verify Qt's official Windows base distribution once.

    bash packaging/prepare-qt.sh
    export QTWIN="$HOME/.local/share/penlab-qtwin/5.15.2/mingw81_64"

The archive is pinned by SHA-256 in the preparation script. To use a local archive with the same digest, set QTBASE_ARCHIVE to its absolute path. A Qt distribution installed elsewhere can be selected with QTWIN. It must contain bin, include, lib, mkspecs and plugins.

## XPPen runtime for the private Windows package

Download [Windows SDK V1.1.1.25](https://www.xp-pen.com/developer/download/sdk_id/80.html) from the [developer portal](https://www.xp-pen.com/developer). Extract the RAR archive with a RAR5 reader. The source archive excludes the vendor binary. Set the path before invoking either packaging script.

    export PENLAB_XPPEN_DLL="/path/to/SDK_V1.1.1.25/Libs/x64/libSign.dll"

Both packaging and launch check the pinned digest in [SDK.md](../SDK.md). No vendor import library is needed. Review redistribution permissions before distribution outside your organization.

## Building

Open gui/test_guide.ui with Qt Designer to edit the interactive controls. If edited, run bash tools/compile-ui.sh before building. Set QT_UIC to a Qt 5 uic binary when using a non-standard path. The generated header is included with the form. Tests verify both correspond, then exercise the UI using the offscreen Qt platform. The portable package and Setup are Windows x64 builds of the same Qt application. Use bash test.sh with LAB_SHOTS set to a writable directory if you wish to retain diagnostic screenshots.

Run the following commands from the project root. The build creates PenLab-1.2.0-Beta-Source.zip and both uncompressed Windows packages in dist. The source backup follows the SOURCE.sha256 file inventory and recomputes the hashes of the source contents. When adding or deleting files, update the inventory before building. The verifier checks the 1.2.0.0 file versions and compares the two Windows payloads.

    bash build.sh
    python3 packaging/verify.py dist build/PenLab.exe
    bash test.sh

For the optional comparison against a separate archived installer, pass --original followed by its full path to test.sh. This statically compares the resources. The original application is never run.

To package an already compiled Windows x64 release, run the commands below from the source root and replace the example executable path.

    bash package.sh /path/to/compiled/PenLab.exe
    python3 packaging/verify.py dist /path/to/compiled/PenLab.exe

The two outputs in dist use uncompressed NSIS payloads. Each has its own set of Qt DLLs. A separate Qt installation on the user's computer is unnecessary. Neither package contains a Windows service, a driver installer or an automatic updater. There is no signing key in the source archive. Sign and test the final artifacts under your organization's release process before deployment.

## Installation scope

Setup is scoped to the current Windows user. It stages a fresh copy of the files before replacing an existing Beta installation under %LOCALAPPDATA%\Programs\DGtizers PenLab Beta\current. It installs Start menu and Desktop shortcuts and an entry under the current user's Windows uninstall registry key. The uninstaller deletes the listed application files and removes empty application directories. Settings, reports and any previous PenLab services or older releases are outside its scope.

The portable launcher uses a session-specific NSIS temporary directory and waits for the application to exit. Closing the application normally allows NSIS to clean its temporary files. It creates no setup entry.

## Testing on a clean Windows station

1. Start the portable package as a regular user. Check the UI, JPEG assets, input and PDF export. Close the program and verify that the temporary launcher exits.
2. Install Setup under the current Windows account. Also test installation over a previous Beta on a separate test station. Open PenLab via the Start menu and confirm version, settings and history on restart.
3. Close the application and rerun Setup. Confirm repair works and that user data is retained.
4. Verify the Windows uninstall entry and shortcuts, then run the uninstaller. Confirm only this Beta installation was removed.
5. Verify that tablet shortcuts cannot reset or navigate away from the button test, then verify normal shortcut behavior after leaving it. Test keys and dials, pen switches, cable changes and the display with physical devices. Static package checks cannot validate hardware, antivirus, installer or runtime behavior.

For an additional ABI comparison, point SDK_INC at the extracted Libs directory and compile the independent assertions against the vendor header.

    x86_64-w64-mingw32-g++-posix -std=c++17 -DNOMINMAX -D_stdcall=__stdcall -I. -I"$SDK_INC" -fsyntax-only tests/sdk_abi.cpp
