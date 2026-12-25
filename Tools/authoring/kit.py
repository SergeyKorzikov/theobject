"""Architectural kit: every module is a convex free cell or a convex solid in R4."""
import math

import numpy as np

from to4author import (AX, EW, EX, EY, EZ, Profile, Shape, V, arch, bowed, box, complete, disc, hull, normal_tag, poly, pose, prism, rect,
                       unit)

R = 0.30          # body radius
STEP = 0.20       # highest step the body climbs
G = R + 0.025     # dock half gap


# ------------------------------------------------------------------------------------------------ plans
def plan(prof, y, w):
    """Profile in the (x, z) plane, vertical range y, hidden range w."""
    s = prism(np.zeros(4), [EX, EZ, EY, EW], prof, y, w)
    ren = {'end-': 'floor', 'end+': 'ceil', 'hid-': 'w-', 'hid+': 'w+'}
    for p in s.pl:
        if p['tag'] in ren:
            p['tag'] = ren[p['tag']]
        elif p['tag'] != 'arc':
            p['tag'] = normal_tag(p['a'])
            p['frame'] = None
        if p['tag'] == 'arc' and p['frame'] is not None:
            o, t = p['frame']
            p['frame'] = (o, [t[1], EY, EW])
    return s


def elevation(prof, along, rng, w, o=(0, 0, 0, 0)):
    """Profile in a vertical plane swept along a horizontal axis: along='z' uses (x, y), 'x' uses (z, y)."""
    if along == 'z':
        return prism(o, [EX, EY, EZ, EW], prof, rng, w)
    if along == 'x':
        return prism(o, [EZ, EY, EX, EW], prof, rng, w)
    if along == 'w':
        return prism(o, [EX, EY, EW, EZ], prof, rng, w)  # w argument is the z range here
    raise ValueError(along)


def shear(shape, d, slope, origin):
    """y grows by slope metres per metre along d."""
    d = unit(d)
    o = np.asarray(origin, float)
    r = []
    for p in shape.pl:
        q = dict(p)
        a = p['a'] - d * slope * p['a'][1]
        b = p['b'] - slope * p['a'][1] * float(d @ o)
        l = np.linalg.norm(a)
        q['a'], q['b'] = a / l, b / l
        q['frame'] = None if p['tag'] in ('floor', 'ceil') else p['frame']
        r.append(q)
    return Shape(r)


# ------------------------------------------------------------------------------------------------ passages
class Passage:
    """Local frame of a passage: s across, t second transverse direction (hidden at B = I), d along."""

    def __init__(self, P, Q, s=None):
        self.P, self.Q = np.asarray(P, float), np.asarray(Q, float)
        dv = self.Q - self.P
        self.rise = dv[1]
        h = dv.copy()
        h[1] = 0
        self.len = np.linalg.norm(h)
        self.d = h / self.len
        if s is not None:
            s = np.asarray(s, float)
        elif abs(self.d[3]) > 0.999:
            s = EX
        else:
            s = unit(V(self.d[2], 0, -self.d[0], 0)) if np.hypot(self.d[0], self.d[2]) > 1e-9 else EX
        self.s = unit(s - self.d * (s @ self.d))
        rest = complete(self.d, prefer=(EY, self.s, EW, EZ, EX))
        # complete() returns d, y, s, t
        self.t = rest[3]
        if abs(self.t[3]) > 1e-9 and self.t[3] < 0:
            self.t = -self.t
        self.E = [self.s, EY, self.d, self.t]
        self.slope = self.rise / self.len

    def at(self, along, s=0.0, y=0.0, t=0.0):
        return self.P + self.d * along + self.s * s + self.t * t + EY * (y + self.slope * along)

    def cell(self, prof, r, ht):
        tr = ht if isinstance(ht, tuple) else (-ht, ht)
        sh = prism(self.P, self.E, prof, r, tr)
        if abs(self.slope) > 1e-9:
            sh = shear(sh, self.d, self.slope, self.P)
        return sh

    def slab(self, r, s, y, t):
        """Oriented box: along, across, height and second transverse ranges."""
        return self.cell(rect(s[0], s[1], y[0], y[1]), r, t)


def passage(lv, P, Q, prof, ht, mats=None, ext=(0.8, 0.8), bays=(), name=None, s=None, **k):
    """Core cell from P to Q plus wider bays: (t0, t1, profile, ht, mats)."""
    p = Passage(P, Q, s)
    if abs(p.slope) < 1e-9:
        lv.free(p.cell(prof, (-ext[0], p.len + ext[1]), ht), mats, name, **k)
    else:
        # a ramp between two level landings; a thin wedge closes the corner under its foot
        lv.free(p.cell(prof, (0.0, p.len), ht), mats, name, **k)
        lo, hi = (0.0, p.len) if p.rise > 0 else (p.len, 0.0)
        for c, sg, e in ((0.0, -1.0, ext[0]), (p.len, 1.0, ext[1])):
            q = Passage(p.at(c), p.at(c) + p.d, p.s)
            rng = (-e, 0.95) if sg < 0 else (-0.95, e)
            lv.free(q.cell(prof, rng, ht), mats, None if name is None else name + '.landing', **k)
        sg = 1.0 if p.rise > 0 else -1.0
        x0, x1 = prof.pts[0][0], prof.pts[1][0]
        pts = []
        for x in (x0, x1):
            for t in (-ht, ht):
                for al in (0.0, 1.0):
                    b = p.at(lo + sg * al, x, 0.0, t)
                    pts.append(b - EY * (0.05 + b[1] - p.at(lo)[1]))
                    pts.append(b)
        lv.solid(hull(pts), {'*': (mats or {}).get('floor', 'ConcreteFloor') if isinstance(mats, dict) else (mats or 'ConcreteFloor')}, None if name is None else name + '.foot')
    for b in bays:
        lv.free(p.cell(b[2], (b[0], b[1]), b[3]), b[4] if len(b) > 4 and b[4] else mats, None, map=False, **k)
    return p


