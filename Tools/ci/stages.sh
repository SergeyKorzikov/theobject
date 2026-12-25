#!/bin/bash
# stages.sh STAGE... : editor | worlds | music | content | play | views[:levels]
set -uo pipefail
R=/home/ue4/results; mkdir -p $R
P=/home/ue4/TheObject
T0=$(date +%s)
# every core compiles shaders
SHADERS="-ini:Engine:[DevOptions.Shaders]:NumUnusedShaderCompilingThreads=0,[DevOptions.Shaders]:NumUnusedShaderCompilingThreadsDuringGame=0,[DevOptions.Shaders]:PercentageUnusedShaderCompilingThreads=0"
say() { echo "=== [$(( $(date +%s) - T0 )) s] $*"; }
run_ubt() { "$UE/Engine/Build/BatchFiles/Linux/Build.sh" "$@" -project="$PROJECT" -progress 2>&1 | tee -a $R/build.log | grep -vE '^@progress|^\[[0-9]+/[0-9]+\] (Compile|Link)' ; return ${PIPESTATUS[0]}; }
# every log line is written twice by the engine, awk removes the echo
run_editor() { GLIBC_TUNABLES=glibc.rtld.dynamic_sort=2 "$UE/Engine/Binaries/Linux/$1" "$PROJECT" "${@:2}" -unattended -nopause -nosplash -stdout -FullStdOutLogOutput -NoLogTimes 2>&1 | awk '$0!=p{print} {p=$0}'; return ${PIPESTATUS[0]}; }
for s in "$@"; do
  say "$s"
  case $s in
    editor) run_ubt TheObjectEditor Linux Development > $R/screen.log; code=$?
      sed -i 's/\x1b\[[0-9;]*m//g' $R/build.log
      grep -E '(error|warning):|^Total|ERROR' $R/build.log | sort -u | head -${MAXERR:-90}
      [ $code = 0 ] || { say "editor build failed"; exit 1; } ;;
    worlds) mkdir -p $P/Content/TheObject/Worlds && tar -xJf /home/ue4/worlds.tar.xz -C $P/Content/TheObject/Worlds && cp $P/Data/Production/EPILOGUE.json $P/Content/TheObject/Worlds/ && ls $P/Content/TheObject/Worlds | wc -l ;;
    music) pip3 install -q --break-system-packages imageio-ffmpeg 2>&1 | tail -1
      python3 $P/Tools/audio/prepare_music.py "$(python3 -c 'import imageio_ffmpeg as f; print(f.get_ffmpeg_exe())')" || exit 1 ;;
    content) run_editor UE4Editor-Cmd -run=TOContent -nullrhi > $R/content.log; code=$?
      grep -E 'LogTOContent|Error|error|Fatal|Assertion|Warning: Failed' $R/content.log | grep -vE 'saved /Game' | head -${MAXERR:-120}; grep -c 'saved /Game' $R/content.log
      [ $code = 0 ] || { tail -60 $R/content.log; say "content failed $code"; exit 1; } ;;
    cook) # cooked content of the Mac game, see mac_kit.sh
      rm -rf $P/Saved/Cooked
      # the worker program has no compiler for Metal, the editor has: it compiles everything itself
      sed -i -E 's/^bAllowCompilingThroughWorkers=.*/bAllowCompilingThroughWorkers=False/' "$UE/Engine/Config/BaseEngine.ini"; grep -n '^bAllowCompilingThroughWorkers' "$UE/Engine/Config/BaseEngine.ini"
      run_editor UE4Editor-Cmd -run=Cook -TargetPlatform=MacNoEditor -unversioned -nullrhi "$SHADERS" > $R/cook.log; code=$?
      grep -E 'LogCook|LogTargetPlatformManager|LogMetal|LogShaderCompilers|Error|error|Fatal|Assertion' $R/cook.log | grep -vE 'Cooked packages [0-9]+ Packages' | cut -c1-300 | head -${MAXERR:-120}
      [ $code = 0 ] || { tail -60 $R/cook.log | cut -c1-300; say "cook failed $code"; exit 1; }
      (cd $P/Saved/Cooked/MacNoEditor && du -sh . && find . -type f | sed 's/.*\.//' | sort | uniq -c | sort -rn | head -20 && find . -type f -size +2M -exec ls -la {} + | awk '{print $5,$9}' | sort -rn | head -20) ;;
    wincook) # cooked content of the Windows game, see win_kit.sh
      rm -rf $P/Saved/Cooked/WindowsNoEditor
      # Direct3D is compiled by the worker only; it has its own Metal format, whose version need not be the one of the Mac kit
      sed -i -E 's/^bAllowCompilingThroughWorkers=.*/bAllowCompilingThroughWorkers=True/' "$UE/Engine/Config/BaseEngine.ini"; grep -n '^bAllowCompilingThroughWorkers' "$UE/Engine/Config/BaseEngine.ini"
      python3 - "$P/Binaries/Linux/UE4Editor.modules" <<'PY'
