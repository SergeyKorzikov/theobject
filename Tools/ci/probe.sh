#!/bin/bash
# How a packaged Mac game finds its files and names itself.
set -u
A="$(printf 'x-access-token:%s' "$GH_TOKEN" | base64 -w0)"; echo "::add-mask::$A"
export GIT_TERMINAL_PROMPT=0 GIT_CONFIG_COUNT=1 GIT_CONFIG_KEY_0=http.https://github.com/.extraheader GIT_CONFIG_VALUE_0="AUTHORIZATION: basic $A"
git clone -q --depth=1 --single-branch --branch 4.27.2-release https://github.com/EpicGames/UnrealEngine.git /tmp/ue 2>&1 | tail -1
cd /tmp/ue/Engine/Source
show() { echo "----- $1 $2"; sed -n "$2p" "$1"; }
grep -n 'BaseDir()' Runtime/Core/Private/Mac/MacPlatformProcess.cpp; L=$(grep -n 'FMacPlatformProcess::BaseDir()' Runtime/Core/Private/Mac/MacPlatformProcess.cpp | head -1 | cut -d: -f1); show Runtime/Core/Private/Mac/MacPlatformProcess.cpp $L,$((L+75))
grep -n 'UserDir\|UserSettingsDir\|ApplicationSettingsDir\|UserLogsDir\|RootDir' Runtime/Core/Private/Mac/*.cpp | head -20
cat Runtime/Launch/Resources/Mac/Info.plist
L=$(grep -n 'StageAppBundle\|void GetFilesToDeployOrStage' Programs/AutomationTool/Mac/MacPlatform.Automation.cs | head -1 | cut -d: -f1); show Programs/AutomationTool/Mac/MacPlatform.Automation.cs $L,$((L+190))
grep -n 'Paravirtual\|"Apple\|IsVendorNVIDIA\|VendorId = \|GetName()' -r Runtime/Apple/MetalRHI/Private/*.cpp | head -40
