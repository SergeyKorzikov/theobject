#!/usr/bin/env python3
"""Keeps file times meaningful between temporary machines.

stamp.py list ROOT OUT.txt     writes "hash path" of the files named on standard input (Linux side)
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
            for path in sorted(line.rstrip("\n") for line in sys.stdin):
                full = os.path.join(root, path)
                if os.path.islink(full):
                    continue
                digest = "-" if path.endswith(SKIP) else hashlib.md5(open(full, "rb").read()).hexdigest()
                out.write("%s %s\n" % (digest, path))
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
