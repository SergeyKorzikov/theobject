#!/bin/bash
# stages.sh STAGE... : editor | content | game | cook | play | views
set -uo pipefail
R=/home/ue4/results; mkdir -p $R
T0=$(date +%s)
say() { echo "=== [$(( $(date +%s) - T0 )) s] $*"; }
run_ubt() { "$UE/Engine/Build/BatchFiles/Linux/Build.sh" "$@" -project="$PROJECT" -progress 2>&1 | tee -a $R/build.log | grep -vE '^@progress|^\[[0-9]+/[0-9]+\] (Compile|Link)' ; return ${PIPESTATUS[0]}; }
run_cmd() { GLIBC_TUNABLES=glibc.rtld.dynamic_sort=2 "$UE/Engine/Binaries/Linux/UE4Editor-Cmd" "$PROJECT" "$@" -unattended -nopause -nosplash -stdout -FullStdOutLogOutput -NoLogTimes 2>&1 | awk '$0!=p{print} {p=$0}'; return ${PIPESTATUS[0]}; }
for s in "$@"; do
  say "$s"
  case $s in
    editor) run_ubt TheObjectEditor Linux Development > $R/screen.log; code=$?
      sed -i 's/\x1b\[[0-9;]*m//g' $R/build.log
      grep -E '(error|warning):|^Total|ERROR' $R/build.log | sort -u | head -${MAXERR:-90}
      [ $code = 0 ] || { say "editor build failed"; exit 1; } ;;
    content) run_cmd -run=TOContent -nullrhi > $R/content.log; code=$?; grep -E 'LogTOContent|Error|error|Fatal|Assertion|Warning: Failed' $R/content.log | grep -vE 'saved /Game' | head -${MAXERR:-120}; grep -c 'saved /Game' $R/content.log; [ $code = 0 ] || { grep -vE 'Shutting down and abandoning' $R/content.log | tail -60; say "content failed $code"; exit 1; } ;;
    *) echo "unknown stage $s"; exit 2;;
  esac
done
say "all stages finished"
