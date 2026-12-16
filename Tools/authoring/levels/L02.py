"""L02 Volume - around the monolith.  Cell 24 m.
One dark body spans x 18..30 and w -8..21.5.  It closes F, rises out of the shaft of C when the section moves, and shows its far side to E.
The way out of C stands behind a glass wall that has no door: its end lies in the hidden direction."""
from kit2 import *


def build():
    lv = Level('L02', 'Volume', 24)
    lv.abilities = ['walk', 'yaw', 'visual_pitch', 'move_n']
    lv.mood('court', key=.13, fogColor=[.07, .08, .085], fogDensity=.0035)
    lv.mood('slot', key=.10, fogColor=[.015, .016, .018], fogDensity=.004)
    lv.mood('high', key=.15, fogColor=[.10, .115, .125], fogDensity=.0055)
    lv.mood('warm', key=.12, fogColor=[.05, .04, .03], fogDensity=.003, tint=[1.02, 1, .97])
    C = {'floor': 'ConcreteFloor', 'ceil': 'ConcreteDark', 'wall': 'ConcreteWall', 'vault': 'ConcreteWall', '*': 'ConcreteWall'}
    L = {'floor': 'ConcreteFloor', 'ceil': 'ConcreteLight', 'wall': 'ConcreteLight', 'vault': 'ConcreteLight', '*': 'ConcreteLight'}
    DK = {'floor': 'ConcreteFloorDark', 'ceil': 'ConcreteDark', 'wall': 'ConcreteDark', 'vault': 'ConcreteDark', '*': 'ConcreteDark'}
    W = {'ceil': 'ConcreteFloor', '*': 'ConcreteLight'}

    # ------------------------------------------------------------------ A: 12 x 16 x 15, court under a hanging flight
    lv.group('A', 'start', (0, 0, 0, 0), 'court', 2)
    lv.start = V(-3.2, 0, -5.0, 0)
    entry(lv, -6.4, -3.4, x=-3.2, mats=C, h=2.8, a=1.0, ht=1.6)
    wA = (-6.0, 6.0)
    lv.free(box((-6, 6.4), (0, 15), (-4, 12), wA), C, 'A.court', texel=0.6)
    lv.checkpoint((-3.2, 0, -4.2, 0))
    lv.landmark('A', (0, 0, 2, 0), 1)
    skylight(lv, (-6, 6.4), (9.2, 12), wA, 15, 4.0, 'LightDay', 'ConcreteLight', side='z+')
    slab(lv, (-6, -3.4), (2.9, 15), (2.0, 12.0), wA, 'ConcretePanel')          # hanging mass over the passage side
    for z in (3.6, 8.4):
        column(lv, -3.9, z, 0.42, (0, 2.9), wA, 'ConcreteLight')
    # a mute flight crosses the court far above: it belongs to somebody else's route
    flight(lv, (-3.4, 6.6, 6.2, 0), (6.4, 11.6, 6.2, 0), 1.3, wA, name='A.flight', soffit=0.4)
    parapet(lv, (-3.4, 6.6, 4.9, 0), (6.4, 11.6, 4.9, 0), wA)
    parapet(lv, (-3.4, 6.6, 7.5, 0), (6.4, 11.6, 7.5, 0), wA)
    blind_arch(lv, 'x+', 6.4, 6.2, 1.3, 1.6, 11.6, (-5.0, 5.0), 2.4, DK, 14, back='LightWarmSoft')
    recess(lv, 'x-', -6, dict(z=(1.0, 11.0), y=(0.0, 0.09), w=wA), 0.3, 'ConcreteDark', 'LightLine')
    lv.sound('vent_loop', (0, 14, 10, 0), 28, .5)

    # ------------------------------------------------------------------ AF and F: the obvious way, narrowing into nothing
    lv.edge('A', 'F', 'slot', 0)
    pts = [(x, y, z, w) for (x, y1, z0, z1) in ((5.6, 6.4, -1.9, 3.6), (15.0, 2.5, -0.1, 1.5)) for y in (0, y1) for z in (z0, z1) for w in (-2.6, 2.6)]
    lv.free(hull(pts), DK, 'AF.throat')
    lv.free(box((5.0, 15.0), (0, 2.5), (-0.1, 1.5), (-1.4, 1.4)), DK, 'AF.core', map=False)
    lv.group('F', 'room', (24, 0, 0, 0), 'slot', 0)
    lv.free(box((14.2, 18.4), (0, 9.0), (-4.2, 5.8), (-3.0, 3.0)), DK, 'F.pocket')
    recess(lv, 'y-', 0, dict(x=(17.82, 17.94), z=(-3.8, 5.4), w=(-3, 3)), 0.10, 'ConcreteDark', 'LightLineCold')
    skylight(lv, (14.2, 15.6), (-4.2, 5.8), (-2.8, 2.8), 9.0, 3.0, 'LightDaySoft', 'ConcreteLight', side='x-')

    # ------------------------------------------------------------------ the monolith
    M = {'*': 'Monolith', 'wall': 'Monolith'}
    slab(lv, (18, 30), (-12.2, 9.6), (-5.2, 4.2), (-8, 21.5), M, name='monolith', map=True, texel=0.8)

    # ------------------------------------------------------------------ AB: along +W below the hanging mass
    lv.edge('A', 'B', 'slot', 0)
    g0 = [(x, y, z, 5.4) for x in (-5.6, 3.4) for y in (0, 5.6) for z in (3.2, 11.6)]
    g1 = [(x, y, z, 10.4) for x in (-2.2, 0.6) for y in (0, 3.0) for z in (5.4, 8.6)]
    lv.free(hull(g0 + g1), C, 'AB.funnel')
    p = passage(lv, (-0.8, 0, 7.0, 9.6), (-0.8, 0, 7.0, 19.4), rect(-1.4, 1.4, 0, 3.0), 1.6, L, ext=(0.8, 1.0), name='AB.core')
    for t in (1.8, 4.6, 7.4):
        taper_bay(lv, p, t - 1.1, t + 1.1, 0.5, rect(-1.4, 1.4, 0, 3.0), rect(-1.4, 2.3, 0, 3.7), (1.6, 2.2), L)
        recess(lv, 'x+', -0.8 + 2.3, dict(y=(0.3, 3.4), z=(6.95, 7.05), w=(9.6 + t - 0.5, 9.6 + t + 0.5)), 0.12, 'ConcreteDark', 'LightWarm')

    # ------------------------------------------------------------------ B: 8 x 12 x 10, two flights under a quarter vault
    q = 2.4
    lv.group('B', 'room', (0, q, 0, 24), 'warm', 1)
    wB = (18.6, 29.0)
    lv.free(elevation(quarter(-4.2, 3.8, 0, 10.0, 6.0, 'left', 12), 'z', (-2.4, 9.4), wB), L, 'B.room')
    stairs(lv, 'z', -1, 5.0, (-2.4, 0.6), wB, 0.0, 16, rise=0.15, tread=0.30, mats='ConcreteLight', base=0.0)
    slab(lv, (-4.2, 3.8), (0, q), (-2.4, 0.2), wB, 'ConcreteLight')
    slab(lv, (0.6, 3.8), (0, q), (0.2, 1.6), wB, 'ConcreteLight')
    parapet(lv, (-2.47, 0, 5.0, 24), (-2.47, q, 0.2, 24), (-5.4, 5.0))
    parapet(lv, (-4.2, q, 0.13, 24), (-2.4, q, 0.13, 24), (-5.4, 5.0))
    # second flight to a ledge above the arrival
    flight(lv, (2.9, q, 1.5, 24), (2.9, q + 3.1, 7.3, 24), 0.9, (-5.4, 5.0), name='B.up', soffit=0.3)
    slab(lv, (-4.2, 3.8), (q + 2.6, q + 3.1), (7.3, 9.4), wB, W, name='B.ledge')
    parapet(lv, (2.0, q, 1.5, 24), (2.0, q + 3.1, 7.3, 24), (-5.4, 5.0), off=-0.07)
    parapet(lv, (0.6, q, 1.53, 24), (2.0, q, 1.53, 24), (-5.4, 5.0))
    parapet(lv, (0.67, q, 0.2, 24), (0.67, q, 1.6, 24), (-5.4, 5.0))
    parapet(lv, (-4.2, q + 3.1, 7.37, 24), (2.0, q + 3.1, 7.37, 24), (-5.4, 5.0))
    window(lv, 'z+', 9.4, dict(x=(-3.0, -0.6), y=(q + 3.5, q + 6.0), w=(19.4, 28.2)), 1.2, 'LightWarmSoft', 'ConcreteLight')
    window(lv, 'x-', -4.2, dict(z=(1.0, 8.6), y=(0.0, 1.5), w=(19.4, 28.2)), 0.7, 'LightWarmSoft', 'ConcreteLight')

    # ------------------------------------------------------------------ BC
    lv.edge('B', 'C', 'warm', 0)
    lv.free(box((3.0, 15.8), (q, q + 2.5), (-1.9, 0.1), (21.6, 26.4)), L, 'BC.core')
    for x in (6.2, 9.4, 12.6):
        lv.free(elevation(arch(1.45, 1.75, 1.45, 14, -0.9, q), 'x', (x - 0.8, x + 0.8), (21.0, 27.0)), L, map=False)
        recess(lv, 'z-', -2.35, dict(x=(x - 0.05, x + 0.05), y=(q + 0.1, q + 1.8), w=(21.4, 26.6)), 0.1, 'ConcreteDark', 'LightWarm')

    # ------------------------------------------------------------------ C: 18 x 20 x 28, three storeys around a shaft
    lv.group('C', 'room', (24, q, 0, 24), 'high', 4)
    wC = (17.0, 31.0)
    hC = (wC[0] - 24, wC[1] - 24)
    lo, hi, u = -12.0, 16.0, q + 6.2
    lv.free(box((15, 33), (lo, hi), (-10, 10), wC), C, 'C.hall', texel=0.8, texelW=1.8)
    lv.checkpoint((16.8, q, -1.0, 24))
    slab(lv, (15, 17.5), (q - 0.7, q), (-10, 10), wC, W, name='C.west', map=True)
    slab(lv, (17.5, 33), (q - 0.7, q), (5.2, 10), wC, W, name='C.north', map=True)
    slab(lv, (30.8, 33), (q - 0.7, q), (-3.0, 5.2), wC, W, name='C.east', map=True)
    slab(lv, (15, 23.0), (q - 0.7, q), (-10, -7.4), wC, W, name='C.balcony', map=True)
    for a, b in (((17.43, -7.4), (17.43, 5.2)), ((17.4, 5.27), (30.87, 5.27)), ((17.4, -7.47), (23.0, -7.47))):
        glass_run(lv, (a[0], q, a[1], 24), (b[0], q, b[1], 24), hC)
    for a, b in (((30.87, 5.2), (30.87, -3.0)), ((30.8, -2.93), (33, -2.93)), ((22.93, -7.4), (22.93, -10))):
        parapet(lv, (a[0], q, a[1], 24), (b[0], q, b[1], 24), hC, h=0.96)
    # a steep flight along the west wall to the upper gallery
    flight(lv, (15.6, q, -6.6, 24), (15.6, u, 5.2, 24), 0.6, hC, name='C.up', soffit=0.3)
    parapet(lv, (16.2, q, -6.6, 24), (16.2, u, 5.2, 24), hC, off=0.06, th=0.12)
    slab(lv, (15, 33), (u - 0.7, u), (5.2, 10), wC, W, name='C.gallery', map=True)
    glass_run(lv, (16.2, u, 5.27, 24), (33, u, 5.27, 24), hC)
    # arches of three storeys: one is reached, two are only seen
    for (x, y, a, s) in ((20.4, lo, 1.7, 3.2), (25.6, lo, 1.7, 3.2), (27.6, u, 1.3, 1.9)):
        blind_arch(lv, 'z+', 10, x, a, s, y, (18.0, 30.0), 3.0, DK, 14, back='LightWarmSoft')
    flight(lv, (17.6, lo, 8.6, 24), (30.6, lo + 4.6, 8.6, 24), 1.3, hC, name='C.low', soffit=0.4)
    # light lines draw the footprint of the body that is missing in this section
    for (x, z) in (((18, 30), (-5.36, -5.24)), ((18, 30), (4.24, 4.36)), ((17.84, 17.96), (-5.2, 4.2)), ((30.04, 30.16), (-5.2, 4.2))):
        recess(lv, 'y-', lo, dict(x=x, z=z, w=(21.6, 30.8)), 0.08, 'BlackMatte', 'LightLineCold')
    skylight(lv, (15, 33), (-10, -7.4), wC, hi, 5.0, 'LightDay', 'ConcreteLight', side='z-')
    window(lv, 'x+', 33, dict(z=(6.2, 9.4), y=(u + 1.0, u + 6.6), w=(18, 30)), 1.6, 'LightDay', 'ConcreteLight')
    window(lv, 'x-', 15, dict(z=(-9.0, -6.8), y=(lo + 1.0, q - 2.0), w=(18, 30)), 1.4, 'LightDaySoft', 'ConcreteLight')
    # the glass wall without a door: it ends at w = 21.4
    slab(lv, (30.94, 33), (q, q + 5.5), (2.16, 2.20), (21.4, 31), 'GlassWet', light=False, name='C.glass', map=True)
    for x in (30.94, 32.94):
        slab(lv, (x, x + 0.06), (q, q + 5.5), (2.12, 2.24), (21.4, 31), 'MetalDark', name='C.frame')
    slab(lv, (30.94, 33), (q + 5.5, q + 5.6), (2.12, 2.24), (21.4, 31), 'MetalDark', name='C.frame')
    slab(lv, (30.94, 33), (q, q + 5.6), (2.12, 2.24), (21.34, 21.48), 'LightLineCold', name='C.end')
    lv.hint('move_n')
    lv.sound('vent_loop', (24, hi - 1, 0, 24), 36, .5)

    # ------------------------------------------------------------------ CD, D: down to zero
    lv.edge('C', 'D', 'warm', 0)
    lv.free(box((32.2, 45.0), (0, q + 2.6), (-2.6, -0.4), (21.8, 26.2)), L, 'CD.core')
    slab(lv, (32.2, 35.2), (0, q), (-2.6, -0.4), (21.8, 26.2), 'ConcreteLight')
    stairs(lv, 'x', -1, 35.2 + 0.3 * 15, (-2.6, -0.4), (21.8, 26.2), 0.0, 15, rise=0.15, tread=0.30, mats='ConcreteLight', base=0.0)
    recess(lv, 'z-', -2.6, dict(x=(34.4, 43.6), y=(0.35, 0.45), w=(22.2, 25.8)), 0.15, 'ConcreteDark', 'LightLineWarm')
    lv.group('D', 'room', (48, 0, 0, 24), 'warm', 1)
    wD = (19.0, 29.0)
    lv.free(elevation(quarter(44.0, 52.0, 0, 8.0, 6.5, 'right', 12), 'z', (-4.0, 8.0), wD), L, 'D.room')
    slab(lv, (44.0, 46.6), (3.6, 8.0), (2.4, 8.0), wD, 'ConcretePanel')
    window(lv, 'z+', 8.0, dict(x=(47.4, 49.6), y=(0.4, 6.0), w=(20, 28)), 1.0, 'LightDaySoft', 'ConcreteLight')

    # ------------------------------------------------------------------ DE along -W
    lv.edge('D', 'E', 'slot', 0)
    g0 = [(x, y, z, 19.6) for x in (44.2, 51.6) for y in (0, 4.6) for z in (1.2, 7.6)]
    g1 = [(x, y, z, 15.4) for x in (47.2, 49.8) for y in (0, 2.8) for z in (3.0, 6.0)]
    lv.free(hull(g0 + g1), L, 'DE.funnel')
    p = passage(lv, (48.5, 0, 4.5, 16.2), (48.5, 0, 4.5, 6.6), rect(-1.3, 1.3, 0, 2.8), 1.5, DK, ext=(0.8, 1.0), name='DE.core')
    for t in (2.6, 5.6, 8.0):
        recess(lv, 'y-', 0, dict(x=(47.3, 47.38), z=(3.1, 5.9), w=(16.2 - t - 0.5, 16.2 - t + 0.5)), 0.1, 'ConcreteDark', 'LightLineCold')

    # ------------------------------------------------------------------ E: 11 x 14 x 13, the other face of the monolith
    lv.group('E', 'goal', (48, 0, 0, 0), 'court', 2)
    wE = (-6.0, 7.4)
    lv.free(elevation(quarter(42.6, 53.6, 0, 13.0, 8.0, 'right', 14), 'z', (-6, 8), wE), C, 'E.court')
    lv.free(box((29.6, 43.4), (0.0, 13), (-5.8, 4.8), (-5.4, 5.4)), DK, 'E.slot', map=True)
    lv.free(box((29.6, 42.2), (-12.0, 0.5), (-5.8, 4.8), (-5.4, 5.4)), DK, 'E.deep', map=True)
    parapet(lv, (42.27, 0, -5.8, 0), (42.27, 0, 4.8, 0), (-5.4, 5.4), h=0.96)
    skylight(lv, (30.2, 33.4), (-5.8, 4.8), (-5.4, 5.4), 13, 4.2, 'LightDay', 'ConcreteLight', side='x+')
    skylight(lv, (43.2, 45.6), (-6, 8), wE, 13, 3.4, 'LightDay', 'ConcreteLight', side='x-')
    recess(lv, 'y-', -12.0, dict(x=(31.0, 41.6), z=(4.2, 4.5), w=(-5.2, 5.2)), 0.2, 'ConcreteDark', 'LightLineCold')
    slab(lv, (49.0, 53.6), (4.2, 5.0), (-6, 3.0), wE, W, name='E.ledge')
    exit_passage(lv, (50.6, 0, 7.2, 0.8), EZ, 5.0, group='E', mats=L)

    lv.view('entry', (-3.2, 0, -3.6, 0), 24, 8)
    lv.view('flight', (4.4, 0, 10.6, 0), -158, 34)
    lv.view('pocket', (15.2, 0, 3.6, 0), 140, 12)
    lv.view('stair', (-0.9, 0, 8.4, 24), 180, 12)
    lv.view('reveal', (16.9, q, -1.0, 24), 62, -4)
    lv.view('gallery', (18.2, u, 5.8, 24), 138, -24)
    lv.view('glass', (31.9, q, 6.6, 24), 180, -2)
    lv.view('monolith', (17.0, q, 6.8, 20.4), 112, 2)
    lv.view('other', (46.6, 0, 1.0, 0.4), -92, 2)
    lv.view('goal', (47.0, 0, -3.2, 0.6), 22, 8)
    lv.go((-3.2, 0, -2, 0), (-0.8, 0, 7, 0), (-0.8, 0, 7, 23.8), (-0.9, q, -0.9, 24), (16.8, q, -0.9, 24), (16.9, q, 6.6, 24), (31.9, q, 6.6, 24), (31.9, q, 3.2, 24), (31.9, q, 3.2, 20.2),
          (31.9, q, 0.6, 20.2), (31.9, q, -1.5, 23.6), (47, 0, -1.5, 24), (48.5, 0, 4.5, 24), (48.5, 0, 4.5, 0.8), (50.6, 0, 6.0, 0.8))
    lv.act('exit')
    return lv
