#!/bin/bash
# win_diag.sh ENGINE : gives the first jobs of the failed Windows cook to the shader worker once more and shows what it says
UE=$1; S=$HOME/scw; E=$UE/Engine/Binaries/Win64/ShaderCompileWorker.exe
echo "--- jobs"; ls -laS $S | head -14; for f in $(ls $S/*.args | head -2); do echo "$f: $(tr '\n' ' ' < "$f" | cut -c1-600)"; done
export WINEPREFIX=$HOME/wine WINEARCH=win64 WINEDLLOVERRIDES="d3dcompiler_47,msvcp140,msvcp140_1,msvcp140_2,vcruntime140,vcruntime140_1,concrt140=n,b;mscoree,mshtml,winemenubuilder.exe=d"
I=$(ls -S $S/*.in | tail -1)
for mode in quiet loud; do
  D=$HOME/diag_$mode/; mkdir -p $D; cp "$I" $D/WorkerInputOnly.in
  if [ $mode = loud ]; then export WINEDEBUG=+seh,+loaddll,err+all; else export WINEDEBUG=err+all; fi
  (cd "$UE/Engine/Binaries/Linux" && timeout 45 wine "$E" "$D" 0 0 WorkerInputOnly.in WorkerOutputOnly.out -communicatethroughfile < /dev/null > $D/log.txt 2>&1; echo "--- $mode: code $?")
  ls -la $D
  if [ -f $D/WorkerOutputOnly.out ]; then echo "--- wide text of the answer"; strings -el -n 6 $D/WorkerOutputOnly.out | cut -c1-400 | head -50; echo "--- text of the answer"; strings -n 10 $D/WorkerOutputOnly.out | cut -c1-200 | head -12; fi
  if [ $mode = quiet ]; then echo "--- console"; tr -d '\r' < $D/log.txt | cut -c1-300 | head -60
  else echo "--- libraries"; grep -a 'Loaded' $D/log.txt | grep -avi 'system32\|builtin' | cut -c1-200 | tail -45; echo "--- exceptions"; grep -a 'seh:' $D/log.txt | grep -av 'RtlVirtualUnwind\|unwind' | cut -c1-240 | head -40; fi
done
echo "--- logs of the worker"; find "$UE/Engine/Programs/ShaderCompileWorker" "$HOME/wine/drive_c/users" -name '*.log' 2>/dev/null | head -5 | while read -r f; do echo "$f"; tail -40 "$f" | tr -d '\r' | cut -c1-300; done
