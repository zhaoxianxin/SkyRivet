"""Build a portable archive containing code, art and the required engine subset."""
from pathlib import Path
from zipfile import ZipFile, ZIP_DEFLATED

root = Path(__file__).resolve().parents[1]
out = root / "dist/SkyRivet-Source.zip"
out.parent.mkdir(exist_ok=True)
include = ("README.md", "ART.md", "PARTS.md", "PLAYTEST.md", "CMakeLists.txt", ".gitignore", "Classes", "Resources",
           "tools", "tests", "Preview", "android", "ios", "vendor/cocos2d/AUTHORS",
           "vendor/cocos2d/licenses", "vendor/cocos2d/cmake", "vendor/cocos2d/cocos",
           "vendor/cocos2d/external", "vendor/cocos2d/extensions")
ignored = {".DS_Store", ".gradle", ".cxx", "local.properties", ".idea",
           ".git", "xcuserdata", "__pycache__", "node_modules"}
def keep(path):
    if path.suffix.lower() in {".ipa",".aab",".apk",".keystore",".jks",".p12",".mobileprovision",".pem",".key"}:
        return False
    if not path.is_file() or path.is_symlink():
        return False
    rel = path.relative_to(root)
    if ignored.intersection(rel.parts) or rel.as_posix().startswith(("android/build/", "android/app/build/")):
        return False
    if rel.parts[:3] == ("vendor","cocos2d","external"):
        if rel.parts[3] in ("fbx-conv","linux-specific","win10-specific","win32-specific"):
            return False
        if "prebuilt" in rel.parts:
            platform = rel.parts[rel.parts.index("prebuilt")+1]
            if platform not in ("android","ios") and rel.name!="libbox2d.a":
                return False
            if platform=="android" and "arm64-v8a" not in rel.parts:
                return False
    return True

with ZipFile(out,"w",ZIP_DEFLATED,compresslevel=4) as z:
    for entry in include:
        path = root / entry
        assert path.exists(), path
        for p in sorted(path.rglob("*")) if path.is_dir() else (path,):
            if keep(p):
                z.write(p, "SkyRivet/" + p.relative_to(root).as_posix())
with ZipFile(out) as z:
    assert z.testzip() is None
    print(out, len(z.namelist()), "files")
