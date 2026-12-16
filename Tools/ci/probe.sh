#!/bin/bash
# Mac cook on Linux: the remaining platform switches, and how the platform modules are looked up.
set -u
A="$(printf 'x-access-token:%s' "$GH_TOKEN" | base64 -w0)"; echo "::add-mask::$A"
export GIT_TERMINAL_PROMPT=0 GIT_CONFIG_COUNT=1 GIT_CONFIG_KEY_0=http.https://github.com/.extraheader GIT_CONFIG_VALUE_0="AUTHORIZATION: basic $A"
git clone -q --depth=1 --single-branch --branch 4.27.2-release https://github.com/EpicGames/UnrealEngine.git /tmp/ue 2>&1 | tail -1
cd /tmp/ue/Engine/Source
show() { echo "----- $1 $2"; sed -n "$2p" "$1"; }
D=Developer/Apple/MetalShaderFormat/Private
grep -n -A12 'bool CompileProcessAllowsRuntimeShaderCompiling' -r $D | head -20
show $D/MetalShaderFormat.cpp 245,275
show $D/MetalShaderFormat.cpp 380,475
show $D/MetalShaderFormat.h 225,262
show Developer/Mac/MacTargetPlatform/Private/GenericMacTargetPlatform.h 25,420
cat Developer/Mac/MacNoEditorTargetPlatform/MacNoEditorTargetPlatform.Build.cs Developer/Mac/MacNoEditorTargetPlatform/Private/*.cpp | grep -v '^//'
show Developer/TargetPlatform/Private/TargetPlatformManagerModule.cpp 655,760
ls Developer/Mac/MacTargetPlatform/Private Developer/Mac/MacTargetPlatform/Classes