import json, sys
d = json.load(open(sys.argv[1]))
for m in ("MetalShaderFormat", "MacTargetPlatform", "MacNoEditorTargetPlatform"):
    d["Modules"].pop(m, None)
json.dump(d, open(sys.argv[1], "w"), indent=1)
print("modules:", " ".join(sorted(d["Modules"])))
PY
      W=$UE/Engine/Binaries/Linux/ShaderCompileWorker; [ -f $W.linux ] || cp $W $W.linux; cp $W.win $W
      (while sleep 120; do echo "[$(( $(date +%s) - T0 )) s] $(grep -oE 'Cooked packages [0-9]+ Packages Remain [0-9]+' $R/wincook.log | tail -1), $(ps aux | grep -c '[S]haderCompileWorker.exe') workers, $(grep -oE 'Shaders? (left|remaining).*' $R/wincook.log | tail -1)"; done) & B=$!
      run_editor UE4Editor-Cmd -run=Cook -TargetPlatform=WindowsNoEditor -unversioned -nullrhi "$SHADERS" > $R/wincook.log; code=$?
      kill $B 2>/dev/null; cp $W.linux $W
      grep -E 'LogCook|LogTargetPlatformManager|LogShaderCompilers|Error|error|Fatal|Assertion' $R/wincook.log | grep -vE 'Cooked packages [0-9]+ Packages|Loaded TargetPlatform|Requested read|shaders left to compile|shader compile jobs with' | cut -c1-300 | head -${MAXERR:-140}
      [ $code = 0 ] || { say "cook failed $code"; bash $P/Tools/ci/win_diag.sh "$UE"; exit 1; }
      (cd $P/Saved/Cooked/WindowsNoEditor && du -sh . && find . -type f | sed 's/.*\.//' | sort | uniq -c | sort -rn | head -20 && find . -type f -size +2M -exec ls -la {} + | awk '{print $5,$9}' | sort -rn | head -20) ;;
    winpak) # content of the Windows game as one file
      python3 $P/Tools/ci/pack.py "$UE" "$P" WindowsNoEditor Windows /home/ue4/win.txt || exit 1
      W=${GITHUB_WORKSPACE:-/home/ue4}/win-content; rm -rf $W; mkdir -p $W
      "$UE/Engine/Binaries/Linux/UnrealPak" $W/TheObject-WindowsNoEditor.pak -create=/home/ue4/win.txt -platform=Windows -compressionformats=Zlib -compressed -multiprocess > $R/winpak.log 2>&1; code=$?
      grep -E 'Error|error|LogPakFile: Display: (Added|Compression|Encryption|Unreal pak|Writer|Total)' $R/winpak.log | cut -c1-200 | head -20; ls -la $W
      [ $code = 0 ] || { tail -30 $R/winpak.log; say "pak failed $code"; exit 1; }
      echo "WIN_CONTENT=1" >> "${GITHUB_ENV:-/dev/null}" ;;
    linuxgame) # complete packaged game for Linux made by AutomationTool; the reference for the Mac package
      "$UE/Engine/Build/BatchFiles/RunUAT.sh" BuildCookRun -project="$PROJECT" -noP4 -platform=Linux -clientconfig=Development -build -cook -stage -pak -archive -archivedirectory=/home/ue4/linuxgame -unattended -utf8output -nodebuginfo -AdditionalCookerOptions="-nullrhi $SHADERS" > $R/uat.log 2>&1; code=$?
      grep -E 'error|Error|ERROR|WARNING|AutomationTool exiting|LogCook: Display: (Cook|Finish)' $R/uat.log | cut -c1-260 | sort -u | head -${MAXERR:-80}
      [ $code = 0 ] || { tail -50 $R/uat.log | cut -c1-260; say "linux game failed $code"; exit 1; }
      find "$UE/Engine/Programs/AutomationTool/Saved" "$HOME" -name 'PakList*.txt' 2>/dev/null | head; find /home/ue4/linuxgame -size +1M -exec ls -la {} + | awk '{print $5,$9}' | head -20 ;;
    playgame) # the autopilot walks through the packaged Linux game
      E=$(find /home/ue4/linuxgame -name 'TheObject' -type f -path '*Binaries/Linux*' | head -1); echo "$E"
      timeout 1500 "$E" TheObject -nullrhi -nosound -TORun=play -TOSpeed=12 -unattended -stdout -FullStdOutLogOutput -NoLogTimes 2>&1 | awk '$0!=p{print} {p=$0}' > $R/playgame.log; code=${PIPESTATUS[0]}
      grep -E 'TORUN|LogTheObject|Error|Fatal|Assertion' $R/playgame.log | cut -c1-300 | head -${MAXERR:-120}
      [ $code = 0 ] || { tail -40 $R/playgame.log | cut -c1-300; say "packaged game failed $code"; exit 1; } ;;
    metal) # Metal sources for the compiler of the Mac job; what it has compiled before goes into the library
      LIBS=$(find $P/Saved/Cooked/MacNoEditor -name 'ShaderArchive-*.ushaderbytecode'); [ -n "$LIBS" ] || { find $P/Saved/Cooked/MacNoEditor -iname '*shader*' | head; say "no shader library"; exit 1; }
      sudo mkdir -p /Users/Shared/to-metal /Users/Shared/to-metallib && sudo chown -R "$(id -u)" /Users/Shared/to-metal /Users/Shared/to-metallib
      python3 $P/Tools/ci/metal.py extract $LIBS /home/ue4/metal || exit 1
      tar -cf - -C /home/ue4/metal . | zstd -q -T0 -9 -f -o /Users/Shared/to-metal/src.tar.zst; ls -la /Users/Shared/to-metal | tail -1
      if [ -f /Users/Shared/to-metallib/lib.tar.zst ]; then
        mkdir -p /home/ue4/metallib && zstd -dc /Users/Shared/to-metallib/lib.tar.zst | tar -xf - -C /home/ue4/metallib
        python3 $P/Tools/ci/metal.py inject $LIBS /home/ue4/metallib || exit 1
      fi ;;
    pak) # content of the Mac game as one file
      REF=$(find "$UE/Engine/Programs/AutomationTool/Saved" "$HOME/Library" "$HOME/.config/Epic" -name 'PakList*.txt' 2>/dev/null | head -1)
      python3 $P/Tools/ci/pack.py "$UE" "$P" MacNoEditor Mac /home/ue4/mac.txt $REF || exit 1
      sudo mkdir -p /Users/Shared/to-content && sudo chown "$(id -u)" /Users/Shared/to-content && rm -f /Users/Shared/to-content/*
      "$UE/Engine/Binaries/Linux/UnrealPak" /Users/Shared/to-content/TheObject-MacNoEditor.pak -create=/home/ue4/mac.txt -platform=Mac -compressionformats=Zlib -compressed -multiprocess > $R/pak.log 2>&1; code=$?
      grep -E 'Error|error|LogPakFile: Display: (Added|Compression|Encryption|Unreal pak|Writer|Total)' $R/pak.log | cut -c1-200 | head -20; ls -la /Users/Shared/to-content
      [ $code = 0 ] || { tail -30 $R/pak.log; say "pak failed $code"; exit 1; }
      echo "MAC_CONTENT=1" >> "${GITHUB_ENV:-/dev/null}" ;;
    play) timeout 1500 "$UE/Engine/Binaries/Linux/UE4Editor" "$PROJECT" -game -nullrhi -nosound -TORun=play -TOSpeed=12 -unattended -nosplash -stdout -FullStdOutLogOutput -NoLogTimes 2>&1 | awk '$0!=p{print} {p=$0}' > $R/play.log; code=${PIPESTATUS[0]}
      grep -E 'TORUN|LogTheObject|Error|Fatal|Assertion' $R/play.log | head -${MAXERR:-150}
      [ $code = 0 ] || { tail -40 $R/play.log; say "play failed $code"; exit 1; } ;;
    views*) levels=${s#views}; levels=${levels#:}
      vulkaninfo --summary 2>/dev/null | grep -E 'deviceName|apiVersion|driverInfo' | head -4
      mkdir -p $R/views
      export VK_ICD_FILENAMES=$(ls /usr/share/vulkan/icd.d/lvp_icd*.json | head -1); export VK_DRIVER_FILES=$VK_ICD_FILENAMES
      bash $P/Tools/ci/vkfilter.sh /home/ue4/vkl && export VK_LAYER_PATH=/home/ue4/vkl VK_INSTANCE_LAYERS=VK_LAYER_TO_filter
      timeout ${VIEWS_LIMIT:-2400} "$UE/Engine/Binaries/Linux/UE4Editor" "$PROJECT" -game -vulkan -RenderOffscreen -nosound "$SHADERS" -ResX=1280 -ResY=720 -ForceRes -windowed -TOKeepWindow -TORun=views ${levels:+-TOLevels=$levels} -TOOut=$R/views -unattended -nosplash -stdout -FullStdOutLogOutput -NoLogTimes 2>&1 | awk '$0!=p{print} {p=$0}' > $R/views.log; code=${PIPESTATUS[0]}
      grep -E 'TORUN|LogTheObject|Error|Fatal|Assertion|LogShaderCompilers|Failed' $R/views.log | cut -c1-400 | head -${MAXERR:-120}
      ls $R/views | wc -l
      [ $code = 0 ] || { tail -60 $R/views.log | cut -c1-300; say "views failed $code"; exit 1; } ;;
    *) echo "unknown stage $s"; exit 2;;
  esac
done
say "all stages finished"
