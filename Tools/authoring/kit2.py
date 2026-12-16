"""Monumental forms: curved walls, domes, flights, galleries, and bodies that change along the hidden axis."""
import math

import numpy as np

from kit import *
from kit import R, unit2
from to4author import *


# ------------------------------------------------------------------------------------------------ transformations
def lean(shape, move, along, slope, origin=0.0):
    """Oblique body: it drifts along `move` by `slope` metres per metre of `along` (usually EW)."""
    move, along = np.asarray(move, float), np.asarray(along, float)
    r = []
    for p in shape.pl:
        q = dict(p)
        k = slope * float(p['a'] @ move)
        a = p['a'] - along * k
        b = p['b'] - k * origin
        l = np.linalg.norm(a)
        q['a'], q['b'] = a / l, b / l
        q['frame'] = None if p['tag'] != 'arc' else p['frame']
        r.append(q)
    return Shape(r)


def hip(shape, slopes, along=EW, center=0.0, flat=0.0):
    """The chosen faces lean inwards with the distance from `center` along the hidden axis: a vault that closes like an eye.
    slopes: dict tag -> metres per metre."""
    along = np.asarray(along, float)
    r = []
    for p in shape.pl:
        k = slopes.get(p['tag'], 0.0)
        if not k:
            r.append(p)
            continue
        for s in (-1.0, 1.0):
            q = dict(p)
            a = p['a'] + along * (s * k)
            b = p['b'] + k * flat + s * k * center
            l = np.linalg.norm(a)
            q['a'], q['b'] = a / l, b / l
            r.append(q)
        if flat > 0:
            r.append(p)
    return Shape(r)


def meet(*shapes):
    """Intersection of convex shapes, for example a curved plan under a curved section."""
    r = []
    for s in shapes:
        for p in s.pl:
            if not any(np.allclose(p['a'], q['a'], atol=1e-9) and abs(p['b'] - q['b']) < 1e-7 for q in r):
                r.append(p)
    return Shape(r)


def plan4(prof, o, e0, e1, e3, y, hid):
    """Profile in the horizontal plane (e0, e1) of R4, vertical range y, range hid along the remaining axis e3."""
    o = np.array(o, float)
    o[1] = 0.0                  # y is always absolute
    s = prism(o, [e0, e1, EY, e3], prof, y, hid)
    ren = {'end-': 'floor', 'end+': 'ceil', 'hid-': 'side', 'hid+': 'side'}
    for p in s.pl:
        if p['tag'] in ren:
            p['tag'] = ren[p['tag']]
            p['frame'] = None
        elif p['tag'] == 'arc':
            f, t = p['frame']
            p['frame'] = (f, [t[1], EY, np.asarray(e3, float)])
        else:
            p['tag'] = normal_tag(p['a'])
            p['frame'] = None
    return s


# ------------------------------------------------------------------------------------------------ profiles
def wedge_of(r, a0, a1, seg):
    """Sector of a disc with its corner in the origin; angles in degrees, at most 180 between them."""
    pts, meta = [(0.0, 0.0)], [dict(tag='side')]
    L = 0.0
    ring = [(r * math.cos(math.radians(a0 + (a1 - a0) * i / seg)), r * math.sin(math.radians(a0 + (a1 - a0) * i / seg))) for i in range(seg + 1)]
    for i in range(seg):
        pts.append(ring[i])
        meta.append(dict(tag='arc', c=(0.0, 0.0), r=(r, r), v0=L, vs=1.0))
        L += math.hypot(ring[i + 1][0] - ring[i][0], ring[i + 1][1] - ring[i][1])
    pts.append(ring[-1])
    meta.append(dict(tag='side'))
    if abs(a1 - a0 - 180) < 1e-9:      # the corner lies on the chord
        pts, meta = pts[1:], meta[1:]
    return Profile(pts, meta)


def quarter(x0, x1, y0, y1, r, side='left', seg=12):
    """Room section whose one wall bends into the ceiling with radius r."""
    pts, meta = [], []
    if side == 'left':
        pts = [(x0, y0), (x1, y0), (x1, y1)]
        meta = [dict(tag='floor'), dict(tag='right'), dict(tag='ceil')]
        c = (x0 + r, y1 - r)
        ring = [(c[0] + r * math.cos(math.pi / 2 + math.pi / 2 * i / seg), c[1] + r * math.sin(math.pi / 2 + math.pi / 2 * i / seg)) for i in range(seg + 1)]
    else:
        pts = [(x0, y0), (x1, y0)]
        meta = [dict(tag='floor'), dict(tag='right')]
        c = (x1 - r, y1 - r)
        ring = [(c[0] + r * math.cos(math.pi / 2 * i / seg), c[1] + r * math.sin(math.pi / 2 * i / seg)) for i in range(seg + 1)]
    L = 0.0
    if side == 'left' and abs(x0 + r - x1) < 1e-9:
        pts.pop()
        meta.pop()
    for i in range(seg):
        pts.append(ring[i])
        meta.append(dict(tag='arc', c=c, r=(r, r), v0=L, vs=1.0))
        L += math.hypot(ring[i + 1][0] - ring[i][0], ring[i + 1][1] - ring[i][1])
    if side == 'left':
        pts.append(ring[-1])
        meta.append(dict(tag='left'))
    else:
        pts.append(ring[-1])
        meta.append(dict(tag='ceil'))
        pts.append((x0, y1))
        meta.append(dict(tag='left'))
    return Profile(pts, meta)


