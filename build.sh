#!/usr/bin/env bash
set -eo pipefail
cd "$(dirname "$0")"
source toolchain.sh
python3 tools/backup.py
mkdir -p build
RC=${MINGW_RC:-x86_64-w64-mingw32-windres}
"$RC" --preprocessor=x86_64-w64-mingw32-cpp-posix version.rc -O coff -o build/version.o
for x in sensor driver qt-original/v18_visuals qt-original/v18_test_page main; do
    obj="build/${x##*/}.o"
    "$QCXX" "${QFLAGS[@]}" -DDRIVER_CHECK -c "$x.cpp" -o "$obj" &
    jobslist+=($!)
done
for job in "${jobslist[@]}"; do wait "$job"; done
qtwin build/{main,sensor,driver,version,v18_visuals,v18_test_page}.o -loleaut32 -o build/PenLab.exe
bash package.sh build/PenLab.exe
