"""Authoring language for The Object production levels.

Everything is real four dimensional geometry: convex free cells carved out of solid matter and
convex solids placed back inside.  Coordinates are (x, y, z, w) in metres, +Y up.  The module only
writes the manifest JSON, the C++ compiler (TOWorld4) derives collision, boundary and map from it.
"""
import json
import math
import os

import numpy as np
from scipy.spatial import ConvexHull

EX, EY, EZ, EW = np.eye(4)
AX = {'x': 0, 'y': 1, 'z': 2, 'w': 3}
PAIR = {'r': 0, 'u': 1, 'f': 2, 'n': 3}


def V(*a):
    return np.array(a, float)


def unit(a):
    a = np.asarray(a, float)
    return a / np.linalg.norm(a)


def givens(i, j, deg):
    t = math.radians(deg)
    g = np.eye(4)
    g[i, i] = g[j, j] = math.cos(t)
    g[i, j] = -math.sin(t)
    g[j, i] = math.sin(t)
    return g


def pose(seq):
    """Local rotations, positive angle moves the first column towards the second one."""
    b = np.eye(4)
    for pair, deg in seq:
        b = b @ givens(PAIR[pair[0]], PAIR[pair[1]], deg)
    return b


def complete(d, prefer=(EY, EX, EZ, EW)):
    """Orthonormal frame whose first vector is d."""
    e = [unit(d)]
    for p in prefer:
        q = p.copy()
        for _ in range(2):
            for k in e:
                q = q - k * (q @ k)
        if np.linalg.norm(q) > 1e-3 and len(e) < 4:
            e.append(q / np.linalg.norm(q))
    assert len(e) == 4
    return e


# ---------------------------------------------------------------------------------------------
# Profiles: convex polygons with smooth arcs

class Profile:
    """Counter-clockwise convex polygon.  meta[i] describes the edge pts[i] -> pts[i+1]."""

    def __init__(self, pts, meta=None):
        self.pts = [tuple(map(float, p)) for p in pts]
        self.meta = meta or [dict(tag='side') for _ in pts]


def rect(x0, x1, y0, y1):
    return Profile([(x0, y0), (x1, y0), (x1, y1), (x0, y1)],
                   [dict(tag='floor'), dict(tag='right'), dict(tag='ceil'), dict(tag='left')])


def arch(a, h, rise=None, seg=14, cx=0.0, y0=0.0):
    """Door with an elliptic (semicircular by default) head.  a half width, h springing height."""
    rise = a if rise is None else rise
    pts = [(cx - a, y0), (cx + a, y0), (cx + a, y0 + h)]
    meta = [dict(tag='floor'), dict(tag='right')]
    arc = 0.0
    n = seg
    prev = (cx + a, y0 + h)
    half = []
    for i in range(1, n + 1):
        t = math.pi * i / n
        p = (cx + a * math.cos(t), y0 + h + rise * math.sin(t))
        L = math.hypot(p[0] - prev[0], p[1] - prev[1])
        half.append((prev, p, arc, L))
        arc += L
        prev = p
    for i, (p, q, s, L) in enumerate(half):
        up = i < n / 2
        # perimeter coordinate rises from both springing lines towards the crown
        v0 = h + y0 + (s if up else arc - s)
        meta.append(dict(tag='arc', c=(cx, y0 + h), r=(a, rise), v0=v0, vs=1.0 if up else -1.0))
        if i < n - 1:
            pts.append(q)
    pts.append((cx - a, y0 + h))
    meta.append(dict(tag='left'))
    return Profile(pts, meta)


def disc(r, seg=24, cx=0.0, cy=0.0, ry=None, phase=0.0):
    ry = r if ry is None else ry
    pts, meta = [], []
    L = 0.0
    ring = [(cx + r * math.cos(phase + 2 * math.pi * i / seg), cy + ry * math.sin(phase + 2 * math.pi * i / seg)) for i in range(seg)]
    for i in range(seg):
        p, q = ring[i], ring[(i + 1) % seg]
        pts.append(p)
        meta.append(dict(tag='arc', c=(cx, cy), r=(r, ry), v0=L, vs=1.0))
        L += math.hypot(q[0] - p[0], q[1] - p[1])
    return Profile(pts, meta)