def pointed(a, h, rise, seg=7, cx=0.0, y0=0.0):
    """Gothic arch: two arcs that meet in an edge. a half width, h springing, rise above the springing (>= a)."""
    # circle through (a, 0) and (0, rise) with its centre on the springing line
    c = (a * a - rise * rise) / (2 * a)
    r = a - c
    top = math.asin(rise / r)
    pts = [(cx - a, y0), (cx + a, y0)]
    meta = [dict(tag='floor'), dict(tag='right')]
    right = [(cx + c + r * math.cos(top * i / seg), y0 + h + r * math.sin(top * i / seg)) for i in range(seg + 1)]
    left = [(2 * cx - p[0], p[1]) for p in reversed(right)]
    L = h
    for i in range(seg):
        pts.append(right[i])
        meta.append(dict(tag='arc', c=(cx + c, y0 + h), r=(r, r), v0=L, vs=1.0))
        L += math.hypot(right[i + 1][0] - right[i][0], right[i + 1][1] - right[i][1])
    for i in range(seg):
        pts.append(left[i])
        meta.append(dict(tag='arc', c=(cx - c, y0 + h), r=(r, r), v0=L, vs=-1.0))
        L -= math.hypot(left[i + 1][0] - left[i][0], left[i + 1][1] - left[i][1])
    pts.append(left[-1])
    meta.append(dict(tag='left'))
    return Profile(pts, meta)


# ------------------------------------------------------------------------------------------------ rooms
def bend(lv, c, e0, e1, e3, r0, r1, a0, a1, y, hid, mats=None, core=None, seg=12, name=None, **k):
    """Curved corridor around c in the horizontal plane (e0, e1) of R4.  The plane may contain W.
    Returns a function: (angle in degrees, radius) -> point on the floor."""
    c = np.asarray(c, float)
    e0, e1, e3 = (np.asarray(e, float) for e in (e0, e1, e3))
    lv.free(plan4(wedge_of(r1, a0, a1, seg), c, e0, e1, e3, y, hid), mats, name, **k)
    d = 3.0 if a1 - a0 < 174 else (180 - (a1 - a0)) / 2 - 1e-6
    d = max(d, 0.0)
    lv.solid(plan4(wedge_of(r0, a0 - d, a1 + d, seg), c, e0, e1, e3, (y[0] - 0.05, y[1] + 0.05), (hid[0] - 0.05, hid[1] + 0.05)), core or mats, None if name is None else name + '.core', map=True)

    def at(angle, r=None, yy=None):
        t = math.radians(angle)
        q = c + e0 * ((r if r is not None else (r0 + r1) / 2) * math.cos(t)) + e1 * ((r if r is not None else (r0 + r1) / 2) * math.sin(t))
        q[1] = y[0] if yy is None else yy
        return q
    return at


def ring_light(lv, c, e0, e1, e3, r, a0, a1, y, hid, depth=0.25, light='LightLine', mats='WhiteMatte', seg=8, outer=True, **k):
    """Line of light along a curved wall: outer=True sits behind the outer wall of radius r."""
    c = np.asarray(c, float)
    for i in range(seg):
        t0, t1 = a0 + (a1 - a0) * i / seg, a0 + (a1 - a0) * (i + 1) / seg
        p = []
        for t in (t0, t1):
            u = np.array([math.cos(math.radians(t)), math.sin(math.radians(t))])
            p.append((u * (r - 0.14), u * (r + depth)) if outer else (u * (r - depth), u * (r + 0.14)))
        pr = poly([tuple(p[0][0]), tuple(p[0][1]), tuple(p[1][1]), tuple(p[1][0])])
        s = plan4(pr, c, np.asarray(e0, float), np.asarray(e1, float), np.asarray(e3, float), y, hid)
        far = np.asarray(e0, float) * math.cos(math.radians((t0 + t1) / 2)) + np.asarray(e1, float) * math.sin(math.radians((t0 + t1) / 2))
        for q in s.pl:
            if float(q['a'] @ far) * (1 if outer else -1) > 0.99:
                q['tag'] = 'lum'
        lv.free(s, {'*': mats, 'wall': mats, 'floor': mats, 'ceil': mats, 'lum': light}, map=False, **k)


