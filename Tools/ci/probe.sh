#!/bin/bash
# What does the engine need for a Windows game that is planned and cooked on Linux?
set -u
A="$(printf 'x-access-token:%s' "$GH_TOKEN" | base64 -w0)"; echo "::add-mask::$A"
export GIT_TERMINAL_PROMPT=0 GIT_CONFIG_COUNT=1 GIT_CONFIG_KEY_0=http.https://github.com/.extraheader GIT_CONFIG_VALUE_0="AUTHORIZATION: basic $A"
git clone -q --depth=1 --single-branch --branch 4.27.2-release https://github.com/EpicGames/UnrealEngine.git /tmp/ue 2>&1 | tail -1
cd /tmp/ue/Engine/Source
echo "== A files"; ls Developer/Windows Developer/Windows/WindowsTargetPlatform/* Developer/Windows/WindowsNoEditorTargetPlatform/* Developer/Windows/ShaderFormatD3D/*; wc -l Developer/Windows/WindowsTargetPlatform/*/*
echo "== B target platform"; cat Developer/Windows/WindowsTargetPlatform/Private/GenericWindowsTargetPlatform.h | sed -n 1,420p
echo "== C module"; cat Developer/Windows/WindowsNoEditorTargetPlatform/Private/*.cpp Developer/Windows/WindowsNoEditorTargetPlatform/*.cs Developer/Windows/WindowsTargetPlatform/*.cs
echo "== D worker"; grep -n 'ParentProcess' -B2 -A14 Programs/ShaderCompileWorker/Private/ShaderCompileWorker.cpp | sed -n 1,120p
echo "== E formats"; grep -n 'UE_SHADER\|GetVersion\|NAME_\|Version' Developer/Windows/ShaderFormatD3D/Private/ShaderFormatD3D.cpp | head -60
echo "== F compilers"; grep -n 'VisualStudio2022\|VisualStudio2019\|14\.2\|14\.3' Programs/UnrealBuildTool/Platform/Windows/UEBuildWindows.cs | head -60
echo "== G worker name"; grep -n 'ShaderCompileWorkerName' Runtime/Engine/Private/ShaderCompiler/ShaderCompiler.cpp | head -20
echo "== H info"; cat ../Config/Windows/DataDrivenPlatformInfo.ini | head -40
echo "== I warp"; grep -n 'Software\|0x1414\|Basic Render' Runtime/Windows/D3D11RHI/Private/Windows/WindowsD3D11Device.cpp | head -40
