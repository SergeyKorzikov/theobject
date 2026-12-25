#!/bin/bash
# questions to the build machine, see probe.yml
T0=$(date +%s); say() { echo "== [$(( $(date +%s) - T0 )) s] $*"; }
A=$(printf 'x-access-token:%s' "$GH_TOKEN" | base64 -w0); echo "::add-mask::$A"
export GIT_TERMINAL_PROMPT=0 GIT_CONFIG_COUNT=1 GIT_CONFIG_KEY_0=http.https://github.com/.extraheader GIT_CONFIG_VALUE_0="AUTHORIZATION: basic $A"
say "sources"; cd "$RUNNER_TEMP"
git clone -q --depth=1 --single-branch --no-checkout --filter=blob:none --branch 4.27.2-release https://github.com/EpicGames/UnrealEngine.git ue && cd ue
git sparse-checkout init --cone && git sparse-checkout set Engine/Source/Runtime/Apple/MetalRHI Engine/Source/Runtime/Engine/Private/Rendering && git checkout -q 4.27.2-release
M=Engine/Source/Runtime/Apple/MetalRHI/Private
say "rows of a long buffer"; grep -n -B34 -A22 'widest possible linear' $M/MetalVertexBuffer.cpp | cut -c1-150
say "when texture buffers are used"; grep -n -B4 -A3 'EMetalFeaturesTextureBuffers;' $M/*.cpp | cut -c1-190 | head -40
say "maximum"; grep -rn 'GMaxTextureDimensions *=' $M | cut -c1-160 | head
say "size of the buffer"; grep -n 'Align(' $M/MetalVertexBuffer.cpp | cut -c1-170 | head -30
say "end"