def taper_bay(lv, p, t0, t1, ch, core, wide, hts, mats=None, **k):
    """Bay whose ends are chamfered: walls glide towards the core while moving along the passage."""
    pts = []
    for (a, prof, ht) in ((t0, core, hts[0]), (t0 + ch, wide, hts[1]), (t1 - ch, wide, hts[1]), (t1, core, hts[0])):
        for (x, y) in prof.pts:
            for q in (-ht, ht):
                pts.append(p.at(a, x, y, q))
    sh = hull(pts)
    return lv.free(sh, mats, None, map=False, **k)


# ------------------------------------------------------------------------------------------------ openings
WALLS = {'x-': (0, -1), 'x+': (0, 1), 'z-': (2, -1), 'z+': (2, 1), 'w-': (3, -1), 'w+': (3, 1), 'y+': (1, 1), 'y-': (1, -1)}


def recess(lv, wall, plane, r, depth, mats=None, back=None, inset=0.02, prof=None, **k):
    """Box recess behind a wall. r: ranges of the three other axes, dict such as dict(z=(..), y=(..), w=(..)).
    back: material of the far face."""
    ax, sg = WALLS[wall]
    rng = [None] * 4
    for key, v in r.items():
        rng[AX[key]] = v
    rng[ax] = (plane - inset, plane + depth) if sg > 0 else (plane - depth, plane + inset)
    s = box(*rng)
    tag = 'xyzw'[ax] + ('+' if sg > 0 else '-')
    if ax == 1:
        tag = 'ceil' if sg > 0 else 'floor'
    if back and back.startswith('Light') and depth <= 0.36 and mats in ('ConcreteDark', 'ConcreteLight', 'BlackMatte', 'PlasterRough'):
        mats = 'WhiteMatte'      # thin lines: the soffit carries the light to the edge
    m = dict(mats) if isinstance(mats, dict) else ({'*': mats, 'floor': mats, 'ceil': mats, 'wall': mats} if mats else {})
    if back:
        m[tag] = back
    k.setdefault('map', False)
    return lv.free(s, m, **k)


def window(lv, wall, plane, r, depth=0.6, light='LightDay', mats=None, mull=None, bar=0.06, barmat='MetalDark', **k):
    """Deep reveal with a luminous far plane and optional mullions along the first horizontal axis."""
    c = recess(lv, wall, plane, r, depth, mats, light, **k)
    if mull:
        ax, sg = WALLS[wall]
        key = [q for q in r if q not in ('y', 'w')][0] if ax != 2 and ax != 0 else ('z' if ax == 0 else 'x')
        lo, hi = r[key]
        pos = plane + sg * depth * 0.55
        for i in range(1, mull):
            c0 = lo + (hi - lo) * i / mull
            rng = [None] * 4
            for q, v in r.items():
                rng[AX[q]] = v
            rng[AX[key]] = (c0 - bar / 2, c0 + bar / 2)
            rng[ax] = (pos - bar, pos + bar)
            lv.solid(box(*rng), barmat, collide=False)
    return c


def skylight(lv, x, z, w, y, h, light='LightDay', mats=None, side=None, **k):
    """Shaft above the ceiling, lit from the top or from one side (hidden source)."""
    s = box(x, (y - 0.02, y + h), z, w)
    m = dict(mats) if isinstance(mats, dict) else ({'*': mats, 'wall': mats} if mats else {})
    m[side or 'ceil'] = light
    k.setdefault('map', False)
    return lv.free(s, m, **k)


def floor_cove(lv, wall, plane, rng, w, y=0.0, h=0.09, depth=0.32, light='LightLine', mats=None, **k):
    """Thin line of light at the foot of a wall (U08)."""
    ax, sg = WALLS[wall]
    other = 'z' if ax == 0 else 'x'
    r = {other: rng, 'y': (y, y + h), 'w': w}
    return recess(lv, wall, plane, r, depth, mats, light, **k)


def top_cove(lv, wall, plane, rng, w, y, h=0.5, depth=0.45, light='LightLine', mats=None, **k):
    """Slot along the top of a wall that washes it with light (U10). y is the ceiling height."""
    ax, sg = WALLS[wall]
    other = 'z' if ax == 0 else 'x'
    R4 = [None] * 4
    R4[AX[other]] = rng
    R4[3] = w
    R4[1] = (y - 0.02, y + h)
    R4[ax] = (plane - sg * depth if sg > 0 else plane, plane if sg > 0 else plane + depth)
    m = dict(mats or {})
    m['ceil'] = light
    k.setdefault('map', False)
    return lv.free(box(*R4), m, **k)


