#!/bin/bash
# ship.sh TAG : runs on the Mac after app.sh and the tests. Makes the disk image and puts it into the releases of the private repository
set -euo pipefail
TAG=$1; OUT=/Users/Shared/to-out; D=/Users/Shared/to-dmg; HERE=$(cd "$(dirname "$0")/../../.." && pwd)
rm -rf $D; mkdir -p $D; cp -R "$OUT/The Object.app" $D/; ln -s /Applications $D/Applications; cp "$HERE/Build/Mac/README.txt" "$D/Прочтите - Read me.txt"
F=$OUT/TheObject-$TAG-macOS-Intel.dmg; rm -f "$F"
for i in 1 2 3; do hdiutil create -quiet -volname "The Object" -srcfolder $D -fs HFS+ -format UDZO "$F" && break; sleep 5; done
ls -la "$F"; shasum -a 256 "$F" | tee $OUT/sha256.txt
[ -n "${GH_TOKEN:-}" ] || { echo "no token"; exit 0; }
SIZE=$(stat -f %z "$F"); [ $SIZE -lt 2100000000 ] || { echo "larger than a release file may be"; exit 1; }
gh release view "$TAG" -R "$GITHUB_REPOSITORY" >/dev/null 2>&1 || gh release create "$TAG" -R "$GITHUB_REPOSITORY" --target "$GITHUB_SHA" --prerelease --title "The Object $TAG" --notes-file "$HERE/Tools/ci/release_notes.md"
gh release upload "$TAG" "$F" -R "$GITHUB_REPOSITORY" --clobber
gh release view "$TAG" -R "$GITHUB_REPOSITORY" --json url,assets --jq '.url, (.assets[]|"\(.name) \(.size)")'
