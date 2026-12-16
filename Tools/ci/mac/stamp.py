#!/usr/bin/env python3
"""Keeps file times meaningful between temporary machines.

stamp.py list ROOT OUT.txt     writes "hash path" of every input file of the kit (Linux side)
stamp.py touch ROOT NEW OLD    all inputs get one old time, files that differ from the OLD list get the current time
"""
import hashlib
import os
import sys
import time

OLD_TIME = 1767225600  # 2026-01-01
SKIP = (".o", ".gch", ".a", ".dylib", ".tar", ".zst", ".d")


def main():
    mode, root = sys.argv[1], sys.argv[2]
    if mode == "list":
        with open(sys.argv[3], "w") as out:
            for folder, names, files in os.walk(root):
                names.sort()
                for name in sorted(files):
                    path = os.path.join(folder, name)
                    if os.path.islink(path):
                        continue
                    digest = "-" if name.endswith(SKIP) else hashlib.md5(open(path, "rb").read()).hexdigest()
                    out.write("%s %s\n" % (digest, os.path.relpath(path, root)))
        return
    new = dict(reversed(line.rstrip("\n").split(" ", 1)) for line in open(sys.argv[3]))
    old = dict(reversed(line.rstrip("\n").split(" ", 1)) for line in open(sys.argv[4])) if os.path.exists(sys.argv[4]) else {}
    now, fresh = time.time(), []
    for path, digest in new.items():
        full = os.path.join(root, path)
        if not os.path.exists(full):
            continue
        changed = bool(old) and old.get(path) != digest
        if changed:
            fresh.append(path)
        t = now if changed else OLD_TIME
        os.utime(full, (t, t))
    print("inputs %d, changed since the stored objects: %d" % (len(new), len(fresh)))
    for path in fresh[:30]:
        print("  changed", path)


if __name__ == "__main__":
    main()