def door(lv, axis, at, thick, width, spring, rise, floor=0.0, w=(-1.2, 1.2), mats=None, seg=14, ov=0.75, **k):
    """Arched (rise > 0) or square opening through a wall; axis: passage direction, at: (cross centre, wall start)."""
    c, a0 = at
    pr = arch(width / 2, spring, rise, seg, c, floor) if rise > 0 else rect(c - width / 2, c + width / 2, floor, floor + spring)
    return lv.free(elevation(pr, axis, (a0 - ov, a0 + thick + ov), w), mats, **k)


# ------------------------------------------------------------------------------------------------ solids
def slab(lv, x, y, z, w, mats=None, **k):
    return lv.solid(box(x, y, z, w), mats, **k)


def column(lv, x, z, r, y, w, mat=None, seg=24, **k):
    return lv.solid(plan(disc(r, seg, x, z), y, w), mat, **k)


def stairs(lv, axis, sign, start, cross, w, y0, n, rise=0.16, tread=0.30, mats=None, base=None, soffit=None, nose=0.0, landing=0.0, **k):
    """n steps climbing from `start` along sign*axis. base: lower limit of the solid (None -> y0).
    soffit: thickness of an open flight with an inclined underside."""
    ax = AX[axis]
    oth = 'z' if axis == 'x' else 'x'
    lo = y0 if base is None else base
    for i in range(n):
        a0 = start + sign * tread * i - sign * nose
        a1 = start + sign * tread * (i + 1)
        if i == n - 1 and landing:
            a1 += sign * landing
        rng = [None] * 4
        rng[ax] = (min(a0, a1), max(a0, a1))
        rng[AX[oth]] = cross
        rng[3] = w
        top = y0 + rise * (i + 1)
        rng[1] = (max(lo, top - soffit) if soffit else lo, top)
        lv.solid(box(*rng), mats, **k)
    if soffit:
        # inclined slab under the treads
        e0, e1 = start, start + sign * tread * n
        pts = [(e0, lo if base is not None else y0), (e0 + sign * tread * 1.2, y0), (e1, y0 + rise * n - soffit), (e1, y0 + rise * n - 0.02), (e0, y0 + 0.02)]
        pr = poly(pts)
        s = elevation(pr, axis, cross, w) if False else None
        E = [EX, EY, EZ, EW] if axis == 'x' else [EZ, EY, EX, EW]
        s = prism(np.zeros(4), E, pr, cross, w)
        lv.solid(s, mats, **k)
    return y0 + rise * n, start + sign * tread * n


def spiral(lv, cx, cz, ri, ro, y0, n, w, a0=0.0, da=20.0, rise=0.17, thick=0.2, mats=None, full=False, base=None, **k):
    """Wedge steps around a column; da degrees per step, positive = counter clockwise in (x, z)."""
    for i in range(n):
        t0, t1 = math.radians(a0 + da * i), math.radians(a0 + da * (i + 1) + (2.0 if da > 0 else -2.0))
        # outer edge slightly beyond the chord so neighbouring steps stay tight
        ro2 = ro / math.cos((t1 - t0) / 2)
        pr = poly([(cx + ri * math.cos(t0), cz + ri * math.sin(t0)), (cx + ro * math.cos(t0), cz + ro * math.sin(t0)),
                   (cx + ro2 * math.cos((t0 + t1) / 2), cz + ro2 * math.sin((t0 + t1) / 2)),
                   (cx + ro * math.cos(t1), cz + ro * math.sin(t1)), (cx + ri * math.cos(t1), cz + ri * math.sin(t1))])
        top = y0 + rise * (i + 1)
        bot = (base if base is not None else y0) if full else top - thick
        lv.solid(plan(pr, (bot, top), w), mats, **k)
    return y0 + rise * n, a0 + da * n


def glass_rail(lv, axis, at, rng, y, w, h=1.02, panel=1.8, cap='MetalBrushed', glass='GlassWet', t=0.018, **k):
    """Glass balustrade along an axis at a fixed cross coordinate. y may be a pair for sloped runs."""
    ax = AX[axis]
    oth = AX['z' if axis == 'x' else 'x']
    lo, hi = rng
    n = max(1, int(round((hi - lo) / panel)))
    for i in range(n):
        a, b = lo + (hi - lo) * i / n + 0.012, lo + (hi - lo) * (i + 1) / n - 0.012
        r = [None] * 4
        r[ax], r[oth], r[1], r[3] = (a, b), (at - t / 2, at + t / 2), (y, y + h - 0.03), w
        lv.solid(box(*r), glass, light=False, **k)
    r = [None] * 4
    r[ax], r[oth], r[1], r[3] = (lo, hi), (at - 0.022, at + 0.022), (y + h - 0.03, y + h), w
    lv.solid(box(*r), cap, **k)