def dome(lv, c, r, y0, spring, rise, w, mats=None, seg=24, rings=5, name=None, shrink=0.0, w0=None, cut=None, **k):
    """Round hall with a spherical (elliptic) cap. shrink: how fast the plan closes along W from w0."""
    cx, cz = c
    rows = [(r, y0), (r, spring)] + [(r * math.cos(math.pi / 2 * i / rings), spring + rise * math.sin(math.pi / 2 * i / rings)) for i in range(1, rings)]
    s = Shape()
    s.add(-EY, -y0, 'floor')
    top = rows[-1]
    s.add(EY, top[1] + (spring + rise - top[1]) * 0.35, 'ceil')
    cen = V(cx, spring, cz, 0)
    for j in range(len(rows) - 1):
        (ra, ya), (rb, yb) = rows[j], rows[j + 1]
        for i in range(seg):
            t = 2 * math.pi * (i + 0.5) / seg
            h = math.cos(math.pi / seg)
            # plane through the chords at both heights
            n2 = np.array([yb - ya, (ra - rb) * h])       # outward (radial, vertical)
            n2 = n2 / np.linalg.norm(n2)
            a = EX * (math.cos(t) * n2[0]) + EZ * (math.sin(t) * n2[0]) + EY * n2[1]
            p = V(cx + ra * h * math.cos(t), ya, cz + ra * h * math.sin(t), 0)
            if j == 0:
                sm = dict(c=V(cx, 0, cz, 0), a=[EX, EZ], r=[r, r], sign=1.0)
            else:
                sm = dict(c=cen, a=[EX, EY, EZ], r=[r, rise, r], sign=1.0)
            tang = EX * -math.sin(t) + EZ * math.cos(t)
            up = np.cross(np.array([a[0], a[1], a[2]]), np.array([tang[0], tang[1], tang[2]]))
            up = np.array([up[0], up[1], up[2], 0.0])
            if up[1] < 0:
                up = -up
            s.add(a, float(a @ p), 'arc', (V(cx, 0, cz, 0), [tang, up, EW]), sm)
    if shrink:
        s = hip(s, {'arc': shrink}, EW, w0 if w0 is not None else (w[0] + w[1]) / 2)
    s.add(-EW, -w[0], 'w-')
    s.add(EW, w[1], 'w+')
    if cut:
        for a, pt, tag in cut:
            s.cut(a, pt, tag)
    return lv.free(s, mats, name, **k)


def round_door(lv, axis, at, thick, r, cy, floor, w, mats=None, seg=28, ov=0.75, **k):
    """Circular opening through a wall, cut by the floor. at: (cross centre, wall start)."""
    c, a0 = at
    s = elevation(disc(r, seg, c, cy), axis, (a0 - ov, a0 + thick + ov), w)
    s.cut(-EY, V(0, floor, 0, 0), 'floor')
    return lv.free(s, mats, **k)


# ------------------------------------------------------------------------------------------------ solids
def flight(lv, P, Q, half, hid, mats='ConcreteLight', soffit=0.24, rise=0.155, s=None, fill=None, name=None, **k):
    """Free standing stairs from P up to Q in any horizontal direction of R4.
    half: half width or (left, right); hid: half extent or range along the second transverse axis.
    fill: level down to which the body is solid, instead of an inclined soffit."""
    P, Q = np.asarray(P, float), np.asarray(Q, float)
    if Q[1] < P[1]:
        P, Q = Q, P
    p = Passage(P, Q, s)
    H = p.rise
    n = max(1, int(round(H / rise)))
    r, t = H / n, p.len / n
    x = half if isinstance(half, tuple) else (-half, half)
    h = hid if isinstance(hid, tuple) else (-hid, hid)
    flat = Passage(P, P + p.d * p.len, s)
    flat.t = p.t
    flat.E = p.E
    for i in range(n):
        lo = (fill - P[1]) if fill is not None else r * i - min(soffit * 0.6, 0.12)
        lv.solid(flat.slab((t * i, t * (i + 1) + (0.0 if i == n - 1 else 0.02)), x, (lo, r * (i + 1)), h), mats, None if name is None else '%s.%d' % (name, i), **k)
    if fill is None:
        # inclined slab that carries the steps
        pr = poly([(0.0, -soffit), (p.len, H - soffit), (p.len, H - 0.012), (p.len - t, H - r - 0.012), (0.0, -0.012)])
        sh = prism(P, [p.d, EY, p.s, p.t], pr, x, h, align=False)
        for q in sh.pl:
            q['tag'] = 'floor' if q['a'][1] < -0.5 else normal_tag(q['a'])
            q['frame'] = None
        lv.solid(sh, mats, None if name is None else name + '.slab', **k)
    return p


