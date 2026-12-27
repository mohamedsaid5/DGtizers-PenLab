"""Assemble the captured Qt frames and photo sheets into a local, offline review album."""
import json
from pathlib import Path
import sys
from zipfile import ZipFile, ZIP_STORED
source, photos, out = map(Path, sys.argv[1:])
entries = {}
for mode in ('ar-dark', 'ar-light', 'en-dark', 'en-light'):
    frames = sorted((source / mode).glob('*.png'))
    assert len([x for x in frames if x.stem.startswith('task-')]) == 17
    assert len([x for x in frames if x.stem.startswith('dropdown-')]) == 7
    assert len([x for x in frames if not x.stem.startswith('sheet-')]) == 62
    for frame in frames:
        entries[mode + '/' + frame.name] = frame
for photo in sorted(photos.glob('*.png')):
    entries['devices/'+photo.name] = photo
assert len(entries) == 296
html = """<!doctype html><html lang="ar" dir="rtl"><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>PenLab · 1.5.0 Beta</title>
<style>
*{box-sizing:border-box}body{margin:0;background:#101114;color:#f7f8f8;font:16px/1.6 system-ui,sans-serif}
header{position:sticky;top:0;background:#101114f5;padding:18px 4vw;border-bottom:1px solid #303138}
h1{font-size:22px;margin:0;color:#aeb5ff}p{margin:4px 0 12px;color:#a6a8b5}
select,input{margin:2px;padding:9px 12px;border-radius:9px;color:inherit;background:#222329;border:1px solid #42434e;font:inherit}
main{padding:22px 4vw;display:grid;grid-template-columns:repeat(auto-fit,minmax(min(400px,100%),1fr));gap:20px}
a{color:inherit;text-decoration:none;font-weight:600;text-align:center;background:#1a1b20;padding:10px;border:1px solid #303138;border-radius:14px}a:hover,a:focus{border-color:#aeb5ff}
img{object-fit:contain;width:100%;aspect-ratio:1.72;display:block;margin-bottom:6px}
</style><header><h1>PenLab · 1.5.0 Beta</h1>
<p>لقطات من واجهة البرنامج ببيانات محاكاة. اضغط على أي صورة لفتحها بحجمها الكامل.</p>
<select aria-label="المجموعة" id="mode"><option value="ar-dark">عربي داكن</option><option value="ar-light">عربي فاتح</option><option value="en-dark">English dark</option><option value="en-light">English light</option><option value="devices">صور الأجهزة والخرائط</option></select>
<input type="search" placeholder="ابحث باسم اللقطة" aria-label="بحث" id="search">
<span id="count"></span></header><main></main>
<script>
const files=FILES,mode=document.querySelector('#mode'),q=document.querySelector('#search'),grid=document.querySelector('main');
function draw(){
 grid.replaceChildren();
 for(const f of files){
  const [group,name]=f.split('/');
  if(group!==mode.value||!name.includes(q.value.trim().toLowerCase().replaceAll(' ','-')))continue;
  let a=document.createElement('a'),img=new Image();
  a.href=f;a.target='_blank';a.rel='noopener';a.dir='ltr';img.loading='lazy';img.src=f;
  img.alt=name.slice(0,-4).replaceAll('-',' ');a.append(img,img.alt);grid.append(a)
 }
 document.querySelector('#count').textContent=grid.children.length+' صورة';
}
mode.onchange=q.oninput=draw;draw();
</script></html>"""
out.parent.mkdir(parents=True,exist_ok=True)
with ZipFile(out,'w',ZIP_STORED) as archive:
    archive.writestr('index.html',html.replace('FILES',json.dumps(list(entries))))
    for name, file in entries.items():
        archive.write(file,name)
with ZipFile(out) as archive:
    assert not archive.testzip()
print(len(entries), "PNG files and an offline index", out)
