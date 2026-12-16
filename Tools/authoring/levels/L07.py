"""L07 Mirror - a ring of reflections.  Cell 24 m.  The loop A-B-C-D-A lies in the plane (x, w) and always returns to itself.
Groined baths, a hall that exists twice (the second time upside down), a columned rotunda, a flooded crypt."""
from kit2 import *
from spec import *


def build():
    lv = Level('L07', 'Mirror', 24)
    lv.abilities = ['walk', 'yaw', 'visual_pitch', 'move_n', 'rotate_fn', 'rotate_rn']
    lv.mood('pool', key=.125, fogColor=[.035, .085, .095], fogDensity=.0045, tint=[.97, 1.0, 1.02], bloom=1.1)
    lv.mood('white', key=.15, fogColor=[.11, .15, .14], fogDensity=.0035, tint=[.99, 1.0, 1.0])
    lv.mood('arcade', key=.10, fogColor=[.02, .05, .058], fogDensity=.005)
    T = {'floor': 'TileCyan', 'ceil': 'TileCyan', 'wall': 'TileCyan', 'vault': 'TileCyan', '*': 'TileCyan'}
    TW = {'floor': 'TileWhite', 'ceil': 'TileWhite', 'wall': 'TileWhite', 'vault': 'TileWhite', '*': 'TileWhite'}
    TG = {'floor': 'TileGrey', 'ceil': 'TileGrey', 'wall': 'TileGrey', 'vault': 'TileGrey', '*': 'TileGrey'}
    TT = {'floor': 'TileTeal', 'ceil': 'TileTeal', 'wall': 'TileTeal', 'vault': 'TileTeal', '*': 'TileTeal'}
    f = 1.8

    # ------------------------------------------------------------------ A: a groined bath, 10 x 17 x 7, pool, notch of three
    lv.group('A', 'start', (0, 0, 0, 0), 'pool', 5, landmark=True)
    sx = 3.6
    lv.start = V(sx, 0, -8.4, 0)
    entry(lv, -9.6, -7.2, x=sx, mats=T, h=2.6, a=1.0, ht=1.6)
    wA = (-5.2, 5.2)
    lv.free(elevation(arch(5.2, 2.6, 4.6, 24), 'z', (-8.0, 9.0), wA), T, 'A.vault')
    for z in (-4.6, 0.6, 5.8):
        lv.free(elevation(arch(2.1, 2.2, 2.1, 16, cx=z), 'x', (-8.0, 7.6), wA), {**T, 'end-': 'TileWhite'}, 'A.bay', map=True)
        recess(lv, 'x-', -8.0, dict(z=(z - 1.1, z + 1.1), y=(0.9, 3.2), w=(-4.4, 4.4)), 0.6, 'TileWhite', 'LightTeal')
        lv.free(plan(disc(0.72, 18, 0.0, z), (6.9, 9.2), (-4.4, 4.4)), {'*': 'TileWhite', 'vault': 'TileWhite', 'ceil': 'LightDay'}, 'A.oculus', map=False)
    lv.checkpoint((sx, 0, -7.0, 0))
    lv.landmark('A', (0, 0, 0, 0), 3)
    pool(lv, disc(2.9, 26, -1.2, 1.6, ry=4.4), (-3.4, 3.4), 0.0, level=-0.14, depth=1.5, water='WaterDeep', tile='TileCyan', kmat='TileCyan')
    for k in range(3):
        slab(lv, (5.12, 5.24), (1.5 + 0.32 * k, 1.6 + 0.32 * k), (3.0, 3.4), wA, 'LightMark', collide=False)
    lv.sound('pool_roomtone', (0, 1.5, 2, 0), 22, .7)
    lv.sound('drip', (-1.6, 0, 2.6, 0), 14, .6, gap=(5, 18))

    # ------------------------------------------------------------------ AB along +W: a flight inside a swelling vault
    lv.edge('A', 'B', 'arcade', 5)
    x0, z0 = 3.2, 4.4
    funnel(lv, 5.2, 8.6, (0.4, 4.9, 0, 4.4, 1.4, 7.4), (x0 - 1.3, x0 + 1.3, 0, 2.9, z0 - 1.3, z0 + 1.3), T, 'AB.funnel')
    pas = Passage((x0, 0, z0, 8.0), (x0, 0, z0, 19.6))
    lv.free(pas.cell(arch(1.3, 1.6, 1.3, 16), (0.0, 5.6), 1.3), T, 'AB.low')
    lv.free(pas.cell(arch(1.3, 1.6 + f, 1.3, 16), (4.4, 11.6), 1.3), T, 'AB.high')
    lv.free(pas.cell(arch(2.6, 2.4, 2.6, 20), (4.0, 9.2), 2.6), T, 'AB.bay', map=False)
    for i in range(12):
        lv.solid(pas.slab((5.0 + 0.3 * i, 5.0 + 0.3 * (i + 1) + (3.2 if i == 11 else 0.0)), (-2.65, 2.65), (-0.02, 0.15 * (i + 1)), (-2.65, 2.65)), 'TileWhite', 'AB.step%d' % i)
    for sg in (-1, 1):
        recess(lv, 'z+' if sg > 0 else 'z-', z0 + sg * 2.6, dict(x=(x0 - 1.2, x0 + 1.2), y=(2.4, 3.3), w=(12.6, 16.6)), 0.5, 'TileWhite', 'LightTeal' if sg > 0 else 'LightDim')

    # ------------------------------------------------------------------ B: the hall that exists twice
    lv.group('B', 'room', (0, f, 0, 24), 'white', 5)
    wB = (18.6, 29.4)
    hw = (wB[0] - 24, wB[1] - 24)
    ym, wl = 6.2, -0.2
    top = 2 * ym - wl
    lv.free(box((-8, 8), (-1.2, top), (-10, 10), wB), TW, 'B.hall')
    lv.solid(box((-8, 8), (-1.2, wl), (-10, 10), wB), {'*': 'TileWhite', 'ceil': 'WaterClear'}, 'B.water', map=True, texel=0.7)
    recess(lv, 'y+', top, dict(x=(-7.2, 0.6), z=(-9.2, 5.4), w=(19.0, 29.0)), 0.4, 'TileWhite', 'LightDaySoft')
    G = {'*': 'TileWhite', 'ceil': 'TileWhiteDry'}
    tw = Twin(lv, ym)
    slab(tw, (1.2, 8), (f - 0.5, f), (-10, 10), wB, G, name='B.gallery', map=True)
    slab(tw, (-8, 1.2), (f - 0.5, f), (6.2, 10), wB, G, name='B.gallery2', map=True)
    arcade(tw, 'z', 4.6, 0.6, [(-6.6, 1.5, 2.2), (-2.2, 1.5, 2.2), (2.2, 1.5, 2.2), (6.6, 1.5, 2.2)], (-10, 10), f, ym, wB, TW, seg=10, map=True)
    # a flight down to the water and its echo under the ceiling
    q = 0.25
    flight(tw, (-3.4, q, 2.9, 24), (-3.4, f, 6.2, 24), 0.95, hw, 'TileWhiteDry', soffit=0.3, name='B.down')
    slab(tw, (-5.6, -1.6), (-1.2, q), (-1.4, 2.92), wB, G, name='B.float', map=True)
    for (a, b) in (((-5.6, -5.4), (-1.4, 2.92)), ((-1.8, -1.6), (-1.4, 2.92)), ((-5.6, -1.6), (-1.4, -1.2)), ((-5.4, -4.35), (2.72, 2.92)), ((-2.45, -1.8), (2.72, 2.92))):
        slab(tw, a, (q, q + 0.42), b, wB, 'TileWhite')
    for c in (-0.88, 0.88):
        glass_run(tw, (-3.4, q, 2.9, 24), (-3.4, f, 6.2, 24), hw, off=c)
    glass_rail(tw, 'z', 1.24, (-10, 6.2), f, wB)
    glass_rail(tw, 'x', 6.24, (-8, -4.35), f, wB)
    glass_rail(tw, 'x', 6.24, (-2.45, 1.2), f, wB)
    for (x, z, r) in ((-6.6, -6.4, 0.6), (-1.6, -6.4, 0.6)):
        column(lv, x, z, r, (-1.2, top), wB, 'TileWhite', map=True, seg=18)
    lv.free(elevation(disc(1.5, 26, -2.0, ym), 'x', (-9.4, -7.98), (19.4, 28.6)), {'*': 'TileWhite', 'vault': 'TileWhite', 'end-': 'LightTeal'}, 'B.eye', map=False)
    recess(lv, 'z-', -10, dict(x=(-6.6, -1.0), y=(-0.2, 4.6), w=(19.4, 28.6)), 2.2, TT, 'LightDim')
    lv.sound('water_low', (-3, 0, -2, 24), 20, .7)

    # ------------------------------------------------------------------ BC along +X on the same level
    lv.edge('B', 'C', 'arcade', 5)
    z1 = -6.2
    lv.free(elevation(arch(1.3, 1.7, 1.3, 16, cx=z1, y0=f), 'x', (7.1, 21.0), (22.4, 25.6)), T, 'BC.core')
    for k, xa in enumerate((9.2, 13.2)):
        lv.free(elevation(arch(1.9, 1.9, 1.9, 18, cx=z1, y0=f), 'x', (xa, xa + 2.4), (21.8, 26.2)), T, None, map=False)
        recess(lv, 'z-', z1 - 1.9, dict(x=(xa + 0.3, xa + 2.1), y=(f + 0.6, f + 1.8), w=(22.2, 25.8)), 0.5, 'TileCyan', 'LightTeal')

    # ------------------------------------------------------------------ C: rotunda with a ring of columns
    lv.group('C', 'room', (24, f, 0, 24), 'pool', 5)
    wC = (18.6, 29.4)
    cx = 24.0
    dome(lv, (cx, 0.0), 7.6, f, f + 3.6, 5.0, wC, T, seg=30, rings=5, name='C.rotunda', shrink=0.14, w0=24.4)
    lv.free(plan(disc(1.5, 24, cx, 0.0), (f + 8.0, f + 10.6), (20.4, 27.6)), {'*': 'TileWhite', 'vault': 'TileWhite', 'ceil': 'LightDay'}, 'C.oculus', map=False)
    pool(lv, disc(3.3, 24, cx, 0.0), (20.8, 27.2), f, level=-0.14, depth=1.5, water='WaterDeep', tile='TileCyan')
    for k in range(10):
        t = math.radians(-6 + 36 * k)
        column(lv, cx + 5.15 * math.cos(t), 5.15 * math.sin(t), 0.25, (f, f + 4.02), wC, 'TileWhite', map=True, seg=12)
    arc_slab(lv, (cx, 0, 0, 0), 4.8, 5.5, 0, 360, (f + 4.0, f + 4.7), wC, 'TileCyan', seg=20, name='C.ring')
    ribs(lv, (cx, 0, 0, 0), EX, EZ, EW, 7.6, (-28, 28, 82, 152), (f + 0.8, f + 3.0), (20.0, 28.0), half=0.16, depth=0.5, light='LightTeal', mats='TileWhite')
    lv.checkpoint((20.0, f, -4.8, 24))
    lv.sound('drip', (24, f, 2, 24), 14, .6, gap=(6, 18))

    # ------------------------------------------------------------------ CD along -W down to 0, D: groined crypt under a film of water
    lv.edge('C', 'D', 'arcade', 5)
    x2, z2 = 26.6, -4.6
    funnel(lv, 18.6, 15.4, (24.7, 28.3, f, f + 3.6, -6.3, -2.7), (x2 - 1.3, x2 + 1.3, f, f + 2.9, z2 - 1.3, z2 + 1.3), T, 'CD.funnel')
    pas = Passage((x2, 0, z2, 16.0), (x2, 0, z2, 4.4))
    lv.free(pas.cell(arch(1.3, 1.6 + f, 1.3, 16), (0.0, 7.2), 1.3), T, 'CD.high')
    lv.free(pas.cell(arch(1.3, 1.6, 1.3, 16), (6.0, 11.6), 1.3), T, 'CD.low')
    lv.solid(pas.slab((-0.02, 2.4), (-1.4, 1.4), (-0.02, f), (-1.4, 1.4)), 'TileWhite', 'CD.top')
    for i in range(11):
        lv.solid(pas.slab((2.4 + 0.3 * i, 2.4 + 0.3 * (i + 1)), (-1.4, 1.4), (-0.02, f - 0.15 * (i + 1)), (-1.4, 1.4)), 'TileWhite', 'CD.step%d' % i)
    lv.group('D', 'room', (24, 0, 0, 0), 'arcade', 5)
    wD = (-5.6, 5.8)
    TF = {**TT, 'floor': 'WaterFilm'}
    for x in (22.4, 26.8):
        lv.free(elevation(arch(1.9, 1.6, 1.9, 16, cx=x), 'z', (-7.5, 7.5), wD), TF, 'D.aisle')
    for z in (-4.6, 0.0, 4.6):
        lv.free(elevation(arch(1.55, 1.6, 1.55, 14, cx=z), 'x', (19.8, 29.4), wD), TF, 'D.bay')
    for z in (0.0, 4.6):
        recess(lv, 'x+', 29.4, dict(z=(z - 0.9, z + 0.9), y=(0.5, 2.2), w=(-4.8, 5.0)), 0.6, 'TileCyan', 'LightTeal')
    recess(lv, 'z-', -7.5, dict(x=(20.8, 24.0), y=(0.0, 0.10), w=wD), 0.3, 'ConcreteDark', 'LightLineCold')
    recess(lv, 'x-', 19.8, dict(z=(-0.8, 0.8), y=(0.4, 2.0), w=(-4.6, 4.6)), 0.5, 'TileCyan', 'LightAmber')

    # ------------------------------------------------------------------ DG, G: dry side pocket
    lv.edge('D', 'G', 'arcade', 3)
    lv.free(elevation(arch(1.0, 1.4, 1.0, 12, cx=22.4), 'z', (6.7, 15.4), (-1.4, 1.4)), TG, 'DG.core')
    lv.group('G', 'room', (24, 0, 24, 0), 'arcade', 3)
    lv.free(box((21.2, 27.4), (0, 2.8), (14.4, 20.4), (-2.6, 2.6)), TG, 'G.pocket')
    recess(lv, 'y+', 2.8, dict(x=(26.6, 27.2), z=(14.8, 20.0), w=(-2.6, 2.6)), 0.4, 'TileWhite', 'LightDaySoft')
    slab(lv, (25.4, 27.4), (0, 0.45), (14.4, 20.4), (-2.6, 2.6), 'TileGrey')

    # ------------------------------------------------------------------ DA along -X, low arcade back to the first hall
    lv.edge('D', 'A', 'arcade', 5)
    z3 = -4.6
    lv.free(elevation(arch(1.3, 1.3, 1.3, 16, cx=z3), 'x', (6.8, 20.7), (-1.6, 1.6)), T, 'DA.core')
    for xa in (8.8, 12.4, 16.0):
        lv.free(elevation(arch(1.9, 1.4, 1.6, 18, cx=z3), 'x', (xa, xa + 2.4), (-2.2, 2.2)), T, None, map=False)
        recess(lv, 'z+', z3 + 1.9, dict(x=(xa + 0.3, xa + 2.1), y=(0.5, 1.5), w=(-1.8, 1.8)), 0.5, 'TileCyan', 'LightTeal')

    # ------------------------------------------------------------------ CE: +Z down to 0
    lv.edge('C', 'E', 'arcade', 5)
    x4 = 22.0
    lv.free(elevation(arch(1.2, 1.6 + f, 1.2, 14, cx=x4, y0=0.0), 'z', (6.0, 19.2), (22.2, 25.8)), T, 'CE.core')
    stairs(lv, 'z', -1, 14.6, (x4 - 1.25, x4 + 1.25), (22.15, 25.85), 0.0, 12, rise=0.15, tread=0.30, mats='TileWhite', base=-0.02, landing=5.1)
    recess(lv, 'x-', x4 - 1.2, dict(z=(11.2, 14.4), y=(2.5, 3.2), w=(22.6, 25.4)), 0.5, 'TileCyan', 'LightTeal')

    # ------------------------------------------------------------------ E: white rotunda, stairs along its wall to a round-headed niche
    lv.group('E', 'room', (24, 0, 24, 24), 'white', 5)
    wE = (18.8, 29.2)
    ex, ez = 23.2, 24.0
    dome(lv, (ex, ez), 6.2, 0.0, 4.2, 4.4, wE, TW, seg=28, rings=5, name='E.rotunda')
    lv.free(plan(disc(1.5, 24, ex, ez), (8.0, 10.8), (19.6, 28.4)), {'*': 'TileWhite', 'vault': 'TileWhite', 'ceil': 'LightDay'}, 'E.oculus', map=False)
    pool(lv, disc(2.3, 24, ex, ez), (21.0, 27.0), 0.0, level=-0.12, depth=1.1, water='WaterClear', tile='TileWhite')
    u = 3.1
    wind(lv, ex, ez, 4.75, 6.15, 0.0, u, 284, 140, wE, 'TileWhiteDry', rail='inner', name='E.wind', th=0.12)
    arc_slab(lv, (ex, 0, ez, 0), 4.75, 6.3, 63.5, 106, (u - 0.3, u), wE, 'TileWhiteDry', seg=4, name='E.landing')
    arc_slab(lv, (ex, 0, ez, 0), 4.75, 4.87, 63.5, 106, (u - 0.3, u + 0.95), wE, 'TileWhiteDry', seg=4)
    arc_slab(lv, (ex, 0, ez, 0), 4.75, 6.3, 104.6, 106.4, (u - 0.3, u + 0.95), wE, 'TileWhiteDry', seg=1)
    lv.free(elevation(arch(1.05, 1.9, 1.05, 14, cx=ex - 0.2, y0=u), 'z', (29.0, 32.6), (20.4, 27.6)), {**TW, 'end+': 'LightDaySoft'}, 'E.niche', map=False)
    lv.sound('water_low', (ex, 0, ez, 24), 12, .5)

    # ------------------------------------------------------------------ EF along +W
    lv.edge('E', 'F', 'arcade', 5)
    x5, z5 = 21.0, 27.2
    funnel(lv, 29.2, 32.4, (19.4, 23.0, 0, 2.75, 25.4, 28.8), (x5 - 1.2, x5 + 1.2, 0, 2.8, z5 - 1.2, z5 + 1.2), TW, 'EF.funnel')
    pas = Passage((x5, 0, z5, 31.8), (x5, 0, z5, 44.6))
    lv.free(pas.cell(arch(1.2, 1.6, 1.2, 16), (0.0, 12.8), 1.2), T, 'EF.core')
    for a in (2.4, 5.6, 8.8):
        lv.free(pas.cell(arch(1.8, 1.7, 1.8, 18), (a, a + 2.2), 1.8), T, None, map=False)
        recess(lv, 'x+', x5 + 1.8, dict(y=(0.6, 1.5), z=(z5 - 1.2, z5 + 1.2), w=(31.8 + a + 0.2, 31.8 + a + 2.0)), 0.5, 'TileCyan', 'LightTeal')

    # ------------------------------------------------------------------ F: a small dome with the compass, exit
    lv.group('F', 'goal', (24, 0, 24, 48), 'pool', 5)
    wF = (43.6, 52.4)
    fx, fz = 21.4, 27.6
    dome(lv, (fx, fz), 4.1, 0.0, 2.3, 2.6, wF, T, seg=24, rings=4, name='F.dome')
    lv.free(plan(disc(0.8, 18, fx, fz), (4.4, 6.6), (44.4, 51.6)), {'*': 'TileWhite', 'vault': 'TileWhite', 'ceil': 'LightDay'}, 'F.oculus', map=False)
    ribs(lv, (fx, 0, fz, 0), EX, EZ, EW, 4.1, (-30, -8, 14, 168, 190, 212), (0.7, 2.1), (44.4, 51.6), half=0.14, depth=0.45, light='LightTeal', mats='TileWhite')
    lv.checkpoint((20.4, 0, 27.0, 46.0))
    compass_station(lv, 'C07', (20.8, 0, 26.6, 48.0), -EZ, [('A', (0, 0, 0, 0), 3)], 15, 'G.C07', mark='LightMark', sym=3, mat='TileWhiteDry')
    lv.edge('F', 'X', 'arcade', 5)
    lv.group('X', 'exit', (24, 0, 36, 48), 'white', 0)
    e = exit_passage(lv, (22.6, 0, 31.2, 48.0), EZ, 7.4, group='X', mats=T, a=0.95, h=2.6)
    slab_gate(lv, 'G.C07', 'F', 'X', e, 1.4, 1.8, 0.95, 2.6, 1.25)

    lv.view('entry', (sx, 0, -8.0, 0), -12, 4)
    lv.view('pool', (3.4, 0, -3.0, 0), -48, 4)
    lv.view('flight', (x0, 0, z0, 10.8), 0, 8, turns=[('fn', 90)])
    lv.view('twin', (-7.0, f, 8.6, 24), 152, 12)
    lv.view('gallery', (2.6, f, -8.6, 24), -30, 4)
    lv.view('landing', (-3.6, q, -0.4, 24), 20, 14)
    lv.view('upper', (19.8, f, -4.6, 24), 40, 10)
    lv.view('ring', (17.4, f, 0.6, 24), 80, 8)
    lv.view('crypt', (27.6, 0, -6.4, 0), -28, 2)
    lv.view('dry', (22.6, 0, 14.8, 0), 20, 0)
    lv.view('white', (21.6, 0, 18.8, 24), 22, 14)
    lv.view('niche', (ex - 0.2, u, 30.4, 24), 180, -16)
    lv.view('compass', (21.8, 0, 30.6, 48), 188, 2)
    lv.go((sx, 0, -6.0, 0), (3.6, 0, -1.6, 0), (x0, 0, z0, 2), (x0, 0, z0, 12.6), (x0, f, z0, 18.0), (3.2, f, 2.2, 21.4), (6.4, f, 2.2, 23), (6.4, f, z1, 24), (17.6, f, z1, 24), (19.2, f, -4.2, 24), (17.6, f, 0.0, 24), (19.2, f, 4.4, 24), (x4, f, 6.4, 24),
          (x4, 0, 17.6, 24), (21.2, 0, 20.4, 24), (19.8, 0, 24.0, 24), (x5, 0, z5, 24.6), (x5, 0, z5, 28.6), (x5, 0, z5, 45.6), (20.8, 0, 28.8, 48))
    lv.go((20.8, 0, 26.58, 48), tol=0.045)
    lv.act('compass', 'C07')
    lv.act('basis')
    lv.go((20.8, 0, 28.6, 48), (22.6, 0, 30.2, 48), (22.6, 0, 36.4, 48))
    lv.act('exit')
    return lv
