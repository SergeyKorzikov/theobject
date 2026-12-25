#!/bin/bash
# win_kit.sh ENGINE PROJECT WORKER
# Teaches the Linux editor to cook for Windows: the target platform module of the engine is compiled as a module of the
# project, Direct3D shaders are compiled by the shader worker for Windows (made by the job win.yml) that runs under Wine.
# Nothing of the engine is stored in the repository.
set -euo pipefail
UE=$1; S=$1/Engine/Source; K=$2/Source/WinKit; W=$3
get() { # a file of the engine, from this machine or from the repository of Epic Games
  if [ -f "$S/$1" ]; then cat "$S/$1"; else gh api -H 'Accept: application/vnd.github.raw' "repos/EpicGames/UnrealEngine/contents/Engine/Source/$1?ref=4.27.2-release"; fi; }
# the editor offers a platform only on the hosts that its description names
I=$UE/Engine/Config/Windows/DataDrivenPlatformInfo.ini; chmod u+w "$I"
python3 - "$I" <<'PY'
import sys
p = sys.argv[1]
s = open(p, encoding='utf-8', errors='surrogateescape', newline='').read()
i = s.index('[PlatformInfo WindowsNoEditor]')
j = s.find('\n[', i + 5)
j = len(s) if j < 0 else j
b = s[i:j].replace('Linux:bIsEnabled=false', 'Linux:bIsEnabled=true')
assert b != s[i:j], 'the description of the platform has changed'
open(p, 'w', encoding='utf-8', errors='surrogateescape', newline='').write(s[:i] + b + s[j:])
PY
M=$K/WindowsNoEditorTargetPlatform; D=$K/ShaderFormatD3D; mkdir -p "$M/Private" "$D/Private"
get Developer/Windows/WindowsNoEditorTargetPlatform/Private/WindowsNoEditorTargetPlatformModule.cpp > "$M/Private/WindowsNoEditorTargetPlatformModule.cpp"
get Developer/Windows/WindowsTargetPlatform/Private/GenericWindowsTargetPlatform.h > "$M/Private/GenericWindowsTargetPlatform.h"
# a Windows machine beside the editor does not exist here
cat > "$M/Private/LocalPcTargetDevice.h" <<'H'
#pragma once
#include "CoreMinimal.h"
#include "Interfaces/ITargetDevice.h"
#include "Windows/WindowsPlatformProperties.h"
H
cat > "$M/WindowsNoEditorTargetPlatform.Build.cs" <<'CS'
using UnrealBuildTool;

public class WindowsNoEditorTargetPlatform : ModuleRules
{
	public WindowsNoEditorTargetPlatform(ReadOnlyTargetRules Target) : base(Target)
	{
		ShadowVariableWarningLevel = WarningLevel.Off;
		bEnableUndefinedIdentifierWarnings = false;
		PCHUsage = PCHUsageMode.NoPCHs;
		bUseUnity = false;
		PrivateDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "TargetPlatform", "DesktopPlatform", "Engine", "RHI", "RenderCore" });
		PrivateIncludePathModuleNames.Add("TextureCompressor");
	}
}
CS
V=$(get Developer/Windows/ShaderFormatD3D/Private/ShaderFormatD3D.cpp | grep -oE 'UE_SHADER_PCD3D_SM5_VER = [0-9]+' | grep -oE '[0-9]+$')
E=$(get Developer/Windows/ShaderFormatD3D/Private/ShaderFormatD3D.cpp | grep -oE 'UE_SHADER_PCD3D_ES3_1_VER = [0-9]+' | grep -oE '[0-9]+$')
[ -n "$V" ] && [ -n "$E" ] || { echo "win_kit: versions of the shader formats"; exit 1; }
cat > "$D/Private/ShaderFormatD3D.cpp" <<CPP
// The editor only has to know the format, the compiler itself is the worker for Windows.
#include "CoreMinimal.h"
#include "RHI.h"
#include "ShaderCore.h"
#include "ShaderCompilerCore.h"
#include "Interfaces/IShaderFormat.h"
#include "Interfaces/IShaderFormatModule.h"
#include "Modules/ModuleManager.h"

static FName SM5(TEXT("PCD3D_SM5"));
static FName ES31(TEXT("PCD3D_ES31"));

class FShaderFormatD3DRemote : public IShaderFormat
{
public:
	virtual uint32 GetVersion(FName Format) const override { return Format == SM5 ? $V : $E; }
	virtual void GetSupportedFormats(TArray<FName>& OutFormats) const override { OutFormats.Add(SM5); OutFormats.Add(ES31); }
	virtual void CompileShader(FName Format, const FShaderCompilerInput& Input, FShaderCompilerOutput& Output, const FString& WorkingDirectory) const override
	{
		FShaderCompilerError Error;
		Error.StrippedErrorMessage = TEXT("Direct3D shaders are compiled by the worker only");
		Output.Errors.Add(Error);
		Output.bSucceeded = false;
	}
	virtual const TCHAR* GetPlatformIncludeDirectory() const override { return TEXT("D3D"); }
};