def bar_rail(lv, axis, at, rng, y, w, h=1.02, pitch=0.21, bar=0.024, mat='BlackSlat', **k):
    ax = AX[axis]
    oth = AX['z' if axis == 'x' else 'x']
    lo, hi = rng
    n = max(1, int(round((hi - lo) / pitch)))
    for i in range(n + 1):
        c = lo + (hi - lo) * i / n
        r = [None] * 4
        r[ax], r[oth], r[1], r[3] = (c - bar / 2, c + bar / 2), (at - bar / 2, at + bar / 2), (y, y + h - 0.04), w
        lv.solid(box(*r), mat, collide=False, **k)
    for (a, b) in ((h - 0.04, h), (0.06, 0.09)):
        r = [None] * 4
        r[ax], r[oth], r[1], r[3] = (lo, hi), (at - 0.028, at + 0.028), (y + a, y + b), w
        lv.solid(box(*r), mat, collide=(a > 0.5), **k)
    # solid barrier at body height made of two more slim rails
    r = [None] * 4
    r[ax], r[oth], r[1], r[3] = (lo, hi), (at - 0.02, at + 0.02), (y + 0.48, y + 0.51), w
    lv.solid(box(*r), mat, **k)


def slats(lv, axis, rng, pitch, width, r, mat='BlackSlat', collide=False, **k):
    """Parallel slats repeated along an axis; r: ranges of the remaining axes."""
    lo, hi = rng
    n = int((hi - lo) / pitch)
    off = (hi - lo - n * pitch) / 2
    for i in range(n + 1):
        c = lo + off + pitch * i
        q = [None] * 4
        for key, v in r.items():
            q[AX[key]] = v
        q[AX[axis]] = (c - width / 2, c + width / 2)
        if q[AX[axis]][1] > hi + 1e-9 or q[AX[axis]][0] < lo - 1e-9:
            continue
        lv.solid(box(*q), mat, collide=collide, texel=1.0, **k)


def pool(lv, prof, w, floor=0.0, level=-0.16, depth=1.6, water='WaterDeep', tile='TileCyan', coping=0.34, kerb=0.27, kmat=None, kerbw=True, **k):
    """Basin with opaque water, raised coping (higher than a step) around a convex plan profile."""
    kmat = kmat or tile
    lv.free(plan(prof, (floor - depth, floor + 0.6), w), tile, map=False, **k)
    lv.solid(plan(prof, (floor - depth, floor + level), w), {'*': tile, 'ceil': water}, collide=True, map=True, texel=0.7)
    n = len(prof.pts)
    c = np.mean(prof.pts, axis=0)
    # outward normals and mitred offset polygon
    off = []
    for i in range(n):
        p0, p1, p2 = (np.array(prof.pts[(i + q) % n]) for q in (-1, 0, 1))
        n0, n1 = unit2(p1 - p0), unit2(p2 - p1)
        m = n0 + n1
        m = m / (m @ n0) if abs(m @ n0) > 1e-6 else n0
        off.append(p1 + m * coping)
    ww = (w[0] - (coping if kerbw else 0), w[1] + (coping if kerbw else 0))
    for i in range(n):
        j = (i + 1) % n
        q = [tuple(prof.pts[i]), tuple(off[i]), tuple(off[j]), tuple(prof.pts[j])]
        s = plan(poly(q), (floor - 0.02, floor + kerb), ww)
        if prof.meta[i]['tag'] == 'arc':
            # smooth coping
            for p in s.pl:
                if abs(p['a'][1]) < 0.1 and abs(p['a'][3]) < 0.1:
                    e = np.array(prof.pts[j]) - np.array(prof.pts[i])
                    nn = unit2(e)
                    al = p['a'][0] * nn[0] + p['a'][2] * nn[1]
                    if abs(al) > 0.999:
                        m = prof.meta[i]
                        p['smooth'] = dict(c=V(m['c'][0], 0, m['c'][1], 0), a=[EX, EZ], r=[1.0, 1.0], sign=1.0 if al > 0 else -1.0)
        lv.solid(s, kmat, **k)
    if kerbw:
        for (a, b) in ((w[0] - coping, w[0]), (w[1], w[1] + coping)):
            lv.solid(plan(prof, (floor - 0.02, floor + kerb), (a, b)), kmat, **k)


def unit2(e):
    """Right hand normal of a counter-clockwise polygon edge."""
    e = np.asarray(e, float)
    e = e / np.linalg.norm(e)
    return np.array([e[1], -e[0]])


