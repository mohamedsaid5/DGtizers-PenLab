#!/usr/bin/env bash
# Source in Bash on Debian 13 with g++-mingw-w64-x86-64-posix, binutils-mingw-w64-x86-64.
# Qt is the official 5.15.2 qtbase MinGW x86-64 binary distribution.
# Run bash build.sh to build and package the application.
QTWIN="${QTWIN:-$HOME/.local/share/penlab-qtwin/5.15.2/mingw81_64}"
QTI="$QTWIN/include"
QCXX="${MINGW_CXX:-x86_64-w64-mingw32-g++-posix}"
QFLAGS=(-std=c++17 -D_WIN32_WINNT=0x0A00 -DWINVER=0x0A00 -O2 -DQT_NO_DEBUG -DUNICODE -D_UNICODE -include limits -I"$QTI" -I"$QTI/QtCore" -I"$QTI/QtGui" -I"$QTI/QtWidgets" -I"$QTI/QtPrintSupport" -I"$QTWIN/mkspecs/win32-g++")
QLIBS=(-mwindows -L"$QTWIN/lib" -lQt5PrintSupport -lQt5Widgets -lQt5Gui -lQt5Core -lsetupapi -lhid -lcfgmgr32 -luser32 -lgdi32 -lshell32 -lole32 -luuid -lcomdlg32 -ladvapi32 -lversion -ldwmapi -Wl,--no-insert-timestamp)
qtwin() { "$QCXX" "${QFLAGS[@]}" "$@" "${QLIBS[@]}"; }
qtstage() (
    set -e
    dst="${1:?runtime destination directory required}"
    mkdir -p "$dst"/{platforms,imageformats,printsupport}
    cp "$QTWIN"/bin/Qt5{Core,Gui,Widgets,PrintSupport}.dll "$dst/"
    cp "$QTWIN/plugins/platforms/qwindows.dll" "$dst/platforms/"
    cp "$QTWIN"/plugins/imageformats/{qjpeg,qico,qgif}.dll "$dst/imageformats/"
    cp "$QTWIN/plugins/printsupport/windowsprintersupport.dll" "$dst/printsupport/"
    for dll in libgcc_s_seh-1.dll libstdc++-6.dll libwinpthread-1.dll; do
        cp "$("$QCXX" -print-file-name="$dll")" "$dst/"
        x86_64-w64-mingw32-strip --strip-debug --preserve-dates "$dst/$dll"
    done
    printf '[Paths]\nPlugins = .\n' > "$dst/qt.conf"
)