def poly(pts, tags=None):
    a = 0.0
    for i in range(len(pts)):
        p, q = pts[i], pts[(i + 1) % len(pts)]
        a += p[0] * q[1] - p[1] * q[0]
    if a < 0:
        pts = pts[::-1]
        tags = tags[::-1] if tags else None
    return Profile(pts, [dict(tag=(tags[i] if tags else 'side')) for i in range(len(pts))])


def bowed(x0, x1, y0, y1, side, sag, seg=18):
    """Rectangle whose one side ('right','left','top','bottom') swells outwards by a smooth arc."""
    if side in ('right', 'left'):
        half = (y1 - y0) / 2
        R = (half * half + sag * sag) / (2 * sag)
        cy = (y0 + y1) / 2
        ang = math.asin(half / R)
        cx = (x1 + sag - R) if side == 'right' else (x0 - sag + R)
        arcpts = []
        for i in range(seg + 1):
            t = -ang + 2 * ang * i / seg
            if side == 'right':
                arcpts.append((cx + R * math.cos(t), cy + R * math.sin(t)))
            else:
                arcpts.append((cx - R * math.cos(t), cy - R * math.sin(t)))
        if side == 'right':
            pts = [(x0, y0)] + arcpts + [(x0, y1)]
            first = 1
        else:
            pts = [(x1, y1)] + arcpts + [(x1, y0)]
            first = 1
    else:
        half = (x1 - x0) / 2
        R = (half * half + sag * sag) / (2 * sag)
        cx = (x0 + x1) / 2
        ang = math.asin(half / R)
        cy = (y1 + sag - R) if side == 'top' else (y0 - sag + R)
        arcpts = []
        for i in range(seg + 1):
            t = -ang + 2 * ang * i / seg
            if side == 'top':
                arcpts.append((cx - R * math.sin(t), cy + R * math.cos(t)))
            else:
                arcpts.append((cx + R * math.sin(t), cy - R * math.cos(t)))
        if side == 'top':
            pts = [(x1, y0)] + arcpts + [(x0, y0)]
        else:
            pts = [(x0, y1)] + arcpts + [(x1, y1)]
        first = 1
    meta = []
    L = 0.0
    n = len(pts)
    for i in range(n):
        if first <= i < first + seg:
            p, q = pts[i], pts[i + 1]
            meta.append(dict(tag='arc', c=(cx, cy), r=(R, R), v0=L, vs=1.0))
            L += math.hypot(q[0] - p[0], q[1] - p[1])
        else:
            meta.append(dict(tag='side'))
    return Profile(pts, meta)


# ---------------------------------------------------------------------------------------------
# Shapes: lists of tagged half spaces

class Shape:
    def __init__(self, planes=None):
        self.pl = planes or []

    def add(self, a, b, tag, frame=None, smooth=None):
        a = np.asarray(a, float)
        l = np.linalg.norm(a)
        self.pl.append(dict(a=a / l, b=float(b) / l, tag=tag, frame=frame, smooth=smooth))
        return self

    def cut(self, a, point, tag='cut'):
        a = unit(a)
        return self.add(a, float(a @ np.asarray(point, float)), tag)

    def shifted(self, d):
        d = np.asarray(d, float)
        r = []
        for p in self.pl:
            q = dict(p)
            q['b'] = p['b'] + float(p['a'] @ d)
            if p['frame'] is not None:
                q['frame'] = (p['frame'][0] + d, p['frame'][1])
            if p['smooth'] is not None:
                s = dict(p['smooth'])
                s['c'] = s['c'] + d
                q['smooth'] = s
            r.append(q)
        return Shape(r)


def box(x, y, z, w):
    s = Shape()
    for k, (lo, hi) in enumerate((x, y, z, w)):
        assert hi > lo, ('empty range', k, lo, hi)
        s.add(-np.eye(4)[k], -lo, 'xyzw'[k] + '-')
        s.add(np.eye(4)[k], hi, 'xyzw'[k] + '+')
    for p in s.pl:
        if p['tag'] == 'y-':
            p['tag'] = 'floor'
        elif p['tag'] == 'y+':
            p['tag'] = 'ceil'
    return s


