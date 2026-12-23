"""Archive the app directly from the selected build, preserving executable bits."""
from pathlib import Path
from zipfile import ZipFile, ZIP_DEFLATED
import sys

sdk = sys.argv[1]
assert sdk in ("iphoneos","iphonesimulator")
device = sdk=="iphoneos"
app = Path("build") / sdk / ("Release-"+sdk) / "SkyRivet.app"
assert (app / "SkyRivet").is_file()
target = "SkyRivet-iOS-unsigned.ipa" if device else "SkyRivet-Simulator-arm64.zip"
with ZipFile(Path("dist")/target,"w",ZIP_DEFLATED) as archive:
    for p in sorted(app.rglob("*")):
        if not p.is_file() or p.name.startswith(".") or "embedded.mobileprovision" in p.parts:
            continue
        if device and "_CodeSignature" in p.parts:
            continue
        archive.write(p, ("Payload/" if device else "")+p.relative_to(app.parent).as_posix())