def parapet(lv, P, Q, hid, h=0.95, th=0.14, off=0.0, mats='ConcreteLight', s=None, drop=0.0, map=False, name=None, **k):
    """Solid balustrade along P-Q (may climb).  off: shift of its axis to the right of the direction."""
    P, Q = np.asarray(P, float), np.asarray(Q, float)
    p = Passage(P, Q, s)
    hd = hid if isinstance(hid, tuple) else (-hid, hid)
    pr = poly([(0.0, -drop), (p.len, p.rise - drop), (p.len, p.rise + h), (0.0, h)])
    sh = prism(P, [p.d, EY, p.s, p.t], pr, (off - th / 2, off + th / 2), hd, align=False)
    for q in sh.pl:
        q['tag'] = normal_tag(q['a']) if abs(q['a'][1]) < 0.7 else ('ceil' if q['a'][1] > 0 else 'floor')
        q['frame'] = None
    return lv.solid(sh, mats, name, map=map, **k)


def glass_run(lv, P, Q, hid, h=1.02, off=0.0, th=0.02, s=None, cap='MetalBrushed', **k):
    """Glass balustrade along any horizontal or climbing line of R4."""
    P, Q = np.asarray(P, float), np.asarray(Q, float)
    p = Passage(P, Q, s)
    hd = hid if isinstance(hid, tuple) else (-hid, hid)
    for (a, b, t, m, li) in ((0.0, h - 0.03, th, 'GlassWet', False), (h - 0.03, h, 0.045, cap, True)):
        pr = poly([(0.0, a), (p.len, p.rise + a), (p.len, p.rise + b), (0.0, b)])
        sh = prism(P, [p.d, EY, p.s, p.t], pr, (off - t / 2, off + t / 2), hd, align=False)
        for q in sh.pl:
            q['tag'] = normal_tag(q['a'])
            q['frame'] = None
        lv.solid(sh, m, light=li, **k)


def arc_slab(lv, c, r0, r1, a0, a1, y, hid, mats=None, seg=10, e0=EX, e1=EZ, e3=EW, smooth=True, name=None, **k):
    """Annular slab, wall or parapet between two radii; built of convex wedges with smooth curved faces."""
    c = np.asarray(c, float)
    e0, e1, e3 = (np.asarray(e, float) for e in (e0, e1, e3))
    for i in range(seg):
        t0, t1 = math.radians(a0 + (a1 - a0) * i / seg), math.radians(a0 + (a1 - a0) * (i + 1) / seg)
        q = [(r0 * math.cos(t0), r0 * math.sin(t0)), (r1 * math.cos(t0), r1 * math.sin(t0)), (r1 * math.cos(t1), r1 * math.sin(t1)), (r0 * math.cos(t1), r0 * math.sin(t1))]
        L0, L1 = abs(a1 - a0) / seg * i * math.pi / 180 * r0, abs(a1 - a0) / seg * i * math.pi / 180 * r1
        tags = [dict(tag='side'), dict(tag='arc', c=(0, 0), r=(r1, r1), v0=L1, vs=1.0), dict(tag='side'), dict(tag='arc', c=(0, 0), r=(r0, r0), v0=L0, vs=1.0)]
        if a1 < a0:
            q, tags = q[::-1], [tags[2], tags[1], tags[0], tags[3]]
        s = plan4(Profile(q, tags), c, e0, e1, e3, y, hid)
        for p in s.pl:
            if p['tag'] == 'arc':
                mid = e0 * math.cos((t0 + t1) / 2) + e1 * math.sin((t0 + t1) / 2)
                p['smooth']['sign'] = 1.0 if float(p['a'] @ mid) > 0 else -1.0
                if not smooth:
                    p['smooth'] = None
        lv.solid(s, mats, None if name is None else '%s.%d' % (name, i), **k)


def helix(lv, c, e0, e1, e3, ri, ro, y0, n, hid, a0=0.0, da=15.0, rise=0.155, thick=0.22, mats='ConcreteLight', fill=False, name=None, **k):
    """Stairs that wind around c in any horizontal plane of R4; with W in the plane only a few steps are present at a time."""
    c = np.asarray(c, float)
    e0, e1, e3 = (np.asarray(e, float) for e in (e0, e1, e3))
    for i in range(n):
        t0, t1 = math.radians(a0 + da * i), math.radians(a0 + da * (i + 1) + (1.5 if da > 0 else -1.5))
        half = (t1 - t0) / 2
        r2 = ro / math.cos(half)
        pr = poly([(ri * math.cos(t0), ri * math.sin(t0)), (ro * math.cos(t0), ro * math.sin(t0)), (r2 * math.cos(t0 + half), r2 * math.sin(t0 + half)), (ro * math.cos(t1), ro * math.sin(t1)), (ri * math.cos(t1), ri * math.sin(t1))])
        top = y0 + rise * (i + 1)
        s = plan4(pr, c, e0, e1, e3, (y0 - 0.02 if fill else top - thick, top), hid)
        lv.solid(s, mats, None if name is None else '%s.%d' % (name, i), **k)

    def at(i, r=None):
        t = math.radians(a0 + da * (i + 0.5))
        rr = r if r is not None else (ri + ro) / 2
        q = c + e0 * (rr * math.cos(t)) + e1 * (rr * math.sin(t))
        q[1] = y0 + rise * (i + 1)
        return q
    return at