def prism(o, E, prof, r2, r3, align=True):
    """Profile in the plane (E0, E1) swept along E2 in r2 and E3 in r3, origin o."""
    o = np.asarray(o, float)
    E = [np.asarray(e, float) for e in E]
    s = Shape()
    n = len(prof.pts)
    axis_aligned = all(abs(abs(e).max() - 1) < 1e-9 for e in E)
    for i in range(n):
        p, q = prof.pts[i], prof.pts[(i + 1) % n]
        d = V(q[0] - p[0], q[1] - p[1])
        L = np.linalg.norm(d)
        if L < 1e-7:
            continue
        d = d / L
        nrm = E[0] * d[1] - E[1] * d[0]
        P = o + E[0] * p[0] + E[1] * p[1]
        m = prof.meta[i]
        frame, smooth = None, None
        if m['tag'] == 'arc':
            t1 = (E[0] * d[0] + E[1] * d[1]) * m['vs']
            org = P - t1 * m['v0']
            org = org - E[2] * (org @ E[2]) - E[3] * (org @ E[3])
            frame = (org, [E[2], t1, E[3]])
            smooth = dict(c=o + E[0] * m['c'][0] + E[1] * m['c'][1], a=[E[0], E[1]], r=list(m['r']), sign=1.0)
        elif align and not axis_aligned:
            # material follows the passage, not the world grid
            t1 = E[0] * d[0] + E[1] * d[1]
            if abs(t1[1]) < 0.5:
                frame = (np.zeros(4), [E[2], t1, E[3]])
            else:
                frame = (np.zeros(4), [E[2], t1 * np.sign(t1[1]), E[3]])
        s.add(nrm, float(nrm @ P), m['tag'], frame, smooth)
    for k, r in ((2, r2), (3, r3)):
        assert r[1] > r[0], ('empty prism range', r)
        fr = None
        if align and not axis_aligned:
            oth = [E[0], E[1], E[5 - k]]
            fr = (np.zeros(4), oth)
        s.add(-E[k], -(r[0] + o @ E[k]), 'end-' if k == 2 else 'hid-', fr)
        s.add(E[k], r[1] + o @ E[k], 'end+' if k == 2 else 'hid+', fr)
    return s


def hull(points, tagger=None):
    """Convex hull of 4D points; coplanar simplices are merged."""
    P = np.asarray(points, float)
    h = ConvexHull(P, qhull_options='Qt')
    eq = []
    for e in h.equations:
        for k in eq:
            if np.allclose(k, e, atol=1e-7):
                break
        else:
            eq.append(e)
    s = Shape()
    for e in eq:
        a, b = e[:4], -e[4]
        s.add(a, b, tagger(a) if tagger else normal_tag(a))
    return s


def normal_tag(a):
    if a[1] < -0.7:
        return 'floor'
    if a[1] > 0.7:
        return 'ceil'
    k = int(np.argmax(np.abs(a)))
    return 'xyzw'[k] + ('+' if a[k] > 0 else '-')


# ---------------------------------------------------------------------------------------------

