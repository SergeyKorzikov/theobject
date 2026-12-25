"""Geometry of the epilogue: an ordinary three dimensional place, artistic reconstruction after references U04 and U05.
Coordinates: x right, y up, z towards the forest, metres.  The centre of the fenced square is the origin, the square is turned by 25 degrees.
Only numpy is used here; light is baked and pictures are made by bake.py."""
import math

import numpy as np

A = math.radians(25.0)
CA, SA = math.cos(A), math.sin(A)
rng = np.random.RandomState(1974)


def world(lx, lz, y=0.0):
    """Local coordinates of the turned square -> world."""
    return np.array([lx * CA - lz * SA, y, lx * SA + lz * CA])


class Mesh:
    """Triangles grouped by material.  Faces carry their own vertices, so every face has a flat normal unless smooth ones are given."""

    def __init__(self, name):
        self.name, self.part = name, {}

    def sec(self, m):
        return self.part.setdefault(m, dict(v=[], n=[], t=[], f=[], c=[]))

    def grid(self, m, P, uv=None, N=None, c=None):
        """P: (a, b, 3) array of points; the normal follows dP/da x dP/db in (x, z, y) space."""
        s = self.sec(m)
        a, b = P.shape[:2]
        k = sum(len(x) for x in s['v'])
        if N is None:
            u, w = P[-1, 0] - P[0, 0], P[0, -1] - P[0, 0]
            n = cross(u, w)
            l = np.linalg.norm(n)
            if l < 1e-12:
                return
            N = np.broadcast_to(n / l, P.shape)
        if uv is None:
            uv = boxmap(P.reshape(-1, 3), N.reshape(-1, 3))
        s['v'].append(P.reshape(-1, 3))
        s['n'].append(np.asarray(N).reshape(-1, 3))
        s['t'].append(np.asarray(uv).reshape(-1, 2))
        s['c'].append(np.zeros((a * b, 1)) if c is None else np.asarray(c, float).reshape(-1, 1))
        i, j = np.meshgrid(np.arange(a - 1), np.arange(b - 1), indexing='ij')
        q = (i * b + j).ravel()
        F = np.concatenate([np.stack([q, q + b, q + b + 1], 1), np.stack([q, q + b + 1, q + 1], 1)])
        # every triangle turns counter-clockwise around its outer normal in right handed (x, z, y)
        B, M = P.reshape(-1, 3)[:, [0, 2, 1]], np.asarray(N).reshape(-1, 3)[:, [0, 2, 1]]
        g = np.cross(B[F[:, 1]] - B[F[:, 0]], B[F[:, 2]] - B[F[:, 0]])
        turn = (g * M[F].sum(1)).sum(1) < 0
        F[turn] = F[turn][:, [0, 2, 1]]
        s['f'].append(F + k)

    def quad(self, m, p, u, v, du, dv, **k):
        """Parallelogram p + [0,1]u + [0,1]v with du x dv cells, facing u x v."""
        p, u, v = (np.asarray(q, float) for q in (p, u, v))
        a, b = np.linspace(0, 1, du + 1)[:, None, None], np.linspace(0, 1, dv + 1)[None, :, None]
        self.grid(m, p + a * u + b * v, **k)

    def box(self, m, c, e, h, cell=0.6, skip=()):
        """Oriented box: centre, three unit axes, half sizes."""
        c = np.asarray(c, float)
        e = [np.asarray(q, float) for q in e]
        for i in range(3):
            j, k = (i + 1) % 3, (i + 2) % 3
            for s in (-1, 1):
                if (i, s) in skip:
                    continue
                o = c + e[i] * (s * h[i])
                u, v = (e[j] * (2 * h[j]), e[k] * (2 * h[k]))
                du, dv = max(1, int(round(2 * h[j] / cell))), max(1, int(round(2 * h[k] / cell)))
                if float(cross(u, v) @ e[i]) * s < 0:
                    u, v, du, dv = v, u, dv, du
                self.quad(m, o - u / 2 - v / 2, u, v, du, dv)

    def bar(self, m, a, b, w, h=None, up=(0, 1, 0), cell=0.6, caps=True):
        """Beam between two points with section w x h."""
        a, b = np.asarray(a, float), np.asarray(b, float)
        d = b - a
        l = np.linalg.norm(d)
        d = d / l
        u = np.asarray(up, float)
        if abs(d @ u) > 0.95:
            u = np.array([1.0, 0, 0])
        s = np.cross(d, u)
        s /= np.linalg.norm(s)
        t = np.cross(s, d)
        self.box(m, (a + b) / 2, (d, s, t), (l / 2, w / 2, (h or w) / 2), cell, () if caps else ((0, -1), (0, 1)))

    def tube(self, m, pts, r, seg=8, smooth=True, closed=False):
        """Round tube along a polyline; r scalar or per point."""
        pts = np.asarray(pts, float)
        n = len(pts)
        r = np.broadcast_to(np.asarray(r, float), (n,))
        P, N = np.zeros((n, seg + 1, 3)), np.zeros((n, seg + 1, 3))
        ref = np.array([0.0, 1.0, 0.0])
        for i in range(n):
            d = pts[(i + 1) % n if closed else min(n - 1, i + 1)] - pts[i - 1 if closed or i else 0]
            d = d / np.linalg.norm(d)
            q = ref if abs(d @ ref) < 0.95 else np.array([1.0, 0, 0])
            s = np.cross(d, q)
            s /= np.linalg.norm(s)
            t = np.cross(s, d)
            for j in range(seg + 1):
                a = 2 * math.pi * j / seg
                N[i, j] = s * math.cos(a) + t * math.sin(a)
                P[i, j] = pts[i] + N[i, j] * r[i]
        L = np.concatenate([[0], np.cumsum(np.linalg.norm(np.diff(pts, axis=0), axis=1))])
        uv = np.stack(np.broadcast_arrays(L[:, None], (np.arange(seg + 1) * 2 * math.pi * np.mean(r) / seg)[None, :]), -1)
        if float(cross(P[-1, 0] - P[0, 0], P[0, 1] - P[0, 0]) @ N[0, 0]) < 0:
            P, N, uv = P[::-1], N[::-1], uv[::-1]
        self.grid(m, P, uv, N)

    def arrays(self):
        r = []
        for m, s in self.part.items():
            r.append((m, np.concatenate(s['v']), np.concatenate(s['n']), np.concatenate(s['t']), np.concatenate(s['c']), np.concatenate(s['f'])))
        return r

    def tris(self):
        return sum(sum(len(f) for f in s['f']) for s in self.part.values())


