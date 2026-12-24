"""Extract numeric tablet facts from an existing OpenTabletDriver source snapshot.
Usage: python3 sensor_profiles.py /path/to/OpenTabletDriver
Offline check: python3 sensor_profiles.py --check
Pinned release snapshot 1cad28e3f6bc1616d4f01fbea127b105cddc0bbe.
No executable content, initialization requests, output reports or firmware are imported.
"""
from pathlib import Path
import sys, re, json
if len(sys.argv) != 2:
    raise SystemExit(__doc__)
check_only = sys.argv[1] == '--check'
here = Path(__file__).resolve().parent.parent
path = here/'sensor_profiles.inc'
asset = here/'assets'/'profiles.json'
v18 = json.loads(asset.read_text(encoding='utf-8-sig'))
root = Path(sys.argv[1])/'OpenTabletDriver.Configurations/Configurations'
if not check_only and not root.is_dir():
    raise SystemExit(f'Missing configuration directory: {root}')
kinds = {
    'XP_Pen':'XP', 'XP_PenOffsetPressure':'XPShift','XP_PenGen2':'XP16','XP_PenOffsetAux':'XPOld',
    'UCLogicV1':'OldHu','UCLogic':'Hu','UCLogicTilt':'HuTilt','Inspiroy':'HuTilt',
    'Giano':'Giano','VeikkA15':'VKShort','VeikkV1':'VKShort','Veikk':'VK','VeikkTilt':'VKTilt',
    'SkipByteTablet':'VKShort', 'IntuosV2':'Wac', 'WacomDriverIntuosV2':'WacOffset'
}
records=set()
if check_only:
    for line in path.read_text(encoding='utf-8').splitlines():
        if line.startswith('//'):
            continue
        m = re.fullmatch(r'\{L"([^"]+)", (\d+), L"([^"]*)", L"([^"]+)", Proto::(\w+), (\d+),(\d+),(\d+),(\d+)\},', line)
        if not m:
            raise ValueError(f'Unrecognized table row: {line}')
        records.add((m[1], int(m[2]), m[3], m[4], m[5], *map(int, m.groups()[5:])))
for company in ([] if check_only else ['Huion', 'UGEE', 'XP-Pen','VEIKK','Wacom']):
 for f in sorted((root/company).glob('*.json')):
    js=json.loads(f.read_text(encoding='utf-8-sig'))
    sp=js['Specifications']
    for d in js['DigitizerIdentifiers']:
        parser=d.get('ReportParser','').split('.')[-1].split('ReportParser')[0]
        proto=kinds.get(parser)
        n=d.get('InputReportLength',0)
        if company=='Wacom' and proto not in ('Wac','WacOffset'):continue
        if not proto or n<8: continue
        ids=d.get('DeviceStrings',{})
        matcher=['']
        if company=='Huion':
            fw=ids.get('201','')
            m=re.fullmatch(r'HUION_(.*)_\\d\{6\}\$',fw)
            if not m: continue
            pieces=re.fullmatch(r'([A-Za-z0-9]*)\((?:\?:)?(.+)\)',m[1])
            matcher=[pieces[1]+part for part in pieces[2].split('|')] if pieces else [m[1]]
            assert all(re.fullmatch('[a-zA-Z0-9]+',x) for x in matcher)
        elif company=='VEIKK' and ids:
            matcher=[ids['23'].strip('^$')]
        elif ids:
            continue
        for mark in matcher:
            key='%04X:%04X'%(d['VendorID'],d['ProductID'])
            title=js['Name'].replace(' (Variant 2)','')
            if company=='VEIKK' and key=='2FEB:0009' and not mark: continue
            record=(key,n,mark.upper(),title,proto,sp['Digitizer']['MaxX'],sp['Digitizer']['MaxY'],sp['Pen']['MaxPressure'],sp.get('AuxiliaryButtons',{}).get('ButtonCount',0))
            records.add(record)
if len(records) != 217:
    raise ValueError(f'Expected 217 profiles from the pinned snapshot, got {len(records)}')
print(len(records),'profiles')
# Verify v18 bounds before replacing either table.
for brand,vid in (('huion',0x256c),('xp',0x28bd)):
    for item in v18[brand]:
        key='%04X:%04X'%(vid,item['pid'])
        mark=item.get('firmware','').upper()
        matching=[r for r in records if r[0]==key and r[2]==mark and r[1]==item.get('length',r[1])]
        if not any(r[5:8]==(item['maxX'],item['maxY'],item['maxPressure']) for r in matching):
            raise ValueError(f'Cannot verify {item}')
profiles = ['// Numeric profile facts • see tools/sensor_profiles.py and SENSOR.md']
for v in sorted(records):
    profiles.append('{L"%s", %d, L"%s", L"%s", Proto::%s, %d,%d,%d,%d},'%v)
controls = ['// Generated from assets/profiles.json, controls']
for d in v18['controls']:
    key='%04X:%04X'%(d['vid'],d['pid'])
    mark=d.get('firmware','').upper()
    controls.append('{L"%s", %d,L"%s",%d,%d,%d},'%(key,d['length'],mark,d['keys'],d['dials'],d['index']))
if len(controls) != 57:
    raise ValueError('Expected 56 v18 control layouts')
for out, lines in [(path, profiles), (here/'sensor_controls.inc', controls)]:
    if check_only:
        if out.read_text(encoding='utf-8').splitlines() != lines:
            raise ValueError(f'Inconsistent file {out.name}')
    else:
        out.write_text('\n'.join(lines)+'\n', encoding='utf-8')
print('Confirmed the recovered bounds for',len(v18['huion'])+len(v18['xp']),'profiles and',len(controls)-1,'control layouts')