def hoop(lv, c, e0, e1, e2, r, th, depth, hid, mats='ConcreteLight', seg=20, e3=None, name=None, collide=True, **k):
    """Large ring in the plane (e0, e1): th radial thickness, depth along e2, hid along the last axis."""
    c = np.asarray(c, float)
    e0, e1, e2 = (np.asarray(e, float) for e in (e0, e1, e2))
    if e3 is None:
        e3 = complete(e0, prefer=(e1, e2, EX, EY, EZ, EW))[3]
    for i in range(seg):
        t0, t1 = 2 * math.pi * i / seg, 2 * math.pi * (i + 1) / seg
        a, b = r - th / 2, r + th / 2
        pr = Profile([(a * math.cos(t0), a * math.sin(t0)), (b * math.cos(t0), b * math.sin(t0)), (b * math.cos(t1), b * math.sin(t1)), (a * math.cos(t1), a * math.sin(t1))],
                     [dict(tag='side'), dict(tag='arc', c=(0, 0), r=(b, b), v0=b * t0, vs=1.0), dict(tag='side'), dict(tag='arc', c=(0, 0), r=(a, a), v0=a * t0, vs=1.0)])
        s = prism(c, [e0, e1, e2, np.asarray(e3, float)], pr, (-depth / 2, depth / 2), hid if isinstance(hid, tuple) else (-hid, hid), align=False)
        mid = e0 * math.cos((t0 + t1) / 2) + e1 * math.sin((t0 + t1) / 2)
        for p in s.pl:
            if p['tag'] == 'arc':
                p['smooth']['sign'] = 1.0 if float(p['a'] @ mid) > 0 else -1.0
            else:
                p['tag'] = normal_tag(p['a'])
                p['frame'] = None
        lv.solid(s, mats, None if name is None else '%s.%d' % (name, i), collide=collide, **k)


def terrace(lv, axis, start, step, n, rise, y0, rest, base, mats='ConcreteLight', end=None, name=None, **k):
    """Broad steps that cover a whole floor; axis may be 'w'.  rest: ranges of the two other horizontal axes.
    The last step reaches `end`."""
    for i in range(n):
        a, b = start + step * i, start + step * (i + 1)
        if i == n - 1 and end is not None:
            b = end
        rng = [None] * 4
        for key, v in rest.items():
            rng[AX[key]] = v
        rng[AX[axis]] = (min(a, b), max(a, b))
        rng[1] = (base, y0 + rise * (i + 1))
        lv.solid(box(*rng), mats, None if name is None else '%s.%d' % (name, i), **k)


def ribs(lv, c, e0, e1, e3, r, angles, y, hid, half=0.06, depth=0.3, light='LightAmber', mats='ConcreteLight', outer=True, **k):
    """Narrow luminous slots in a curved wall of radius r at the given angles."""
    c = np.array(c, float)
    c[1] = 0.0
    e0, e1, e3 = (np.asarray(e, float) for e in (e0, e1, e3))
    for a in angles:
        t = math.radians(a)
        u = e0 * math.cos(t) + e1 * math.sin(t)
        v = -e0 * math.sin(t) + e1 * math.cos(t)
        rr = (r - 0.14, r + depth) if outer else (-r - 0.14, -r + depth)   # the wall is a polygon, reach behind its chords
        s = prism(c, [u if outer else -u, v, EY, e3], rect(rr[0], rr[1], -half, half), y, hid, align=False)
        for q in s.pl:
            q['frame'] = None
            al = float(q['a'] @ (u if outer else -u))
            q['tag'] = 'lum' if al > 0.99 else normal_tag(q['a'])
        lv.free(s, {'*': mats, 'wall': mats, 'floor': mats, 'ceil': mats, 'lum': light}, map=False, **k)


def wind(lv, cx, cz, ri, ro, y0, y1, a0, turn, w, mats='ConcreteLight', rail='outer', h=0.95, th=0.12, rise=0.155, name=None, soffit=0.3, step=3, **k):
    """Stairs around a round body in the plan (x, z) with a solid balustrade that climbs with them."""
    n = max(2, int(round((y1 - y0) / rise)))
    rr, da = (y1 - y0) / n, turn / n
    helix(lv, (cx, 0, cz, 0), EX, EZ, EW, ri, ro, y0, n, w, a0, da, rr, soffit, mats, name=name, **k)
    for i in range(0, n, step):
        j = min(n, i + step)
        yb, yt = y0 + rr * i, y0 + rr * j
        for side in (('outer',) if rail == 'outer' else ('inner',) if rail == 'inner' else ('outer', 'inner')):
            r0, r1 = (ro - th, ro) if side == 'outer' else (ri, ri + th)
            arc_slab(lv, (cx, 0, cz, 0), r0, r1, a0 + da * i, a0 + da * j, (yb - soffit + rr, yt + h), w, mats, seg=1, name=None if name is None else name + '.rail', **k)


