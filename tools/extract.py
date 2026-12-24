"""Read-only recovery of the data-only Qt tree from the verified PenLab 18 Setup or portable release.
No executable code or updater payloads are loaded. Requires only Python 3.
Usage: python tools/extract.py /path/to/PenLab-18.exe [output_assets_folder]
"""
import hashlib, json, re, struct, sys
from pathlib import Path
from collections import Counter

def recover(src, out):
    data=src.read_bytes()
    if hashlib.sha256(data).hexdigest()=='6cd4b4fb3d26e89ad3af315c0823eea539dcfe0d5d4564b69ba3857767c87eee':
        # The two official release payloads use the same relative resource order.
        # Read the tables only. No Windows code is executed or written to disk.
        data=memoryview(data)[321144:].tobytes()
        assert hashlib.sha256(data[184520:184520+611328]).hexdigest()=='76d7d541afdf23c49d845d9f80602cd518a5c7540d4946a78cfdb4473cd0f18f'
    elif hashlib.sha256(data).hexdigest()!='bb982db661a494af50454ac4443d81ff725cfd031273561123fbc712d2aeb21d':
        raise ValueError('Expected the exact PenLab 18 Setup or portable build')
    namesBase=40036488
    tree=40046810
    start=20318128
    stats=Counter()
    for i in range(2,469):
        pos=tree+i*22
        no,flags,region,off=struct.unpack_from('>IHII',data,pos)
        if flags or region!=1:raise ValueError('Unexpected resource flags')
        np=namesBase+no
        nchars,=struct.unpack_from('>H',data,np)
        key=data[np+6:np+6+nchars*2].decode('utf-16-be')
        if not re.fullmatch(r'(?:map|pen)?\d+\.jpg|models\.json|coords\.json|libwacom\.txt|brand\.png',key):
            raise ValueError(key)
        f=start+off
        length,=struct.unpack_from('>I',data,f)
        val=data[f+4:f+4+length]
        dst=out/('data' if i>=230 else '')/key
        if key.endswith('.json'):json.loads(val)
        if key.endswith('.jpg') and (not val.startswith(b'\xff\xd8') or not val.endswith(b'\xff\xd9')):
            raise ValueError(key)
        dst.parent.mkdir(exist_ok=True,parents=True)
        dst.write_bytes(val)
        stats[re.sub(r'\d+','',key)]+=1
    print(stats)
    recover_specs(data,out)
    for filename,ranges in [('base.qss',[(579345,581023),(581057,581561)]),('dark.qss',[(581561,582678)])]:
        styles=[]
        for lo,hi in ranges:
            for rule in data[lo:hi].split(b'\0'):
                if rule.strip():
                    value=rule.decode('ascii').strip()
                    if not value.endswith('}') or '{' not in value:raise ValueError(value)
                    styles.append(value)
        (out/filename).write_text('\n'.join(styles)+'\n',encoding='utf-8')
def recover_specs(data,out):
    """Read constant catalog tables from the legacy tablet application.
    Offsets are only valid for the build checked by the caller."""
    count=238
    def table(at,n):
        return struct.unpack_from('<%di'%n,data,at)
    def string(offset):
        end=data.index(b'\0',offset,offset+512)
        return data[offset:end].decode('utf-8')
    def text_for_row(ref):
        # Linked constant table slots are relative to the text section.
        if data[ref:ref+3]!=b'\x48\x8d\x15':
            raise ValueError('Unknown text slot %d'%ref)
        return string(ref+7+table(ref+3,1)[0]-5632)
    links={21:191403,33:191864,74:192256,79:191525,80:191568,84:191462}
    links.update({i:192232 for i in (91,92,94,96,97,98,99)})
    links.update({i:191544 for i in (100,101,102,103,105,106)})
    links.update({idx:554052+rel for idx,rel in enumerate(table(548420,124),114) if rel!=-362556})
    details={idx:558732+rel for idx,rel in enumerate(table(553100,230)) if rel!=-366412}
    if len(links)!=60:raise ValueError('Source count')
    spec=[]
    for i,(levels,display) in enumerate(zip(table(601064,count),table(600104,count))):
        source=text_for_row(links[i]) if i in links else ''
        detail=text_for_row(details[i]) if i in details else ''
        if source and not source.startswith('https://'):raise ValueError('Unexpected source format')
        if levels not in (512,1024,2048,4096,8192,16384,0) or display not in (-1,0,1):raise ValueError(i)
        note=''
        if i in (134,150,227,84): note='Multiple revisions. Check the revision and HID range.'
        if i in (225,226): note='Legacy 14-key edition. Check model number.'
        if i in (214,215): note='Requires a compatible TCL pen and a Windows pen input source.'
        if i==21: note='Pressure differs by version. Check the exact model.'
        spec.append(dict(levels=levels,display=display,source=source,detail=detail,revision=i in (21,84,134,150,225,226,227),note=note))
    huion=[]
    xp=[]
    controls=[]
    for p in range(588136,590896,40):
        pid,_,ptr,index,fmt,mx,my,press,k=struct.unpack_from('<iiQ6i',data,p)
        fw=string(ptr-0x14005a000+544456)
        huion.append(dict(pid=pid,index=index,format=fmt,maxX=mx,maxY=my,maxPressure=press,keys=k,firmware=fw))
    for p in range(590920,591420,20):
        pid,len_,mx,my,press=table(p,5)
        xp.append(dict(pid=pid,length=len_,maxX=mx,maxY=my,maxPressure=press))
    for p in range(591432,592552,20):
        pid,len_,keys,dials,index,s=struct.unpack_from('<HBBii8s',data,p)
        fw=s.split(b'\0')[0].decode('ascii')
        controls.append(dict(vid=0x256c if fw else 0x28bd,pid=pid,length=len_,keys=keys,dials=dials,index=index,firmware=fw))
    profiles=dict(huion=huion,xp=xp,controls=controls)
    for kind,items in profiles.items():print(kind,len(items))
    print('profiles',len(set(d['index'] for d in huion)))
    print('references',len(links),'nonempty details',len(details),'levels',Counter(e['levels'] for e in spec))
    for name,values in (('specs',spec),('profiles',profiles)):
        (out/(name+'.json')).write_text(json.dumps(values,ensure_ascii=False,indent=2)+'\n',encoding='utf-8')

if __name__=='__main__':
    recover(Path(sys.argv[1]),Path(sys.argv[2]) if len(sys.argv)>2 else Path(__file__).resolve().parents[1]/'assets')
