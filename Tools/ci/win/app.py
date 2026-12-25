#!/usr/bin/env python3
"""Puts the finished Windows game together.  app.py TREE CONTENT REPO OUT VC_RUNTIME

  TREE        D:\\to with the engine (UE) and the compiled project (TheObject)
  CONTENT     folder with TheObject-WindowsNoEditor.pak
  OUT         new folder of the game
  VC_RUNTIME  redistributable libraries of the compiler
The list of libraries comes from the receipt that UnrealBuildTool writes beside the program.
"""
import json
import re
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

sys.stdout.reconfigure(encoding="utf-8", errors="replace")
tree, content, repo, out, crt = (Path(a) for a in sys.argv[1:6])
ue, project = tree / "UE", tree / "TheObject"
exe = project / "Binaries/Win64/TheObject-Win64-Shipping.exe"
if out.exists():
    shutil.rmtree(out)


def put(source, target):
    t = out / target
    t.parent.mkdir(parents=True, exist_ok=True)
    shutil.copy2(source, t)


put(exe, "TheObject/Binaries/Win64/" + exe.name)
receipt = json.loads(exe.with_suffix(".target").read_text(encoding="utf-8-sig"))
wanted, others = {}, {}
for d in receipt["RuntimeDependencies"]:
    path, kind = d["Path"].replace("\\", "/"), d.get("Type", "NonUFS")
    if path.lower().endswith((".pdb", ".map")) or "Debug" in kind:
        continue
    for name, folder, target in (("$(EngineDir)/", ue / "Engine", "Engine/"), ("$(ProjectDir)/", project, "TheObject/")):
        if path.startswith(name):
            rest = path[len(name):]
            (wanted if kind in ("NonUFS", "SystemNonUFS") else others)[target + rest] = (folder / rest, "Engine/" + rest if folder == ue / "Engine" else None)
missing = [t for t, (s, n) in wanted.items() if not s.exists() and n]
if missing:
    print("fetching", *missing, sep="\n  ")
    with tempfile.NamedTemporaryFile("w", suffix=".txt", delete=False) as f:
        f.write("".join("+ ^%s$\n" % re.escape(wanted[t][1]) for t in missing))
    subprocess.check_call([sys.executable, str(repo / "Tools/ci/mac/gitdeps.py"), str(tree / "manifest/Commit.gitdeps.xml"), str(ue), f.name])
for t, (s, n) in sorted(wanted.items()):
    if s.exists():
        if not t.startswith("TheObject/Binaries"):
            put(s, t)
    else:
        print("NOT FOUND", t)
print("libraries: %d; files for the content that the pak has to hold: %d" % (len(wanted), len(others)))
for t in sorted(others):
    print("  content:", t)
# libraries that a fresh Windows does not have lie beside the program
beside = "TheObject/Binaries/Win64/"
for f in sorted((ue / "Engine/Binaries/ThirdParty/AppLocalDependencies/Win64").rglob("*.dll")):
    if "UCRT" not in str(f).upper() and "Microsoft.VC" not in str(f):
        put(f, beside + f.name)
for f in sorted(crt.glob("*.dll")):
    put(f, beside + f.name)
put(content / "TheObject-WindowsNoEditor.pak", "TheObject/Content/Paks/TheObject-WindowsNoEditor.pak")
text = (repo / "Build/Windows/README.txt").read_text(encoding="utf-8").replace("\r\n", "\n").replace("\n", "\r\n")
(out / "Прочтите - Read me.txt").write_bytes(b"\xef\xbb\xbf" + text.encode("utf-8"))
total = 0
for f in sorted(out.rglob("*")):
    if f.is_file():
        total += f.stat().st_size
        print("%12d  %s" % (f.stat().st_size, f.relative_to(out).as_posix()))
print("%.0f MB" % (total / 1e6))
