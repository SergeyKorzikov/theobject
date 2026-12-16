"""Forest belt along the road, opposite to the tower: trees that stand close to the observer are real bodies.
Trunks and branches are tubes, the foliage is made of cards that show sprays of leaves.

As a program it makes the textures:  python belt.py PH_DIR   ->  T_SiteLeaves_BCA.png, T_SiteBark_BC.jpg, T_SiteBirch_BC.jpg
Leaves and bark come from CC0 photo scans of Poly Haven (island_tree_01), the birch bark is drawn here."""
import math
import os
import pathlib
import sys

import numpy as np

from exterior import Mesh

# kind: height, radius at the ground, bark, leaves, start of the crown, reach of the branches, branches, atlas cell, size and number of sprays
KINDS = dict(
    TreeA=dict(seed=3, H=15.2, r=.125, bark='BarkBirch', leaf='LeafGold', crown=.27, reach=.150, n=25, up=(8, 62), droop=.55, cell=0, size=.98, dens=1.0),
    TreeB=dict(seed=8, H=13.2, r=.205, bark='Bark', leaf='LeafGreen', crown=.20, reach=.235, n=24, up=(12, 66), droop=.10, cell=1, size=1.18, dens=1.05),
    TreeC=dict(seed=14, H=16.4, r=.165, bark='Bark', leaf='LeafOlive', crown=.30, reach=.150, n=27, up=(28, 72), droop=-.10, cell=2, size=1.05, dens=1.0),
    TreeD=dict(seed=21, H=12.0, r=.150, bark='Bark', leaf='LeafRust', crown=.18, reach=.225, n=21, up=(14, 64), droop=.20, cell=1, size=1.10, dens=.95),
    TreeE=dict(seed=33, H=7.6, r=.060, bark='BarkBirch', leaf='LeafGreen', crown=.16, reach=.205, n=15, up=(20, 66), droop=.15, cell=2, size=.80, dens=.9),
)


def unit(v):
    return v / max(1e-9, np.linalg.norm(v))


def card(t, m, c, axis, side, size, cell, mirror, mix, center, sink=0.0):
    """Spray of leaves: a quad around c, its stem points against axis.  Normals look away from the middle of the crown."""
    a, s = unit(axis) * size, unit(side) * size * .5
    o = c - a * .18
    P = np.array([[o - s, o + s], [o + a - s, o + a + s]])
    u0, v0 = cell % 2 * .5, cell // 2 * .5
    u = (u0 + .5, u0) if mirror else (u0, u0 + .5)
    uv = np.array([[[u[0], v0 + .5], [u[1], v0 + .5]], [[u[0], v0], [u[1], v0]]])
    n = P - center
    n[..., 1] = n[..., 1] * .8 + 1.1
    n /= np.linalg.norm(n, axis=-1, keepdims=True)
    t.grid(m, P, uv, n, np.full((2, 2), mix))


def spray(t, m, r, c, axis, size, cell, mix, center, count=2):
    axis = unit(axis)
    q = unit(np.cross(axis, r.normal(size=3)))
    w = np.cross(axis, q)
    a0 = r.rand() * math.pi
    for k in range(count):
        a = a0 + k * math.radians(78)
        card(t, m, c, axis, q * math.cos(a) + w * math.sin(a), size * r.uniform(.85, 1.15), cell, r.rand() < .5, np.clip(mix + r.normal() * .12, 0, 1), center)


