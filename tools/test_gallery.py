"""Check the offline photo references against the desktop catalog and the bundled files."""
from pathlib import Path
import json
from PIL import Image

root = Path(__file__).resolve().parents[1]/'assets'
gallery = root/'gallery'
read = lambda p: json.loads(p.read_text(encoding='utf-8'))
data = read(gallery/'catalog.json')
models = read(root/'data/models.json')
pens,devices = data['pens'],data['devices']
assert len(pens)==105 and len(devices)==370 and len(models)==238
assert sum(bool(item['photos']) for item in devices)==366
assert len(data['desktop'])==227
assert all(item['photos'] and item['en'] and item['ar'] for item in pens)
assert len({(p['brand'],p['name']) for p in pens})==105
assert sum(len(d['links']) for d in devices)==602
seen=set()
for d in devices:
    for link in d['links']:
        assert 0<=link['pen']<len(pens)
        assert pens[link['pen']]['brand']==d['brand']
        seen.add(link['pen'])
assert len(seen)==105
for k,idx in data['desktop'].items():
    assert 0<=int(k)<len(models) and 0<=idx<len(devices)
assert not {'79','199','200','225','230','232','233','234','235','236','237'}.intersection(data['desktop'])
assert devices[data['desktop']['0']]['name']=='Star G960S Plus'
assert devices[data['desktop']['81']]['name']=='Star G960S'
assert devices[data['desktop']['134']]['name']=='WH1409 (2048)'
assert devices[data['desktop']['150']]['name']=='H610 Pro (2048)'
photos={i for row in pens+devices for i in row['photos']}
assert len(photos)==486
present={'catalog.json','hd.json'}
sizes={}
for i in sorted(photos):
    folder = root/'data' if i<238 else gallery
    if i>=238:present.add(str(i)+'.jpg')
    with Image.open(folder/(str(i)+'.jpg')) as picture:
        picture.load()
        assert picture.format=='JPEG' and max(picture.size)<=4096
        sizes[i]=max(picture.size)
assert sum(sizes[p['photos'][0]]>=1000 for p in pens)>=103
assert sizes[1842]==1442
hd=read(gallery/'hd.json')
for k,row in hd.items():
    assert models[int(k)][0]==row['name'] and row['file'] in (f'hd-{k}.jpg',f'hd-{k}.png')
    assert row['source'].startswith('https://dgtizers.eg/') and row['image'].startswith('https://dgtizers.eg/image/')
    present.add(row['file'])
    with Image.open(gallery/row['file']) as image:
        image.load()
        assert image.format in ('JPEG','PNG') and min(image.size)>=1000
assert present=={p.name for p in gallery.iterdir()}
print('Verified',len(hd),'HD photos, 486 Match photos, 105 pen entries and 602 links.')
