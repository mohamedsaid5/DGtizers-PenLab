#!/usr/bin/env bash
# Package a freshly built Windows Qt application. Requires bash, python3 and NSIS 3.11.
set -euo pipefail
app=$(realpath "${1:?Pass the path to the compiled PenLab.exe}")
cd "$(dirname "$0")"
source ./toolchain.sh
out="${PENLAB_DIST:-$PWD/dist}"
mkdir -p "$out"
out=$(realpath "$out")
work=$(mktemp -d)
trap 'rm -rf -- "$work"' EXIT
stage="$work/stage"
x86_64-w64-mingw32-objdump -f "$app" | grep -q 'file format pei-x86-64'
qtstage "$stage"
xp_dll="$PENLAB_XPPEN_DLL"
echo "748bbf518ab2929f479386316d145b617cc15f6198f78ddedabf287681e6f9e6  $xp_dll" | sha256sum --quiet -c -
mkdir -p "$stage/sdk"
cp "$xp_dll" "$stage/sdk/libSign.dll"
cp "$app" "$stage/PenLab.exe"
cp -R assets notices "$stage/"
if [[ -d IT ]]; then cp -R IT "$stage/"; fi
printf 'DGtizers.PenLab.Beta1\r\n' > "$stage/penlab-beta.marker"
python3 - "$stage" > "$work/delete.nsh" <<'PY'
import pathlib,re,sys
root=pathlib.Path(sys.argv[1])
dirs=[]
for path in sorted(root.rglob('*')):
    rel=path.relative_to(root)
    if path.is_symlink() or not re.fullmatch(r'[A-Za-z0-9 _./+()-]+',str(rel)):
        raise ValueError(f"Unexpected staging path {rel}")
    if path.is_dir():
        dirs.append(rel)
        continue
    if not path.is_file():
        raise ValueError(f"Unsupported item {rel}")
    if rel.parts[0] in ('IT','assets','notices') and path.suffix.lower() not in ('.otf','.ttf','.txt','.md','.json','.ico','.png','.jpg','.jpeg','.lgpl3','.gpl3','.csv','.qss'):
        raise ValueError(f"Unexpected content type {rel}")
    print(f'Delete "$9\\{rel.as_posix().replace("/", chr(92))}"')
for rel in reversed(dirs):
    print(f'RMDir "$9\\{rel.as_posix().replace("/", chr(92))}"')
PY
for mode in setup portable; do
    extra=()
    name=PenLab-Setup-1.1.0-Beta.exe
    if [[ "$mode" == portable ]]; then
        extra=(-DPORTABLE)
        name=PenLab-1.1.0-Beta.exe
    fi
    makensis -NOCD -V2 "-DSTAGE=$stage" "-DMANIFEST=$work/delete.nsh" "-DOUTPUT=$work/$name" "${extra[@]}" packaging/penlab.nsi
done
for name in PenLab-Setup-1.1.0-Beta.exe PenLab-1.1.0-Beta.exe; do
    cp "$work/$name" "$out/"
    sha256sum "$out/$name"
done
