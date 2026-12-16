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
        slab(lv, (E - 0.2, E), (f - 0.02, f + 0.24), (a, b), w, 'ConcreteLight', name='B.kerb', map=True)
        hid = (w[0] - 5, w[1] - 5)
        glass_run(lv, (E - 0.1, f + 0.24, a, 5), (E - 0.1, f + 0.24, b, 5), hid, h=0.78, s=EX)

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
    wE = (-1.7, 1.7)
    lv.free(elevation(arch(1.2, 1.9, 1.2, 12, 29.5, f), 'x', (-12.4, -8.4), wE), D, 'BE.mouth')
    lv.free(shear(elevation(arch(1.2, 2.1, 1.2, 12, 29.5, f), 'x', (-20.2, -11.4), wE), EX, 3.72 / 7.2, V(-11.6, 0, 0, 0)), D, 'BE.vault')
    flight(lv, (-18.8, e, 29.5, 0), (-11.6, f, 29.5, 0), 1.3, (-1.8, 1.8), 'ConcreteDark', fill=e - 0.6, name='BE.steps')
    slab(lv, (-20.3, -18.79), (e - 1.6, e), (28.1, 30.9), (-1.8, 1.8), {'*': 'ConcreteFloorDark'})
    lv.group('E', 'room', (-24, f, 24, 0), 'blind', 2)
    dome(lv, (-22.4, 29.5), 3.5, e, e + 2.3, 3.0, (-2.8, 2.8), D, seg=20, rings=4, name='E.cistern', shrink=0.22, w0=0.45)
    lv.free(plan(disc(1.0, 18, -22.4, 29.5), (e + 4.6, e + 7.6), (-2.2, 2.2)), {'*': 'ConcreteLight', 'vault': 'ConcreteLight', 'ceil': 'LightDay'}, 'E.oculus', map=False)
    lv.solid(plan(disc(1.36, 18, -22.4, 29.5), (e - 0.05, e + 0.2), (-2.8, 2.8)), {'*': 'ConcreteDark', 'ceil': 'WaterDark'}, 'E.water')
    arc_slab(lv, (-22.4, 0, 29.5, 0), 1.34, 1.6, 0, 360, (e - 0.05, e + 0.44), (-2.8, 2.8), 'ConcreteDark', seg=18, name='E.kerb')

    # ------------------------------------------------------------------ BC: the portal at the end of the diagonal
    lv.edge('B', 'C', 'seam', 0)
    lv.free(pas.cell(pointed(hs, 2.1, 1.9, 6, 0.0, g - f), (16.2, 21.6), ht), {**W, 'floor': 'ConcreteFloor'}, 'BC.core')
    lv.free(pas.cell(pointed(hs + 0.5, 2.4, 2.4, 6, 0.0, g - f), (18.0, 19.4), ht + 0.3), {**W, 'floor': 'ConcreteFloor'}, None, map=False)

    # ------------------------------------------------------------------ C: 11 x 15 x 10 on +2.1, everything leans one way
    lv.group('C', 'room', (24, g, 24, 24), 'hall', 1)
    wC = (11.8, 31.0)
    lv.free(elevation(poly([(18.8, g), (30.0, g), (30.0, g + 10), (22.6, g + 10)]), 'z', (16.5, 32.0), wC), C, 'C.room')
    skylight(lv, (27.8, 30.0), (16.5, 32.0), wC, g + 10, 2.6, 'LightDay', 'ConcreteLight', side='x+')
    recess(lv, 'z-', 16.5, dict(x=(19.6, 29.8), y=(g, g + 0.09), w=wC), 0.25, 'ConcreteDark', 'LightLineCold')
    lv.solid(elevation(poly([(20.4, g), (21.7, g), (25.5, g + 10), (24.5, g + 10)]), 'z', (18.6, 19.9), wC), 'ConcretePanel', 'C.pier', map=True)
    u = g + 4.34
    wc = (wC[0] - 24, wC[1] - 24)
    flight(lv, (28.7, g, 17.7, 24), (28.7, u, 25.5, 24), 1.0, wc, T, soffit=0.36, name='C.up')
    slab(lv, (26.6, 30.1), (u - 0.5, u), (25.5, 32.1), wC, T, name='C.gallery', map=True)
    parapet(lv, (28.7, g, 17.7, 24), (28.7, u, 25.5, 24), wc, off=-0.93)
    parapet(lv, (26.67, u, 25.5, 24), (26.67, u, 32.0, 24), wc)
    parapet(lv, (26.6, u, 25.57, 24), (27.75, u, 25.57, 24), wc)
    recess(lv, 'z+', 32.0, dict(x=(27.2, 29.6), y=(u + 0.02, u + 4.2), w=(13, 30)), 0.9, 'ConcreteLight', 'LightWarmSoft')
    recess(lv, 'x+', 30.0, dict(z=(26.0, 31.6), y=(g, g + 0.09), w=wC), 0.3, 'ConcreteDark', 'LightLineWarm')
    lv.checkpoint((21.8, g, 22.4, 22.0))
    frame_station(lv, 'F06', (24.2, g, 26.2, 24.0), EZ, FRAMES['F06'], 'G.F06')

    # ------------------------------------------------------------------ CD: gate, a narrow slot that falls by 5.4 m
    lv.edge('C', 'D', 'low', 0)
    x0 = 21.2
    d0 = g - 5.425
    q = passage(lv, (x0, g, 32.0, 24), (x0, g, 35.2, 24), rect(-0.95, 0.95, 0, 2.6), 1.5, W, ext=(0.9, 0.3), name='CD.mouth')
    slab_gate(lv, 'G.F06', 'C', 'D', q, 0.9, 1.3, 0.95, 2.6, 1.5)
    lv.free(box((x0 - 0.95, x0 + 0.95), (d0, g + 3.6), (34.6, 46.8), (22.5, 25.5)), W, 'CD.slot')
    flight(lv, (x0, d0, 45.75, 24), (x0, g, 35.6, 24), 1.0, 1.6, 'ConcreteLight', fill=d0 - 0.3, name='CD.steps')
    slab(lv, (x0 - 1.0, x0 + 1.0), (d0 - 0.3, g), (34.5, 35.62), (22.4, 25.6), {'*': 'ConcreteLight', 'ceil': 'ConcreteFloor'})
    recess(lv, 'x-', x0 - 0.95, dict(z=(35.2, 45.6), y=(g + 2.2, g + 2.28), w=(22.7, 25.3)), 0.2, 'ConcreteDark', 'LightLine')

    # ------------------------------------------------------------------ D: a tall well with beams that cross it
    lv.group('D', 'goal', (24, 0, 48, 24), 'hall', 1)
    wD = (20.0, 28.0)
    lv.free(elevation(poly([(18.6, d0), (27.4, d0), (25.2, d0 + 15), (20.4, d0 + 15)]), 'z', (45.9, 58.2), wD), C, 'D.well')
    skylight(lv, (20.8, 24.8), (46.6, 57.4), wD, d0 + 15, 1.6, 'LightDay', 'ConcreteLight')
    for y, za, zb, t in ((5.2, 47.2, 52.6, 0.9), (7.8, 56.4, 49.0, 0.7), (10.6, 47.4, 55.6, 1.1)):
        b = Passage((18.0, d0 + y, za, 24), (28.0, d0 + y, zb, 24))
        lv.solid(b.slab((-1.5, b.len + 1.5), (-t / 2, t / 2), (0, t), (-4.1, 4.1)), 'ConcreteLight', 'D.beam')
    recess(lv, 'z-', 45.9, dict(x=(23.4, 26.6), y=(d0, d0 + 2.6), w=wD), 0.9, 'ConcretePanel')
    lv.group('X', 'exit', (24, 0, 54, 24), 'hall', 0)
    exit_passage(lv, (24.0, d0, 57.6, 24.0), EZ, 5.6, group='X', mats=W, a=0.85, h=2.6)
    lv.link('D', 'X')

    lv.view('entry', (0, 0, -3.4, 0), 0, 4)
    lv.view('corridor', (0.3, 0, 5.4, 0), 2, 2)
    lv.view('reveal', (1.7, f, 15.2, 0), 14, 4)
    lv.view('balcony', (-1.2, f, 24.0, 0), 90, -4)
    lv.view('moved', (-1.2, f, 24.0, 3.4), 90, -4)
    lv.view('diag', (6.5, f, 24.0, 0), 0, 2, turns=[('rn', 45), ('rf', -90)])
    lv.view('mezz', (-5.2, m, 19.0, 0), 62, -12)
    lv.view('under', (4.2, f, 30.8, 0), -152, 10)
    lv.view('middle', tuple(pas.at(7.4)), 0, 4, turns=[('rn', 45), ('rf', -90)])
    lv.view('back', tuple(pas.at(12.6)), 0, -6, turns=[('rn', 45), ('rf', 90)])
    lv.view('cistern', (-19.6, e, 29.5, 0), -90, 4)
    lv.view('room', (20.8, g, 24.0, 16.0), 60, 12)
    lv.view('station', (24.2, g, 22.6, 24), 4, 6)
    lv.view('gallery', (28.4, u, 30.4, 24), -150, -14)
    lv.view('flight', (21.2, g, 35.0, 24), 0, -14)
    lv.view('goal', (22.4, d0, 46.8, 24), 10, 26)
    lv.go((0, 0, 4.4, 0), (0.3, 0, 6.6, 0), (0.4, f, 10.2, 0), (1.5, f, 10.4, 0), (1.7, f, 17.4, 0), (4.6, f, 24.0, -1.0))
    lv.act('turn', '', (2, 45))
    lv.go(tuple(pas.at(0.0)), tuple(pas.at(13.0)), tuple(V(*top) + dg * 0.4), tuple(V(*top) + dg * 4.6))
    lv.act('basis')
    lv.go((21.6, g, 24.0, 20.0), (24.2, g, 23.4, 24.0))
    lv.go((24.2, g, 26.22, 24.0), tol=0.045)
    lv.act('frame', 'F06')
    lv.act('basis')
    lv.go((24.2, g, 24.4, 24), (21.2, g, 25.6, 24), (21.2, g, 34.8, 24), (21.2, d0, 46.6, 24), (24.0, d0, 49.4, 24), (24.0, d0, 56.8, 24))
    lv.act('exit')
    return lv
