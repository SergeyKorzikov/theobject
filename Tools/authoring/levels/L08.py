"""L08 Arch - the pool complex.  Cell about 44 m.  Two diagonals (+z +w) and (+z -w), key C turned in ZW."""
from kit import *
from spec import *
from to4author import *


def build():
    lv = Level('L08', 'Arch', 44)
    lv.abilities = ['walk', 'yaw', 'visual_pitch', 'move_n', 'rotate_fn', 'rotate_rn', 'object']
    lv.mood('narrow', key=.095, fogColor=[.02, .052, .06], fogDensity=.005)
    lv.mood('basin', key=.11, fogColor=[.022, .075, .088], fogDensity=.0042, tint=[.97, 1.0, 1.02], bloom=1.1)
    lv.mood('hall', key=.12, fogColor=[.035, .095, .105], fogDensity=.0032, tint=[.98, 1.0, 1.01], bloom=1.1)
    lv.mood('goal', key=.14, fogColor=[.08, .12, .12], fogDensity=.0035)
    T = {'floor': 'TileCyan', 'ceil': 'TileCyan', 'wall': 'TileCyan', 'vault': 'TileCyan', '*': 'TileCyan'}
    TT = {'floor': 'TileTeal', 'ceil': 'TileTeal', 'wall': 'TileTeal', 'vault': 'TileTeal', '*': 'TileTeal'}
    TW = {'floor': 'TileWhite', 'ceil': 'TileWhite', 'wall': 'TileWhite', 'vault': 'TileWhite', '*': 'TileWhite'}

    # ------------------------------------------------------------------ A: 3 x 10 x 3
    lv.group('A', 'start', (6, 0, 0, 0), 'narrow', 5, landmark=True)
    lv.start = V(6, 0, -6.2, 0)
    entry(lv, -7.4, -5.2, x=6, mats=T, h=2.5, a=0.95, ht=1.6)
    wA = (-3.0, 4.2)
    lv.free(elevation(arch(1.5, 1.6, 1.4, 16, cx=6.0), 'z', (-6.0, 4.6), wA), T, 'A.room')
    lv.checkpoint((6, 0, -5.2, 0))
    lv.landmark('A', (6, 0, 0, 0), 1)
    recess(lv, 'x-', 4.5, dict(z=(-5.4, 4.2), y=(0.0, 0.10), w=wA), 0.25, 'ConcreteDark', 'LightLineCold')
    recess(lv, 'z+', 4.6, dict(x=(5.1, 6.9), y=(0.9, 2.2), w=(-2.6, 3.8)), 0.6, 'TileCyan', 'LightTeal')

    # ------------------------------------------------------------------ AB along +W
    lv.edge('A', 'B', 'narrow', 5)
    pas = Passage((6, 0, -2.4, 3.4), (6, 0, -2.4, 24.6))
    lv.free(pas.cell(arch(1.2, 1.5, 1.2, 14), (0.0, 22.2), 1.4), T, 'AB.core')
    for a0, r0 in ((2.6, 1.9), (8.4, 2.4), (14.6, 1.9)):
        lv.free(pas.cell(arch(r0, 1.5, r0, 18), (a0, a0 + 3.6), 2.2), T if a0 != 8.4 else TT, None, map=False)
        recess(lv, 'y-', 0, dict(x=(6 - r0 + 0.12, 6 - r0 + 0.24), z=(-4.2, -0.6), w=(3.4 + a0 + 0.3, 3.4 + a0 + 3.3)), 0.08, 'ConcreteDark', 'LightLineCold')

    # ------------------------------------------------------------------ B: 20 x 30 x 9, basin under massive arches
    lv.group('B', 'room', (0, 0, 0, 34), 'basin', 5)
    wB = (23.4, 45.6)
    lv.free(elevation(bowed(-10, 10, 0, 7.0, 'top', 2.0, 22), 'z', (-15, 15), wB), T, 'B.hall', texel=0.7)
    pool(lv, poly([(-9.0, -13.6), (1.9, -13.6), (1.9, 9.6), (-9.0, 9.6)]), (24.4, 44.6), 0.0, level=-0.16, depth=2.2, water='WaterDeep', tile='TileTeal', kmat='TileCyan', kerbw=False)
    arcade(lv, 'x', -6.6, 1.5, [(-4.2, 3.7, 1.6), (5.6, 2.7, 1.7)], (-10, 10), 0.0, 9.2, wB, T, seg=16, map=True)
    arcade(lv, 'x', 2.6, 1.5, [(-5.2, 3.1, 1.8), (4.2, 3.6, 1.3)], (-10, 10), 0.0, 9.2, (23.4, 41.0), T, seg=16, map=True)
    recess(lv, 'x-', -10, dict(z=(-13, 13.0), y=(3.6, 4.0), w=(24.0, 45.0)), 0.5, 'TileWhite', 'LightTeal')
    recess(lv, 'z-', -15, dict(x=(-8.6, -0.6), y=(0.5, 3.4), w=(24.0, 45.0)), 1.2, 'TileWhite', 'LightTeal')
    skylight(lv, (4.0, 8.4), (7.4, 11.6), (25.0, 44.0), 8.2, 2.6, 'LightDaySoft', 'TileWhite')
    lv.checkpoint((6.0, 0, -2.0, 26.0))
    lv.sound('pool_roomtone', (-3, 1.5, 0, 34), 34, .8)
    lv.sound('drip', (-3, 0, -2, 34), 18, .6, gap=(5, 16))

    # ------------------------------------------------------------------ BC: the (+z +w) diagonal with a ramp of 2.4 m
    lv.edge('B', 'C', 'narrow', 5)
    f = 2.4
    P0, P1 = V(5.2, 0, 14.4, 45.0), V(5.2, f, 30.4, 61.0)
    pb = passage(lv, P0, P1, arch(1.5, 1.8, 1.5, 16), 1.25, T, ext=(1.6, 2.4), name='BC.core')
    L = pb.len
    for a0 in (3.6, 10.4, 17.2):
        taper_bay(lv, pb, a0, a0 + 3.4, 0.8, rect(-1.5, 1.5, 0, 3.0), rect(-2.1, 2.1, 0, 3.0), (1.25, 1.6), TT)
        seam(lv, pb, (a0 + 0.9, a0 + 2.5), 'left', (0.3, 0.4), (-1.5, 1.5), depth=0.14, hs=2.1, light='LightLineCold')
    seam(lv, pb, (1.2, L - 0.3), 'floor', 0.0, (-1.2, 1.2), depth=0.07, s=(1.30, 1.38), light='LightLineCold')

    # ------------------------------------------------------------------ C: 48 x 36 x 18
    lv.group('C', 'room', (0, f, 46, 70), 'hall', 4)
    wC = (59.0, 83.0)
    lv.free(elevation(bowed(29, 65, f, f + 10.5, 'top', 7.5, 30), 'x', (-24, 24), wC), T, 'C.hall', texel=0.9, texelW=1.8)
    kw = dict(level=-0.16, depth=2.6, water='WaterDeep', tile='TileTeal', kmat='TileCyan', kerbw=False)
    wP = (60.0, 82.0)
    pool(lv, poly([(-23.0, 36.0), (-14.2, 36.0), (-14.2, 60.0), (-23.0, 60.0)]), wP, f, **kw)
    pool(lv, poly([(-7.0, 36.0), (8.6, 36.0), (8.6, 60.0), (-7.0, 60.0)]), wP, f, **kw)
    # island and spiral around a white column
    sx, sz, h0 = -10.6, 50.6, 4.2
    column(lv, sx, sz, 1.15, (f, f + 14.2), wC, 'TileWhite', seg=28, map=True)
    ytop, aend = spiral(lv, sx, sz, 1.10, 3.0, f, 12, wC, a0=-100, da=-22.0, rise=0.15, thick=0.22, mats='TileWhite')
    a = math.radians(aend)
    slab(lv, (-24.6, sx - 1.0), (h0 - 0.28, h0), (sz - 0.2, sz + 2.9), wC, {'*': 'TileWhite'}, name='C.bridge', map=True)
    glass_rail(lv, 'x', sz - 0.16, (-24.0, sx - 3.0), h0, wC)
    glass_rail(lv, 'x', sz + 2.86, (-24.0, sx - 1.0), h0, wC)
    # oculus above the spiral
    lv.free(plan(disc(3.4, 26, sx, sz), (f + 14.0, f + 21.0), (60.5, 81.5)), {'*': 'TileWhite', 'ceil': 'LightDay', 'wall': 'TileWhite'}, 'C.oculus', map=False)
    # great arcade between the basins and the eastern aisle, dark arches behind the water
    arcade(lv, 'z', 11.2, 1.9, [(35.2, 3.6, 3.4), (44.6, 4.2, 3.0), (54.6, 4.2, 3.0)], (29, 65), f, f + 18.2, wC, T, seg=16, map=True)
    for (c0, a0, s0, w0) in ((-17.6, 3.4, 2.2, (60, 82)), (-3.4, 2.4, 3.6, (60, 74)), (3.6, 2.6, 1.4, (62, 82))):
        blind_arch(lv, 'z+', 65, c0, a0, s0, f, w0, 3.2, TT, 16)
    for (c0, a0, s0, w0) in ((35.6, 2.2, 1.5, (60, 82)), (42.4, 1.7, 4.4, (60, 70))):
        blind_arch(lv, 'x-', -24, c0, a0, s0, f, w0, 2.6, TT, 14)
    blind_arch(lv, 'x+', 24, 36.4, 2.4, 2.4, f, (60, 82), 3.0, TT, 14)
    blind_arch(lv, 'x+', 24, 57.8, 2.0, 4.8, f, (66, 82), 3.0, TT, 14)
    recess(lv, 'x-', -24, dict(z=(32.0, 62.0), y=(f + 8.6, f + 9.2), w=(60, 82)), 0.7, 'TileWhite', 'LightTeal')
    recess(lv, 'z-', 29, dict(x=(-22.0, 2.0), y=(f + 0.0, f + 0.12), w=(60, 82)), 0.3, 'ConcreteDark', 'LightLineCold')
    recess(lv, 'z+', 65, dict(x=(13.6, 23.0), y=(f + 2.6, f + 5.6), w=(60, 82)), 1.4, 'TileWhite', 'LightTeal')
    for c0 in (33.0, 60.0):
        column(lv, 18.4, c0, 0.8, (f, f + 18.2), wC, 'TileWhite', seg=24, map=True)
    lv.checkpoint((4.8, f, 32.6, 64.0), r=2.4)
    lv.sound('pool_roomtone', (0, f + 4, 47, 71), 52, .9)
    lv.sound('water_low', (1, f, 48, 71), 24, .7)
    lv.sound('drip', (-18, f, 47, 71), 22, .7, gap=(6, 18))

    # ------------------------------------------------------------------ CF, F: lookout at +4.2
    lv.edge('C', 'F', 'narrow', 5)
    lv.free(elevation(arch(1.3, 1.5, 1.2, 14, cx=sz + 1.35, y0=h0), 'x', (-27.6, -23.2), (64.0, 78.0)), T, 'CF.core')
    lv.group('F', 'room', (-30, h0, 48, 71), 'basin', 5)
    lv.free(box((-33.6, -26.8), (h0, h0 + 4.4), (47.6, 57.0), (63.0, 79.0)), TT, 'F.balcony')
    recess(lv, 'x-', -33.6, dict(z=(48.4, 56.2), y=(h0 + 1.1, h0 + 3.2), w=(63.6, 78.4)), 1.1, 'TileWhite', 'LightTeal')

    # ------------------------------------------------------------------ CD: +x, down 1.8
    lv.edge('C', 'D', 'narrow', 5)
    g = 0.6
    zc = 46.6
    lv.free(elevation(arch(1.5, 1.9 + f - g, 1.5, 16, cx=zc, y0=g), 'x', (23.2, 34.0), (73.6, 78.4)), T, 'CD.core')
    stairs(lv, 'x', -1, 29.4, (zc - 1.5, zc + 1.5), (73.6, 78.4), g, 12, rise=0.15, tread=0.32, mats='TileWhite', base=g, landing=3.2)
    recess(lv, 'z-', zc - 1.5, dict(x=(24.6, 32.6), y=(3.4, 3.5), w=(74.0, 78.0)), 0.16, 'ConcreteDark', 'LightLineCold')

    # ------------------------------------------------------------------ D: 22 x 28 x 11, key C
    lv.group('D', 'room', (44, g, 44, 78), 'hall', 4)
    wD = (67.0, 89.0)
    lv.free(elevation(bowed(33, 55, g, g + 8.4, 'top', 2.6, 24), 'z', (30, 58), wD), T, 'D.hall', texel=0.8, texelW=1.6)
    pool(lv, poly([(35.0, 31.4), (43.4, 31.4), (43.4, 42.4), (35.0, 42.4)]), (68.0, 88.0), g, **kw)
    arcade(lv, 'x', 43.6, 1.5, [(37.6, 3.0, 3.2), (48.8, 4.2, 2.6)], (33, 55), g, g + 11.2, (67.0, 80.4), T, seg=16, map=True)
    for (c0, a0, s0, y0, w0) in ((36.4, 1.4, 1.5, g, (68, 88)), (40.6, 1.2, 1.4, g + 3.6, (68, 80)), (52.6, 1.1, 1.3, g + 2.4, (76, 88))):
        blind_arch(lv, 'z+', 58, c0, a0, s0, y0, w0, 2.4, TT, 14)
    blind_arch(lv, 'x+', 55, 34.6, 2.0, 2.4, g, (68, 88), 2.2, TT, 14)
    skylight(lv, (46.6, 53.4), (46.6, 54.0), (69.0, 87.0), g + 9.6, 4.6, 'LightDay', 'TileWhite')
    recess(lv, 'x-', 33, dict(z=(31.0, 41.0), y=(g + 3.8, g + 4.3), w=(68, 88)), 0.5, 'TileWhite', 'LightTeal')
    lv.checkpoint((36.2, g, zc, 76.0))
    lv.sound('drip', (39, g, 37, 78), 16, .6, gap=(7, 18))
    home = V(50.0, g + 1.5, 50.2, 78.0)
    key_station(lv, 'C', home, (55.48, g + 1.5, 50.2, 78.0), KEYS['C'], 'G.C', floor=g, wallmat='MetalDark', plinth='TileWhite', curb='MetalDark')
    lv.light((50.0, 8.0, 48.4, 78.0), [.93, 1.0, 1.0], 420, 11.0, dir=(0, -1, .25, 0), inner=13, outer=29, rank=3)

    # ------------------------------------------------------------------ DE: the (+z -w) diagonal, gate, E, exit
    lv.edge('D', 'E', 'narrow', 5)
    Q0, Q1 = V(45.2, g, 58.0, 72.0), V(45.2, 0, 71.0, 59.0)
    core = arch(1.4, 1.7, 1.4, 16)
    pe = passage(lv, Q0, Q1, core, 1.25, T, ext=(2.2, 2.2), name='DE.core')
    slab_gate(lv, 'G.C', 'D', 'E', pe, 3.2, 3.6, 1.4, 3.1, 1.25)
    seam(lv, pe, (4.6, pe.len - 1.4), 'floor', 0.0, (-1.2, 1.2), depth=0.07, s=(1.20, 1.28), light='LightLineCold')
    lv.group('E', 'goal', (44, 0, 78, 50), 'goal', 5)
    wE = (44.0, 60.6)
    lv.free(elevation(bowed(39.4, 51.4, 0, 4.8, 'top', 1.2, 20), 'z', (69.6, 85.0), wE), TW, 'E.room')
    pool(lv, disc(2.6, 24, 47.2, 78.0), (46.0, 58.0), 0.0, level=-0.12, depth=1.1, water='WaterClear', tile='TileWhite')
    skylight(lv, (44.8, 50.0), (75.4, 80.6), (46, 58), 5.6, 2.6, 'LightDay', 'TileWhite')
    lv.group('X', 'exit', (44, 0, 88, 50), 'goal', 0)
    exit_passage(lv, (42.0, 0, 84.4, 52.0), EZ, 5.6, group='X', mats=TW, a=0.95, h=2.7)
    lv.link('E', 'X')

    lv.view('entry', (6, 0, -5.6, 0), 0, 0)
    lv.view('basin', (7.4, 0, -13.4, 34), -26, 2)
    lv.view('arches', (8.6, 0, 12.6, 30), -152, 2)
    lv.view('great', (5.2, f, 31.4, 64), -28, 8)
    lv.view('spiral', (-11.0, f, 37.0, 70), 2, 8)
    lv.view('aisle', (20.4, f, 30.4, 76), -16, 8)
    lv.view('lookout', (-27.0, h0, 52.0, 71), 94, -8)
    lv.view('hall2', (34.2, g, 46.6, 76), 70, 4)
    lv.view('key', (46.4, g, 50.2, 78), 90, -2)
    lv.view('goal', (40.6, 0, 70.6, 52), 30, 2)
    lv.go((6, 0, -2.4, 0), (6, 0, -2.4, 25.4), (6.8, 0, -1.0, 30), (5.2, 0, 4.6, 36), (5.2, 0, 13.2, 43.8))
    lv.act('turn', '', (1, 45))
    lv.go((5.2, 0, 14.6, 45.2), (5.2, f, 31.6, 62.2))
    lv.act('basis')
    lv.go((4.0, f, 33.0, 68), (14.8, f, 35.2, 74), (20.6, f, 42.0, 76), (22.4, f, zc, 76), (25.2, f, zc, 76), (33.2, g, zc, 76), (41.6, g, 47.6, 76.4), (48.02, g, 50.2, 78.0))
    lv.act('key', 'C', (2, 3, 90))
    lv.act('basis')
    lv.go((46.0, g, 52.0, 76), (45.2, g, 56.4, 73.6))
    lv.act('turn', '', (1, -45))
    lv.go((45.2, g, 57.8, 72.2), (45.2, 0, 72.0, 58.0))
    lv.act('basis')
    lv.go((42.0, 0, 74.6, 54), (42.0, 0, 83.6, 52))
    lv.act('exit')
    return lv
