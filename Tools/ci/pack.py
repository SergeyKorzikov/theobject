#!/usr/bin/env python3
"""Collects the content of the packaged game for UnrealPak.

pack.py ENGINE PROJECT COOKED_PLATFORM INI_PLATFORM RESPONSE.txt [REFERENCE]
  COOKED_PLATFORM  MacNoEditor or LinuxNoEditor, folder below Saved/Cooked
  INI_PLATFORM     Mac or Linux, folder below Engine/Config
  REFERENCE        response file of another platform made by AutomationTool, only for a comparison
"""
import os
import re
import sys
from pathlib import Path


def main():
    engine, project, cooked, ini, out = Path(sys.argv[1]), Path(sys.argv[2]), sys.argv[3], sys.argv[4], sys.argv[5]
    name = project.name
    files = {}

    def add(source, target):
        files[target.replace("\\", "/")] = str(source)

    def tree(folder, target, keep=lambda p: True):
        for f in sorted(Path(folder).rglob("*")):
            if f.is_file() and keep(f):
                add(f, "%s/%s" % (target, f.relative_to(folder).as_posix()))

    base = project / "Saved/Cooked" / cooked
    tree(base, "", lambda f: "/Metadata/" not in f.as_posix() and not f.name.startswith("PackageStoreManifest"))
    for target in [t for t in files if t.startswith("/")]:
        files[target[1:]] = files.pop(target)
    # settings: the common files of the engine, those of the platform and of the project
    for f in sorted((engine / "Engine/Config").glob("*.ini")):
        if not re.match(r"(Base)?(Editor|Lightmass|DeviceProfiles?Editor)", f.name):
            add(f, "Engine/Config/" + f.name)
    tree(engine / "Engine/Config" / ini, "Engine/Config/" + ini)
    for f in sorted((project / "Config").glob("Default*.ini")):
        if "Editor" not in f.name:
            add(f, "%s/Config/%s" % (name, f.name))
    tree(project / "Config" / ini, "%s/Config/%s" % (name, ini))
    add(project / (name + ".uproject"), "%s/%s.uproject" % (name, name))
    # interface resources and the rules of languages
    tree(engine / "Engine/Content/Slate", "Engine/Content/Slate", lambda f: "/Testing/" not in f.as_posix())
    tree(engine / "Engine/Content/Internationalization/English", "Engine/Content/Internationalization")
    # data the game reads by itself
    for part in ("Worlds", "Fonts"):
        tree(project / "Content/TheObject" / part, "%s/Content/TheObject/%s" % (name, part))
    with open(out, "w") as f:
        for target, source in sorted(files.items()):
            f.write('"%s" "../../../%s" -compress\n' % (source, target))
    total = sum(os.path.getsize(s) for s in files.values())
    print("files %d, %.1f MB" % (len(files), total / 1e6))
    if len(sys.argv) > 6:
        other = set()
        for line in open(sys.argv[6], encoding="utf-8", errors="ignore"):
            m = re.findall(r'"([^"]+)"', line)
            if len(m) > 1:
                other.add(m[1].replace("../../../", ""))
        neutral = lambda t: re.sub(r"Linux|Mac|SF_VULKAN_SM5|SF_METAL_SM5", "*", t)
        a, b = {neutral(t) for t in files}, {neutral(t) for t in other}
        print("only in the reference: %d" % len(b - a))
        for t in sorted(b - a)[:60]:
            print("  -", t)
        print("only here: %d" % len(a - b))
        for t in sorted(a - b)[:40]:
            print("  +", t)


if __name__ == "__main__":
    main()
