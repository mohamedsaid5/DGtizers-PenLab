#!/usr/bin/env bash
set -eo pipefail
cd "$(dirname "$0")"
source linuxenv.sh
bash tools/compile-ui.sh --check
python3 -B gui/test_header.py
python3 -B tools/sensor_profiles.py --check
python3 -B tools/test_recovery.py --images "$@"
dir=$(mktemp -d)
trap 'rm -rf -- "$dir"' EXIT
export QT_QPA_PLATFORM=offscreen
export XDG_RUNTIME_DIR="$dir"
export LAB_SHOTS="${LAB_SHOTS:-$dir}"
export REPORT_SHOTS="${REPORT_SHOTS:-$LAB_SHOTS}"
mkdir -p "$LAB_SHOTS" "$REPORT_SHOTS"
jobslist=()
wait_for_group() {
    local job
    for job in "${jobslist[@]}";do wait "$job";done
    jobslist=()
}
for test in sensor wintab presence; do
  g++ -std=c++17 -Wall -Wextra -O2 sensor.cpp "tests/$test.cpp" -o "$dir/$test" &
  jobslist+=($!)
done
wait_for_group
"$dir/sensor"
"$dir/wintab"
"$dir/presence"
objs=()
for f in sensor driver qt-original/v18_visuals qt-original/v18_test_page; do
  obj="$dir/$(basename "$f").o"
  "$QCXX" "${QFLAGS[@]}" -DDRIVER_CHECK -c "$f.cpp" -o "$obj" &
  jobslist+=($!)
  objs+=("$obj")
done
wait_for_group
for test in physical canvas steps photos; do
  qtlinux tests/$test.cpp -o "$dir/$test" &
  jobslist+=($!)
done
wait_for_group
for test in physical canvas steps photos;do timeout 90 "$dir/$test";done
QT_SCALE_FACTOR=1.5 timeout 90 "$dir/canvas"
qtlinux qt-original/test_visuals.cpp "$dir/v18_visuals.o" -o "$dir/visuals" &
jobslist+=($!)
qtlinux qt-original/test_page.cpp "$dir/v18_visuals.o" "$dir/v18_test_page.o" -o "$dir/page" &
jobslist+=($!)
wait_for_group
timeout 90 "$dir/visuals"
timeout 90 "$dir/page"
# These executables exercise the real Qt controls with synthetic sensors in an isolated data directory.
for test in workflow tests_reports interaction performance; do
  qtlinux -DDRIVER_CHECK "tests/$test.cpp" "${objs[@]}" -o "$dir/$test" &
  jobslist+=($!)
done
qtlinux -DTEST_LAB -DDRIVER_CHECK main.cpp "${objs[@]}" -o "$dir/uitest" &
jobslist+=($!)
wait_for_group
for test in workflow tests_reports interaction performance uitest; do timeout 90 "$dir/$test";done
