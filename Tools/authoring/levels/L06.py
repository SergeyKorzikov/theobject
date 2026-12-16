"""L06 Diagonal - an inclined perspective.  Cell 24 m.  The only way leads along x and w at the same time:
a balcony over a chasm that becomes a bridge, and a single arch that becomes a nave, when the observer turns by 45 degrees."""
from kit2 import *
from spec import *


def build():
    lv = Level('L06', 'Diagonal', 24)
    lv.abilities = ['walk', 'yaw', 'visual_pitch', 'move_n', 'rotate_fn', 'rotate_rn']
    lv.mood('low', key=.12, fogColor=[.05, .055, .06], fogDensity=.0035)
    lv.mood('hall', key=.15, fogColor=[.085, .095, .105], fogDensity=.0032)
    lv.mood('seam', key=.14, fogColor=[.07, .085, .10], fogDensity=.0032)
    lv.mood('blind', key=.10, fogColor=[.03, .03, .032], fogDensity=.004)
    W = {'floor': 'ConcreteFloor', 'ceil': 'WhitePlaster', 'wall': 'WhitePlaster', 'vault': 'WhitePlaster', '*': 'WhitePlaster'}
    C = {'floor': 'ConcreteFloor', 'ceil': 'ConcreteLight', 'wall': 'ConcreteWall', 'vault': 'ConcreteLight', '*': 'ConcreteWall', 'cut': 'ConcreteLight'}
    S = {'floor': 'ConcreteFloor', 'ceil': 'ConcreteLight', 'wall': 'ConcreteLight', 'vault': 'ConcreteLight', '*': 'ConcreteLight'}
    D = {'floor': 'ConcreteFloorDark', 'ceil': 'ConcreteDark', 'wall': 'ConcreteDark', 'vault': 'ConcreteDark', '*': 'ConcreteDark'}
    T = {'ceil': 'ConcreteFloor', '*': 'ConcreteLight'}
    dg = unit(V(1, 0, 0, 1))

    # ------------------------------------------------------------------ A: 2.4 x 9 x 3, a leaning wall
    lv.group('A', 'start', (0, 0, 0, 0), 'low', 0, landmark=True)
    lv.start = V(0, 0, -3.8, 0)
    entry(lv, -4.9, -3.0, mats=W, h=2.6, a=0.95, ht=1.6)
    wA = (-2.4, 2.4)
    lv.free(elevation(poly([(-1.2, 0), (1.2, 0), (2.2, 3.4), (-1.2, 3.4)]), 'z', (-3.6, 4.6), wA), W, 'A.room')
    lv.checkpoint((0, 0, -3.2, 0))
    lv.landmark('A', (0, 0, 0, 0), 2)
    recess(lv, 'x-', -1.2, dict(z=(-3.4, 4.4), y=(0.0, 0.08), w=wA), 0.22, 'ConcreteDark', 'LightLine')

    # ------------------------------------------------------------------ AB: a narrow leaning corridor, six steps, an offset
    lv.edge('A', 'B', 'low', 0)
    f = 0.9
    wAB = (-1.8, 1.8)
    lv.free(elevation(poly([(-0.8, 0), (0.8, 0), (1.35, 2.3), (-0.25, 2.3)]), 'z', (3.8, 8.4), wAB), W, 'AB.low')
    lv.free(elevation(poly([(-0.8, 0), (0.8, 0), (1.2, f + 2.3), (-0.4, f + 2.3)]), 'z', (6.4, 11.2), wAB), W, 'AB.steps')
    stairs(lv, 'z', 1, 7.2, (-0.85, 1.4), wAB, 0.0, 6, rise=0.15, tread=0.30, mats='ConcreteLight', base=0.0, landing=2.4)
    lv.free(elevation(poly([(0.1, f), (2.5, f), (2.5, f + 2.3), (-0.3, f + 2.3)]), 'z', (9.6, 11.2), wAB), W, 'AB.turn')
    lv.free(elevation(poly([(0.9, f), (2.5, f), (2.5, f + 2.3), (0.5, f + 2.3)]), 'z', (9.6, 16.4), wAB), W, 'AB.high')
    recess(lv, 'x+', 2.5, dict(z=(11.8, 15.4), y=(f, f + 0.08), w=(-1.6, 1.6)), 0.2, 'ConcreteDark', 'LightLineWarm')

    # ------------------------------------------------------------------ B: a ledge in front of a chasm, 28 m high
    lv.group('B', 'room', (0, f, 24, 0), 'hall', 2)
    wB = (-5.0, 15.6)
    z0, z1 = 15.5, 32.5
    lo, hi = -13.0, f + 14.0
    E = 6.0                                      # edge of the ledge
    lv.free(elevation(poly([(-9.5, f), (18, f), (18, hi), (-5.6, hi)]), 'z', (z0, z1), wB), C, 'B.hall', texel=0.6, texelW=1.8)
    lv.free(box((E, 18), (lo, f + 1.0), (z0, z1), wB), {**C, 'floor': 'WaterDeep'}, 'B.chasm', texel=0.7, texelW=2.0)
    top_cove(lv, 'z+', z1, (-4.6, 17.6), wB, hi, h=0.9, depth=0.8, light='LightDay')
    window(lv, 'x-', -9.5, dict(z=(16.4, 17.5), y=(f, f + 9.6), w=(-4.4, 15.0)), 3.2, 'LightDay', 'ConcreteLight')
    lv.checkpoint((1.4, f, 18.4, 0))
    lv.sound('vent_loop', (6, f + 12, 26, 2), 36, .5)

    # the bridge: along (1, 0, 0, 1) / sqrt 2
    g = 2.1
    P0, P1 = V(E, f, 24, 0.0), V(18.0, f, 24, 12.0)
    pas = Passage(P0, P1)
    ht, hs = 1.15, 1.3

    def over(shape):
        shape.cut(-EX, V(E - 0.02, 0, 0, 0), 'wall')
        return shape
    lv.solid(over(pas.slab((-1.3, pas.len + 0.6), (-hs, hs), (-0.34, 0.0), (-ht, ht))), T, 'BC.deck', map=True)
    top = pas.at(16.5)
    top[1] = g
    flight(lv, pas.at(13.6), top, (-hs, hs), ht, T, soffit=0.4, rise=0.15, name='BC.steps')
    lv.solid(pas.slab((16.5, 18.4), (-hs, hs), (-0.3, g - f), (-ht, ht)), T, 'BC.top')
    for sg in (-1, 1):
        c = sg * (hs - 0.07)
        lv.solid(over(pas.slab((-1.3, 13.62), (c - 0.07, c + 0.07), (0, 0.95), (-ht, ht))), 'ConcreteLight', 'BC.side')
        parapet(lv, pas.at(13.6), top, ht, off=c, s=pas.s, name='BC.side')
        lv.solid(pas.slab((16.5, 18.2), (c - 0.07, c + 0.07), (g - f, g - f + 0.95), (-ht, ht)), 'ConcreteLight', 'BC.side')
        c = sg * (ht - 0.07)
        lv.solid(over(pas.slab((-1.3, 13.62), (-hs, hs), (0, 0.95), (c - 0.07, c + 0.07))), 'ConcreteLight', 'BC.end')
        lv.solid(pas.slab((13.6, 18.2), (-hs, hs), (0.0, g - f + 0.95), (c - 0.07, c + 0.07)), 'ConcreteLight', 'BC.end')
    # a row of arches that carries the deck: one of them in a straight section, all of them along the diagonal
    for i, r in enumerate((1.9, 5.6, 9.3, 13.0)):
        q = pas.at(r)
        rib_arch(lv, (q[0], 0, 24, q[3]), EZ, dg, 2.0, f + 4.0, 3.2, 0.8, 0.62, 1.7, base=lo, seg=5, mats='ConcreteWall', name='BC.arch%d' % i, collide=True)
        lv.solid(Passage(V(q[0], 0, 24, q[3]), V(q[0], 0, 24, q[3]) + dg).slab((-0.31, 0.31), (-2.02, 2.02), (f - 1.1, f - 0.33), (-1.7, 1.7)), 'ConcreteWall', 'BC.beam%d' % i)
    for sg in (-1, 1):
        seam(lv, Passage(P0 + V(0, 0, 0, 0), P1), (17.0, 19.6), 'left' if sg < 0 else 'right', (g - f + 1.0, g - f + 1.08), (-ht, ht), depth=0.14, hs=hs, light='LightLine')
    # parapet of the ledge
    for (a, b, w) in ((z0, 24 - hs, wB), (24 + hs, z1, wB), (24 - hs, 24 + hs, (wB[0], -ht * math.sqrt(2))), (24 - hs, 24 + hs, (ht * math.sqrt(2), wB[1]))):
        slab(lv, (E - 0.16, E), (f, f + 0.95), (a, b), w, 'ConcreteLight', name='B.parapet', map=True)

    # a mezzanine above the ledge: the same bridge from above
    m = f + 4.2
    slab(lv, (-9.6, -4.4), (m - 0.4, m), (z0, 24.4), wB, T, name='B.mezz', map=True)
    flight(lv, (-5.5, f, 31.6, 5), (-5.5, m, 24.4, 5), 0.95, (wB[0] - 5, wB[1] - 5), T, soffit=0.32, name='B.up')
    parapet(lv, (-5.5, f, 31.6, 5), (-5.5, m, 24.4, 5), (wB[0] - 5, wB[1] - 5), off=0.88, s=EX)
    parapet(lv, (-5.5, f, 31.6, 5), (-5.5, m, 24.4, 5), (wB[0] - 5, wB[1] - 5), off=-0.88, s=EX)
    parapet(lv, (-4.47, m, z0, 5), (-4.47, m, 24.4, 5), (wB[0] - 5, wB[1] - 5), s=EX)
    parapet(lv, (-9.6, m, 24.33, 5), (-6.45, m, 24.33, 5), (wB[0] - 5, wB[1] - 5))
    recess(lv, 'x-', -9.5, dict(z=(18.6, 24.2), y=(f, f + 0.09), w=wB), 0.3, 'ConcreteDark', 'LightLineWarm')
    # galleries in the far wall and in the cliff: ways that are only seen
    for z, a in ((18.2, 1.0), (21.2, 1.4), (27.4, 1.4), (30.4, 1.0)):
        lv.free(elevation(arch(a, 2.6, a, 12, z, f + 3.6), 'x', (17.98, 21.0), (-4.6, 8.0)), {**S, 'end+': 'LightWarmSoft' if z == 21.2 else 'ConcreteLight'}, 'B.far', map=False)
    slab(lv, (17.0, 18.0), (f + 3.2, f + 3.6), (z0, z1), (-5.0, 8.4), T, name='B.farwalk')
    for z in (18.4, 24.0, 29.6):
        lv.free(elevation(arch(1.5, 3.4, 1.5, 12, z, lo + 2.2), 'x', (E - 3.4, E + 0.02), wB), {**D, 'end-': 'LightWarmSoft' if z == 29.6 else 'ConcreteDark'}, 'B.under', map=False)
    recess(lv, 'z+', z1, dict(x=(8.2, 10.4), y=(lo + 0.6, lo + 7.4), w=wB), 1.2, 'ConcreteLight', 'LightDaySoft')
    recess(lv, 'z-', z0, dict(x=(6.4, 17.6), y=(lo + 0.5, lo + 0.62), w=wB), 0.25, 'ConcreteDark', 'LightLineCold')

    # ------------------------------------------------------------------ BE, E: blind branch, a vaulted stair into a round cistern
    lv.edge('B', 'E', 'blind', 0)
    e = f - 3.72
    lv.free(elevation(arch(1.2, 2.0, 1.2, 12, 29.5, f), 'x', (-12.2, -8.4), (-1.6, 1.6)), D, 'BE.mouth')
    lv.free(shear(elevation(arch(1.2, 2.0, 1.2, 12, 29.5, f), 'x', (-19.6, -11.2), (-1.6, 1.6)), -EX, -3.72 / 7.2, V(-11.6, 0, 0, 0)), D, 'BE.vault')
    stairs(lv, 'x', -1, -11.6, (28.2, 30.8), (-1.7, 1.7), f - 3.72 - 0.155, 1, rise=0.155, tread=0.3, mats='ConcreteDark', base=e - 0.4)
    lv.group('E', 'room', (-24, f, 24, 0), 'blind', 2)
    for i in range(24):
        a0 = -11.5 - 0.3 * i
        slab(lv, (a0 - 0.32, a0 + (0.9 if i == 0 else 0.0)), (e - 1.2, f - 0.155 * (i + 1) if i else f - 0.155), (28.2, 30.8), (-1.7, 1.7), {'*': 'ConcreteDark'}, group='B')
    return lv
