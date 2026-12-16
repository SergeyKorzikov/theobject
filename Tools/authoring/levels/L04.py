"""L04 Two planes - black pockets.  Cell 20 m.  The second hidden plane (r, n) and the frame F04.
The low passage AB is 2.3 m wide, but only in this section: turned about the line of sight it is a hall of 22 m."""
from kit2 import *
from spec import *


def turned(lv, c, half, hz, y, deg, mats, name=None, **k):
    """Upright block whose square plan lies in (x, w) and is turned there by deg."""
    a = math.radians(deg)
    e0 = EX * math.cos(a) + EW * math.sin(a)
    e3 = EW * math.cos(a) - EX * math.sin(a)
    s = prism(V(c[0], 0, c[1], c[2]), [e0, EY, EZ, e3], rect(-half, half, y[0], y[1]), (-hz, hz), (-half, half), align=False)
    for q in s.pl:
        q['tag'] = normal_tag(q['a'])
        q['frame'] = None
    return lv.solid(s, mats, name, **k)


def build():
    lv = Level('L04', 'Two planes', 20)
    lv.abilities = ['walk', 'yaw', 'visual_pitch', 'move_n', 'rotate_fn', 'rotate_rn']
    lv.mood('black', key=.34, fogColor=[.018, .020, .022], fogDensity=.004)
    lv.mood('wedge', key=.15, fogColor=[.07, .085, .095], fogDensity=.0045)
    lv.mood('pocket', key=.30, fogColor=[.012, .012, .013], fogDensity=.005)
    lv.mood('hall', key=.15, fogColor=[.085, .10, .11], fogDensity=.0040)
    RB = {'floor': 'RubberFloor', 'ceil': 'BlackMatte', 'wall': 'RubberPanel', 'vault': 'RubberPanel', '*': 'RubberPanel'}
    RS = {'floor': 'RubberFloor', 'ceil': 'BlackMatte', 'wall': 'RubberSquare', '*': 'RubberSquare'}
    CD = {'floor': 'ConcreteFloorDark', 'ceil': 'ConcreteDark', 'wall': 'ConcreteDark', 'vault': 'ConcreteDark', '*': 'ConcreteDark'}
    CW = {'floor': 'ConcreteFloor', 'ceil': 'ConcreteDark', 'wall': 'ConcreteWall', 'vault': 'ConcreteWall', '*': 'ConcreteWall'}
    CL = {'floor': 'ConcreteFloor', 'ceil': 'ConcreteLight', 'wall': 'ConcreteLight', 'vault': 'ConcreteLight', '*': 'ConcreteLight'}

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

    # ------------------------------------------------------------------ AB: a passage here, a hypostyle hall across W
    lv.edge('A', 'B', 'black', 3)
    passage(lv, (0.25, 0, 3.4, 0), (0.25, 0, 14.4, 0), rect(-1.15, 1.15, 0, 2.6), 1.6, RB, name='AB.core')
    lv.free(box((-0.9, 1.4), (0, 2.6), (5.2, 12.6), (-11.0, 11.0)), {**RB, 'floor': 'ConcreteFloorDark'}, 'AB.hypostyle', texelW=0.7)
    for z in (6.9, 10.9):
        for k in (-4, -3, -2, -1, 1, 2, 3, 4):
            lv.solid(plan4(disc(0.34, 16), (0.25, 0, z, 2.35 * k), EZ, EW, EX, (0, 2.6), (-1.15, 1.15)), 'RubberPanel', 'AB.column', texel=0.5)
    for sg in (-1, 1):
        s = box((-0.9, 1.4), (0.5, 2.1), (5.6, 12.2), (11.0 - 0.02, 11.6) if sg > 0 else (-11.6, -11.0 + 0.02))
        lv.free(s, {'*': 'BlackMatte', 'wall': 'BlackMatte', 'w+' if sg > 0 else 'w-': 'LightDay'}, 'AB.end', map=False)
    # two short bars of light across the passage are lines of 21 m in the other plane
    for z in (5.5, 8.9, 12.3):
        recess(lv, 'y+', 2.6, dict(x=(-0.7, 1.2), z=(z - 0.05, z + 0.05), w=(-10.7, 10.7)), 0.12, 'BlackMatte', 'LightLine')

    # ------------------------------------------------------------------ B: 8 x 12 x 5 under a stepped shaft of light
    lv.group('B', 'room', (0, 0, 20, 0), 'black', 3)
    wB = (-3.6, 3.6)
    lv.free(box((-4, 4), (0, 5), (13.6, 26.2), wB), RS, 'B.room')
    for (z0, z1, h, dp) in ((14.6, 16.8, 2.4, 0.7), (18.0, 20.8, 3.3, 1.9), (22.2, 25.4, 2.5, 1.2)):
        recess(lv, 'x-', -4, dict(z=(z0, z1), y=(0.0, h), w=(-2.8, 2.8)), dp, RB)
    recess(lv, 'y+', 3.3, dict(x=(-5.8, -4.4), z=(18.3, 18.42), w=(-2.8, 2.8)), 0.14, 'BlackMatte', 'LightLineCold')
    # nested squares climb towards the light and drift sideways, also along W
    for (x0, x1, z0, z1, y0, y1, w0, w1, top) in ((-3.2, 3.0, 15.2, 24.6, 4.9, 6.6, -3.0, 3.0, 'BlackMatte'), (-2.4, 2.4, 16.6, 22.8, 6.5, 8.3, -2.2, 2.8, 'BlackMatte'), (-1.2, 1.9, 17.8, 21.2, 8.2, 11.0, -1.4, 2.6, 'LightDay')):
        lv.free(box((x0, x1), (y0, y1), (z0, z1), (w0, w1)), {**RS, 'ceil': top, 'wall': 'RubberPanel'}, 'B.step', map=False)
    window(lv, 'z+', 26.2, dict(x=(0.8, 3.6), y=(2.6, 4.7), w=(-3.0, 3.0)), 1.5, 'LightDay', 'ConcreteDark')
    slab(lv, (2.9, 4.0), (0, 0.45), (14.0, 17.6), wB, {'*': 'RubberSquare', 'ceil': 'RubberFloor'})
    lv.sound('vent_loop', (0, 8.6, 20, 0), 22, .5)

    # ------------------------------------------------------------------ BC: offset flight +1.2
    lv.edge('B', 'C', 'black', 1)
    f = 1.2
    lv.free(box((3.2, 9.6), (0, 4.2), (20.2, 22.8), (-1.8, 1.8)), RB, 'BC.low')
    lv.free(box((8.4, 14.4), (0, 4.4), (18.0, 22.8), (-1.8, 1.8)), CD, 'BC.turn')
    stairs(lv, 'x', 1, 5.2, (20.2, 22.8), (-1.8, 1.8), 0.0, 8, rise=0.15, tread=0.30, mats='ConcreteFloorDark', base=0.0, landing=7.2)
    slab(lv, (8.2, 14.6), (0, f), (18.0, 22.8), (-1.8, 1.8), {'*': 'ConcreteFloorDark'})
    recess(lv, 'z+', 22.8, dict(x=(5.0, 13.6), y=(3.9, 3.98), w=(-1.6, 1.6)), 0.16, 'BlackMatte', 'LightLine')

    # ------------------------------------------------------------------ C: 15 x 16 x 15, wedge of light, blocks turned in (x, w)
    lv.group('C', 'room', (20, f, 20, 0), 'wedge', 2)
    wC = (-5.0, 5.0)
    T = f + 15.0
    C = {'floor': 'ConcreteFloorDark', 'ceil': 'ConcreteDark', 'wall': 'ConcretePanel', '*': 'ConcretePanel', 'x+': 'RubberPanel'}
    lv.free(box((13.5, 28.5), (f, T), (11.5, 27.5), wC), C, 'C.hall', texel=0.6)
    s = elevation(poly([(15.0, T), (28.5, T), (28.5, f + 1.1)]), 'z', (9.4, 11.52), (-4.4, 4.4))
    lv.free(s, {'*': 'ConcreteLight', 'wall': 'ConcreteLight', 'end-': 'LightDay', 'ceil': 'ConcreteLight'}, 'C.wedge', map=False)
    KB = {'*': 'RubberSquare', 'wall': 'RubberSquare'}
    for (y0, y1, h, hz, deg, m) in ((f, f + 4.6, 1.75, 1.6, 45, KB), (f + 4.6, f + 8.2, 1.5, 1.4, 0, 'ConcretePanel'), (f + 8.2, f + 11.2, 1.5, 1.25, 45, KB)):
        turned(lv, (16.6, 24.9, 0.0), h, hz, (y0, y1), deg, m, 'C.stack', map=(y0 == f))
    # a gallery over the dead end, reached by a flight below the light
    g = f + 5.4
    W = {'ceil': 'ConcreteFloorDark', '*': 'ConcretePanel'}
    flight(lv, (27.4, f, 13.4, 0), (27.4, g, 24.2, 0), 1.1, wC, mats='ConcretePanel', name='C.up', soffit=0.32)
    slab(lv, (19.6, 28.5), (g - 0.6, g), (24.2, 27.5), wC, W, name='C.gallery', map=True)
    parapet(lv, (26.3, f, 13.4, 0), (26.3, g, 24.2, 0), wC, off=0.07, mats='ConcretePanel')
    parapet(lv, (19.6, g, 24.27, 0), (26.3, g, 24.27, 0), wC, mats='ConcretePanel')
    parapet(lv, (19.67, g, 24.2, 0), (19.67, g, 27.5, 0), wC, mats='ConcretePanel')
    recess(lv, 'z+', 27.5, dict(x=(21.0, 25.4), y=(g, g + 2.5), w=(-4.2, 4.2)), 2.0, RB)
    recess(lv, 'y-', f, dict(x=(26.0, 26.1), z=(14.0, 24.0), w=wC), 0.08, 'ConcreteDark', 'LightLineCold')
    lv.checkpoint((15.6, f, 20.2, 0))
    lv.hint('rotate_rn')
    # tall and low luminous marks: the same silhouette from two hidden sides
    slab(lv, (21.2, 21.28), (f + 0.1, f + 2.9), (27.38, 27.46), (0.0, 5.0), 'LightLineCold', collide=False)
    slab(lv, (21.9, 21.98), (f + 0.1, f + 1.7), (27.38, 27.46), (-5.0, 5.0), 'LightLineCold', collide=False)

    # ------------------------------------------------------------------ CG, G: low matt dead end
    lv.edge('C', 'G', 'pocket', 3)
    lv.free(box((22.6, 24.6), (f, f + 2.3), (26.6, 33.8), (-1.5, 1.5)), RB, 'CG.core')
    lv.group('G', 'room', (20, f, 40, 0), 'pocket', 3)
    lv.free(box((20.6, 25.8), (f, f + 2.4), (33.0, 39.4), (-2.4, 2.4)), RB, 'G.pocket')
    recess(lv, 'z+', 39.4, dict(x=(21.0, 25.4), y=(f, f + 0.10), w=(-2.4, 2.4)), 0.2, 'BlackMatte', 'LightLineWarm')
    recess(lv, 'x+', 25.8, dict(z=(34.0, 39.0), y=(f + 2.2, f + 2.3), w=(-2.4, 2.4)), 0.2, 'BlackMatte', 'LightLineWarm')

    # ------------------------------------------------------------------ CD along +W
    lv.edge('C', 'D', 'black', 3)
    funnel(lv, 5.0, 9.0, (16.4, 25.6, f, f + 9.0, 15.0, 23.4), (18.6, 21.4, f, f + 2.8, 18.6, 21.4), CD, 'CD.funnel')
    passage(lv, (20, f, 20, 8.4), (20, f, 20, 16.0), rect(-1.4, 1.4, 0, 2.8), 1.4, RB, ext=(0.7, 1.0), name='CD.core')
    for w0 in (10.6, 13.4):
        recess(lv, 'y-', f, dict(x=(18.7, 18.78), z=(18.7, 21.3), w=(w0 - 0.8, w0 + 0.8)), 0.1, 'BlackMatte', 'LightLineCold')

    # ------------------------------------------------------------------ D: 7 x 10, the ceiling jumps from 3.2 to 11 m
    lv.group('D', 'room', (20, f, 20, 20), 'black', 3)
    wD = (15.0, 25.0)
    lv.free(box((16.6, 23.4), (f, f + 3.2), (15, 25), wD), RB, 'D.room')
    lv.free(box((16.6, 20.4), (f, f + 11.0), (15, 20.6), wD), {**RB, 'ceil': 'BlackMatte'}, 'D.shaft')
    for k, z in enumerate((15.8, 17.0, 18.2, 19.4)):
        recess(lv, 'x-', 16.6, dict(z=(z, z + 0.26), y=(f + 0.3 + 0.8 * k, f + 9.6), w=wD), 0.25, 'ConcreteLight', 'LightDay')
    slab(lv, (21.8, 23.4), (f, f + 0.45), (15, 19.8), wD, {'*': 'RubberSquare', 'ceil': 'RubberFloor'})
    for (y, x0) in ((f + 5.2, 18.2), (f + 7.8, 17.0)):
        slab(lv, (x0, x0 + 2.6), (y, y + 1.5), (15, 20.6), (17.0, 23.5), 'RubberSquare')
    recess(lv, 'y+', f + 3.2, dict(x=(19.6, 23.0), z=(24.4, 24.9), w=wD), 0.5, 'ConcreteLight', 'LightDaySoft')

    # ------------------------------------------------------------------ DE: down 1.2
    lv.edge('D', 'E', 'black', 1)
    lv.free(box((19.4, 21.8), (0, 4.4), (24.2, 32.0), (18.2, 21.8)), CD, 'DE.core')
    stairs(lv, 'z', -1, 28.6, (19.4, 21.8), (18.2, 21.8), 0.0, 8, rise=0.15, tread=0.30, mats='ConcreteFloorDark', base=0.0, landing=2.4)
    recess(lv, 'x+', 21.8, dict(z=(25.0, 31.0), y=(3.3, 3.4), w=(18.4, 21.6)), 0.15, 'BlackMatte', 'LightLine')

    # ------------------------------------------------------------------ E: 17 x 19 x 17, arches behind arches and the station
    lv.group('E', 'room', (20, 0, 40, 20), 'hall', 4)
    wE = (14.6, 25.4)
    E = {'floor': 'ConcreteFloor', 'ceil': 'ConcreteDark', 'wall': 'ConcreteWall', '*': 'ConcreteWall'}
    AR = {'*': 'ConcreteLight', 'wall': 'ConcreteLight', 'floor': 'ConcreteFloor', 'vault': 'ConcreteLight'}
    lv.free(box((11.0, 28.0), (0, 17), (31, 36.4), wE), E, 'E.front', texel=0.6)
    lv.free(box((11.0, 28.0), (0, 13), (37.7, 40.0), wE), E, 'E.middle')
    lv.free(box((12.5, 28.0), (0, 15), (41.4, 50.0), wE), {**E, 'x+': 'RubberPanel'}, 'E.back', texel=0.6)
    door(lv, 'z', (18.2, 36.4), 1.3, 9.4, 4.6, 4.7, 0.0, wE, AR, seg=24, ov=0.8, map=True)
    door(lv, 'z', (20.6, 40.0), 1.4, 6.0, 3.4, 3.0, 0.0, wE, AR, seg=20, ov=0.8, map=True)
    door(lv, 'z', (25.0, 36.4), 1.3, 3.0, 3.2, 1.5, 8.2, wE, AR, seg=16, ov=0.2)
    door(lv, 'z', (15.4, 40.0), 1.4, 2.6, 2.4, 1.3, 7.6, wE, AR, seg=16, ov=0.2)
    recess(lv, 'z+', 40.0, dict(x=(25.4, 26.2), y=(1.0, 9.4), w=wE), 1.0, 'ConcreteLight', 'LightWarm')
    window(lv, 'x-', 11.0, dict(z=(32.2, 35.0), y=(6.4, 15.4), w=(15.4, 24.6)), 1.6, 'LightDay', 'ConcreteLight')
    top_cove(lv, 'z+', 50.0, (12.5, 28.0), wE, 15.0, h=0.9, depth=0.9, light='LightDay')
    skylight(lv, (12.4, 26.6), (38.2, 39.5), wE, 13.0, 3.0, 'LightDaySoft', 'ConcreteLight', side='z+')
    slab(lv, (24.6, 28.0), (0, 5.2), (31, 34.6), wE, 'RubberSquare', map=True)
    lv.checkpoint((20.4, 0, 33.2, 20))
    frame_station(lv, 'F04', (20.6, 0, 45.4, 20.0), EZ, FRAMES['F04'], 'G.F04')

    # ------------------------------------------------------------------ EF: -X, gate, F, exit
    lv.edge('E', 'F', 'black', 3)
    q = passage(lv, (12.5, 0, 44.6, 20), (3.0, 0, 44.6, 20), rect(-1.2, 1.2, 0, 2.7), 1.5, RB, ext=(0.9, 0.9), name='EF.core')
    slab_gate(lv, 'G.F04', 'E', 'F', q, 2.2, 2.6, 1.2, 2.7, 1.5)
    recess(lv, 'z+', 45.8, dict(x=(3.6, 9.0), y=(2.36, 2.44), w=(18.7, 21.3)), 0.14, 'BlackMatte', 'LightLineCold')
    lv.group('F', 'goal', (0, 0, 40, 20), 'hall', 1)
    lv.free(elevation(quarter(-3.4, 3.2, 0, 7.6, 5.4, 'left', 12), 'z', (40.6, 49.0), (17.0, 23.0)), CL, 'F.room')
    recess(lv, 'z-', 40.6, dict(x=(-3.2, 3.0), y=(0, 0.08), w=(17, 23)), 0.25, 'ConcreteDark', 'LightLine')
    skylight(lv, (2.0, 3.2), (40.6, 49.0), (17, 23), 7.6, 2.4, 'LightDaySoft', 'ConcreteLight', side='x+')
    lv.group('X', 'exit', (0, 0, 50, 20), 'hall', 0)
    exit_passage(lv, (0.6, 0, 48.4, 20), EZ, 5.4, group='X', mats=CW, a=0.85, h=2.6)
    lv.link('F', 'X')

    lv.view('entry', (0, 0, -2.6, 0), 0, 0)
    lv.view('narrow', (0.25, 0, 5.6, 0), 0, 0)
    lv.view('wide', (0.25, 0, 5.6, 0), 0, 0, turns=[('rn', 90)])
    lv.view('wide2', (0.25, 0, 6.0, -9.6), 0, 2, turns=[('rn', 90), ('rf', -62)])
    lv.view('pockets', (2.2, 0, 14.2, 0), -18, 16)
    lv.view('wedge', (14.6, f, 23.0, 0), 128, 14)
    lv.view('stack', (22.6, f, 14.2, 0), -30, 14)
    lv.view('stack45', (22.6, f, 14.2, 1.4), -30, 14, turns=[('rn', 45)])
    lv.view('slits', (21.8, f, 23.8, 20), -152, 16)
    lv.view('arch', (21.6, 0, 31.8, 20), -8, 12)
    lv.view('station', (21.2, 0, 42.2, 20), -8, 2)
    lv.view('back', (18.0, 0, 49.0, 20), 172, 8)
    lv.view('goal', (2.2, 0, 43.4, 20), -20, 6)
    lv.go((0.2, 0, 4, 0), (0.25, 0, 14.6, 0), (1.6, 0, 21.4, 0), (4.6, 0, 21.5, 0), (8.6, f, 21.5, 0), (9.6, f, 20.4, 0), (15.4, f, 20.2, 0), (20, f, 20, 1), (20, f, 20, 19.6), (20.6, f, 25.4, 20),
          (20.6, 0, 30.6, 20), (20.4, 0, 33.6, 20), (20.4, 0, 38.6, 20), (20.4, 0, 42.2, 20), (20.6, 0, 43.6, 20))
    lv.go((20.6, 0, 45.42, 20), tol=0.045)
    lv.act('frame', 'F04')
    lv.act('basis')
    lv.go((20.6, 0, 43.8, 20), (17.6, 0, 43.5, 20), (13.6, 0, 44.6, 20), (2.2, 0, 44.6, 20), (0.6, 0, 47.0, 20))
    lv.act('exit')
    return lv
