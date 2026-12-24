#!/usr/bin/env bash
# Build the desktop tests with bash test.sh.
# Requires Debian 13 qtbase5-dev / qtbase5-dev-tools and the Qt 5 runtime.
QTLINUX="${QTLINUX:-/usr}"
if [[ ! -d "$QTLINUX/include/x86_64-linux-gnu/qt5" ]]; then QTLINUX=/usr; fi
export PATH="$QTLINUX/lib/qt5/bin:$PATH"
export QT_QPA_PLATFORM="${QT_QPA_PLATFORM:-offscreen}"
QTI="$QTLINUX/include/x86_64-linux-gnu/qt5"
QCXX="${CXX:-g++}"
QFLAGS=(-std=c++17 -fPIC -DQT_NO_DEBUG -include limits -I"$QTI" -I"$QTI/QtCore" -I"$QTI/QtGui" -I"$QTI/QtWidgets" -I"$QTI/QtPrintSupport")
QLIBS=(-l:libQt5PrintSupport.so.5 -l:libQt5Widgets.so.5 -l:libQt5Gui.so.5 -l:libQt5Core.so.5)
qtlinux() { "$QCXX" "${QFLAGS[@]}" "$@" "${QLIBS[@]}"; }
