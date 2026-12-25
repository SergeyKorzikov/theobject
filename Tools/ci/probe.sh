#!/bin/bash
# questions to the build machine, see probe.yml
T0=$(date +%s); say() { echo "== [$(( $(date +%s) - T0 )) s] $*"; }
A=$(printf 'x-access-token:%s' "$GH_TOKEN" | base64 -w0); echo "::add-mask::$A"
export GIT_TERMINAL_PROMPT=0 GIT_CONFIG_COUNT=1 GIT_CONFIG_KEY_0=http.https://github.com/.extraheader GIT_CONFIG_VALUE_0="AUTHORIZATION: basic $A"
say "sources"; cd "$RUNNER_TEMP"
git clone -q --depth=1 --single-branch --no-checkout --filter=blob:none --branch 4.27.2-release https://github.com/EpicGames/UnrealEngine.git ue && cd ue
git sparse-checkout init --cone && git sparse-checkout set Engine/Source/Runtime/Windows Engine/Source/Runtime/D3D12RHI Engine/Source/Runtime/Core/Private/Windows Engine/Source/Runtime/Launch Engine/Source/Runtime/ApplicationCore Engine/Source/ThirdParty/Windows Engine/Source/Runtime/RHI Engine/Source/Runtime/Slate Engine/Source/Runtime/SlateRHIRenderer Engine/Source/Programs/UnrealBuildTool && git checkout -q 4.27.2-release
say "who calls the shader compiler of Direct3D"
grep -rnE '\bD3D(Compile|Reflect|CreateBlob|Disassemble|GetBlobPart|StripShader|GetInputSignatureBlob|Preprocess|SetBlobPart|GetDebugInfo)\w*\s*\(' Engine/Source/Runtime --include=*.cpp --include=*.h | cut -c1-200 | head -20
say "loading of libraries when they are used"
grep -rnE 'DliNotifyHook|DliFailureHook|delayimp' Engine/Source/Runtime Engine/Source/Programs/UnrealBuildTool --include=*.cpp --include=*.h --include=*.cs | cut -c1-200 | head -20
say "rules"; grep -rnE 'd3dcompiler|D3DCOMPILER' Engine/Source --include=*.cs --include=*.cpp --include=*.h | cut -c1-200 | head -20
say "files of the engine"; GIT_CONFIG_COUNT=0 gh release download 4.27.2-release --repo EpicGames/UnrealEngine --pattern Commit.gitdeps.xml --dir . && grep -oiE 'Name="[^"]*(d3dcompiler_|AppLocalDependencies/Win64/DirectX)[^"]*"' Commit.gitdeps.xml | head -20
say "end"