def tree(name, seed, H, r, bark, leaf, crown, reach, n, up, droop, cell, size, dens):
    g = np.random.RandomState(seed)
    t = Mesh(name)
    k = 12
    q = np.linspace(0, 1, k)
    wander = np.cumsum(g.normal(size=(k, 2)) * H * .0075, 0) + np.outer(q, g.normal(size=2) * H * .022)
    wander -= wander[0]
    pts = np.stack([wander[:, 0], q * H, wander[:, 1]], -1)
    rad = r * (1 - q) ** .85 + .010
    rad[0] *= 1.45
    rad[1] *= 1.06
    pts[0, 1] = -.25
    t.tube(bark, pts, rad, 7)
    center = np.array([pts[7, 0], H * (crown + (1 - crown) * .48), pts[7, 2]])
    along = lambda u: np.array([np.interp(u, q, pts[:, i]) for i in range(3)])
    for i in range(n):
        u = ((i + .5) / n) ** .92
        h = crown + (1 - crown) * u * .97
        b = along(h)
        az = i * 2.39996 + g.normal() * .35
        env = (math.sin(math.pi * min(1, .20 + .80 * (1 - u) ** .80)) ** .7) * (1 - .45 * u) + .12
        L = H * reach * env * g.uniform(.78, 1.22)
        el = math.radians(up[0] + (up[1] - up[0]) * u + g.normal() * 8)
        d = np.array([math.cos(az) * math.cos(el), math.sin(el), math.sin(az) * math.cos(el)])
        m = 5
        line, p, e = [b], b.copy(), d.copy()
        for j in range(m - 1):
            e = unit(e + np.array([0, -droop * .28 if j > 0 else .04, 0]) + g.normal(size=3) * .09)
            p = p + e * (L / (m - 1))
            line.append(p.copy())
        line = np.array(line)
        r1 = min(.40 * np.interp(h, q, rad), .010 + .020 * L)
        t.tube('Bark', line, np.linspace(r1, .006, m), 4)
        tone = g.rand()
        sub = max(3, int(round((2.0 + 2.1 * L) * dens)))
        for j in range(sub):
            s = .28 + .72 * (j + g.rand() * .8) / sub
            c = np.array([np.interp(s, np.linspace(0, 1, m), line[:, a]) for a in range(3)])
            e = unit(line[min(m - 1, int(s * (m - 1)) + 1)] - line[int(min(s, .99) * (m - 1))])
            side = unit(np.cross(e, [0, 1, 0])) * (1 if j % 2 else -1)
            f = unit(e * .75 + side * g.uniform(.55, 1.1) + np.array([0, g.uniform(-.15, .45) - droop * .3, 0]))
            l = L * g.uniform(.26, .46) * (1.15 - .45 * s)
            end = c + f * l + np.array([0, -droop * .12 * l, 0])
            t.tube('Bark', np.array([c, (c + end) / 2 + np.array([0, .04 * l, 0]), end]), [.008 + .004 * L, .006, .004], 3)
            a = unit(f + np.array([0, -droop * .9 - .10, 0]))
            spray(t, leaf, g, end, a, size, cell, .25 + .5 * tone, center)
            if g.rand() < .60 * dens:
                spray(t, leaf, g, (c + end) / 2, unit(a + g.normal(size=3) * .5), size * .85, cell, .25 + .5 * tone, center, 1 + (g.rand() < .5))
        spray(t, leaf, g, line[-1], unit(line[-1] - line[-2] + np.array([0, -droop * .6, 0])), size, cell, .25 + .5 * tone, center)
    for j in range(3):
        spray(t, leaf, g, pts[-1] - np.array([0, .5 * j, 0]), unit(np.array([g.normal() * .5, 1.0 - droop, g.normal() * .5])), size, cell, .5, center)
    return t


def bush(name, seed, H, leaf, cell, stems=8):
    g = np.random.RandomState(seed)
    t = Mesh(name)
    center = np.array([0, H * .45, 0])
    for i in range(stems):
        az, lean = i * 2.39996 + g.normal() * .3, g.uniform(.12, .75)
        L = H * g.uniform(.7, 1.05) * (1.05 - .35 * lean)
        d = unit(np.array([math.cos(az) * lean, 1, math.sin(az) * lean]))
        line = [np.array([math.cos(az) * .12, -.08, math.sin(az) * .12])]
        for j in range(3):
            d = unit(d + g.normal(size=3) * .13 + np.array([0, -.05, 0]))
            line.append(line[-1] + d * L / 3)
        line = np.array(line)
        t.tube('Bark', line, [.016, .011, .008, .004], 3)
        tone = g.rand()
        for j in range(5):
            s = .25 + .75 * (j + g.rand()) / 5
            c = np.array([np.interp(s, np.linspace(0, 1, 4), line[:, a]) for a in range(3)])
            spray(t, leaf, g, c, unit(d * .5 + g.normal(size=3) * .55 + np.array([math.cos(az) * .5, .25, math.sin(az) * .5])), g.uniform(.55, .80), cell, .2 + .6 * tone, center)
    return t