def rib_arch(lv, o, e0, e2, a, h, rise, th, depth, hid, base=0.0, seg=6, crown=1.15, mats='ConcreteLight', e3=None, name=None, kind='pointed', **k):
    """Free standing arch across any horizontal direction e0 of R4; e2: direction of its thickness.
    a: inner half width, h: springing, rise: inner rise, th: thickness of the rib, base: foot of the piers (relative to o)."""
    o = np.asarray(o, float)
    e0, e2 = np.asarray(e0, float), np.asarray(e2, float)
    if e3 is None:
        e3 = complete(e0, prefer=(EY, e2, EW, EX, EZ))[3]
    E = [e0, EY, e2, np.asarray(e3, float)]
    hd = hid if isinstance(hid, tuple) else (-hid, hid)
    make = (lambda aa, rr: pointed(aa, h, rr, seg)) if kind == 'pointed' else (lambda aa, rr: arch(aa, h, rr, 2 * seg))
    ins, out = make(a, rise), make(a + th, rise + th * crown)
    for sg in (-1, 1):
        r = (a, a + th) if sg > 0 else (-a - th, -a)
        sh = prism(o, E, rect(r[0], r[1], base, h), (-depth / 2, depth / 2), hd, align=False)
        for q in sh.pl:
            q['tag'] = normal_tag(q['a'])
            q['frame'] = None
        lv.solid(sh, mats, None if name is None else name + '.pier', **k)
    pi, po = ins.pts[2:], out.pts[2:]
    n = len(pi) - 1
    for i in range(n):
        mi, mo = dict(ins.meta[2 + i]), dict(out.meta[2 + i])
        pr = Profile([pi[i], po[i], po[i + 1], pi[i + 1]], [dict(tag='side'), mo, dict(tag='side'), mi])
        sh = prism(o, E, pr, (-depth / 2, depth / 2), hd, align=False)
        mid = ((np.array(pi[i]) + np.array(pi[i + 1])) - (np.array(mi['c']) * 2))
        for q in sh.pl:
            if q['tag'] == 'arc':
                d = float(q['a'] @ e0) * mid[0] + float(q['a'] @ EY) * mid[1]
                if q.get('smooth'):
                    q['smooth']['sign'] = 1.0 if d > 0 else -1.0
                q['tag'] = 'vault'
            else:
                q['tag'] = normal_tag(q['a'])
                q['frame'] = None
        lv.solid(sh, mats, None if name is None else '%s.%d' % (name, i), **k)


# ------------------------------------------------------------------------------------------------ reflections
def flip(shape, ym):
    """Mirror image of a body in the horizontal plane y = ym."""
    M = np.array([1.0, -1.0, 1.0, 1.0])
    r = []
    for p in shape.pl:
        q = dict(p)
        q['a'], q['b'] = p['a'] * M, p['b'] - 2 * ym * p['a'][1]
        q['tag'] = {'floor': 'ceil', 'ceil': 'floor'}.get(p['tag'], p['tag'])
        if p['frame'] is not None:
            o, t = p['frame']
            q['frame'] = (np.asarray(o, float) * M + EY * 2 * ym, [np.asarray(e, float) * M for e in t])
        if p['smooth'] is not None:
            s = dict(p['smooth'])
            s['c'] = np.asarray(s['c'], float) * M + EY * 2 * ym
            s['a'] = [np.asarray(e, float) * M for e in s['a']]
            q['smooth'] = s
        r.append(q)
    return Shape(r)


class Twin:
    """Everything placed through this proxy appears a second time, upside down above the plane y = ym."""

    def __init__(self, lv, ym):
        self.lv, self.ym = lv, ym

    def __getattr__(self, n):
        return getattr(self.lv, n)

    def _m(self, mats):
        if not isinstance(mats, dict):
            return mats
        m = dict(mats)
        a, b = mats.get('floor'), mats.get('ceil')
        for key, v in (('floor', b), ('ceil', a)):
            if v is None:
                m.pop(key, None)
            else:
                m[key] = v
        return m

    def solid(self, shape, mats=None, name=None, **k):
        d = self.lv.solid(shape, mats, name, **k)
        k['map'] = False
        self.lv.solid(flip(shape, self.ym), self._m(mats), None if name is None else name + '.twin', **k)
        return d

    def free(self, shape, mats=None, name=None, map=True, **k):
        d = self.lv.free(shape, mats, name, map=map, **k)
        self.lv.free(flip(shape, self.ym), self._m(mats), None if name is None else name + '.twin', map=False, **k)
        return d


