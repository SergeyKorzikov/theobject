#!/bin/bash
# The Mac side of the build tool.
set -u
A="$(printf 'x-access-token:%s' "$GH_TOKEN" | base64 -w0)"; echo "::add-mask::$A"
export GIT_TERMINAL_PROMPT=0 GIT_CONFIG_COUNT=1 GIT_CONFIG_KEY_0=http.https://github.com/.extraheader GIT_CONFIG_VALUE_0="AUTHORIZATION: basic $A"
git clone -q --depth=1 --single-branch --branch 4.27.2-release https://github.com/EpicGames/UnrealEngine.git /tmp/ue 2>&1 | tail -1
cd /tmp/ue/Engine/Source/Programs/UnrealBuildTool
show() { echo "----- $1 $2"; sed -n "$2p" "$1"; }
grep -rn 'WriteOutdatedActions\|"-WriteActions\|JsonExport\|WriteActionGraph\|ExportJson' --include=*.cs . | head -20
show Platform/Apple/AppleToolChain.cs 20,330
grep -n 'BuildHostPlatform' -r Platform/Mac Platform/Apple System/*.cs Configuration/UEBuildTarget.cs Modes/BuildMode.cs | head -60
grep -n 'public bool b\(Compile\|Use\|With\|Build\|Force\|Enable\|Omit\|Disable\|Legacy\)' Configuration/TargetRules.cs | sed 's/ \+/ /g' | head -130
show Platform/Mac/MacToolChain.cs 1010,1130
