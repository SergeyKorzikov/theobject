#!/usr/bin/env python3
"""Fetches what a failed compilation did not find.  usage: missing.py GITDEPS_PY MANIFEST ENGINE_ROOT LOG...

Reads the log of UnrealBuildTool, takes the names of unresolved libraries and headers, looks them up in the list of binary
dependencies of the engine and downloads them. Exit code 0 when something new was fetched, 3 when there is nothing to add.
"""
import os
import re
import subprocess
import sys
import tempfile
import xml.etree.ElementTree as ET


def main():
    tool, manifest, root = sys.argv[1:4]
    text = "".join(open(p, encoding="utf-8", errors="replace").read() for p in sys.argv[4:] if os.path.exists(p))
    ask = re.findall(r"Library '([^']+)' was not resolvable", text)
    ask += re.findall(r"LNK1181: cannot open input file '([^']+)'", text)
    ask += re.findall(r"LNK1104: cannot open file '([^']+)'", text)
    ask += re.findall(r"C1083: Cannot open include file: '([^']+)'", text)
    # a tool that could not be started
    ask += [re.sub(r"^.*[\\\\/](Engine[\\\\/])", r"\1", m) for m in re.findall(r"while launching (\S+\.exe)", text)]
    ends = {re.sub("/+", "/", a.replace("\\", "/")).lstrip("./").lower() for a in ask}
    if not ends:
        print("missing: the log names no files")
        sys.exit(3)
    names = [f.get("Name") for f in ET.parse(manifest).getroot().find("Files")]
    take = []
    for end in sorted(ends):
        hit = [n for n in names if ("/" + n.lower()).endswith("/" + end) and not re.search("/(Win32|Mac|Linux|Android|IOS|TVOS|HoloLens|PS4|XboxOne)/", n)]
        if not hit:
            base = end.rsplit("/", 1)[-1]
            near = [n for n in names if n.lower().endswith("/" + base)]
            print("missing: %s is not in the list; same name: %s" % (end, near[:6]))
        new = [n for n in hit if not os.path.exists(os.path.join(root, n))]
        for n in new:
            print("missing: %s" % n)
        take += new
    if not take:
        sys.exit(3)
    with tempfile.NamedTemporaryFile("w", suffix=".txt", delete=False) as f:
        f.write("".join("+ ^%s$\n" % re.escape(n) for n in take))
    subprocess.check_call([sys.executable, tool, manifest, root, f.name])


if __name__ == "__main__":
    main()
