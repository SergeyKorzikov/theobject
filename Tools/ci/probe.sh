#!/bin/bash
# How does the engine look for the graphics card of a Mac?
set -u
A="$(printf 'x-access-token:%s' "$GH_TOKEN" | base64 -w0)"; echo "::add-mask::$A"
export GIT_TERMINAL_PROMPT=0 GIT_CONFIG_COUNT=1 GIT_CONFIG_KEY_0=http.https://github.com/.extraheader GIT_CONFIG_VALUE_0="AUTHORIZATION: basic $A"
git clone -q --depth=1 --single-branch --branch 4.27.2-release https://github.com/EpicGames/UnrealEngine.git /tmp/ue 2>&1 | tail -1
cd /tmp/ue/Engine/Source/Runtime
M=Core/Private/Mac/MacPlatformMisc.cpp
echo "== A"; L=$(grep -n 'No GPUs found' $M | head -1 | cut -d: -f1); sed -n "$((L-95)),$((L+12))p" $M
echo "== B"; F=$(grep -rln 'GetGPUDescriptors' Apple | head -3); echo $F; for f in $F; do grep -n 'GetGPUDescriptors' $f; done
grep -n 'GetMTLDevice(uint32' -A75 Apple/MetalRHI/Private/MetalContext.cpp | head -90
echo "== C"; grep -n 'setMainMenu' -r ApplicationCore Core Slate* | head
