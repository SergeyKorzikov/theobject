#!/bin/bash
# build.sh STAGE : runs on the Mac. STAGE is "match:REGEX" (compile a part), "all" (compile everything and link).
# /Users/Shared/to-kit holds the archive made by kit.sh, /Users/Shared/to-obj the objects of earlier runs.
set -uo pipefail
HERE="$(cd "$(dirname "$0")" && pwd)"; ROOT=/Users/Shared/to; KIT=/Users/Shared/to-kit; OBJ=/Users/Shared/to-obj; OUT=/Users/Shared/to-out
STAGE=${1:-all}; T0=$(date +%s); say() { echo "=== [$(( $(date +%s) - T0 )) s] $*"; }
mkdir -p $ROOT $OBJ $OUT
say "unpack"; sw_vers | paste - - - ; sysctl -n machdep.cpu.brand_string hw.ncpu hw.memsize | paste - - -
xcode-select -p; xcrun --sdk macosx --show-sdk-path; xcrun clang --version | head -1
[ -d $ROOT/UE ] || { zstd -dc $KIT/kit.tar.zst | tar -xf - -C $ROOT; } || exit 1
[ -f $OBJ/obj.tar.zst ] && zstd -dc $OBJ/obj.tar.zst | tar -xf - -C $ROOT
python3 "$HERE/stamp.py" touch $ROOT $ROOT/inputs.txt $ROOT/inputs.built.txt
which ninja >/dev/null || brew install -q ninja
cd $ROOT
JOBS=${JOBS:-$(sysctl -n hw.ncpu)}
# The image of the build machine is renewed every week or two: the files of Xcode get new dates, their content stays. The
# stored precompiled headers are good for any date as long as the version of Xcode is the same.
XV=$(xcodebuild -version 2>/dev/null | paste - - ); OLD=$(cat $ROOT/xcode.txt 2>/dev/null || true); echo "xcode: $XV, objects: ${OLD:-unknown}"
if [ -z "$OLD" ] || [ "$OLD" = "$XV" ]; then export CCC_OVERRIDE_OPTIONS="#+-Xclang +-fno-validate-pch"; fi
echo "$XV" > $ROOT/xcode.txt
say "compile $STAGE, $JOBS jobs"
case $STAGE in
  match:*) grep -oE '^build [^:]+' build.ninja | sed 's/^build //' | tr ' ' '\n' | grep -E '\.(o|gch)$' | grep -E "${STAGE#match:}" > targets.txt; wc -l < targets.txt; ninja -k 0 -j $JOBS $(cat targets.txt) > $OUT/ninja.log 2>&1; CODE=$? ;;
  *) ninja -k 0 -j $JOBS > $OUT/ninja.log 2>&1; CODE=$? ;;
esac
say "ninja finished with $CODE"
grep -cE '^\[[0-9]+/[0-9]+\]' $OUT/ninja.log; tail -1 $OUT/ninja.log | cut -c1-300
grep -E 'error:|Undefined symbols|referenced from|ld: |duplicate symbol' $OUT/ninja.log | sed "s#$ROOT/##g" | sort | uniq -c | sort -rn | cut -c1-260 | head -${MAXERR:-120}
echo "failed: $(grep -c '^FAILED' $OUT/ninja.log)"
grep -B1 -A14 -m12 'error:' $OUT/ninja.log | sed "s#$ROOT/##g" | cut -c1-240 | head -150
say "store objects"
{ grep -oE '^build [^:]+' build.ninja | sed 's/^build //' | tr ' ' '\n'; echo .ninja_log; echo .ninja_deps; echo inputs.built.txt; echo xcode.txt; } | sed "s#^$ROOT/##" | while read -r f; do [ -e "$f" ] && echo "$f"; done > stored.txt
tar -cf - -T stored.txt | zstd -q -T0 -3 -f -o $OBJ/obj.tar.zst; ls -la $OBJ | tail -1; wc -l < stored.txt
say "done"
exit $CODE
