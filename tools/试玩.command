#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
app=build/iphonesimulator/Release-iphonesimulator/SkyRivet.app
if [[ ! -x "$app/SkyRivet" ]]; then
    if [[ -f dist/SkyRivet-Simulator-arm64.zip ]]; then
        mkdir -p build/preview
        ditto -x -k dist/SkyRivet-Simulator-arm64.zip build/preview
        app=build/preview/SkyRivet.app
    else
        tools/ios.sh iphonesimulator
    fi
fi
id=$(xcrun simctl list -j devices available | python3 -c '
import json,sys
ds=[d for group in json.load(sys.stdin)["devices"].values() for d in group if "iPhone" in d["name"]]
if not ds: sys.exit("请在 Xcode 中先安装一个 iPhone 模拟器")
print(min(ds,key=lambda d:d["state"]!="Booted")["udid"])')
xcrun simctl bootstatus "$id" -b
open -a Simulator --args -CurrentDeviceUDID "$id"
xcrun simctl install "$id" "$app"
xcrun simctl launch --terminate-running-process "$id" studio.skyrivet.game