# ------------------------------------------------------------------------------------------------ stations
def pictogram(kind, sym, k=1.0):
    """Outlines of the luminous sign of a station as convex polygons (up, across), half size 0.22 k.
    frame: three nested squares, the light as it has to stand; compass: an arrow that points to the strokes of the wanted mark."""
    out = []
    if kind == 'frame':
        for h in (0.22, 0.135, 0.06):
            w = 0.022 if h > 0.1 else 0.018
            for sg in (-1, 1):
                c = sg * (h - w / 2)
                out.append([(-h, c - w / 2), (h, c - w / 2), (h, c + w / 2), (-h, c + w / 2)])
                out.append([(c - w / 2, -h + w), (c + w / 2, -h + w), (c + w / 2, h - w), (c - w / 2, h - w)])
    else:
        for i in range(sym):
            c = (i - (sym - 1) / 2) * 0.11
            out.append([(0.03, c - 0.018), (0.22, c - 0.018), (0.22, c + 0.018), (0.03, c + 0.018)])
        tip, tail, wing, w = -0.015, -0.105, 0.095, 0.036
        for sg in (-1, 1):
            out.append([(tip, 0.0), (tail, sg * wing), (tail - w, sg * wing), (tip - w * 1.35, 0.0)])
        out.append([(-0.22, -0.018), (tip - 0.03, -0.018), (tip - 0.03, 0.018), (-0.22, 0.018)])
    r = []
    for q in out:
        q = [(a * k, b * k) for a, b in q]
        area = sum(q[i][0] * q[(i + 1) % len(q)][1] - q[(i + 1) % len(q)][0] * q[i][1] for i in range(len(q)))
        r.append(q if area > 0 else q[::-1])
    return r


def dock(lv, tag, p, d, mat='ConcreteDark', top='MetalBrushed', mark='LightMark', side_h=0.34, console=True, t=None, sym=2, kind='frame'):
    """U shaped low cradle that physically centres the body within 2.5 cm on every horizontal axis.
    p: feet point, d: direction of approach (the body is pushed along d into the cradle)."""
    p = np.asarray(p, float)
    d = unit(d)
    t = EW if t is None else unit(t)
    if abs(d @ t) > 0.5:
        t = EX
    s = complete(d, prefer=(EY, t, EX, EZ, EW))[3]
    E = [s, EY, d, t]
    mouth, throat = 0.95, 0.05
    out = G + 0.60
    th = 0.16

    def wall(u, v, sg):
        # polygon in (d, u): body side is a convex funnel
        pts = [(-mouth, sg * (G + 0.48)), (-throat, sg * G), (G + 0.14, sg * G), (G + 0.14, sg * out), (-mouth, sg * out)]
        sh = prism(p, [d, u, EY, v], poly(pts), (-0.02, side_h), (-out, out), align=False)
        for q in sh.pl:
            q['tag'] = normal_tag(q['a'])
            q['frame'] = None
        lv.solid(sh, {'*': mat, 'ceil': top}, name=tag + '.side', texel=0.3)

    wall(s, t, 1)
    wall(s, t, -1)
    wall(t, s, 1)
    wall(t, s, -1)
    # front console, rising away from the body
    if console:
        pts = [(G, -0.02), (G + 0.62, -0.02), (G + 0.62, 1.02), (G + 0.50, 1.02), (G, side_h)]
        sh = prism(p, [d, EY, s, t], poly(pts), (-0.42, 0.42), (-out, out), align=False)
        for q in sh.pl:
            q['tag'] = 'ceil' if q['a'][1] > 0.4 else normal_tag(q['a'])
            q['frame'] = None
        lv.solid(sh, {'*': mat, 'ceil': top}, name=tag + '.console', texel=0.3, station=tag)
        # luminous sign on the sloped plate
        sl = (1.02 - side_h) / 0.50
        up, nrm = unit(d + EY * sl), unit(EY - d * sl)
        c = p + d * (G + 0.265) + EY * (side_h + 0.265 * sl)
        for q in pictogram(kind, sym):
            m = prism(c, [up, s, nrm, t], poly(q), (-0.012, 0.006), (-out, out), align=False)
            for z in m.pl:
                z['frame'] = None
            lv.solid(m, mark, name=tag + '.mark', collide=False, light=False, station=tag)
    else:
        lv.solid(prism(p, [d, EY, s, t], poly([(G, -0.02), (G + 0.14, -0.02), (G + 0.14, side_h), (G, side_h)]), (-out, out), (-out, out), align=False),
                 {'*': mat}, name=tag + '.stop', texel=0.3, station=tag)


def frame_station(lv, fid, p, d, spec, gate, sym=2, **k):
    """Geometric light frame; spec is an entry of puzzles_v05.json frames."""
    p = np.asarray(p, float)
    dock(lv, fid, p, d, sym=sym, **k)
    lv.frames.append(dict(id=fid, g=lv.gidx[lv.cur], dock=list(p), center=list(p + EY * 1.62), target=[list(c) for c in pose(spec['witness_local_rotations_deg']).T],
                          L=spec['rail_half_length_m'], tol=spec['rail_endpoint_tolerance_m'], dockRadius=spec['dock_radius_m'],
                          fwdTol=spec['forward_tolerance_deg'], upTol=spec['up_tolerance_deg'] if spec['up_tolerance_deg'] is not None else -1, gate=gate))


def compass_station(lv, cid, p, d, targets, tol, gate, **k):
    p = np.asarray(p, float)
    dock(lv, cid, p, d, kind='compass', **k)
    lv.compasses.append(dict(id=cid, g=lv.gidx[lv.cur], dock=list(p), center=list(p), tol=tol, dockRadius=0.05, gate=gate,
                             targets=[dict(id=t[0], p=list(map(float, t[1])), symbol=t[2]) for t in targets]))


