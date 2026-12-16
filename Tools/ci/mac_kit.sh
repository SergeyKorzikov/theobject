#!/bin/bash
# mac_kit.sh ENGINE PROJECT
# Teaches the Linux editor to cook for macOS: the target platform modules of the engine and its Metal shader format are
# compiled as modules of the project. Nothing of the engine is stored in the repository, the sources are taken from the
# engine copy of the build machine. There is no Apple compiler on Linux, so the Metal shaders are kept as text.
set -euo pipefail
S=$1/Engine/Source; K=$2/Source/MacKit
# the editor offers a platform only on the hosts that its description names
I=$1/Engine/Config/Mac/DataDrivenPlatformInfo.ini; chmod u+w "$I"
grep -q '^Linux:bIsEnabled=false' "$I" && sed -i 's/^Linux:bIsEnabled=false/Linux:bIsEnabled=true/' "$I"
mkdir -p "$K"
cp -r "$S/Developer/Mac/MacTargetPlatform" "$S/Developer/Mac/MacNoEditorTargetPlatform" "$S/Developer/Apple/MetalShaderFormat" "$K/"
chmod -R u+w "$K"
M=$K/MetalShaderFormat
# reflection of SPIR-V: one C file that the engine ships prebuilt only for Mac and Windows
R=repos/EpicGames/UnrealEngine/contents/Engine/Source/ThirdParty/SPIRV-Reflect/SPIRV-Reflect
for f in spirv_reflect.c spirv_reflect.h include/spirv/unified1/spirv.h; do
  mkdir -p "$M/Private/$(dirname $f)"
  gh api -H 'Accept: application/vnd.github.raw' "$R/$f?ref=4.27.2-release" > "$M/Private/$f"
done
mv "$M/Private/spirv_reflect.c" "$M/Private/SpirvReflect.cpp"
change() { grep -q -- "$2" "$1" || { echo "mac_kit: pattern not found in $1: $2"; exit 1; }; sed -i "s@$2@$3@" "$1"; }
change "$M/Private/MetalDerivedData.cpp" '^#if PLATFORM_MAC || PLATFORM_WINDOWS' '#if PLATFORM_MAC || PLATFORM_WINDOWS || PLATFORM_LINUX'
change "$M/Private/MetalShaderCompiler.cpp" '^#if !(PLATFORM_MAC || PLATFORM_WINDOWS)' '#if !(PLATFORM_MAC || PLATFORM_WINDOWS || PLATFORM_LINUX)'
change "$M/Private/MetalShaderCompiler.cpp" 'return !bArchiving \&\& bDebug;' 'return true; // text shaders'
change "$M/Private/MetalShaderFormat.cpp" 'EMetalToolchainStatus Result = DoWindowsSetup();' 'EMetalToolchainStatus Result = EMetalToolchainStatus::ToolchainNotFound;'
# module rules: warnings of newer compilers do not stop the build
for m in MacTargetPlatform MacNoEditorTargetPlatform MetalShaderFormat; do
  change "$K/$m/$m.Build.cs" ': base(Target)' ': base(Target) /\* kit \*/'
  python3 - "$K/$m/$m.Build.cs" <<'PY'
import sys
p = sys.argv[1]
s = open(p).read()
i = s.index('{', s.index('/* kit */'))
s = s[:i + 1] + '\n\t\tShadowVariableWarningLevel = WarningLevel.Off;\n\t\tbEnableUndefinedIdentifierWarnings = false;\n\t\tPCHUsage = PCHUsageMode.NoPCHs;\n\t\tbUseUnity = false;\n' + s[i + 1:]
# folders of the engine are named from its root, the modules now live in the project
for folder in ('Runtime/Apple/MetalRHI/Public', 'Developer/DerivedDataCache/Public', 'Developer/Mac/MacTargetPlatform/Private'):
    s = s.replace('"%s"' % folder, 'EngineDirectory + "/Source/%s"' % folder)
open(p, 'w').write(s)
PY
done
echo "mac kit ready: $(find "$K" -type f | wc -l) files"
