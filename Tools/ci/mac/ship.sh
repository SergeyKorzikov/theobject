#!/bin/bash
# ship.sh TAG : runs on the Mac after app.sh and the tests. Makes the disk image; the owner publishes it, see publish.yml
set -euo pipefail
TAG=$1; OUT=/Users/Shared/to-out; D=/Users/Shared/to-dmg; S=/Users/Shared/to-ship; HERE=$(cd "$(dirname "$0")/../../.." && pwd)
rm -rf $D $S; mkdir -p $D $S; cp -R "$OUT/The Object.app" $D/; ln -s /Applications $D/Applications; cp "$HERE/Build/Mac/README.txt" "$D/Прочтите - Read me.txt"
F=$S/TheObject-$TAG-macOS-Intel.dmg
for i in 1 2 3; do hdiutil create -quiet -volname "The Object" -srcfolder $D -fs HFS+ -format UDZO "$F" && break; sleep 5; done
ls -la "$F"; shasum -a 256 "$F" | tee $OUT/sha256.txt
