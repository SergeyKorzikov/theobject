#!/usr/bin/env python3
"""sync.py FROM TO : makes TO equal to the project without touching files whose content is the same (their time stays)."""
import os
import shutil
import sys

SKIP = {".git", ".github", "Intermediate", "Binaries", "Saved", "SourceAssets", "Data", "Docs", "Tests", "win-worker", "win-content", "DerivedDataCache"}


def main():
    source, target = sys.argv[1], sys.argv[2]
    keep, changed = set(), 0
    for folder, dirs, files in os.walk(source):
        rel = os.path.relpath(folder, source)
        if rel == ".":
            dirs[:] = [d for d in dirs if d not in SKIP]
        for f in files:
            r = os.path.normpath(os.path.join(rel, f))
            keep.add(r)
            a, b = os.path.join(source, r), os.path.join(target, r)
            if os.path.exists(b) and os.path.getsize(a) == os.path.getsize(b) and open(a, "rb").read() == open(b, "rb").read():
                continue
            os.makedirs(os.path.dirname(b), exist_ok=True)
            shutil.copyfile(a, b)
            changed += 1
    for folder, dirs, files in os.walk(target):
        rel = os.path.relpath(folder, target)
        if rel == ".":
            dirs[:] = [d for d in dirs if d not in SKIP]
        for f in files:
            r = os.path.normpath(os.path.join(rel, f))
            if r not in keep:
                os.remove(os.path.join(target, r))
                changed += 1
    print("project: %d files, %d changed" % (len(keep), changed))


main()
