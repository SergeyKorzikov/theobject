"""L01 Shift - the light well.  Cell 20 m: A (z 0, w 0), B (z 20, w 0), C (z 20, w 20), D (z 40, w 20)."""
from kit import *
from to4author import *


def build():
    lv = Level('L01', 'Shift', 20)
    lv.abilities = ['walk', 'yaw', 'visual_pitch', 'move_n']
    lv.mood('low', key=.085, fogColor=[.02, .022, .024], fogDensity=.004, tint=[1, 1, 1])
    lv.mood('well', key=.15, fogColor=[.10, .115, .125], fogDensity=.0035, tint=[1, 1, 1])
    lv.mood('bridge', key=.12, fogColor=[.05, .04, .03], fogDensity=.004, tint=[1.02, 1, .97])
    lv.mood('out', key=.22, fogColor=[.07, .075, .08], fogDensity=.003)
    C = {'floor': 'ConcreteFloor', 'ceil': 'ConcreteDark', 'wall': 'ConcreteWall', '*': 'ConcreteWall'}

    # ---------------------------------------------------------------- A: low gallery, 2.0 x 3.0
    lv.group('A', 'start', (0, 0, 0, 0), 'low', 0)
    lv.start = V(0, 0, -1.2, 0)
    entry(lv, -2.4, 0.2, mats=C, h=3.0, a=1.0, light='LightDim')
    lv.free(box((-1, 1), (0, 3.0), (-0.6, 7.2), (-1.6, 1.6)), C)
    lv.free(box((-1, 1), (0, 4.35), (6.4, 12.5), (-1.6, 1.6)), C)
    # recessed light on one side only, a knee-high slit
    recess(lv, 'x-', -1, dict(z=(1.2, 5.4), y=(0.35, 0.47), w=(-1.6, 1.6)), 0.22, 'ConcreteDark', 'LightLineWarm')
    stairs(lv, 'z', 1, 7.4, (-1, 1), (-1.6, 1.6), 0.0, 10, rise=0.15, tread=0.30, mats='ConcreteLight', base=0.0, landing=1.7)
    recess(lv, 'x+', 1, dict(z=(7.2, 10.8), y=(3.2, 3.34), w=(-1.6, 1.6)), 0.2, 'ConcreteDark', 'LightLine')
    lv.landmark('A', (0, 0, 0, 0), 2)
    lv.checkpoint((0, 0, -0.6, 0))

    # ---------------------------------------------------------------- B: 15 x 18 x 12, floor +1.5
    lv.group('B', 'room', (0, 1.5, 20, 0), 'well', 2)
    f = 1.5
    wB = (-4.6, 4.6)
    hall = bowed(-4.6, 9.2, 11.6, 29.2, 'right', 1.3, 20)
    lv.free(plan(hall, (f, f + 12), wB), C, 'B.hall')
    # vertical well pushed against the curved side: daylight comes from a hidden side face
    lv.free(box((3.2, 8.6), (f + 11.9, f + 19), (15.4, 25.8), (-3.6, 3.6)), {'wall': 'ConcreteLight', 'x-': 'LightDay', 'ceil': 'ConcreteLight', '*': 'ConcreteLight'}, 'B.well', map=False)
    top_cove(lv, 'x-', -4.6, (11.6, 29.2), wB, f + 12, h=0.55, depth=0.5, light='LightDaySoft')
    floor_cove(lv, 'z+', 29.2, (-4.6, 4.2), wB, y=f, light='LightLine')
    # heavy overhanging mass that hides half of the room from the entrance
    slab(lv, (-4.6, -1.5), (f + 4.2, f + 12), (11.6, 15.8), wB, {'wall': 'ConcretePanel', 'floor': 'ConcreteDark', '*': 'ConcretePanel'})
    # blind flight to an arched niche
    stairs(lv, 'z', 1, 17.6, (-4.6, -2.9), (-4.6, 4.6), f, 12, rise=0.16, tread=0.30, mats='ConcreteLight', base=f, landing=2.6)
    glass_rail(lv, 'z', -2.94, (21.2, 23.8), f + 1.92, (-4.6, 4.6))
    glass_rail(lv, 'x', 23.76, (-4.6, -2.94), f + 1.92, (-4.6, 4.6))
    nic = prism((0, 0, 0, 0), [EZ, EY, -EX, EW], arch(1.15, 2.9, 1.15, 16, 22.5, f + 1.92), (4.4, 6.6), (-2.2, 3.6))
    lv.free(nic, {'floor': 'ConcreteLight', 'wall': 'ConcreteLight', '*': 'ConcreteLight'}, 'B.niche', map=False)
    # hypersphere in front of the passage side: absent at w = 0, grows while the section moves towards +W
    lv.sphere((1.2, f + 1.25, 26.6, 2.35), 1.25, 'Chrome', id='orb')
    # luminous edges of the passage mouth, real four dimensional bars
    # the hall closes towards the passage between w = 4.6 and w = 9
    px, pz = (2.4, 5.4), (20.6, 25.4)
    g0 = [(x, y, z, 4.0) for x in (-3.4, 8.8) for y in (f, f + 8.6) for z in (13.2, 28.6)]
    g1 = [(x, y, z, 9.2) for x in px for y in (f, f + 3.5) for z in pz]
    lv.free(hull(g0 + g1), C, 'B.funnel')
    lv.hint('move_n')
    lv.checkpoint((3.6, f, 22.6, 0))
    lv.sound('vent_loop', (6, f + 13, 20, 0), 26, .5)

    # ---------------------------------------------------------------- BC: passage along +W
    lv.edge('B', 'C', 'bridge', 0)
    M = {'floor': 'ConcreteFloor', 'ceil': 'ConcreteLight', 'wall': 'ConcreteLight', '*': 'ConcreteLight'}
    p = passage(lv, (3.9, f, 23.0, 8.4), (3.9, f, 23.0, 15.4), rect(-1.5, 1.5, 0, 3.5), 2.4, M, ext=(0.6, 1.0), name='BC.core')
    for k, t in enumerate((1.3, 3.5, 5.7)):
        taper_bay(lv, p, t - 0.95, t + 0.95, 0.45, rect(-1.5, 1.5, 0, 3.5), rect(-2.15, 2.15, 0, 4.15), (2.4, 3.0), M)
        recess(lv, 'y+', f + 4.15, dict(x=(3.9 - 1.6, 3.9 + 1.6), z=(22.9, 23.1), w=(8.4 + t - 0.45, 8.4 + t + 0.45)), 0.12, 'ConcreteDark', 'LightWarm')

    # ---------------------------------------------------------------- C: narrow bridge between two drops, 6 x 9 x 4.8
    lv.group('C', 'room', (0, 1.5, 20, 20), 'bridge', 0)
    wC = (14.6, 24.0)
    lv.free(box((1.0, 7.0), (f - 1.5, f + 4.8), (18.6, 27.6), wC), {'floor': 'ConcreteDark', 'ceil': 'ConcreteDark', 'wall': 'ConcreteLight', '*': 'ConcreteLight'}, 'C.room')
    slab(lv, (2.75, 5.05), (f - 1.5, f), (18.6, 27.6), wC, {'ceil': 'ConcreteFloor', '*': 'ConcreteLight'}, name='C.bridge')
    glass_rail(lv, 'z', 2.85, (18.6, 27.6), f, (17.2, 24.0))
    glass_rail(lv, 'z', 4.95, (18.6, 27.6), f, (17.2, 24.0))
    # arrival landing so that the body never meets an edge while still moving along W
    slab(lv, (1.0, 7.0), (f - 1.5, f), (18.6, 27.6), (14.6, 17.0), {'ceil': 'ConcreteFloor', '*': 'ConcreteLight'}, name='C.landing')
    for x0, x1 in ((1.0, 1.22), (6.78, 7.0)):
        recess(lv, 'y-', f - 1.5, dict(x=(x0, x1), z=(18.9, 27.3), w=(17.1, 23.8)), 0.15, 'ConcreteDark', 'LightWarm')
    window(lv, 'z-', 18.6, dict(x=(1.5, 2.35), y=(f + 0.5, f + 4.3), w=(17.5, 23.4)), 0.5, 'LightWarmSoft', 'ConcreteLight')

    # ---------------------------------------------------------------- CD and D: 8 x 12 x 5
    lv.edge('C', 'D', 'bridge', 0)
    lv.free(box((2.95, 4.85), (f, f + 2.7), (26.8, 34.9), (18.7, 21.3)), M, 'CD.core')
    for z in (29.0, 31.6):
        lv.free(box((2.55, 5.25), (f, f + 3.15), (z - 0.55, z + 0.55), (18.2, 21.8)), M, map=False)
        recess(lv, 'y+', f + 3.15, dict(x=(2.9, 4.9), z=(z - 0.06, z + 0.06), w=(18.6, 21.4)), 0.1, 'ConcreteDark', 'LightWarm')
    lv.group('D', 'goal', (0, 0, 40, 20), 'out', 1)
    wD = (15.6, 24.4)
    lv.free(box((-0.6, 7.6), (0, 5.2), (34.0, 46.0), wD), {'floor': 'ConcreteFloor', 'ceil': 'ConcreteDark', 'wall': 'ConcreteWall', '*': 'ConcreteWall'}, 'D.room')
    # landing and flight down, 1.5 m
    slab(lv, (2.2, 5.6), (0, f), (34.0, 35.9), wD, 'ConcreteLight')
    stairs(lv, 'z', -1, 35.9 + 0.3 * 9, (2.2, 5.6), wD, 0.0, 9, rise=1.5 / 10, tread=0.30, mats='ConcreteLight', base=0.0)
    slab(lv, (-0.6, 2.2), (0, f), (34.0, 35.9), wD, 'ConcretePanel')
    slab(lv, (5.6, 7.6), (0, f + 3.7), (34.0, 38.4), wD, 'ConcretePanel')
    glass_rail(lv, 'x', 35.86, (-0.6, 2.2), f, wD)
    window(lv, 'x-', -0.6, dict(z=(38.6, 44.6), y=(0.0, 3.9), w=(16.6, 23.4)), 0.9, 'LightDay', 'ConcreteLight', mull=3)
    floor_cove(lv, 'x+', 7.6, (38.4, 46.0), wD, light='LightLine')
    exit_passage(lv, (3.9, 0, 45.2, 20), EZ, 5.2, group='D', mats=M)

    lv.link('A', 'B')
    # ---------------------------------------------------------------- views and route
    lv.view('entry', (0, 0, -0.8, 0), 0, 2)
    lv.view('reveal', (0.2, f, 12.6, 0), 14, 12)
    lv.view('fork', (3.4, f, 17.0, 0), -38, 4)
    lv.view('shift', (3.6, f, 19.0, 2.6), -12, 2)
    lv.view('funnel', (3.6, f, 21.2, 6.6), -4, 4)
    lv.view('bridge', (3.9, f, 20.2, 20), 0, -4)
    lv.view('goal', (3.9, f, 35.4, 20), 6, -8)
    lv.view('turned', (3.4, f, 17.4, 0.8), 0, 4, turns=[('fn', 42)])
    lv.go((0, 0, 4, 0), (0, f, 12.6, 0), (3.9, f, 18, 0), (3.9, f, 22.6, 0), (3.9, f, 22.8, 20), (3.9, f, 30, 20), (3.9, 0, 41, 20))
    lv.act('exit')
    return lv