class FShaderFormatD3DModule : public IShaderFormatModule
{
	FShaderFormatD3DRemote Format;
public:
	virtual IShaderFormat* GetShaderFormat() override { return &Format; }
};

IMPLEMENT_MODULE(FShaderFormatD3DModule, ShaderFormatD3D);
CPP
cat > "$D/ShaderFormatD3D.Build.cs" <<'CS'
using UnrealBuildTool;

public class ShaderFormatD3D : ModuleRules
{
	public ShaderFormatD3D(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.NoPCHs;
		bUseUnity = false;
		PrivateDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "TargetPlatform", "RenderCore", "RHI" });
	}
}
CS
# the worker lies where the engine of a Windows machine has it, so that it finds the shader sources
[ -f "$W/Binaries/Win64/ShaderCompileWorker.exe" ] || { echo "win_kit: no worker in $W"; exit 1; }
cp -r "$W/Binaries/." "$UE/Engine/Binaries/"
ls "$UE/Engine/Binaries/Win64" | wc -l
# libraries of the compilers that the worker opens by their path
mkdir -p /tmp/manifest; gh release download 4.27.2-release --repo EpicGames/UnrealEngine --pattern Commit.gitdeps.xml --dir /tmp/manifest --clobber
printf '%s\n' '+ ^Engine/Binaries/ThirdParty/(ShaderConductor/Win64|Windows/DirectX/x64)/.*[.]dll$' > /tmp/worker_deps.txt
python3 "$(dirname "$0")/mac/gitdeps.py" /tmp/manifest/Commit.gitdeps.xml "$UE" /tmp/worker_deps.txt; ls "$UE/Engine/Binaries/ThirdParty/ShaderConductor/Win64" "$UE/Engine/Binaries/ThirdParty/Windows/DirectX/x64" | paste -sd' '
# without a terminal and without questions: the installer once waited here for an answer until the job ended
T=$(date +%s); export DEBIAN_FRONTEND=noninteractive NEEDRESTART_SUSPEND=1
{ sudo timeout 120 apt-get update -q && sudo -E timeout 300 apt-get install -y -q --no-install-recommends wine64 wine; } < /dev/null > /tmp/wine.log 2>&1 || { tail -20 /tmp/wine.log; exit 1; }
echo "wine installed after $(( $(date +%s) - T )) s"
WINE=$(command -v wine64 || command -v wine || ls /usr/lib/wine/wine64 2>/dev/null | head -1); echo "wine: $WINE $($WINE --version 2>/dev/null)"
L=$UE/Engine/Binaries/Linux/ShaderCompileWorker.win   # the stage wincook puts it in the place of the one for Linux
cat > "$L" <<SH
#!/bin/bash
# The shader worker for Windows in place of the one for Linux, see win_kit.sh. The second argument is the process of the
# editor: Wine does not know it, the worker would take the editor for closed and leave after every batch.
A=("\$@"); [ \${#A[@]} -gt 1 ] && A[1]=0
# the first jobs are kept for win_diag.sh
S=$HOME/scw; mkdir -p \$S; if [ "\$(ls \$S | wc -l)" -lt 8 ] && [ -f "\$1\$4" ]; then cp "\$1\$4" \$S/\$\$.in; printf '%s\n' "\$@" > \$S/\$\$.args; fi
export WINEDEBUG=-all WINEPREFIX=$HOME/wine WINEARCH=win64 WINEDLLOVERRIDES="d3dcompiler_47,msvcp140,msvcp140_1,msvcp140_2,vcruntime140,vcruntime140_1,concrt140=n,b;mscoree,mshtml,winemenubuilder.exe=d"
exec "$WINE" "$UE/Engine/Binaries/Win64/ShaderCompileWorker.exe" "\${A[@]}" < /dev/null > /dev/null 2>&1
SH
chmod +x "$L"
export WINEDEBUG=-all WINEPREFIX=$HOME/wine WINEARCH=win64 WINEDLLOVERRIDES="mscoree,mshtml,winemenubuilder.exe=d"
T=$(date +%s); timeout 240 "$WINE" wineboot -i < /dev/null > /tmp/wineboot.log 2>&1 || tail -5 /tmp/wineboot.log; echo "wine prefix $(( $(date +%s) - T )) s"
# without its arguments the worker only says who calls it: enough to know that it starts
# (into a file: the servers of Wine would keep a pipe open)
T=$(date +%s); timeout 120 "$WINE" "$UE/Engine/Binaries/Win64/ShaderCompileWorker.exe" < /dev/null > /tmp/worker.log 2>&1 || true
tr -d '\r' < /tmp/worker.log | tail -5; echo "worker answered after $(( $(date +%s) - T )) s"
grep -q 'called by UE4' /tmp/worker.log || { echo "win_kit: the worker does not start"; exit 1; }
echo "windows kit ready: $(find "$K" -type f | wc -l) files"
