#!/bin/bash
# app.sh : runs on the Mac after build.sh. Puts the program, its libraries and the cooked content together: "The Object.app".
set -euo pipefail
VERSION=$(grep -oE '^ship v[0-9.]+' "$(dirname "$0")/build.txt" | cut -c7- || true); VERSION=${VERSION:-0.0.0}
ROOT=/Users/Shared/to; CONTENT=/Users/Shared/to-content; OUT=/Users/Shared/to-out; APP="$OUT/The Object.app"
SRC=$(ls -d $ROOT/TheObject/Binaries/Mac/TheObject*.app | head -1); BIN=$(basename "$SRC" .app)
rm -rf "$APP"; mkdir -p "$APP/Contents/MacOS" "$APP/Contents/Resources" "$APP/Contents/UE4/TheObject/Binaries/Mac" "$APP/Contents/UE4/TheObject/Content/Paks"
cp "$SRC/Contents/MacOS/$BIN" "$APP/Contents/MacOS/TheObject"
[ -d "$SRC/Contents/Frameworks" ] && cp -R "$SRC/Contents/Frameworks" "$APP/Contents/"
cp -R "$SRC/Contents/Resources/." "$APP/Contents/Resources/"
cp $ROOT/TheObject/Build/Mac/Application.icns "$APP/Contents/Resources/TheObject.icns"
cp $CONTENT/*.pak "$APP/Contents/UE4/TheObject/Content/Paks/"
# the engine looks for its folder by this path
echo "Binaries of the game are in Contents/MacOS" > "$APP/Contents/UE4/TheObject/Binaries/Mac/README.txt"
cat > "$APP/Contents/Info.plist" <<PLIST
<?xml version="1.0" encoding="UTF-8"?>
<!DOCTYPE plist PUBLIC "-//Apple//DTD PLIST 1.0//EN" "http://www.apple.com/DTDs/PropertyList-1.0.dtd">
<plist version="1.0">
<dict>
	<key>CFBundleDevelopmentRegion</key><string>en</string>
	<key>CFBundleExecutable</key><string>TheObject</string>
	<key>CFBundleIconFile</key><string>TheObject.icns</string>
	<key>CFBundleIdentifier</key><string>com.sergeykorzikov.theobject</string>
	<key>CFBundleInfoDictionaryVersion</key><string>6.0</string>
	<key>CFBundleName</key><string>The Object</string>
	<key>CFBundleDisplayName</key><string>The Object</string>
	<key>CFBundlePackageType</key><string>APPL</string>
	<key>CFBundleShortVersionString</key><string>$VERSION</string>
	<key>CFBundleVersion</key><string>${BUILD:-1}</string>
	<key>CFBundleLocalizations</key><array><string>en</string><string>ru</string></array>
	<key>LSApplicationCategoryType</key><string>public.app-category.puzzle-games</string>
	<key>LSMinimumSystemVersion</key><string>10.14.6</string>
	<key>NSHighResolutionCapable</key><true/>
	<key>NSHighResolutionMagnifyAllowed</key><false/>
	<key>NSPrincipalClass</key><string>NSApplication</string>
	<key>NSSupportsAutomaticGraphicsSwitching</key><true/>
</dict>
</plist>
PLIST
plutil -lint "$APP/Contents/Info.plist"
# libraries of the engine keep their place below Contents/UE4, the program already carries these search paths
need() { otool -L "$1" | awk 'NR>1 {print $1}' | grep '^@rpath/' | sed 's#^@rpath/##' || true; }
done_list=" "
add_libs() {
  for l in $(need "$1"); do
    case "$done_list" in *" $l "*) continue;; esac
    f=$(find $ROOT/UE/Engine/Binaries/ThirdParty -name "$(basename $l)" -path '*Mac*' | head -1)
    [ -n "$f" ] || { echo "library $l is missing"; exit 1; }
    d="$APP/Contents/UE4/${f#$ROOT/UE/}"; mkdir -p "$(dirname "$d")"; cp "$f" "$d"; chmod u+w "$d"; done_list="$done_list$l "
    add_libs "$f"
  done
}
add_libs "$APP/Contents/MacOS/TheObject"; echo "libraries:$done_list"
strip -x "$APP/Contents/MacOS/TheObject" 2>/dev/null || true
# The engine was written for the system libraries of 10.15: it builds its menu and windows from the game thread. Programs that
# declare a newer SDK are stopped for that, so the program declares the SDK the engine was made with.
xcrun vtool -set-build-version macos 10.14.6 10.15 -replace -output /Users/Shared/to-out/TheObject.bin "$APP/Contents/MacOS/TheObject"
mv /Users/Shared/to-out/TheObject.bin "$APP/Contents/MacOS/TheObject"; chmod 755 "$APP/Contents/MacOS/TheObject"; xcrun vtool -show-build "$APP/Contents/MacOS/TheObject" | grep -E 'minos|sdk|version'
find "$APP/Contents/UE4" -name '*.dylib' -print0 | while IFS= read -r -d '' d; do lipo -info "$d" | grep -q 'x86_64' || echo "not for Intel: $d"; done
file "$APP/Contents/MacOS/TheObject"
# an ad hoc signature keeps the bundle consistent; a real one needs the account of an Apple developer
codesign --force --deep -s - "$APP" 2>&1 | tail -2; codesign --verify --deep --strict "$APP" && echo "signature is valid (ad hoc)"
du -sh "$APP"; find "$APP" -type f -size +3M -exec ls -la {} + | awk '{print $5,$9,$10,$11}'
