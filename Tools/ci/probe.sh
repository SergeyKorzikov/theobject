#!/bin/bash
# Format of the shader library.
set -u
A="$(printf 'x-access-token:%s' "$GH_TOKEN" | base64 -w0)"; echo "::add-mask::$A"
export GIT_TERMINAL_PROMPT=0 GIT_CONFIG_COUNT=1 GIT_CONFIG_KEY_0=http.https://github.com/.extraheader GIT_CONFIG_VALUE_0="AUTHORIZATION: basic $A"
git clone -q --depth=1 --single-branch --branch 4.27.2-release https://github.com/EpicGames/UnrealEngine.git /tmp/ue 2>&1 | tail -1
cd /tmp/ue/Engine/Source
show() { echo "----- $1 $2"; sed -n "$2p" "$1"; }
F=$(find Runtime/RenderCore -name 'ShaderCodeArchive.h'); grep -n 'struct\|operator\|Ar <<\|uint\|TArray\|FHashTable\|int32 ' $F | head -80
grep -n 'GShaderCodeArchiveVersion\|GShaderPipelineArchiveVersion' -r Runtime/RenderCore | head
grep -n 'FSerializedShaderArchive::Serialize\|FSerializedShaderArchive::Save' -A28 Runtime/RenderCore/Private/ShaderCodeArchive.cpp | head -120
grep -n 'CompressionFormat\|CompressMemory\|UncompressMemory' -r Runtime/RenderCore/Private/Shader*.cpp Runtime/Engine/Private/ShaderCompiler/*.cpp | head -30
grep -n 'bShareMaterialShaderCode\|ShaderArchive-\|GetCodeArchiveFilename' -r Runtime/RenderCore/Private/ShaderCodeLibrary.cpp | head
D=Runtime/Apple/MetalRHI
grep -n 'OfflineCompiledFlag\|bHasShaderSource\|NewLibrary\|SetLanguageVersion\|SetFastMath' -r $D/Private/Shaders $D/Private/*.cpp | head -40
