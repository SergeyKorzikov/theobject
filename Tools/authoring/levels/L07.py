"""L07 Mirror - a ring of reflections.  Cell 24 m.  The loop A-B-C-D-A lies in the plane (x, w) and always returns to itself."""
from kit import *
from spec import *
from to4author import *


def build():
    lv = Level('L07', 'Mirror', 24)
    lv.abilities = ['walk', 'yaw', 'visual_pitch', 'move_n', 'rotate_fn', 'rotate_rn']
    lv.mood('pool', key=.115, fogColor=[.035, .085, .095], fogDensity=.0045, tint=[.97, 1.0, 1.02], bloom=1.1)
    lv.mood('white', key=.145, fogColor=[.11, .15, .14], fogDensity=.004, tint=[.99, 1.0, 1.0])
    lv.mood('arcade', key=.095, fogColor=[.02, .05, .058], fogDensity=.005)
    T = {'floor': 'TileCyan', 'ceil': 'TileCyan', 'wall': 'TileCyan', 'vault': 'TileCyan', '*': 'TileCyan'}
    TW = {'floor': 'TileWhite', 'ceil': 'TileWhite', 'wall': 'TileWhite', 'vault': 'TileWhite', '*': 'TileWhite'}
    TG = {'floor': 'TileGrey', 'ceil': 'TileGrey', 'wall': 'TileGrey', 'vault': 'TileGrey', '*': 'TileGrey'}
    TT = {'floor': 'TileTeal', 'ceil': 'TileTeal', 'wall': 'TileTeal', 'vault': 'TileTeal', '*': 'TileTeal'}
    f = 1.8

    # ------------------------------------------------------------------ A: 12 x 17 x 7, first pool, notch of three
    lv.group('A', 'start', (0, 0, 0, 0), 'pool', 5, landmark=True)
    lv.start = V(4.4, 0, -8.4, 0)
    entry(lv, -9.6, -7.2, x=4.4, mats=T, h=2.6, a=1.0, ht=1.6)
    wA = (-5.2, 5.2)
    lv.free(elevation(bowed(-6.0, 6.0, 0, 5.2, 'top', 1.8, 22), 'z', (-8.0, 9.0), wA), T, 'A.hall')
    lv.checkpoint((4.4, 0, -7.0, 0))
    lv.landmark('A', (0, 0, 0, 0), 3)
    pool(lv, disc(3.6, 26, -1.6, 2.6, ry=4.2), (-3.4, 3.4), 0.0, level=-0.14, depth=1.5, water='WaterDeep', tile='TileCyan', kmat='TileCyan')
    for z in (-5.4, 0.2, 5.8):
        slab(lv, (5.1, 6.0), (0, 5.6), (z - 0.45, z + 0.45), wA, 'TileCyan', map=True)
    recess(lv, 'x-', -6.0, dict(z=(-6.6, 7.6), y=(2.4, 4.3), w=(-4.4, 4.4)), 1.0, 'TileWhite', 'LightTeal')
    for k in range(3):
        slab(lv, (5.06, 5.10), (2.2 + 0.32 * k, 2.3 + 0.32 * k), (0.0, 0.4), (-5.2, 5.2), 'LightMark', collide=False)
    lv.sound('pool_roomtone', (0, 1.5, 2, 0), 22, .7)
    lv.sound('drip', (-1.6, 0, 2.6, 0), 14, .6, gap=(5, 18))

    # ------------------------------------------------------------------ AB along +W with the flight +1.8
    lv.edge('A', 'B', 'arcade', 5)
    x0, z0 = 3.2, 4.4
    funnel(lv, 5.2, 8.6, (0.6, 5.6, 0, 4.6, 1.4, 7.4), (x0 - 1.3, x0 + 1.3, 0, 2.9, z0 - 1.3, z0 + 1.3), T, 'AB.funnel')
    pas = Passage((x0, 0, z0, 8.0), (x0, 0, z0, 19.6))
    lv.free(pas.cell(arch(1.3, 1.6, 1.3, 16), (0.0, 5.6), 1.3), T, 'AB.low')
    lv.free(pas.cell(arch(1.3, 1.6 + f, 1.3, 16), (4.4, 11.6), 1.3), T, 'AB.high')
    for i in range(12):
        lv.solid(pas.slab((5.0 + 0.3 * i, 5.0 + 0.3 * (i + 1) + (3.2 if i == 11 else 0.0)), (-1.4, 1.4), (-0.02, 0.15 * (i + 1)), (-1.4, 1.4)), 'TileWhite', 'AB.step%d' % i)
    for a in (1.2, 3.0):
        recess(lv, 'x-', x0 - 1.3, dict(y=(0.9, 1.0), z=(z0 - 1.2, z0 + 1.2), w=(8.0 + a - 0.6, 8.0 + a + 0.6)), 0.14, 'ConcreteDark', 'LightLineCold')

    # ------------------------------------------------------------------ B: 16 x 20 x 10, upper gallery over the water
    lv.group('B', 'room', (0, f, 0, 24), 'white', 5)
    wB = (18.6, 29.4)
    lv.free(box((-8, 8), (-1.2, f + 10), (-10, 10), wB), TW, 'B.hall')
    lv.solid(box((-8, 8), (-1.2, -0.2), (-10, 10), wB), {'*': 'TileWhite', 'ceil': 'WaterClear'}, 'B.water', map=True, texel=0.7)
    G = {'*': 'TileWhite', 'ceil': 'TileWhiteDry'}
    slab(lv, (1.2, 8), (f - 0.5, f), (-10, 10), wB, G, name='B.gallery', map=True)
    slab(lv, (-8, 1.2), (f - 0.5, f), (6.2, 10), wB, G, name='B.gallery2', map=True)
    glass_rail(lv, 'z', 1.24, (-10, 6.2), f, wB)
    glass_rail(lv, 'x', 6.24, (-8, 1.2), f, wB)
    for (x, z, r) in ((-4.4, -4.6, 0.75), (-4.4, 2.6, 0.75), (4.6, -5.6, 0.55)):
        column(lv, x, z, r, (-1.2, f + 10), wB, 'TileWhite', map=True)
    skylight(lv, (-6.6, 0.4), (-8.4, 4.4), (19.4, 28.6), f + 10, 3.2, 'LightDay', 'TileWhite')
    recess(lv, 'z-', -10, dict(x=(-6.6, -1.0), y=(-0.2, 4.6), w=(19.4, 28.6)), 2.2, TT, 'LightDim')
    lv.sound('water_low', (-3, 0, -2, 24), 20, .7)

    # ------------------------------------------------------------------ BC along +X on the same level
    lv.edge('B', 'C', 'arcade', 5)
    cut = []
    z1 = -6.2
    lv.free(elevation(arch(1.3, 1.7, 1.3, 16, cx=z1, y0=f), 'x', (7.1, 17.9), (22.4, 25.6)), T, 'BC.core')
    for k, xa in enumerate((9.0, 12.0, 15.0)):
        recess(lv, 'z-', z1 - 1.3, dict(x=(xa, xa + 1.7), y=(f + 0.7, f + 2.2), w=(22.8, 25.2)), 0.7, 'TileCyan', 'LightTeal')

    # ------------------------------------------------------------------ C: 14 x 18 x 7
    lv.group('C', 'room', (24, f, 0, 24), 'pool', 5)
    wC = (18.6, 29.4)
    lv.free(elevation(bowed(17, 31, f, f + 5.4, 'top', 1.6, 22), 'z', (-9, 9), wC), T, 'C.hall')
    pool(lv, poly([(21.0, -1.4), (27.6, -1.4), (27.6, 6.0), (21.0, 6.0)]), (21.0, 27.0), f, level=-0.14, depth=1.5, water='WaterDeep', tile='TileCyan')
    slab(lv, (17, 18.1), (f, f + 5.4), (1.6, 2.7), wC, 'TileCyan', map=True)
    slab(lv, (17, 18.1), (f, f + 5.4), (6.0, 7.1), wC, 'TileCyan', map=True)
    recess(lv, 'x+', 31, dict(z=(-7.0, 7.0), y=(f + 2.6, f + 4.4), w=(19.4, 28.6)), 1.0, 'TileWhite', 'LightTeal')
    lv.checkpoint((19.6, f, -5.6, 24))
    lv.sound('drip', (24, f, 2, 24), 14, .6, gap=(6, 18))

    # ------------------------------------------------------------------ CD along -W down to 0, D: 8 x 15 x 4 low arcade
    lv.edge('C', 'D', 'arcade', 5)
    x2, z2 = 27.4, -5.4
    funnel(lv, 18.6, 15.4, (23.8, 30.4, f, f + 4.6, -8.4, -2.4), (x2 - 1.3, x2 + 1.3, f, f + 2.9, z2 - 1.3, z2 + 1.3), T, 'CD.funnel')
    pas = Passage((x2, 0, z2, 16.0), (x2, 0, z2, 4.4))
    lv.free(pas.cell(arch(1.3, 1.6 + f, 1.3, 16), (0.0, 7.2), 1.3), T, 'CD.high')
    lv.free(pas.cell(arch(1.3, 1.6, 1.3, 16), (6.0, 11.6), 1.3), T, 'CD.low')
    lv.solid(pas.slab((-0.02, 2.4), (-1.4, 1.4), (-0.02, f), (-1.4, 1.4)), 'TileWhite', 'CD.top')
    for i in range(11):
        lv.solid(pas.slab((2.4 + 0.3 * i, 2.4 + 0.3 * (i + 1)), (-1.4, 1.4), (-0.02, f - 0.15 * (i + 1)), (-1.4, 1.4)), 'TileWhite', 'CD.step%d' % i)
    lv.group('D', 'room', (24, 0, 0, 0), 'arcade', 5)
    wD = (-5.6, 5.8)
    lv.free(box((20, 29), (0, 4), (-7.5, 7.5), wD), TT, 'D.room')
    for k, z in enumerate((-2.9, 0.9, 4.7)):
        for x in (22.2, 26.4):
            slab(lv, (x - 0.32, x + 0.32), (0, 4), (z - 0.32, z + 0.32), wD, 'TileTeal', map=True)
    recess(lv, 'z-', -7.5, dict(x=(20.4, 25.4), y=(0.0, 0.10), w=wD), 0.3, 'ConcreteDark', 'LightLineCold')
    recess(lv, 'x+', 29, dict(z=(0.4, 6.6), y=(1.1, 3.0), w=(-4.8, 5.0)), 0.8, 'TileCyan', 'LightTeal')

    # ------------------------------------------------------------------ DG, G: dry side pocket
    lv.edge('D', 'G', 'arcade', 3)
    lv.free(elevation(arch(1.0, 1.4, 1.0, 12, cx=24.3), 'z', (6.7, 15.4), (-1.4, 1.4)), TG, 'DG.core')
    lv.group('G', 'room', (24, 0, 24, 0), 'arcade', 3)
    lv.free(box((21.2, 27.4), (0, 2.8), (14.4, 20.4), (-2.6, 2.6)), TG, 'G.pocket')
    recess(lv, 'y+', 2.8, dict(x=(26.6, 27.2), z=(14.8, 20.0), w=(-2.6, 2.6)), 0.4, 'TileWhite', 'LightDaySoft')
    slab(lv, (21.2, 22.4), (0, 0.45), (14.4, 20.4), (-2.6, 2.6), 'TileGrey')

    # ------------------------------------------------------------------ DA along -X, low arcade back to the first hall
    lv.edge('D', 'A', 'arcade', 5)
    z3 = -3.6
    lv.free(elevation(arch(1.3, 1.3, 1.3, 16, cx=z3), 'x', (5.2, 20.9), (-1.6, 1.6)), T, 'DA.core')
    for xa in (7.6, 11.6, 15.6):
        lv.free(elevation(arch(1.9, 1.4, 1.6, 18, cx=z3), 'x', (xa, xa + 2.4), (-2.2, 2.2)), T, None, map=False)
        recess(lv, 'z+', z3 + 1.9, dict(x=(xa + 0.3, xa + 2.1), y=(0.5, 1.5), w=(-1.8, 1.8)), 0.5, 'TileCyan', 'LightTeal')

    # ------------------------------------------------------------------ CE: +Z down to 0
    lv.edge('C', 'E', 'arcade', 5)
    x4 = 19.3
    lv.free(elevation(arch(1.2, 1.6 + f, 1.2, 14, cx=x4, y0=0.0), 'z', (8.2, 17.4), (22.2, 25.8)), T, 'CE.core')
    stairs(lv, 'z', -1, 14.0, (x4 - 1.2, x4 + 1.2), (22.2, 25.8), 0.0, 12, rise=0.15, tread=0.30, mats='TileWhite', base=0.0, landing=2.4)

    # ------------------------------------------------------------------ E: 11 x 14 x 6
    lv.group('E', 'room', (24, 0, 24, 24), 'white', 5)
    wE = (18.8, 29.2)
    lv.free(box((17.6, 28.6), (0, 6), (16.6, 31), wE), TW, 'E.room')
    pool(lv, disc(2.5, 24, 24.6, 24.4), (21.0, 27.0), 0.0, level=-0.12, depth=1.1, water='WaterClear', tile='TileWhite')
    skylight(lv, (22.4, 26.8), (22.2, 26.6), (20.0, 28.0), 6, 2.6, 'LightDay', 'TileWhite')
    slab(lv, (17.6, 18.7), (0, 6), (24.0, 25.2), wE, 'TileWhite', map=True)
    lv.sound('water_low', (24.6, 0, 24.4, 24), 12, .5)

    # ------------------------------------------------------------------ EF along +W
    lv.edge('E', 'F', 'arcade', 5)
    x5, z5 = 20.4, 28.0
    funnel(lv, 29.2, 32.4, (17.9, 25.0, 0, 4.6, 25.6, 30.6), (x5 - 1.2, x5 + 1.2, 0, 2.8, z5 - 1.2, z5 + 1.2), TW, 'EF.funnel')
    pas = Passage((x5, 0, z5, 31.8), (x5, 0, z5, 44.6))
    lv.free(pas.cell(arch(1.2, 1.6, 1.2, 16), (0.0, 12.8), 1.2), T, 'EF.core')
    for a in (2.4, 5.6, 8.8):
        recess(lv, 'x+', x5 + 1.2, dict(y=(0.6, 1.5), z=(z5 - 0.9, z5 + 0.9), w=(31.8 + a, 31.8 + a + 1.8)), 0.6, 'TileCyan', 'LightTeal')

    # ------------------------------------------------------------------ F: 6 x 8 x 4 with the compass, exit
    lv.group('F', 'goal', (24, 0, 24, 48), 'pool', 5)
    wF = (43.6, 52.4)
    lv.free(elevation(bowed(18.0, 25.0, 0, 3.4, 'top', 0.7, 16), 'z', (23.4, 32.0), wF), T, 'F.room')
    recess(lv, 'x+', 25.0, dict(z=(24.0, 27.0), y=(0.9, 2.6), w=(44.2, 51.8)), 0.8, 'TileCyan', 'LightTeal')
    recess(lv, 'x-', 18.0, dict(z=(23.8, 31.6), y=(0.0, 0.1), w=wF), 0.25, 'ConcreteDark', 'LightLineCold')
    lv.checkpoint((20.4, 0, 27.0, 46.0))
    compass_station(lv, 'C07', (20.8, 0, 26.6, 48.0), -EZ, [('A', (0, 0, 0, 0), 3)], 15, 'G.C07', mark='LightMark', sym=3, mat='TileWhiteDry')
    lv.edge('F', 'X', 'arcade', 5)
    lv.group('X', 'exit', (24, 0, 36, 48), 'white', 0)
    e = exit_passage(lv, (22.8, 0, 31.4, 48.0), EZ, 7.4, group='X', mats=T, a=0.95, h=2.6)
    slab_gate(lv, 'G.C07', 'F', 'X', e, 1.4, 1.8, 0.95, 2.6, 1.25)

    lv.view('entry', (4.4, 0, -8.0, 0), 0, 2)
    lv.view('pool', (3.6, 0, -5.4, 0), -42, -2)
    lv.view('arcade', (14.0, 0, -3.6, 0), -90, 0)
    lv.view('gallery', (5.6, f, -8.2, 24), -40, -8)
    lv.view('gallery2', (-5.4, f, 8.4, 24), 160, -8)
    lv.view('upper', (19.4, f, -7.4, 24), 34, -2)
    lv.view('low', (28.2, 0, -6.4, 0), -24, 0)
    lv.view('dry', (24.4, 0, 14.8, 0), 0, 0)
    lv.view('white', (18.8, 0, 17.6, 24), 34, -4)
    lv.view('compass', (21.6, 0, 30.6, 48), 188, -8)
    lv.go((4.4, 0, -6.0, 0), (4.2, 0, -1.6, 0), (x0, 0, z0, 2), (x0, 0, z0, 12.6), (x0, f, z0, 18.0), (4.0, f, 2.0, 20.4), (5.8, f, -5.4, 24), (7.2, f, z1, 24), (17.6, f, z1, 24), (19.4, f, -4.4, 24), (19.3, f, 7.6, 24),
          (x4, 0, 16.2, 24), (20.0, 0, 18.6, 24), (20.2, 0, 27.0, 24), (x5, 0, z5, 28.6), (x5, 0, z5, 45.6), (20.8, 0, 28.8, 48))
    lv.go((20.8, 0, 26.58, 48), tol=0.045)
    lv.act('compass', 'C07')
    lv.act('basis')
    lv.go((20.8, 0, 28.6, 48), (22.8, 0, 30.2, 48), (22.8, 0, 36.6, 48))
    lv.act('exit')
    return lv
