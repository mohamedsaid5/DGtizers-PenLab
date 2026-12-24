#!/usr/bin/env bash
# Generate the native Qt Designer form. A matching header is also shipped for cross-builds.
set -euo pipefail
cd "$(dirname "$0")/.."
compiler="${QT_UIC:-${QTLINUX:-/usr}/lib/qt5/bin/uic}"
if [[ ! -x "$compiler" ]]; then compiler=uic; fi
tmp=$(mktemp)
trap 'rm -f -- "$tmp"' EXIT
"$compiler" -a gui/test_guide.ui > "$tmp"
if [[ ${1:-} == --check ]]; then
    # Different Qt 5 patch levels emit different header comments.
    diff -u <(sed '/Created by: Qt User Interface Compiler/d' gui/ui_test_guide.h) <(sed '/Created by: Qt User Interface Compiler/d' "$tmp")
else
    cp "$tmp" gui/ui_test_guide.h
fi
