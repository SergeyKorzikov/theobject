"""L03 Trace - galleries and a lost landmark.  Cell 20 m.  First rotation of the section (f, n).
The way from B to C is one long curve in the plane (z, w): it ends at the same x, y, z where it began, in another room."""
from kit2 import *
from spec import *


def build():
    lv = Level('L03', 'Trace', 20)
    lv.abilities = ['walk', 'yaw', 'visual_pitch', 'move_n', 'rotate_fn']
    lv.mood('low', key=.09, fogColor=[.03, .032, .035], fogDensity=.0035)
    lv.mood('gallery', key=.18, fogColor=[.07, .08, .09], fogDensity=.0045)
    lv.mood('warm', key=.11, fogColor=[.055, .04, .028], fogDensity=.0040, tint=[1.02, 1, .97])
    lv.mood('high', key=.15, fogColor=[.09, .10, .11], fogDensity=.0035)
    lv.mood('station', key=.16, fogColor=[.02, .026, .03], fogDensity=.0035)
    C = {'floor': 'ConcreteFloor', 'ceil': 'ConcreteDark', 'wall': 'ConcreteWall', 'vault': 'ConcreteWall', '*': 'ConcreteWall'}
    L = {'floor': 'ConcreteFloor', 'ceil': 'ConcreteLight', 'wall': 'ConcreteLight', 'vault': 'ConcreteLight', '*': 'ConcreteLight'}
    D = {'floor': 'ConcreteFloorDark', 'ceil': 'ConcreteDark', 'wall': 'ConcreteDark', 'vault': 'ConcreteDark', '*': 'ConcreteDark'}
    W = {'ceil': 'ConcreteFloor', '*': 'ConcreteLight'}

    # ------------------------------------------------------------------ A: 5 x 8 x 4, the ring with a double notch
    lv.group('A', 'start', (0, 0, 0, 0), 'low', 0, landmark=True)
    lv.start = V(0, 0, -3.4, 0)
    entry(lv, -4.8, -2.6, mats=C, h=2.7, a=1.0, ht=1.8)
    wA = (-3.4, 3.4)
    lv.free(box((-2.5, 2.5), (0, 4), (-3.4, 4.6), wA), L, 'A.room')
    lv.checkpoint((0, 0, -2.8, 0))
    lv.landmark('A', (0, 0, 0, 0), 2)
    # anchor: luminous portal one walks through, two notches on its lintel
    for x0, x1 in ((-1.55, -1.25), (1.25, 1.55)):
        slab(lv, (x0, x1), (0, 2.9), (-0.16, 0.16), wA, 'MetalDark')
    slab(lv, (-1.55, 1.55), (2.9, 3.2), (-0.16, 0.16), wA, 'MetalDark')
    for x in (-0.16, 0.16):
        slab(lv, (x - 0.045, x + 0.045), (2.94, 3.16), (-0.19, 0.19), wA, 'LightMark', collide=False, light=True)
    for x in (-1.235, 1.235):
        slab(lv, (x - 0.02, x + 0.02), (0.05, 2.86), (-0.03, 0.03), wA, 'LightLineCold', collide=False)
    slats(lv, 'z', (-3.3, 4.5), 0.16, 0.06, dict(y=(3.55, 3.75), x=(-2.5, 2.5), w=wA))
    recess(lv, 'y+', 4.0, dict(x=(1.5, 2.3), z=(-3.2, 4.4), w=wA), 0.4, 'ConcreteLight', 'LightDaySoft')

    # ------------------------------------------------------------------ AB: long lattice, flight +1.8
    lv.edge('A', 'B', 'low', 0)
    lv.free(box((-1.1, 1.1), (0, 2.9), (3.8, 9.4), (-1.8, 1.8)), C, 'AB.low')
    lv.free(box((-1.1, 1.1), (0, 4.7), (8.2, 14.0), (-1.8, 1.8)), C, 'AB.high')
    stairs(lv, 'z', 1, 8.6, (-1.1, 1.1), (-1.8, 1.8), 0.0, 12, rise=0.15, tread=0.30, mats='ConcreteLight', base=0.0, landing=1.6)
    window(lv, 'x-', -1.1, dict(z=(4.6, 8.2), y=(0.0, 2.4), w=(-1.8, 1.8)), 1.0, 'LightDaySoft', 'ConcreteLight')
    slats(lv, 'z', (4.6, 8.2), 0.13, 0.05, dict(y=(0, 2.4), x=(-1.16, -1.08), w=(-1.8, 1.8)))

    # ------------------------------------------------------------------ B: 16 x 15 x 17, a walk along a hall whose floor lies 5.4 m below
    f = 1.8
    lo = f - 5.4
    lv.group('B', 'room', (0, f, 20, 0), 'gallery', 2)
    wB = (-5.2, 5.2)
    lv.free(elevation(quarter(-10.4, 5.8, lo, f + 11.5, 9.0, 'left', 14), 'z', (13.2, 28.0), wB), C, 'B.hall', texel=0.6)
    slab(lv, (-1.4, 5.8), (f - 0.6, f), (13.2, 28.0), wB, W, name='B.walk', map=True)
    slab(lv, (-10.4, -1.4), (f - 0.5, f), (24.0, 28.0), wB, W, name='B.balcony', map=True)
    # the lower floor is reached by a flight that passes under the walk
    flight(lv, (-9.3, lo, 13.8, 0), (-9.3, f, 24.0, 0), 1.1, wB, name='B.down', soffit=0.32)
    parapet(lv, (-8.2, lo, 13.8, 0), (-8.2, f, 24.0, 0), wB, off=-0.07)
    bar_rail(lv, 'z', -1.36, (13.2, 24.0), f, wB, pitch=0.19)
    parapet(lv, (-8.2, f, 24.07, 0), (-1.4, f, 24.07, 0), wB)
    for (x, z) in ((2.2, 17.2), (2.2, 24.6), (-4.6, 26.0)):
        column(lv, x, z, 0.5, (lo, f + 11.5), wB, 'ConcreteLight', map=True)
    for (z, a, s) in ((16.4, 1.5, 1.6), (21.2, 1.5, 1.6)):
        blind_arch(lv, 'x+', 5.8, z, a, s, lo, (-4.4, 4.4), 3.6, D, 14, back='LightWarmSoft')
    window(lv, 'x-', -10.4, dict(z=(16.0, 20.4), y=(lo + 6.2, lo + 8.0), w=(-4.6, 4.6)), 1.0, 'LightDay', 'ConcreteLight')
    skylight(lv, (2.8, 5.8), (14.0, 27.4), wB, f + 11.5, 4.0, 'LightDay', 'ConcreteLight', side='x-')
    recess(lv, 'z-', 13.2, dict(x=(-7.6, -2.0), y=(lo, lo + 0.1), w=wB), 0.3, 'ConcreteDark', 'LightLineWarm')
    lv.checkpoint((3.8, f, 20.4, 0))
    lv.hint('rotate_fn')
    # steady luminous landmark beside which the first rotation is tried
    slab(lv, (5.2, 5.3), (f + 0.1, f + 2.7), (22.6, 22.7), (-3.4, 3.4), 'LightLineCold', collide=False)
    slab(lv, (5.2, 5.3), (f + 0.1, f + 2.7), (21.0, 21.1), (-3.4, 0.1), 'LightLineCold', collide=False)
    lv.sound('vent_loop', (0, f + 10, 20, 0), 28, .5)

    # ------------------------------------------------------------------ BG and G: low pocket, safe dead end
    lv.edge('B', 'G', 'low', 0)
    lv.free(box((-4.0, -2.2), (f, f + 2.3), (27.2, 33.6), (-1.6, 1.6)), D, 'BG.core')
    lv.group('G', 'room', (0, f, 40, 0), 'low', 0)
    lv.free(box((-6.0, -0.4), (f, f + 2.4), (32.8, 38.2), (-2.4, 2.4)), D, 'G.pocket')
    recess(lv, 'z+', 38.2, dict(x=(-5.6, -0.8), y=(f + 0.9, f + 1.0), w=(-2.4, 2.4)), 0.15, 'ConcreteDark', 'LightLineWarm')

    # ------------------------------------------------------------------ BC: half a circle of radius 10 m in (z, w)
    lv.edge('B', 'C', 'warm', 0)
    cb = V(3.6, f, 29.0, 10.0)
    M = {'floor': 'ConcreteFloor', 'ceil': 'ConcreteLight', 'wall': 'ConcreteLight', 'vault': 'ConcreteLight', '*': 'ConcreteLight'}
    at = bend(lv, cb, -EW, EZ, EX, 8.4, 11.6, 0, 180, (f, f + 3.6), (-1.5, 1.5), M, seg=16, name='BC.curve')
    lv.free(box((2.1, 5.1), (f, f + 3.6), (27.0, 29.8), (-1.5, 1.5)), M, 'BC.in')
    lv.free(box((2.1, 5.1), (f, f + 3.6), (25.4, 29.8), (18.5, 21.5)), M, 'BC.out')
    ribs(lv, cb, -EW, EZ, EX, 11.6, [12 + 13 * i for i in range(13)], (f + 0.2, f + 3.4), (-1.4, 1.4), half=0.10, light='LightAmber')

    # ------------------------------------------------------------------ C: 7 x 12 x 6 with a swollen wall, three strips of light
    lv.group('C', 'room', (0, f, 20, 20), 'warm', 0)
    wC = (14.8, 25.2)
    lv.free(plan(bowed(0.6, 6.2, 14.6, 26.4, 'left', 1.4, 18), (f, f + 6.0), wC), L, 'C.room')
    for z in (17.2, 18.6, 20.0):
        recess(lv, 'x+', 6.2, dict(z=(z - 0.09, z + 0.09), y=(f, f + 6.0), w=wC), 0.3, 'ConcreteDark', 'LightWarm')
    slab(lv, (-0.8, 2.6), (f + 3.0, f + 6), (14.6, 18.2), wC, 'ConcretePanel')

    # ------------------------------------------------------------------ CD, D: 20 x 18 x 16, stairs wound around a drum
    lv.edge('C', 'D', 'warm', 0)
    lv.free(box((5.4, 12.2), (f, f + 2.5), (23.2, 25.4), (18.0, 22.0)), L, 'CD.core')
    recess(lv, 'y+', f + 2.5, dict(x=(6.8, 10.8), z=(23.3, 23.42), w=(18.2, 21.8)), 0.12, 'ConcreteDark', 'LightWarm')
    lv.group('D', 'room', (20, 0, 20, 20), 'high', 4)
    wD = (13.4, 26.6)
    hD = (-6.6, 6.6)
    T = 16.0
    lv.free(box((11.2, 31.0), (0, T), (9.4, 27.4), wD), C, 'D.hall', texel=0.7, texelW=1.8)
    slab(lv, (11.2, 14.4), (0, f), (21.4, 27.4), wD, W, name='D.landing', map=True)
    dx, dz, dr = 21.6, 17.2, 2.1
    column(lv, dx, dz, dr, (0, T), wD, 'ConcretePanel', seg=28, name='D.drum', map=True)
    u = 6.6
    wind(lv, dx, dz, dr, dr + 1.75, 0.0, u, 60, 250, wD, name='D.wind', soffit=0.34)
    # the stairs end on a bridge to a balcony that looks back over the hall
    slab(lv, (21.8, 31.0), (u - 0.6, u), (11.4, 13.5), wD, W, name='D.bridge', map=True)
    slab(lv, (27.6, 31.0), (u - 0.6, u), (9.4, 24.0), wD, W, name='D.balcony', map=True)
    parapet(lv, (21.87, u, 11.4, 20), (21.87, u, 13.4, 20), hD)
    parapet(lv, (21.8, u, 11.47, 20), (27.6, u, 11.47, 20), hD)
    parapet(lv, (23.6, u, 13.43, 20), (27.6, u, 13.43, 20), hD)
    parapet(lv, (27.67, u, 13.4, 20), (27.67, u, 24.0, 20), hD)
    parapet(lv, (27.6, u, 23.93, 20), (31.0, u, 23.93, 20), hD)
    parapet(lv, (27.67, u, 9.4, 20), (27.67, u, 11.5, 20), hD)
    stairs(lv, 'x', -1, 14.4 + 0.3 * 5, (24.2, 26.6), wD, 0.9, 5, rise=0.15, tread=0.30, mats='ConcreteLight', base=0.0)
    slab(lv, (15.9, 18.3), (0, 0.9), (24.2, 26.6), wD, W)
    slab(lv, (11.2, 18.3), (0, f + 1.2), (26.6, 27.4), wD, 'ConcretePanel')
    stairs(lv, 'z', 1, 24.2 - 0.3 * 5, (15.9, 18.3), wD, 0.0, 5, rise=0.15, tread=0.30, mats='ConcreteLight', base=0.0)
    parapet(lv, (14.33, f, 21.4, 20), (14.33, f, 24.2, 20), hD)
    parapet(lv, (11.2, f, 21.47, 20), (14.4, f, 21.47, 20), hD)
    parapet(lv, (18.23, 0.9, 24.2, 20), (18.23, 0.9, 26.6, 20), hD, h=0.9)
    lv.free(plan(disc(3.2, 28, 15.6, 14.4), (T - 0.02, T + 6.0), (14.4, 25.6)), {'*': 'ConcreteLight', 'wall': 'ConcreteLight', 'vault': 'ConcreteLight', 'ceil': 'LightDay'}, 'D.oculus', map=False)
    window(lv, 'z-', 9.4, dict(x=(28.4, 30.4), y=(u + 1.0, u + 7.4), w=(14.6, 25.4)), 1.4, 'LightDay', 'ConcreteLight')
    floor_cove(lv, 'x+', 31.0, (18.0, 27.0), wD, light='LightLine')
    lv.checkpoint((17.0, 0, 21.4, 20))

    # ------------------------------------------------------------------ DH, H: under the balcony, back towards W = 0
    lv.edge('D', 'H', 'low', 0)
    passage(lv, (25.8, 0, 11.4, 14.2), (25.8, 0, 11.4, 7.6), rect(-1.2, 1.2, 0, 2.6), 1.3, D, ext=(1.0, 0.9), name='DH.core')
    for w0 in (12.2, 10.2):
        recess(lv, 'x+', 27.0, dict(y=(0.2, 2.4), z=(11.3, 11.5), w=(w0 - 0.4, w0 + 0.4)), 0.12, 'ConcreteDark', 'LightLineCold')
    lv.group('H', 'room', (20, 0, 20, 4), 'low', 0)
    lv.free(box((23.2, 28.4), (0, 2.8), (9.0, 13.8), (2.0, 8.4)), D, 'H.pocket')
    recess(lv, 'x-', 23.2, dict(z=(9.4, 13.4), y=(0.0, 0.08), w=(2, 8.4)), 0.2, 'ConcreteDark', 'LightLineCold')

    # ------------------------------------------------------------------ DE and E: a pointed nave on +0.9
    lv.edge('D', 'E', 'high', 0)
    g = 0.9
    lv.free(box((21.6, 23.8), (0, 3.4), (26.6, 35.6), (18.0, 22.0)), C, 'DE.core')
    stairs(lv, 'z', 1, 29.2, (21.6, 23.8), (18.0, 22.0), 0.0, 6, rise=0.15, tread=0.30, mats='ConcreteLight', base=0.0, landing=4.6)
    recess(lv, 'x-', 21.6, dict(z=(27.6, 33.0), y=(2.7, 2.8), w=(18.2, 21.8)), 0.15, 'ConcreteDark', 'LightLine')
    lv.group('E', 'room', (20, g, 40, 20), 'gallery', 2)
    wE = (14.6, 25.4)
    lv.free(elevation(pointed(5.0, 3.4, 7.6, 8, cx=20.4, y0=g), 'z', (34.4, 46.6), wE), {**C, 'vault': 'ConcreteLight'}, 'E.nave', texel=0.6)
    for z in (36.4, 39.4, 42.4):       # ribs cut the vault, light stands behind them
        lv.free(elevation(pointed(5.5, 3.4, 8.2, 8, cx=20.4, y0=g), 'z', (z - 0.16, z + 0.16), wE), {'*': 'LightCold', 'vault': 'LightCold', 'floor': 'ConcreteFloor', 'wall': 'ConcreteDark'}, None, map=False)
    window(lv, 'z+', 46.6, dict(x=(19.2, 21.6), y=(g + 3.6, g + 8.0), w=(15.6, 24.6)), 1.2, 'LightDay', 'ConcreteLight')

    # ------------------------------------------------------------------ EF along +W
    lv.edge('E', 'F', 'station', 0)
    funnel(lv, 25.4, 29.0, (17.0, 24.0, g, g + 4.6, 35.4, 44.0), (19.0, 21.8, g, g + 2.9, 38.2, 41.4), C, 'EF.funnel')
    passage(lv, (20.4, g, 39.8, 28.4), (20.4, g, 39.8, 34.6), pointed(1.4, 1.4, 1.5, 6), 1.6, D, ext=(0.7, 1.0), name='EF.core')
    for w0 in (30.2, 32.4):
        recess(lv, 'y-', g, dict(x=(19.1, 19.18), z=(38.4, 41.2), w=(w0 - 0.5, w0 + 0.5)), 0.1, 'ConcreteDark', 'LightLineCold')

    # ------------------------------------------------------------------ F: 7 x 11 x 9, frame, pocket, compass
    lv.group('F', 'goal', (20, g, 40, 40), 'station', 1)
    wF = (34.0, 47.0)
    lv.free(box((16.4, 23.8), (g, g + 9), (35.2, 46.4), wF), D, 'F.room')
    slab(lv, (16.4, 18.6), (g + 4.4, g + 9), (40.6, 46.4), wF, 'ConcretePanel')
    skylight(lv, (19.0, 23.8), (35.2, 37.0), wF, g + 9, 3.0, 'LightDaySoft', 'ConcreteLight', side='z-')
    recess(lv, 'z-', 35.2, dict(x=(16.6, 23.6), y=(g, g + 0.08), w=wF), 0.2, 'ConcreteDark', 'LightLineCold')
    frame_station(lv, 'F03', (20.2, g, 37.6, 38.4), EZ, FRAMES['F03'], 'G.F03')
    lv.edge('F', 'P', 'station', 0)
    q = passage(lv, (20.2, g, 46.4, 41.0), (20.2, g, 50.6, 41.0), rect(-0.95, 0.95, 0, 2.5), 1.4, D, ext=(0.85, 0.85), name='FP.core')
    slab_gate(lv, 'G.F03', 'F', 'P', q, 1.0, 1.4, 0.95, 2.5, 1.4)
    lv.group('P', 'room', (20, g, 52, 41), 'station', 0)
    lv.free(elevation(quarter(17.6, 22.8, g, g + 4.6, 3.4, 'left', 10), 'z', (50.0, 55.4), (38.6, 43.4)), D, 'P.pocket')
    recess(lv, 'y+', g + 4.6, dict(x=(22.2, 22.8), z=(50.2, 55.2), w=(38.6, 43.4)), 0.5, 'ConcreteLight', 'LightDaySoft')
    compass_station(lv, 'C03', (20.2, g, 52.4, 41.0), EZ, [('A', (0, 0, 0, 0), 2)], 20, 'G.C03', mark='LightCold')
    lv.group('X', 'exit', (20, g, 56, 41), 'high', 0)
    e = exit_passage(lv, (18.6, g, 54.6, 41.0), EZ, 6.0, group='X', mats=L, a=0.8, h=2.5)
    slab_gate(lv, 'G.C03', 'P', 'X', e, 1.4, 1.8, 0.8, 2.5, 1.25)
    lv.link('P', 'X')

    lv.view('entry', (0, 0, -3.0, 0), 0, 4)
    lv.view('reveal', (0.2, f, 13.8, 0), -30, 2)
    lv.view('lower', (-3.0, lo, 15.0, 0), 20, 16)
    lv.view('turned', (3.6, f, 20.0, 0), 0, 4, turns=[('fn', 30)])
    lv.view('curve', at(52), 0, 0, turns=[('fn', 52)])
    lv.view('strips', (1.6, f, 24.8, 20), 158, 4)
    lv.view('high', (13.0, f, 24.4, 20), 122, 4)
    lv.view('drum', (27.6, 0, 24.6, 20), -138, 18)
    lv.view('balcony', (29.6, u, 21.0, 20), -128, -16)
    lv.view('second', (22.6, g, 35.0, 20), -10, 14)
    lv.view('station', (20.2, g, 35.9, 38.4), 0, -8)
    lv.view('compass', (19.0, g, 50.6, 41), 14, -12)
    lv.go((0, 0, 2, 0), (0, f, 12.8, 0), (3.6, f, 15.4, 0), (4.0, f, 20.8, 0), (3.6, f, 28.6, 0))
    for a in range(10, 180, 10):
        lv.go(at(a))
    lv.go((3.6, f, 27.0, 20), (4.2, f, 24.3, 20), (13.4, f, 24.9, 20), (13.6, f, 25.4, 20), (17.1, 0.9, 25.4, 20), (17.1, 0, 21.6, 20), (19.0, 0, 22.6, 20), (22.7, 0, 24.0, 20),
          (22.7, 0, 26, 20), (22.7, g, 36, 20), (20.4, g, 39.8, 20), (20.4, g, 39.8, 36.4), (18.4, g, 36.4, 37.4), (20.2, g, 36.0, 38.4))
    lv.go((20.2, g, 37.62, 38.4), tol=0.045)
    lv.act('frame', 'F03')
    lv.act('basis')
    lv.go((20.2, g, 35.9, 38.4), (17.8, g, 36.0, 38.6), (17.8, g, 43.6, 41.0), (20.2, g, 44.8, 41.0), (20.2, g, 51.0, 41.0))
    lv.go((20.2, g, 52.42, 41.0), tol=0.045)
    lv.act('compass', 'C03')
    lv.act('basis')
    lv.go((20.2, g, 50.8, 41.0), (18.6, g, 50.9, 41.0), (18.6, g, 55.0, 41.0))
    lv.act('exit')
    return lv
