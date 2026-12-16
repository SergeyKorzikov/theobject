"""L05 Form - the hall of the hyperobject.  Cell 30 m.  Key A is turned in XW and slides into a short socket.
Round forms: a dome that swells along W, a vaulted hall with round steps, an aisle behind tall arches, a rotunda."""
from kit2 import *
from spec import *


def build():
    lv = Level('L05', 'Form', 30)
    lv.abilities = ['walk', 'yaw', 'visual_pitch', 'move_n', 'rotate_fn', 'rotate_rn', 'object']
    lv.mood('low', key=.13, fogColor=[.06, .05, .04], fogDensity=.0035, tint=[1.01, 1, .98])
    lv.mood('arch', key=.15, fogColor=[.09, .08, .065], fogDensity=.0035, tint=[1.01, 1, .98])
    lv.mood('hall', key=.14, fogColor=[.085, .088, .09], fogDensity=.0034)
    lv.mood('goal', key=.15, fogColor=[.09, .09, .09], fogDensity=.003)
    P = {'floor': 'FloorPolished', 'ceil': 'WhitePlaster', 'wall': 'WhitePlaster', 'vault': 'WhitePlaster', '*': 'WhitePlaster'}
    Q = {'floor': 'ConcreteFloor', 'ceil': 'PlasterRough', 'wall': 'PlasterRough', 'vault': 'WhitePlaster', '*': 'PlasterRough'}
    C = {'floor': 'FloorPolished', 'ceil': 'ConcreteDark', 'wall': 'ConcreteWall', 'vault': 'ConcreteWall', '*': 'ConcreteWall'}
    S = {'floor': 'FloorPolished', 'ceil': 'ConcreteLight', 'wall': 'ConcreteLight', 'vault': 'ConcreteLight', '*': 'ConcreteLight'}

    # ------------------------------------------------------------------ A: 3 x 9 x 3, steps up and a turn into +W
    h = 2.4
    lv.group('A', 'start', (0, 0, 0, 0), 'low', 0, landmark=True)
    lv.start = V(0, 0, -5.4, 0)
    entry(lv, -6.4, -4.6, mats=Q, h=2.7, a=1.0, ht=1.6)
    wA = (-2.6, 2.8)
    lv.free(box((-1.5, 1.5), (0, 3.0), (-5.2, 1.2), wA), Q, 'A.room')
    lv.checkpoint((0, 0, -4.6, 0))
    lv.landmark('A', (0, 0, 0, 0), 1)
    lv.free(elevation(arch(1.5, h + 1.9, 1.5, 14), 'z', (0.2, 8.6), wA), Q, 'A.flight')
    stairs(lv, 'z', 1, 0.6, (-1.5, 1.5), wA, 0.0, 16, rise=0.15, tread=0.30, mats='ConcreteLight', base=0.0, landing=3.2)
    recess(lv, 'x+', 1.5, dict(z=(-4.8, 4.6), y=(2.72, 2.80), w=wA), 0.2, 'PlasterRough', 'LightLineWarm')
    s = elevation(disc(0.75, 22, 0, h + 1.9), 'z', (8.58, 9.6), (-2.2, 2.4))
    lv.free(s, {'*': 'PlasterRough', 'vault': 'PlasterRough', 'end+': 'LightWarmSoft'}, 'A.eye', map=False)

    # ------------------------------------------------------------------ AB along +W: nested arches
    lv.edge('A', 'B', 'arch', 0)
    f = h
    pas = Passage((0, f, 6.2, 2.0), (0, f, 6.2, 21.0))
    lv.free(pas.cell(arch(1.2, 1.5, 1.2, 14), (-0.6, 19.8), 1.5), P, 'AB.core')
    for t0, t1, a, s0 in ((1.6, 5.2, 2.3, 1.8), (7.2, 11.2, 2.9, 2.1), (13.2, 17.2, 2.3, 1.8)):
        lv.free(pas.cell(arch(a, s0, a, 18), (t0, t1), 2.2), P, None, map=False)
        recess(lv, 'y-', f, dict(x=(-0.9 * a, -0.9 * a + 0.1), z=(4.4, 8.0), w=(2.0 + t0 + 0.2, 2.0 + t1 - 0.2)), 0.08, 'PlasterRough', 'LightLineWarm')

    # ------------------------------------------------------------------ B: a dome of 13 m that closes towards both hidden ends
    lv.group('B', 'room', (0, f, 0, 30), 'arch', 1)
    wB = (20.0, 39.0)
    dome(lv, (0.0, 5.0), 6.6, f, f + 2.4, 6.2, wB, P, seg=28, rings=5, name='B.dome', shrink=0.36, w0=29.5)
    lv.free(plan(disc(1.5, 24, 1.2, 4.0), (f + 7.6, f + 10.6), (26.0, 33.0)), {'*': 'WhitePlaster', 'vault': 'WhitePlaster', 'ceil': 'LightDay'}, 'B.oculus', map=False)
    lv.sphere((-3.2, f + 0.95, 2.6, 28.8), 0.95, 'CeramicWhite')
    recess(lv, 'x-', -6.0, dict(z=(3.2, 6.4), y=(f + 0.4, f + 2.2), w=(27.6, 31.4)), 1.4, 'WhitePlaster', 'LightWarmSoft')
    lv.checkpoint((0.6, f, 5.2, 25.4))

    # ------------------------------------------------------------------ BK: the mouth of the hall
    lv.edge('B', 'K', 'arch', 0)
    wS = (27.0, 33.0)
    door(lv, 'z', (0.6, 9.6), 7.6, 3.4, 2.2, 1.7, f, wS, P, seg=18, ov=0.8, map=True)

    # ------------------------------------------------------------------ K: 32 x 26 x 20
    lv.group('K', 'room', (0, 0, 30, 30), 'hall', 4)
    wK = (21.5, 38.5)
    hK = (-8.5, 8.5)
    lv.free(elevation(bowed(-20, 12, 0, 13.0, 'top', 7.0, 26), 'z', (17, 43), wK), C, 'K.hall', texel=0.7, texelW=1.8)
    W = {'ceil': 'ConcreteFloor', '*': 'ConcreteLight'}
    # round steps spread from the mouth into the hall
    n = 16
    for i in range(n):
        r = 3.6 + 0.42 * i
        lv.solid(plan4(wedge_of(r, 0, 180, 16), (0.6, 0, 17.0, 0), EX, EZ, EW, (0.0, f - 0.15 * i), wK), W, 'K.round%d' % i, map=(i in (0, n - 1)))
    # lookout +4.5 in front of the aisle
    m = 4.5
    slab(lv, (-20, -15.2), (m - 0.6, m), (27.0, 41.0), wK, W, name='K.lookout', map=True)
    flight(lv, (-18.9, 0, 18.0, 30), (-18.9, m, 27.0, 30), 1.1, hK, name='K.up', soffit=0.34)
    parapet(lv, (-17.8, 0, 18.0, 30), (-17.8, m, 27.0, 30), hK, off=-0.07)
    parapet(lv, (-17.8, m, 27.07, 30), (-15.2, m, 27.07, 30), hK)
    parapet(lv, (-15.27, m, 27.0, 30), (-15.27, m, 41.0, 30), hK)
    parapet(lv, (-20, m, 40.93, 30), (-15.2, m, 40.93, 30), hK)
    # the aisle: tall arches, seen from the lookout and from below
    lv.free(elevation(arch(2.6, 8.4, 2.6, 16, cx=-24.0), 'z', (19.0, 41.0), (22.5, 37.5)), S, 'K.aisle', texel=0.7, texelW=1.8)
    for z, a in ((22.6, 1.8), (29.4, 2.4), (36.6, 1.8)):
        lv.free(elevation(arch(a, 6.6, a, 16, cx=z), 'x', (-22.2, -19.2), (23.0, 37.0)), S, 'K.arch', map=False)
    floor_cove(lv, 'x-', -26.6, (19.6, 40.4), (22.5, 37.5), light='LightLine')
    recess(lv, 'z+', 41.0, dict(x=(-25.2, -22.8), y=(1.0, 8.6), w=(23.0, 37.0)), 1.0, 'ConcreteLight', 'LightDaySoft')
    # dark side: hanging mass and a niche with a short flight
    slab(lv, (6.6, 12), (4.4, 18), (25.0, 43), wK, 'ConcretePanel', map=False)
    recess(lv, 'x+', 12, dict(z=(27.0, 32.6), y=(0, 3.6), w=(23, 37)), 3.4, C)
    recess(lv, 'y+', 3.6, dict(x=(14.6, 15.2), z=(27.2, 32.4), w=(23, 37)), 0.4, 'ConcreteLight', 'LightWarmSoft')
    stairs(lv, 'x', 1, 12.6, (27.0, 32.6), (23, 37), 0.0, 4, rise=0.15, tread=0.36, mats='ConcreteLight', base=0.0, landing=2.0)
    # light above the pedestal
    skylight(lv, (-6.4, 1.0), (35.0, 42.2), (24.5, 35.5), 18.6, 6.0, 'LightDay', 'ConcreteLight')
    floor_cove(lv, 'x+', 12, (33.0, 42.6), wK, light='LightLineWarm')
    # spheres: mirror and ceramic; the large one hangs in the vault and grows or fades with W
    lv.sphere((-11.4, 2.2, 25.6, 30.0), 2.2, 'Chrome')
    lv.sphere((5.0, 1.15, 37.6, 28.4), 1.15, 'CeramicWhite')
    lv.sphere((-9.6, 11.6, 35.4, 31.2), 2.7, 'CeramicWhite')
    lv.checkpoint((0.6, 0, 29.6, 30.0), r=2.2)
    lv.sound('vent_loop', (0, 17, 36, 30), 42, .6)
    lv.hint('object')
    key_station(lv, 'A', (-2.0, 1.5, 39.3, 30.0), (-2.0, 1.5, 43.48, 30.0), KEYS['A'], 'G.A', floor=0.0, wallmat='MetalDark')
    lv.light((-2.0, 9.0, 37.6, 30.0), [1.0, .96, .9], 620, 12.0, dir=(0, -1, .22, 0), inner=14, outer=30, rank=3)

    # ------------------------------------------------------------------ KG gate, G: rotunda, exit
    lv.edge('K', 'G', 'goal', 0)
    q = passage(lv, (4.6, 0, 43.0, 30.0), (4.6, 0, 51.4, 30.0), arch(1.25, 1.7, 1.25, 16), 1.6, P, ext=(0.9, 1.2), name='KG.core')
    slab_gate(lv, 'G.A', 'K', 'G', q, 1.6, 2.0, 1.25, 2.95, 1.6)
    lv.group('G', 'goal', (0, 0, 60, 30), 'goal', 1)
    dome(lv, (4.4, 56.0), 5.4, 0.0, 2.8, 5.2, (25.6, 34.4), P, seg=26, rings=5, name='G.rotunda')
    lv.free(plan(disc(1.3, 24, 3.4, 55.2), (6.9, 10.0), (26.6, 33.4)), {'*': 'WhitePlaster', 'vault': 'WhitePlaster', 'ceil': 'LightDay'}, 'G.oculus', map=False)
    lv.sphere((1.4, 0.8, 58.6, 30.0), 0.8, 'Chrome')
    lv.group('X', 'exit', (0, 0, 62, 30), 'goal', 0)
    exit_passage(lv, (4.4, 0, 61.2, 30.0), EZ, 5.6, group='X', mats=P, a=0.9, h=2.7)
    lv.link('G', 'X')

    lv.view('entry', (0, 0, -5.0, 0), 0, 10)
    lv.view('arches', (0, f, 6.2, 0.4), 0, 0, turns=[('fn', 90)])
    lv.view('dome', (3.8, f, 8.6, 29), -138, 18)
    lv.view('domew', (0.0, f, 5.0, 22.4), 0, 10, turns=[('fn', 90)])
    lv.view('reveal', (0.6, f, 17.4, 30), -8, 4)
    lv.view('round', (-5.0, 0, 33.6, 30), 160, 6)
    lv.view('lookout', (-17.4, m, 38.8, 30), 128, -2)
    lv.view('aisle', (-24.4, 0, 20.2, 30), 12, 10)
    lv.view('chrome', (-5.4, 0, 21.0, 30), -62, 8)
    lv.view('pedestal', (-5.4, 0, 33.6, 30), 30, 4)
    lv.view('socket', (-2.0, 0, 36.0, 30), 0, -2)
    lv.view('goal', (4.6, 0, 52.2, 30), -8, 12)
    lv.go((0, 0, -0.4, 0), (0, f, 6.2, 0), (0, f, 6.2, 22.4), (0.6, f, 7.4, 30), (0.6, f, 18.2, 30), (0.6, 0, 29.6, 30), (-2.0, 0, 34.6, 30), (-2.0, 0, 37.2, 30))
    lv.act('key', 'A', (0, 3, 90))
    lv.act('basis')
    lv.go((-2.0, 0, 35.8, 30), (2.6, 0, 36.0, 30), (3.2, 0, 40.4, 30), (4.6, 0, 42.2, 30), (4.6, 0, 52.4, 30), (4.4, 0, 60.2, 30))
    lv.act('exit')
    return lv
