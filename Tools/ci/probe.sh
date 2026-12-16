#!/bin/bash
# Is the Metal backend part of the prebuilt Linux libraries?
set -u
Tools/ci/fetch_engine.sh /tmp/ue --wildcards '*hlslcc*' '*ShaderConductor/*Linux*' '*SPIRVReflect*' '*MetalShaderFormat*' '*MacTargetPlatform*' '*MacNoEditor*' '*ShaderCompilerCommon.Build.cs' '*Runtime/Apple/MetalRHI/Public*' '*Engine/Config/Mac/*' 2>&1 | tail -2
cd /tmp/ue/Engine; find . -type d | grep -iE 'hlslcc|SPIRVReflect|MetalShaderFormat|MacTarget|MacNoEd|MetalRHI|Config/Mac' | grep -v '/src/' | head -50
for l in $(find . -name 'libhlslcc*.a'); do echo "$l $(stat -c %s $l)"; nm -C $l 2>/dev/null | grep -iE ' T .*Metal' | head -12; done
cat Source/Developer/ShaderCompilerCommon/ShaderCompilerCommon.Build.cs | grep -v '^//'
find . -name '*etalBackend*' | head; ls Config/Mac