def key_station(lv, kid, home, socket, spec, gate, floor=0.0, rim='LightLineCold', plinth='ConcreteDark', curb='MetalDark', wallmat=None, reach=None, mat='KeyMetal'):
    """Pedestal, protective kerb, finite socket and its luminous rim."""
    home, socket = np.asarray(home, float), np.asarray(socket, float)
    half = list(map(float, spec['half']))
    N = np.array(spec['normals'], float)
    H = list(map(float, spec['socket_half']))
    axis = socket - home
    L = np.linalg.norm(axis)
    axis = axis / L
    lv.keys.append(dict(id=kid, g=lv.gidx[lv.cur], home=list(home), socket=list(socket), half=half, normals=[list(n) for n in N], socketHalf=H,
                        clearance=0.02, axis=list(axis), gate=gate, mat=lv.mat(mat)))
    # finite socket, open towards the pedestal
    ins = int(np.argmax(np.abs(N @ axis)))
    sg = np.sign(N[ins] @ axis)
    sh = Shape()
    reach = reach if reach is not None else min(L, 2.6)
    for i in range(4):
        for q in (-1, 1):
            b = H[i] + q * (N[i] @ socket)
            tag = 'wall'
            if i == ins:
                if q == -sg:
                    b = H[i] + reach + q * (N[i] @ socket)
                tag = 'back' if q == sg else 'mouth'
            elif abs(N[i][1]) > 0.9:
                tag = 'floor' if q < 0 else 'ceil'
            sh.add(N[i] * q, b, tag)
    lv.free(sh, wallmat or 'MetalDark', kid + '.socket', map=False, texel=0.25, texelW=0.4)
    # glowing rim: a slightly larger shallow recess whose far face is luminous
    mouth = socket - axis * H[ins]
    sh = Shape()
    for i in range(4):
        for q in (-1, 1):
            if i == ins:
                c = N[i] * q
                b = (0.05 if q == sg else 0.03) + c @ mouth
                sh.add(c, b, 'back' if q == sg else 'mouth')
            else:
                sh.add(N[i] * q, H[i] + 0.045 + q * (N[i] @ socket), 'wall')
    lv.free(sh, {'*': 'MetalDark', 'back': rim}, kid + '.rim', map=False)
    if not lv.free4:
        x, _, z, w = home
        lv.solid(box((x - 0.26, x + 0.26), (floor - 0.02, floor + 0.34), (z - 0.26, z + 0.26), (w - 0.26, w + 0.26)), plinth, kid + '.plinth', station=kid)
        a, b = 1.46, 1.58
        for k in (0, 2, 3):
            for q in (-1, 1):
                r = [(x - b, x + b), (floor - 0.02, floor + 0.30), (z - b, z + b), (w - b, w + b)]
                c = home[k]
                r[k] = (c + a, c + b) if q > 0 else (c - b, c - a)
                lv.solid(box(*r), curb, kid + '.kerb', texel=0.4)


def slab_gate(lv, gid, a, b, p, t0, t1, hs, h, ht, mat='GatePanel', lines='LightLineCold', open_h=None, marks=True):
    """Sliding barrier that fills a passage completely: p is the Passage, hs half width, h height, ht hidden half width."""
    m = 0.06
    bodies = [(p.slab((t0, t1), (-hs - m, hs + m), (-m, h + m), (-ht - m, ht + m)), {'*': mat})]
    if marks:
        # A bar from side to side: closed. Upright strokes belong to the marks that a compass looks for, they must not
        # appear on a gate beside its console.
        bodies.append((p.slab((t0 - 0.02, t1 + 0.02), (-hs + 0.14, hs - 0.14), (1.205, 1.295), (-ht - m, ht + m)), {'*': lines}))
    lv.gate(gid, a, b, bodies, open=(0, (open_h or h) + 0.12, 0, 0))


def exit_passage(lv, P, d, length=5.0, a=0.85, h=2.6, group=None, mats=None, light='LightExit', ht=1.25, light_exit=False):
    """Short neutral corridor towards the next chapter, ends in a soft luminous opening."""
    P = np.asarray(P, float)
    d = unit(d)
    p = passage(lv, P, P + d * length, rect(-a, a, 0, h), ht, mats, ext=(0.8, 0.0))
    # luminous far plane slightly beyond the trigger
    s = p.cell(rect(-a, a, 0, h), (length - 0.02, length + 0.35), ht)
    for q in s.pl:
        if q['tag'] == 'end+':
            q['tag'] = 'lum'
    lv.free(s, {**(mats or {}), 'lum': light}, map=False)
    lv.set_exit(d, P + d * (length - 1.05), group or lv.cur, center=P + d * (length - 1.05), light=light_exit)
    return p


def entry(lv, z0, z1, x=0.0, w=0.0, a=0.95, h=2.7, y=0.0, mats=None, ht=1.25, light='LightDim', depth=0.3):
    """Vestibule of a chapter: the player starts facing +Z."""
    lv.free(box((x - a, x + a), (y, y + h), (z0, z1), (w - ht, w + ht)), mats)
    s = box((x - a, x + a), (y, y + h), (z0 - depth, z0 + 0.02), (w - ht, w + ht))
    lv.free(s, {**(mats or {}), 'z-': light}, map=False)


