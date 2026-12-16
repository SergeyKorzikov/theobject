#!/usr/bin/env python3
"""Keeps file times meaningful between temporary machines.

stamp.py list ROOT OUT.txt     writes "hash path" of the files named on standard input (Linux side)
stamp.py touch ROOT NEW OLD    inputs get the time they had when the stored objects were made, changed ones the current
                               time; OLD ("hash time path") is stored next to the objects and brought up to date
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
            for path in sorted(line.rstrip("\n") for line in sys.stdin):
                full = os.path.join(root, path)
                if os.path.islink(full):
                    continue
                digest = "-" if path.endswith(SKIP) else hashlib.md5(open(full, "rb").read()).hexdigest()
                out.write("%s %s\n" % (digest, path))
        return
    new = dict(reversed(line.rstrip("\n").split(" ", 1)) for line in open(sys.argv[3]))
    old = {}
    if os.path.exists(sys.argv[4]):
        for line in open(sys.argv[4]):
            digest, when, path = line.rstrip("\n").split(" ", 2)
            old[path] = (digest, int(when))
    now, fresh = int(time.time()), []
    with open(sys.argv[4], "w") as out:
        for path, digest in new.items():
            full = os.path.join(root, path)
            known = old.get(path)
            if known and known[0] == digest:
                when = known[1]          # precompiled headers remember the time of every header
            else:
                when = now if old else OLD_TIME
                if old:
                    fresh.append(path)
            out.write("%s %d %s\n" % (digest, when, path))
            if os.path.exists(full):
                os.utime(full, (when, when))
    print("inputs %d, changed since the stored objects: %d" % (len(new), len(fresh)))
    for path in fresh[:30]:
        print("  changed", path)


if __name__ == "__main__":
    main()
