"""L00 Rest - compression and release.  Cell 16 m, ordinary three dimensional route, W locked.
A low passage ends high in the wall of a tall curved hall.  Two flights leave the balcony; the way on is a cleft at the bottom."""
from kit2 import *


def build():
    lv = Level('L00', 'Rest', 16)
    lv.abilities = ['walk', 'yaw', 'visual_pitch']
    lv.mood('low', key=.07, fogColor=[.02, .022, .024], fogDensity=.003)
    lv.mood('hall', key=.17, fogColor=[.085, .095, .105], fogDensity=.0042)
    lv.mood('slats', key=.12, fogColor=[.05, .045, .04], fogDensity=.003, tint=[1.01, 1, .98])
    lv.mood('out', key=.20, fogColor=[.09, .09, .09], fogDensity=.002)
    C = {'floor': 'ConcreteFloor', 'ceil': 'ConcreteDark', 'wall': 'ConcreteWall', '*': 'ConcreteWall'}
    L = {'floor': 'ConcreteFloor', 'ceil': 'ConcreteLight', 'wall': 'ConcreteLight', 'vault': 'ConcreteLight', '*': 'ConcreteLight'}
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

    # ------------------------------------------------------------------ B: 24 x 26 x 18, one wall bends into the vault, the other one bulges
    f, g, T, u = 1.2, -4.8, 13.2, 6.6
    lv.group('B', 'room', (0, g, 16, 0), 'hall', 4)
    hall = meet(plan(bowed(-9, 13, 10.6, 36.4, 'right', 2.6, 24), (g, T), w),
                elevation(quarter(-9, 15.6, g, T, 9.0, 'left', 14), 'z', (10.6, 36.4), w))
    lv.free(hall, {**C, 'vault': 'ConcreteWall'}, 'B.hall', texel=0.7)
    # the balcony and its two flights: one clings to the wall, one crosses the void
    W = {'ceil': 'ConcreteFloor', '*': 'ConcreteLight'}
    slab(lv, (-9, 5.2), (f - 0.5, f), (10.6, 13.6), w, W, name='B.balcony', map=True)
    flight(lv, (-7.6, g, 26.0, 0), (-7.6, f, 13.6, 0), 1.4, w, name='B.down', soffit=0.34)
    parapet(lv, (-6.2, f, 13.55, 0), (-6.2, g, 26.0, 0), w, off=0.07)
    parapet(lv, (-6.2, f, 13.53, 0), (2.8, f, 13.53, 0), w)
    parapet(lv, (5.0, f, 13.53, 0), (5.2, f, 13.53, 0), w)
    parapet(lv, (5.13, f, 10.6, 0), (5.13, f, 13.6, 0), w)
    flight(lv, (3.9, f, 13.6, 0), (3.9, u, 27.6, 0), 1.1, w, name='B.up', soffit=0.36)
    parapet(lv, (2.8, f, 13.6, 0), (2.8, u, 27.6, 0), w, off=0.07)
    parapet(lv, (5.0, f, 13.6, 0), (5.0, u, 27.6, 0), w, off=-0.07)
    # the upper gallery looks back and leads nowhere
    slab(lv, (-9, 6.4), (u - 0.6, u), (27.6, 36.4), w, W, name='B.gallery', map=True)
    parapet(lv, (-9, u, 27.67, 0), (2.8, u, 27.67, 0), w)
    parapet(lv, (5.0, u, 27.67, 0), (6.4, u, 27.67, 0), w)
    parapet(lv, (6.33, u, 27.6, 0), (6.33, u, 36.4, 0), w)
    slab(lv, (-4.4, -2.0), (g, T), (22.0, 27.7), w, {'*': 'ConcretePanel', 'wall': 'ConcretePanel'}, name='B.pier', map=True)
    window(lv, 'z+', 36.4, dict(x=(-1.2, 3.6), y=(u + 0.9, u + 4.6), w=w), 1.6, 'LightDay', 'ConcreteLight')
    # daylight grazes the bulging wall from a long slot above it
    skylight(lv, (9.4, 12.6), (12.4, 34.6), w, T, 5.5, 'LightDay', 'ConcreteLight', side='x-')
    # a second, hidden source behind the arriving player models the flights
    window(lv, 'z-', 10.6, dict(x=(6.6, 11.8), y=(f + 1.4, f + 10.4), w=w), 2.2, 'LightDay', 'ConcreteLight')
    recess(lv, 'x-', -9, dict(z=(28.4, 35.6), y=(g, g + 0.10), w=w), 0.3, 'ConcreteDark', 'LightLine')
    lv.sound('vent_loop', (0, T - 2, 22, 0), 34, .5)
    lv.checkpoint((-7.4, g, 27.4, 0), r=2.2)

    # ------------------------------------------------------------------ BC: a cleft 1.6 m wide and 10 m high
    lv.edge('B', 'C', 'low', 0)
    lv.free(box((11.0, 18.0), (g, g + 10.0), (30.3, 31.9), w), L, 'BC.cleft')
    skylight(lv, (16.4, 18.0), (30.3, 31.9), w, g + 10.0, 1.6, 'LightDay', 'ConcreteLight')
    lv.free(box((17.0, 24.2), (g, g + 2.5), (30.3, 31.9), w), L, 'BC.low')
    recess(lv, 'z-', 30.3, dict(x=(18.8, 23.0), y=(g + 0.35, g + 0.45), w=w), 0.15, 'ConcreteDark', 'LightLineWarm')

    # ------------------------------------------------------------------ C: 4 x 13 x 3.2, black slats, one cold and one warm half (U01)
    ox, oz = 11.9, 13.1
    lv.group('C', 'room', (16, g, 16, 0), 'slats', 0)
    lv.free(box((11.2 + ox, 24.2 + ox), (g, g + 3.2), (15.4 + oz, 19.6 + oz), w), {'floor': 'ConcreteFloor', 'ceil': 'BlackMatte', 'wall': 'ConcreteLight', '*': 'ConcreteLight'}, 'C.room')
    slats(lv, 'x', (11.3 + ox, 24.1 + ox), 0.14, 0.055, dict(y=(g + 2.78, g + 2.95), z=(15.4 + oz, 19.6 + oz), w=w))
    slats(lv, 'z', (15.45 + oz, 17.0 + oz), 0.11, 0.055, dict(y=(g, g + 0.05), x=(12.0 + ox, 17.4 + ox), w=w), collide=True)
    window(lv, 'z-', 15.4 + oz, dict(x=(12.6 + ox, 16.8 + ox), y=(g + 0.55, g + 2.6), w=w), 0.55, 'LightDay', 'ConcreteLight')
    slats(lv, 'x', (17.5 + ox, 18.9 + ox), 0.10, 0.05, dict(y=(g, g + 2.8), z=(15.4 + oz, 15.52 + oz), w=w))
    recess(lv, 'z-', 15.4 + oz, dict(x=(19.6 + ox, 23.8 + ox), y=(g + 2.62, g + 2.74), w=w), 0.2, 'ConcreteDark', 'LightWarm')
    slab(lv, (22.4 + ox, 24.2 + ox), (g, g + 0.95), (15.4 + oz, 16.5 + oz), w, 'ConcreteLight')

    # ------------------------------------------------------------------ CD and D: a short nave
    lv.edge('C', 'D', 'slats', 0)
    lv.free(box((19.4 + ox, 21.3 + ox), (g, g + 2.5), (18.8 + oz, 27.6 + oz), w), L, 'CD.core')
    recess(lv, 'x+', 21.3 + ox, dict(z=(20.4 + oz, 25.8 + oz), y=(g, g + 0.08), w=w), 0.2, 'ConcreteDark', 'LightLineWarm')
    lv.group('D', 'goal', (16, g, 32, 0), 'out', 1)
    cx = 19.3 + ox
    lv.free(elevation(arch(3.0, 2.8, 3.0, 18, cx=cx, y0=g), 'z', (26.8 + oz, 35.4 + oz), w), L, 'D.nave')
    lv.free(box((cx - 0.55, cx + 0.55), (g + 5.5, g + 8.4), (28.0 + oz, 34.4 + oz), w), {'*': 'ConcreteLight', 'wall': 'ConcreteLight', 'ceil': 'LightDay'}, 'D.slot', map=False)
    slab(lv, (cx - 3.0, cx - 1.5), (g, g + 2.8), (26.8 + oz, 29.4 + oz), w, 'ConcretePanel')
    exit_passage(lv, (20.1 + ox, g, 34.6 + oz, 0), EZ, 5.0, group='D', mats=L, ht=2.4)

    lv.link('A', 'B')
    lv.view('title', (1.35, f, 12.4, 0), 16, 4)
    lv.view('entry', (0, 0, -0.8, 0), 0, 0)
    lv.view('reveal', (1.35, f, 10.9, 0), 18, 2)
    lv.view('floor', (9.4, g, 33.6, 0), -148, 16)
    lv.view('gallery', (4.2, u, 31.4, 0), -160, -10)
    lv.view('cleft', (4.6, g, 24.2, 0), 46, 10)
    lv.view('slats', (11.8 + ox, g, 18.3 + oz, 0), 98, 0)
    lv.view('goal', (20.3 + ox, g, 26.2 + oz, 0), -4, 8)
    lv.go((0, 0, 4.6, 0), (1.35, 0, 4.8, 0), (1.35, f, 11.8, 0), (-7.6, f, 12.2, 0), (-7.6, g, 27.2, 0), (-5.4, g, 29.0, 0), (10.0, g, 31.1, 0), (23.6, g, 31.1, 0), (13.0 + ox, g, 18.3 + oz, 0), (20.3 + ox, g, 17.8 + oz, 0),
          (20.3 + ox, g, 30 + oz, 0), (20.1 + ox, g, 33.4 + oz, 0))
    lv.act('exit')
    return lv