def funnel(lv, end, w1, r0, r1, mats=None, name=None, **k):
    """The hall closes towards a passage along W: cross-section r0 at the hall limit `end`, r1 at w1.
    r = (x0, x1, y0, y1, z0, z1).  The cell starts 0.9 m inside the hall so that the eroded volumes overlap."""
    sg = 1 if w1 > end else -1
    a = [(x, y, z, end - 0.9 * sg) for x in r0[0:2] for y in r0[2:4] for z in r0[4:6]]
    b = [(x, y, z, w1) for x in r1[0:2] for y in r1[2:4] for z in r1[4:6]]
    return lv.free(hull(a + b), mats, name, **k)


def seam(lv, p, r, side, y, t, depth=0.12, light='LightLineCold', hs=0.0, mats='WhiteMatte', floor=0.0, s=None, **k):
    """Line of light that follows a passage (its true direction in R4).  side: left, right, floor, ceil.
    y: height range for walls; for floor/ceil: s gives the across range and y the level."""
    if side == 'left':
        sh = p.slab(r, (-hs - depth, -hs + 0.02), y, t)
    elif side == 'right':
        sh = p.slab(r, (hs - 0.02, hs + depth), y, t)
    elif side == 'floor':
        sh = p.slab(r, s, (y - depth, y + 0.02), t)
    else:
        sh = p.slab(r, s, (y - 0.02, y + depth), t)
    m = {'*': mats, 'wall': mats, 'floor': mats, 'ceil': mats, side: light}
    return lv.free(sh, m, map=False, **k)


def arcade(lv, axis, at, thick, openings, rng, y0, top, w, mats=None, seg=12, piers=True, **k):
    """Wall with arched openings, made of convex piers and spandrels with a smooth intrados.
    axis: direction along the wall ('x' or 'z'); at: start of the wall thickness on the other axis;
    openings: list of (centre, half width, springing height); rng: extent of the wall along the axis."""
    E = [EX, EY, EZ, EW] if axis == 'x' else [EZ, EY, EX, EW]
    op = sorted(openings)
    cur = rng[0]

    def put(prof, name):
        sh = prism(np.zeros(4), E, prof, (at, at + thick), w, align=False)
        for q in sh.pl:
            if q['tag'] == 'arc':
                q['smooth']['sign'] = -1.0
                q['tag'] = 'vault'
            else:
                q['tag'] = normal_tag(q['a'])
                q['frame'] = None
        return lv.solid(sh, mats, name, **k)

    for (c, a, s) in op:
        if piers and c - a > cur + 1e-6:
            put(rect(cur, c - a, y0, top), 'pier')
        arc = 0.0
        step = 2 * a * math.sin(math.pi / (2 * seg))
        for i in range(seg):
            t0, t1 = math.pi * i / seg, math.pi * (i + 1) / seg
            p0 = (c + a * math.cos(t0), y0 + s + a * math.sin(t0))
            p1 = (c + a * math.cos(t1), y0 + s + a * math.sin(t1))
            # counter-clockwise: lower edge runs from the left point to the right one
            pts = [p1, p0, (p0[0], top), (p1[0], top)]
            half = seg / 2.0
            up = i < half
            v0 = y0 + s + (arc if up else seg * step - arc)
            # the edge is traversed from p1 to p0, so the perimeter coordinate starts at the far end
            v1 = y0 + s + (arc + step if up else seg * step - arc - step)
            meta = [dict(tag='arc', c=(c, y0 + s), r=(a, a), v0=v1, vs=-1.0 if up else 1.0), dict(tag='side'), dict(tag='side'), dict(tag='side')]
            put(Profile(pts, meta), 'spandrel')
            arc += step
        cur = c + a
    if piers and rng[1] > cur + 1e-6:
        put(rect(cur, rng[1], y0, top), 'pier')


def blind_arch(lv, wall, plane, c, a, s, y0, w, depth=1.6, mats=None, seg=14, back=None, **k):
    """Dark arched niche: wall as in recess(), c: centre along the wall."""
    ax, sg = WALLS[wall]
    pr = arch(a, s, a, seg, c, y0)
    into = 0.8 if depth > 0.7 else 0.02         # deep niches can be entered
    r = (plane - into, plane + depth) if sg > 0 else (plane - depth, plane + into)
    sh = elevation(pr, 'z' if ax == 2 else 'x', r, w)
    m = dict(mats) if isinstance(mats, dict) else ({'*': mats, 'floor': mats, 'ceil': mats, 'wall': mats, 'vault': mats} if mats else {})
    if back:
        m['end+' if sg > 0 else 'end-'] = back
    return lv.free(sh, m, map=False, **k)