def cross(u, w):
    """Cross product that gives the outer side in left handed (x, y, z) coordinates."""
    return -np.cross(u, w)


def boxmap(P, N):
    """Metres on the dominant plane."""
    a = np.abs(N)
    k = np.argmax(a + np.array([0.01, 0.02, 0.0]), axis=1)
    uv = np.zeros((len(P), 2))
    uv[k == 0] = P[k == 0][:, [2, 1]]
    uv[k == 1] = P[k == 1][:, [0, 2]]
    uv[k == 2] = P[k == 2][:, [0, 1]]
    return uv


def frame(x, z, yaw=0.0, y=0.0):
    """Placement: position and turn around the vertical axis in degrees (from +x towards +z)."""
    return [float(x), float(y), float(z), float(yaw)]


# --------------------------------------------------------------------------------------------- tower
# The first material stays in the mesh, the others get a mesh of their own: the Metal renderer can lose the end of a mesh with
# more than 16384 vertices (see TOMeshComponent.cpp).
SPLIT = {'Tower': 'TowerMetal'}


def tower():
    t = Mesh('Tower')
    C, S = 'TowerConcrete', 'TowerSteel'
    H, w = 2.98, 0.40
    top = 31.4
    lev = [3.2, 8.8, 14.4, 20.0, 25.6, 30.6]
    t.box(C, (0, 0.2, 0), np.eye(3), (4.0, 0.3, 4.0), 0.8)
    cols = [(x, z) for x in (-H, 0, H) for z in (-H, 0, H) if (x, z) != (0, 0)]
    for x, z in cols:
        t.bar(C, (x, 0.4, z), (x, top, z), w, cell=0.65)
    core = [(-1.72, -1.1), (1.72, -1.1), (-1.72, 1.1), (1.72, 1.1)]
    for x, z in core:
        t.bar(C, (x, 0.4, z), (x, lev[-1], z), 0.30, cell=0.8)
    # what ends in a column stops a little before its outer face, two surfaces in one plane would flicker
    o = H + w / 2 - 0.012
    for k, y in enumerate(lev):
        # slab with a well for the stairs
        hx, hz = 1.95, 1.25
        last = k == len(lev) - 1
        rects = [((-o, o), (-o, -hz)), ((-o, o), (hz, o)), ((-o, -hx), (-hz, hz)), ((hx, o), (-hz, hz))]
        if last:
            rects.append(((-hx, 0.4), (-hz, hz)))
        for (x0, x1), (z0, z1) in rects:
            t.box(C, ((x0 + x1) / 2, y - 0.09, (z0 + z1) / 2), np.eye(3), ((x1 - x0) / 2, 0.09, (z1 - z0) / 2), 0.547)
        for s in (-1, 1):      # edge beams and one beam across
            t.bar(C, (-o, y - 0.36, s * H), (o, y - 0.36, s * H), 0.32, 0.46, cell=0.6)
            t.bar(C, (s * H, y - 0.36, -o), (s * H, y - 0.36, o), 0.32, 0.46, cell=0.6)
            t.bar(C, (-o + 0.018, y - 0.30, s * 1.1), (o - 0.018, y - 0.30, s * 1.1), 0.22, 0.34, cell=0.8)
        # rails
        h = 1.1
        mat = 'TowerGreen' if k == 4 else 'TowerRail'
        for s in (-1, 1):
            for ax in (0, 2):
                a, b = np.zeros(3), np.zeros(3)
                a[ax], b[ax] = -o, o
                a[2 - ax] = b[2 - ax] = s * (H + w / 2 - 0.06)
                a[1] = b[1] = y
                up = np.array([0, 1.0, 0])
                for q in ((0.55, 1.1) if k != 4 else (1.1,)):
                    t.bar('TowerRail', a + up * q, b + up * q, 0.045, cell=2.0)
                if k == 4:
                    t.bar(mat, a + up * 0.55, b + up * 0.55, 0.02, 1.0, cell=0.58)
                for i in range(9):
                    p = a + (b - a) * i / 8
                    t.bar('TowerRail', p, p + up * h, 0.04, cell=2.0, caps=False)
    # diagonals: crosses in both bays of every storey, single struts above the ground
    base = [0.5] + lev
    for k in range(6):
        y0, y1 = base[k] + (0.05 if k else 0.1), base[k + 1] - 0.6
        for s in (-1, 1):
            for bay in (-1, 1):
                for ax in (0, 2):
                    def P(u, y):
                        q = np.zeros(3)
                        q[ax], q[2 - ax], q[1] = u, s * (H + 0.02), y
                        return q
                    a, b = (0.16, H - 0.16) if bay > 0 else (-H + 0.16, -0.16)
                    if k == 0:
                        pairs = [((a if bay > 0 else b), (b if bay > 0 else a))]
                    else:
                        pairs = [(a, b), (b, a)]
                    for n, (u0, u1) in enumerate(pairs):
                        off = np.zeros(3)
                        off[2 - ax] = (0.07 if n else -0.07) * s
                        t.bar(S, P(u0, y0) + off, P(u1, y1) + off, 0.15, cell=0.8, caps=False)
    # stairs: two flights per storey inside the core
    base = [0.5] + lev
    for k in range(5 + 1):
        y0, y1 = base[k], base[k + 1]
        n = 2 if y1 - y0 > 4 else 1
        for f in range(n):
            a, b = y0 + (y1 - y0) * f / n, y0 + (y1 - y0) * (f + 1) / n
            d = 1 if f % 2 == 0 else -1
            z = -0.58 if f % 2 == 0 else 0.58
            m = 12
            for i in range(m):
                x = d * (-1.2 + 2.4 * (i + 0.5) / m)
                t.box(C, (x, a + (b - a) * (i + 0.5) / m, z), np.eye(3), (0.13, (b - a) / m / 2 + 0.03, 0.46), 1.0)
            for zz in (z - 0.46, z + 0.46):
                t.bar('TowerRail', (-1.2 * d, a + 1.0, zz), (1.2 * d, b + 1.0, zz), 0.035, cell=3.0)
                for i in range(4):
                    x = d * (-1.2 + 2.4 * i / 3)
                    t.bar('TowerRail', (x, a + (b - a) * i / 3, zz), (x, a + (b - a) * i / 3 + 1.0, zz), 0.03, cell=3.0, caps=False)
            if f < n - 1:
                t.box(C, (d * 1.56, b - 0.07, 0), np.eye(3), (0.36, 0.07, 1.05), 0.8)
    # a cylinder of ribbed metal at the foot, ropes
    ring = [(1.35 * math.cos(q), 1.35 * math.sin(q)) for q in np.linspace(0, 2 * math.pi, 41)]
    t.tube('TowerSheet', [(0.9, 0.5, -0.9), (0.9, 1.3, -0.9), (0.9, 2.1, -0.9), (0.9, 2.55, -0.9)], 1.15, 28)
    o = H + w / 2
    for x, z in ((-2.4, -o - 0.1), (-1.2, -o - 0.12), (1.8, -o - 0.1), (o + 0.1, -1.4), (o + 0.12, 1.1), (-o - 0.1, 0.8)):
        t.bar('TowerRail', (x, 2.0, z), (x, 30.2, z), 0.018, cell=9.0, caps=False)
    t.bar('TowerRail', (2.4, top - 0.7, 2.2), (2.4, top + 4.0, 2.2), 0.04, cell=3.0)
    return t


