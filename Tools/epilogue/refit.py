"""Puts small changes of the shape of the tower into SourceAssets/epilogue.tom without baking the light again: the vertices
have to stay the same ones in the same order.  refit.py   (bake.py --reuse does the same with the stored light)"""
import json
import os
import struct

import numpy as np

import exterior

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..')
TOM, PLACE = os.path.join(ROOT, 'SourceAssets', 'epilogue.tom'), os.path.join(ROOT, 'Data', 'Production', 'EPILOGUE.json')


def read(path):
    d, o = open(path, 'rb').read(), [4]
    assert d[:4] == b'TOM2'

    def word():
        o[0] += 4
        return struct.unpack_from('<I', d, o[0] - 4)[0]

    def text():
        n = word()
        o[0] += n
        return d[o[0] - n:o[0]].decode()

    def array(n, k, t='<f4'):
        o[0] += 4 * n * k
        return np.frombuffer(d, t, n * k, o[0] - 4 * n * k).reshape(n, k).copy()

    M = []
    for _ in range(word()):
        name, parts = text(), []
        for _ in range(word()):
            slot, v, t = text(), word(), word()
            P, N, U, L, W = array(v, 3), array(v, 3), array(v, 2), array(v, 3), array(v, 1)
            foot = array(v, 2) if word() else None
            parts.append([slot, P, N, U, L, W, foot, array(t, 3, '<u4')])
        M.append((name, parts))
    assert o[0] == len(d)
    return M


def write(path, M):
    with open(path, 'wb') as f:
        f.write(b'TOM2' + struct.pack('<I', len(M)))
        for name, parts in M:
            f.write(struct.pack('<I', len(name)) + name.encode() + struct.pack('<I', len(parts)))
            for slot, P, N, U, L, W, foot, F in parts:
                f.write(struct.pack('<I', len(slot)) + slot.encode() + struct.pack('<II', len(P), len(F)))
                for a in (P, N, U, L, W):
                    f.write(np.asarray(a, '<f4').tobytes())
                f.write(struct.pack('<I', 0 if foot is None else 1))
                if foot is not None:
                    f.write(np.asarray(foot, '<f4').tobytes())
                f.write(np.asarray(F, '<u4').tobytes())


def main():
    M, new = read(TOM), {m: (P, N, U, F) for m, P, N, U, X, F in exterior.tower().arrays()}
    out, moved = [], 0
    for name, parts in M:
        if name in exterior.SPLIT or name in exterior.SPLIT.values():
            for p in parts:
                P, N, U, F = new[p[0]]
                assert len(P) == len(p[1]) and (F == p[7]).all(), p[0]
                moved += int((np.abs(P - p[1]).max(1) > 1e-4).sum())
                p[1], p[2], p[3] = P, N, U
        if name in exterior.SPLIT and len(parts) > 1:
            out += [(name, parts[:1]), (exterior.SPLIT[name], parts[1:])]
        else:
            out.append((name, parts))
    write(TOM, out)
    j = json.load(open(PLACE))
    for a, b in exterior.SPLIT.items():
        j['place'] = {n: v for k, w in j['place'].items() if k != b for n, v in ([(k, w), (b, w)] if k == a else [(k, w)])}
    json.dump(j, open(PLACE, 'w'), separators=(',', ':'))
    print('moved %d vertices; meshes: %s' % (moved, ', '.join('%s %d' % (n, sum(len(p[1]) for p in q)) for n, q in out)))


if __name__ == '__main__':
    main()
