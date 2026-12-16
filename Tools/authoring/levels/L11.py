"""L11 Section - the white complex.  Cell about 44 m.  Diagonals (-x +w) and (+x +z +w), frame F11, compass C then A.
Sections of simple four dimensional bodies: a floor that sinks in steps along W, a stepped hyper-cone, and an atrium whose
storeys are cut by a ball of R4: the round void opens and closes like an iris."""
from kit2 import *
from spec import *


def build():
    lv = Level('L11', 'Section', 44)
    lv.abilities = ['walk', 'yaw', 'visual_pitch', 'move_n', 'rotate_fn', 'rotate_rn']
    lv.mood('white', key=.17, fogColor=[.20, .21, .215], fogDensity=.0028, tint=[1, 1, .995], bloom=.9)
    lv.mood('tight', key=.16, fogColor=[.15, .155, .16], fogDensity=.0035)
    lv.mood('atrium', key=.15, fogColor=[.23, .24, .245], fogDensity=.0024, bloom=.9)
    lv.mood('station', key=.15, fogColor=[.09, .10, .11], fogDensity=.0032)
    W = {'floor': 'WhiteFloor', 'ceil': 'WhiteMatte', 'wall': 'WhiteMatte', 'vault': 'WhiteMatte', '*': 'WhiteMatte'}
    P = {'floor': 'WhiteFloor', 'ceil': 'WhiteMatte', 'wall': 'WhitePlaster', 'vault': 'WhitePlaster', '*': 'WhitePlaster'}
    G = {'floor': 'ConcreteFloor', 'ceil': 'WhiteMatte', 'wall': 'ConcreteLight', '*': 'ConcreteLight'}
    T = {'ceil': 'WhiteFloor', '*': 'WhiteMatte'}
    f = 2.4

    # ------------------------------------------------------------------ A: 4 x 14 x 4
    lv.group('A', 'start', (0, 0, 0, 0), 'tight', 0, landmark=True)
    lv.start = V(0, 0, -8.0, 0)
    entry(lv, -9.4, -6.2, mats=W, h=2.7, a=1.0, ht=1.6)
    wA = (-3.0, 3.0)
    lv.free(box((-2, 2), (0, 4), (-7, 7), wA), W, 'A.room')
    lv.checkpoint((0, 0, -6.2, 0))
    lv.landmark('A', (0, 0, 0, 0), 2)
    recess(lv, 'y+', 4, dict(x=(1.5, 1.95), z=(-6.6, 6.6), w=wA), 0.5, 'WhiteMatte', 'LightWhite')
    recess(lv, 'x-', -2, dict(z=(-6.4, 6.4), y=(0, 0.08), w=wA), 0.25, 'WhiteMatte', 'LightLine')

    # ------------------------------------------------------------------ AB: +z, +2.4
    lv.edge('A', 'B', 'tight', 0)
    lv.free(box((-1.4, 1.4), (0, f + 3.2), (6.0, 20.6), (-1.9, 1.9)), W, 'AB.core')
    stairs(lv, 'z', 1, 10.4, (-1.4, 1.4), (-1.9, 1.9), 0.0, 16, rise=0.15, tread=0.32, mats='WhiteMatte', base=0.0, landing=6.4)
    skylight(lv, (-1.4, 1.4), (14.0, 15.2), (-1.7, 1.7), f + 3.2, 2.6, 'LightWhite', 'WhiteMatte')

    # ------------------------------------------------------------------ B: 30 x 25 x 14, displaced volume
    lv.group('B', 'room', (0, f, 32, 0), 'white', 2)
    wB = (-6.0, 16.0)
    low = f - 1.5
    lv.free(elevation(quarter(-15, 15, low, f + 14, 9.0, 'right', 18), 'z', (19.6, 44.6), wB), {**W, 'floor': 'FloorPolished'}, 'B.hall', texel=0.8, texelW=1.6)
    terrace(lv, 'w', 11.0, -0.9, 10, 0.15, low, dict(x=(-15.1, 15.1), z=(19.5, 44.7)), low - 0.1, {'*': 'WhiteMatte', 'ceil': 'FloorPolished'}, end=-6.1, name='B.sinking')
    slab(lv, (1.5, 15), (f + 3.6, f + 9.4), (28.4, 44.6), wB, 'WhitePlaster', name='B.volume', map=True)
    slab(lv, (9.0, 15), (low, f + 3.6), (36.0, 44.6), wB, 'WhitePlaster', map=True)
    stairs(lv, 'x', 1, 4.4, (19.6, 22.4), wB, f, 22, rise=0.15, tread=0.30, mats='WhiteMatte', base=f, soffit=0.30, landing=4.0)
    glass_rail(lv, 'x', 22.36, (11.0, 15.0), f + 3.3, wB)
    skylight(lv, (-15, -11.4), (20.4, 44.6), (-5.0, 15.0), f + 14, 4.0, 'LightDay', 'WhiteMatte', side='x-')
    floor_cove(lv, 'z+', 44.6, (-14.0, 8.0), wB, y=f + 0.02, light='LightLine')
    recess(lv, 'z-', 19.6, dict(x=(-13.4, -11.8), y=(f, f + 9.0), w=(-5.4, 15.4)), 1.6, 'WhiteMatte', 'LightWhiteSoft')
    lv.checkpoint((0, f, 23.0, 0), r=2.0)
    lv.sound('vent_loop', (0, f + 13, 32, 4), 40, .4)

    # ------------------------------------------------------------------ BH, H: the false way behind the volume
    lv.edge('B', 'H', 'tight', 0)
    lv.free(box((14.0, 24.6), (f, f + 2.7), (24.4, 26.8), (-1.6, 1.6)), W, 'BH.core')
    recess(lv, 'z-', 24.4, dict(x=(16.0, 23.0), y=(f + 2.5, f + 2.6), w=(-1.4, 1.4)), 0.2, 'WhiteMatte', 'LightLine')
    lv.group('H', 'room', (28, f, 26, 0), 'tight', 0)
    lv.free(box((23.8, 31.8), (f, f + 4), (21.4, 29.6), (-3.0, 3.0)), P, 'H.pocket')
    recess(lv, 'x+', 31.8, dict(z=(22.4, 28.6), y=(f + 2.2, f + 3.6), w=(-2.8, 2.8)), 0.9, 'WhiteMatte', 'LightWhiteSoft')

    # ------------------------------------------------------------------ BC: diagonal (-x +w)
    lv.edge('B', 'C', 'tight', 0)
    P0, P1 = V(-13.6, low, 36.0, 14.6), V(-29.4, f, 36.0, 30.4)
    core = rect(-1.5, 1.5, 0, 3.2)
    pb = passage(lv, P0, P1, core, 1.3, W, ext=(1.6, 1.6), name='BC.core')
    for a0 in (2.6, 9.0, 15.4):
        taper_bay(lv, pb, a0, a0 + 4.0, 0.9, core, rect(-2.3, 2.3, 0, 4.4), (1.3, 1.7), W)
        seam(lv, pb, (a0 + 1.2, a0 + 2.8), 'ceil', 4.4, (-1.5, 1.5), depth=0.4, s=(-2.2, -1.7), light='LightWhite')
    seam(lv, pb, (0.4, pb.len - 0.4), 'floor', 0.0, (-1.2, 1.2), depth=0.07, s=(1.34, 1.42), light='LightLine')

    # ------------------------------------------------------------------ C: 10 x 14 x 6, tight pocket with an anchor
    lv.group('C', 'room', (-34, f, 40, 34), 'tight', 0, landmark=True)
    wC = (28.0, 42.0)
    lv.free(box((-39, -29), (f, f + 6), (33, 47), wC), P, 'C.room')
    lv.landmark('C', (-34, f, 40, 35), 3)
    for k in range(3):
        slab(lv, (-38.94, -38.88), (f + 2.2 + 0.34 * k, f + 2.31 + 0.34 * k), (38.8, 41.2), wC, 'LightMark', collide=False)
    slab(lv, (-39, -35.4), (f + 3.6, f + 6), (33, 38.0), wC, 'WhiteMatte')
    skylight(lv, (-31.4, -29), (33, 47), wC, f + 6, 2.4, 'LightWhite', 'WhiteMatte', side='x+')
    lv.checkpoint((-33.0, f, 39.0, 34.0))

    # ------------------------------------------------------------------ CD: +z
    lv.edge('C', 'D', 'tight', 0)
    lv.free(box((-35.2, -32.4), (f, f + 3.0), (46.2, 55.0), (33.0, 37.0)), W, 'CD.core')
    recess(lv, 'x-', -35.2, dict(z=(47.4, 54.0), y=(f + 2.72, f + 2.82), w=(33.2, 36.8)), 0.2, 'WhiteMatte', 'LightLine')

    # ------------------------------------------------------------------ D: 28 x 22 x 13
    lv.group('D', 'room', (-34, f, 65, 36), 'white', 2)
    wD = (26.0, 46.6)
    lv.free(box((-48, -20), (f, f + 13), (54, 76), wD), W, 'D.hall', texel=0.8, texelW=1.6)
    lv.solid(elevation(poly([(-48, f + 13), (-48, f + 5.2), (-42.8, f + 5.2), (-38.0, f + 13)]), 'z', (54, 76), wD), {'*': 'WhitePlaster'}, 'D.slope')
    arcade(lv, 'x', 68.2, 1.4, [(-39.8, 2.6, 3.4), (-32.0, 3.2, 3.6), (-24.0, 2.2, 4.8)], (-48, -20), f, f + 8.2, (26.0, 40.0), W, seg=18, map=True)
    arcade(lv, 'x', 68.4, 1.0, [(c, 1.0, 1.4) for c in (-36.6, -33.6, -30.6, -27.6, -24.6, -21.6)], (-48, -20), f + 8.2, f + 13, (26.0, 40.0), W, seg=12)
    for i in range(9):
        r = 6.4 - 0.56 * i
        lv.solid(hip(plan(disc(r, 28, -40.8, 61.2), (f - 0.02, f + 0.15 * (i + 1)), wD), {'arc': 0.62}, EW, 35.4), T, 'D.cone%d' % i, map=(i % 4 == 0))
    window(lv, 'z+', 76, dict(x=(-34.6, -28.4), y=(f + 3.4, f + 11.8), w=(27.0, 45.6)), 1.6, 'LightDay', 'WhiteMatte')
    floor_cove(lv, 'x+', -20, (55.0, 67.4), wD, y=f, light='LightLine')
    lv.checkpoint((-32.6, f, 58.0, 36.0), r=2.0)

    # ------------------------------------------------------------------ DI, I
    lv.edge('D', 'I', 'tight', 0)
    lv.free(box((-57.6, -47.0), (f, f + 2.6), (58.4, 60.8), (34.4, 37.6)), W, 'DI.core')
    lv.group('I', 'room', (-60, f, 60, 36), 'tight', 0)
    lv.free(box((-64.0, -56.8), (f, f + 3.4), (55.6, 63.4), (33.0, 39.0)), P, 'I.pocket')
    recess(lv, 'x-', -64.0, dict(z=(56.4, 62.6), y=(f, f + 0.1), w=(33.2, 38.8)), 0.3, 'WhiteMatte', 'LightLine')
    recess(lv, 'y+', f + 3.4, dict(x=(-58.4, -57.6), z=(56.2, 62.8), w=(33.2, 38.8)), 0.4, 'WhiteMatte', 'LightWhiteSoft')

    # ------------------------------------------------------------------ DE: diagonal (+x +z +w), +2.4
    lv.edge('D', 'E', 'tight', 0)
    g = 4.8
    Q0, Q1 = V(-20.0, f, 76.0, 46.6), V(-11.6, g, 84.4, 55.0)
    pe = passage(lv, Q0, Q1, core, 1.3, W, ext=(2.6, 6.2), name='DE.core')
    for a0 in (1.6, 8.0):
        taper_bay(lv, pe, a0, a0 + 4.6, 1.0, core, rect(-2.4, 2.4, 0, 4.6), (1.3, 1.7), W)
        seam(lv, pe, (a0 + 1.4, a0 + 3.2), 'ceil', 4.6, (-1.5, 1.5), depth=0.4, s=(1.7, 2.2), light='LightWhite')
    seam(lv, pe, (1.2, pe.len - 0.3), 'floor', 0.0, (-1.2, 1.2), depth=0.07, s=(-1.42, -1.34), light='LightLine')

    # ------------------------------------------------------------------ E: 60 x 42 x 25, the great atrium
    lv.group('E', 'room', (0, g, 107, 72), 'atrium', 4)
    wE = (54.6, 89.4)
    lv.free(elevation(bowed(86, 128, g, g + 21.0, 'top', 4.0, 24), 'x', (-30, 30), wE), {**W, 'floor': 'FloorPolished'}, 'E.atrium', texel=1.1, texelW=2.2)
    h1, h2 = g + 4.8, g + 9.6
    # two storeys cut by a ball of radius 17.5 with its centre at w = 72
    R4, cx, cz, xw = 17.5, 3.0, 107.0, -21.6
    ws = [54.6, 58.0, 62.0, 66.0, 70.0, 74.0, 78.0, 82.0, 86.0, 89.4]
    for (lev, nm) in ((h1, 'E.first'), (h2, 'E.second')):
        nodes = [(ww, math.sqrt(max(0.0, R4 * R4 - (lev - h2) ** 2 - (ww - 72.0) ** 2))) for ww in ws]
        iris(lv, (cx, 0, cz, 0), nodes, (lev - 0.5, lev), 18, 46.0, T, cuts=[(-EX, V(xw, 0, 0, 0))], name=nm, railmat='WhiteMatte')
    # the western bay holds the flights
    he = (wE[0] - 72, wE[1] - 72)
    za, zb, ya = 99.8, 112.8, 103.2
    flight(lv, (-23.0, g, 90.2, 72), (-23.0, h1, za, 72), 1.2, he, T, soffit=0.34, rise=0.15, name='E.flight1')
    slab(lv, (-30, xw + 0.02), (h1 - 0.5, h1), (za - 0.02, ya), wE, T, name='E.landing1', map=True)
    flight(lv, (-26.6, h1, ya, 72), (-26.6, h2, zb, 72), 1.2, he, T, soffit=0.34, rise=0.15, name='E.flight2')
    slab(lv, (-30, xw + 0.02), (h2 - 0.5, h2), (zb - 0.02, 116.4), wE, T, name='E.landing2', map=True)
    flight(lv, (-23.0, h2, 116.4, 72), (-23.0, h2 + 6.0, 128.4, 72), 1.2, he, T, soffit=0.34, rise=0.15, name='E.flight3')
    for (x, y0, z0, y1, z1) in ((-23.0, g, 90.2, h1, za), (-26.6, h1, ya, h2, zb), (-23.0, h2, 116.4, h2 + 6.0, 128.4)):
        for c in (-1.13, 1.13):
            parapet(lv, (x, y0, z0, 72), (x, y1, z1, 72), he, off=c, mats='WhiteMatte')
    for (x0, x1, z, y) in ((-30, -24.06, za + 0.05, h1), (-30, -27.66, ya - 0.07, h1), (-25.54, xw, ya - 0.07, h1), (-30, -27.66, zb + 0.05, h2), (-25.54, xw, zb + 0.05, h2), (-30, -24.06, 116.33, h2)):
        parapet(lv, (x0, y, z, 72), (x1, y, z, 72), he, mats='WhiteMatte')
    for (z0, z1, y) in ((86, za, h1), (ya, 128, h1), (86, zb, h2), (116.4, 128, h2)):
        parapet(lv, (xw + 0.07, y, z0, 72), (xw + 0.07, y, z1, 72), he, mats='WhiteMatte')
    # a bridge through the middle and the hanging block on the east side
    slab(lv, (-30, 30), (g + 14.6, g + 15.6), (103.0, 106.4), wE, 'ConcreteLight', map=False)
    slab(lv, (14.0, 30), (g + 13.0, g + 25), (86, 98.6), wE, 'ConcreteLight', map=False)
    slab(lv, (17.4, 21.4), (g, g + 13.0), (86, 90.0), wE, 'WhitePlaster', map=True)
    for (x, z, r) in ((-17.6, 95.0, 0.8), (-17.6, 119.0, 0.8), (23.6, 95.0, 0.8), (23.6, 119.4, 0.8)):
        column(lv, x, z, r, (g, g + 25), wE, 'WhiteMatte', seg=28, map=True)
    # light: a long roof slot, a tall window behind the north gallery, floor lines
    skylight(lv, (-21.0, 26.0), (108.6, 112.4), (56, 88), g + 23.6, 5.0, 'LightDay', 'WhiteMatte', side='ceil')
    window(lv, 'x-', -30, dict(z=(106.0, 109.4), y=(h1 + 0.0, g + 19.0), w=(56, 88)), 2.0, 'LightDay', 'WhiteMatte')
    floor_cove(lv, 'z-', 86, (-30, 12.0), wE, y=g, light='LightLine')
    floor_cove(lv, 'x+', 30, (99.0, 112.6), wE, y=g, light='LightLine')
    lv.sphere((-15.6, g + 1.6, 114.6, 74.0), 1.6, 'CeramicWhite')
    lv.checkpoint((-5.4, g, 92.0, 62.0), r=2.6)
    lv.sound('vent_loop', (0, g + 20, 107, 72), 60, .5)

    # ------------------------------------------------------------------ EJ, J: the distant bright false branch
    lv.edge('E', 'J', 'tight', 0)
    lv.free(elevation(rect(8.6, 12.0, g, g + 4.2), 'z', (127.0, 139.0), (68.0, 76.0)), W, 'EJ.core')
    lv.group('J', 'room', (10, g, 146, 72), 'white', 1)
    lv.free(box((4.6, 16.0), (g, g + 6.0), (138.0, 148.6), (66.0, 78.0)), P, 'J.pocket')
    skylight(lv, (4.6, 16.0), (146.2, 148.6), (66.6, 77.4), g + 6.0, 3.0, 'LightDay', 'WhiteMatte', side='z+')
    recess(lv, 'z+', 148.6, dict(x=(8.8, 11.8), y=(g, g + 4.0), w=(67, 77)), 1.0, 'WhiteMatte')

    # ------------------------------------------------------------------ EF: the narrow descent of 4.8 m
    lv.edge('E', 'F', 'tight', 0)
    zc = 108.6
    lv.free(box((29.0, 34.6), (g, g + 2.9), (zc - 1.3, zc + 1.3), (69.0, 75.0)), G, 'EF.mouth')
    lv.free(box((33.0, 45.6), (0, g + 2.9), (zc - 1.3, zc + 1.3), (70.2, 73.8)), G, 'EF.flight')
    stairs(lv, 'x', -1, 44.2, (zc - 1.3, zc + 1.3), (70.2, 73.8), 0.0, 32, rise=0.15, tread=0.30, mats='ConcreteLight', base=0.0, landing=1.8)
    recess(lv, 'z-', zc - 1.3, dict(x=(34.0, 45.2), y=(g + 2.3, g + 2.4), w=(70.4, 73.6)), 0.2, 'ConcreteDark', 'LightLine')

    # ------------------------------------------------------------------ F: 16 x 18 x 8, frame F11
    lv.group('F', 'room', (52, 0, 108, 72), 'station', 1)
    wF = (62.0, 80.0)
    lv.free(box((44.6, 60.6), (0, 8), (99, 117), wF), G, 'F.room')
    skylight(lv, (58.6, 60.6), (99, 117), wF, 8, 3.0, 'LightDay', 'WhiteMatte', side='x+')
    slab(lv, (44.6, 50.6), (3.4, 8), (99, 104.4), wF, 'ConcreteLight')
    recess(lv, 'z+', 117, dict(x=(45.2, 57.0), y=(0, 0.09), w=wF), 0.25, 'WhiteMatte', 'LightLine')
    lv.checkpoint((47.6, 0, 108.6, 72.0))
    frame_station(lv, 'F11', (53.4, 0, 110.6, 73.0), EZ, FRAMES['F11'], 'G.F11', mat='ConcreteDark')

    # ------------------------------------------------------------------ FG along -W, gate, G with the compass
    lv.edge('F', 'G', 'tight', 0)
    funnel(lv, 62.0, 59.0, (49.6, 57.0, 0, 5.0, 102.0, 109.0), (52.1, 54.9, 0, 2.9, 104.1, 106.9), G, 'FG.funnel')
    pg = passage(lv, (53.5, 0, 105.5, 59.6), (53.5, 0, 105.5, 48.6), rect(-1.4, 1.4, 0, 2.9), 1.4, W, ext=(0.7, 1.0), name='FG.core')
    slab_gate(lv, 'G.F11', 'F', 'G', pg, 2.6, 3.0, 1.4, 2.9, 1.4, mat='WhiteMatte', lines='LightLine')
    for a0 in (4.6, 7.6):
        recess(lv, 'x+', 54.9, dict(y=(0.2, 2.6), z=(105.44, 105.56), w=(59.6 - a0 - 1.6, 59.6 - a0)), 0.14, 'WhiteMatte', 'LightLine')
    lv.group('G', 'goal', (53, 0, 110, 42), 'white', 0)
    wG = (35.6, 49.6)
    lv.free(box((49.4, 57.4), (0, 5), (103.4, 115.4), wG), W, 'G.room')
    top_cove(lv, 'x+', 57.4, (103.4, 115.4), wG, 5, h=0.6, depth=0.5, light='LightDay')
    lv.checkpoint((53.4, 0, 105.8, 46.0))
    compass_station(lv, 'C11', (54.8, 0, 109.6, 42.4), EZ, [('C', (-34, 0, 40, 35), 3), ('A', (0, 0, 0, 0), 2)], 12, 'G.C11', mark='LightMark', sym=3)
    lv.edge('G', 'X', 'tight', 0)
    lv.group('X', 'exit', (51, 0, 122, 42), 'white', 0)
    ex = exit_passage(lv, (51.0, 0, 114.6, 42.4), EZ, 7.4, group='X', mats=W, a=0.95, h=2.7)
    slab_gate(lv, 'G.C11', 'G', 'X', ex, 1.4, 1.8, 0.95, 2.7, 1.25, mat='WhiteMatte', lines='LightLine')

    lv.view('entry', (0, 0, -7.6, 0), 0, 4)
    lv.view('volume', (-2.0, f, 21.2, 0), 6, 8)
    lv.view('tight', (-15.6, f, 36.0, 16.6), -90, 2, turns=[('fn', 45)])
    lv.view('rise', (-18.6, f + 0.2, 77.4, 48.0), 45, 6, turns=[('fn', 35.26)])
    lv.view('anchor', (-30.2, f, 34.6, 34), -42, 4)
    lv.view('hall', (-46.0, f, 55.6, 36), 46, 8)
    lv.view('arrive', (-8.0, g, 88.2, 58.6), 20, 8)
    lv.view('atrium', (-6.0, g, 93.0, 66), 24, 22)
    lv.view('atrium2', (22.0, g, 101.6, 72), -62, 16)
    lv.view('gallery', (-18.4, h1, 92.0, 72), 48, -2)
    lv.view('upper', (-18.6, h2, 114.6, 72), 112, -10)
    lv.view('upper2', (-18.6, h2, 114.6, 62), 112, -10)
    lv.view('bay', (-25.0, g, 88.0, 72), 0, 22)
    lv.view('false', (-2.0, g, 102.0, 72), 18, 2)
    lv.view('station', (50.4, 0, 106.0, 72), 34, 0)
    lv.view('goal', (52.0, 0, 104.4, 42.4), 14, -4)
    lv.go((0, 0, 4, 0), (0, 0, 9.4, 0), (0, f, 18.6, 0), (-1.0, f, 25.0, 3.0), (-8.0, f, 34.0, 9.0), (-12.6, f, 36.0, 13.6))
    lv.act('turn', '', (2, -45))
    lv.go((-13.4, f, 36.0, 14.4), (-30.0, f, 36.0, 31.0), (-33.8, f, 40.0, 35.0))
    lv.act('basis')
    lv.go((-33.8, f, 45.4, 35), (-33.8, f, 56.4, 35), (-30.0, f, 64.0, 41.4), (-24.0, f, 72.4, 43.4), (-21.0, f, 75.0, 45.6), (-8.6, g, 87.4, 58.0), (-3.4, g, 93.0, 63.6), (10.0, g, 103.0, 72), (26.0, g, zc, 72), (32.6, g, zc, 72), (34.0, g, zc, 72), (45.4, 0, zc, 72),
          (53.4, 0, 108.4, 73.0))
    lv.go((53.4, 0, 110.62, 73.0), tol=0.045)
    lv.act('frame', 'F11')
    lv.act('basis')
    lv.go((53.4, 0, 108.6, 73), (53.5, 0, 105.5, 66.0), (53.5, 0, 105.5, 47.4), (54.8, 0, 107.2, 42.4))
    lv.go((54.8, 0, 109.62, 42.4), tol=0.045)
    lv.act('compass', 'C11')
    lv.act('basis')
    lv.go((54.8, 0, 107.6, 42.4), (51.0, 0, 108.4, 42.4), (51.0, 0, 120.0, 42.4))
    lv.act('exit')
    return lv
