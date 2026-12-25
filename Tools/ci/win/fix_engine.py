#!/usr/bin/env python3
"""Corrections of Unreal Engine 4.27.2 for the Windows build of the game.  usage: fix_engine.py ENGINE_ROOT

Only what shortens the compilation (renderers and shader formats the game does not have), what the shader worker needs to run
beside a cooker on another system and what the game needs to accept content cooked there. Every correction fails loudly when
the old text is absent.
"""
import pathlib
import re
import sys

ROOT = pathlib.Path(sys.argv[1])
DONE = 0


def change(path, old, new):
    global DONE
    p = ROOT / path
    text = p.read_bytes().decode("utf-8", "surrogateescape")
    crlf = "\r\n" in text
    text = text.replace("\r\n", "\n")
    if new in text and (old not in text or old in new):
        return
    if text.count(old) < 1:
        sys.exit("fix_engine: text not found in %s: %s" % (path, old[:90]))
    text = text.replace(old, new)
    p.write_bytes((text.replace("\n", "\r\n") if crlf else text).encode("utf-8", "surrogateescape"))
    DONE += 1


def store(path, text):
    """Writes only another content, so that the file keeps its time."""
    global DONE
    p = ROOT / path
    if p.read_text(encoding="utf-8", errors="surrogateescape") != text:
        p.write_text(text, encoding="utf-8", errors="surrogateescape", newline="")
        DONE += 1


# the game has shaders for Direct3D 11 only
R = "Engine/Source/Runtime/RHI/RHI.Build.cs"
t = (ROOT / R).read_text(encoding="utf-8", errors="surrogateescape")
for name in ("D3D12RHI", "VulkanRHI", "OpenGLDrv"):
    t = re.sub(r'(?<!//TO )DynamicallyLoadedModuleNames\.Add\("%s"\);' % name, '//TO DynamicallyLoadedModuleNames.Add("%s");' % name, t)
store(R, t)

# the worker compiles for Direct3D only, the other formats are compiled where the content is cooked
R = "Engine/Source/Programs/UnrealBuildTool/Platform/Windows/UEBuildWindows.cs"
t = (ROOT / R).read_text(encoding="utf-8", errors="surrogateescape")
for name in ("ShaderFormatOpenGL", "VulkanShaderFormat"):
    t, n = re.subn(r'(?<!//TO )Rules\.DynamicallyLoadedModuleNames\.Add\("%s"\);' % name, '//TO Rules.DynamicallyLoadedModuleNames.Add("%s");' % name, t)
    if not n and '//TO Rules.DynamicallyLoadedModuleNames.Add("%s")' % name not in t:
        sys.exit("fix_engine: %s not found in UEBuildWindows.cs" % name)
store(R, t)

# the shader worker is started under Wine by a cooker that runs on Linux: it cannot see that process
change("Engine/Source/Programs/ShaderCompileWorker/Private/ShaderCompileWorker.cpp",
       "\t\t\tif (ParentProcessId > 0)\n\t\t\t{\n\t\t\t\tFString FilePath = FString(WorkingDirectory) + InputFilename;\n\n\t\t\t\tbool bParentStillRunning",
       "\t\t\tif (false)\n\t\t\t{\n\t\t\t\tFString FilePath = FString(WorkingDirectory) + InputFilename;\n\n\t\t\t\tbool bParentStillRunning")

# The content is cooked on Linux, where the engine knows no ray tracing. The shaders that are built into the engine are expected
# as soon as the table of platforms names it, whatever the project says: the game does not read that line of the table.
change("Engine/Source/Runtime/RHI/Private/RHI.cpp",
       "GET_SECTION_BOOL_HELPER(bSupportsRayTracing);",
       "//TO without ray tracing: GET_SECTION_BOOL_HELPER(bSupportsRayTracing)")

# a missing shader is written into the log and stops the game only where it is used; the tests look for these lines
C = "Engine/Source/Runtime/Engine/Private/ShaderCompiler/ShaderCompiler.cpp"
change(C, """UE_LOG(LogShaders, Fatal, TEXT("Missing global shader %s's permutation %i, Please make sure cooking was successful."),
						GlobalShaderType->GetName(), PermutationId);
""", """UE_LOG(LogShaders, Error, TEXT("Missing global shader %s's permutation %i, Please make sure cooking was successful."),
						GlobalShaderType->GetName(), PermutationId);
					continue;
""")
change(C, """UE_LOG(LogShaders, Fatal, TEXT("Missing global shader pipeline %s, Please make sure cooking was successful."), Pipeline->GetName());
""", """UE_LOG(LogShaders, Error, TEXT("Missing global shader pipeline %s, Please make sure cooking was successful."), Pipeline->GetName());
					continue;
""")

print("engine corrections: %d" % DONE)
