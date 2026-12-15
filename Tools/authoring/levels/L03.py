"""L03 Trace - galleries and a lost landmark.  Cell 20 m.  First rotation of the section (f, n)."""
from kit import *
from spec import *
from to4author import *


def build():
    lv = Level('L03', 'Trace', 20)
    lv.abilities = ['walk', 'yaw', 'visual_pitch', 'move_n', 'rotate_fn']
    lv.mood('low', key=.09, fogColor=[.03, .032, .035], fogDensity=.0035)
    lv.mood('gallery', key=.14, fogColor=[.07, .08, .09], fogDensity=.0035)
    lv.mood('warm', key=.11, fogColor=[.055, .04, .028], fogDensity=.0035, tint=[1.02, 1, .97])
    lv.mood('high', key=.15, fogColor=[.09, .10, .11], fogDensity=.003)
    lv.mood('station', key=.16, fogColor=[.02, .026, .03], fogDensity=.0035)
    C = {'floor': 'ConcreteFloor', 'ceil': 'ConcreteDark', 'wall': 'ConcreteWall', '*': 'ConcreteWall'}
    L = {'floor': 'ConcreteFloor', 'ceil': 'ConcreteLight', 'wall': 'ConcreteLight', '*': 'ConcreteLight'}
    D = {'floor': 'ConcreteFloorDark', 'ceil': 'ConcreteDark', 'wall': 'ConcreteDark', '*': 'ConcreteDark'}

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

    # ------------------------------------------------------------------ B: 12 x 14 x 8, balcony over a blind lower zone
    f = 1.8
    lv.group('B', 'room', (0, f, 20, 0), 'gallery', 2)
    wB = (-5.2, 5.2)
    lv.free(box((-6.4, 5.8), (-1.4, f + 8), (13.2, 27.0), wB), C, 'B.hall')
    W = {'ceil': 'ConcreteFloor', '*': 'ConcreteLight'}
    slab(lv, (-1.4, 5.8), (-1.4, f), (13.2, 27.0), wB, W, name='B.walk', map=True)
    slab(lv, (-6.4, -1.4), (f - 0.4, f), (23.6, 27.0), wB, {'ceil': 'MetalFloor', '*': 'MetalDark'}, name='B.balcony')
    bar_rail(lv, 'z', -1.36, (13.2, 23.6), f, wB)
    bar_rail(lv, 'x', 23.64, (-6.4, -1.4), f, wB)
    slats(lv, 'x', (-6.3, -1.5), 0.15, 0.06, dict(y=(f - 0.62, f - 0.42), z=(23.7, 26.9), w=wB))
    column(lv, 2.2, 17.2, 0.5, (f, f + 8), wB, 'ConcreteLight', map=True)
    window(lv, 'x-', -6.4, dict(z=(14.2, 21.8), y=(f + 1.2, f + 6.8), w=(-4.6, 4.6)), 1.0, 'LightDay', 'ConcreteLight', mull=4)
    top_cove(lv, 'x+', 5.8, (13.2, 27.0), wB, f + 8, light='LightDaySoft')
    recess(lv, 'z-', 13.2, dict(x=(-6.2, -1.8), y=(-1.3, -1.2), w=wB), 0.2, 'ConcreteDark', 'LightLineWarm')
    lv.checkpoint((3.6, f, 20.4, 0))
    lv.hint('rotate_fn')
    # steady luminous landmark beside which the first rotation is tried
    slab(lv, (4.1, 4.2), (f + 0.1, f + 2.7), (24.6, 24.7), (-3.4, 3.4), 'LightLineCold', collide=False)
    slab(lv, (1.0, 1.1), (f + 0.1, f + 2.7), (24.6, 24.7), (-3.4, 0.1), 'LightLineCold', collide=False)
    lv.sound('vent_loop', (0, f + 7, 20, 0), 24, .5)

    # ------------------------------------------------------------------ BG and G: low pocket, safe dead end
    lv.edge('B', 'G', 'low', 0)
    lv.free(box((-4.6, -2.8), (f, f + 2.3), (26.2, 33.6), (-1.6, 1.6)), D, 'BG.core')
    lv.group('G', 'room', (0, f, 40, 0), 'low', 0)
    lv.free(box((-6.0, -1.4), (f, f + 2.4), (32.8, 38.2), (-2.4, 2.4)), D, 'G.pocket')
    recess(lv, 'z+', 38.2, dict(x=(-5.6, -1.8), y=(f + 0.9, f + 1.0), w=(-2.4, 2.4)), 0.15, 'ConcreteDark', 'LightLineWarm')

    # ------------------------------------------------------------------ BC along +W
    lv.edge('B', 'C', 'warm', 0)
    funnel(lv, 5.2, 9.2, (-0.6, 5.6, f, f + 5.6, 15.4, 26.4), (1.4, 4.6, f, f + 3.0, 19.4, 22.8), C, 'BC.funnel')
    p = passage(lv, (3.0, f, 21.1, 8.6), (3.0, f, 21.1, 15.6), rect(-1.6, 1.6, 0, 3.0), 1.7, L, ext=(0.7, 1.0), name='BC.core')
    for t in (1.6, 3.6, 5.6):
        recess(lv, 'x-', 1.4, dict(y=(f + 0.15, f + 2.85), z=(19.6, 22.6), w=(8.6 + t - 0.35, 8.6 + t + 0.35)), 0.45, 'ConcreteLight', 'LightAmber')

    # ------------------------------------------------------------------ C: 6 x 12 x 4, three strips of light
    lv.group('C', 'room', (0, f, 20, 20), 'warm', 0)
    wC = (14.8, 25.2)
    lv.free(box((0.2, 6.2), (f, f + 4), (14.6, 26.4), wC), L, 'C.room')
    for z in (16.4, 18.0, 19.6):
        recess(lv, 'x-', 0.2, dict(z=(z - 0.09, z + 0.09), y=(f + 0.0, f + 4.0), w=wC), 0.3, 'ConcreteDark', 'LightWarm')
    slab(lv, (0.2, 3.2), (f + 2.6, f + 4), (22.8, 26.4), wC, 'ConcretePanel')

    # ------------------------------------------------------------------ CD, D: 18 x 15 x 10, flight around an asymmetric column
    lv.edge('C', 'D', 'warm', 0)
    lv.free(box((5.4, 12.2), (f, f + 2.7), (23.2, 25.4), (18.0, 22.0)), L, 'CD.core')
    recess(lv, 'y+', f + 2.7, dict(x=(6.6, 10.8), z=(23.3, 23.42), w=(18.2, 21.8)), 0.12, 'ConcreteDark', 'LightWarm')
    lv.group('D', 'room', (20, 0, 20, 20), 'high', 2)
    wD = (13.4, 26.6)
    lv.free(box((11.2, 29.2), (0, 10), (12.4, 27.4), wD), C, 'D.hall')
    slab(lv, (11.2, 14.4), (0, f), (21.4, 27.4), wD, W, name='D.landing', map=True)
    col = [(16.4, 19.2), (19.2, 18.2), (21.0, 19.6), (20.4, 22.0), (17.4, 22.4)]
    lv.solid(plan(poly(col), (0, 10), wD), {'*': 'ConcretePanel'}, 'D.column', map=True)
    stairs(lv, 'x', -1, 14.4 + 0.3 * 5, (24.2, 26.6), wD, 0.9, 5, rise=0.15, tread=0.30, mats='ConcreteLight', base=0.0)
    slab(lv, (15.9, 18.3), (0, 0.9), (24.2, 26.6), wD, W)
    stairs(lv, 'z', 1, 24.2 - 0.3 * 5, (15.9, 18.3), wD, 0.0, 5, rise=0.15, tread=0.30, mats='ConcreteLight', base=0.0)
    glass_rail(lv, 'z', 14.36, (21.4, 24.2), f, wD)
    glass_rail(lv, 'x', 21.44, (11.2, 14.4), f, wD)
    glass_rail(lv, 'z', 18.26, (24.2, 26.6), 0.9, wD, h=0.9)
    skylight(lv, (22.4, 29.2), (12.4, 15.4), wD, 10, 4.4, 'LightDay', 'ConcreteLight', side='x+')
    floor_cove(lv, 'x+', 29.2, (13.0, 27.0), wD, light='LightLine')
    lv.checkpoint((17.0, 0, 20.6 - 4.4, 20))

    # ------------------------------------------------------------------ DH, H: under the gallery, back towards W = 0
    lv.edge('D', 'H', 'low', 0)
    passage(lv, (25.8, 0, 15.2, 14.2), (25.8, 0, 15.2, 7.6), rect(-1.2, 1.2, 0, 2.6), 1.3, D, ext=(1.0, 0.9), name='DH.core')
    for w0 in (12.2, 10.2):
        recess(lv, 'x+', 27.0, dict(y=(0.2, 2.4), z=(15.1, 15.2), w=(w0 - 0.4, w0 + 0.4)), 0.12, 'ConcreteDark', 'LightLineCold')
        recess(lv, 'x+', 27.0, dict(y=(0.2, 2.4), z=(15.5, 15.6), w=(w0 - 0.4, w0 + 0.4)), 0.12, 'ConcreteDark', 'LightLineCold')
    lv.group('H', 'room', (20, 0, 20, 4), 'low', 0)
    lv.free(box((23.2, 28.4), (0, 2.8), (12.8, 17.6), (2.0, 8.4)), D, 'H.pocket')
    recess(lv, 'x-', 23.2, dict(z=(13.2, 17.2), y=(0.0, 0.08), w=(2, 8.4)), 0.2, 'ConcreteDark', 'LightLineCold')

    # ------------------------------------------------------------------ DE and E: 9 x 11 x 6, floor +0.9
    lv.edge('D', 'E', 'high', 0)
    g = 0.9
    lv.free(box((21.6, 23.8), (0, 3.6), (26.6, 35.6), (18.0, 22.0)), C, 'DE.core')
    stairs(lv, 'z', 1, 29.2, (21.6, 23.8), (18.0, 22.0), 0.0, 6, rise=0.15, tread=0.30, mats='ConcreteLight', base=0.0, landing=4.6)
    recess(lv, 'x-', 21.6, dict(z=(27.6, 33.0), y=(2.9, 3.0), w=(18.2, 21.8)), 0.15, 'ConcreteDark', 'LightLine')
    lv.group('E', 'room', (20, g, 40, 20), 'gallery', 1)
    wE = (14.6, 25.4)
    lv.free(box((15.6, 24.6), (g, g + 6), (34.4, 45.6), wE), C, 'E.room')
    for k, z in enumerate((36.0, 37.6, 39.2)):
        recess(lv, 'x-', 15.6, dict(z=(z - 0.09, z + 0.09), y=(g, g + 6), w=wE), 0.3, 'ConcreteDark', 'LightCold')
    slab(lv, (15.6, 18.4), (g + 2.7, g + 6), (41.4, 45.6), wE, 'ConcretePanel')
    window(lv, 'z+', 45.6, dict(x=(19.4, 23.8), y=(g + 3.4, g + 5.6), w=(15.6, 24.6)), 0.8, 'LightDay', 'ConcreteLight')

    # ------------------------------------------------------------------ EF along +W
    lv.edge('E', 'F', 'station', 0)
    funnel(lv, 25.4, 29.0, (17.0, 24.2, g, g + 4.6, 35.4, 44.0), (19.0, 21.8, g, g + 2.8, 38.2, 41.4), C, 'EF.funnel')
    passage(lv, (20.4, g, 39.8, 28.4), (20.4, g, 39.8, 34.6), rect(-1.4, 1.4, 0, 2.8), 1.6, D, ext=(0.7, 1.0), name='EF.core')
    for w0 in (30.2, 32.4):
        recess(lv, 'y-', g, dict(x=(19.1, 19.18), z=(38.4, 41.2), w=(w0 - 0.5, w0 + 0.5)), 0.1, 'ConcreteDark', 'LightLineCold')

    # ------------------------------------------------------------------ F: 7 x 9 x 5, frame, pocket, compass
    lv.group('F', 'goal', (20, g, 40, 40), 'station', 1)
    wF = (34.0, 47.0)
    lv.free(box((16.4, 23.8), (g, g + 5), (35.2, 46.4), wF), D, 'F.room')
    top_cove(lv, 'x-', 16.4, (35.2, 46.4), wF, g + 5, h=0.5, depth=0.45, light='LightDaySoft')
    recess(lv, 'z-', 35.2, dict(x=(16.6, 23.6), y=(g, g + 0.08), w=wF), 0.2, 'ConcreteDark', 'LightLineCold')
    frame_station(lv, 'F03', (20.2, g, 37.6, 38.4), EZ, FRAMES['F03'], 'G.F03')
    lv.edge('F', 'P', 'station', 0)
    q = passage(lv, (20.2, g, 46.4, 41.0), (20.2, g, 50.6, 41.0), rect(-0.95, 0.95, 0, 2.5), 1.4, D, ext=(0.85, 0.85), name='FP.core')
    slab_gate(lv, 'G.F03', 'F', 'P', q, 1.0, 1.4, 0.95, 2.5, 1.4)
    lv.group('P', 'room', (20, g, 52, 41), 'station', 0)
    lv.free(box((17.6, 22.8), (g, g + 3.4), (50.0, 55.4), (38.6, 43.4)), D, 'P.pocket')
    recess(lv, 'y+', g + 3.4, dict(x=(17.8, 18.2), z=(50.2, 55.2), w=(38.6, 43.4)), 0.3, 'ConcreteLight', 'LightDaySoft')
    compass_station(lv, 'C03', (20.2, g, 52.4, 41.0), EZ, [('A', (0, 0, 0, 0), 2)], 20, 'G.C03', mark='LightCold')
    lv.group('X', 'exit', (20, g, 56, 41), 'high', 0)
    e = exit_passage(lv, (18.5, g, 54.6, 41.0), EZ, 6.0, group='X', mats=L, a=0.8, h=2.5)
    slab_gate(lv, 'G.C03', 'P', 'X', e, 1.4, 1.8, 0.8, 2.5, 1.25)
    lv.link('P', 'X')

    lv.view('entry', (0, 0, -3.0, 0), 0, 4)
    lv.view('reveal', (0.2, f, 14.6, 0), -24, 2)
    lv.view('turned', (3.4, f, 19.6, 0), 0, 4, turns=[('fn', 45)])
    lv.view('strips', (4.6, f, 24.6, 20), -150, 2)
    lv.view('high', (13.0, f, 24.4, 20), 118, 2)
    lv.view('column', (26.6, 0, 22.6, 20), -86, 8)
    lv.view('second', (22.6, g, 35.0, 20), -32, 4)
    lv.view('station', (20.2, g, 35.9, 38.4), 0, -8)
    lv.view('compass', (19.0, g, 50.6, 41), 14, -12)
    lv.view('dock0', (20.2, g, 37.62, 38.4), 0, 0)
    lv.view('dock1', (20.2, g, 37.62, 38.4), 0, 0, turns=[('fn', 30)])
    lv.view('dock2', (20.2, g, 37.62, 38.4), 0, 0, turns=[('fn', 45)])
    lv.go((0, 0, 2, 0), (0, f, 12.8, 0), (3.0, f, 15.0, 0), (3.2, f, 20.8, 0), (3.0, f, 21.0, 19.8), (4.8, f, 24.3, 20), (13.4, f, 24.9, 20), (13.6, f, 25.4, 20), (17.1, 0.9, 25.4, 20),
          (17.1, 0, 21.0 - 5.2, 20), (22.7, 0, 16.4, 20), (22.7, 0, 26, 20), (22.7, g, 36, 20), (20.4, g, 39.8, 20), (20.4, g, 39.8, 36.4), (18.4, g, 36.4, 37.4), (20.2, g, 36.0, 38.4))
    lv.go((20.2, g, 37.62, 38.4), tol=0.045)
    lv.act('frame', 'F03')
    lv.act('basis')
    lv.go((20.2, g, 35.9, 38.4), (17.8, g, 36.0, 38.6), (17.8, g, 43.6, 41.0), (20.2, g, 44.8, 41.0), (20.2, g, 51.0, 41.0))
    lv.go((20.2, g, 52.42, 41.0), tol=0.045)
    lv.act('compass', 'C03')
    lv.act('basis')
    lv.go((20.2, g, 50.8, 41.0), (18.5, g, 50.9, 41.0), (18.5, g, 55.0, 41.0))
    lv.act('exit')
    return lv
