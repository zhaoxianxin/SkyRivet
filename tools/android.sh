#!/bin/bash
set -eu
cd "$(dirname "$0")/../android"
mkdir -p ../dist
export ANDROID_HOME="${ANDROID_HOME:-$HOME/Library/Android/sdk}"
export JAVA_HOME="${JAVA_HOME:-$(/usr/libexec/java_home -v 21)}"
./gradlew :app:assembleDebug :app:bundleRelease "$@"
cp app/build/outputs/apk/debug/app-debug.apk ../dist/SkyRivet-Android.apk
cp app/build/outputs/bundle/release/app-release.aab ../dist/SkyRivet-Android-unsigned.aab
"$ANDROID_HOME/build-tools/36.0.0/apksigner" verify ../dist/SkyRivet-Android.apk
