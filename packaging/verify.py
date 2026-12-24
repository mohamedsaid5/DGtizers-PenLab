"""Check the unsigned release payload offline. Requires pefile and 7-Zip."""
from pathlib import Path
from tempfile import TemporaryDirectory
from hashlib import sha256
import pefile
import shutil
import subprocess
import sys

def symbols(root):
    files={path.name.casefold(): pefile.PE(str(path),fast_load=True,max_symbol_exports=65535) for path in root.rglob("*") if path.suffix.casefold() in (".dll",".exe")}
    exported={}
    for name,pe in files.items():
        assert pe.FILE_HEADER.Machine==0x8664, name
        pe.parse_data_directories(directories=[0,1,13])
        exported[name]={e.name or e.ordinal for e in getattr(getattr(pe,"DIRECTORY_ENTRY_EXPORT",None),"symbols",[])}
    oslibs=set()
    for name,pe in files.items():
        for entry in getattr(pe,'DIRECTORY_ENTRY_IMPORT',[])+getattr(pe,'DIRECTORY_ENTRY_DELAY_IMPORT',[]):
            dep=entry.dll.decode().casefold()
            if dep in files:
                missing={i.name or i.ordinal for i in entry.imports}-exported[dep]
                assert not missing, (name,dep,missing)
            else:
                assert not dep.startswith(("qt5","libstdc","libgcc","libwinpthread")), (name,dep)
                oslibs.add(dep)
    print(len(files),"Windows x64 binaries, packaged symbols resolved")
    print("External system libraries",', '.join(sorted(oslibs)))

def packaged(archive,dest):
    seven=shutil.which('7z') or shutil.which('7zz') or "7z"
    output=subprocess.check_output([seven,'l',str(archive)],text=True)
    assert 'Method = Copy' in output and '64-bit = +' in output
    subprocess.run([seven,'x','-y','-o'+str(dest),str(archive)],check=True,stdout=subprocess.DEVNULL)
    app,=dest.rglob("PenLab.exe")
    root=app.parent
    assert (root/'platforms/qwindows.dll').exists()
    assert (root/'imageformats/qjpeg.dll').exists()
    if "Setup" not in archive.name:
        symbols(root)
    return {p.relative_to(root).as_posix():sha256(p.read_bytes()).hexdigest() for p in root.rglob('*') if p.is_file()}

if __name__=="__main__":
    folder=Path(sys.argv[1]) if len(sys.argv)>1 else Path("dist")
    with TemporaryDirectory() as temp:
        first=packaged(folder/'PenLab-1-Beta-Interactive.exe',Path(temp)/'portable')
        second=packaged(folder/'PenLab-Setup-1-Beta-Interactive.exe',Path(temp)/'installer')
        assert first==second,(first.keys()^second.keys())
        if len(sys.argv)>2:
            assert first["PenLab.exe"]==sha256(Path(sys.argv[2]).read_bytes()).hexdigest()
        print(len(first),"identical files in Setup and portable")