class Level:
    def __init__(self, lid, name, cell, free4=False, lib=None):
        self.id, self.name, self.cell, self.free4 = lid, name, cell, free4
        self.lib = lib or load_library()
        self.mats, self.matidx = [], {}
        self.smooth, self.uv = [], []
        self.groups, self.gidx = [], {}
        self.moods, self.midx = [], {}
        self.cells, self.solids = [], []
        self.lights, self.spheres, self.gates = [], [], []
        self.frames, self.keys, self.compasses = [], [], []
        self.landmarks, self.checkpoints, self.sounds = [], [], []
        self.views, self.route, self.hints = [], [], []
        self.abilities = []
        self.start, self.startYaw = np.zeros(4), 0.0
        self.exit = None
        self.cur = None
        self.default = {'*': 'ConcreteLight'}
        self.texel = 0.5
        self.texelW = 1.2
        self.n = 0

    # -- tables ---------------------------------------------------------------------------
    def mat(self, mid):
        if mid not in self.matidx:
            d = dict(self.lib[mid])
            d['id'] = mid
            self.matidx[mid] = len(self.mats)
            self.mats.append(d)
        return self.matidx[mid]

    def mood(self, mid, **k):
        self.midx[mid] = len(self.moods)
        k['id'] = mid
        self.moods.append(k)

    def group(self, gid, kind='room', anchor=(0, 0, 0, 0), mood=None, reverb=0, a='', b='', floor=0, landmark=False):
        self.gidx[gid] = len(self.groups)
        self.groups.append(dict(id=gid, kind=kind, anchor=list(map(float, anchor)), mood=self.midx.get(mood, 0), reverb=reverb,
                                a=a, b=b, floor=floor, landmark=landmark))
        self.cur = gid
        return gid

    def edge(self, a, b, mood=None, reverb=0, name=None):
        return self.group(name or a + b, 'edge', (0, 0, 0, 0), mood, reverb, a, b)

    def link(self, a, b):
        """Declares two nodes as neighbours when no separate passage volume lies between them."""
        cur = self.cur
        self.group(a + b, 'edge', (0, 0, 0, 0), None, 0, a, b)
        self.cur = cur

    def use(self, gid):
        self.cur = gid

    # -- bodies ---------------------------------------------------------------------------
    def _body(self, shape, mats, name, free, **k):
        table = dict(self.default)
        if isinstance(mats, str):
            table = {'*': mats}
        elif mats:
            table.update(mats)
        pl = []
        for p in shape.pl:
            tag = p['tag']
            m = table.get(tag)
            if m is None and tag in ('left', 'right', 'side', 'x-', 'x+', 'z-', 'z+', 'w-', 'w+', 'end-', 'end+', 'hid-', 'hid+', 'cut'):
                m = table.get('wall')
            if m is None and tag == 'arc':
                m = table.get('vault', table.get('wall'))
            if m is None:
                m = table['*']
            fr = -1
            if p['frame'] is not None:
                fr = len(self.uv)
                self.uv.append(dict(o=list(p['frame'][0]), t=[list(t) for t in p['frame'][1]]))
            sm = -1
            if p['smooth'] is not None:
                sm = len(self.smooth)
                q = p['smooth']
                self.smooth.append(dict(c=list(q['c']), a=[list(a) for a in q['a']], r=list(q['r']), sign=(-1.0 if free else 1.0) * q['sign']))
            pl.append([*map(float, p['a']), float(p['b']), self.mat(m), fr, sm])
        self.n += 1
        d = dict(n=name or ('free%d' if free else 'solid%d') % self.n, g=self.gidx[k.get('group') or self.cur], p=pl,
                 tx=k.get('texel') or self.texel, tw=k.get('texelW') or self.texelW, pr=k.get('prio', 0))
        if k.get('station'):
            d['st'] = k['station']
        return d

    def free(self, shape, mats=None, name=None, map=True, **k):
        d = self._body(shape, mats, name, True, **k)
        d['map'] = bool(map)
        self.cells.append(d)
        return d

    def solid(self, shape, mats=None, name=None, collide=True, light=True, map=False, gate=-1, **k):
        d = self._body(shape, mats, name, False, **k)
        d.update(c=bool(collide), l=bool(light), map=bool(map), gate=gate)
        self.solids.append(d)
        return d

    # -- entities -------------------------------------------------------------------------
    def light(self, c, color, cd, radius, dir=(0, 0, 0, 0), inner=20, outer=40, shadow=True, rank=0, source=0.06, id=None):
        self.lights.append(dict(id=id or 'L%d' % len(self.lights), g=self.gidx[self.cur], c=list(map(float, c)), dir=list(map(float, dir if np.linalg.norm(dir) == 0 else unit(dir))),
                                color=list(color), cd=float(cd), radius=float(radius), inner=inner, outer=outer, shadow=shadow, rank=rank, source=source))

    def sphere(self, c, r, mat, collide=True, id=None):
        self.spheres.append(dict(id=id or 'S%d' % len(self.spheres), g=self.gidx[self.cur], c=list(map(float, c)), r=float(r), mat=self.mat(mat), collide=collide))

    def gate(self, gid, a, b, bodies, open=(0, 4, 0, 0), seconds=1.8):
        """bodies: list of (shape, mats).  All parts move together."""
        i = len(self.gates)
        self.gates.append(dict(id=gid, a=a, b=b, open=list(map(float, open)), seconds=seconds))
        for k, (s, m) in enumerate(bodies):
            self.solid(s, m, '%s.gate%d' % (gid, k), gate=i, texel=0.11)
        return gid

    def landmark(self, lid, p, symbol=2):
        self.landmarks.append(dict(id=lid, g=self.gidx[self.cur], p=list(map(float, p)), symbol=symbol))

    def checkpoint(self, p, r=1.6, g=None):
        self.checkpoints.append(dict(g=self.gidx[g or self.cur], p=list(map(float, p)), r=float(r)))

    def sound(self, sid, c, radius=14, gain=1.0, gap=None):
        d = dict(id=sid, c=list(map(float, c)), radius=float(radius), gain=float(gain))
        if gap:
            d.update(minGap=gap[0], maxGap=gap[1])
        self.sounds.append(d)

    def view(self, vid, p, yaw=0, pitch=0, turns=(), eye=False):
        self.views.append(dict(id=vid, p=list(map(float, p)), yaw=yaw, pitch=pitch, turns=[list(t) for t in turns], eye=eye))

    def hint(self, pair, g=None):
        self.hints.append(dict(pair=pair, g=self.gidx[g or self.cur]))

    # -- route (autopilot waypoints, replayed with real input) ------------------------------
    def go(self, *pts, tol=0.12):
        for p in pts:
            self.route.append(dict(op='go', p=list(map(float, p)), num=[tol]))

    def act(self, op, arg='', num=(), p=(0, 0, 0, 0)):
        self.route.append(dict(op=op, arg=arg, num=list(map(float, num)), p=list(map(float, p))))

    def set_exit(self, a, point, group, center=None, light=False):
        a = unit(a)
        self.exit = dict(a=list(a), b=float(a @ np.asarray(point, float)), g=self.gidx[group], center=list(map(float, center if center is not None else point)), light=light)

    # -- output -----------------------------------------------------------------------------
    def data(self):
        def mat_out(m):
            return dict(id=m['id'], albedo=m.get('albedo', [.5, .5, .5]), emissive=m.get('emissive', [0, 0, 0]), period=m.get('period', 4.0),
                        rough=m.get('rough', .7), metal=m.get('metal', 0.0), surface=m.get('surface', 0), translucent=bool(m.get('translucent')), water=bool(m.get('water')))
        assert self.exit is not None, 'level exit is required'
        return dict(format='theobject.production.v1', id=self.id, name=self.name, free4=self.free4, cell=self.cell,
                    start=list(map(float, self.start)), startYaw=self.startYaw, abilities=self.abilities, exit=self.exit,
                    materials=[mat_out(m) for m in self.mats], smooth=self.smooth, uv=self.uv, groups=self.groups, moods=self.moods,
                    free=self.cells, solids=self.solids, lights=self.lights, spheres=self.spheres, gates=self.gates, frames=self.frames,
                    keys=self.keys, compasses=self.compasses, landmarks=self.landmarks, checkpoints=self.checkpoints, sounds=self.sounds,
                    views=self.views, route=self.route, hints=self.hints)

    def write(self, path):
        def rnd(o):
            if isinstance(o, float):
                return round(o, 12)
            if isinstance(o, (np.floating,)):
                return round(float(o), 12)
            if isinstance(o, (np.integer,)):
                return int(o)
            if isinstance(o, dict):
                return {k: rnd(v) for k, v in o.items()}
            if isinstance(o, (list, tuple, np.ndarray)):
                return [rnd(v) for v in o]
            return o
        with open(path, 'w', encoding='utf8') as f:
            json.dump(rnd(self.data()), f, separators=(',', ':'), ensure_ascii=True)


def load_library():
    p = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', 'SourceAssets', 'materials.json')
    with open(p, encoding='utf8') as f:
        return json.load(f)['materials']