# --------------------------------------------------------------------------------------------- fence
PANEL = 2.625


def fence():
    t = Mesh('FencePanel')
    G = 'FenceGreen'
    n = 17
    for i in range(n):
        x = PANEL * (i + 0.5) / n
        t.bar(G, (x, 0.16, 0), (x, 2.52, 0), 0.046, 0.022, up=(0, 0, 1), cell=1.2, caps=False)
    for y in (0.34, 1.34, 2.34):
        t.bar(G, (0, y, 0.022), (PANEL, y, 0.022), 0.03, 0.05, cell=1.4, caps=False)
    t.bar(G, (0, 0, 0.03), (0, 2.66, 0.03), 0.085, cell=0.9)
    for s in (-1, 1):
        t.bar(G, (0, 2.62, 0.03), (0, 3.02, 0.03 + s * 0.36), 0.05, cell=1.0)
    t.box('Kerb', (PANEL / 2, 0.06, 0), np.eye(3), (PANEL / 2, 0.08, 0.09), 1.4)
    return t


def coil():
    """Concertina of razor wire: flat ribbons, loops lean in turns."""
    t = Mesh('RazorCoil')
    R, n, seg = 0.40, 11, 16
    for i in range(n):
        x0 = PANEL * (i + 0.5) / n
        lean = math.radians(34) * (1 if i % 2 else -1)
        r = R * (0.94 + 0.12 * rng.rand())
        P = np.zeros((seg + 1, 2, 3))
        N = np.zeros_like(P)
        for j in range(seg + 1):
            a = 2 * math.pi * j / seg
            y, z = r * math.sin(a), r * math.cos(a)
            c = np.array([x0 + z * math.tan(lean) * 0.8 + 0.05 * math.sin(a), 2.94 + y, 0.03 + z])
            e = np.array([0, math.sin(a), math.cos(a)])
            for k, s in enumerate((-1, 1)):
                P[j, k] = c + (np.array([1.0, 0, 0]) * 0.55 + e * 0.45) * (s * 0.012)
                N[j, k] = e
        t.grid('RazorWire', P, np.zeros(P.shape[:2] + (2,)), N)
    for (y, z) in ((3.02, 0.39), (3.02, -0.33), (2.72, 0.12)):
        t.bar('RazorWire', (0, y, z), (PANEL, y, z), 0.012, cell=3.0, caps=False)
    return t


