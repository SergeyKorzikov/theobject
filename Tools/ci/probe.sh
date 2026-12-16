#!/bin/bash
# How does the engine look for the graphics card of a Mac?
set -u
A="$(printf 'x-access-token:%s' "$GH_TOKEN" | base64 -w0)"; echo "::add-mask::$A"
export GIT_TERMINAL_PROMPT=0 GIT_CONFIG_COUNT=1 GIT_CONFIG_KEY_0=http.https://github.com/.extraheader GIT_CONFIG_VALUE_0="AUTHORIZATION: basic $A"
git clone -q --depth=1 --single-branch --branch 4.27.2-release https://github.com/EpicGames/UnrealEngine.git /tmp/ue 2>&1 | tail -1
cd /tmp/ue/Engine/Source/Runtime
M=Core/Private/Mac/MacPlatformMisc.cpp
echo "== A"; grep -n 'struct FGPUDescriptor' -A28 Core/Public/Mac/MacPlatformMisc.h
echo "== B"; grep -n 'GetGPUDescriptors()' $M; grep -n 'IOPCIDevice\|AGXAccelerator\|IOServiceMatching' $M
L=$(grep -n 'IOServiceMatching' $M | head -1 | cut -d: -f1); sed -n "$((L-12)),$((L+30))p" $M
echo "== C"; sed -n '236,275p;281,420p' Apple/MetalRHI/Private/MetalContext.cpp | head -60
echo "== D"; sed -n '283,330p' Apple/MetalRHI/Private/MetalRHI.cpp
