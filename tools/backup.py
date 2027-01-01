"""Write a standalone, content-verified source archive. Never collect tokens, user data, .git, or build output."""
from hashlib import sha256
from pathlib import Path
from tempfile import NamedTemporaryFile
from zipfile import ZipFile, ZIP_DEFLATED
import sys
root=Path(__file__).resolve().parents[1]
dest=Path(sys.argv[1]) if len(sys.argv)>1 else root/'dist'/'PenLab-2.1.0-Beta-Source.zip'
dest.parent.mkdir(exist_ok=True,parents=True)
# Use the checked-in source inventory even when rebuilding from an extracted
# source ZIP without Git. Exclude private notes and scratch files by default.
inventory = {line.split("  ", 1)[1] for line in (root / "SOURCE.sha256").read_text().splitlines() if line}

files=[]
for p in root.rglob('*'):
    if not p.is_file() or p.is_symlink():continue
    rel=p.relative_to(root)
    if rel.as_posix() not in inventory:continue
    if any(x in rel.parts for x in ('build','dist','.git','__pycache__')):continue
    if len(rel.parts)>1 and rel.parts[0] not in ('docs','assets','IT','tests','tools','notices','packaging','gui','qt-original','original'):continue
    if p.name==".gitignore" or p.suffix.lower() in {'.otf','.ttf','.ui','.cpp','.h','.inc','.txt','.md','.sh','.rc','.nsi','.ico','.py','.sha256','.gpl3','.lgpl3','.qss','.csv','.ts','.qrc','.json','.png','.jpg'}:
        files.append(rel.as_posix())
if set(files) != inventory:
    raise SystemExit(f"Missing or unexpected source types: {sorted(inventory - set(files))}")
for needed in ('model_choice.inc','tests/selection.cpp','tests/release160.cpp','tests/pen_input.cpp','branding.h','experience.inc','tests/experience.cpp','tests/branding.cpp','tests/advanced_atomic.cpp','tests/usb_simple.cpp','usb_guide.h','advanced.inc','manual.inc','tests/release150.cpp','usb_flow.h','guided_steps.h','tests/release140.cpp','driver_pages.h','panel_check.h','tests/release130.cpp','studio.h','DESIGN.md','tools/mark.cpp','assets/studio.ico','assets/fonts/Inter-Regular.otf','assets/fonts/NotoSansArabic-Regular.ttf','xp_session.h','xp_sdk.h','tests/sdk_keys.cpp','notices/XPPen-SDK.txt','huion_extra.h','tests/huion_extra.cpp','HUION_EXTRA.md','MV_PANEL.md','SDK.md','WACOM_PANEL.md','XP_PANEL.md','HUION_PANEL.md','OEM.md','tests/oem.cpp','tests/wacom_panel.cpp','wacom_panel.h','tests/auto_keys.cpp','tests/catalog_matrix.cpp','tests/panel_stability.cpp','tools/coverage_report.py','canvas_input.h','display_guide.h','pen_layouts.h','tests/canvas_input.cpp','tests/coach_preview.cpp','tests/display_guide.cpp','shortcut_guard.h','tests/shortcut_guard.cpp','widgets.h','artwork.h','presence.h','tests/presence.cpp','tests/photos.cpp','tests/performance.cpp','tests/visual_audit.cpp','tests/visual_audit.sh','tools/review.py','main.cpp','sensor.cpp','sensor_win.inc','driver.cpp','wintab.h','tools/backup.py','assets/specs.json','core.h','packaging/penlab.nsi','assets/data/models.json','build.sh',
               'graph.h','guided.inc','interface.h','gui/test_guide.ui','gui/ui_test_guide.h','classic-page.inc','qt-original/v18_test_page.cpp','qt-original/v18_visuals.cpp',
               'gui/penlab18_text.h','original/catalog18.h','original/ink.h','tests/physical.cpp','README-AR.md',
               'driver_hints.h','continuity.h','continuity_view.h','tests/dropouts.cpp','tests/long_watch.cpp','long_watch.h',
               'coach.h','pad_win.inc','pad_packets.h','pen_history.h','usb_check.h','usb_monitor.h','PAD.md',
               'tests/coaching.cpp','tests/pad.cpp','tests/usb_check.cpp','tests/usb_monitor.cpp',
               'start.inc','pages.inc','reports.inc','surface.h','tests/workflow.cpp','tests/lab.inc','penlab.ico','surface_guides.h','tests/canvas.cpp','tests/interaction.cpp','tests/tests_reports.cpp','tests/steps.cpp','tools/compile-ui.sh'):
    assert needed in files,needed
assert len([s for s in files if s.endswith('.jpg') and not s.startswith('assets/gallery/')])==463
assert 'photo_browser.h' in files and "assets/gallery/catalog.json" in files and "assets/gallery/hd.json" in files
assert len([s for s in files if s.startswith('assets/gallery/') and s.endswith('.jpg')])>=311
hashes=[]
with NamedTemporaryFile(dir=dest.parent,delete=False) as tmp:
    name=Path(tmp.name)
try:
    with ZipFile(name,'w',compression=ZIP_DEFLATED) as z:
        for f in sorted(files):
            content=(root/f).read_bytes()
            z.writestr(f,content)
            hashes.append(sha256(content).hexdigest()+'  '+f)
        z.writestr('SOURCE.sha256','\n'.join(hashes)+'\n')
    with ZipFile(name) as z:
        assert not z.testzip()
        for line in hashes:
            digest,f=line.split('  ',1)
            assert sha256(z.read(f)).hexdigest()==digest
    name.replace(dest)
finally:
    name.unlink(missing_ok=True)
print(len(files),'verified source and resource files',dest)
