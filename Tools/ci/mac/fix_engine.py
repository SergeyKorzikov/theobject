#!/usr/bin/env python3
"""Small corrections that let Xcode 16.4 (clang 17) compile Unreal Engine 4.27.2.  usage: fix_engine.py ENGINE_ROOT

Every correction names the file, the old text and the new one, and fails loudly when the old text is absent.
"""
import pathlib
import sys

ROOT = pathlib.Path(sys.argv[1])
DONE = 0


def change(path, old, new, count=1):
    global DONE
    p = ROOT / path
    text = p.read_bytes().decode("utf-8", "surrogateescape")
    crlf = "\r\n" in text
    text = text.replace("\r\n", "\n")
    if new in text and old not in text:
        return
    if text.count(old) < 1:
        sys.exit("fix_engine: text not found in %s: %s" % (path, old[:80]))
    text = text.replace(old, new) if count == 0 else text.replace(old, new, count)
    p.write_bytes((text.replace("\n", "\r\n") if crlf else text).encode("utf-8", "surrogateescape"))
    DONE += 1


# TScriptInterface calls Serialize of its base class through a reference to the base, which newer compilers refuse
change("Engine/Source/Runtime/CoreUObject/Public/UObject/ScriptInterface.h", "class FScriptInterface\n{\nprivate:", "class FScriptInterface\n{\npublic:")

# A virtual Mac has no graphics card in its device registry although Metal works: take the default device of the system then
change("Engine/Source/Runtime/Core/Private/Mac/MacPlatformMisc.cpp", "\t\tUpdatedGPUs = CurrentGPUs;", """\t\tif (CurrentGPUs.Num() == 0)
\t\t{
\t\t\tvoid* MetalLibrary = dlopen("/System/Library/Frameworks/Metal.framework/Metal", RTLD_LAZY);
\t\t\ttypedef id (*FCreateMetalDevice)(void);
\t\t\tFCreateMetalDevice CreateMetalDevice = MetalLibrary ? (FCreateMetalDevice)dlsym(MetalLibrary, "MTLCreateSystemDefaultDevice") : nullptr;
\t\t\tif (CreateMetalDevice && CreateMetalDevice() != nil)
\t\t\t{
\t\t\t\tFMacPlatformMisc::FGPUDescriptor Virtual;
\t\t\t\tVirtual.GPUName = @"Default Metal device";
\t\t\t\tVirtual.GPUMetalBundle = @"Default";
\t\t\t\tVirtual.RegistryID = 0;
\t\t\t\tVirtual.GPUIndex = 0;
\t\t\t\tCurrentGPUs.Add(Virtual);
\t\t\t}
\t\t}
\t\tUpdatedGPUs = CurrentGPUs;""")

print("engine corrections: %d" % DONE)