# --------------------------------------------------------------------------------------------- small buildings
def gatehouse():
    t = Mesh('Gatehouse')
    C, D = 'GateConcrete', 'DarkGlass'
    h, w = 2.42, 1.16
    E = np.eye(3)
    for s in (-1, 1):
        t.box(C, (s * w, h / 2, 0), E, (0.09, h / 2, w + 0.09), 0.4)
    t.box(C, (0, h / 2, w), E, (w - 0.09, h / 2, 0.09), 0.4)
    # front wall around two low windows
    y0, y1 = 1.46, 1.84
    for (x0, x1, a, b) in ((-w + 0.09, w - 0.09, 0, y0), (-w + 0.09, w - 0.09, y1, h), (-w + 0.09, -0.74, y0, y1), (-0.18, 0.18, y0, y1), (0.74, w - 0.09, y0, y1)):
        t.box(C, ((x0 + x1) / 2, (a + b) / 2, -w), E, ((x1 - x0) / 2, (b - a) / 2, 0.09), 0.4)
    for s in (-1, 1):
        c = (s * 0.46, (y0 + y1) / 2, -w + 0.04)
        t.box(D, c, E, (0.28, 0.19, 0.01), 1.0)
        for (dx, dy, hx, hy) in ((0, 0.175, 0.28, 0.015), (0, -0.175, 0.28, 0.015), (0.265, 0, 0.015, 0.19), (-0.265, 0, 0.015, 0.19)):
            t.box('TowerRail', (c[0] + dx, c[1] + dy, -w - 0.02), E, (hx, hy, 0.05), 1.0)
    t.box(C, (0, h + 0.07, 0), E, (w + 0.17, 0.08, w + 0.17), 0.4)
    t.box(C, (0, 0.0, 0), E, (w + 0.2, 0.1, w + 0.2), 0.4)
    return t


def barn():
    """7 x 10 m, the ridge along the longer side, blue metal sheet."""
    t = Mesh('Barn')
    E = np.eye(3)
    w, l, h, r = 3.5, 5.0, 2.5, 4.1
    for s in (-1, 1):
        t.box('BarnWall', (s * w, h / 2, 0), E, (0.1, h / 2, l), 0.7)
        # gable: rectangle and triangle
        t.box('BarnWall', (0, h / 2, s * l), E, (w - 0.1, h / 2, 0.1), 0.7)
        n = 10
        a = np.linspace(-w, w, n + 1)
        P = np.zeros((n + 1, 2, 3))
        P[:, 0] = np.stack([a, np.full(n + 1, h), np.full(n + 1, s * (l + 0.1))], 1)
        P[:, 1] = np.stack([a, h + (r - h) * (1 - np.abs(a) / w), np.full(n + 1, s * (l + 0.1))], 1)
        t.grid('BarnWall', P if s > 0 else P[::-1], N=np.broadcast_to(np.array([0, 0, float(s)]), P.shape))
    o = 0.55
    sl = (r - h) / w
    for s in (-1, 1):
        # corrugated sheet as real geometry
        m = 160
        z = np.linspace(-l - o, l + o, m + 1)
        wave = 0.028 * np.cos(z * 2 * math.pi / 0.28)
        x = np.linspace(0, w + o, 7)
        P = np.zeros((7, m + 1, 3))
        P[..., 0] = s * x[:, None]
        P[..., 1] = r + 0.1 - sl * x[:, None] + wave[None, :]
        P[..., 2] = z[None, :]
        dz = -0.028 * np.sin(z * 2 * math.pi / 0.28) * 2 * math.pi / 0.28
        N = np.stack(np.broadcast_arrays(s * sl, 1.0, -dz[None, :].repeat(7, 0)), -1)
        N /= np.linalg.norm(N, axis=-1, keepdims=True)
        uv = np.stack(np.broadcast_arrays(x[:, None], z[None, :]), -1)
        if s > 0:
            P, N, uv = P[::-1], N[::-1], uv[::-1]
        t.grid('BarnRoof', P, uv, N)
        t.box('BarnTrim', (s * (w + o), r + 0.04 - sl * (w + o), 0), E, (0.03, 0.09, l + o), 1.2)
    t.box('BarnTrim', (0, r + 0.15, 0), E, (0.16, 0.03, l + o), 1.2)
    t.box('BarnDoor', (-0.2, 1.1, -l - 0.11), E, (1.35, 1.1, 0.03), 0.7)
    return t


