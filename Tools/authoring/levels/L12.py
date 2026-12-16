"""L12 Hyperspace - no floor.  Cell about 30 m.  All four coordinates are equal, the basis is a full SO(4) rotation.
Stairs and doors of six gravities, a lattice whose cells stretch with every turn, and the section of a hypercube around the last key."""
from kit2 import *
from spec import *


def lines(lv, x, y, z, w, pick, light='LightLine', t=0.07, d=0.22):
    """Luminous edges of a room: pick is a list of (wall, along-axis kept thin, value)."""
    R4 = dict(x=x, y=y, z=z, w=w)
    for (wall, thin, side, inset) in pick:
        ax = wall[0]
        plane = R4[ax][0] if wall[1] == '-' else R4[ax][1]
        r = {}
        for k in 'xyzw':
            if k == ax:
                continue
            lo, hi = R4[k]
            if k == thin:
                r[k] = (lo + inset, lo + inset + t) if side == '-' else (hi - inset - t, hi - inset)
            else:
                r[k] = (lo + 0.4, hi - 0.4)
        recess(lv, wall, plane, r, d, 'WhiteMatte', light)


def build():
    lv = Level('L12', 'Hyperspace', 30, free4=True)
    lv.abilities = ['walk', 'yaw', 'move_n', 'move_u', 'rotate_fn', 'rotate_rn', 'rotate_un', 'rotate_ru', 'pitch_basis', 'object', 'object_YW']
    lv.mood('shaft', key=.20, fogColor=[.11, .115, .12], fogDensity=.0035, bloom=.95)
    lv.mood('white', key=.25, fogColor=[.27, .28, .285], fogDensity=.0024, bloom=.9)
    lv.mood('deep', key=.16, fogColor=[.10, .112, .122], fogDensity=.0030)
    lv.mood('last', key=.24, fogColor=[.33, .34, .345], fogDensity=.0030, bloom=1.0)
    M = {'*': 'WhiteMatte', 'wall': 'WhiteMatte', 'floor': 'WhiteMatte', 'ceil': 'WhiteMatte'}
    G = {'*': 'ConcreteLight', 'wall': 'ConcreteLight', 'floor': 'ConcreteLight', 'ceil': 'ConcreteLight'}
    K = {'*': 'ConcretePanel', 'wall': 'ConcretePanel', 'floor': 'ConcretePanel', 'ceil': 'ConcretePanel'}
    DK = {'*': 'ConcreteDark', 'wall': 'ConcreteDark', 'floor': 'ConcreteDark', 'ceil': 'ConcreteDark', 'vault': 'ConcreteDark'}
    LT = {'*': 'WhiteMatte', 'wall': 'WhiteMatte', 'floor': 'WhiteMatte', 'ceil': 'WhiteMatte', 'vault': 'WhiteMatte'}
    h = 1.4
    tube = rect(-h, h, -h, h)

    def way(P, Q, r, mats, name, rings=(), light='LightLine', u=EY, s=EX, ht=h):
        p = Passage4(P, Q, u, s)
        lv.free(p.cell(tube, r, ht), mats, name)
        for a in rings:         # square ring of light around the passage
            lv.free(p.cell(rect(-h - 0.12, h + 0.12, -h - 0.12, h + 0.12), (a, a + 0.09), ht), {**M, 'wall': light, 'floor': light, 'ceil': light, 'left': light, 'right': light}, None, map=False)
        return p

    # ------------------------------------------------------------------ A: shaft 5 x 12 x 7
    lv.group('A', 'start', (0, 0, 0, 0), 'shaft', 0, landmark=True)
    lv.start = V(0, -2.4, -1.2, 0)
    A = ((-2.5, 2.5), (-4, 8), (-3.5, 3.5), (-2.6, 2.6))
    lv.free(box(*A), M, 'A.shaft')
    lines(lv, *A, [('x-', 'z', '-', 0.0), ('z+', 'x', '+', 0.0)])
    slab(lv, (-2.5, -0.6), (1.6, 2.1), (-3.5, 3.5), A[3], 'ConcreteLight')
    slab(lv, (0.4, 2.5), (4.6, 5.1), (-3.5, 1.0), A[3], 'ConcreteLight')
    steps4(lv, (-2.5, -3.9, 2.4, 0), EY, EX, EZ, 18, 0.5, 0.07, 0.7, 2.6, 'ConcreteLight', base=True, name='A.wall')
    door4(lv, (2.5, 3.0, 2.3, 0), EY, EX, EZ, 0.8, 1.2, 1.3, 2.4, DK, 'ConcreteDark')
    lv.checkpoint((0, -2.4, -1.2, 0))
    lv.landmark('A', (0, 0, 0, 0), 2)
    for c in (-0.14, 0.14):
        slab(lv, (c - 0.045, c + 0.045), (-0.3, 0.3), (3.44, 3.50), A[3], 'LightMark', collide=False)
    lv.hint('move_u')

    # ------------------------------------------------------------------ AB: +Y
    lv.edge('A', 'B', 'shaft', 0)
    way((0, 7.0, 0, 0), (0, 21.0, 0, 0), (0, 14.0), M, 'AB.core', rings=(2.4, 5.4, 8.4, 11.4), u=EZ)

    # ------------------------------------------------------------------ B: 12 x 20 x 16, frame F12A
    lv.group('B', 'room', (0, 30, 0, 0), 'white', 2)
    B = ((-6, 6), (20, 40), (-8, 8), (-5.4, 5.4))
    lv.free(box(*B), M, 'B.hall', texel=0.7)
    lines(lv, *B, [('x-', 'y', '+', 1.2), ('z+', 'x', '-', 0.0), ('y-', 'z', '-', 0.0)])
    window(lv, 'x+', 6, dict(z=(-6.6, -4.6), y=(22.0, 38.0), w=(-4.8, 4.8)), 1.2, 'LightDay', 'WhiteMatte')
    slab(lv, (-6, -2.6), (33.4, 40), (-8, 2.0), B[3], 'ConcreteLight', map=True)
    slab(lv, (1.6, 6), (20, 24.2), (2.4, 8), B[3], 'ConcreteLight', map=True)
    # three gravities share the room
    steps4(lv, (4.6, 24.2, 7.7, 0), -EZ, EY, EX, 18, 0.5, 0.36, 0.9, 5.4, 'ConcreteLight', landing=6.8, name='B.up')
    door4(lv, (4.6, 30.68, -8.0, 0), EY, -EZ, EX, 0.85, 1.5, 1.6, 5.0, DK, 'ConcreteDark')
    steps4(lv, (-4.3, 33.4, -7.7, 0), EZ, -EY, EX, 15, 0.5, 0.3, 0.9, 5.4, 'ConcreteLight', name='B.down')
    steps4(lv, (-0.9, 20.3, -8.0, 0), EY, EZ, EX, 15, 0.5, 0.2, 0.9, 5.4, 'ConcretePanel', base=True, name='B.wall')
    door4(lv, (-6.0, 22.4, -3.0, 0), EY, -EX, EZ, 1.0, 1.7, 1.4, 5.0, LT, 'LightWarmSoft')
    door4(lv, (2.4, 40.0, 8.0, 0), -EY, EZ, EX, 1.0, 1.7, 1.4, 5.0, DK, 'ConcreteDark')
    lv.checkpoint((0, 23.0, 0, 0), r=2.2)
    frame_station4(lv, 'F12A', (1.2, 30.4, 1.6, -1.6), EZ, FRAMES['F12A'], 'G.F12A')
    lv.hint('rotate_un')

    # ------------------------------------------------------------------ BH, H
    lv.edge('B', 'H', 'deep', 0)
    way((-5.2, 29.0, 4.4, 0), (-13.0, 29.0, 4.4, 0), (0, 7.8), K, 'BH.core', rings=(3.0,), light='LightLineCold')
    lv.group('H', 'room', (-16, 29, 4, 0), 'deep', 0)
    H = ((-19.0, -12.0), (25.6, 32.4), (1.0, 7.8), (-3.2, 3.2))
    lv.free(box(*H), K, 'H.pocket')
    lines(lv, *H, [('x-', 'y', '-', 0.6)], light='LightLineCold')

    # ------------------------------------------------------------------ BC: +W with the first gate
    lv.edge('B', 'C', 'shaft', 0)
    pbc = way((0, 29.6, -3.2, 4.6), (0, 29.6, -3.2, 23.0), (0, 18.4), M, 'BC.core', rings=(5.0, 9.0, 13.0))
    gate4(lv, 'G.F12A', 'B', 'C', pbc, 2.2, 2.6, h)

    # ------------------------------------------------------------------ C: 8 x 12 x 10
    lv.group('C', 'room', (0, 30, 0, 28), 'deep', 0)
    C = ((-4, 4), (24, 36), (-6, 4), (22.0, 34.0))
    lv.free(box(*C), G, 'C.room')
    lines(lv, *C, [('y+', 'x', '+', 0.0), ('z-', 'y', '-', 0.0)], light='LightLineCold')
    lattice(lv, (-3.2, -0.8, 1.6), (25.6, 28.6, 31.6, 34.6), (-4.4, -1.4, 1.6), C[0], C[1], C[2], C[3], 0.1, 'BlackMatte', 'C.lattice')
    window(lv, 'z+', 4, dict(x=(-3.0, 3.0), y=(26.6, 33.6), w=(22.8, 33.2)), 1.0, 'LightWhiteSoft', 'WhiteMatte')
    recess(lv, 'y-', 24, dict(x=(-3.6, 3.6), z=(-5.6, -5.2), w=(22.4, 33.6)), 0.3, 'WhiteMatte', 'LightLine')
    lv.checkpoint((0, 30, -1.0, 27.0), r=2.2)

    # ------------------------------------------------------------------ CD: +X
    lv.edge('C', 'D', 'shaft', 0)
    way((3.2, 30.6, 0, 28.6), (18.8, 30.6, 0, 28.6), (0, 15.6), M, 'CD.core', rings=(3.4, 7.4, 11.4))

    # ------------------------------------------------------------------ D: 18 x 22 x 16
    lv.group('D', 'room', (27, 30, 0, 29), 'white', 4)
    D = ((18, 36), (19, 41), (-8, 8), (21.6, 36.4))
    lv.free(box(*D), M, 'D.hall', texel=0.8)
    lines(lv, *D, [('z-', 'y', '+', 2.0), ('x+', 'z', '+', 0.0), ('y-', 'x', '-', 1.0)])
    slab(lv, (29.0, 36), (19, 26.4), (-8, 0.5), D[3], 'ConcreteLight', map=True)
    cw, hw = 29.0, 7.4
    steps4(lv, (33.4, 26.4, -1.6, cw), EZ, EY, EX, 17, 0.5, 0.34, 1.1, hw, 'ConcreteLight', landing=1.2, name='D.up')
    door4(lv, (33.4, 32.18, 8.0, cw), EY, EZ, EX, 0.95, 1.7, 1.6, 6.8, DK, 'ConcreteDark')
    steps4(lv, (19.0, 41.0, -6.6, cw), EX, -EY, EZ, 16, 0.5, 0.3, 1.1, hw, 'ConcreteLight', name='D.down')
    door4(lv, (29.4, 36.2, -8.0, cw), -EY, -EZ, EX, 0.95, 1.7, 1.6, 6.8, LT, 'LightWarmSoft')
    steps4(lv, (18.0, 19.6, 5.4, cw), EY, EX, EZ, 16, 0.5, 0.26, 1.1, hw, 'ConcretePanel', landing=1.6, name='D.left')
    door4(lv, (22.16, 29.6, 8.0, cw), EX, EZ, EY, 0.95, 1.4, 1.6, 6.8, DK, 'ConcreteDark')
    steps4(lv, (36.0, 40.6, -5.4, cw), -EY, -EX, EZ, 17, 0.5, 0.24, 1.1, hw, 'ConcretePanel', name='D.right')
    door4(lv, (36.0, 41.0, -5.4, cw), -EX, EY, EZ, 0.95, 1.7, 1.6, 6.8, DK, 'ConcreteDark')
    lv.sphere((25.4, 24.2, -3.6, 29.4), 1.7, 'Chrome')
    window(lv, 'y+', 41, dict(x=(24.0, 33.0), z=(2.0, 5.4), w=(22.4, 35.6)), 1.6, 'LightDay', 'WhiteMatte')
    lv.checkpoint((22.0, 30.4, 0.4, 28.6), r=2.4)

    # ------------------------------------------------------------------ DI: -Y, I
    lv.edge('D', 'I', 'deep', 0)
    way((25.2, 19.8, 3.0, 29.0), (25.2, 11.0, 3.0, 29.0), (0, 8.8), K, 'DI.core', rings=(3.6,), light='LightLineCold', u=EZ)
    lv.group('I', 'room', (25, 8, 3, 29), 'deep', 0)
    I = ((21.6, 28.8), (4.4, 11.6), (-0.4, 6.4), (25.8, 32.2))
    lv.free(box(*I), K, 'I.pocket')
    lines(lv, *I, [('y-', 'x', '-', 0.5)], light='LightLineCold')

    # ------------------------------------------------------------------ DE: +Z
    lv.edge('D', 'E', 'shaft', 0)
    way((27.0, 30.0, 7.2, 29.4), (27.0, 30.0, 22.4, 29.4), (0, 15.2), M, 'DE.core', rings=(3.4, 7.2, 11.0))

    # ------------------------------------------------------------------ E: 20 x 26 x 20, key D
    lv.group('E', 'room', (27, 30, 31, 29), 'white', 4)
    E = ((17, 37), (17, 43), (21.4, 41.4), (20.0, 38.4))
    lv.free(box(*E), M, 'E.hall', texel=0.95)
    lines(lv, *E, [('x-', 'z', '-', 0.0), ('y-', 'z', '+', 0.0), ('z+', 'y', '+', 3.0), ('y+', 'x', '-', 2.4)])
    slab(lv, (17, 24.0), (17, 25.0), (33.0, 41.4), E[3], 'ConcreteLight', map=True)
    slab(lv, (31.6, 37), (35.6, 43), (21.4, 30.0), E[3], 'ConcreteLight', map=True)
    tesseract(lv, (27.0, 30.0, 31.4, 29.2), 5.2, 0.26, 'BlackMatte', 'E.tesseract')
    steps4(lv, (18.7, 25.0, 40.9, 29.2), -EZ, EY, EX, 22, 0.5, 0.36, 1.1, 9.2, 'ConcreteLight', name='E.up')
    steps4(lv, (34.8, 35.6, 22.0, 29.2), EZ, -EY, EX, 16, 0.5, 0.28, 1.1, 9.2, 'ConcreteLight', name='E.down')
    steps4(lv, (34.2, 17.0, 41.4, 29.2), EY, -EZ, EX, 20, 0.5, 0.2, 1.1, 9.2, 'ConcretePanel', base=True, name='E.wall')
    door4(lv, (18.7, 32.92, 21.4, 29.2), EY, -EZ, EX, 0.95, 1.7, 1.6, 8.6, DK, 'ConcreteDark')
    door4(lv, (30.0, 43.0, 41.4, 29.2), -EY, EZ, EX, 1.0, 1.7, 1.6, 8.6, LT, 'LightWarmSoft')
    window(lv, 'x-', 17, dict(y=(27.0, 41.0), z=(30.2, 32.4), w=(21.0, 37.4)), 1.8, 'LightDay', 'WhiteMatte')
    lv.checkpoint((26.4, 30.2, 24.0, 29.4), r=2.4)
    home = V(31.0, 30.2, 33.4, 29.2)
    key_station(lv, 'D', home, (37.48, 30.2, 33.4, 29.2), KEYS['D'], 'G.D', wallmat='MetalDark', rim='LightLineCold')
    lv.sphere(home, 1.25, 'GlassVeil', id='veil')
    lv.hint('object')

    # ------------------------------------------------------------------ EJ, J
    lv.edge('E', 'J', 'deep', 0)
    way((25.6, 31.0, 40.6, 30.0), (25.6, 31.0, 49.0, 30.0), (0, 8.4), G, 'EJ.core', rings=(3.4,), light='LightLineCold')
    lv.group('J', 'room', (26, 31, 53, 30), 'deep', 0)
    J = ((22.4, 29.2), (27.6, 34.4), (48.4, 56.0), (26.8, 33.2))
    lv.free(box(*J), G, 'J.pocket')
    lines(lv, *J, [('z+', 'x', '+', 0.5)], light='LightLineCold')

    # ------------------------------------------------------------------ EF: +Y +W with the gate of the key
    lv.edge('E', 'F', 'shaft', 0)
    pef = way((22.6, 41.2, 26.6, 36.6), (22.6, 54.2, 26.6, 49.6), (-1.2, 19.6), M, 'EF.core', rings=(6.4, 10.0, 13.6), u=EZ)
    gate4(lv, 'G.D', 'E', 'F', pef, 3.8, 4.2, h)

    # ------------------------------------------------------------------ F: 10 x 15 x 12, frame F12B
    lv.group('F', 'room', (24, 60, 28, 54), 'deep', 1)
    F = ((18.4, 29.0), (52.4, 67.4), (21.6, 33.6), (47.6, 59.6))
    lv.free(box(*F), G, 'F.room', texel=0.6)
    lines(lv, *F, [('x-', 'y', '+', 1.4), ('z-', 'x', '+', 0.0), ('y+', 'z', '+', 0.0)])
    slab(lv, (18.4, 22.0), (62.6, 67.4), (21.6, 33.6), F[3], 'ConcretePanel', map=True)
    window(lv, 'z-', 21.6, dict(x=(23.6, 25.4), y=(54.0, 66.0), w=(48.2, 59.0)), 1.2, 'LightDaySoft', 'WhiteMatte')
    lv.checkpoint((23.4, 57.0, 27.0, 51.6), r=2.2)
    frame_station4(lv, 'F12B', (24.2, 59.2, 27.6, 53.2), EZ, FRAMES['F12B'], 'G.F12B')

    # ------------------------------------------------------------------ FG: +X +Z +W, gate, the last tight passage
    lv.edge('F', 'G', 'shaft', 0)
    pfg = way((27.8, 58.8, 32.4, 58.4), (39.0, 58.8, 43.6, 69.6), (-1.4, 21.4), M, 'FG.core', rings=(7.0, 10.6, 14.2))
    gate4(lv, 'G.F12B', 'F', 'G', pfg, 4.4, 4.8, h)

    # ------------------------------------------------------------------ G: 12 x 18 x 16, empty bright room, full compass, threshold
    lv.group('G', 'goal', (44, 60, 50, 74), 'last', 2)
    Gb = ((38.0, 50.0), (51.0, 69.0), (42.6, 58.6), (68.6, 80.6))
    lv.free(box(*Gb), M, 'G.hall', texel=0.8)
    skylight(lv, (39.0, 49.0), (44.0, 57.2), (69.4, 79.8), 69.0, 1.6, 'LightWhiteSoft', 'WhiteMatte')
    lines(lv, *Gb, [('x-', 'y', '-', 0.0), ('x+', 'z', '+', 0.0)])
    lv.checkpoint((43.0, 59.0, 47.4, 73.0), r=2.2)
    compass_station4(lv, 'C12', (44.2, 59.4, 49.6, 74.2), EZ, [('A', (0, 0, 0, 0), 2)], 15, 'G.C12')
    lv.edge('G', 'X', 'last', 0)
    lv.group('X', 'exit', (41, 59, 66, 74), 'last', 0)
    px = Passage4((40.8, 59.2, 57.8, 74.2), (40.8, 59.2, 69.0, 74.2))
    lv.free(px.cell(tube, (0, 11.2), h), M, 'GX.core', group='GX')
    sh = px.cell(tube, (11.18, 11.6), h)
    for q in sh.pl:
        if q['tag'] == 'end+':
            q['tag'] = 'lum'
    lv.free(sh, {**M, 'lum': 'LightThreshold'}, map=False)
    for a in (5.0, 7.0, 9.0, 10.4):
        lv.free(px.cell(rect(-h - 0.12, h + 0.12, -h - 0.12, h + 0.12), (a, a + 0.09), h), {**M, 'wall': 'LightLine', 'floor': 'LightLine', 'ceil': 'LightLine', 'left': 'LightLine', 'right': 'LightLine'}, None, map=False)
    gate4(lv, 'G.C12', 'G', 'X', px, 2.0, 2.4, h)
    lv.set_exit(EZ, (40.8, 59.2, 68.0, 74.2), 'X', center=V(40.8, 59.2, 68.0, 74.2), light=True)

    lv.view('entry', (0, -2.4, -2.0, 0), 0, 20, eye=True)
    lv.view('up', (0.6, 0.4, 0.4, 0), 0, 78, eye=True)
    lv.view('hall', (-3.4, 24.2, -6.4, 0), 30, 12, eye=True)
    lv.view('hall_un', (-1.0, 28.0, -6.4, 0), 14, 4, eye=True, turns=[('un', 55)])
    lv.view('station', (1.2, 30.4, -0.4, -1.6), 0, 0, eye=True)
    lv.view('big', (19.2, 22.0, -7.0, 28.6), 48, 16, eye=True)
    lv.view('big_tilt', (24.0, 30.0, -6.0, 28.6), 20, 0, eye=True, turns=[('ru', 35), ('fn', 30)])
    lv.view('lattice', (-3.4, 26.6, -5.4, 28.0), 34, 14, eye=True)
    lv.view('lattice2', (-2.0, 30.0, -5.2, 28.0), 10, 4, eye=True, turns=[('rn', 50), ('un', 20)])
    lv.view('object', (20.2, 25.0, 22.6, 29.2), 40, 20, eye=True)
    lv.view('object2', (24.6, 27.0, 23.0, 29.2), 14, 12, eye=True, turns=[('rn', 45), ('un', 35)])
    lv.view('key', (24.6, 29.0, 26.4, 29.2), 40, 4, eye=True)
    lv.view('diag', (22.6, 43.2, 26.6, 38.6), 0, 0, eye=True, turns=[('uf', 90), ('fn', -45)])
    lv.view('goal', (46.6, 56.0, 44.2, 74.2), -18, 6, eye=True)
    lv.go((0, 2.0, -1.4, 0), (1.2, 3.4, 2.0, 0), (0.0, 6.2, 2.0, 0), (0, 8.2, 0, 0), (0, 22.0, 0, 0), (1.2, 30.4, 0.2, -1.6))
    lv.go((1.2, 30.4, 1.9, -1.6), tol=0.34)
    lv.act('frame', 'F12A')
    lv.act('basis')
    lv.go((1.2, 30.4, -0.2, -1.6), (0, 29.6, -3.2, 2.0), (0, 29.6, -3.2, 23.6), (0.4, 30.6, 0, 28.6), (19.6, 30.6, 0, 28.6), (27.0, 30.0, 2.4, 29.4), (27.0, 30.0, 23.4, 29.4), (29.0, 30.2, 30.2, 29.2))
    lv.go((31.0, 30.2, 31.3, 29.2), tol=0.25)
    lv.act('key', 'D', (1, 3, 90))
    lv.act('basis')
    lv.go((27.0, 32.0, 29.0, 31.0), (22.6, 40.4, 26.6, 35.8), (22.6, 55.6, 26.6, 51.0), (24.2, 59.2, 26.2, 53.2))
    lv.go((24.2, 59.2, 27.9, 53.2), tol=0.34)
    lv.act('frame', 'F12B')
    lv.act('basis')
    lv.go((24.2, 59.2, 25.8, 53.2), (26.8, 57.6, 29.6, 56.0), (27.2, 58.8, 31.8, 57.8), (41.0, 58.8, 45.6, 71.6), (44.2, 59.4, 48.0, 74.2))
    lv.go((44.2, 59.4, 49.9, 74.2), tol=0.34)
    lv.act('compass', 'C12')
    lv.act('basis')
    lv.go((44.2, 59.4, 47.8, 74.2), (40.8, 59.2, 52.0, 74.2))
    lv.act('exit')
    return lv
