"""L02 Volume - around the monolith.  Cell 24 m.
One dark body spans x 18..30 and w -8..21.5.  It closes F, stands in the pit of C and shows its far side to E."""
from kit import *
from to4author import *


def build():
    lv = Level('L02', 'Volume', 24)
    lv.abilities = ['walk', 'yaw', 'visual_pitch', 'move_n']
    lv.mood('court', key=.13, fogColor=[.07, .08, .085], fogDensity=.0035)
    lv.mood('slot', key=.10, fogColor=[.015, .016, .018], fogDensity=.004)
    lv.mood('high', key=.16, fogColor=[.10, .11, .12], fogDensity=.0035)
    lv.mood('warm', key=.12, fogColor=[.05, .04, .03], fogDensity=.003, tint=[1.02, 1, .97])
    C = {'floor': 'ConcreteFloor', 'ceil': 'ConcreteDark', 'wall': 'ConcreteWall', '*': 'ConcreteWall'}
    L = {'floor': 'ConcreteFloor', 'ceil': 'ConcreteLight', 'wall': 'ConcreteLight', '*': 'ConcreteLight'}
    DK = {'floor': 'ConcreteFloorDark', 'ceil': 'ConcreteDark', 'wall': 'ConcreteDark', '*': 'ConcreteDark'}

    # ------------------------------------------------------------------ A: 12 x 16 x 8, court with a distant dark face
    lv.group('A', 'start', (0, 0, 0, 0), 'court', 1)
    lv.start = V(-3.2, 0, -5.0, 0)
    entry(lv, -6.4, -3.4, x=-3.2, mats=C, h=2.8, a=1.0, ht=1.6)
    wA = (-6.0, 6.0)
    lv.free(box((-6, 6.4), (0, 8), (-4, 12), wA), C, 'A.court')
    lv.checkpoint((-3.2, 0, -4.2, 0))
    lv.landmark('A', (0, 0, 2, 0), 1)
    skylight(lv, (-6, 6.4), (9.6, 12), wA, 8, 3.2, 'LightDay', 'ConcreteLight', side='z+')
    slab(lv, (-6, -3.4), (2.9, 8), (2.0, 12.0), wA, 'ConcretePanel')          # hanging mass over the passage side
    for z in (3.6, 8.4):
        column(lv, -3.9, z, 0.42, (0, 2.9), wA, 'ConcreteLight')
    recess(lv, 'x-', -6, dict(z=(1.0, 11.0), y=(0.0, 0.09), w=wA), 0.3, 'ConcreteDark', 'LightLine')
    lv.sound('vent_loop', (0, 8, 10, 0), 24, .5)

    # ------------------------------------------------------------------ AF and F: the obvious way, narrowing into nothing
    lv.edge('A', 'F', 'slot', 0)
    pts = [(x, y, z, w) for (x, y1, z0, z1) in ((5.6, 4.4, -1.6, 3.4), (15.0, 2.5, -0.1, 1.5)) for y in (0, y1) for z in (z0, z1) for w in (-2.6, 2.6)]
    lv.free(hull(pts), DK, 'AF.throat')
    lv.free(box((5.0, 15.0), (0, 2.5), (-0.1, 1.5), (-1.4, 1.4)), DK, 'AF.core', map=False)
    lv.group('F', 'room', (24, 0, 0, 0), 'slot', 0)
    lv.free(box((14.2, 18.4), (0, 3.0), (-4.2, 5.8), (-3.0, 3.0)), DK, 'F.pocket')
    recess(lv, 'y-', 0, dict(x=(17.82, 17.94), z=(-3.8, 5.4), w=(-3, 3)), 0.10, 'ConcreteDark', 'LightLineCold')
    recess(lv, 'z-', -4.2, dict(x=(14.4, 17.8), y=(2.2, 2.75), w=(-3, 3)), 0.5, 'ConcreteLight', 'LightDaySoft')

    # ------------------------------------------------------------------ the monolith
    M = {'*': 'Monolith', 'wall': 'Monolith'}
    slab(lv, (18, 30), (-2.6, 9.6), (-5.2, 4.2), (-8, 21.5), M, name='monolith', map=True, texel=0.8)

    # ------------------------------------------------------------------ AB: along +W below the hanging mass
    lv.edge('A', 'B', 'slot', 0)
    g0 = [(x, y, z, 5.4) for x in (-5.6, 3.4) for y in (0, 5.6) for z in (3.2, 11.6)]
    g1 = [(x, y, z, 10.4) for x in (-2.2, 0.6) for y in (0, 3.0) for z in (5.4, 8.6)]
    lv.free(hull(g0 + g1), C, 'AB.funnel')
    p = passage(lv, (-0.8, 0, 7.0, 9.6), (-0.8, 0, 7.0, 19.4), rect(-1.4, 1.4, 0, 3.0), 1.6, L, ext=(0.8, 1.0), name='AB.core')
    for t in (1.8, 4.6, 7.4):
        taper_bay(lv, p, t - 1.1, t + 1.1, 0.5, rect(-1.4, 1.4, 0, 3.0), rect(-1.4, 2.3, 0, 3.7), (1.6, 2.2), L)
        recess(lv, 'x+', -0.8 + 2.3, dict(y=(0.3, 3.4), z=(6.95, 7.05), w=(9.6 + t - 0.5, 9.6 + t + 0.5)), 0.12, 'ConcreteDark', 'LightWarm')

    # ------------------------------------------------------------------ B: 8 x 11 x 5 with the flight up
    lv.group('B', 'room', (0, 2.4, 0, 24), 'warm', 0)
    wB = (18.6, 29.0)
    lv.free(box((-4.2, 3.8), (0, 5.9), (-2.4, 9.4), wB), L, 'B.room')
    stairs(lv, 'z', -1, 5.0, (-2.4, 0.6), wB, 0.0, 16, rise=0.15, tread=0.30, mats='ConcreteLight', base=0.0)
    slab(lv, (-4.2, 3.8), (0, 2.4), (-2.4, 0.2), wB, 'ConcreteLight')
    slab(lv, (0.6, 3.8), (0, 2.4), (0.2, 1.6), wB, 'ConcreteLight')
    glass_rail(lv, 'x', 1.56, (0.6, 3.8), 2.4, wB)
    glass_rail(lv, 'x', 0.16, (-4.2, -2.4), 2.4, wB)
    window(lv, 'x-', -4.2, dict(z=(1.0, 8.6), y=(0.0, 1.5), w=(19.4, 28.2)), 0.7, 'LightWarmSoft', 'ConcreteLight')
    recess(lv, 'y+', 5.9, dict(x=(-2.2, 0.4), z=(-2.0, -1.9), w=(19, 28.6)), 0.12, 'ConcreteDark', 'LightWarm')

    # ------------------------------------------------------------------ BC
    lv.edge('B', 'C', 'warm', 0)
    q = 2.4
    lv.free(box((3.0, 15.8), (q, q + 2.6), (-1.9, 0.1), (21.6, 26.4)), L, 'BC.core')
    for x in (6.2, 9.4, 12.6):
        lv.free(elevation(arch(1.45, 1.75, 1.45, 14, -0.9, q), 'x', (x - 0.8, x + 0.8), (21.0, 27.0)), L, map=False)
        recess(lv, 'z-', -2.35, dict(x=(x - 0.05, x + 0.05), y=(q + 0.1, q + 1.8), w=(21.4, 26.6)), 0.1, 'ConcreteDark', 'LightWarm')

    # ------------------------------------------------------------------ C: 18 x 20 x 11, asymmetric gallery around the pit
    lv.group('C', 'room', (24, 2.4, 0, 24), 'high', 2)
    wC = (17.0, 31.0)
    lv.free(box((15, 33), (-2.4, q + 9.6), (-10, 10), wC), C, 'C.hall')
    lv.checkpoint((16.4, q, -1.0, 24))
    G = {'ceil': 'ConcreteFloor', '*': 'ConcreteLight'}
    slab(lv, (15, 17.2), (q - 0.45, q), (-10, 10), wC, G)                      # west walk
    slab(lv, (17.2, 33), (q - 0.45, q), (5.2, 10), wC, G)                     # north walk, wide
    slab(lv, (30.8, 33), (q - 0.45, q), (-3.0, 5.2), wC, G)                   # east walk
    slab(lv, (15, 22.4), (q - 0.45, q), (-10, -7.4), wC, G)                   # blind balcony
    glass_rail(lv, 'z', 17.16, (-7.4, 5.2), q, wC)
    glass_rail(lv, 'x', 5.24, (17.2, 30.8), q, wC)
    glass_rail(lv, 'z', 30.84, (-3.0, 5.2), q, wC)
    glass_rail(lv, 'x', -7.44, (17.2, 22.4), q, wC)
    glass_rail(lv, 'z', 22.36, (-10, -7.4), q, wC)
    column(lv, 19.6, 7.6, 0.55, (q, q + 9.6), wC, 'ConcreteLight', map=True)
    # light lines draw the footprint of the body that is missing in this section
    for (x, z) in (((18, 30), (-5.36, -5.24)), ((18, 30), (4.24, 4.36)), ((17.84, 17.96), (-5.2, 4.2)), ((30.04, 30.16), (-5.2, 4.2))):
        recess(lv, 'y-', -2.4, dict(x=x, z=z, w=(21.6, 30.8)), 0.08, 'BlackMatte', 'LightLineCold')
    skylight(lv, (15, 33), (-10, -7.8), wC, q + 9.6, 4.2, 'LightDay', 'ConcreteLight', side='z-')
    window(lv, 'x+', 33, dict(z=(6.2, 9.4), y=(q + 3.4, q + 8.8), w=(18, 30)), 1.0, 'LightDaySoft', 'ConcreteLight')
    lv.sound('vent_loop', (24, q + 9, 0, 24), 30, .5)

    # ------------------------------------------------------------------ CD, D: down to zero
    lv.edge('C', 'D', 'warm', 0)
    lv.free(box((32.2, 45.0), (0, q + 2.6), (-2.6, -0.4), (21.8, 26.2)), L, 'CD.core')
    slab(lv, (32.2, 35.2), (0, q), (-2.6, -0.4), (21.8, 26.2), 'ConcreteLight')
    stairs(lv, 'x', -1, 35.2 + 0.3 * 15, (-2.6, -0.4), (21.8, 26.2), 0.0, 15, rise=0.15, tread=0.30, mats='ConcreteLight', base=0.0)
    recess(lv, 'z-', -2.6, dict(x=(34.4, 43.6), y=(0.35, 0.45), w=(22.2, 25.8)), 0.15, 'ConcreteDark', 'LightLineWarm')
    lv.group('D', 'room', (48, 0, 0, 24), 'warm', 0)
    wD = (19.0, 29.0)
    lv.free(box((44.0, 52.0), (0, 4.0), (-4.0, 8.0), wD), L, 'D.room')
    slab(lv, (49.4, 52.0), (0, 4.0), (-4.0, 0.8), wD, 'ConcretePanel')
    window(lv, 'z+', 8.0, dict(x=(44.6, 47.4), y=(0.4, 3.6), w=(20, 28)), 0.6, 'LightDaySoft', 'ConcreteLight')

    # ------------------------------------------------------------------ DE along -W
    lv.edge('D', 'E', 'slot', 0)
    g0 = [(x, y, z, 19.6) for x in (44.2, 51.6) for y in (0, 3.9) for z in (1.2, 7.6)]
    g1 = [(x, y, z, 15.4) for x in (47.2, 49.8) for y in (0, 2.8) for z in (3.0, 6.0)]
    lv.free(hull(g0 + g1), L, 'DE.funnel')
    p = passage(lv, (48.5, 0, 4.5, 16.2), (48.5, 0, 4.5, 6.6), rect(-1.3, 1.3, 0, 2.8), 1.5, DK, ext=(0.8, 1.0), name='DE.core')
    for t in (2.6, 5.6, 8.0):
        recess(lv, 'y-', 0, dict(x=(47.3, 47.38), z=(3.1, 5.9), w=(16.2 - t - 0.5, 16.2 - t + 0.5)), 0.1, 'ConcreteDark', 'LightLineCold')

    # ------------------------------------------------------------------ E: 11 x 14 x 7, the other face of the monolith
    lv.group('E', 'goal', (48, 0, 0, 0), 'court', 1)
    wE = (-6.0, 7.4)
    lv.free(box((42.6, 53.6), (0, 7), (-6, 8), wE), C, 'E.court')
    lv.free(box((29.6, 43.4), (-2.4, 7), (-5.8, 4.8), (-5.4, 5.4)), DK, 'E.slot', map=True)
    slab(lv, (42.2, 42.6), (-2.4, 0.46), (-5.8, 4.8), (-5.4, 5.4), 'ConcreteLight')
    skylight(lv, (30.2, 33.0), (-5.8, 4.8), (-5.4, 5.4), 7, 3.2, 'LightDay', 'ConcreteLight', side='x+')
    skylight(lv, (43.2, 50.6), (-6, -4.2), wE, 7, 3.0, 'LightDay', 'ConcreteLight', side='z-')
    recess(lv, 'z+', 8, dict(x=(43.4, 48.0), y=(0, 0.09), w=wE), 0.3, 'ConcreteDark', 'LightLine')
    slab(lv, (51.2, 53.6), (3.2, 7), (-6, 8), wE, 'ConcretePanel')
    exit_passage(lv, (50.6, 0, 7.2, 0.8), EZ, 5.0, group='E', mats=L)

    lv.view('entry', (-3.2, 0, -3.6, 0), 24, 3)
    lv.view('slot', (4.4, 0, 0.9, 0), 90, 2)
    lv.view('pocket', (15.2, 0, 3.6, 0), 140, 2)
    lv.view('shift', (-0.8, 0, 7.0, 5.0), 0, 4)
    lv.view('stair', (-0.9, 0, 8.4, 24), 180, 8)
    lv.view('reveal', (16.2, q, -1.0, 24), 62, 4)
    lv.view('monolith', (16.3, q, 6.6, 20.4), 112, 2)
    lv.view('other', (46.6, 0, 1.0, 0.4), -92, 2)
    lv.view('goal', (47.0, 0, -3.2, 0.6), 22, 2)
    lv.go((-3.2, 0, -2, 0), (-0.8, 0, 7, 0), (-0.8, 0, 7, 23.8), (-0.9, q, -0.9, 24), (16.1, q, -0.9, 24), (16.1, q, 7.4, 24), (17.6, q, 6.1, 24), (31.9, q, 6.1, 24),
          (31.9, q, -1.5, 24), (47, 0, -1.5, 24), (48.5, 0, 4.5, 24), (48.5, 0, 4.5, 0.8), (50.6, 0, 6.0, 0.8))
    lv.act('exit')
    return lv