def modules():
    return [tree(n, **k) for n, k in KINDS.items()] + [bush('BushA', 5, 2.1, 'LeafOlive', 3), bush('BushB', 9, 1.5, 'LeafRust', 3, 7), bush('BushC', 12, 2.7, 'LeafGreen', 2, 9)]


# ------------------------------------------------------------------------------------------------ textures
def lin(c):
    c = c.astype(np.float32) / 255
    return np.where(c <= .04045, c / 12.92, ((c + .055) / 1.055) ** 2.4)


def srgb(c):
    c = np.clip(c, 0, 1)
    return np.where(c <= .0031308, c * 12.92, 1.055 * c ** (1 / 2.4) - .055)


def leaves(src):
    """Single leaves of the scan: premultiplied colour relative to the mean, alpha."""
    import cv2
    d = cv2.imread(os.path.join(src, 'island_tree_01/textures/island_tree_01_leaves_diff_1k.png'))[..., ::-1]
    a = cv2.imread(os.path.join(src, 'island_tree_01/textures/island_tree_01_leaves_alpha_1k.png'), 0)
    n, lab, st, _ = cv2.connectedComponentsWithStats((a > 128).astype(np.uint8))
    out = []
    for i in range(1, n):
        x, y, w, h, area = st[i]
        if area < 6000:
            continue
        m = ((lab[y:y + h, x:x + w] == i) * (a[y:y + h, x:x + w] / 255.)).astype(np.float32)
        c = lin(d[y:y + h, x:x + w])
        mean = (c * m[..., None]).sum((0, 1)) / m.sum()
        c = c / mean.mean()
        # only the blade, without the long stalk
        rows = np.nonzero(m.sum(1) > w * .10)[0]
        out.append((c[rows[0]:rows[-1]], m[rows[0]:rows[-1]]))
    return out


