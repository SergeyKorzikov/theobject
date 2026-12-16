#!/bin/bash
# The Mac side of the build tool.
set -u
A="$(printf 'x-access-token:%s' "$GH_TOKEN" | base64 -w0)"; echo "::add-mask::$A"
export GIT_TERMINAL_PROMPT=0 GIT_CONFIG_COUNT=1 GIT_CONFIG_KEY_0=http.https://github.com/.extraheader GIT_CONFIG_VALUE_0="AUTHORIZATION: basic $A"
git clone -q --depth=1 --single-branch --branch 4.27.2-release https://github.com/EpicGames/UnrealEngine.git /tmp/ue 2>&1 | tail -1
cd /tmp/ue/Engine/Source/Programs/UnrealBuildTool
show() { echo "----- $1 $2"; sed -n "$2p" "$1"; }
show Platform/Mac/MacToolChain.cs 420,475
show Platform/Mac/MacToolChain.cs 690,1010
show Platform/Mac/UEBuildMac.cs 60,441
