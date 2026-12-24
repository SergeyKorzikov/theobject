#!/bin/bash
# What has to be known before the engine is compiled on a Windows machine?
set -u
A="$(printf 'x-access-token:%s' "$GH_TOKEN" | base64 -w0)"; echo "::add-mask::$A"
export GIT_TERMINAL_PROMPT=0 GIT_CONFIG_COUNT=1 GIT_CONFIG_KEY_0=http.https://github.com/.extraheader GIT_CONFIG_VALUE_0="AUTHORIZATION: basic $A"
H=$PWD
git clone -q --depth=1 --single-branch --branch 4.27.2-release https://github.com/EpicGames/UnrealEngine.git /tmp/ue 2>&1 | tail -1
mkdir -p /tmp/manifest && gh release download 4.27.2-release --repo EpicGames/UnrealEngine --pattern Commit.gitdeps.xml --dir /tmp/manifest --clobber
echo "== A deps"; python3 $H/Tools/ci/mac/gitdeps.py /tmp/manifest/Commit.gitdeps.xml /tmp/ue $H/Tools/ci/win/deps.txt --list
cd /tmp/ue/Engine/Source
echo "== B sizes"; du -sm /tmp/ue/Engine/* 2>/dev/null | sort -rn | head -20; du -sm * | sort -rn | head; find . -type f | wc -l; du -sm Runtime/* | sort -rn | head -5
echo "== C RHI"; cat Runtime/RHI/RHI.Build.cs | sed -n 1,90p
echo "== D launch"; sed -n 1,190p Runtime/Launch/Launch.Build.cs
echo "== E worker"; cat Programs/ShaderCompileWorker/*.cs; sed -n 1,140p Developer/TargetPlatform/TargetPlatform.Build.cs
echo "== F cores"; grep -n 'ProcessorCount' -r Programs/UnrealBuildTool --include=*.cs | cut -c1-200 | head -30
echo "== G warnings"; grep -n '/WX\|/wd4\|TreatWarnings\|bEnableUndefined' Programs/UnrealBuildTool/Platform/Windows/VCToolChain.cs | cut -c1-160 | head -50
echo "== H xml"; grep -n 'XmlConfigFile' -A6 Programs/UnrealBuildTool/Platform/Windows/UEBuildWindows.cs | grep -E 'public|Xml' | head -40
echo "== I uht"; grep -n 'IsHeaderToolUpToDate\|UnrealHeaderTool\|NoBuildUHT\|bBuildUHT\|IgnoreUHT\|SkipUHT' -r Programs/UnrealBuildTool/System/ExternalExecution.cs Programs/UnrealBuildTool/Configuration/*.cs | cut -c1-200 | head -30
echo "== J local device"; sed -n 1,60p Developer/Windows/WindowsTargetPlatform/Private/LocalPcTargetDevice.h
echo "== K prereq"; grep -rn 'AppLocalPrereq\|XAudio2_9\|XAudio2_7' Runtime/Windows/XAudio2/*.cs Runtime/Windows/AudioMixerXAudio2/*.cs ThirdParty/Windows/XAudio2_9/*.cs Runtime/Windows/XAudio2/Private/*.cpp Runtime/Windows/AudioMixerXAudio2/Private/*.cpp 2>/dev/null | cut -c1-200 | head -30
ls ../Binaries/ThirdParty 2>/dev/null | head -60
