#!/bin/bash
# questions to the build machine, see probe.yml
T0=$(date +%s); say() { echo "== [$(( $(date +%s) - T0 )) s] $*"; }
A=$(printf 'x-access-token:%s' "$GH_TOKEN" | base64 -w0); echo "::add-mask::$A"
export GIT_TERMINAL_PROMPT=0 GIT_CONFIG_COUNT=1 GIT_CONFIG_KEY_0=http.https://github.com/.extraheader GIT_CONFIG_VALUE_0="AUTHORIZATION: basic $A"
say "sources"; cd "$RUNNER_TEMP"
git clone -q --depth=1 --single-branch --no-checkout --filter=blob:none --branch 4.27.2-release https://github.com/EpicGames/UnrealEngine.git ue && cd ue
git sparse-checkout init --cone && git sparse-checkout set Engine/Source/Runtime/Renderer Engine/Source/Runtime/RenderCore Engine/Source/Runtime/RHI Engine/Source/Runtime/Engine/Private/ShaderCompiler Engine/Config Engine/Source/Runtime/Launch && git checkout -q 4.27.2-release
say "the missing shader"; F=$(grep -rln 'class FPackedMaterialClosestHitPayloadMS' Engine/Source/Runtime | head -1); echo "$F"; grep -n -A16 'class FPackedMaterialClosestHitPayloadMS' "$F" | cut -c1-160
say "who asks only what the platform can do"; grep -rn 'RHISupportsRayTracingShaders' Engine/Source/Runtime --include=*.cpp --include=*.h | cut -c1-190 | head -40
say "shaders of ray tracing whose own rule does not ask the project"
grep -rnE -A1 'static bool ShouldCompilePermutation' Engine/Source/Runtime/Renderer/Private/RayTracing Engine/Source/Runtime/Renderer/Private/PathTracing* >/dev/null
say "platform table"; grep -rn 'GetSupportsRayTracing\|bSupportsRayTracing' Engine/Source/Runtime/RHI Engine/Config | cut -c1-190 | head -20
grep -n -A24 'ShaderPlatform PCD3D_SM5\]' Engine/Config/Windows/DataDrivenPlatformInfo.ini | head -40
say "the check at the start"; F=$(grep -rl "Please make sure cooking was successful" Engine/Source/Runtime | head -1); echo "$F"; git show HEAD:Engine/Source/Runtime/Engine/Private/ShaderCompiler/ShaderCompiler.cpp > /tmp/sc.cpp 2>/dev/null; grep -n -B22 -A6 "Please make sure cooking was successful" /tmp/sc.cpp | cut -c1-170 | head -60
say "end"