def atlas(src):
    import cv2
    L = leaves(src)
    g = np.random.RandomState(5)
    N = 1024                                # drawn at twice the size
    cells = []
    #             leaves, length px, width of the blade, spread of the twigs, hanging
    for k, (count, size, aspect, twigs, hang) in enumerate(((210, 92, .80, 7, .75), (190, 124, .66, 8, .25), (200, 100, .92, 8, .35), (230, 96, .60, 10, .05))):
        rgb, al = np.zeros((N, N, 3), np.float32), np.zeros((N, N), np.float32)

        def over(c, m):
            nonlocal rgb, al
            rgb = c * m[..., None] + rgb * (1 - m[..., None])
            al = m + al * (1 - m)
        # skeleton: a stem from the lower edge and side twigs
        spots = []
        wood = np.zeros((N, N), np.float32)
        stem = [np.array([N / 2, N * .985])]
        a = -math.pi / 2 + g.normal() * .06
        for i in range(8):
            a += g.normal() * .10
            stem.append(stem[-1] + np.array([math.cos(a), math.sin(a)]) * N * .100)
        stem = np.array(stem)
        for i in range(len(stem) - 1):
            cv2.line(wood, tuple(stem[i].astype(int)), tuple(stem[i + 1].astype(int)), 1.0, int(9 - i * .8), cv2.LINE_AA)
            spots += [(stem[i] * (1 - t) + stem[i + 1] * t, math.atan2(*(stem[i + 1] - stem[i])[::-1])) for t in (.3, .8)] if i > 2 else []
        for i in range(twigs):
            s = .16 + .80 * (i + .5) / twigs
            p = np.array([np.interp(s * 8, np.arange(9), stem[:, j]) for j in (0, 1)])
            b = -math.pi / 2 + (1 if i % 2 else -1) * g.uniform(.65, 1.15)
            l = N * g.uniform(.26, .42) * (1.1 - .55 * abs(s - .45) * 2 * .5)
            for j in range(5):
                q = p + np.array([math.cos(b), math.sin(b)]) * l / 5
                cv2.line(wood, tuple(p.astype(int)), tuple(q.astype(int)), 1.0, max(2, 6 - j), cv2.LINE_AA)
                spots += [(p * (1 - t) + q * t, b) for t in (.25, .75)]
                p = q
                b += g.normal() * .12 + (.10 * hang if math.cos(b) > 0 else -.10 * hang)
        over(np.full((N, N, 3), .42, np.float32) * np.array([1.05, 1, .95], np.float32), wood * .95)
        order = np.argsort(g.rand(count))
        for z, i in enumerate(order):
            p, b = spots[i % len(spots)]
            c, m = L[g.randint(len(L))]
            l = size * g.uniform(.72, 1.18)
            w = l * aspect * g.uniform(.55, 1.0)                  # leaves are seen from different sides
            t = b + (1 if g.rand() < .5 else -1) * g.uniform(.2, 1.25)
            t = t * (1 - hang) + (math.pi / 2 + g.normal() * .6) * hang if hang > .5 else t
            root = p + g.normal(size=2) * 9
            # the picture of a leaf has its tip up: map its axis to the direction t
            ax, sd = np.array([math.cos(t), math.sin(t)]), np.array([-math.sin(t), math.cos(t)])
            h0, w0 = m.shape
            A = np.zeros((2, 3), np.float32)
            A[:, 0] = sd * w / w0
            A[:, 1] = -ax * l / h0
            A[:, 2] = root + ax * l - sd * w / 2
            pos = root + ax * l / 2
            e = int(l * .75) + 4
            x0, y0 = np.maximum(np.floor(pos).astype(int) - e, 0)
            x1, y1 = np.minimum(np.floor(pos).astype(int) + e, N)
            if x1 - x0 < 4 or y1 - y0 < 4:
                continue
            A[:, 2] -= (x0, y0)
            cc = cv2.warpAffine(c, A, (int(x1 - x0), int(y1 - y0)), flags=cv2.INTER_AREA if l < h0 else cv2.INTER_LINEAR)
            mm = cv2.warpAffine(m, A, (int(x1 - x0), int(y1 - y0)), flags=cv2.INTER_LINEAR)
            depth = z / count
            tone = (.50 + .62 * depth) * g.uniform(.85, 1.12) * np.array([1 + g.normal() * .10, 1.0, 1 + g.normal() * .08], np.float32)
            sub, sa = rgb[y0:y1, x0:x1], al[y0:y1, x0:x1]
            q = np.clip(mm * 1.15, 0, 1)
            rgb[y0:y1, x0:x1] = cc * tone * q[..., None] + sub * (1 - q[..., None])
            al[y0:y1, x0:x1] = q + sa * (1 - q)
        edge = np.ones((N, N), np.float32)
        edge[:6] = edge[-2:] = 0
        edge[:, :6] = edge[:, -6:] = 0
        al, rgb = al * edge, rgb * edge[..., None]
        cells.append(cv2.resize(np.dstack([rgb, al]), (N // 2, N // 2), interpolation=cv2.INTER_AREA))
    im = np.vstack([np.hstack(cells[:2]), np.hstack(cells[2:])])
    rgb, al = im[..., :3], im[..., 3:]
    mean = rgb.sum((0, 1)) / al.sum()
    # colours flow into the empty pixels so that small mips keep their tone
    lv = [(rgb, al)]
    while min(lv[-1][0].shape[:2]) > 2:
        c, q = lv[-1]
        lv.append((cv2.resize(c, None, fx=.5, fy=.5, interpolation=cv2.INTER_AREA), cv2.resize(q, None, fx=.5, fy=.5, interpolation=cv2.INTER_AREA)[..., None]))
    up = lv[-1][0] / np.maximum(lv[-1][1], 1e-4)
    for c, q in reversed(lv[:-1]):
        up = cv2.resize(up, (c.shape[1], c.shape[0]), interpolation=cv2.INTER_LINEAR)
        k = np.clip(q * 4, 0, 1)
        up = c / np.maximum(q, 1e-4) * k + up * (1 - k)
    # mean brightness .30 and hardly any own colour: the tint of the material gives it, single leaves still differ
    up = up / mean ** .85
    up = np.minimum(up / (rgb / mean ** .85).sum((0, 1)).mean() * al.sum() * .30, 1)
    print('leaves: cover', [round(float(c[..., 3].mean()), 2) for c in cells], 'mean', mean.round(3))
    return np.dstack([srgb(up), np.clip(al[..., 0], 0, 1)])


def birch(N=1024):
    """Bark of a birch, one metre along the trunk (x) and one metre around it (y), repeats in both directions."""
    import cv2
    g = np.random.RandomState(11)

    def soft(s, sx=None):
        a = g.standard_normal((N, N)).astype(np.float32)
        a = np.tile(a, (3, 3))
        a = cv2.GaussianBlur(a, (0, 0), sx or s, sigmaY=s)[N:2 * N, N:2 * N]
        return a / a.std()
    v = .60 + .050 * soft(60, 25) + .030 * soft(9, 4) + .022 * soft(1.6, 1.2)
    c = np.stack([v * 1.0, v * .965, v * .90], -1)
    dark = np.zeros((3 * N, 3 * N), np.float32)
    for i in range(330):                                        # short dashes across the trunk
        x, y, l = g.randint(N), g.randint(N), g.uniform(10, 85)
        for ox in (0, N, 2 * N):
            for oy in (0, N, 2 * N):
                cv2.ellipse(dark, (int(x + ox), int(y + oy)), (int(g.uniform(1.5, 3.4)), int(l)), 0, 0, 360, float(g.uniform(.35, .9)), -1, cv2.LINE_AA)
    for i in range(6):                                          # scars of old branches
        x, y, s = g.randint(N), g.randint(N), g.uniform(26, 60)
        for ox in (0, N, 2 * N):
            for oy in (0, N, 2 * N):
                h = np.random.RandomState(i)
                for j in range(26):
                    q = h.normal() * .5
                    cv2.ellipse(dark, (int(x + ox + s * (.35 * abs(q) + h.normal() * .10)), int(y + oy + s * q)), (int(s * .05 + 2), int(s * h.uniform(.10, .34))), h.normal() * 12, 0, 360, float(h.uniform(.6, 1)), -1, cv2.LINE_AA)
    dark = cv2.GaussianBlur(dark, (0, 0), 1.3)[N:2 * N, N:2 * N]
    dark = np.clip(dark + .35 * np.clip(soft(34, 60) - 1.5, 0, 1), 0, 1)[..., None]
    c = c * (1 - dark * .88) + np.array([.045, .038, .032]) * dark * .88
    return c


def main():
    import cv2
    src = sys.argv[1]
    out = pathlib.Path(__file__).resolve().parents[2] / 'SourceAssets/Textures'
    a = atlas(src)
    cv2.imwrite(str(out / 'T_SiteLeaves_BCA.png'), (a[..., [2, 1, 0, 3]] * 255 + .5).astype(np.uint8))
    b = lin(cv2.imread(os.path.join(src, 'island_tree_01/textures/island_tree_01_branches_diff_1k.png'))[..., ::-1])
    l = b.mean(-1, keepdims=True)
    b = l + (b - l) * .7
    b = np.rot90(b / b.mean() * .115 * np.array([1.06, 1.0, .90]))
    cv2.imwrite(str(out / 'T_SiteBark_BC.jpg'), (srgb(b)[..., ::-1] * 255 + .5).astype(np.uint8), [1, 90])
    cv2.imwrite(str(out / 'T_SiteBirch_BC.jpg'), (srgb(birch())[..., ::-1] * 255 + .5).astype(np.uint8), [1, 90])
    for t in modules():
        print(t.name, {m: sum(len(f) for f in s['f']) for m, s in t.part.items()})


if __name__ == '__main__':
    main()