def lamp():
    t = Mesh('Lamp')
    h = 6.4
    p = [(0, 0, 0), (0, 2, 0), (0, 4, 0), (0, h - 0.5, 0)] + [(0, h - 0.5 + 0.5 * math.sin(a), 0.5 - 0.5 * math.cos(a)) for a in np.linspace(0.25, math.pi / 2 * 0.8, 5)]
    p.append((0, h + 0.16, 1.05))
    t.tube('LampPole', p, [0.085, 0.075, 0.066, 0.055, 0.05, 0.047, 0.045, 0.043, 0.042, 0.04], 8)
    e = np.array([0, 0.30, 0.95])
    e /= np.linalg.norm(e)
    t.box('LampHead', np.array([0, h + 0.2, 1.3]), (np.array([1.0, 0, 0]), np.cross(e, [1.0, 0, 0]), e), (0.14, 0.06, 0.33), 1.0)
    t.box('Kerb', (0, 0.05, 0), np.eye(3), (0.2, 0.08, 0.2), 1.0)
    return t


def block():
    t = Mesh('Block')
    t.box('GateConcrete', (0, 0.29, 0), np.eye(3), (1.19, 0.29, 0.29), 0.3)
    return t


# --------------------------------------------------------------------------------------------- ground
ROAD0, ROAD1 = -42.6, -33.6            # far and near edge of the asphalt


def noise(x, z, f, seed):
    """Smooth value noise, deterministic."""
    r = np.random.RandomState(seed)
    T = r.rand(64, 64)
    u, v = np.asarray(x) * f, np.asarray(z) * f
    i, j = np.floor(u).astype(int), np.floor(v).astype(int)
    a, b = u - i, v - j
    a, b = a * a * (3 - 2 * a), b * b * (3 - 2 * b)
    g = lambda p, q: T[p % 64, q % 64]
    return (g(i, j) * (1 - a) + g(i + 1, j) * a) * (1 - b) + (g(i, j + 1) * (1 - a) + g(i + 1, j + 1) * a) * b


def mound(x, z):
    """Heap of soil between the road and the gatehouse."""
    d = ((x + 4.5) / 9.5) ** 2 + ((z + 31.2) / 1.15) ** 2
    h = np.clip(1 - d, 0, 1) ** 0.8 * (0.30 + 0.42 * noise(x, z, 0.9, 3) + 0.16 * noise(x, z, 2.7, 4))
    return h


def height(x, z):
    h = 0.05 * (noise(x, z, 0.35, 1) - 0.5) + 0.03 * (noise(x, z, 1.3, 2) - 0.5)
    near = np.clip((np.abs(z - (ROAD0 + ROAD1) / 2) - 4.5) / 2.5, 0, 1)       # level with the road at its edges
    return h * near - 0.012 + mound(x, z)


def steps(a, b, c, d, fine, coarse):
    return np.unique(np.round(np.concatenate([np.arange(a, b, coarse), np.arange(b, c, fine), np.arange(c, d + coarse * 0.5, coarse)]), 3))


def ground():
    t = Mesh('Ground')
    xs, zs = steps(-150, -34, 26, 150, 0.75, 6.0), steps(-130, -48, -9, 80, 0.75, 4.0)
    X, Z = np.meshgrid(xs, zs, indexing='ij')
    Y = height(X, Z)
    P = np.stack([X, Y, Z], -1)
    gx = (height(X + 0.1, Z) - height(X - 0.1, Z)) / 0.2
    gz = (height(X, Z + 0.1) - height(X, Z - 0.1)) / 0.2
    N = np.stack([-gx, np.ones_like(gx), -gz], -1)
    N /= np.linalg.norm(N, axis=-1, keepdims=True)
    # weight of grass: bare soil at the road, on the mound and along the fence
    lx, lz = X * CA + Z * SA, -X * SA + Z * CA
    d_f = np.maximum(np.abs(lx) - 21, np.abs(lz) - 21)
    edge = np.abs(Z - (ROAD0 + ROAD1) / 2) - 4.5
    g = 0.95 * np.clip((edge - 0.5) / 2.2, 0, 1) - 1.6 * np.clip(mound(X, Z) * 4, 0, 1) - 0.55 * np.clip(1 - np.abs(d_f - 0.4) / 1.4, 0, 1)
    g = np.clip(g + 0.55 * (noise(X, Z, 0.45, 7) - 0.5) + 0.35 * (noise(X, Z, 1.7, 8) - 0.5), 0, 1)
    g[d_f < 0] = 0
    below = np.clip((-Z - 49.6) / 2.2, 0, 1) * np.clip((73.0 + Z) / 3.0, 0, 1)
    g = g * (1 - .88 * below)
    P2 = np.swapaxes(P, 0, 1)
    t.grid('SiteGround', P2, np.stack([P2[..., 0], P2[..., 2]], -1), np.swapaxes(N, 0, 1), np.swapaxes(g, 0, 1))
    return t, (xs, zs, g)


