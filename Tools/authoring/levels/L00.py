"""L00 Rest - compression and release.  Cell 16 m, ordinary three dimensional route, W locked."""
from kit import *
from to4author import *


def build():
    lv = Level('L00', 'Rest', 16)
    lv.abilities = ['walk', 'yaw', 'visual_pitch']
    lv.mood('low', key=.07, fogColor=[.02, .022, .024], fogDensity=.003)
    lv.mood('hall', key=.15, fogColor=[.08, .09, .10], fogDensity=.003)
    lv.mood('slats', key=.12, fogColor=[.05, .045, .04], fogDensity=.003, tint=[1.01, 1, .98])
    lv.mood('out', key=.24, fogColor=[.09, .09, .09], fogDensity=.002)
    C = {'floor': 'ConcreteFloor', 'ceil': 'ConcreteDark', 'wall': 'ConcreteWall', '*': 'ConcreteWall'}
    L = {'floor': 'ConcreteFloor', 'ceil': 'ConcreteLight', 'wall': 'ConcreteLight', '*': 'ConcreteLight'}
    w = (-2.4, 2.4)
    lv.texelW = 2.4

    # ------------------------------------------------------------------ A: 2.1 x 2.7 passage with one shift
    lv.group('A', 'start', (0, 0, 0, 0), 'low', 0)
    lv.start = V(0, 0, -1.2, 0)
    entry(lv, -2.4, 0.2, mats=C, h=2.7, a=1.05, ht=2.4, light='LightDim')
    lv.free(box((-1.05, 1.05), (0, 2.7), (-0.6, 5.6), w), C)
    lv.free(box((-1.05, 2.4), (0, 2.7), (3.6, 5.6), w), C)                # the corridor steps sideways
    lv.free(box((0.3, 2.4), (0, 2.7), (3.6, 8.2), w), C)
    lv.free(box((0.3, 2.4), (0, 4.0), (7.0, 11.4), w), C)
    recess(lv, 'x-', -1.05, dict(z=(0.9, 2.7), y=(0.0, 2.1), w=w), 1.1, C)  # blind niche with a heavy volume
    slab(lv, (-1.95, -1.25), (0, 1.15), (1.2, 2.4), w, 'ConcretePanel')
    recess(lv, 'x-', -2.15, dict(z=(1.0, 2.6), y=(1.95, 2.03), w=w), 0.1, 'ConcreteDark', 'LightLineWarm')
    recess(lv, 'y+', 2.7, dict(x=(1.9, 2.0), z=(3.8, 7.6), w=w), 0.12, 'ConcreteDark', 'LightWarm')
    stairs(lv, 'z', 1, 7.4, (0.3, 2.4), w, 0.0, 8, rise=0.15, tread=0.30, mats='ConcreteLight', base=0.0, landing=1.6)
    lv.landmark('A', (0, 0, 0, 0), 1)
    lv.checkpoint((0, 0, -0.6, 0))

    # ------------------------------------------------------------------ B: 9 x 12 x 5.5 with a bowed wall
    f = 1.2
    lv.group('B', 'room', (0, f, 16, 0), 'hall', 1)
    hall = bowed(-3.4, 5.6, 10.6, 22.8, 'right', 1.5, 20)
    lv.free(plan(hall, (f, f + 5.5), w), C, 'B.hall')
    # mass in the axis of the entrance, its light slit turns the corner
    slab(lv, (-3.4, 2.9), (f, f + 5.5), (13.6, 16.4), w, {'wall': 'ConcretePanel', '*': 'ConcretePanel'}, map=True)
    recess(lv, 'z-', 10.6, dict(x=(-3.2, 0.1), y=(f, f + 0.08), w=w), 0.3, 'ConcreteDark', 'LightLine')
    skylight(lv, (-3.4, 2.7), (12.7, 13.6), w, f + 5.5, 2.4, 'LightDaySoft', 'ConcreteLight', side='z-')
    window(lv, 'z+', 22.8, dict(x=(-2.7, 2.1), y=(f + 2.6, f + 5.3), w=w), 1.1, 'LightDay', 'ConcreteLight')
    top_cove(lv, 'x+', 5.6, (11.2, 20.6), w, f + 5.5, h=0.5, depth=0.45, light='LightDaySoft')
    # side flight to a blind gallery behind the mass
    stairs(lv, 'x', -1, 2.3, (20.9, 22.8), w, f, 12, rise=0.155, tread=0.30, mats='ConcreteLight', soffit=0.24, landing=2.1)
    glass_rail(lv, 'z', -1.34, (20.9, 22.8), f + 0.0, w, h=0.5)
    glass_rail(lv, 'x', 20.94, (-3.4, -1.3), f + 1.86, w)
    lv.sound('vent_loop', (0, f + 5, 18, 0), 20, .5)

    # ------------------------------------------------------------------ BC: down to the slats
    lv.edge('B', 'C', 'hall', 0)
    lv.free(box((5.0, 12.2), (0, f + 2.7), (17.0, 19.6), w), L, 'BC.core')
    slab(lv, (5.0, 7.4), (0, f), (17.0, 19.6), w, 'ConcreteLight')
    stairs(lv, 'x', -1, 7.4 + 0.3 * 7, (17.0, 19.6), w, 0.0, 7, rise=0.15, tread=0.30, mats='ConcreteLight', base=0.0)
    recess(lv, 'z+', 19.6, dict(x=(7.2, 10.2), y=(0.5, 0.6), w=w), 0.15, 'ConcreteDark', 'LightLineWarm')

    # ------------------------------------------------------------------ C: 4 x 13 x 3.2, black slats, one cold and one warm half (U01)
    lv.group('C', 'room', (16, 0, 16, 0), 'slats', 0)
    lv.free(box((11.2, 24.2), (0, 3.2), (15.4, 19.6), w), {'floor': 'ConcreteFloor', 'ceil': 'BlackMatte', 'wall': 'ConcreteLight', '*': 'ConcreteLight'}, 'C.room')
    slats(lv, 'x', (11.3, 24.1), 0.14, 0.055, dict(y=(2.78, 2.95), z=(15.4, 19.6), w=w))
    slats(lv, 'z', (15.45, 17.0), 0.11, 0.055, dict(y=(0.0, 0.05), x=(12.0, 17.4), w=w), collide=True)
    window(lv, 'z-', 15.4, dict(x=(12.6, 16.8), y=(0.55, 2.6), w=w), 0.55, 'LightDay', 'ConcreteLight')
    slats(lv, 'x', (17.5, 18.9), 0.10, 0.05, dict(y=(0, 2.8), z=(15.4, 15.52), w=w))
    recess(lv, 'z-', 15.4, dict(x=(19.6, 23.8), y=(2.62, 2.74), w=w), 0.2, 'ConcreteDark', 'LightWarm')
    slab(lv, (22.4, 24.2), (0, 0.95), (15.4, 16.5), w, 'ConcreteLight')

    # ------------------------------------------------------------------ CD and D: 5 x 8 x 4.5
    lv.edge('C', 'D', 'slats', 0)
    lv.free(box((19.4, 21.3), (0, 2.5), (18.8, 27.6), w), L, 'CD.core')
    recess(lv, 'x+', 21.3, dict(z=(20.4, 25.8), y=(0.0, 0.08), w=w), 0.2, 'ConcreteDark', 'LightLineWarm')
    lv.group('D', 'goal', (16, 0, 32, 0), 'out', 0)
    lv.free(box((16.4, 21.8), (0, 4.5), (26.8, 35.0), w), {'floor': 'ConcreteFloor', 'ceil': 'ConcreteLight', 'wall': 'ConcreteWall', '*': 'ConcreteWall'}, 'D.room')
    skylight(lv, (16.4, 17.3), (27.4, 34.6), w, 4.5, 2.6, 'LightDay', 'ConcreteLight', side='x-')
    slab(lv, (16.4, 18.1), (0, 2.6), (26.8, 29.6), w, 'ConcretePanel')
    exit_passage(lv, (20.1, 0, 34.2, 0), EZ, 5.0, group='D', mats=L, ht=2.4)

    lv.link('A', 'B')
    lv.view('entry', (0, 0, -0.8, 0), 0, 0)
    lv.view('reveal', (1.35, f, 11.2, 0), 22, 8)
    lv.view('hall', (4.6, f, 13.0, 0), -8, 6)
    lv.view('gallery', (4.7, f, 17.6, 0), -42, 6)
    lv.view('slats', (11.8, 0, 18.3, 0), 98, 0)
    lv.view('warm', (20.2, 0, 17.6, 0), -100, 2)
    lv.view('goal', (20.3, 0, 26.2, 0), -14, 4)
    lv.go((0, 0, 4.6, 0), (1.35, 0, 4.8, 0), (1.35, f, 11.6, 0), (4.4, f, 12.6, 0), (4.4, f, 18.3, 0), (13.0, 0, 18.3, 0), (20.3, 0, 17.8, 0), (20.3, 0, 30, 0), (20.1, 0, 33, 0))
    lv.act('exit')
    return lv
