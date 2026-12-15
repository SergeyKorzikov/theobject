"""L01 Shift - the light well.  Cell 20 m: A (z 0, w 0), B (z 20, w 0), C (z 20, w 20), D (z 40, w 20).
Two rows of piers lean along +W and -W: at w = 0 they are one closed colonnade, a step sideways in W parts it."""
from kit2 import *


def build():
    lv = Level('L01', 'Shift', 20)
    lv.abilities = ['walk', 'yaw', 'visual_pitch', 'move_n']
    lv.mood('low', key=.085, fogColor=[.02, .022, .024], fogDensity=.004)
    lv.mood('well', key=.15, fogColor=[.10, .115, .125], fogDensity=.0038)
    lv.mood('bridge', key=.11, fogColor=[.055, .042, .03], fogDensity=.0085, tint=[1.02, 1, .97])
    lv.mood('out', key=.18, fogColor=[.09, .095, .10], fogDensity=.0034)
    C = {'floor': 'ConcreteFloor', 'ceil': 'ConcreteDark', 'wall': 'ConcreteWall', 'vault': 'ConcreteWall', '*': 'ConcreteWall'}
    L = {'floor': 'ConcreteFloor', 'ceil': 'ConcreteLight', 'wall': 'ConcreteLight', 'vault': 'ConcreteLight', '*': 'ConcreteLight'}
    P = {'*': 'ConcretePanel', 'wall': 'ConcretePanel', 'floor': 'ConcreteDark'}

    # ---------------------------------------------------------------- A: low gallery, 2.0 x 3.0
    lv.group('A', 'start', (0, 0, 0, 0), 'low', 0)
    lv.start = V(0, 0, -1.2, 0)
    entry(lv, -2.4, 0.2, mats=C, h=3.0, a=1.0, light='LightDim')
    lv.free(box((-1, 1), (0, 3.0), (-0.6, 7.2), (-1.6, 1.6)), C)
    lv.free(box((-1, 1), (0, 4.2), (6.4, 12.5), (-1.6, 1.6)), C)
    recess(lv, 'x-', -1, dict(z=(1.2, 5.4), y=(0.35, 0.47), w=(-1.6, 1.6)), 0.22, 'ConcreteDark', 'LightLineWarm')
    stairs(lv, 'z', 1, 7.4, (-1, 1), (-1.6, 1.6), 0.0, 10, rise=0.15, tread=0.30, mats='ConcreteLight', base=0.0, landing=1.7)
    lv.landmark('A', (0, 0, 0, 0), 2)
    lv.checkpoint((0, 0, -0.6, 0))

    # ---------------------------------------------------------------- B: 20 x 21 x 16, floor +1.5, sunken court -3.1
    f = 1.5
    q = f - 4.62
    b = f + 7.2
    T = f + 16.0
    lv.group('B', 'room', (0, f, 20, 0), 'well', 4)
    wB = (-4.6, 4.6)
    lv.free(elevation(quarter(-7.6, 12.8, f, T, 8.5, 'right', 14), 'z', (11.6, 33.0), wB), C, 'B.hall', texel=0.6)
    lv.free(box((-7.6, -1.2), (q, f + 0.5), (15.4, 33.0), wB), {**C, 'floor': 'ConcreteFloorDark'}, 'B.court')
    # the colonnade: odd and even piers drift in opposite directions along W
    for i, z in enumerate((16.6, 18.8, 21.0, 23.2, 25.4, 27.6, 29.8)):
        k = 1.05 if i % 2 else -1.05
        lv.solid(lean(box((3.55, 4.35), (f, T), (z - 0.36, z + 0.36), wB), EX, EW, k, 0.0), P, 'B.pier%d' % i, map=True, texel=0.6)
    # daylight: a round well over the court and a long slot above the curved side
    lv.free(plan(disc(2.7, 28, -4.0, 26.4), (T - 0.02, T + 7.0), (-3.8, 3.8)), {'*': 'ConcreteLight', 'wall': 'ConcreteLight', 'vault': 'ConcreteLight', 'ceil': 'LightDay'}, 'B.well', map=False)
    skylight(lv, (2.2, 4.2), (12.6, 32.0), wB, T, 4.0, 'LightDay', 'ConcreteLight', side='x-')
    # stairs down into the court along the wall, a dark arch at its end
    flight(lv, (-6.4, q, 25.4, 0), (-6.4, f, 15.4, 0), 1.2, wB, name='B.down', fill=q)
    slab(lv, (-7.6, -1.2), (q, f), (15.0, 15.42), wB, 'ConcreteLight')
    parapet(lv, (-5.2, f, 15.4, 0), (-5.2, q, 25.4, 0), wB, off=0.07)
    parapet(lv, (-5.2, f, 15.35, 0), (-1.06, f, 15.35, 0), wB)
    parapet(lv, (-1.13, f, 15.28, 0), (-1.13, f, 33.0, 0), wB, map=True)
    blind_arch(lv, 'x-', -7.6, 29.6, 1.3, 1.3, q, (-3.6, 3.6), 4.2, {**C, 'wall': 'ConcreteDark', '*': 'ConcreteDark', 'vault': 'ConcreteDark'}, 14, back='LightDim')
    floor_cove(lv, 'z+', 33.0, (-7.0, -1.8), wB, y=q, light='LightLine')
    # a flight under the curved wall and a bridge across the hall: another way that only looks back
    flight(lv, (11.5, f, 13.4, 0), (11.5, b, 29.0, 0), 1.2, wB, name='B.up', soffit=0.34)
    parapet(lv, (10.3, f, 13.4, 0), (10.3, b, 29.0, 0), wB, off=0.07)
    slab(lv, (-7.6, 12.8), (b - 0.7, b), (29.0, 31.4), wB, {'ceil': 'ConcreteFloor', '*': 'ConcreteLight'}, name='B.bridge', map=True)
    parapet(lv, (-7.6, b, 29.07, 0), (10.3, b, 29.07, 0), wB)
    parapet(lv, (-7.6, b, 31.33, 0), (12.8, b, 31.33, 0), wB)
    window(lv, 'x-', -7.6, dict(z=(29.3, 31.1), y=(b, b + 2.4), w=(-4.0, 4.0)), 1.4, 'LightWarmSoft', 'ConcreteLight')
    # hypersphere: absent at w = 0, it swells out of nothing while the section moves towards +W
    lv.sphere((0.9, f + 1.5, 19.0, 2.75), 1.5, 'Chrome', id='orb')
    # the hall closes towards the passage between w = 4.6 and w = 9
    px, pz = (2.4, 5.4), (20.0, 24.8)
    g0 = [(x, y, z, 4.0) for x in (-0.9, 9.6) for y in (f, f + 9.0) for z in (14.0, 28.6)]
    g1 = [(x, y, z, 9.2) for x in px for y in (f, f + 3.6) for z in pz]
    lv.free(hull(g0 + g1), C, 'B.funnel')
    lv.hint('move_n')
    lv.checkpoint((1.4, f, 21.6, 0))
    lv.sound('vent_loop', (2, T, 22, 0), 30, .5)

    # ---------------------------------------------------------------- BC: vaulted passage along +W
    lv.edge('B', 'C', 'bridge', 0)
    z0 = 22.4
    p = passage(lv, (3.9, f, z0, 8.4), (3.9, f, z0, 15.4), arch(1.5, 2.1, 1.5, 14), 2.4, L, ext=(0.6, 1.0), name='BC.core')
    for t in (1.3, 3.5, 5.7):
        lv.free(p.cell(arch(2.15, 2.1, 2.1, 16), (t - 0.75, t + 0.75), 2.9), L, None, map=False)
        recess(lv, 'y+', f + 4.18, dict(x=(3.9 - 0.5, 3.9 + 0.5), z=(z0 - 2.0, z0 + 2.0), w=(8.4 + t - 0.1, 8.4 + t + 0.1)), 0.2, 'ConcreteDark', 'LightWarm')

    # ---------------------------------------------------------------- C: a bridge through a shaft, 12 m down and 10 m up
    lv.group('C', 'room', (0, f, 20, 20), 'bridge', 2)
    wC = (14.4, 25.0)
    D = {'floor': 'ConcreteDark', 'ceil': 'ConcreteDark', 'wall': 'ConcreteWall', '*': 'ConcreteWall'}
    lv.free(box((-2.4, 9.6), (f - 12.0, f + 10.0), (17.4, 28.4), wC), D, 'C.shaft', texel=0.8, texelW=1.8)
    slab(lv, (2.75, 5.05), (f - 1.1, f), (17.4, 28.4), wC, {'ceil': 'ConcreteFloor', '*': 'ConcreteLight'}, name='C.bridge', map=True)
    slab(lv, (-2.4, 9.6), (f - 1.1, f), (17.4, 28.4), (14.4, 17.0), {'ceil': 'ConcreteFloor', '*': 'ConcreteLight'}, name='C.landing', map=True)
    for x in (2.82, 4.98):
        parapet(lv, (x, f, 17.4, 21.0), (x, f, 28.4, 21.0), (-4.08, 4.0), h=0.98, th=0.12)
    for x0, x1 in ((-2.4, 2.88), (4.92, 9.6)):      # the landing has an edge towards +W as well
        parapet(lv, (x0, f, 22.9, 16.93), (x1, f, 22.9, 16.93), 5.5, s=EW, h=0.98, th=0.12)
    # light far below and a crack far above
    for x0, x1 in ((-2.4, -1.5), (8.7, 9.6)):
        recess(lv, 'y-', f - 12.0, dict(x=(x0, x1), z=(17.8, 28.0), w=(14.8, 24.6)), 0.4, 'ConcreteLight', 'LightWarm')
    skylight(lv, (-2.4, -0.2), (17.4, 28.4), wC, f + 10.0, 3.0, 'LightDaySoft', 'ConcreteLight', side='x-')
    # mute beams cross the void at odd heights
    for (y, z, t) in ((f + 4.6, 20.2, 0.8), (f + 7.4, 25.0, 1.1), (f - 5.2, 23.6, 1.0), (f - 8.4, 19.4, 0.7)):
        slab(lv, (-2.4, 9.6), (y, y + t), (z - t * 0.7, z + t * 0.7), wC, 'ConcretePanel')

    # ---------------------------------------------------------------- CD and D: nave 14 x 15 x 11
    lv.edge('C', 'D', 'bridge', 0)
    lv.free(box((2.95, 4.85), (f, f + 2.6), (27.6, 36.0), (18.7, 21.3)), L, 'CD.core')
    for z in (30.2, 32.8):
        recess(lv, 'y+', f + 2.6, dict(x=(3.1, 4.7), z=(z - 0.06, z + 0.06), w=(18.9, 21.1)), 0.1, 'ConcreteDark', 'LightWarm')
    lv.group('D', 'goal', (0, 0, 40, 20), 'out', 2)
    wD = (14.4, 25.6)
    lv.free(elevation(arch(7.0, 4.0, 7.0, 26, cx=2.4), 'z', (35.2, 51.0), wD), {**L, 'vault': 'ConcreteLight'}, 'D.nave', texel=0.7, texelW=1.8)
    W = {'ceil': 'ConcreteFloor', '*': 'ConcreteLight'}
    slab(lv, (-4.6, 9.4), (0, f), (35.2, 37.2), wD, W, name='D.landing', map=True)
    flight(lv, (3.9, 0, 40.2, 20), (3.9, f, 37.2, 20), 1.7, (-5.6, 5.6), name='D.steps', fill=0.0)
    slab(lv, (-4.6, -2.2), (f - 0.45, f), (37.2, 51.0), wD, W, name='D.walk', map=True)
    for x0, x1 in ((-2.2, 2.2), (5.6, 9.4)):
        parapet(lv, (x0, f, 37.13, 20), (x1, f, 37.13, 20), (-5.6, 5.6), h=0.9)
    parapet(lv, (-2.27, f, 37.2, 20), (-2.27, f, 51.0, 20), (-5.6, 5.6), h=0.9)
    # a round window above the way out
    s = elevation(disc(2.5, 30, 2.4, 6.6), 'z', (50.98, 52.4), (15.2, 24.8))
    lv.free(s, {'*': 'ConcreteLight', 'wall': 'ConcreteLight', 'vault': 'ConcreteLight', 'end+': 'LightDay'}, 'D.eye', map=False)
    floor_cove(lv, 'x+', 9.4, (40.8, 50.4), wD, light='LightLine')
    exit_passage(lv, (3.9, 0, 50.2, 20), EZ, 5.2, group='D', mats=L)

    lv.link('A', 'B')
    # ---------------------------------------------------------------- views and route
    lv.view('entry', (0, 0, -0.8, 0), 0, 2)
    lv.view('reveal', (0.2, f, 12.4, 0), 10, 8)
    lv.view('parted', (0.2, f, 12.4, 3.0), 10, 8)
    lv.view('court', (8.8, f, 14.6, 0), -42, 2)
    lv.view('below', (-3.0, q, 31.6, 0), 160, 18)
    lv.view('bridge', (8.6, b, 30.2, 0), -120, -14)
    lv.view('funnel', (3.6, f, 21.2, 6.6), -4, 4)
    lv.view('shaft', (3.9, f, 18.2, 20), 0, -8)
    lv.view('goal', (3.9, f, 35.8, 20), 0, 4)
    lv.view('turned', (1.4, f, 14.4, 0.8), 8, 6, turns=[('fn', 42)])
    lv.go((0, 0, 4, 0), (0, f, 12.4, 0), (1.4, f, 19.9, 0), (2.2, f, 22.1, 0), (3.9, f, 22.1, 0.0), (3.9, f, 22.4, 20), (3.9, f, 36.4, 20), (3.9, 0, 41.4, 20), (3.9, 0, 48, 20))
    lv.act('exit')
    return lv
