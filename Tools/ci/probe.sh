#!/bin/bash
# questions to the build machine, see probe.yml
T0=$(date +%s); say() { echo "== [$(( $(date +%s) - T0 )) s] $*"; }
say "wine packages"; grep PRETTY /etc/os-release
sudo timeout 120 apt-get update -q < /dev/null > /tmp/wine.log 2>&1; echo "update $?"
sudo DEBIAN_FRONTEND=noninteractive timeout 240 apt-get install -y -q --no-install-recommends wine64 wine < /dev/null >> /tmp/wine.log 2>&1; echo "install $?"; tail -8 /tmp/wine.log | cut -c1-200
say "version"; command -v wine wine64 wine-stable wine64-stable; file -L "$(command -v wine)"; head -c 1500 "$(command -v wine)" | strings | head -40
timeout 20 wine --version < /dev/null > /tmp/v.txt 2>&1; echo "code $?"; head -5 /tmp/v.txt
ls /usr/lib/wine /usr/lib/x86_64-linux-gnu/wine 2>/dev/null | head -20
say "prefix"
export WINEDEBUG=-all WINEPREFIX=$HOME/wine WINEARCH=win64 WINEDLLOVERRIDES="mscoree,mshtml,winemenubuilder.exe=d"
timeout 200 wine wineboot -i < /dev/null > /tmp/boot.txt 2>&1; echo "code $?"; tail -5 /tmp/boot.txt | cut -c1-300; ls "$WINEPREFIX" 2>/dev/null
say "worker"; ls win-worker/Binaries/Win64 | head -30; ls win-worker/Binaries/ThirdParty/Windows/DirectX/x64 2>/dev/null
export WINEDEBUG=err+all,fixme-all
(cd win-worker/Binaries/Win64 && timeout 60 wine ./ShaderCompileWorker.exe < /dev/null > /tmp/w.txt 2>&1; echo "code $?"; head -c 3000 /tmp/w.txt | tr -d '\r')
say "processes"; ps aux | grep -iE "wine|\.exe" | grep -v grep | cut -c1-160 | head
timeout 20 wineserver -k; say "end"
