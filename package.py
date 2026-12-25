"""Build both releases from an explicit list. Never package the running app directory."""
from pathlib import Path
from distribution.sync_install import sync, VC_FILES
from zipfile import ZipFile, ZIP_DEFLATED
import hashlib, os, shutil, subprocess, struct, re, sys

root = Path(__file__).resolve().parent
os.chdir(root)
if sys.argv[1:] == ['--android']:
    subprocess.run([shutil.which('pwsh') or 'powershell.exe', '-NoProfile', '-File',
                    str(root/'android/build.ps1')], check=True)
    # Keep Windows builds independent. Never deploy a stale Windows bundle from an APK-only build.
    sys.exit(0)

version = re.search(r'CLOUDLIVE_VERSION "([0-9]+\.[0-9]+\.[0-9]+)"', (root/'src/app/Version.h').read_text(encoding='utf-8-sig')).group(1)
if 'AppVersion='+version not in (root/'CloudLive.iss').read_text(encoding='utf-8-sig').splitlines():
    raise ValueError("Version.h and CloudLive.iss must have the same version")
dist = root / 'dist'
dist.mkdir(exist_ok=True)
bundle = root / 'build' / 'bundle'
files = ['CloudLive.exe', 'WebView2Loader.dll', 'platforms/qwindows.dll',
         'styles/qwindowsvistastyle.dll']
files += ['Qt5'+x+'.dll' for x in ('Core','Gui','Widgets','Network','Concurrent')]
files += ['imageformats/q'+x+'.dll' for x in ('gif','jpeg','ico','webp')]
files.extend(VC_FILES)
source = {f: root/'app'/f for f in files}
source['CloudLive.exe'] = root/'build/player/CloudLive.exe'
exe = source['CloudLive.exe']
inputs = [root/'CMakeLists.txt', root/'build/MicrosoftEdgeWebview2Setup.exe',
          root/'tests/web/loginProbe.js']
for folder in ('src', 'resources', 'tests/native'):
    inputs.extend(p for p in (root/folder).rglob('*') if p.is_file())
if not exe.exists() or any(p.stat().st_mtime_ns > exe.stat().st_mtime_ns for p in inputs):
    raise RuntimeError('Run build.cmd before packaging')
objects = root/'build/player/CMakeFiles/CloudLive.dir'
header_time = max(p.stat().st_mtime_ns for p in inputs if p.suffix == '.h')
expected = [objects / (str(p.relative_to(root)) + '.obj') for p in inputs if p.suffix == '.cpp']
if any(not p.is_file() or p.stat().st_mtime_ns < header_time for p in expected):
    raise RuntimeError('Stale objects detected. Run build.cmd for a clean build.')
for name in ['README.md','使用说明.md','licenses/GPLv3.txt','licenses/LGPLv3.txt',
             'licenses/Qt.txt','licenses/WebView2-LICENSE.txt','licenses/WebView2-NOTICE.txt']:
    source[name] = root/name
for name, path in source.items():
    if not path.is_file() or path.is_symlink(): raise ValueError(name)
    dest = bundle/name
    dest.parent.mkdir(parents=True, exist_ok=True)
    shutil.copyfile(path,dest)
assert set(source)=={f.relative_to(bundle).as_posix() for f in bundle.rglob('*') if f.is_file()}
package = dist/'CloudLive-Portable-x64.zip'
with ZipFile(package,'w',ZIP_DEFLATED,compresslevel=6) as z:
    for name in source: z.write(bundle/name,name)
with ZipFile(package) as z:
    assert not z.testzip() and set(z.namelist())==set(source)
    data=z.read('CloudLive.exe')
    pe=struct.unpack_from('<I',data,60)[0]
    assert struct.unpack_from('<H',data,pe+4)[0]==0x8664
    assert struct.unpack_from('<HH',data,pe+24+48)==(6,1)
shutil.copyfile(package,'CloudLive-Windows-x64.zip')
compiler = os.environ.get('ISCC') or shutil.which('ISCC') or str(root/'build/inno/ISCC.exe')
subprocess.run([compiler,'/Qp','CloudLive.iss'],check=True)
with (dist/'SHA256SUMS.txt').open('w',encoding='utf-8',newline='\n') as out:
    for file in [package, dist/'CloudLive-Setup-x64.exe']:
        print(hashlib.sha256(file.read_bytes()).hexdigest(),file.name,sep='  ',file=out)
        print(file.name,file.stat().st_size)

sync(bundle,root/'本地版')
sync(bundle)
