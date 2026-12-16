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

print("engine corrections: %d" % DONE)
