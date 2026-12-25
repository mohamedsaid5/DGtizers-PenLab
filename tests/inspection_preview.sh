#!/usr/bin/env bash
# UI_SHOTS=/tmp/penlab-preview bash tests/inspection_preview.sh
# Requires the Linux Qt test dependencies. Defaults to the offscreen plugin.
set -eo pipefail
cd "$(dirname "$0")/.."
source linuxenv.sh
dir=$(mktemp -d)
trap 'rm -rf -- "$dir"' EXIT
export UI_SHOTS="${UI_SHOTS:?Set UI_SHOTS to an output directory for screenshots}"
export XDG_RUNTIME_DIR="$dir" HOME="$dir" XDG_DATA_HOME="$dir/data"
qtlinux -DDRIVER_CHECK tests/inspection_preview.cpp sensor.cpp driver.cpp \
    qt-original/v18_visuals.cpp qt-original/v18_test_page.cpp -o "$dir/audit"
"$dir/audit"
