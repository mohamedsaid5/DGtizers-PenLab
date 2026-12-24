#!/usr/bin/env bash
# Run from a local build environment on Linux to prepare Qt for cross compilation.
# The Qt distribution is used only if its digest matches the pinned release.
set -euo pipefail
dest="${1:-$HOME/.local/share/penlab-qtwin}"
url=https://download.qt.io/online/qtsdkrepository/windows_x86/desktop/qt5_5152/qt.qt5.5152.win64_mingw81/5.15.2-0-202011130602qtbase-Windows-Windows_10-Mingw-Windows-Windows_10-X86_64.7z
if [[ -e "$dest" ]]; then
    echo "Please select a new target directory. $dest already exists." >&2
    exit 2
fi
archive=$(mktemp)
trap 'rm -f -- "$archive"' EXIT
if [[ -n "${QTBASE_ARCHIVE:-}" ]]; then
    cp "$QTBASE_ARCHIVE" "$archive"
else
    curl --proto '=https' --proto-redir '=https' --fail --location --retry 2 "$url" -o "$archive"
fi
printf 'fc3c3b1e6ef10973fb0fc3dc0a8859f2db6abd43d328f0f60ac24d49fc18aab9  %s\n' "$archive" | sha256sum -c
mkdir -p "$dest"
"${SEVENZIP:-7z}" x -t7z "$archive" "-o$dest" >/dev/null
test -f "$dest/5.15.2/mingw81_64/bin/Qt5Core.dll"
printf 'export QTWIN=%q\n' "$(realpath "$dest/5.15.2/mingw81_64")"
