#!/bin/bash
# The ShaderConductor path of the Metal format.
set -u
A="$(printf 'x-access-token:%s' "$GH_TOKEN" | base64 -w0)"; echo "::add-mask::$A"
export GIT_TERMINAL_PROMPT=0 GIT_CONFIG_COUNT=1 GIT_CONFIG_KEY_0=http.https://github.com/.extraheader GIT_CONFIG_VALUE_0="AUTHORIZATION: basic $A"
git clone -q --depth=1 --single-branch --branch 4.27.2-release https://github.com/EpicGames/UnrealEngine.git /tmp/ue 2>&1 | tail -1
cd /tmp/ue/Engine/Source
show() { echo "----- $1 $2"; sed -n "$2p" "$1"; }
D=Developer/Apple/MetalShaderFormat/Private
show $D/MetalShaderFormat.cpp 270,345
show $D/MetalShaderFormat.cpp 480,760
show $D/MetalDerivedData.cpp 375,470
show $D/MetalDerivedData.cpp 1780,1960
show $D/MetalShaderCompiler.cpp 690,812
show $D/MetalShaderCompiler.cpp 1335,1480
grep -n 'PLATFORM_\|dlopen\|LoadLibrary' Developer/ShaderCompilerCommon/Private/ShaderConductorContext.cpp | head -20
cat ThirdParty/ShaderConductor/ShaderConductor.Build.cs | grep -v '^//' | head -70
cat ThirdParty/SPIRV-Reflect/SPIRVReflect.Build.cs; ls ThirdParty/SPIRV-Reflect/SPIRV-Reflect ThirdParty/SPIRV-Reflect/SPIRV-Reflect/include 2>/dev/null
