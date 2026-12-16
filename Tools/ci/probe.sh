#!/bin/bash
# How does the engine look for the graphics card of a Mac?
set -u
A="$(printf 'x-access-token:%s' "$GH_TOKEN" | base64 -w0)"; echo "::add-mask::$A"
export GIT_TERMINAL_PROMPT=0 GIT_CONFIG_COUNT=1 GIT_CONFIG_KEY_0=http.https://github.com/.extraheader GIT_CONFIG_VALUE_0="AUTHORIZATION: basic $A"
git clone -q --depth=1 --single-branch --branch 4.27.2-release https://github.com/EpicGames/UnrealEngine.git /tmp/ue 2>&1 | tail -1
cd /tmp/ue/Engine/Source/Runtime
M=Core/Private/Mac/MacPlatformMisc.cpp
echo "== A"; F=$(grep -rl 'struct.*FGPUDescriptor' Core/Public ApplicationCore/Public | head -1); echo $F; grep -n 'struct.*FGPUDescriptor' -A24 $F
echo "== B"; sed -n '1172,1184p;1200,1260p;1300,1375p' $M
echo "== C"; grep -n '#include\|#import' $M | head -40
