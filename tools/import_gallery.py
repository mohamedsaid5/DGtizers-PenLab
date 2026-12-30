"""Refresh offline photos from a local PenLab Match 1.2.1 checkout. No network needed."""
import json
import re
import shutil
import sys
from collections import defaultdict
from pathlib import Path

assets = Path(__file__).resolve().parents[1] / 'assets'
out = assets / 'gallery'
web = Path(sys.argv[1]) / 'web'
read = lambda p: json.loads(p.read_text(encoding='utf-8'))
models = read(assets / 'data/models.json')
pairs = read(web / 'catalog.json')
guide = read(web / 'guide.json')
out.mkdir(exist_ok=True)
photos = set()
devices = []
pens = []
by_device = {}
by_pen = {}
names = defaultdict(set)

def token(name):
    return re.sub('[^A-Z0-9]', '', name.upper().replace('+', 'PLUS'))

def localized(row, prefix):
    return dict(ar=row[prefix], en=row[prefix+'En'])

def register(lookup, table, row, kind):
    brand, name = row['brand'], row[kind]
    key = (brand, name)
    if key not in lookup:
        lookup[key] = len(table)
        pic = row.get('photo' if kind == 'device' else 'penPhoto')
        entry = dict(brand=brand, name=name, code=row.get('code' if kind=='device' else 'penCode',''),
                     aliases=row.get('aliases' if kind=='device' else 'penAliases',[]),
                     photos=[] if pic is None else [pic])
        if pic is not None:
            photos.add(pic)
        if kind == 'device':
            entry['links'] = []
            for a in [brand+name, brand+entry['code'], *entry['aliases']]:
                names[token(a)].add(lookup[key])
        table.append(entry)
    return lookup[key]

for row in pairs:
    d = register(by_device,devices,row,'device')
    p = register(by_pen,pens,row,'pen')
    devices[d]['links'].append(dict(pen=p,seller=bool(row.get('seller')),**localized(row,'note')))
for entry in guide['cues']:
    pen = pens[by_pen[entry['brand'],entry['pen']]]
    pen.update(ar=entry['ar'],en=entry['en'])
for view in guide['photos']:
    pen = pens[by_pen[view['brand'],view['pen']]]
    pen['photos'].append(view['id'])
    photos.add(view['id'])
for photo in sorted(photos):
    src = web / 'images' / f'{photo}.jpg'
    if photo < len(models):
        assert src.read_bytes()==(assets/'data'/src.name).read_bytes()
    else:
        shutil.copyfile(src,out/src.name)

# A name match alone is insufficient when the desktop code differs from the
# published revision. Do not infer a pen from USB IDs or similar model numbers.
rows = {}
for i,(title, code, *rest) in enumerate(models):
    found = names.get(token(title),set())
    if len(found)==1 and i not in (199,200,225):
        rows[str(i)] = next(iter(found))
for i,brand,name in [(11,'VEIKK','VK640'),(134,'Huion','WH1409 (2048)'),(150,'Huion','H610 Pro (2048)')]:
    rows[str(i)] = by_device[brand,name]
assert len(devices)==370 and len(pens)==105 and len(photos)==486 and len(rows)==227
assert all(p.get('en') and p.get('ar') and p['photos'] for p in pens)
index = dict(version='1.2.1',desktop=rows,devices=devices,pens=pens)
(out/'catalog.json').write_text(json.dumps(index,ensure_ascii=False,indent=2)+'\n',encoding='utf-8')
print(len(photos),'photos,',len(rows),'desktop links,',len(pairs),'pairings,',len(list(out.glob('*.jpg'))),'extra JPEGs')
