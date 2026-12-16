#!/bin/bash
# run.sh TEST... : starts the finished application on the build machine. play = the autopilot walks through the whole game
# without a picture, views:LEVELS = pictures through Metal
set -uo pipefail
OUT=/Users/Shared/to-out; APP="$OUT/The Object.app"; LOG="$HOME/Library/Logs/TheObject/TheObject.log"
T0=$(date +%s); say() { echo "=== [$(( $(date +%s) - T0 )) s] $*"; }
if [ "$(uname -m)" = arm64 ] && ! arch -x86_64 /usr/bin/true 2>/dev/null; then say "rosetta"; softwareupdate --install-rosetta --agree-to-license 2>&1 | tail -1; fi
system_profiler SPDisplaysDataType 2>/dev/null | grep -E 'Chipset|Metal|Vendor|Resolution' | head -6
limit() { local s=$1; shift; "$@" & local p=$!; ( sleep $s; kill -9 $p 2>/dev/null ) & local w=$!; wait $p; local c=$?; kill $w 2>/dev/null; return $c; }
FAIL=0
for t in "$@"; do
  say "$t"; rm -f "$LOG"
  case $t in
    play) limit ${PLAY_LIMIT:-600} "$APP/Contents/MacOS/TheObject" -nullrhi -TORun=play -TOSpeed=12 -unattended -NoLogTimes > $OUT/play.out 2>&1; CODE=$? ;;
    views*) mkdir -p $OUT/views; L=${t#views}; L=${L#:}
      limit ${VIEWS_LIMIT:-600} "$APP/Contents/MacOS/TheObject" -TORun=views ${L:+-TOLevels=$L} -TOOut=$OUT/views -windowed -ResX=1280 -ResY=720 -ForceRes -nosound -unattended -NoLogTimes > $OUT/views.out 2>&1; CODE=$? ;;
    *) echo "unknown test $t"; CODE=2 ;;
  esac
  say "exit code $CODE"
  cp "$LOG" $OUT/${t%%:*}.log 2>/dev/null || { echo "no log file"; ls -laR "$HOME/Library/Logs/TheObject" 2>/dev/null | head; tail -20 $OUT/${t%%:*}.out | cut -c1-300; }
  grep -hE 'TORUN|LogAudio|LogTheObject|LogMetal|Error|Fatal|Assertion|LogInit: (OS|CPU|Build|Display)' $OUT/${t%%:*}.log 2>/dev/null | cut -c1-260 | head -${MAXLINES:-90}
  [ $CODE = 0 ] || { FAIL=1; tail -25 $OUT/${t%%:*}.log 2>/dev/null | cut -c1-300; ls -t "$HOME/Library/Logs/DiagnosticReports" 2>/dev/null | head -3; F=$(ls -t "$HOME/Library/Logs/DiagnosticReports/"*TheObject* 2>/dev/null | head -1); [ -n "$F" ] && python3 - "$F" <<'PY'
import json, sys
t = open(sys.argv[1]).read().split("\n", 1)
try:
    j = json.loads(t[1])
    print("crash:", j.get("exception"), j.get("termination", {}).get("indicator"))
    th = j["threads"][j.get("faultingThread", 0)]
    for f in th["frames"][:24]:
        print("  ", j["usedImages"][f["imageIndex"]].get("name"), f.get("symbol", hex(f["imageOffset"])))
except Exception as e:
    print(e, t[0][:300])
PY
  }
done
ls $OUT/views 2>/dev/null | wc -l
exit $FAIL
