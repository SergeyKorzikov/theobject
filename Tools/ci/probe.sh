#!/bin/bash
# Why is MacNoEditor not among the available target platforms?
set -u
A="$(printf 'x-access-token:%s' "$GH_TOKEN" | base64 -w0)"; echo "::add-mask::$A"
export GIT_TERMINAL_PROMPT=0 GIT_CONFIG_COUNT=1 GIT_CONFIG_KEY_0=http.https://github.com/.extraheader GIT_CONFIG_VALUE_0="AUTHORIZATION: basic $A"
git clone -q --depth=1 --single-branch --branch 4.27.2-release https://github.com/EpicGames/UnrealEngine.git /tmp/ue 2>&1 | tail -1
cd /tmp/ue/Engine
echo "== ini"; cat Config/Mac/DataDrivenPlatformInfo.ini; grep -n 'Enabled' Config/*/DataDrivenPlatformInfo.ini | head -20
echo "== code"; grep -rn 'bEnabledForUse\|EnabledForUse' Source/Developer Source/Runtime/Core --include=*.cpp --include=*.h | head -30
F=$(grep -rln 'bEnabledForUse' Source/Developer Source/Runtime --include=*.cpp | head -3); echo $F
for f in $F; do grep -n -B3 -A12 'bEnabledForUse =' $f | head -70; done
grep -n 'UE_BUILD\|PLATFORM_\|WITH_' Source/Runtime/Core/Private/Misc/DataDrivenPlatformInfoRegistry.cpp | head -30
