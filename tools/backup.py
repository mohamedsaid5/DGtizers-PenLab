"""Write a standalone, content-verified source archive. Never collect tokens, user data, .git, or build output."""
from hashlib import sha256
from pathlib import Path
from tempfile import NamedTemporaryFile
from zipfile import ZipFile, ZIP_DEFLATED
import sys
root=Path(__file__).resolve().parents[1]
dest=Path(sys.argv[1]) if len(sys.argv)>1 else root/'dist'/'PenLab-1-Beta-5-Source.zip'
dest.parent.mkdir(exist_ok=True,parents=True)
files=[]
for p in root.rglob('*'):
    if not p.is_file() or p.is_symlink():continue
    rel=p.relative_to(root)
    if rel.as_posix()=="SOURCE.sha256":continue
    if any(x in rel.parts for x in ('build','dist','.git','__pycache__')):continue
    if len(rel.parts)>1 and rel.parts[0] not in ('assets','IT','tests','tools','notices','packaging','gui','qt-original','original'):continue
    if p.name==".gitignore" or p.suffix.lower() in {'.ui','.cpp','.h','.inc','.txt','.md','.sh','.rc','.nsi','.ico','.py','.sha256','.gpl3','.lgpl3','.qss','.csv','.ts','.qrc','.json','.png','.jpg'}:
        files.append(rel.as_posix())
for needed in ('widgets.h','artwork.h','presence.h','tests/presence.cpp','tests/photos.cpp','tests/performance.cpp','tests/visual_audit.cpp','tests/visual_audit.sh','tools/review.py','main.cpp','sensor.cpp','sensor_win.inc','driver.cpp','wintab.h','tools/backup.py','assets/specs.json','core.h','packaging/penlab.nsi','assets/data/models.json','build.sh',
               'graph.h','guided.inc','interface.h','gui/test_guide.ui','gui/ui_test_guide.h','classic-page.inc','qt-original/v18_test_page.cpp','qt-original/v18_visuals.cpp',
               'gui/penlab18_text.h','original/catalog18.h','original/ink.h','tests/physical.cpp','README-AR.md',
               'start.inc','pages.inc','reports.inc','surface.h','tests/workflow.cpp','tests/lab.inc','penlab.ico','surface_guides.h','tests/canvas.cpp','tests/interaction.cpp','tests/tests_reports.cpp','tests/steps.cpp','tools/compile-ui.sh'):
    assert needed in files,needed
assert len([s for s in files if s.endswith('.jpg')])==463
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