def yard():
    """Gravel inside the fence."""
    t = Mesh('Yard')
    a = np.linspace(-20.9, 20.9, 43)
    P = np.zeros((43, 43, 3))
    for i, lx in enumerate(a):
        for j, lz in enumerate(a):
            P[i, j] = world(lx, lz)
    P[..., 1] = 0.035 + 0.05 * (noise(P[..., 0], P[..., 2], 0.5, 11) - 0.5)
    P = np.swapaxes(P, 0, 1)
    t.grid('SiteGravel', P, np.stack([P[..., 0], P[..., 2]], -1), np.broadcast_to(np.array([0, 1.0, 0]), P.shape))
    return t


def road():
    t = Mesh('Road')
    x = np.arange(-240, 240.1, 4.0)
    z0 = ROAD0
    for (w, m, n) in ((0.28, 'Asphalt', 1), (0.13, 'RoadPaint', 1), (4.02, 'Asphalt', 3), (0.14, None, 1), (4.02, 'Asphalt', 3), (0.13, 'RoadPaint', 1), (0.28, 'Asphalt', 1)):
        z = np.linspace(z0, z0 + w, n + 1)
        if m:
            P = np.stack(np.broadcast_arrays(x[None, :], 0.0, z[:, None]), -1)
            t.grid(m, P, np.stack([P[..., 0], P[..., 2]], -1), np.broadcast_to(np.array([0, 1.0, 0]), P.shape))
        else:      # broken line: four metres of paint, eight of asphalt
            for k in range(0, len(x) - 1):
                P = np.stack(np.broadcast_arrays(x[None, k:k + 2], 0.0, z[:, None]), -1)
                t.grid('RoadPaint' if k % 3 == 0 else 'Asphalt', P, np.stack([P[..., 0], P[..., 2]], -1), np.broadcast_to(np.array([0, 1.0, 0]), P.shape))
        z0 += w
    return t


def clump(seed):
    """Tuft of grass: bent blades of three triangles."""
    r = np.random.RandomState(seed)
    t = Mesh('Grass%d' % seed)
    for i in range(13):
        a, l, w = r.rand() * 2 * math.pi, 0.16 + 0.26 * r.rand() ** 1.5, 0.007 + 0.006 * r.rand()
        b = np.array([r.randn() * 0.06, 0, r.randn() * 0.06])
        d, s = np.array([math.cos(a), 0, math.sin(a)]), np.array([-math.sin(a), 0, math.cos(a)])
        bend = 0.25 + 0.6 * r.rand()
        P = np.zeros((3, 2, 3))
        for k, q in enumerate((0.0, 0.55, 1.0)):
            c = b + d * (bend * l * q * q) + np.array([0, l * q * (1 - 0.25 * bend * q), 0])
            ww = w * (1 - 0.92 * q ** 1.5)
            P[k, 0], P[k, 1] = c - s * ww, c + s * ww
        t.grid('GrassBlade', P, np.zeros((3, 2, 2)) + r.rand(), np.broadcast_to(np.array([0, 1.0, 0]), P.shape), np.array([[0, 0], [0.55, 0.55], [1, 1]]))
    return t


# --------------------------------------------------------------------------------------------- placement
SPAWN = (-12.2, -44.6)
TOWER = (0.0, -3.0)


def inside(x, z, m=0.0):
    lx, lz = x * CA + z * SA, -x * SA + z * CA
    return max(abs(lx), abs(lz)) < 21 + m


