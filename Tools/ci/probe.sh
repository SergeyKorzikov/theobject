#!/bin/bash
# What does a Mac cook on Linux need, and how large is the Mac game target?
set -u
A="$(printf 'x-access-token:%s' "$GH_TOKEN" | base64 -w0)"; echo "::add-mask::$A"
export GIT_TERMINAL_PROMPT=0 GIT_CONFIG_COUNT=1 GIT_CONFIG_KEY_0=http.https://github.com/.extraheader GIT_CONFIG_VALUE_0="AUTHORIZATION: basic $A"
time git clone -q --depth=1 --single-branch --branch 4.27.2-release https://github.com/EpicGames/UnrealEngine.git /tmp/ue 2>&1 | tail -1
cd /tmp/ue/Engine; du -sh /tmp/ue /tmp/ue/Engine/Source | cat
show() { echo "----- $1 $2"; sed -n "$2p" "$1"; }
echo "== platform modules"; find Source/Developer Source/Runtime -path '*Mac*' -name '*.Build.cs' | head -40; find Source/Developer/Apple Source/Runtime/Apple -name '*.Build.cs'
cat Source/Developer/Mac/MacTargetPlatform/*.Build.cs | grep -v '^//' ; ls -la Source/Developer/Mac/MacTargetPlatform/* Source/Developer/Mac/* | head -40
cat Source/Developer/Apple/MetalShaderFormat/MetalShaderFormat.Build.cs; ls -la Source/Developer/Apple/MetalShaderFormat/Private Source/Developer/Apple/MetalShaderFormat/Public 2>/dev/null
echo "== how target platforms are found"; grep -n 'FindModules\|TargetPlatform"\|PlatformControls\|-TargetPlatform\|bIsBuildMachine\|noshaderworker' Source/Developer/TargetPlatform/Private/TargetPlatformManagerModule.cpp | head -40
echo "== metal and PLATFORM"; grep -rn 'PLATFORM_MAC\|PLATFORM_WINDOWS\|PLATFORM_LINUX\|PLATFORM_DESKTOP' Source/Developer/Apple/MetalShaderFormat Source/Developer/Mac/MacTargetPlatform | head -60
