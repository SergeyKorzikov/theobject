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
      run_editor UE4Editor-Cmd -run=Cook -TargetPlatform=MacNoEditor -unversioned -nullrhi "$SHADERS" > $R/cook.log; code=$?
      grep -E 'LogCook|LogTargetPlatformManager|LogMetal|LogShaderCompilers|Error|error|Fatal|Assertion' $R/cook.log | grep -vE 'Cooked packages [0-9]+ Packages' | cut -c1-300 | head -${MAXERR:-120}
      [ $code = 0 ] || { tail -60 $R/cook.log | cut -c1-300; say "cook failed $code"; exit 1; }
      (cd $P/Saved/Cooked/MacNoEditor && du -sh . && find . -type f | sed 's/.*\.//' | sort | uniq -c | sort -rn | head -20 && find . -type f -size +2M -exec ls -la {} + | awk '{print $5,$9}' | sort -rn | head -20) ;;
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
