"""L04 Two planes - black pockets.  Cell 20 m.  The second hidden plane (r, n) and the frame F04."""
from kit import *
from spec import *
from to4author import *


def build():
    lv = Level('L04', 'Two planes', 20)
    lv.abilities = ['walk', 'yaw', 'visual_pitch', 'move_n', 'rotate_fn', 'rotate_rn']
    lv.mood('black', key=.34, fogColor=[.018, .020, .022], fogDensity=.004)
    lv.mood('wedge', key=.14, fogColor=[.07, .085, .095], fogDensity=.004)
    lv.mood('pocket', key=.30, fogColor=[.012, .012, .013], fogDensity=.005)
    lv.mood('hall', key=.14, fogColor=[.085, .10, .11], fogDensity=.0032)
    RB = {'floor': 'RubberFloor', 'ceil': 'BlackMatte', 'wall': 'RubberPanel', '*': 'RubberPanel'}
    RS = {'floor': 'RubberFloor', 'ceil': 'BlackMatte', 'wall': 'RubberSquare', '*': 'RubberSquare'}
    CD = {'floor': 'ConcreteFloorDark', 'ceil': 'ConcreteDark', 'wall': 'ConcreteDark', '*': 'ConcreteDark'}
    CW = {'floor': 'ConcreteFloor', 'ceil': 'ConcreteDark', 'wall': 'ConcreteWall', '*': 'ConcreteWall'}

    # ------------------------------------------------------------------ A: 3 x 7 x 2.6, padded entrance
    lv.group('A', 'start', (0, 0, 0, 0), 'black', 3)
    lv.start = V(0, 0, -2.9, 0)
    entry(lv, -4.0, -2.2, mats=RB, h=2.6, a=1.0, ht=1.6)
    wA = (-2.6, 2.6)
    lv.free(box((-1.5, 1.5), (0, 2.6), (-3.0, 4.0), wA), RB, 'A.room')
    lv.checkpoint((0, 0, -2.4, 0))
    lv.landmark('A', (0, 0, 0, 0), 2)
    recess(lv, 'x+', 1.5, dict(z=(-2.6, 3.8), y=(2.28, 2.36), w=wA), 0.18, 'BlackMatte', 'LightLine')
    recess(lv, 'x-', -1.5, dict(z=(0.6, 2.4), y=(0.0, 2.1), w=(-2.0, 2.0)), 0.55, RS)          # first shallow pocket

    # ------------------------------------------------------------------ AB
    lv.edge('A', 'B', 'black', 3)
    passage(lv, (0.25, 0, 3.4, 0), (0.25, 0, 14.4, 0), rect(-1.15, 1.15, 0, 2.6), 1.6, RB, name='AB.core')
    recess(lv, 'x-', -0.9, dict(z=(6.2, 9.0), y=(0.0, 2.3), w=(-1.2, 1.2)), 1.3, RS)
    recess(lv, 'x-', -2.18, dict(z=(6.5, 8.7), y=(2.06, 2.14), w=(-1.2, 1.2)), 0.12, 'BlackMatte', 'LightLineCold')
    recess(lv, 'x+', 1.4, dict(z=(10.2, 12.6), y=(0.0, 0.07), w=(-1.6, 1.6)), 0.2, 'BlackMatte', 'LightLine')

    # ------------------------------------------------------------------ B: 8 x 12 x 5, pockets of three depths
    lv.group('B', 'room', (0, 0, 20, 0), 'black', 3)
    wB = (-3.6, 3.6)
    lv.free(box((-4, 4), (0, 5), (13.6, 26.2), wB), RS, 'B.room')
    for (z0, z1, h, dp) in ((14.6, 16.8, 2.4, 0.7), (18.0, 20.8, 3.3, 1.9), (22.2, 25.4, 2.5, 1.2)):
        recess(lv, 'x-', -4, dict(z=(z0, z1), y=(0.0, h), w=(-2.8, 2.8)), dp, RB)
    recess(lv, 'y+', 3.3, dict(x=(-5.8, -4.4), z=(18.3, 18.42), w=(-2.8, 2.8)), 0.14, 'BlackMatte', 'LightLineCold')
    window(lv, 'z+', 26.2, dict(x=(0.8, 3.6), y=(2.6, 4.7), w=(-3.0, 3.0)), 1.5, 'LightDay', 'ConcreteDark')
    slab(lv, (-4, -1.0), (2.75, 5), (22.0, 26.2), wB, 'RubberPanel')
    slab(lv, (2.9, 4.0), (0, 0.45), (14.0, 17.6), wB, {'*': 'RubberSquare', 'ceil': 'RubberFloor'})
    lv.sound('vent_loop', (0, 4.6, 24, 0), 20, .5)

    # ------------------------------------------------------------------ BC: offset flight +1.2
    lv.edge('B', 'C', 'black', 1)
    f = 1.2
    lv.free(box((3.2, 9.6), (0, 4.2), (20.2, 22.8), (-1.8, 1.8)), RB, 'BC.low')
    lv.free(box((8.4, 14.4), (0, 4.4), (18.0, 22.8), (-1.8, 1.8)), CD, 'BC.turn')
    stairs(lv, 'x', 1, 5.2, (20.2, 22.8), (-1.8, 1.8), 0.0, 8, rise=0.15, tread=0.30, mats='ConcreteFloorDark', base=0.0, landing=7.2)
    slab(lv, (8.2, 14.6), (0, f), (18.0, 22.8), (-1.8, 1.8), {'*': 'ConcreteFloorDark'})
    recess(lv, 'z+', 22.8, dict(x=(5.0, 13.6), y=(3.9, 3.98), w=(-1.6, 1.6)), 0.16, 'BlackMatte', 'LightLine')

    # ------------------------------------------------------------------ C: 13 x 15 x 8, wedge of light
    lv.group('C', 'room', (20, f, 20, 0), 'wedge', 1)
    wC = (-5.0, 5.0)
    C = {'floor': 'ConcreteFloorDark', 'ceil': 'ConcreteDark', 'wall': 'ConcretePanel', '*': 'ConcretePanel', 'x+': 'RubberPanel'}
    lv.free(box((13.5, 26.5), (f, f + 8), (12.5, 27.5), wC), C, 'C.hall')
    s = elevation(poly([(15.6, f + 8), (26.5, f + 8), (26.5, f + 1.1)]), 'z', (10.6, 12.52), (-4.4, 4.4))
    lv.free(s, {'*': 'ConcreteLight', 'wall': 'ConcreteLight', 'end-': 'LightDay', 'ceil': 'ConcreteLight'}, 'C.wedge', map=False)
    slab(lv, (13.5, 16.4), (f, f + 8), (24.6, 27.5), wC, 'RubberSquare', map=True)
    slab(lv, (16.4, 17.5), (f, f + 2.4), (25.4, 27.5), wC, 'RubberSquare', map=True)
    recess(lv, 'x+', 26.5, dict(z=(20.6, 24.4), y=(f, f + 3.2), w=(-4.2, 4.2)), 2.2, RB)
    recess(lv, 'y-', f, dict(x=(25.2, 25.3), z=(14.0, 26.0), w=wC), 0.08, 'ConcreteDark', 'LightLineCold')
    lv.checkpoint((15.6, f, 20.2, 0))
    lv.hint('rotate_rn')
    # tall and low luminous marks: the same silhouette from two hidden sides
    slab(lv, (20.0, 20.08), (f + 0.1, f + 2.9), (27.38, 27.46), (0.0, 5.0), 'LightLineCold', collide=False)
    slab(lv, (21.6, 21.68), (f + 0.1, f + 1.7), (27.38, 27.46), (-5.0, 5.0), 'LightLineCold', collide=False)

    # ------------------------------------------------------------------ CG, G: low matt dead end
    lv.edge('C', 'G', 'pocket', 3)
    lv.free(box((22.4, 24.6), (f, f + 2.3), (26.6, 33.8), (-1.5, 1.5)), RB, 'CG.core')
    lv.group('G', 'room', (20, f, 40, 0), 'pocket', 3)
    lv.free(box((20.6, 25.8), (f, f + 2.4), (33.0, 39.4), (-2.4, 2.4)), RB, 'G.pocket')
    recess(lv, 'z+', 39.4, dict(x=(21.0, 25.4), y=(f, f + 0.10), w=(-2.4, 2.4)), 0.2, 'BlackMatte', 'LightLineWarm')
    recess(lv, 'x+', 25.8, dict(z=(34.0, 39.0), y=(f + 2.2, f + 2.3), w=(-2.4, 2.4)), 0.2, 'BlackMatte', 'LightLineWarm')

    # ------------------------------------------------------------------ CD along +W
    lv.edge('C', 'D', 'black', 3)
    funnel(lv, 5.0, 9.0, (16.6, 24.4, f, f + 6.0, 16.0, 24.0), (18.6, 21.4, f, f + 2.8, 18.6, 21.4), CD, 'CD.funnel')
    passage(lv, (20, f, 20, 8.4), (20, f, 20, 16.0), rect(-1.4, 1.4, 0, 2.8), 1.4, RB, ext=(0.7, 1.0), name='CD.core')
    for w0 in (10.6, 13.4):
        recess(lv, 'y-', f, dict(x=(18.7, 18.78), z=(18.7, 21.3), w=(w0 - 0.8, w0 + 0.8)), 0.1, 'BlackMatte', 'LightLineCold')

    # ------------------------------------------------------------------ D: 6 x 10 x 3.8
    lv.group('D', 'room', (20, f, 20, 20), 'black', 3)
    wD = (15.0, 25.0)
    lv.free(box((17, 23), (f, f + 3.8), (15, 25), wD), RB, 'D.room')
    for k, z in enumerate((15.8, 17.0, 18.2, 19.4)):
        recess(lv, 'x-', 17, dict(z=(z, z + 0.26), y=(f + 0.3 + 0.35 * k, f + 3.4), w=wD), 0.25, 'ConcreteLight', 'LightDay')
    slab(lv, (21.4, 23), (f, f + 0.45), (15, 19.8), wD, {'*': 'RubberSquare', 'ceil': 'RubberFloor'})
    slab(lv, (17, 19.0), (f + 2.5, f + 3.8), (21.8, 25), wD, 'RubberSquare')
    recess(lv, 'y+', f + 3.8, dict(x=(19.4, 22.8), z=(24.4, 24.9), w=wD), 0.5, 'ConcreteLight', 'LightDaySoft')

    # ------------------------------------------------------------------ DE: down 1.2
    lv.edge('D', 'E', 'black', 1)
    lv.free(box((19.4, 21.8), (0, 4.4), (24.2, 32.0), (18.2, 21.8)), CD, 'DE.core')
    stairs(lv, 'z', -1, 28.6, (19.4, 21.8), (18.2, 21.8), 0.0, 8, rise=0.15, tread=0.30, mats='ConcreteFloorDark', base=0.0, landing=2.4)
    recess(lv, 'x+', 21.8, dict(z=(25.0, 31.0), y=(3.3, 3.4), w=(18.4, 21.6)), 0.15, 'BlackMatte', 'LightLine')

    # ------------------------------------------------------------------ E: 15 x 18 x 9, the arch and the station
    lv.group('E', 'room', (20, 0, 40, 20), 'hall', 2)
    wE = (14.6, 25.4)
    E = {'floor': 'ConcreteFloor', 'ceil': 'ConcreteDark', 'wall': 'ConcreteWall', '*': 'ConcreteWall'}
    lv.free(box((12.5, 27.5), (0, 9), (31, 39.4), wE), E, 'E.front')
    lv.free(box((12.5, 27.5), (0, 9), (40.8, 49.5), wE), {**E, 'x+': 'RubberPanel'}, 'E.back')
    door(lv, 'z', (18.6, 39.4), 1.4, 6.8, 3.3, 3.4, 0.0, wE, {'*': 'ConcreteLight', 'wall': 'ConcreteLight', 'floor': 'ConcreteFloor', 'vault': 'ConcreteLight'}, seg=20, ov=0.8, map=True)
    recess(lv, 'z+', 39.4, dict(x=(24.2, 25.1), y=(1.0, 6.4), w=wE), 1.1, 'ConcreteLight', 'LightWarm')          # asymmetric notch
    window(lv, 'x-', 12.5, dict(z=(32.2, 35.0), y=(3.4, 8.4), w=(15.4, 24.6)), 1.2, 'LightDay', 'ConcreteLight')
    top_cove(lv, 'z+', 49.5, (12.5, 27.5), wE, 9.0, h=0.7, depth=0.6, light='LightDay')
    slab(lv, (24.8, 27.5), (0, 3.2), (31, 35.6), wE, 'RubberSquare', map=True)
    lv.checkpoint((20.4, 0, 33.2, 20))
    frame_station(lv, 'F04', (20.6, 0, 45.0, 20.0), EZ, FRAMES['F04'], 'G.F04')

    # ------------------------------------------------------------------ EF: -X, gate, F, exit
    lv.edge('E', 'F', 'black', 3)
    q = passage(lv, (12.5, 0, 44.6, 20), (3.0, 0, 44.6, 20), rect(-1.2, 1.2, 0, 2.7), 1.5, RB, ext=(0.9, 0.9), name='EF.core')
    slab_gate(lv, 'G.F04', 'E', 'F', q, 2.2, 2.6, 1.2, 2.7, 1.5)
    recess(lv, 'z+', 45.8, dict(x=(3.6, 9.0), y=(2.36, 2.44), w=(18.7, 21.3)), 0.14, 'BlackMatte', 'LightLineCold')
    lv.group('F', 'goal', (0, 0, 40, 20), 'hall', 0)
    lv.free(box((-2.5, 3.2), (0, 4), (40.6, 49.0), (17.0, 23.0)), CW, 'F.room')
    recess(lv, 'x-', -2.5, dict(z=(41.2, 46.4), y=(0, 4), w=(17.0, 23.0)), 0.5, 'ConcreteLight', None)
    recess(lv, 'z-', 40.6, dict(x=(-2.3, 3.0), y=(0, 0.08), w=(17, 23)), 0.25, 'ConcreteDark', 'LightLine')
    skylight(lv, (-2.5, -1.2), (40.6, 49.0), (17, 23), 4, 2.0, 'LightDaySoft', 'ConcreteLight', side='x-')
    lv.group('X', 'exit', (0, 0, 50, 20), 'hall', 0)
    exit_passage(lv, (0.6, 0, 48.4, 20), EZ, 5.4, group='X', mats=CW, a=0.85, h=2.6)
    lv.link('F', 'X')

    lv.view('entry', (0, 0, -2.6, 0), 0, 0)
    lv.view('pockets', (2.2, 0, 14.2, 0), -24, 2)
    lv.view('wedge', (14.6, f, 23.6, 0), 136, 6)
    lv.view('wedge2', (24.8, f, 26.4, 0), -146, 8)
    lv.view('dead', (23.4, f, 33.8, 0), 0, -2)
    lv.view('slits', (21.8, f, 23.8, 20), -140, 0)
    lv.view('arch', (21.6, 0, 32.0, 20), -14, 6)
    lv.view('station', (21.2, 0, 41.6, 20), -8, -2)
    lv.view('back', (18.0, 0, 48.6, 20), 168, 4)
    lv.view('goal', (2.2, 0, 43.4, 20), -20, 2)
    lv.view('dock2', (20.6, 0, 45.02, 20), 0, 0, turns=[('fn', 40), ('rn', -35)])
    lv.view('dock0', (20.6, 0, 45.02, 20), 0, 0)
    lv.view('dock1', (20.6, 0, 45.02, 20), 0, 0, turns=[('fn', 40)])
    lv.go((0.2, 0, 4, 0), (0.25, 0, 14.6, 0), (1.6, 0, 21.4, 0), (4.6, 0, 21.5, 0), (8.6, f, 21.5, 0), (9.6, f, 20.4, 0), (15.4, f, 20.2, 0), (20, f, 20, 1), (20, f, 20, 19.6), (20.6, f, 25.4, 20),
          (20.6, 0, 30.6, 20), (20.4, 0, 33.6, 20), (19.6, 0, 38.6, 20), (19.6, 0, 42.2, 20), (20.6, 0, 43.4, 20))
    lv.go((20.6, 0, 45.02, 20), tol=0.045)
    lv.act('frame', 'F04')
    lv.act('basis')
    lv.go((20.6, 0, 43.4, 20), (17.6, 0, 43.3, 20), (13.4, 0, 44.6, 20), (2.2, 0, 44.6, 20), (0.6, 0, 47.0, 20))
    lv.act('exit')
    return lv
