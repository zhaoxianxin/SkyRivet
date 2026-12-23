"""Check the actual artifacts. Run on the build Mac after packaging both platforms."""
from pathlib import Path
from zipfile import ZipFile
from tempfile import TemporaryDirectory
import os
import plistlib
import subprocess
import argparse

root=Path(__file__).resolve().parents[1]
out=root/'dist'
sdk=Path(os.environ.get("ANDROID_HOME",Path.home()/"Library/Android/sdk"))
tools=sdk/"build-tools/36.0.0"
assets={p.name:p.read_bytes() for p in (root/'Resources').iterdir() if p.is_file() and not p.name.startswith('.')}
bundle='studio.skyrivet.game'
parser=argparse.ArgumentParser()
parser.add_argument('--signed',action='store_true',help='Require development IPA and check its signature')
args=parser.parse_args()

def check_assets(z,prefix):
    assert z.testzip() is None
    for name,expected in assets.items():
        assert z.read(prefix+name)==expected,name

for name,base in [('SkyRivet-Android.apk',''),('SkyRivet-Android-unsigned.aab','base/')]:
    path=out/name
    with ZipFile(path) as z:
        check_assets(z,base+'assets/')
        assert z.read(base+'lib/arm64-v8a/libSkyRivet.so').startswith(b'\x7fELF')
    if not base:
        subprocess.run([tools/'apksigner','verify',path],check=True)
        line=subprocess.check_output([tools/'aapt','dump','badging',path],text=True).splitlines()[0]
        assert ("name='"+bundle+"'") in line
        print(line)
    print(name,'OK')

def apple(name,sim=False,signed=False):
    prefix=('' if sim else 'Payload/')+'SkyRivet.app/'
    with ZipFile(out/name) as z,TemporaryDirectory() as tmp:
        check_assets(z,prefix)
        info=plistlib.loads(z.read(prefix+'Info.plist'))
        assert info['CFBundleIdentifier']==bundle
        assert info['DTPlatformName']==('iphonesimulator' if sim else 'iphoneos')
        assert z.getinfo(prefix+'SkyRivet').external_attr>>16 & 0o111
        assert (prefix+'embedded.mobileprovision' in z.namelist())==signed
        if sim or signed:
            subprocess.run(['ditto','-x','-k',out/name,tmp],check=True)
            app=Path(tmp)/prefix
            subprocess.run(['codesign','--verify','--strict',app],check=True)
            if signed:
                ent=plistlib.loads(subprocess.check_output(['codesign','-d','--xml','--entitlements','-',app],stderr=subprocess.DEVNULL))
                assert ent['get-task-allow'] and ent['application-identifier'].endswith('.'+bundle)
                profile=plistlib.loads(subprocess.check_output(['security','cms','-D','-i',app/'embedded.mobileprovision']))
                assert ent['com.apple.developer.team-identifier'] in profile['TeamIdentifier']
    print(name,info['CFBundleShortVersionString'], info['CFBundleVersion'],'OK')
apple('SkyRivet-iOS-unsigned.ipa')
apple('SkyRivet-Simulator-arm64.zip',sim=True)
if args.signed:apple('SkyRivet-iOS-development.ipa',signed=True)
print(len(assets),'shared assets verified per package')
