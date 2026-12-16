"""L10 Memory - a quiet labyrinth.  Cell 24 m.  Low plain corridors between large empty rooms, the compass of 12 degrees.
In the middle a round hall with an eye in its dome: its only stairs turn like the hand of a clock while the observer moves along W."""
from kit2 import *
from spec import *


def build():
    lv = Level('L10', 'Memory', 24)
    lv.abilities = ['walk', 'yaw', 'visual_pitch', 'move_n', 'rotate_fn', 'rotate_rn']
    lv.mood('low', key=.105, fogColor=[.045, .045, .044], fogDensity=.0042)
    lv.mood('quiet', key=.12, fogColor=[.070, .072, .072], fogDensity=.0035)
    lv.mood('void', key=.11, fogColor=[.060, .065, .070], fogDensity=.0032)
    lv.mood('blind', key=.095, fogColor=[.03, .03, .03], fogDensity=.0045)
    P = {'floor': 'ConcreteFloor', 'ceil': 'PlasterRough', 'wall': 'PlasterRough', 'vault': 'PlasterRough', '*': 'PlasterRough'}
    S = {'floor': 'ConcreteFloor', 'ceil': 'ConcreteLight', 'wall': 'ConcreteLight', 'vault': 'ConcreteLight', '*': 'ConcreteLight'}
    C = {'floor': 'ConcreteFloor', 'ceil': 'ConcreteDark', 'wall': 'ConcretePanel', 'vault': 'ConcretePanel', '*': 'ConcretePanel'}
    D = {'floor': 'ConcreteFloorDark', 'ceil': 'ConcreteDark', 'wall': 'ConcreteDark', '*': 'ConcreteDark'}

    # ------------------------------------------------------------------ A: 6 x 11 x 4, a plain room with a deep double notch
    lv.group('A', 'start', (0, 0, 0, 0), 'quiet', 0, landmark=True)
    lv.start = V(-1.4, 0, -6.2, 0)
    entry(lv, -7.4, -4.6, x=-1.4, mats=P, h=2.5, a=0.95, ht=1.6)
    wA = (-3.6, 3.6)
    lv.free(box((-3, 3), (0, 4), (-5.5, 5.5), wA), P, 'A.room')
    lv.checkpoint((-1.4, 0, -4.4, 0))
    lv.landmark('A', (0, 0, 0, 0), 2)
    for k, z in enumerate((3.0, 4.1)):
        recess(lv, 'x-', -3, dict(z=(z - 0.32, z + 0.32), y=(0, 4), w=wA), 0.85, 'PlasterRough', 'LightDayLow')
    skylight(lv, (-3, -1.6), (-5.5, 1.6), wA, 4, 1.8, 'LightDaySoft', 'PlasterRough', side='x-')

    # ------------------------------------------------------------------ AB: +x, +1.2 with a bend
    lv.edge('A', 'B', 'low', 0)
    f = 1.2
    lv.free(box((2.2, 8.4), (0, 2.5), (-1.2, 1.2), (-1.7, 1.7)), P, 'AB.low')
    lv.free(box((7.0, 9.6), (0, f + 2.6), (-5.4, 1.2), (-1.7, 1.7)), P, 'AB.turn')
    stairs(lv, 'z', -1, 0.0, (7.0, 9.6), (-1.7, 1.7), 0.0, 8, rise=0.15, tread=0.30, mats='ConcreteLight', base=0.0, landing=3.2)
    lv.free(box((8.8, 20.2), (f, f + 2.4), (-5.4, -3.2), (-1.7, 1.7)), P, 'AB.high')
    recess(lv, 'z-', -5.4, dict(x=(10.2, 18.6), y=(f + 2.28, f + 2.36), w=(-1.5, 1.5)), 0.2, 'ConcreteDark', 'LightLineWarm')

    # ------------------------------------------------------------------ B: 10 x 16 x 7
    lv.group('B', 'room', (24, f, 0, 0), 'void', 1)
    wB = (-5.0, 5.0)
    lv.free(plan(bowed(19, 29, -8, 8, 'right', 3.4, 20), (f, f + 11.0), wB), {**C, 'vault': 'ConcreteWall'}, 'B.room')
    lv.free(plan(bowed(27.2, 29, -8, 8, 'right', 3.4, 20), (f + 10.9, f + 13.6), (-4.8, 4.8)), {**C, 'vault': 'ConcreteLight', 'ceil': 'LightDay', 'wall': 'ConcreteLight'}, 'B.slot', map=False)
    slab(lv, (19, 21.4), (f, f + 6.6), (2.6, 8), wB, 'ConcretePanel', map=True)
    slab(lv, (21.4, 25.0), (f + 3.6, f + 6.6), (5.4, 8), wB, 'ConcretePanel')
    slab(lv, (19, 20.6), (f + 4.4, f + 11.0), (-8, -1.0), wB, 'ConcretePanel')
    recess(lv, 'z-', -8, dict(x=(24.6, 28.4), y=(f, f + 2.6), w=(-4.4, 4.4)), 1.2, C)

    # ------------------------------------------------------------------ BC along -W
    lv.edge('B', 'C', 'low', 0)
    funnel(lv, -5.0, -8.2, (20.8, 27.4, f, f + 3.8, -4.8, 2.0), (22.9, 25.1, f, f + 2.4, -2.6, -0.4), P, 'BC.funnel')
    passage(lv, (24.0, f, -1.5, -7.6), (24.0, f, -1.5, -19.8), rect(-1.1, 1.1, 0, 2.4), 1.1, P, ext=(0.7, 1.0), name='BC.core')
    for w0 in (-10.2, -13.4, -16.6):
        recess(lv, 'x+', 25.1, dict(y=(f + 0.9, f + 1.5), z=(-2.2, -0.8), w=(w0 - 0.3, w0 + 0.3)), 0.35, 'PlasterRough', 'LightWarmSoft')

    # ------------------------------------------------------------------ C: 6 x 9 x 3.2
    lv.group('C', 'room', (24, f, 0, -24), 'low', 0)
    wC = (-28.8, -19.0)
    lv.free(box((21, 27), (f, f + 3.2), (-4.5, 4.5), wC), P, 'C.room')
    recess(lv, 'x-', 21, dict(z=(-4.0, 0.6), y=(f, f + 0.09), w=wC), 0.25, 'ConcreteDark', 'LightLineWarm')
    slab(lv, (21, 22.2), (f, f + 3.2), (2.2, 4.5), wC, 'PlasterRough', map=True)

    # ------------------------------------------------------------------ CD: +z, +1.8
    lv.edge('C', 'D', 'low', 0)
    g = 3.0
    lv.free(box((23.4, 25.8), (f, g + 2.6), (3.6, 14.8), (-25.8, -22.2)), P, 'CD.core')
    stairs(lv, 'z', 1, 6.2, (23.4, 25.8), (-25.8, -22.2), f, 12, rise=0.15, tread=0.32, mats='ConcreteLight', base=f, landing=5.2)

    # ------------------------------------------------------------------ D: a drum of 21 m under a dome with an eye, stairs like a clock hand
    lv.group('D', 'room', (24, g, 24, -24), 'void', 4)
    wD = (-30.6, -17.4)
    u = 6.0
    W = {'ceil': 'ConcreteFloor', '*': 'ConcreteLight'}
    cd = (24.0, 0, 24.0, 0)
    dome(lv, (24.0, 24.0), 10.5, g, g + 8.6, 8.0, wD, {**S, 'vault': 'ConcreteWall'}, seg=32, rings=5, name='D.drum', texel=0.7, texelW=1.5)
    lv.free(plan(disc(2.3, 26, 24.0, 24.0), (g + 15.4, g + 19.0), (-30.0, -18.0)), {'*': 'ConcreteLight', 'vault': 'ConcreteLight', 'ceil': 'LightDay'}, 'D.eye', map=False)
    arc_slab(lv, cd, 8.0, 11.4, 0, 360, (u - 0.4, u), wD, W, seg=24, name='D.gallery')
    slab(lv, (14, 34), (u - 0.4, u), (14, 34), wD, None, name='D.maponly', collide=False, light=False, map=True) if False else None
    hand = Hand(lv, cd, wD, -35.0, 8.0, -24.0)
    hand.stairs(2.4, 8.0, g, u, 1.0, W, name='D.hand')
    hand.ring(8.02, 0.13, (u - 0.02, u + 0.95), 7.35, 14, 'ConcreteLight', name='D.kerb')
    lv.solid(plan(disc(0.95, 24, 24.0, 24.0), (g - 0.02, g + 0.42), wD), 'ConcreteDark', 'D.plinth', map=True)
    lv.sphere((24.0, g + 1.2, 24.0, -24.0), 0.78, 'Chrome')
    ribs(lv, cd, EX, EZ, EW, 10.5, (14, 24, 34), (u + 0.6, u + 6.4), (-30.0, -18.0), half=0.2, depth=0.7, light='LightDaySoft', mats='ConcreteLight')
    for (t0, li) in ((150.0, 'ConcreteDark'), (-128.0, 'LightWarmSoft')):
        o = V(24.0 + 10.4 * math.cos(math.radians(t0)), u, 24.0 + 10.4 * math.sin(math.radians(t0)), -24.0)
        n = V(math.cos(math.radians(t0)), 0, math.sin(math.radians(t0)), 0)
        lv.free(Passage(o, o + n).cell(arch(1.0, 1.7, 1.0, 14), (-1.0, 2.6), (-5.8, 5.8)), {**D, 'end+': li}, 'D.niche', map=False)
    lv.checkpoint((24.6, g, 16.0, -24.0), r=2.0)
    lv.sound('vent_loop', (24, g + 13, 24, -24), 34, .5)

    # ------------------------------------------------------------------ DH, H: the false branch seen from above
    lv.edge('D', 'H', 'blind', 0)
    lv.free(box((19.4, 21.6), (g, g + 2.4), (32.4, 42.6), (-25.6, -22.4)), D, 'DH.core')
    lv.free(box((20.0, 26.4), (u, u + 2.6), (33.2, 42.4), (-25.6, -22.4)), D, 'DH.window')
    lv.group('H', 'room', (24, g, 48, -24), 'blind', 0)
    lv.free(box((17.4, 25.2), (g, u + 2.8), (41.4, 49.0), (-27.2, -20.8)), D, 'H.pocket')
    glass_rail(lv, 'x', 41.0, (20.0, 26.4), u, (-25.6, -22.4))
    skylight(lv, (17.4, 19.2), (46.6, 49.0), (-26.8, -21.2), u + 2.8, 2.6, 'LightDaySoft', 'ConcreteLight')
    recess(lv, 'x-', 19.4, dict(z=(35.2, 41.0), y=(g + 2.1, g + 2.2), w=(-25.4, -22.6)), 0.16, 'ConcreteDark', 'LightLine')
    recess(lv, 'x+', 25.2, dict(z=(42.2, 48.4), y=(g, g + 0.09), w=(-27, -21)), 0.25, 'ConcreteDark', 'LightLineWarm')

    # ------------------------------------------------------------------ DE: -x, down 2.4
    lv.edge('D', 'E', 'low', 0)
    e = 0.6
    zc = 27.4
    lv.free(box((6.6, 14.8), (e, g + 2.5), (zc - 1.2, zc + 1.2), (-25.9, -22.1)), P, 'DE.core')
    stairs(lv, 'x', 1, 7.9, (zc - 1.2, zc + 1.2), (-25.9, -22.1), e, 16, rise=0.15, tread=0.30, mats='ConcreteLight', base=e, landing=2.4)
    recess(lv, 'z+', zc + 1.2, dict(x=(8.0, 13.6), y=(g + 2.2, g + 2.28), w=(-25.7, -22.3)), 0.2, 'ConcreteDark', 'LightLine')

    # ------------------------------------------------------------------ E: 15 x 18 x 8
    lv.group('E', 'room', (0, e, 24, -24), 'quiet', 1)
    wE = (-30.0, -18.0)
    lv.free(box((-7.5, 7.5), (e, e + 8), (15, 33), wE), C, 'E.room')
    sx, sz = (-6.4, -1.2), (26.4, 32.0)
    lv.free(box(sx, (e - 10.0, e + 1.0), sz, (-29.4, -18.6)), {**C, 'floor': 'WaterDark', 'wall': 'ConcreteWall'}, 'E.well')
    lv.free(box(sx, (e + 7.0, e + 19.0), sz, (-29.4, -18.6)), {'*': 'ConcreteWall', 'wall': 'ConcreteWall', 'ceil': 'LightDay'}, 'E.sky', map=False)
    for (ax, at, rng) in (('x', sz[0] + 0.07, sx), ('x', sz[1] - 0.07, sx), ('z', sx[0] + 0.07, sz), ('z', sx[1] - 0.07, sz)):
        hwe = (-5.4, 5.4)
        P0, P1 = ((rng[0], e, at, -24), (rng[1], e, at, -24)) if ax == 'x' else ((at, e, rng[0], -24), (at, e, rng[1], -24))
        parapet(lv, P0, P1, hwe, h=0.95, th=0.14, drop=0.3, map=True)
    slab(lv, (-7.5, 7.5), (e + 5.0, e + 8), (15, 18.2), wE, 'ConcretePanel')
    window(lv, 'z-', 15, dict(x=(1.4, 6.6), y=(e + 0.9, e + 4.2), w=(-29.4, -18.6)), 1.4, 'LightDaySoft', 'ConcreteLight')
    slab(lv, (3.0, 7.5), (e, e + 0.45), (29.6, 33), wE, W)
    lv.checkpoint((4.6, e, 26.0, -24.0))

    # ------------------------------------------------------------------ EI, I: a flight that turns the corner into nothing
    lv.edge('E', 'I', 'blind', 0)
    h = 2.4
    lv.free(box((-13.8, -6.6), (e, e + 2.5), (17.4, 19.8), (-25.4, -22.6)), P, 'EI.low')
    lv.free(box((-13.8, -11.4), (e, h + 2.5), (17.4, 26.4), (-25.4, -22.6)), P, 'EI.flight')
    stairs(lv, 'z', 1, 20.2, (-13.8, -11.4), (-25.4, -22.6), e, 12, rise=0.15, tread=0.30, mats='ConcreteLight', base=e, landing=3.0)
    lv.group('I', 'room', (-24, h, 24, -24), 'blind', 0)
    lv.free(box((-20.2, -10.8), (h, h + 2.8), (25.6, 31.6), (-26.6, -21.4)), P, 'I.pocket')
    recess(lv, 'x-', -20.2, dict(z=(26.2, 31.0), y=(h + 0.8, h + 1.9), w=(-26.2, -21.8)), 0.5, 'PlasterRough', 'LightDaySoft')
    recess(lv, 'x-', -13.8, dict(z=(17.8, 23.4), y=(e + 2.2, e + 2.3), w=(-25.2, -22.8)), 0.18, 'PlasterRough', 'LightLineWarm')

    # ------------------------------------------------------------------ EF along -W, narrowing, down 0.6
    lv.edge('E', 'F', 'low', 0)
    funnel(lv, -30.0, -33.6, (-4.4, 4.2, e, e + 5.0, 18.8, 29.4), (-1.1, 1.1, e, e + 2.4, 22.6, 24.8), P, 'EF.funnel')
    pas = Passage((0, 0, 23.7, -33.0), (0, 0, 23.7, -43.6))
    lv.free(pas.cell(rect(-1.1, 1.1, 0, 3.0), (0, 10.6), 1.1), P, 'EF.core')
    lv.solid(pas.slab((-0.02, 3.0), (-1.2, 1.2), (-0.02, e), (-1.2, 1.2)), {'*': 'ConcreteLight', 'ceil': 'ConcreteFloor'}, 'EF.top')
    for i in range(3):
        lv.solid(pas.slab((3.0 + 0.32 * i, 3.0 + 0.32 * (i + 1)), (-1.2, 1.2), (-0.02, e - 0.15 * (i + 1)), (-1.2, 1.2)), {'*': 'ConcreteLight'}, 'EF.step')
    recess(lv, 'x-', -1.1, dict(y=(2.0, 2.1), z=(22.8, 24.6), w=(-42.8, -37.4)), 0.16, 'ConcreteDark', 'LightLineWarm')

    # ------------------------------------------------------------------ F: 4 x 12 x 3
    lv.group('F', 'room', (0, 0, 24, -48), 'low', 0)
    wF = (-52.0, -42.8)
    lv.free(box((-2, 2), (0, 3), (18, 30), wF), P, 'F.room')
    for k, z in enumerate((19.4, 21.4, 25.8)):
        recess(lv, 'x+', 2, dict(z=(z, z + 0.2), y=(0.0, 3.0), w=wF), 0.3, 'PlasterRough', 'LightDayLow')

    # ------------------------------------------------------------------ FG: +z
    lv.edge('F', 'G', 'low', 0)
    lv.free(box((-1.5, 0.7), (0, 2.4), (29.2, 43.8), (-49.6, -46.4)), P, 'FG.core')
    recess(lv, 'x+', 0.7, dict(z=(34.0, 34.12), y=(0.2, 2.2), w=(-49.4, -46.6)), 0.14, 'ConcreteDark', 'LightLine')
    recess(lv, 'x+', 0.7, dict(z=(34.5, 34.62), y=(0.2, 2.2), w=(-49.4, -46.6)), 0.14, 'ConcreteDark', 'LightLine')

    # ------------------------------------------------------------------ G: 9 x 10 x 6, the compass, exit
    lv.group('G', 'goal', (0, 0, 48, -48), 'quiet', 1)
    wG = (-53.0, -43.0)
    lv.free(box((-4.5, 4.5), (0, 6), (43, 53), wG), S, 'G.room')
    top_cove(lv, 'x+', 4.5, (43, 53), wG, 6, h=0.7, depth=0.6, light='LightDay')
    slab(lv, (-4.5, -2.4), (2.9, 6), (43, 48.4), wG, 'ConcreteLight')
    lv.checkpoint((0.0, 0, 44.4, -48.0))
    compass_station(lv, 'C10', (1.4, 0, 47.4, -48.0), EZ, [('A', (0, 0, 0, 0), 2)], 12, 'G.C10', mark='LightMark')
    lv.edge('G', 'X', 'low', 0)
    lv.group('X', 'exit', (0, 0, 58, -48), 'quiet', 0)
    ep = exit_passage(lv, (-2.6, 0, 52.4, -48.0), EZ, 7.2, group='X', mats=P, a=0.9, h=2.5)
    slab_gate(lv, 'G.C10', 'G', 'X', ep, 1.4, 1.8, 0.9, 2.5, 1.25, lines='LightLineWarm')

    lv.view('entry', (-1.4, 0, -5.6, 0), 8, 2)
    lv.view('void', (20.2, f, -6.8, 0), 34, 10)
    lv.view('low', (24.0, f, -3.8, -24), 4, 0)
    lv.view('hall', (24.2, g, 15.0, -24), 12, 14)
    lv.view('hand', (18.4, g, 19.4, -24), 62, 14)
    lv.view('hand2', (18.4, g, 19.4, -20), 62, 14)
    lv.view('gallery', (15.8, u, 27.0, -24), 110, 0)
    lv.view('eye', (24.0, g, 20.8, -24), 10, 62)
    lv.view('false', (23.0, u, 37.6, -24), 0, -14)
    lv.view('room', (6.4, e, 20.0, -24), -48, 6)
    lv.view('well', (-4.0, e, 25.6, -24), 0, -38)
    lv.view('corner', (-12.6, e, 18.2, -24), 0, 6)
    lv.view('narrow', (0.0, 0, 18.8, -48), 0, 0)
    lv.view('compass', (-0.6, 0, 43.8, -48), 12, -6)
    lv.go((-1.2, 0, -2.0, 0), (1.8, 0, 0.0, 0), (8.3, 0, 0.4, 0), (8.3, f, -4.3, 0), (18.4, f, -4.3, 0), (24.0, f, -1.5, -2.0), (24.0, f, -1.5, -20.6), (24.6, f, 2.0, -24), (24.6, g, 15.0, -24), (20.4, g, 18.6, -24), (17.6, g, 24.0, -24),
          (15.6, g, zc, -24), (7.4, e, zc, -24), (3.6, e, 25.0, -25.0), (0, e, 23.7, -29.6), (0, 0, 23.7, -44.0), (-0.4, 0, 28.0, -48), (-0.4, 0, 43.6, -48), (1.4, 0, 45.2, -48))
    lv.go((1.4, 0, 47.42, -48), tol=0.045)
    lv.act('compass', 'C10')
    lv.act('basis')
    lv.go((1.4, 0, 45.4, -48), (-2.6, 0, 46.2, -48), (-2.6, 0, 57.6, -48))
    lv.act('exit')
    return lv
