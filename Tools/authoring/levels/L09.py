"""L09 Joint - a mechanical arcade.  Cell 30 m.  Key B needs XW and YZ, its socket stands on the XW diagonal.
Split decks, flying bridges, stairs that lean into W and a belvedere whose columns turn while the observer moves along W."""
from kit2 import *
from spec import *


def build():
    lv = Level('L09', 'Joint', 30)
    lv.abilities = ['walk', 'yaw', 'visual_pitch', 'move_n', 'rotate_fn', 'rotate_rn', 'object']
    lv.mood('cold', key=.11, fogColor=[.035, .042, .050], fogDensity=.0035)
    lv.mood('arcade', key=.13, fogColor=[.06, .07, .08], fogDensity=.0032)
    lv.mood('hall', key=.12, fogColor=[.060, .068, .075], fogDensity=.0028)
    lv.mood('goal', key=.14, fogColor=[.09, .095, .10], fogDensity=.003)
    S = {'floor': 'ConcreteFloor', 'ceil': 'ConcreteLight', 'wall': 'ConcreteLight', 'vault': 'ConcreteLight', '*': 'ConcreteLight'}
    C = {'floor': 'ConcreteFloor', 'ceil': 'ConcreteDark', 'wall': 'ConcreteWall', 'vault': 'ConcreteLight', '*': 'ConcreteWall'}
    D = {'floor': 'ConcreteFloorDark', 'ceil': 'ConcreteDark', 'wall': 'ConcreteDark', 'vault': 'ConcreteDark', '*': 'ConcreteDark'}
    M = {'ceil': 'MetalFloor', '*': 'MetalDark'}

    # ------------------------------------------------------------------ A: 4 x 10 x 3
    lv.group('A', 'start', (0, 0, 0, 0), 'cold', 0, landmark=True)
    lv.start = V(0.6, 0, -5.0, 0)
    entry(lv, -6.2, -3.6, x=0.6, mats=S, h=2.6, a=0.95, ht=1.6)
    wA = (-2.8, 2.8)
    lv.free(box((-2, 2), (0, 3), (-4.6, 5.4), wA), C, 'A.room')
    lv.checkpoint((0.6, 0, -4.0, 0))
    lv.landmark('A', (0, 0, 0, 0), 2)
    for z in (-2.6, 0.2, 3.0):      # beams cross the passage at three heights
        slab(lv, (-2, 2), (2.52, 2.78), (z - 0.11, z + 0.11), wA, 'MetalDark')
        slab(lv, (-2, 2), (2.80, 2.84), (z - 0.17, z + 0.17), wA, 'MetalBrushed')
    recess(lv, 'x-', -2, dict(z=(-4.2, 5.0), y=(0.0, 0.09), w=wA), 0.25, 'ConcreteDark', 'LightLineCold')

    # ------------------------------------------------------------------ AB: +1.5
    lv.edge('A', 'B', 'cold', 0)
    f = 1.5
    lv.free(box((-1.2, 2.0), (0, f + 3.0), (4.6, 21.4), (-1.8, 1.8)), S, 'AB.core')
    stairs(lv, 'z', 1, 7.4, (-1.2, 2.0), (-1.8, 1.8), 0.0, 10, rise=0.15, tread=0.32, mats='ConcreteLight', base=0.0, landing=11.2)
    for z in (6.2, 11.8, 15.4, 19.0):
        slab(lv, (-1.2, 2.0), (f + 2.35, f + 2.6), (z - 0.1, z + 0.1), (-1.8, 1.8), 'MetalDark')
    window(lv, 'x+', 2.0, dict(z=(12.6, 18.4), y=(f + 0.0, f + 1.1), w=(-1.6, 1.6)), 0.9, 'LightDaySoft', 'ConcreteLight')

    # ------------------------------------------------------------------ B: a deck in a void, 13 x 20 x 21, arcade of two tiers
    lv.group('B', 'room', (0, f, 30, 0), 'arcade', 2)
    wB = (-5.6, 5.6)
    b0, b1 = f - 7.0, f + 14.0
    T = {'ceil': 'ConcreteFloor', '*': 'ConcreteLight'}
    lv.free(box((-5, 8), (b0, b1), (20.4, 40.4), wB), C, 'B.void', texel=0.65, texelW=1.4)
    slab(lv, (-3.4, 4.6), (f - 0.6, f), (20.4, 40.4), wB, T, name='B.deck', map=True)
    arcade(lv, 'z', 3.4, 1.2, [(24.6, 2.2, 2.4), (30.2, 1.6, 2.6), (36.0, 1.9, 3.0)], (20.4, 40.4), f, f + 6.4, wB, S, seg=14, map=True)
    arcade(lv, 'z', 3.6, 0.8, [(22.6, 1.1, 2.2), (26.2, 1.1, 2.6), (29.8, 1.1, 3.0), (33.4, 1.1, 3.4), (37.0, 1.1, 3.8)], (20.4, 40.4), f + 6.4, b1, wB, S, seg=10)
    arcade(lv, 'z', 3.4, 1.2, [(25.4, 3.4, 1.6), (34.6, 3.6, 1.6)], (20.4, 40.4), b0, f - 0.6, wB, D, seg=12)
    slab(lv, (4.5, 8), (f - 0.4, f), (28.9, 31.5), wB, T, name='B.bridge', map=True)
    for (za, zb) in ((22.3, 26.9), (34.0, 38.0)):
        glass_rail(lv, 'z', 4.3, (za, zb), f, wB)
    bar_rail(lv, 'z', -3.34, (20.4, 40.4), f, wB)
    for z in (28.97, 31.43):
        bar_rail(lv, 'x', z, (4.6, 8.0), f, wB)
    for k, z in enumerate((23.0, 27.6, 33.2, 38.4)):
        y = f + (4.6, 7.4, 5.2, 9.1)[k]
        slab(lv, (-5, 8), (y, y + 0.34), (z - 0.13, z + 0.13), wB, 'MetalDark')
        slab(lv, (-5, 8), (y + 0.34, y + 0.39), (z - 0.21, z + 0.21), wB, 'MetalBrushed')
        slab(lv, (-5, 8), (y - 0.05, y), (z - 0.21, z + 0.21), wB, 'MetalBrushed')
    # mute flights cross the void; the second one leans into W and glides when the observer does
    flight(lv, (-5.2, f + 4.4, 35.4, 0), (3.5, f + 8.9, 35.4, 0), 0.75, 5.7, T, soffit=0.34, rise=0.17, name='B.mute')
    flight(lv, (-5.4, f + 8.6, 22.0, -6.4), (3.7, f + 12.8, 30.0, 6.4), 0.8, 1.9, T, soffit=0.34, rise=0.17, name='B.leaning')
    window(lv, 'x+', 8, dict(z=(21.8, 27.8), y=(f + 1.2, f + 12.4), w=(-5.0, 5.0)), 1.2, 'LightDay', 'ConcreteLight', mull=3)
    recess(lv, 'x+', 8, dict(z=(33.6, 39.0), y=(b0 + 0.6, b0 + 3.4), w=(-5.0, 5.0)), 1.4, 'ConcreteDark', 'LightWarmSoft')
    recess(lv, 'x-', -5, dict(z=(21.0, 39.8), y=(b0, b0 + 0.12), w=wB), 0.28, 'ConcreteDark', 'LightLineCold')
    lv.checkpoint((0.6, f, 23.4, 0))
    lv.sound('vent_loop', (0, f + 7, 34, 0), 30, .6)

    # ------------------------------------------------------------------ BE, E: a corridor that ends above a luminous shaft
    lv.edge('B', 'E', 'cold', 1)
    lv.free(box((7.2, 23.2), (f, f + 2.4), (29.0, 31.4), (-1.8, 1.8)), D, 'BE.core')
    for x in (10.4, 14.0, 17.6):
        recess(lv, 'z+', 31.4, dict(x=(x, x + 2.0), y=(f, f + 2.0), w=(-1.4, 1.4)), 0.7, 'ConcreteLight', 'LightDayLow')
        slab(lv, (x - 0.7, x - 0.5), (f, f + 2.4), (31.1, 31.4), (-1.8, 1.8), 'MetalDark')
    lv.group('E', 'room', (30, f, 30, 0), 'cold', 4)
    wE = (-3.4, 3.4)
    lv.free(elevation(bowed(22.4, 34.4, f - 15.0, f + 10.0, 'top', 3.4, 18), 'z', (23.4, 36.8), wE), C, 'E.shaft', texel=0.7)
    slab(lv, (22.4, 27.4), (f - 0.5, f), (23.4, 36.8), wE, T, name='E.gallery', map=True)
    slab(lv, (22.4, 24.0), (f - 15.0, f - 0.5), (23.4, 36.8), wE, 'ConcreteDark')
    glass_rail(lv, 'z', 27.34, (23.4, 36.8), f, wE)
    for y, z in ((f - 5.2, 26.0), (f - 9.0, 33.2), (f + 5.4, 28.6)):
        slab(lv, (22.4, 34.4), (y, y + 0.6), (z - 0.5, z + 0.5), wE, 'ConcreteLight')
    flight(lv, (34.6, f - 8.4, 35.8, 0), (24.0, f - 3.2, 35.8, 0), 0.9, 3.5, T, soffit=0.34, rise=0.17, name='E.mute')
    recess(lv, 'x+', 34.4, dict(z=(25.0, 35.2), y=(f - 14.0, f + 8.6), w=(-3.0, 3.0)), 1.6, 'ConcreteLight', 'LightDaySoft')
    for z in (27.4, 30.0, 32.6):
        slab(lv, (34.5, 34.9), (f - 15.0, f + 10.0), (z - 0.16, z + 0.16), wE, 'ConcreteLight')

    # ------------------------------------------------------------------ BC along -W
    lv.edge('B', 'C', 'cold', 0)
    funnel(lv, -5.6, -9.4, (-4.2, 2.8, f, f + 4.2, 32.6, 39.6), (-2.4, 0.4, f, f + 2.9, 34.6, 37.4), C, 'BC.funnel')
    pas = Passage((-1.0, f, 36.0, -8.8), (-1.0, f, 36.0, -22.0))
    lv.free(pas.cell(rect(-1.4, 1.4, 0, 2.9), (0, 13.2), 1.4), D, 'BC.core')
    for a0 in (1.4, 4.4, 7.4, 10.4):
        lv.solid(pas.slab((a0, a0 + 0.22), (-1.4, 1.4), (2.50, 2.74), (-1.4, 1.4)), 'MetalDark', 'BC.beam')
        recess(lv, 'x-', -2.4, dict(y=(f + 0.2, f + 2.3), z=(35.95, 36.05), w=(-8.8 - a0 - 2.3, -8.8 - a0 - 0.7)), 0.14, 'ConcreteDark', 'LightLineCold')

    # ------------------------------------------------------------------ C: 9 x 14 x 5
    lv.group('C', 'room', (0, f, 30, -30), 'cold', 1)
    wC = (-38.4, -21.2)
    lv.free(elevation(quarter(-4.5, 4.5, f, f + 9.5, 7.0, 'left', 16), 'z', (25.0, 39.0), wC), {**C, 'ceil': 'ConcreteLight'}, 'C.room')
    for z in (27.0, 30.6):
        slab(lv, (-4.5, 4.5), (f + 4.1, f + 4.4), (z - 0.12, z + 0.12), wC, 'MetalDark')
    window(lv, 'z-', 25.0, dict(x=(1.6, 3.4), y=(f + 0.0, f + 8.8), w=(-37.4, -22.0)), 1.4, 'LightDay', 'ConcreteLight')
    recess(lv, 'x-', -4.5, dict(z=(25.4, 38.6), y=(f, f + 0.09), w=wC), 0.3, 'ConcreteDark', 'LightLineCold')

    # ------------------------------------------------------------------ CK: +x and down into the hall
    lv.edge('C', 'K', 'cold', 1)
    zc = 33.4
    lv.free(elevation(arch(1.6, 1.7 + f, 1.6, 16, cx=zc), 'x', (3.6, 16.4), (-32.6, -27.4)), S, 'CK.core')
    stairs(lv, 'x', -1, 12.2, (zc - 1.6, zc + 1.6), (-32.6, -27.4), 0.0, 10, rise=0.15, tread=0.32, mats='ConcreteLight', base=0.0, landing=6.0)

    # ------------------------------------------------------------------ K: 30 x 24 x 14, side platforms +3
    lv.group('K', 'room', (30, 0, 30, -30), 'hall', 4)
    wK = (-39.0, -21.0)
    top = 17.0
    lv.free(elevation(bowed(18, 42, 0, 13.6, 'top', top - 13.6, 24), 'x', (15, 45), wK), {**C, 'vault': 'ConcreteWall'}, 'K.hall')
    hk = (wK[0] + 30, wK[1] + 30)
    m, v = 3.0, 5.1
    W = {'ceil': 'MetalFloor', '*': 'ConcreteLight'}
    slab(lv, (15, 40.0), (m - 0.36, m), (18, 21.2), wK, W, name='K.deck1', map=True)
    stairs(lv, 'z', -1, 27.2, (15, 17.2), wK, 0.0, 20, rise=0.15, tread=0.30, mats='ConcreteLight', base=0.0, soffit=0.28)
    px, pz, pr = 34.5, 28.0, 3.2
    bar_rail(lv, 'x', 21.16, (17.2, px - 0.9), m, wK)
    bar_rail(lv, 'x', 21.16, (px + 0.9, 40.0), m, wK)
    bar_rail(lv, 'z', 39.96, (18, 21.2), m, wK)
    parapet(lv, (17.13, 0, 27.2, -30), (17.13, m, 21.2, -30), hk, h=0.98, th=0.1)
    # belvedere: its floor is a roof, its columns turn with W
    flight(lv, (px, m, 21.18, -30), (px, v, 25.2, -30), 0.9, hk, W, soffit=0.3, rise=0.15, name='K.up')
    for c in (-0.86, 0.86):
        parapet(lv, (px, m, 21.18, -30), (px, v, 25.2, -30), hk, off=c, th=0.08)
    lv.solid(plan(disc(pr + 0.15, 24, px, pz), (v - 0.32, v), wK), W, 'K.roof', map=True)
    lv.solid(plan(disc(pr + 0.25, 24, px, pz), (-0.02, 0.15), wK), {'*': 'ConcreteLight'}, 'K.base')
    c = (px, 0, pz, 0)
    for (a0, a1, n) in ((-72, -17, 4), (17, 252, 14)):
        arc_slab(lv, c, pr, pr + 0.12, a0, a1, (v - 0.02, v + 0.98), wK, 'ConcreteLight', seg=n, name='K.kerb')
    twist(lv, c, pr - 0.25, pr - 0.25, 0.1, v - 0.3, 10, 0.17, wK, 5.0, 1.0, -39.0, 18.0, 'MetalBrushed', 'K.twist')
    slab(lv, (px + pr - 0.2, 45.1), (v - 0.32, v), (pz - 0.95, pz + 0.95), wK, W, name='K.fly', map=True)
    for z in (pz - 0.9, pz + 0.9):
        bar_rail(lv, 'x', z, (px + pr - 0.05, 45.0), v, wK)
    blind_arch(lv, 'x+', 45, pz, 0.9, 1.7, v, (-38.0, -22.0), 2.4, S, 14, back='LightWarmSoft')
    lv.sphere((px, 1.35, pz, -30.0), 1.2, 'Chrome')
    # heavy things under the vault
    slab(lv, (27.0, 45), (8.4, 12.6), (37.4, 42), wK, 'ConcretePanel')
    flight(lv, (14.6, 8.2, 39.4, -30), (27.2, 12.6, 39.4, -30), 0.9, hk, W, soffit=0.34, rise=0.17, name='K.mute')
    for (x, y) in ((20.5, 10.6), (28.5, 12.0), (39.5, 10.2)):
        slab(lv, (x - 0.16, x + 0.16), (y, y + 0.5), (18, 42), wK, 'MetalDark')
        slab(lv, (x - 0.28, x + 0.28), (y + 0.5, y + 0.56), (18, 42), wK, 'MetalBrushed')
        slab(lv, (x - 0.28, x + 0.28), (y - 0.06, y), (18, 42), wK, 'MetalBrushed')
    # two displaced openings of light
    skylight(lv, (22.6, 26.4), (29.0, 36.0), (-37.0, -23.0), 15.4, 4.6, 'LightDay', 'ConcreteLight')
    window(lv, 'z-', 18, dict(x=(31.0, 35.6), y=(6.2, 12.6), w=(-38.0, -22.0)), 1.6, 'LightDay', 'ConcreteLight')
    floor_cove(lv, 'x+', 45, (19.0, 28.0), wK, light='LightLineCold')
    lv.checkpoint((18.8, 0, 33.2, -30.0), r=2.0)
    lv.sound('vent_loop', (30, 13, 34, -30), 40, .6)
    # the pedestal and the oblique socket in the z+ wall
    home, socket = V(24.4, 1.5, 36.8, -30.0), V(24.4, 1.5, 42.75, -30.0)
    key_station(lv, 'B', home, socket, KEYS['B'], 'G.B', floor=0.0)
    lv.light((24.4, 8.4, 34.6, -30.0), [.94, .98, 1.0], 560, 11.5, dir=(0, -1, .26, 0), inner=14, outer=30, rank=3)

    # ------------------------------------------------------------------ KG gate, G, exit
    lv.edge('K', 'G', 'goal', 0)
    zg = 33.0
    q = passage(lv, (45.0, 0, zg, -30), (53.6, 0, zg, -30), arch(1.3, 1.7, 1.3, 16), 1.6, S, ext=(0.9, 0.9), name='KG.core')
    slab_gate(lv, 'G.B', 'K', 'G', q, 1.4, 1.8, 1.3, 3.0, 1.6)
    lv.group('G', 'goal', (60, 0, 30, -30), 'goal', 1)
    lv.free(box((53, 63), (0, 6), (25, 37), (-34.6, -25.4)), C, 'G.room')
    arcade(lv, 'x', 29.0, 0.9, [(56.0, 1.6, 2.6), (60.2, 1.6, 2.6)], (53, 63), 0.0, 6.0, (-34.6, -25.4), S, seg=14, map=True)
    skylight(lv, (53, 63), (25, 26.2), (-34.0, -26.0), 6, 2.4, 'LightDay', 'ConcreteLight', side='z-')
    window(lv, 'z+', 37, dict(x=(54.2, 57.4), y=(2.2, 4.4), w=(-34.0, -26.0)), 0.9, 'LightDaySoft', 'ConcreteLight')
    for x in (55.4, 60.8):
        slab(lv, (x - 0.1, x + 0.1), (4.9, 5.2), (29.9, 37), (-34.6, -25.4), 'MetalDark')
    lv.group('X', 'exit', (60, 0, 38, -30), 'goal', 0)
    exit_passage(lv, (60.2, 0, 36.4, -30), EZ, 5.8, group='X', mats=S, a=0.9, h=2.6)
    lv.link('G', 'X')

    lv.view('entry', (0.6, 0, -4.6, 0), 0, 4)
    lv.view('arcade', (-2.4, f, 21.6, 0), 14, 16)
    lv.view('void', (6.4, f, 30.2, 0), -160, -16)
    lv.view('arcade2', (-2.4, f, 39.2, 0), 156, 14)
    lv.view('shaft', (25.4, f, 25.0, 0), 42, -14)
    lv.view('cold', (2.8, f, 37.8, -30), -158, 12)
    lv.view('hall', (16.2, 0, 34.0, -30), 84, 10)
    lv.view('belvedere', (29.0, 0, 33.4, -30), 138, 6)
    lv.view('belvedere2', (29.0, 0, 33.4, -23), 138, 6)
    lv.view('roof', (34.2, v, 29.6, -30), -60, -6)
    lv.view('deck', (38.4, m, 19.4, -30), -58, 4)
    lv.view('key', (24.4, 0, 33.0, -30), 0, 0)
    lv.view('keyturned', (24.4, 0, 33.4, -30), 0, 0, turns=[('rn', 45)])
    lv.view('goal', (54.6, 0, 34.4, -30), 116, 4)
    lv.go((0.6, 0, 6.6, 0), (0.6, f, 12.4, 0), (0.4, f, 21.6, 0), (-1.0, f, 30.0, 0), (-1.0, f, 36.0, -4.0), (-1.0, f, 36.0, -22.6), (1.6, f, zc, -29.6), (6.4, f, zc, -30), (14.0, 0, zc, -30), (20.4, 0, zc, -30), (24.4, 0, 33.4, -30))
    lv.go((24.4, 0, 34.82, -30))
    lv.act('key', 'B', (0, 3, 135, 1, 2, 90))
    lv.act('basis')
    lv.go((24.4, 0, 33.4, -30), (30.0, 0, zg, -30), (44.2, 0, zg, -30), (54.6, 0, zg, -30), (59.4, 0, 33.6, -30), (60.2, 0, 35.6, -30))
    lv.act('exit')
    return lv