def twist(lv, c, r0, r1, y0, y1, n, th, w, turn, step=1.0, w0=0.0, a0=0.0, mats='MetalBrushed', name=None, **k):
    """Ring of slender columns whose heads turn around the axis while W changes: turn degrees per metre of W.
    Every column is a chain of convex bodies along W, so a section always shows n straight columns."""
    c = np.asarray(c, float)
    m = max(1, int(round((w[1] - w[0]) / step)))
    for i in range(n):
        t = math.radians(a0 + 360.0 * i / n)
        for j in range(m):
            pts = []
            for q in (j, j + 1):
                ww = w[0] + (w[1] - w[0]) * q / m
                t1 = t + math.radians(turn * (ww - w0))
                for (tt, r, y) in ((t, r0, y0), (t1, r1, y1)):
                    u, v = EX * math.cos(tt) + EZ * math.sin(tt), -EX * math.sin(tt) + EZ * math.cos(tt)
                    b = V(c[0], y, c[2], ww) + u * r
                    for su in (-th / 2, th / 2):
                        for sv in (-th / 2, th / 2):
                            pts.append(b + u * su + v * sv)
            lv.solid(hull(pts), mats, None if name is None else '%s.%d.%d' % (name, i, j), **k)


class Hand:
    """Frame that turns in the plan (x, z) while W changes, like the hand of a clock.  Bodies are chains of convex hulls along W."""

    def __init__(self, lv, c, w, phi, rate, w0, step=1.1):
        self.lv, self.c, self.w = lv, np.asarray(c, float), w
        self.n = max(1, int(round((w[1] - w[0]) / step)))
        self.phi = lambda ww: math.radians(phi + rate * (ww - w0))

    def put(self, corners, mats=None, name=None, map=False, **k):
        """corners: list of (radius, across, y) or (angle offset in degrees, radius, y, 'polar')."""
        for j in range(self.n):
            pts = []
            for q in (j, j + 1):
                ww = self.w[0] + (self.w[1] - self.w[0]) * q / self.n
                f = self.phi(ww)
                for co in corners:
                    if len(co) == 4:
                        t = f + math.radians(co[0])
                        pts.append(V(self.c[0] + co[1] * math.cos(t), co[2], self.c[2] + co[1] * math.sin(t), ww))
                    else:
                        r, a, y = co
                        pts.append(V(self.c[0] + r * math.cos(f) - a * math.sin(f), y, self.c[2] + r * math.sin(f) + a * math.cos(f), ww))
            self.lv.solid(hull(pts), mats, None if name is None else '%s.%d' % (name, j), map=map, **k)

    def stairs(self, r0, r1, y0, y1, half, mats, thick=0.32, rail=0.95, th=0.12, name=None):
        n = max(1, int(round((y1 - y0) / 0.155)))
        for i in range(n):
            a, b, top = r0 + (r1 - r0) * i / n, r0 + (r1 - r0) * (i + 1) / n + (0.02 if i < n - 1 else 0.06), y0 + (y1 - y0) * (i + 1) / n
            self.put([(r, t, y) for r in (a, b) for t in (-half, half) for y in (max(y0 - 0.02, top - thick), top)], mats, None if name is None else '%s.%d' % (name, i), map=(i % 5 == 0))
        for sg in (-1, 1):
            self.put([(r, sg * t, y) for (r, ya, yb) in ((r0, y0 - 0.02, y0 + rail), (r1 + 0.06, y1 - thick, y1 + rail)) for t in (half - th, half) for y in (ya, yb)], mats, None if name is None else name + '.rail')

    def ring(self, r, th, y, gap, seg, mats, name=None):
        """Balustrade of a round opening whose gap follows the hand; gap: half angle in degrees."""
        d = (360.0 - 2 * gap) / seg
        for i in range(seg):
            a0, a1 = gap + d * i, gap + d * (i + 1)
            self.put([(a, rr / (math.cos(math.radians(d / 2)) if rr > r else 1.0), yy, 'polar') for a in (a0, a1) for rr in (r, r + th) for yy in y], mats, None if name is None else '%s.%d' % (name, i))


