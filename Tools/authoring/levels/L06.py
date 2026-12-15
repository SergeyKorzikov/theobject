"""L06 Diagonal - an inclined perspective.  Cell 24 m.  The only way leads along x and w at the same time."""
from kit import *
from spec import *
from to4author import *


def build():
    lv = Level('L06', 'Diagonal', 24)
    lv.abilities = ['walk', 'yaw', 'visual_pitch', 'move_n', 'rotate_fn', 'rotate_rn']
    lv.mood('low', key=.12, fogColor=[.05, .055, .06], fogDensity=.0035)
    lv.mood('hall', key=.15, fogColor=[.085, .095, .105], fogDensity=.0030)
    lv.mood('seam', key=.12, fogColor=[.04, .055, .065], fogDensity=.0035)
    lv.mood('blind', key=.10, fogColor=[.03, .03, .032], fogDensity=.004)
    W = {'floor': 'ConcreteFloor', 'ceil': 'WhitePlaster', 'wall': 'WhitePlaster', '*': 'WhitePlaster'}
    C = {'floor': 'ConcreteFloor', 'ceil': 'ConcreteLight', 'wall': 'ConcreteWall', '*': 'ConcreteWall', 'cut': 'ConcreteLight'}
    D = {'floor': 'ConcreteFloorDark', 'ceil': 'ConcreteDark', 'wall': 'ConcreteDark', '*': 'ConcreteDark'}
    dg = unit(V(1, 0, 0, 1))

    # ------------------------------------------------------------------ A: 2.4 x 9 x 3, a leaning wall
    lv.group('A', 'start', (0, 0, 0, 0), 'low', 0, landmark=True)
    lv.start = V(0, 0, -3.8, 0)
    entry(lv, -4.9, -3.0, mats=W, h=2.6, a=0.95, ht=1.6)
    wA = (-2.4, 2.4)
    lv.free(elevation(poly([(-1.2, 0), (1.2, 0), (2.0, 3.0), (-1.2, 3.0)]), 'z', (-3.6, 5.0), wA), W, 'A.room')
    lv.checkpoint((0, 0, -3.2, 0))
    lv.landmark('A', (0, 0, 0, 0), 2)
    recess(lv, 'x-', -1.2, dict(z=(-3.4, 4.8), y=(0.0, 0.08), w=wA), 0.22, 'ConcreteDark', 'LightLine')

    # ------------------------------------------------------------------ AB: +0.9 in two offset runs
    lv.edge('A', 'B', 'low', 0)
    f = 0.9
    lv.free(box((-1.2, 1.2), (0, 3.6), (4.2, 10.4), (-1.8, 1.8)), W, 'AB.low')
    lv.free(box((-1.2, 3.0), (0.0, f + 2.9), (9.4, 16.6), (-1.8, 1.8)), W, 'AB.high')
    stairs(lv, 'z', 1, 6.4, (-1.2, 1.2), (-1.8, 1.8), 0.0, 6, rise=0.15, tread=0.32, mats='ConcreteLight', base=0.0, landing=2.4)
    slab(lv, (-1.2, 3.0), (0.0, f), (10.2, 16.6), (-1.8, 1.8), {'*': 'ConcreteFloor'})
    slab(lv, (1.2, 3.0), (0.0, f), (9.4, 10.2), (-1.8, 1.8), {'*': 'ConcreteFloor'})
    recess(lv, 'x+', 3.0, dict(z=(9.6, 16.0), y=(f + 2.2, f + 2.3), w=(-1.6, 1.6)), 0.2, 'ConcreteDark', 'LightLineWarm')

    # ------------------------------------------------------------------ B: 20 x 17 x 10 with a leaning face and a pier
    lv.group('B', 'room', (0, f, 24, 0), 'hall', 2)
    wB = (-4.6, 9.6)
    prof = poly([(-10, f), (9.2, f), (11.6, f + 10), (-10, f + 10)])
    lv.free(elevation(prof, 'z', (15.5, 32.5), wB), C, 'B.hall')
    top_cove(lv, 'z+', 32.5, (-10, 11.2), wB, f + 10, h=0.9, depth=0.7, light='LightDay')
    window(lv, 'x-', -10, dict(z=(16.6, 18.0), y=(f, f + 9.2), w=(-4.0, 9.0)), 1.6, 'LightDay', 'ConcreteLight')
    lv.solid(elevation(poly([(-6.4, f), (-3.6, f), (-4.6, f + 10), (-6.4, f + 10)]), 'z', (25.6, 29.4), wB), {'*': 'ConcretePanel'}, 'B.pier', map=True)
    slab(lv, (-10, -6.4), (f + 3.1, f + 10), (25.6, 32.5), wB, 'ConcretePanel')
    floor_cove(lv, 'z-', 15.5, (3.4, 9.0), wB, y=f, light='LightLineCold')
    lv.checkpoint((1.0, f, 18.6, 0))
    lv.sound('vent_loop', (0, f + 9, 28, 0), 30, .5)

    # ------------------------------------------------------------------ BE, E: blind branch
    lv.edge('B', 'E', 'blind', 0)
    lv.free(box((-18.2, -9.2), (f, f + 2.6), (28.2, 30.8), (-1.6, 1.6)), D, 'BE.core')
    lv.group('E', 'room', (-24, f, 24, 0), 'blind', 0)
    lv.free(box((-24.0, -17.4), (f, f + 3.5), (24.6, 32.4), (-2.8, 2.8)), D, 'E.pocket')
    skylight(lv, (-24.0, -22.6), (25.0, 27.0), (-2.4, 2.4), f + 3.5, 2.6, 'LightDaySoft', 'ConcreteDark')

    # ------------------------------------------------------------------ BC: the real XW diagonal, +1.2
    lv.edge('B', 'C', 'seam', 0)
    g = 2.1
    P0, P1 = V(9.0, f, 24, 9.0), V(17.4, g, 24, 17.4)
    pas = Passage(P0, P1)
    L = pas.len
    core = rect(-1.5, 1.5, 0, 3.0)
    passage(lv, P0, P1, core, 1.15, W, ext=(1.0, 3.2), name='BC.core')
    # the throat narrows from 4.0 to 2.2 m between the two halls
    taper_bay(lv, pas, 0.8, 5.0, 1.3, core, rect(-2.0, 2.0, 0, 4.2), (1.15, 1.5), W)
    taper_bay(lv, pas, 7.2, 11.2, 1.3, core, rect(-1.9, 1.9, 0, 3.7), (1.15, 1.5), W)
    for a, b in ((1.1, 4.9), (5.5, 7.9), (8.5, L - 0.2)):
        seam(lv, pas, (a, b), 'floor', 0.0, (-1.1, 1.1), depth=0.07, s=(-1.36, -1.28), light='LightLineCold')
    for a, b in ((5.2, 7.0),):
        seam(lv, pas, (a, b), 'right', (2.1, 2.2), (-1.1, 1.1), depth=0.14, hs=1.5, light='LightLine')
    # the same line already runs across the floor of B: a point in one section, a line in another
    guide = Passage(V(-3.0, f, 24, -3.0), V(8.2, f, 24, 8.2))
    seam(lv, guide, (0.0, guide.len), 'floor', 0.0, (-0.9, 0.9), depth=0.07, s=(-1.36, -1.28), light='LightLineCold', group='B')
    for k in range(5):
        q = guide.at(1.2 + 2.0 * k, -2.6, 0, 0)
        lv.solid(Passage(q, q + dg).slab((-0.05, 0.05), (-0.05, 0.05), (0.0, 0.9 + 0.45 * k), (-0.9, 0.9)), {'*': 'LightLineCold'}, 'B.mark', collide=False, group='B')

    # ------------------------------------------------------------------ C: 10 x 14 x 5 on +2.1
    lv.group('C', 'room', (24, g, 24, 24), 'hall', 1)
    wC = (17.2, 31.0)
    prof = poly([(17.6, g), (29.6, g), (29.6, g + 5), (19.4, g + 5)])
    lv.free(elevation(prof, 'z', (17, 31), wC), C, 'C.room')
    skylight(lv, (27.6, 29.6), (17, 31), wC, g + 5, 2.6, 'LightDay', 'ConcreteLight', side='x+')
    recess(lv, 'z-', 17, dict(x=(20.4, 29.4), y=(g, g + 0.09), w=wC), 0.25, 'ConcreteDark', 'LightLineCold')
    slab(lv, (26.6, 29.6), (g, g + 2.7), (17, 20.4), wC, 'ConcretePanel', map=True)
    lv.checkpoint((21.6, g, 22.0, 22.0))
    frame_station(lv, 'F06', (24.2, g, 26.2, 24.0), EZ, FRAMES['F06'], 'G.F06')

    # ------------------------------------------------------------------ CD: gate, descent of 2.1 m
    lv.edge('C', 'D', 'low', 0)
    x0 = 21.2
    q = passage(lv, (x0, g, 31.0, 24), (x0, g, 34.2, 24), rect(-1.15, 1.15, 0, 2.8), 1.5, W, ext=(0.9, 0.4), name='CD.mouth')
    slab_gate(lv, 'G.F06', 'C', 'D', q, 0.9, 1.3, 1.15, 2.8, 1.5)
    lv.free(box((x0 - 1.15, x0 + 1.15), (0, g + 2.8), (33.6, 42.0), (22.5, 25.5)), W, 'CD.flight')
    stairs(lv, 'z', -1, 38.8, (x0 - 1.15, x0 + 1.15), (22.5, 25.5), 0.0, 14, rise=0.15, tread=0.30, mats='ConcreteLight', base=0.0, landing=1.2)
    recess(lv, 'x-', x0 - 1.15, dict(z=(34.0, 41.2), y=(2.6, 2.7), w=(22.7, 25.3)), 0.2, 'ConcreteDark', 'LightLine')

    # ------------------------------------------------------------------ D: 7 x 12 x 5
    lv.group('D', 'goal', (24, 0, 48, 24), 'hall', 0)
    wD = (20.0, 28.0)
    prof = poly([(19.4, 0), (26.6, 0), (25.2, 5), (19.4, 5)])
    lv.free(elevation(prof, 'z', (41.2, 53.4), wD), C, 'D.room')
    top_cove(lv, 'x-', 19.4, (41.2, 53.4), wD, 5, h=0.6, depth=0.5, light='LightDay')
    recess(lv, 'z-', 41.2, dict(x=(22.8, 26.2), y=(0, 2.6), w=wD), 0.6, 'ConcretePanel')
    lv.group('X', 'exit', (24, 0, 54, 24), 'hall', 0)
    exit_passage(lv, (23.6, 0, 52.8, 24.0), EZ, 5.6, group='X', mats=W, a=0.85, h=2.6)
    lv.link('D', 'X')

    lv.view('entry', (0, 0, -3.4, 0), 0, 4)
    lv.view('reveal', (1.4, f, 15.4, 0), -14, 6)
    lv.view('hall', (7.4, f, 30.2, 0), -134, 4)
    lv.view('diag', (-2.0, f, 23.4, -2.0), 0, 2, turns=[('rn', 45), ('rf', -90)])
    lv.view('mouth', (5.4, f, 24.0, 5.4), 0, 2, turns=[('rn', 45), ('rf', -90)])
    lv.view('inside', (11.8, 1.302, 24.0, 11.8), 0, 0, turns=[('rn', 45), ('rf', -90)])
    lv.view('room', (19.4, g, 19.0, 24), 34, 2)
    lv.view('station', (24.2, g, 23.8, 24), 0, -6)
    lv.view('flight', (21.2, g, 32.6, 24), 0, -10)
    lv.view('goal', (24.6, 0, 42.4, 24), -16, 4)
    lv.go((0, 0, 4.4, 0), (0, f, 9.4, 0), (1.4, f, 11.0, 0), (1.6, f, 17.4, 0), (0.6, f, 24.0, 0.6))
    lv.act('turn', '', (2, 45))
    lv.go((8.6, f, 24, 8.6), (18.4, g, 24, 18.4), (20.2, g, 22.4, 20.2))
    lv.act('basis')
    lv.go((24.2, g, 23.4, 24.0))
    lv.go((24.2, g, 26.22, 24.0), tol=0.045)
    lv.act('frame', 'F06')
    lv.act('basis')
    lv.go((24.2, g, 24.4, 24), (21.2, g, 24.6, 24), (21.2, g, 32.6, 24), (21.2, 0, 41.2, 24), (23.6, 0, 43.4, 24), (23.6, 0, 52.0, 24))
    lv.act('exit')
    return lv
