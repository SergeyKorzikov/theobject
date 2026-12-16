#!/usr/bin/env python3
"""Fetches a selection of the binary dependencies of the engine from Epic's official store.

gitdeps.py Commit.gitdeps.xml ENGINE_ROOT RULES [--list]
RULES: text file, one regular expression per line, "+ expr" takes matching files, "- expr" leaves them out; the last match wins.
"""
import collections
import concurrent.futures as futures
import gzip
import hashlib
import os
import re
import sys
import urllib.request
import xml.etree.ElementTree as ET


def main():
    root = ET.parse(sys.argv[1]).getroot()
    dest = sys.argv[2]
    rules = []
    for line in open(sys.argv[3]):
        line = line.strip()
        if line and not line.startswith("#"):
            rules.append((line[0] == "+", re.compile(line[2:].strip(), re.I)))

    def wanted(name):
        take = False
        for sign, rule in rules:
            if take != sign and rule.search(name):
                take = sign
        return take

    blobs = {b.get("Hash"): b for b in root.find("Blobs")}
    packs = {p.get("Hash"): p for p in root.find("Packs")}
    need = collections.defaultdict(list)
    total = collections.Counter()
    for f in root.find("Files"):
        name = f.get("Name")
        if wanted(name) and not os.path.exists(os.path.join(dest, name)):
            b = blobs[f.get("Hash")]
            need[b.get("PackHash")].append((name, b, f.get("IsExecutable") == "true"))
            total["/".join(name.split("/")[:5])] += int(b.get("Size"))
    print("files %d, %.0f MB, packs %d, download %.0f MB" % (sum(map(len, need.values())), sum(total.values()) / 1e6, len(need), sum(int(packs[p].get("CompressedSize")) for p in need) / 1e6))
    for k, v in total.most_common(40):
        print("  %8.1f MB  %s" % (v / 1e6, k))
    if "--list" in sys.argv:
        return
    base = root.get("BaseUrl").replace("http://", "https://")

    def fetch(pack):
        p = packs[pack]
        url = "%s/%s/%s" % (base, p.get("RemotePath"), pack)
        for attempt in range(5):
            try:
                data = gzip.decompress(urllib.request.urlopen(url, timeout=120).read())
                break
            except Exception as error:
                if attempt == 4:
                    raise RuntimeError("%s: %s" % (url, error))
        for name, b, executable in need[pack]:
            start, size = int(b.get("PackOffset")), int(b.get("Size"))
            piece = data[start:start + size]
            assert hashlib.sha1(piece).hexdigest() == b.get("Hash"), name
            path = os.path.join(dest, name)
            os.makedirs(os.path.dirname(path), exist_ok=True)
            with open(path, "wb") as out:
                out.write(piece)
            if executable:
                os.chmod(path, 0o755)

    with futures.ThreadPoolExecutor(16) as pool:
        list(pool.map(fetch, need))
    print("done")


if __name__ == "__main__":
    main()