def iris(lv, c, nodes, y, seg, outer, mats, rail=0.95, th=0.14, cuts=(), name=None, railmat=None, a0=0.0, **k):
    """Floor with a round opening whose radius follows W: the section of a four dimensional ball by a storey.
    nodes: list of (w, radius); y: range of the slab; cuts: extra half spaces (normal, point)."""
    c = np.asarray(c, float)
    d = 2 * math.pi / seg
    for (wa, ra), (wb, rb) in zip(nodes[:-1], nodes[1:]):
        ra, rb = max(ra, 0.02), max(rb, 0.02)
        s = (rb - ra) / (wb - wa)
        for i in range(seg):
            t0, t1 = math.radians(a0) + d * i, math.radians(a0) + d * (i + 1)
            m = (t0 + t1) / 2
            n = V(math.cos(m), 0, math.sin(m), 0)
            e0, e1 = V(math.sin(t0), 0, -math.cos(t0), 0), V(-math.sin(t1), 0, math.cos(t1), 0)
            h = math.cos(d / 2)

            def piece(y0, y1, add, up):
                q = Shape()
                # inner chord: n.x >= h * r(w)
                q.add(-n + EW * (h * s), -float(n @ c) - h * ra + h * s * wa, 'inner')
                if up is None:
                    q.add(n, float(n @ c) + outer, 'wall')
                else:
                    q.add(n - EW * (h * s), float(n @ c) + h * ra + up - h * s * wa, 'wall')
                q.add(e0, float(e0 @ c), 'side')
                q.add(e1, float(e1 @ c), 'side')
                q.add(-EY, -y0, 'floor')
                q.add(EY, y1, 'ceil')
                q.add(-EW, -wa, 'w-')
                q.add(EW, wb, 'w+')
                for (a, pt) in cuts:
                    q.cut(a, pt, 'wall')
                return q
            lv.solid(piece(y[0], y[1], 0, None), mats, None if name is None else '%s.%d' % (name, i), map=True, **k)
            if rail and max(ra, rb) > 0.5:
                lv.solid(piece(y[1] - 0.02, y[1] + rail, 0, th), railmat or mats, None if name is None else '%s.rail%d' % (name, i), **k)


# ------------------------------------------------------------------------------------------------ no floor: every direction may be "up"
def _wallish(sh):
    for q in sh.pl:
        if q['tag'] not in ('arc', 'lum'):
            q['tag'] = 'wall'
        q['frame'] = None if q['tag'] != 'arc' else q['frame']
    return sh


def steps4(lv, o, run, up, side, n, tread, rise, half, hid, mats='ConcreteLight', soffit=0.32, landing=0.0, base=False, name=None, **k):
    """Stairs whose gravity points along -up, any axis of R4.  base: solid down to the wall they stand on."""
    run, up, side = (np.asarray(e, float) for e in (run, up, side))
    e = complete(run, prefer=(up, side, EX, EY, EZ, EW))
    E = [run, up, side, e[3]]
    for i in range(n):
        lo = 0.0 if base else max(0.0, rise * (i + 1) - rise - soffit)
        b = tread * (i + 1) + (landing if i == n - 1 else 0.02)
        lv.solid(_wallish(prism(o, E, rect(tread * i, b, lo, rise * (i + 1)), (-half, half), hid if isinstance(hid, tuple) else (-hid, hid), align=False)), mats,
                 None if name is None else '%s.%d' % (name, i), map=(i % 4 == 0), **k)


def door4(lv, o, up, out, side, a, s, depth, hid, mats, back=None, name=None, **k):
    """Arched niche in a wall; out points into the wall, up is the direction of its crown."""
    up, out, side = (np.asarray(e, float) for e in (up, out, side))
    e = complete(up, prefer=(out, side, EX, EY, EZ, EW))
    sh = prism(o, [side, up, out, e[3]], arch(a, s, a, 14), (-0.8 if depth > 0.9 else -0.02, depth), hid if isinstance(hid, tuple) else (-hid, hid), align=False)
    for q in sh.pl:
        if float(q['a'] @ out) > 0.99:
            q['tag'] = 'back'
        elif q['tag'] != 'arc':
            q['tag'] = 'wall'
    m = dict(mats)
    if back:
        m['back'] = back
    return lv.free(sh, m, name, map=False, **k)


def tesseract(lv, c, half, th, mats, name='tesseract', **k):
    """The 24 square faces of a hypercube as thin plates: every section shows the edges of its sectional polyhedron."""
    c = np.asarray(c, float)
    for i in range(4):
        for j in range(i + 1, 4):
            oth = [q for q in range(4) if q not in (i, j)]
            for s0 in (-1, 1):
                for s1 in (-1, 1):
                    r = [None] * 4
                    for q in (i, j):
                        r[q] = (c[q] - half - th / 2, c[q] + half + th / 2)
                    for q, sg in zip(oth, (s0, s1)):
                        r[q] = (c[q] + sg * half - th / 2, c[q] + sg * half + th / 2)
                    lv.solid(_wallish(box(*r)), mats, name, map=True, **k)


def lattice(lv, xs, ys, zs, x, y, z, w, th, mats, name='lattice', **k):
    """Cubic lattice of lines multiplied by W: its lines survive every rotation, only its cells stretch."""
    h = th / 2
    for b in ys:
        for c in zs:
            lv.solid(_wallish(box(x, (b - h, b + h), (c - h, c + h), w)), mats, name + '.x', map=True, **k)
    for a in xs:
        for c in zs:
            lv.solid(_wallish(box((a - h, a + h), y, (c - h, c + h), w)), mats, name + '.y', map=True, **k)
        for b in ys:
            lv.solid(_wallish(box((a - h, a + h), (b - h, b + h), z, w)), mats, name + '.z', map=True, **k)
