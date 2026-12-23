"""Sign a local Release build for an explicitly chosen development team.

The wildcard or exact provisioning profile and signing key must already exist.
No remote account changes. No profile or key material is added to source.
"""
import argparse
from datetime import datetime
from fnmatch import fnmatchcase
from hashlib import sha1
from pathlib import Path
import plistlib
import shutil
import subprocess
from tempfile import TemporaryDirectory
from zipfile import ZipFile, ZIP_DEFLATED

def run(*cmd):
    return subprocess.check_output(cmd,stderr=subprocess.PIPE)

def find_profile(team, bundle):
    identities=run('security','find-identity','-v','-p','codesigning').decode()
    found=[]
    for folder in ['Developer/Xcode/UserData/Provisioning Profiles','MobileDevice/Provisioning Profiles']:
        for path in (Path.home()/'Library'/folder).glob('*.mobileprovision'):
            try:
                data=plistlib.loads(run('security','cms','-D','-i',str(path)))
            except (subprocess.CalledProcessError, plistlib.InvalidFileException):
                continue
            if team not in (data.get('TeamName'),data['TeamIdentifier'][0]): continue
            expected=data['ApplicationIdentifierPrefix'][0]+'.'+bundle
            ent=data['Entitlements']
            pattern=ent['application-identifier']
            if not fnmatchcase(expected,pattern) or not ent.get('get-task-allow'): continue
            if data['ExpirationDate']<=datetime.utcnow() or not data.get('ProvisionedDevices'): continue
            for cert in data['DeveloperCertificates']:
                fingerprint=sha1(cert).hexdigest().upper()
                if fingerprint in identities:
                    found.append((pattern==expected,data['ExpirationDate'],path,data,fingerprint))
    if not found: raise SystemExit('No compatible local Apple Development profile and identity for selected team')
    return max(found,key=lambda entry:entry[:2])[2:]

def main():
    cli=argparse.ArgumentParser()
    cli.add_argument('--team',required=True,help='Exact existing team name or identifier')
    team=cli.parse_args().team
    root=Path(__file__).resolve().parents[1]
    source=root/'build/iphoneos/Release-iphoneos/SkyRivet.app'
    bundle=plistlib.loads((source/'Info.plist').read_bytes())['CFBundleIdentifier']
    profile,data,key=find_profile(team,bundle)
    app_id=data['ApplicationIdentifierPrefix'][0]+'.'+bundle
    ent={'application-identifier':app_id,'get-task-allow':True,
         'com.apple.developer.team-identifier':data['TeamIdentifier'][0]}
    with TemporaryDirectory(dir=root/'build') as folder:
        tmp=Path(folder)
        app=tmp/'Payload'/source.name
        shutil.copytree(source,app,copy_function=shutil.copy)
        shutil.copyfile(profile,app/'embedded.mobileprovision')
        (tmp/'entitlements.plist').write_bytes(plistlib.dumps(ent))
        subprocess.run(['codesign','--force','--sign',key,'--timestamp=none','--generate-entitlement-der',
                         '--entitlements',str(tmp/'entitlements.plist'),str(app)],check=True)
        run('codesign','--verify','--strict',str(app))
        actual=plistlib.loads(run('codesign','-d','--xml','--entitlements','-',str(app)))
        if actual!=ent:raise SystemExit('Unexpected signed entitlements')
        target=root/'dist/SkyRivet-iOS-development.ipa'
        with ZipFile(target,'w',ZIP_DEFLATED) as out:
            for p in sorted(app.rglob('*')):
                if p.is_file():out.write(p,p.relative_to(tmp))
        print(target.name, data['TeamName'],len(data['ProvisionedDevices']),'registered devices, profile expires',data['ExpirationDate'].date())

if __name__=='__main__':main()