def place():
    """name -> list of [x, y, z, yaw, scale]"""
    I = {}
    put = lambda n, p, yaw, s=1.0: I.setdefault(n, []).append([round(float(v), 4) for v in (p[0], p[1], p[2], yaw, s)])
    d = 25.0
    put('Tower', world(*TOWER), d)
    put('Barn', world(-13, 12), d)
    put('Gatehouse', world(-13.0, -21.3), d)
    for (a, yaw) in (((-21, -21), 0), ((21, -21), 90), ((21, 21), 180), ((-21, 21), 270)):
        e = np.array([math.cos(math.radians(yaw)), math.sin(math.radians(yaw))])
        for i in range(16):
            lx, lz = np.array(a) + e * PANEL * i
            if yaw == 0 and abs(lx + PANEL / 2 + 13.0) < 1.5:
                continue                  # the gatehouse stands in the line of the fence
            put('FencePanel', world(lx, lz), d + yaw)
            put('RazorCoil', world(lx, lz), d + yaw)
    for (lx, lz, yaw) in ((-19.6, -8.5, 90), (-19.6, 6.0, 90), (-6.5, 19.4, 0), (8.0, 19.4, 0), (19.4, 14.0, 270), (19.4, 1.0, 270), (19.4, -12.0, 270), (8.4, -19.6, 180), (-3.0, 8.6, 180)):
        put('Lamp', world(lx, lz), d + yaw)
    for i in range(5):
        put('Block', world(-18.2 + 2.5 * i, -17.6, 0.03), d + rng.randn() * 1.5)
    for i in range(3):
        put('Block', world(-17.0 + 2.5 * i, -17.6, 0.61), d + rng.randn() * 1.5)
    for (x, z, yaw) in ((7.2, -27.4, 8), (10.4, -26.6, 21), (14.6, -25.2, 24), (18.4, -24.4, 4)):
        put('Block', (x, 0.0, z), yaw)
    # boulders on the mound
    for i in range(34):
        x, z = -5.5 + rng.randn() * 3.4, -31.1 + rng.randn() * 0.42
        s = 0.16 + 0.34 * rng.rand() ** 2.2
        put('Rock%d' % (i % 3), (x, float(mound(np.array(x), np.array(z))) - 0.10 * s, z), rng.rand() * 360, s)
    # grass: dense between the road and the fence, a little behind the observer
    xs = []
    for i in range(16000):
        x, z = -34 + 58 * rng.rand(), -33.2 + 19 * rng.rand() if rng.rand() < 0.8 else -56 + 12.6 * rng.rand()
        edge = abs(z - (ROAD0 + ROAD1) / 2) - 4.5
        if inside(x, z, 0.5) or edge < 0.35 or float(mound(np.array(x), np.array(z))) > 0.12:
            continue
        w = np.clip((edge - 0.2) / 2.2, 0, 1) * (0.35 + 1.1 * float(noise(np.array(x), np.array(z), 0.45, 7)))
        dist = math.hypot(x - SPAWN[0], z - SPAWN[1])
        if rng.rand() > w * np.clip(1.5 - dist / 38, 0.15, 1):
            continue
        xs.append((x, z))
        if len(xs) >= 4200:
            break
    for (x, z) in xs:
        put('Grass%d' % rng.randint(1, 4), (x, float(height(np.array(x), np.array(z))), z), rng.rand() * 360, 0.75 + 0.65 * rng.rand())
    # forest: rows behind the square, groves at the sides, a distant line all around
    T = []
    def tree(x, z, h, kinds, sink=0.1, foot=1.0, top=1.0):
        T.append((x, z, h, kinds[rng.randint(len(kinds))], sink, foot, top))
    allk = (0, 1, 2, 3, 4, 5, 6, 7)
    def behind(x, z0):
        """First place behind the fence for a given x."""
        for q in np.arange(z0, 70, 1.0):
            if not inside(x, q, 2.2):
                return q
    for row, (z0, n, jitter, sink) in enumerate(((13.5, 64, 1.2, .62), (16, 66, 1.6, .30), (20, 64, 2.0, .22), (25, 60, 2.5, .12), (31, 56, 3, .05), (38, 52, 4, .0))):
        for i in range(n):
            x = -108 + 216 * (i + rng.rand()) / n
            z = z0 + rng.randn() * jitter
            if inside(x, z, 2.2):
                z = behind(x, z0) + abs(rng.randn()) * jitter
            h = (12.5 + 6.5 * rng.rand()) * (0.62 if row == 0 else 1.0)
            # shrubs and young trees: broadleaved crowns that start below the ground line
            tree(x, z, h, (2, 3, 4, 6, 2, 4) if row == 0 else allk, sink * (0.75 + 0.5 * rng.rand()))
    for i in range(46):
        s = -1 if i % 2 else 1
        x, z = s * (50 + 55 * rng.rand() ** 0.8), -14 + 27 * rng.rand() ** 0.6
        tree(x, z, 9 + 7 * rng.rand(), allk, .32 * rng.rand())
    for i in range(150):
        x = -150 + 300 * (i + rng.rand()) / 150
        tree(x, -98 - 18 * rng.rand(), 12 + 6 * rng.rand(), allk, .08 + .42 * rng.rand())
    for i in range(84):
        s = -1 if i % 2 else 1
        tree(s * (118 + 26 * rng.rand()), -98 + 112 * rng.rand(), 12 + 6 * rng.rand(), allk, .08 + .42 * rng.rand())
    belt(put, tree, allk)
    I['Trees'] = [[round(float(v), 3) for v in (x, -h * q, z, h)] + [int(k), a, b] for (x, z, h, k, q, a, b) in T]
    return I