# ------------------------------------------------------------------------------------------------ without a floor (L12)
class Passage4:
    """Passage in any direction of R4 with the interface of Passage; profiles are centred."""

    def __init__(self, P, Q, u=EY, s=EX):
        self.P, self.Q = np.asarray(P, float), np.asarray(Q, float)
        dv = self.Q - self.P
        self.len = np.linalg.norm(dv)
        self.d = dv / self.len
        e = complete(self.d, prefer=(u, s, EZ, EW, EX, EY))
        self.u, self.s, self.t = e[1], e[2], e[3]
        self.E = [self.s, self.u, self.d, self.t]
        # right handed cross-section is irrelevant for planes, keep the order (s, u)
        self.slope, self.rise = 0.0, 0.0

    def at(self, along, s=0.0, y=0.0, t=0.0):
        return self.P + self.d * along + self.s * s + self.u * y + self.t * t

    def cell(self, prof, r, ht):
        tr = ht if isinstance(ht, tuple) else (-ht, ht)
        return prism(self.P, self.E, prof, r, tr)

    def slab(self, r, s, y, t):
        return self.cell(rect(s[0], s[1], y[0], y[1]), r, t)


def dock4(lv, tag, p, d, mark='LightMark', sym=2, mat='MetalBrushed', u=EY, kind='frame'):
    """Cone of six thin rods.  Pressing forward centres the spherical body on every transverse axis and stops it at p."""
    p = np.asarray(p, float)
    d = unit(d)
    e = complete(d, prefer=(u, EX, EZ, EW, EY))
    al = math.radians(40.0)
    th = 0.013
    for k in range(1, 4):
        for sg in (-1, 1):
            v = e[k] * sg
            back = -math.cos(al) * d + math.sin(al) * v         # along the rod, away from the throat
            out = math.sin(al) * d + math.cos(al) * v           # from the centre of the body to the rod
            oth = [e[j] for j in range(1, 4) if j != k]
            c = p + out * (R + 0.003)
            sh = prism(c, [back, oth[0], out, oth[1]], rect(-0.06, 1.05, -th, th), (0.0, 2 * th), (-th, th), align=False)
            for q in sh.pl:
                q['tag'] = 'wall'
                q['frame'] = None
            lv.solid(sh, mat, tag + '.rod', light=False, texel=0.5)
            # luminous tips outside the reach of the body
            tip = prism(c, [back, oth[0], out, oth[1]], rect(1.05, 1.13, -th * 1.6, th * 1.6), (-0.6 * th, 2.6 * th), (-th * 1.6, th * 1.6), align=False)
            for q in tip.pl:
                q['tag'] = 'wall'
                q['frame'] = None
            lv.solid(tip, mark, tag + '.tip', collide=False, light=False, texel=0.5)
    # plate with notches on the axis
    c = p + d * 1.45
    a = 0.17
    sh = prism(c, [e[2], e[1], d, e[3]], rect(-a, a, -a, a), (0.0, 0.04), (-a, a), align=False)
    for q in sh.pl:
        q['tag'] = 'wall'
        q['frame'] = None
    lv.solid(sh, 'ConcreteDark', tag + '.plate', light=False, station=tag, texel=0.5)
    for o in pictogram(kind, sym, 0.66):
        m = prism(c, [e[1], e[2], d, e[3]], poly(o), (-0.006, 0.012), (-a, a), align=False)
        for q in m.pl:
            q['tag'] = 'wall'
            q['frame'] = None
        lv.solid(m, mark, tag + '.mark', collide=False, light=False, station=tag, texel=0.5)


def frame_station4(lv, fid, p, d, spec, gate, sym=2):
    p = np.asarray(p, float)
    dock4(lv, fid, p, d, sym=sym)
    lv.frames.append(dict(id=fid, g=lv.gidx[lv.cur], dock=list(p), center=list(p), target=[list(c) for c in pose(spec['witness_local_rotations_deg']).T],
                          L=spec['rail_half_length_m'], tol=spec['rail_endpoint_tolerance_m'], dockRadius=spec['dock_radius_m'],
                          fwdTol=spec['forward_tolerance_deg'], upTol=spec['up_tolerance_deg'] if spec['up_tolerance_deg'] is not None else -1, gate=gate))


def compass_station4(lv, cid, p, d, targets, tol, gate, sym=2):
    p = np.asarray(p, float)
    dock4(lv, cid, p, d, sym=sym, kind='compass')
    lv.compasses.append(dict(id=cid, g=lv.gidx[lv.cur], dock=list(p), center=list(p), tol=tol, dockRadius=0.05, gate=gate,
                             targets=[dict(id=t[0], p=list(map(float, t[1])), symbol=t[2]) for t in targets]))


def gate4(lv, gid, a, b, p, t0, t1, half, mat='WhiteMatte', line='LightLine'):
    """Barrier across a centred square passage of half size `half`; slides along the first transverse axis."""
    m = 0.06
    q = half + m
    bodies = [(p.slab((t0, t1), (-q, q), (-q, q), (-q, q)), {'*': mat, 'wall': mat, 'floor': mat, 'ceil': mat})]
    # one bar: closed, see slab_gate
    bodies.append((p.slab((t0 - 0.02, t1 + 0.02), (-half + 0.14, half - 0.14), (-0.045, 0.045), (-q, q)), {'*': line, 'wall': line, 'floor': line, 'ceil': line}))
    lv.gate(gid, a, b, bodies, open=tuple(p.s * (2 * half + 0.14)))
