"""Check the unsigned release payload offline. Requires pefile and 7-Zip."""
from pathlib import Path
from tempfile import TemporaryDirectory
from hashlib import sha256
import pefile
import shutil
import subprocess
import sys

def release_version(executable):
    with pefile.PE(str(executable), fast_load=True) as pe:
        pe.parse_data_directories(directories=[pefile.DIRECTORY_ENTRY['IMAGE_DIRECTORY_ENTRY_RESOURCE']])
        info, = pe.VS_FIXEDFILEINFO
        version = (info.FileVersionMS >> 16, info.FileVersionMS & 65535,
                   info.FileVersionLS >> 16, info.FileVersionLS & 65535)
        assert version == (1, 6, 1, 0), (executable.name, version)

def symbols(root):
    files={path.name.casefold(): pefile.PE(str(path),fast_load=True,max_symbol_exports=65535) for path in root.rglob("*") if path.suffix.casefold() in (".dll",".exe")}
    exported={}
    for name,pe in files.items():
        assert pe.FILE_HEADER.Machine==0x8664, name
        pe.parse_data_directories(directories=[0,1,13])
        exported[name]={e.name or e.ordinal for e in getattr(getattr(pe,"DIRECTORY_ENTRY_EXPORT",None),"symbols",[])}
    assert "libsign.dll" not in files, "This build uses passive controls only"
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
    # No script payload or PowerShell entry point in either distribution.
    for p in dest.rglob("*"):
        assert p.suffix.lower() not in {".ps1",".psm1",".psd1",".bat",".cmd",".vbs"}, p
    for binary in (app,archive):
        data=binary.read_bytes().lower()
        for marker in ("powershell.exe","pwsh.exe","-encodedcommand"):
            assert all(marker.encode(enc) not in data for enc in ("utf-8","utf-16-le")),binary.name
    release_version(archive)
    release_version(app)
    root=app.parent
    assert (root/'penlab-beta.marker').read_bytes()==b'PenLab.Beta1\r\n'
    assert all((root/'IT'/f'Drivers-{lang}.txt').is_file() for lang in ('EN','AR'))
    assert (root/'platforms/qwindows.dll').exists()
    assert (root/'imageformats/qjpeg.dll').exists()
    for face in ("Inter-Regular.otf","Inter-SemiBold.otf","Inter-Bold.otf","Inter-Medium.otf","NotoSansArabic-Regular.ttf","NotoSansArabic-Bold.ttf"):
        assert (root/"assets/fonts"/face).stat().st_size>0
    assert (root/"assets/studio.ico").is_file()
    # The two payloads could be equally incomplete. Compare the photos and
    # calibration assets to the source tree as well as to one another.
    source = Path(__file__).resolve().parents[1]
    for folder in ("assets","notices","IT"):
        for file in (source/folder).rglob("*"):
            if file.is_file():
                name = file.relative_to(source)
                assert (root/name).read_bytes()==file.read_bytes(), name
    if "Setup" not in archive.name:
        symbols(root)
    return {p.relative_to(root).as_posix():sha256(p.read_bytes()).hexdigest() for p in root.rglob('*') if p.is_file()}

if __name__=="__main__":
    folder=(Path(sys.argv[1]) if len(sys.argv)>1 else Path("dist")).resolve()
    with TemporaryDirectory() as temp:
        first=packaged(folder/'PenLab-1.6.1-Beta.exe',Path(temp)/'portable')
        second=packaged(folder/'PenLab-Setup-1.6.1-Beta.exe',Path(temp)/'installer')
        assert first==second,(first.keys()^second.keys())
        if len(sys.argv)>2:
            assert first["PenLab.exe"]==sha256(Path(sys.argv[2]).read_bytes()).hexdigest()
        print(len(first),"identical files in Setup and portable")
