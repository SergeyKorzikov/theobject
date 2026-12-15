"""L05 Form - the hall of the hyperobject.  Cell 30 m.  Key A is turned in XW and slides into a short socket."""
from kit import *
from spec import *
from to4author import *


def build():
    lv = Level('L05', 'Form', 30)
    lv.abilities = ['walk', 'yaw', 'visual_pitch', 'move_n', 'rotate_fn', 'rotate_rn', 'object']
    lv.mood('low', key=.13, fogColor=[.06, .05, .04], fogDensity=.0035, tint=[1.01, 1, .98])
    lv.mood('arch', key=.15, fogColor=[.09, .08, .065], fogDensity=.0035, tint=[1.01, 1, .98])
    lv.mood('hall', key=.13, fogColor=[.075, .078, .08], fogDensity=.0028)
    lv.mood('goal', key=.15, fogColor=[.09, .09, .09], fogDensity=.003)
    P = {'floor': 'FloorPolished', 'ceil': 'WhitePlaster', 'wall': 'WhitePlaster', 'vault': 'WhitePlaster', '*': 'WhitePlaster'}
    Q = {'floor': 'ConcreteFloor', 'ceil': 'PlasterRough', 'wall': 'PlasterRough', 'vault': 'WhitePlaster', '*': 'PlasterRough'}
    C = {'floor': 'FloorPolished', 'ceil': 'ConcreteDark', 'wall': 'ConcreteWall', '*': 'ConcreteWall'}

    # ------------------------------------------------------------------ A: 3 x 9 x 3, steps up and a turn into +W
    h = 2.4
    lv.group('A', 'start', (0, 0, 0, 0), 'low', 0, landmark=True)
    lv.start = V(0, 0, -5.4, 0)
    entry(lv, -6.4, -4.6, mats=Q, h=2.7, a=1.0, ht=1.6)
    wA = (-2.6, 2.8)
    lv.free(box((-1.5, 1.5), (0, 3.0), (-5.2, 1.2), wA), Q, 'A.room')
    lv.checkpoint((0, 0, -4.6, 0))
    lv.landmark('A', (0, 0, 0, 0), 1)
    lv.free(box((-1.5, 1.5), (0, h + 3.2), (0.2, 8.6), wA), Q, 'A.flight')
    stairs(lv, 'z', 1, 0.6, (-1.5, 1.5), wA, 0.0, 16, rise=0.15, tread=0.30, mats='ConcreteLight', base=0.0, landing=3.2)
    recess(lv, 'x+', 1.5, dict(z=(-4.8, 4.6), y=(2.72, 2.80), w=wA), 0.2, 'PlasterRough', 'LightLineWarm')
    skylight(lv, (-1.5, 1.5), (6.4, 8.6), wA, h + 3.2, 2.4, 'LightWarmSoft', 'PlasterRough', side='z+')

    # ------------------------------------------------------------------ AB along +W: nested arches, two spheres in view
    lv.edge('A', 'B', 'arch', 0)
    f = h
    pas = Passage((0, f, 6.2, 2.0), (0, f, 6.2, 21.0))
    lv.free(pas.cell(arch(1.2, 1.5, 1.2, 14), (-0.6, 19.8), 1.5), P, 'AB.core')
    for t0, t1, a, s0 in ((1.6, 5.2, 2.3, 1.8), (7.2, 11.2, 2.9, 2.1), (13.2, 17.2, 2.3, 1.8)):
        lv.free(pas.cell(arch(a, s0, a, 18), (t0, t1), 2.2), P, None, map=False)
        recess(lv, 'y-', f, dict(x=(-0.9 * a, -0.9 * a + 0.1), z=(4.4, 8.0), w=(2.0 + t0 + 0.2, 2.0 + t1 - 0.2)), 0.08, 'PlasterRough', 'LightLineWarm')

    # ------------------------------------------------------------------ B: 9 x 13 x 6, high window over the great hall
    lv.group('B', 'room', (0, f, 0, 30), 'arch', 0)
    wB = (20.4, 38.0)
    lv.free(box((-4.5, 4.5), (f, f + 6), (-2.0, 11.0), wB), P, 'B.room')
    lv.sphere((-2.9, f + 0.95, 1.2, 28.0), 0.95, 'CeramicWhite')
    window(lv, 'x-', -4.5, dict(z=(2.8, 7.6), y=(f + 2.6, f + 5.2), w=(21.4, 37.0)), 1.1, 'LightWarmSoft', 'WhitePlaster')
    slab(lv, (2.6, 4.5), (f + 2.9, f + 6), (-2.0, 11.0), wB, 'PlasterRough')
    recess(lv, 'z-', -2.0, dict(x=(-0.8, 1.6), y=(f, f + 3.4), w=(22, 36)), 1.4, P)
    skylight(lv, (-0.8, 1.6), (-3.4, -2.5), (22, 36), f + 3.4, 1.4, 'LightDay', 'WhitePlaster')
    lv.checkpoint((0.6, f, 5.2, 24.4))

    # ------------------------------------------------------------------ BK: flight down into the hall
    lv.edge('B', 'K', 'arch', 0)
    wS = (27.0, 33.0)
    door(lv, 'z', (0.6, 11.0), 6.2, 3.4, 2.2, 1.7, f, wS, P, seg=18, ov=0.8, map=True)

    # ------------------------------------------------------------------ K: 32 x 26 x 16
    lv.group('K', 'room', (0, 0, 30, 30), 'hall', 4)
    wK = (21.5, 38.5)
    lv.free(box((-20, 12), (0, 16), (17, 43), wK), C, 'K.hall')
    W = {'ceil': 'ConcreteFloor', '*': 'ConcreteLight'}
    slab(lv, (-2.2, 5.0), (0, f), (17, 19.6), wK, W, name='K.landing', map=True)
    stairs(lv, 'z', -1, 24.4, (-1.1, 2.3), wK, 0.0, 16, rise=0.15, tread=0.30, mats='ConcreteLight', base=0.0)
    glass_rail(lv, 'x', 19.56, (-2.2, -1.1), f, wK)
    glass_rail(lv, 'x', 19.56, (2.3, 5.0), f, wK)
    glass_rail(lv, 'z', -2.16, (17, 19.6), f, wK)
    glass_rail(lv, 'z', 4.96, (17, 19.6), f, wK)
    # lookout +3 m on the bright side
    m = 3.0
    slab(lv, (-20, -15.6), (m - 0.4, m), (24.0, 40.0), wK, W, name='K.lookout', map=True)
    stairs(lv, 'z', 1, 18.0, (-20, -17.8), wK, 0.0, 20, rise=0.15, tread=0.30, mats='ConcreteLight', base=0.0, soffit=0.28)
    glass_rail(lv, 'z', -15.64, (24.0, 40.0), m, wK)
    glass_rail(lv, 'x', 39.96, (-20, -15.6), m, wK)
    glass_rail(lv, 'x', 24.04, (-17.8, -15.6), m, wK)
    # dark side: hanging mass and a niche with a short flight
    slab(lv, (6.6, 12), (4.4, 16), (25.0, 43), wK, 'ConcretePanel', map=False)
    recess(lv, 'x+', 12, dict(z=(27.0, 32.6), y=(0, 3.6), w=(23, 37)), 3.4, C)
    recess(lv, 'y+', 3.6, dict(x=(14.6, 15.2), z=(27.2, 32.4), w=(23, 37)), 0.4, 'ConcreteLight', 'LightWarmSoft')
    stairs(lv, 'x', 1, 12.6, (27.0, 32.6), (23, 37), 0.0, 4, rise=0.15, tread=0.36, mats='ConcreteLight', base=0.0, landing=2.0)
    # light above the pedestal and a tall slot behind the lookout
    skylight(lv, (-5.0, 2.4), (35.8, 42.6), (24.5, 35.5), 16, 5.0, 'LightDay', 'ConcreteLight')
    window(lv, 'x-', -20, dict(z=(27.4, 28.8), y=(m, 15.0), w=(22, 38)), 1.4, 'LightDay', 'ConcreteLight')
    floor_cove(lv, 'z-', 17, (-19.6, -2.6), wK, light='LightLine')
    floor_cove(lv, 'x+', 12, (33.0, 42.6), wK, light='LightLineWarm')
    # spheres: mirror and ceramic
    lv.sphere((-11.2, 2.2, 26.6, 30.0), 2.2, 'Chrome')
    lv.sphere((5.2, 1.15, 37.6, 28.4), 1.15, 'CeramicWhite')
    lv.checkpoint((0.6, 0, 26.6, 30.0), r=2.2)
    lv.sound('vent_loop', (0, 15, 38, 30), 40, .6)
    lv.hint('object')
    key_station(lv, 'A', (-2.0, 1.5, 39.3, 30.0), (-2.0, 1.5, 43.48, 30.0), KEYS['A'], 'G.A', floor=0.0, wallmat='MetalDark')
    lv.light((-2.0, 9.0, 37.6, 30.0), [1.0, .96, .9], 620, 12.0, dir=(0, -1, .22, 0), inner=14, outer=30, rank=3)

    # ------------------------------------------------------------------ KG gate, G: 8 x 10 x 5, exit
    lv.edge('K', 'G', 'goal', 0)
    q = passage(lv, (4.6, 0, 43.0, 30.0), (4.6, 0, 51.4, 30.0), arch(1.25, 1.7, 1.25, 16), 1.6, P, ext=(0.9, 0.9), name='KG.core')
    slab_gate(lv, 'G.A', 'K', 'G', q, 1.6, 2.0, 1.25, 2.95, 1.6)
    lv.group('G', 'goal', (0, 0, 60, 30), 'goal', 0)
    lv.free(box((-1.4, 6.8), (0, 5), (50.8, 61.0), (26, 34)), P, 'G.room')
    top_cove(lv, 'x-', -1.4, (50.8, 61.0), (26, 34), 5.0, h=0.7, depth=0.6, light='LightDay')
    lv.sphere((-0.1, 0.8, 58.6, 30.0), 0.8, 'Chrome')
    lv.group('X', 'exit', (0, 0, 62, 30), 'goal', 0)
    exit_passage(lv, (4.4, 0, 60.4, 30.0), EZ, 5.6, group='X', mats=P, a=0.9, h=2.7)
    lv.link('G', 'X')

    lv.view('entry', (0, 0, -5.0, 0), 0, 8)
    lv.view('arches', (0, f, 6.2, 0.4), 0, 0, turns=[('fn', 90)])
    lv.view('sphere', (3.6, f, 9.4, 29), -148, 0)
    lv.view('reveal', (0.6, f, 18.2, 30), 8, -6)
    lv.view('pedestal', (-5.4, 0, 33.6, 30), 30, 0)
    lv.view('lookout', (-18.0, m, 38.0, 30), 108, -6)
    lv.view('chrome', (-5.4, 0, 21.4, 30), -52, 2)
    lv.view('dark', (-8.6, 0, 40.4, 30), 112, 4)
    lv.view('socket', (-2.0, 0, 36.0, 30), 0, -2)
    lv.view('goal', (5.4, 0, 51.6, 30), -18, 2)
    lv.go((0, 0, -0.4, 0), (0, f, 6.2, 0), (0, f, 6.2, 21.6), (0.6, f, 7.4, 30), (0.6, f, 18.6, 30), (0.6, 0, 26.4, 30), (-2.0, 0, 34.6, 30), (-2.0, 0, 37.2, 30))
    lv.act('key', 'A', (0, 3, 90))
    lv.act('basis')
    lv.go((-2.0, 0, 35.8, 30), (2.6, 0, 36.0, 30), (3.2, 0, 40.4, 30), (4.6, 0, 42.2, 30), (4.6, 0, 51.6, 30), (4.4, 0, 59.6, 30))
    lv.act('exit')
    return lv
