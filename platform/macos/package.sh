#!/bin/bash
# SPDX-License-Identifier: LicenseRef-MITNC-1.0
set -euo pipefail
strBuild="$1"
strQt="$2"
strOutput="$3"
strArch="${4:-x86_64}"
strRoot="$(cd "$(dirname "$0")/../.." && pwd)"
case "$strArch" in
    arm64|x86_64) ;;
    *) echo "Unsupported macOS package architecture: $strArch" >&2; exit 2 ;;
esac
if [[ "$(uname -m)" != "$strArch" ]]
then
    echo "The packager requires a native $strArch macOS environment." >&2
    exit 2
fi
mkdir -p "$strOutput"
strOutput="$(cd "$strOutput" && pwd)"
strApp="$strOutput/轻小说文库.app"
if [[ -e "$strApp" ]]
then
    echo "Choose an output directory without a previously staged app." >&2
    exit 2
fi
cp -R "$strBuild/app/wenku8_client.app" "$strApp"
"$strQt/bin/macdeployqt" "$strApp" -always-overwrite -verbose=2
mkdir -p "$strApp/Contents/Resources/licenses"
cp -R "$strRoot/licenses/." "$strApp/Contents/Resources/licenses/"
cp "$strRoot/LICENSE" "$strApp/Contents/Resources/LICENSE"
cp "$strRoot/THIRD_PARTY_NOTICES.md" "$strApp/Contents/Resources/THIRD_PARTY_NOTICES.md"
strIconset="$strOutput/AppIcon.iconset"
mkdir -p "$strIconset"
for nSize in 16 32 128 256 512
 do
    sips -z "$nSize" "$nSize" "$strRoot/app/resources/app-icon.png" --out "$strIconset/icon_${nSize}x${nSize}.png" >/dev/null
    nDouble=$((nSize * 2))
    sips -z "$nDouble" "$nDouble" "$strRoot/app/resources/app-icon.png" --out "$strIconset/icon_${nSize}x${nSize}@2x.png" >/dev/null
 done
iconutil -c icns "$strIconset" -o "$strApp/Contents/Resources/AppIcon.icns"
if ! /usr/libexec/PlistBuddy -c 'Set :CFBundleIconFile AppIcon.icns' "$strApp/Contents/Info.plist"
then
    /usr/libexec/PlistBuddy -c 'Add :CFBundleIconFile string AppIcon.icns' "$strApp/Contents/Info.plist"
fi
python3 "$strRoot/platform/macos/verify_bundle.py" "$strRoot" "$strQt" "$strApp" "$strOutput" "$strArch"
# Ad-hoc signature is local integrity signing, not Apple notarization.
codesign --force --deep --sign - "$strApp"
codesign --verify --deep --strict "$strApp"
"$strApp/Contents/MacOS/wenku8_client" --version
strVersion=$(/usr/libexec/PlistBuddy -c "Print :CFBundleShortVersionString" "$strApp/Contents/Info.plist")
strArchive="$strOutput/wenku8-reader-$strVersion-macos-$strArch.zip"
ditto -c -k --sequesterRsrc --keepParent "$strApp" "$strArchive"
if [[ "$strArch" == arm64 ]]
then
    strExtracted=$(mktemp -d)
    trap 'rm -rf "$strExtracted"' EXIT
    ditto -x -k "$strArchive" "$strExtracted"
    codesign --verify --deep --strict "$strExtracted/轻小说文库.app"
    env -u DYLD_LIBRARY_PATH -u DYLD_FRAMEWORK_PATH -u QT_PLUGIN_PATH \
        -u QT_QPA_PLATFORM_PLUGIN_PATH "$strExtracted/轻小说文库.app/Contents/MacOS/wenku8_client" --version
fi
(cd "$strOutput" && shasum -a 256 "$(basename "$strArchive")" > SHA256SUMS.txt)
