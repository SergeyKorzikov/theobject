#!/usr/bin/env python3
"""Shader library of the Mac game: the cooked library carries Metal source text, because Linux has no Apple compiler.

metal.py extract LIBRARY... OUT_DIR    writes every different source as <hash>.metal (with its options in <hash>.opt)
metal.py compile DIR [JOBS]            on a Mac: <hash>.metal -> <hash>.metallib
metal.py inject LIBRARY... LIB_DIR     replaces text by compiled libraries where they exist

Layout (UE 4.27): uint32 version = 2; arrays of map hashes, shader hashes, map entries, shader entries, preload entries and
shader indices; then the code of the shaders, every one packed with LZ4.  Code: flag (0 text, 1 compiled), header, text or
compiled library, optional data.
"""
import concurrent.futures as futures
import hashlib
import os
import struct
import subprocess
import sys
from pathlib import Path


def unpack(data, size):
    """LZ4 block."""
    if len(data) == size:
        return bytes(data)
    out = bytearray()
    i, n = 0, len(data)
    while i < n:
        token = data[i]
        i += 1
        length = token >> 4
        if length == 15:
            while True:
                b = data[i]
                i += 1
                length += b
                if b != 255:
                    break
        out += data[i:i + length]
        i += length
        if i >= n:
            break
        offset = data[i] | data[i + 1] << 8
        i += 2
        length = token & 15
        if length == 15:
            while True:
                b = data[i]
                i += 1
                length += b
                if b != 255:
                    break
        length += 4
        start = len(out) - offset
        if offset >= length:
            out += out[start:start + length]
        else:
            for k in range(length):
                out.append(out[start + k])
    assert len(out) == size, (len(out), size)
    return bytes(out)


class Library:
    def __init__(self, path):
        self.path = Path(path)
        data = self.path.read_bytes()
        self.at = 0

        def take(form):
            v = struct.unpack_from("<" + form, data, self.at)
            self.at += struct.calcsize("<" + form)
            return v
        self.version, = take("I")
        assert self.version == 2, self.version

        def array(form):
            n, = take("i")
            return [take(form) for _ in range(n)]
        self.map_hashes, self.hashes = array("20s"), array("20s")
        self.maps = [list(m) for m in array("4I")]
        self.shaders = [list(s) for s in array("QIIB")]
        self.preload, self.indices = array("qq"), array("I")
        base = self.at
        self.code = [data[base + s[0]:base + s[0] + s[1]] for s in self.shaders]
        assert all(len(c) == s[1] for c, s in zip(self.code, self.shaders))

    def text(self, i):
        """(whole code, start of the text, end of the text) or None for compiled shaders."""
        raw = unpack(self.code[i], self.shaders[i][2])
        if raw[0] != 0:
            return None
        start = raw.find(b"// ", 1)
        while start >= 0 and b"#include <metal_stdlib>" not in raw[start:start + 60000]:
            start = raw.find(b"// ", start + 1)
        end = raw.find(b"\0", start)
        assert start > 0 and end > start, i
        return raw, start, end

    def save(self):
        offset = 0
        for s, c in zip(self.shaders, self.code):
            s[0], s[1] = offset, len(c)
            offset += len(c)
        self.preload = []
        for m in self.maps:                         # the engine reads the code of one shader map in a few large pieces
            parts = sorted((self.shaders[self.indices[m[0] + k][0]][0], self.shaders[self.indices[m[0] + k][0]][1]) for k in range(m[1]))
            m[2], now = len(self.preload), list(parts[0])
            for o, s in parts[1:]:
                if o - now[0] - now[1] > 1024:
                    self.preload.append(tuple(now))
                    now = [o, s]
                else:
                    now[1] = max(now[1], o + s - now[0])
            self.preload.append(tuple(now))
            m[3] = len(self.preload) - m[2]
        out = [struct.pack("<I", self.version)]
        for items, form in ((self.map_hashes, "20s"), (self.hashes, "20s"), (self.maps, "4I"), (self.shaders, "QIIB"), (self.preload, "qq"), (self.indices, "I")):
            out.append(struct.pack("<i", len(items)))
            out += [struct.pack("<" + form, *v) for v in items]
        self.path.write_bytes(b"".join(out + self.code))


def standard(text):
    """Language version that the engine asked for; stored nowhere in the text, the project uses one."""
    return "macos-metal2.0", "10.13"


def extract(paths, folder):
    folder = Path(folder)
    folder.mkdir(parents=True, exist_ok=True)
    seen, size = {}, 0
    for p in paths:
        lib = Library(p)
        kinds = {}
        for i, s in enumerate(lib.shaders):
            kinds[s[3]] = kinds.get(s[3], 0) + 1
            t = lib.text(i)
            if t is None:
                continue
            body = t[0][t[1]:t[2]]
            name = hashlib.sha1(body).hexdigest()
            if name not in seen:
                seen[name] = len(body)
                size += len(body)
                (folder / (name + ".metal")).write_bytes(body)
        print("%s: %d shader maps, %d shaders %s, %.1f MB" % (lib.path.name, len(lib.maps), len(lib.shaders), kinds, lib.path.stat().st_size / 1e6))
    print("different sources: %d, %.1f MB" % (len(seen), size / 1e6))


def build(folder, jobs):
    folder = Path(folder)
    todo = [f for f in sorted(folder.glob("*.metal")) if not f.with_suffix(".metallib").exists()]
    print("to compile: %d" % len(todo))

    def one(f):
        std, low = standard(None)
        air = f.with_suffix(".air")
        r = subprocess.run(["xcrun", "-sdk", "macosx", "metal", "-c", "-ffast-math", "-std=" + std, "-mmacosx-version-min=" + low, "-Wno-null-character", "-w", str(f), "-o", str(air)], capture_output=True, text=True)
        if r.returncode == 0:
            r = subprocess.run(["xcrun", "-sdk", "macosx", "metallib", str(air), "-o", str(f.with_suffix(".metallib"))], capture_output=True, text=True)
        if air.exists():
            air.unlink()
        return f.name, r.returncode, r.stderr

    bad = 0
    with futures.ThreadPoolExecutor(jobs) as pool:
        for name, code, log in pool.map(one, todo):
            if code:
                bad += 1
                if bad <= 8:
                    print("FAILED", name, log[:900])
    print("compiled %d, failed %d" % (len(todo) - bad, bad))
    return bad


def inject(paths, folder):
    folder = Path(folder)
    for p in paths:
        lib = Library(p)
        done = text = 0
        for i, s in enumerate(lib.shaders):
            t = lib.text(i)
            if t is None:
                continue
            raw, start, end = t
            f = folder / (hashlib.sha1(raw[start:end]).hexdigest() + ".metallib")
            if not f.exists():
                text += 1
                continue
            # the optional data (name of the shader) behind the text stays where it is: at the very end
            code = b"\x01" + raw[1:start] + f.read_bytes() + raw[end + 1:]
            lib.code[i] = code
            s[2] = len(code)                          # stored without packing, compiled libraries hardly shrink
            done += 1
        lib.save()
        print("%s: compiled %d, text %d, %.1f MB" % (lib.path.name, done, text, lib.path.stat().st_size / 1e6))


if __name__ == "__main__":
    mode = sys.argv[1]
    if mode == "extract":
        extract(sys.argv[2:-1], sys.argv[-1])
    elif mode == "compile":
        sys.exit(1 if build(sys.argv[2], int(sys.argv[3]) if len(sys.argv) > 3 else os.cpu_count()) else 0)
    elif mode == "inject":
        inject(sys.argv[2:-1], sys.argv[-1])