def belt(put, card, allk):
    """Forest belt along the whole road on the side opposite to the tower, and the roadside trees beyond the square.
    Near the observer the trees and shrubs are bodies, far away they are pictures."""
    r = np.random.RandomState(77)
    y = lambda x, z: float(height(np.array(x), np.array(z)))
    broad = (2, 3, 4, 6, 2, 3, 5, 4)
    kinds, share = ('TreeA', 'TreeB', 'TreeC', 'TreeD', 'TreeE'), (.30, .24, .20, .13, .13)
    for row, (z0, step, jz) in enumerate(((-51.9, 3.3, .45), (-55.3, 3.5, .7), (-59.0, 3.9, .8))):
        x = -232 + row * 1.3
        while x < 232:
            x += step * r.uniform(.62, 1.42)
            z = z0 + r.normal() * jz
            near = -70 + row * 8 < x < 52 - row * 8
            if near:
                k = kinds[r.choice(5, p=share)]
                put(k, (x, y(x, z), z), r.rand() * 360, r.uniform(.80, 1.12))
            else:
                card(x, z, r.uniform(10.5, 16.5), broad, .02 * r.rand(), .50 - .08 * row, 1.0)
    # shrubs close the edge towards the road
    x = -74.0
    while x < 56:
        x += r.uniform(.7, 2.3)
        z = -50.2 - 1.1 * r.rand() if r.rand() < .72 else -52.5 - 4 * r.rand()
        put(('BushA', 'BushB', 'BushC')[r.choice(3, p=(.4, .35, .25))], (x, y(x, z), z), r.rand() * 360, r.uniform(.65, 1.15))
    for s, x0 in ((-1, 74), (1, 56)):
        x = float(x0)
        while x < 232:
            x += r.uniform(1.5, 4.0)
            card(s * x, -50.6 - 1.5 * r.rand(), r.uniform(3.2, 6.5), (2, 4, 6, 5), .30 + .2 * r.rand(), .65, 1.0)
    # depth of the belt
    for z0 in (-62.5, -66.0, -70.0):
        x = -235.0
        while x < 235:
            x += r.uniform(2.2, 5.0)
            card(x, z0 + r.normal() * .9, r.uniform(10, 16), broad + (0, 7), .03 + .12 * r.rand() * (r.rand() < .4), .34, .85)
    # the other side of the road: trees begin beyond the square and lead to the forest
    for s, x0 in ((-1, 66), (1, 60)):
        for row in range(5):
            x = x0 + 5 * row + 4 * r.rand()
            while x < 236:
                x += r.uniform(2.6, 5.2)
                card(s * x, -25.5 + 5.0 * row + r.normal() * .8, r.uniform(9.5, 16), broad if row < 2 else allk, .03 + .25 * r.rand() * (r.rand() < .35), .60, 1.0)


def walls():
    """Polylines that keep the observer on the roadside, outside of the fence."""
    C0, C1, C3 = world(-21, -21), world(21, -21), world(-21, 21)
    n0, n1 = np.array([SA, 0, -CA]), np.array([-CA, 0, -SA])        # outer normals of the two visible sides
    p = lambda a: [round(float(a[0]), 3), round(float(a[2]), 3)]
    q0 = C0 + n0 * 0.85 + n1 * 0.85
    east = C0 + (C1 - C0) * 0.72 + n0 * 0.85
    west = C0 + (C3 - C0) * 0.30 + n1 * 0.85
    g = [world(-13 + a, -21.3 + b) for (a, b) in ((-1.9, 0.4), (-1.9, -1.9), (1.9, -1.9), (1.9, 0.4))]
    outer = [p(west), p(q0), p(g[0]), p(g[1]), p(g[2]), p(g[3]), p(east), [float(p(east)[0]) + 0.4, -49.5], [-36.0, -49.5], [-36.0, float(p(west)[1])], p(west)]
    heap = [[-4.5 + 9.3 * math.cos(a), -31.2 + 1.25 * math.sin(a)] for a in np.linspace(0, 2 * math.pi, 15)]
    return [outer, [[round(v, 3) for v in q] for q in heap]]


def patches():
    return [dict(y=0.0, surface=0, poly=[[-240, ROAD0], [240, ROAD0], [240, ROAD1], [-240, ROAD1]])]


def sky_dome():
    """Inner side of a sphere; its colour depends only on the direction."""
    t = Mesh('Sky')
    a, b = np.linspace(-0.35, math.pi / 2, 15), np.linspace(0, 2 * math.pi, 33)
    P = np.stack(np.broadcast_arrays(np.cos(a)[:, None] * np.cos(b)[None], np.sin(a)[:, None] + 0 * b[None], np.cos(a)[:, None] * np.sin(b)[None]), -1)
    t.grid('Sky', P * 900.0, np.zeros(P.shape[:2] + (2,)), -P)
    return t


def unique():
    g, info = ground()
    return [tower(), barn(), gatehouse(), g, yard(), road()], info


def modules():
    import belt as trees_of_the_belt
    return [fence(), coil(), lamp(), block(), clump(1), clump(2), clump(3)] + trees_of_the_belt.modules()


if __name__ == '__main__':
    u, _ = unique()
    for m in u + modules():
        print('%-12s %6d tris  %s' % (m.name, m.tris(), ', '.join(m.part)))
    I = place()
    print({k: len(v) for k, v in I.items()})
    print(walls())
