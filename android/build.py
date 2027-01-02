"""Build using JDK 17 and Android SDK 35. No third-party Java libraries."""
import os, pathlib, subprocess, shutil, struct, zipfile, tempfile, hashlib
from pathlib import Path
base=Path(__file__).resolve().parent
root=base.parent
tools=root/'build/android-tools'
jdk=Path(os.environ['JAVA_HOME']) if 'JAVA_HOME' in os.environ else next(tools.glob('jdk-*'))
sdk=os.environ.get('ANDROID_HOME')
bt=Path(sdk)/'build-tools/35.0.0' if sdk else tools/'android-15'
jar=(Path(sdk)/'platforms' if sdk else tools)/'android-35/android.jar'
out=root/'dist'
out.mkdir(exist_ok=True)
def run(*cmd):
    subprocess.run([str(c) for c in cmd],check=True)
def build(d):
    classes=d/'classes'
    classes.mkdir()
    assets=d/'assets'
    assets.mkdir()
    shutil.copy(base/'advance.js',assets)
    shutil.copy(base/'accountForm.js',assets)
    shutil.copy(base/'douyinGifts.js',assets)
    shutil.copy(base/'gameSearch.js',assets)
    import json
    strings=json.loads((root/'resources/en.json').read_text(encoding='utf8'))
    strings.update(json.loads((base/'en.json').read_text(encoding='utf8')))
    (assets/'en.json').write_text(json.dumps(strings,ensure_ascii=False),encoding='utf8')
    for path in ('playback/player','playback/controls','chat/chatFeed','chat/chatLimit','chat/chatSend','catalog/search','catalog/catalog','catalog/following','gifts/gifts','gifts/giftSheet','gifts/commerce','chat/chat','account/login','account/relation','account/club','webTheme'):
        shutil.copy(root/'src/web'/(path+'.js'),assets)
    for site in ('bilibili','douyu','douyin'):
        for f in (root/'src/platforms'/site).rglob('*.js'):
            shutil.copy(f,assets/(site+'-'+f.name))
    res=d/'res'
    shutil.copytree(base/'res',res)
    icons=res/'drawable-nodpi'
    shutil.copytree(root/'resources/icons',icons)
    ico=(root/'resources/CloudLive.ico').read_bytes()
    n,offset=next(x[-2:] for x in struct.iter_unpack('<BBBBHHII',ico[6:6+ico[4]*16]) if x[0]==0)
    (icons/'cloud.png').write_bytes(ico[offset:offset+n])
    run(bt/'aapt2.exe','compile','--dir',res,'-o',d/'res.zip')
    run(bt/'aapt2.exe','link','-I',jar,'--manifest',base/'AndroidManifest.xml','-A',assets,'--java',d/'gen','-o',d/'app.apk',d/'res.zip')
    java=jdk/'bin/java.exe'
    run(jdk/'bin/javac.exe','-source','8','-target','8','-bootclasspath',str(bt/'core-lambda-stubs.jar')+os.pathsep+str(jar),'-encoding','UTF-8','-d',classes,*(base/'src').rglob('*.java'),*(d/'gen').rglob('*.java'))
    run(jdk/'bin/jar.exe','cf',d/'app.jar','-C',classes,'.')
    run(java,'-cp',bt/'lib/d8.jar','com.android.tools.r8.D8','--release','--min-api','26','--lib',jar,'--output',d,d/'app.jar')
    with zipfile.ZipFile(d/'app.apk','a') as z:z.write(d/'classes.dex','classes.dex')
    run(bt/'zipalign.exe','-f','4',d/'app.apk',d/'aligned.apk')
    key=Path(os.environ['CLOUDLIVE_KEYSTORE'])
    if not key.exists():
        run(jdk/'bin/keytool.exe','-genkeypair','-storetype','PKCS12','-keystore',key,'-alias','cloudlive','-keyalg','RSA','-keysize','3072','-validity','12000','-dname','CN=CloudLive, O=Limit-fly','-storepass:env','CLOUDLIVE_STORE_PASS')
    sign=[java,'-jar',bt/'lib/apksigner.jar']
    run(*sign,'sign','--ks',key,'--ks-pass','env:CLOUDLIVE_STORE_PASS','--v4-signing-enabled','false','--out',d/'signed.apk',d/'aligned.apk')
    run(*sign,'verify','--verbose',d/'signed.apk')
    apk=out/'CloudLive-Android.apk'
    shutil.copyfile(d/'signed.apk',apk)
    digest=hashlib.sha256(apk.read_bytes()).hexdigest()
    (out/'Android-SHA256SUMS.txt').write_text(digest+'  '+apk.name+'\n',encoding='ascii')
    print(apk,digest)
with tempfile.TemporaryDirectory(dir=out) as tmp:
    build(Path(tmp))
