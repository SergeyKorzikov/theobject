"""Builds the place in Blender, bakes the light of the evening sky into the vertices, writes the meshes and the placement for the engine, makes pictures.
usage: python bake.py PH_DIR TREES_DIR [--spp 64] [--pictures DIR] [--reuse]"""
import json
import math
import os
import struct
import sys
import time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import bpy
import cv2
import numpy as np

import dusk
import exterior
from matter import GRASS, GROUND2, LEAVES, LIGHT_MAX, MATTER, TREE_GAIN

PH, TREES = sys.argv[1], sys.argv[2]
ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
TEX = os.path.join(ROOT, 'SourceAssets', 'Textures')


def opt(n, d):
    return sys.argv[sys.argv.index(n) + 1] if n in sys.argv else d


SPP, PICS = int(opt('--spp', '48')), opt('--pictures', '')
BAKED = '/tmp/epilogue_light.npz' if not PICS else os.path.join(PICS, 'light.npz')


# ------------------------------------------------------------------------------------------------ meshes
def rocks():
    """Three boulders of one photo scanned stone, reduced to a few hundred triangles."""
    s = dusk.scene()
    bpy.ops.import_scene.gltf(filepath=os.path.join(PH, 'boulder_01/boulder_01_1k.gltf'))
    o = [q for q in bpy.context.scene.objects if q.type == 'MESH'][0]
    out = []
    for k, (n, rot, sc) in enumerate(((620, (0, 0, 0), (1, 1, 1)), (420, (1.9, 0.4, 0.2), (0.8, 1.1, 0.75)), (340, (0.6, 2.4, 1.0), (1.15, 0.7, 0.8)))):
        c = bpy.data.objects.new('stone%d' % k, o.data.copy())
        bpy.context.scene.collection.objects.link(c)
        m = c.modifiers.new('weld', 'WELD')
        m.merge_threshold = 1e-4
        m = c.modifiers.new('d', 'DECIMATE')
        m.ratio = n / max(1, sum(len(p.vertices) - 2 for p in c.data.polygons))
        dg = bpy.context.evaluated_depsgraph_get()
        dg.update()
        e = c.evaluated_get(dg).to_mesh()
        print('stone from', len(c.data.polygons), 'ratio %.4f' % m.ratio)
        e.calc_loop_triangles()
        V = np.array([v.co for v in e.vertices]) * np.array(sc)
        M = np.array(__import__('mathutils').Euler(rot).to_matrix())
        V = V @ M.T
        # the stone lies on its broad side
        V = V - V.mean(0)
        w, R = np.linalg.eigh(np.cov(V.T))
        R = R[:, ::-1]
        if np.linalg.det(R) < 0:
            R[:, 2] = -R[:, 2]
        V = V @ R
        V = (V - (V.max(0) + V.min(0)) / 2)
        V = V / np.abs(V).max() * 1.0
        V[:, 2] -= V[:, 2].min() + 0.18
        uvl = e.uv_layers.active.data
        P, N, U, F = [], [], [], []
        nrm = np.zeros_like(V)
        for t in e.loop_triangles:
            a, b, c3 = (V[i] for i in t.vertices)
            fn = np.cross(b - a, c3 - a)
            for i in t.vertices:
                nrm[i] += fn
        nrm /= np.maximum(np.linalg.norm(nrm, axis=1, keepdims=True), 1e-9)
        index = {}
        for t in e.loop_triangles:
            f = []
            for i, l in zip(t.vertices, t.loops):
                u = tuple(np.round(uvl[l].uv, 5))
                key = (i, u)
                if key not in index:
                    index[key] = len(P)
                    P.append(V[i]); N.append(nrm[i]); U.append((u[0], 1 - u[1]))
                f.append(index[key])
            F.append(f)
        sw = [0, 2, 1]
        out.append(('Rock%d' % k, [('Rock', np.array(P)[:, sw], np.array(N)[:, sw], np.array(U), np.zeros((len(P), 1)), np.array(F))]))
        print('rock', k, len(F), 'triangles')
    return out


def collect():
    uniq, info = exterior.unique()
    L = [(m.name, m.arrays()) for m in uniq] + [(m.name, m.arrays()) for m in exterior.modules()] + rocks()
    return dict(L)


# ------------------------------------------------------------------------------------------------ blender side
AVG = dict(Bark=.11, BarkBirch=.50, TowerConcrete=.36, TowerSteel=.42, SiteGravel=.24, Asphalt=.12, SiteGround=.08, GateConcrete=.33, BarnWall=.36, BarnRoof=.3, Rock=.2)


def diffuse(name, color):
    m = bpy.data.materials.new(name)
    m.use_nodes = True
    nt = m.node_tree
    nt.nodes.clear()
    d, o = nt.nodes.new('ShaderNodeBsdfDiffuse'), nt.nodes.new('ShaderNodeOutputMaterial')
    d.inputs['Color'].default_value = (*color, 1)
    nt.links.new(d.outputs[0], o.inputs['Surface'])
    return m


def leaf_material(name, emissive):
    """Sprays of leaves: cut out by the alpha of the sheet; two tints are mixed by the spray and by the tree."""
    m = bpy.data.materials.new(('E' if emissive else 'L') + name)
    m.use_nodes = True
    nt = m.node_tree
    nt.nodes.clear()
    L, new = nt.links.new, nt.nodes.new
    uv, mp, t = new('ShaderNodeUVMap'), new('ShaderNodeMapping'), new('ShaderNodeTexImage')
    uv.uv_map = 'UVMap'
    mp.inputs['Location'].default_value, mp.inputs['Scale'].default_value = (0, 1, 0), (1, -1, 1)
    t.image = image(os.path.join(TEX, 'T_SiteLeaves_BCA.png'))
    L(uv.outputs[0], mp.inputs[0])
    L(mp.outputs[0], t.inputs[0])
    o, tr, mx = new('ShaderNodeOutputMaterial'), new('ShaderNodeBsdfTransparent'), new('ShaderNodeMixShader')
    a, b = MATTER[name][2], LEAVES[name]
    if emissive:
        at, oi, ad, tn, m1, m2, lg, s = (new('ShaderNode' + k) for k in ('Attribute', 'ObjectInfo', 'Math', 'Mix', 'Mix', 'Mix', 'VertexColor', 'Emission'))
        at.attribute_name, lg.layer_name = 'mix', 'Light'
        ad.operation = 'MULTIPLY_ADD'
        ad.inputs[1].default_value, ad.use_clamp = .6, True
        L(oi.outputs['Random'], ad.inputs[0])
        sb = new('ShaderNodeMath')
        sb.operation = 'ADD'
        sb.inputs[1].default_value = -.3
        L(at.outputs['Fac'], sb.inputs[0])
        L(sb.outputs[0], ad.inputs[2])
        for q in (tn, m1, m2):
            q.data_type = 'RGBA'
        m1.blend_type = m2.blend_type = 'MULTIPLY'
        m1.inputs[0].default_value = m2.inputs[0].default_value = 1
        tn.inputs[6].default_value, tn.inputs[7].default_value = (*a, 1), (*b, 1)
        L(ad.outputs[0], tn.inputs[0])
        L(tn.outputs[2], m1.inputs[6])
        L(t.outputs['Color'], m1.inputs[7])
        L(m1.outputs[2], m2.inputs[6])
        L(lg.outputs[0], m2.inputs[7])
        L(m2.outputs[2], s.inputs[0])
    else:
        s = new('ShaderNodeBsdfDiffuse')
        s.inputs['Color'].default_value = (*(.30 * (p + q) / 2 for p, q in zip(a, b)), 1)
    L(t.outputs['Alpha'], mx.inputs['Fac'])
    L(tr.outputs[0], mx.inputs[1])
    L(s.outputs[0], mx.inputs[2])
    L(mx.outputs[0], o.inputs['Surface'])
    return m


def blender_mesh(name, parts, mats):
    me = bpy.data.meshes.new(name)
    V = np.concatenate([p[1] for p in parts])[:, [0, 2, 1]]
    F, mi, k = [], [], 0
    for i, p in enumerate(parts):
        F.append(p[5] + k)
        mi += [i] * len(p[5])
        k += len(p[1])
    F = np.concatenate(F)
    me.from_pydata(V.tolist(), [], F.tolist())
    for p in parts:
        me.materials.append(mats[p[0]])
    me.polygons.foreach_set('material_index', np.array(mi, np.int32))
    me.polygons.foreach_set('use_smooth', np.ones(len(F), bool))
    me.update()
    N = np.concatenate([p[2] for p in parts])[:, [0, 2, 1]]
    me.normals_split_custom_set_from_vertices(N.tolist())
    uv = me.uv_layers.new(name='UVMap')
    li = np.zeros(len(me.loops), np.int32)
    me.loops.foreach_get('vertex_index', li)
    uv.data.foreach_set('uv', np.concatenate([p[3] for p in parts])[li].astype(np.float32).ravel())
    return me


def put(coll, me, it, name):
    o = bpy.data.objects.new(name, me)
    x, y, z, yaw, s = it
    o.location = (x, z, y)
    o.rotation_euler = (0, 0, math.radians(yaw))
    o.scale = (s, s, s)
    coll.objects.link(o)
    return o


def tree_quads(I):
    """One quad per tree, turned to the place of the observer, near ones first."""
    fill = json.load(open(os.path.join(TREES, 'trees.json')))
    V, F, U, S = [], [], [], []
    for x, y, z, h, k, foot, top in sorted(I['Trees'], key=lambda t: math.hypot(t[0] - exterior.SPAWN[0], t[2] - exterior.SPAWN[1])):
        d = np.array([x - exterior.SPAWN[0], z - exterior.SPAWN[1]])
        d /= np.linalg.norm(d)
        r = np.array([d[1], -d[0]])
        H = h / fill[k]
        w = H / 4
        b = len(V)
        for (sx, sy) in ((-1, 0), (1, 0), (1, 1), (-1, 1)):
            V.append((x + r[0] * w * sx, z + r[1] * w * sx, y + H * sy - 0.15))
            U.append(((k % 4 + (sx + 1) / 2) / 4, 1 - (k // 4 + 1 - sy) / 2))
            S.append(top if sy else foot)
        F.append((b, b + 1, b + 2, b + 3))
    return V, F, U, S


def tree_cards(coll, I, mat_of):
    V, F, U, S = tree_quads(I)
    me = bpy.data.meshes.new('Trees')
    me.from_pydata(V, [], F)
    uv = me.uv_layers.new(name='UVMap')
    for p in me.polygons:
        for l, v in zip(p.loop_indices, p.vertices):
            uv.data[l].uv = U[v]
    me.materials.append(mat_of)
    ca = me.color_attributes.new('Light', 'FLOAT_COLOR', 'POINT')
    ca.data.foreach_set('color', np.repeat(np.array(S)[:, None], 4, 1).astype(np.float32).ravel())
    me.update()
    o = bpy.data.objects.new('Trees', me)
    coll.objects.link(o)
    return o


def image(path, linear=False):
    im = bpy.data.images.load(path, check_existing=True)
    if linear:
        im.colorspace_settings.name = 'Non-Color'
    return im


def tree_material(emissive):
    m = bpy.data.materials.new('Trees')
    m.use_nodes = True
    nt = m.node_tree
    nt.nodes.clear()
    L = nt.links.new
    t, tr, mx, o = nt.nodes.new('ShaderNodeTexImage'), nt.nodes.new('ShaderNodeBsdfTransparent'), nt.nodes.new('ShaderNodeMixShader'), nt.nodes.new('ShaderNodeOutputMaterial')
    t.image = image(os.path.join(TEX, 'T_SiteTrees_BCA.png'))
    s = nt.nodes.new('ShaderNodeEmission' if emissive else 'ShaderNodeBsdfDiffuse')
    if emissive:
        sh, ml = nt.nodes.new('ShaderNodeVertexColor'), nt.nodes.new('ShaderNodeMix')
        sh.layer_name, ml.data_type, ml.blend_type = 'Light', 'RGBA', 'MULTIPLY'
        ml.inputs[0].default_value = 1
        L(t.outputs['Color'], ml.inputs[6])
        L(sh.outputs[0], ml.inputs[7])
        L(ml.outputs[2], s.inputs['Color'])
        s.inputs['Strength'].default_value = TREE_GAIN
    else:
        s.inputs['Color'].default_value = (.04, .05, .025, 1)
    L(t.outputs['Alpha'], mx.inputs['Fac'])
    L(tr.outputs[0], mx.inputs[1])
    L(s.outputs[0], mx.inputs[2])
    L(mx.outputs[0], o.inputs['Surface'])
    return m


def bake_light(M, I):
    """Returns name -> (n, 3) radiance of a white surface at every vertex."""
    s = dusk.scene(SPP)
    dusk.sky(s, dusk.LIGHT, 1.1)
    s.render.bake.target = 'VERTEX_COLORS'
    s.render.bake.use_pass_direct = s.render.bake.use_pass_indirect = True
    s.render.bake.use_pass_color = False
    coll = s.collection
    mats = {}
    for k, (tex, per, tint) in MATTER.items():
        a = AVG.get(k)
        mats[k] = leaf_material(k, False) if k in LEAVES else diffuse(k, (a, a * .99, a * .95) if a else tuple(min(.8, c) for c in tint))
    base, objs = {}, {}
    for name, parts in M.items():
        if name.startswith('Grass'):
            continue
        base[name] = blender_mesh(name, parts, mats)
        for i, it in enumerate(I.get(name, [[0, 0, 0, 0, 1]] if name in ('Ground', 'Yard', 'Road') else [])):
            objs.setdefault(name, []).append(put(coll, base[name], it, '%s.%d' % (name, i)))
    tree_cards(coll, I, tree_material(False))
    light = {}
    nearest = lambda n: int(np.argmin([math.hypot(it[0] - exterior.SPAWN[0], it[2] + 53.5) for it in I[n]]))
    pick = dict({n: nearest(n) for n in I if n.startswith(('Tree', 'Bush')) and n != 'Trees'}, FencePanel=22, RazorCoil=22, Lamp=7, Block=10, Rock0=2, Rock1=2, Rock2=2)
    for name in base:
        t0 = time.time()
        o = objs[name][min(pick.get(name, 0), len(objs[name]) - 1)]
        soft = name.startswith(('Tree', 'Bush'))
        if soft:
            # the corners of a spray are transparent: tiny plates at the vertices measure the light between the leaves
            P, N = np.concatenate([p[1] for p in M[name]])[:, [0, 2, 1]], np.concatenate([p[2] for p in M[name]])[:, [0, 2, 1]]
            s1 = np.cross(N, np.where(np.abs(N[:, 2:]) < .9, [[0, 0, 1.0]], [[1.0, 0, 0]]))
            s1 /= np.linalg.norm(s1, axis=1, keepdims=True)
            s2 = np.cross(N, s1)
            Q = np.stack([P + N * .03 + (s1 * math.cos(a) + s2 * math.sin(a)) * .006 for a in (0, 2.0944, 4.1888)], 1).reshape(-1, 3)
            Q = np.concatenate([Q, np.stack([P - N * .03 + (s1 * math.cos(a) + s2 * math.sin(a)) * .006 for a in (0, 4.1888, 2.0944)], 1).reshape(-1, 3)])
            me = bpy.data.meshes.new('plates')
            me.from_pydata(Q.tolist(), [], np.arange(len(Q)).reshape(-1, 3).tolist())
            me.materials.append(diffuse('plate', (.3, .3, .3)))
            me.update()
            q = bpy.data.objects.new('plates', me)
            q.matrix_world = o.matrix_world
            q.location, q.rotation_euler, q.scale = o.location, o.rotation_euler, o.scale
            coll.objects.link(q)
            o = q
        else:
            me = o.data.copy()          # a representative of the module gets its own copy
            o.data = me
        ca = me.color_attributes.new('Light', 'FLOAT_COLOR', 'POINT')
        me.color_attributes.active_color = ca
        bpy.ops.object.select_all(action='DESELECT')
        o.select_set(True)
        bpy.context.view_layer.objects.active = o
        bpy.ops.object.bake(type='DIFFUSE', pass_filter={'DIRECT', 'INDIRECT'}, target='VERTEX_COLORS')
        a = np.zeros(len(me.vertices) * 4, np.float32)
        ca.data.foreach_get('color', a)
        light[name] = a.reshape(-1, 4)[:, :3]
        if soft:
            both = light[name].reshape(2, -1, 3, 3).mean(2)
            thin = np.concatenate([np.full((len(p[1]), 1), .42 if p[0] in LEAVES else 0.0) for p in M[name]])
            e = both[0] * (1 - thin) + both[1] * thin        # leaves let a part of the light through
            light[name] = .74 * (np.maximum(e, 1e-4) / .55) ** .62      # the eye follows into the shade
            bpy.data.objects.remove(o, do_unlink=True)
        print('light %-11s %6d vertices  mean %s  %.1f s' % (name, len(a) // 4, light[name].mean(0).round(3), time.time() - t0), flush=True)
    return light


# ------------------------------------------------------------------------------------------------ pictures
def film(c):
    """The filmic curve of the engine, the same as in Tools/native/render.cpp."""
    a = c @ np.array([[.6131, .0702, .0206], [.3395, .9164, .1096], [.0474, .0134, .8698]])
    lum = np.array([.2722, .6741, .0537])
    w = (a @ lum)[..., None] * .04 + a * .96
    slope, toe, sh, wc = .88, .55, .26, .04
    ts, ss = 1 - toe, 1 + wc - sh
    bt = .18 / ts - 1
    tm = math.log10(.18) - .5 * math.log((1 + bt) / (1 - bt)) * (ts / slope)
    sm = (1 - toe) / slope - tm
    shm = sh / slope - sm
    l = np.log10(np.maximum(w, 1e-10))
    st = slope * (l + sm)
    tc = np.where(l < tm, 2 * ts / (1 + np.exp(-2 * slope / ts * (l - tm))), st)
    sc = np.where(l > shm, 1 + wc - 2 * ss / (1 + np.exp(2 * slope / ss * (l - shm))), st)
    t = np.clip((l - tm) / (shm - tm), 0, 1)
    if shm < tm:
        t = 1 - t
    t = (3 - 2 * t) * t * t
    r = tc * (1 - t) + sc * t
    r = (r @ lum)[..., None] * .07 + r * .93
    return np.maximum(0, r @ np.array([[1.7051, -.1303, -.0240], [-.6218, 1.1408, -.1290], [-.0833, -.0105, 1.1530]]))


def emission(name, spec):
    """Unlit material: colour sheet x baked light, exactly what the engine shows."""
    tex, per, tint = spec
    m = bpy.data.materials.new('E' + name)
    m.use_nodes = True
    nt = m.node_tree
    nt.nodes.clear()
    L, new = nt.links.new, nt.nodes.new
    o, e, lg = new('ShaderNodeOutputMaterial'), new('ShaderNodeEmission'), new('ShaderNodeVertexColor')
    lg.layer_name = 'Light'
    mul = new('ShaderNodeMix')
    mul.data_type, mul.blend_type = 'RGBA', 'MULTIPLY'
    mul.inputs[0].default_value = 1

    def sheet(t, p):
        uv, sc, im = new('ShaderNodeUVMap'), new('ShaderNodeVectorMath'), new('ShaderNodeTexImage')
        uv.uv_map = 'UVMap'
        sc.operation = 'SCALE'
        sc.inputs['Scale'].default_value = 1 / p
        im.image = image(os.path.join(TEX, 'T_%s_BC.jpg' % t))
        L(uv.outputs[0], sc.inputs[0])
        L(sc.outputs[0], im.inputs[0])
        return im.outputs['Color']
    if name == 'GrassBlade':
        at, rp = new('ShaderNodeAttribute'), new('ShaderNodeValToRGB')
        at.attribute_name = 'mix'
        rp.color_ramp.elements[0].color, rp.color_ramp.elements[1].color = (*GRASS[0], 1), (*GRASS[1], 1)
        L(at.outputs['Fac'], rp.inputs[0])
        col = rp.outputs[0]
    elif tex is None:
        rgb = new('ShaderNodeRGB')
        rgb.outputs[0].default_value = (*tint, 1)
        col = rgb.outputs[0]
    else:
        col = sheet(tex, per)
        if name == 'SiteGround':
            at, mx = new('ShaderNodeAttribute'), new('ShaderNodeMix')
            at.attribute_name = 'mix'
            mx.data_type = 'RGBA'
            L(at.outputs['Fac'], mx.inputs[0])
            L(col, mx.inputs[6])
            L(sheet(*GROUND2), mx.inputs[7])
            col = mx.outputs[2]
        t = new('ShaderNodeMix')
        t.data_type, t.blend_type = 'RGBA', 'MULTIPLY'
        t.inputs[0].default_value = 1
        t.inputs[7].default_value = (*tint, 1)
        L(col, t.inputs[6])
        col = t.outputs[2]
    L(col, mul.inputs[6])
    L(lg.outputs[0], mul.inputs[7])
    L(mul.outputs[2], e.inputs[0])
    L(e.outputs[0], o.inputs['Surface'])
    return m


def pictures(M, I, light, views):
    s = dusk.scene(int(opt('--pspp', '16')))
    dusk.sky(s, dusk.SKY, 1.0, 0.0)
    s.cycles.max_bounces = 0
    mats = {k: leaf_material(k, True) if k in LEAVES else emission(k, v) for k, v in MATTER.items() if k != 'Trees'}
    for name, parts in M.items():
        me = blender_mesh(name, parts, mats)
        U, X = np.concatenate([p[3] for p in parts]), np.concatenate([p[4] for p in parts])[:, 0]
        ca = me.color_attributes.new('Light', 'FLOAT_COLOR', 'POINT')
        ca.data.foreach_set('color', np.concatenate([light[name], np.ones((len(U), 1))], 1).astype(np.float32).ravel())
        at = me.attributes.new('mix', 'FLOAT', 'POINT')
        at.data.foreach_set('value', X.astype(np.float32))
        for i, it in enumerate(I.get(name, [[0, 0, 0, 0, 1]])):
            put(s.collection, me, it, '%s.%d' % (name, i))
    tree_cards(s.collection, I, tree_material(True))
    cam = bpy.data.cameras.new('c')
    co = bpy.data.objects.new('c', cam)
    s.collection.objects.link(co)
    s.camera = co
    for (vn, pos, look, fov, w, h) in views:
        cam.sensor_width = 36
        cam.sensor_fit = 'HORIZONTAL'
        cam.angle = math.radians(fov)
        cam.clip_end = 2000
        s.render.resolution_x, s.render.resolution_y = w, h
        co.location = (pos[0], pos[2], pos[1])
        d = np.array([look[0] - pos[0], look[2] - pos[2], look[1] - pos[1]], float)
        co.rotation_euler = __import__('mathutils').Vector(d).to_track_quat('-Z', 'Y').to_euler()
        f = os.path.join(PICS, vn + '.exr')
        s.render.filepath = f
        bpy.ops.render.render(write_still=True)
        im = bpy.data.images.load(f, check_existing=False)
        im.colorspace_settings.name = 'Non-Color'
        a = np.array(im.pixels[:], np.float32).reshape(h, w, 4)[::-1, :, :3]
        c = film(a * float(opt('--gain', '1')))
        c = np.where(c <= .0031308, c * 12.92, 1.055 * np.maximum(c, 1e-9) ** (1 / 2.4) - .055)
        cv2.imwrite(os.path.join(PICS, vn + '.jpg'), (np.clip(c, 0, 1)[..., ::-1] * 255).astype(np.uint8), [1, 92])
        print('picture', vn, flush=True)


# ------------------------------------------------------------------------------------------------ export
def export(M, I, light):
    M, light = dict(M), dict(light)
    V, F, U, S = tree_quads(I)
    P = np.array(V)[:, [0, 2, 1]]
    top = np.tile([0, 0, 1, 1], len(F))[:, None].astype(float)
    foot = np.repeat((P[0::4] + P[1::4])[:, [0, 2]] / 2, 4, 0)          # the engine turns every card around its foot towards the camera
    M['Trees'] = [('Trees', P, np.tile([0, 0, -1.0], (len(P), 1)), np.array([(u + (.0015 if i % 4 in (0, 3) else -.0015), 1 - v) for i, (u, v) in enumerate(U)]), top, np.concatenate([[(a, b, c), (a, c, d)] for a, b, c, d in F]))]
    M['Sky'] = exterior.sky_dome().arrays()
    light['Trees'], light['Sky'] = np.repeat(np.array(S)[:, None], 3, 1), np.ones((len(M['Sky'][0][1]), 3))
    I = dict(I)
    for a, b in exterior.SPLIT.items():
        n = len(M[a][0][1])
        M[a], M[b], light[a], light[b], I[b] = M[a][:1], M[a][1:], light[a][:n], light[a][n:], I[a]
    with open(os.path.join(ROOT, 'SourceAssets', 'epilogue.tom'), 'wb') as f:
        f.write(b'TOM2' + struct.pack('<I', len(M)))
        for name, parts in M.items():
            f.write(struct.pack('<I', len(name)) + name.encode() + struct.pack('<I', len(parts)))
            k = 0
            for (m, P, N, U, X, F) in parts:
                f.write(struct.pack('<I', len(m)) + m.encode() + struct.pack('<II', len(P), len(F)))
                for a in (P, N, U, light[name][k:k + len(P)], X):
                    f.write(np.asarray(a, '<f4').tobytes())
                f.write(struct.pack('<I', 1 if name == 'Trees' else 0))
                if name == 'Trees':
                    f.write(np.asarray(foot, '<f4').tobytes())
                f.write(np.asarray(F, '<u4').tobytes())
                k += len(P)
    fill = json.load(open(os.path.join(TREES, 'trees.json')))
    tw = exterior.world(*exterior.TOWER)
    yaw = math.degrees(math.atan2(tw[0] - exterior.SPAWN[0], tw[2] - exterior.SPAWN[1])) - 5.0
    place = {k: v for k, v in I.items() if k != 'Trees'}
    for n in ('Ground', 'Yard', 'Road', 'Trees', 'Sky'):
        place[n] = [[0, 0, 0, 0, 1]]
    d = dict(format='theobject.epilogue.v1', walls=exterior.walls(), patches=exterior.patches(), start=[exterior.SPAWN[0], 0.0, exterior.SPAWN[1]], yaw=round(yaw, 2),
             tower=[round(float(v), 3) for v in (tw[0], 16.0, tw[2])], place=place)
    with open(os.path.join(ROOT, 'Data', 'Production', 'EPILOGUE.json'), 'w') as f:
        json.dump(d, f, separators=(',', ':'))
    json.dump(dict(materials={k: dict(tex=v[0], period=v[1], tint=list(v[2]), **(dict(tint2=list(LEAVES[k])) if k in LEAVES else {})) for k, v in MATTER.items()}, grass=GRASS, treeGain=TREE_GAIN, lightMax=LIGHT_MAX, ground2=list(GROUND2), sky=[[e, list(c)] for e, c in dusk.SKY]),
              open(os.path.join(ROOT, 'SourceAssets', 'epilogue.json'), 'w'), indent=1)
    print('exported', sum(len(p[5]) for q in M.values() for p in q), 'triangles of meshes')


if __name__ == '__main__':
    M = collect()
    I = exterior.place()
    if PICS:
        os.makedirs(PICS, exist_ok=True)
    if '--reuse' in sys.argv and os.path.exists(BAKED):
        light = dict(np.load(BAKED))
    else:
        light = bake_light(M, I)
        np.savez(BAKED, **light)
    # corners that are buried in a neighbouring body received nothing: they take the light of the free vertices of their faces
    for n in M:
        if n.startswith('Grass'):
            continue
        F = np.concatenate([p[5] + o for p, o in zip(M[n], np.cumsum([0] + [len(q[1]) for q in M[n]])[:-1])])
        L = np.nan_to_num(light[n]).astype(np.float64)
        E = np.concatenate([F[:, [0, 1]], F[:, [1, 2]], F[:, [2, 0]], F[:, [1, 0]], F[:, [2, 1]], F[:, [0, 2]]])
        dark = L.max(1) < 0.012
        before = dark.mean()
        for _ in range(6):
            e = E[dark[E[:, 0]] & ~dark[E[:, 1]]]
            if not len(e):
                break
            acc, cnt = np.zeros_like(L), np.zeros(len(L))
            np.add.at(acc, e[:, 0], L[e[:, 1]])
            np.add.at(cnt, e[:, 0], 1)
            hit = cnt > 0
            L[hit] = acc[hit] / cnt[hit, None] * 0.82
            dark &= ~hit
        light[n] = L
        print('buried vertices of %-11s %.2f -> %.2f' % (n, before, dark.mean()))
    open_sky = light['Ground'][:, :].max(0) * 0 + np.percentile(light['Ground'], 80, axis=0)
    for n in M:
        if n.startswith('Grass'):          # blades shade each other towards the root
            X = np.concatenate([p[4] for p in M[n]])
            light[n] = np.repeat((0.42 + 0.58 * X) * 1.0, 3, 1) * open_sky
        light[n] = np.nan_to_num(np.clip(light[n], 0.004, 4))
        if len(light[n]) != sum(len(p[1]) for p in M[n]):
            raise SystemExit('stale light for ' + n)
    export(M, I, light)
    if PICS:
        sx, sz = exterior.SPAWN
        tw = exterior.world(*exterior.TOWER)
        V = dict(front=('front', (sx, 1.62, sz), (tw[0] - 3, 13.0, tw[2]), 90, 1280, 720),
                 photo=('photo', (sx, 1.62, sz), (tw[0] - 1.0, 13.5, tw[2]), 56, 760, 1013),
                 game=('game', (sx, 1.62, sz), (tw[0] - 3.5, 12.0, tw[2]), 76, 1280, 720),
                 left=('left', (sx, 1.62, sz), (sx - 30, 5, sz + 14), 90, 960, 540),
                 right=('right', (sx, 1.62, sz), (sx + 30, 5, sz + 12), 90, 960, 540),
                 back=('back', (sx, 1.62, sz), (sx + 4, 3, sz - 30), 90, 960, 540),
                 fence=('fence', (-6.0, 1.62, -33.0), (-1, 9.0, -8), 90, 960, 540),
                 belt=('belt', (sx, 1.62, sz), (sx - 6, 4.2, sz - 14), 76, 1280, 720),
                 along=('along', (sx, 1.62, sz), (sx + 30, 3.5, sz - 9), 76, 1280, 720),
                 west=('west', (sx, 1.62, sz), (sx - 30, 3.5, sz - 5), 76, 1280, 720),
                 edge=('edge', (-2.0, 1.62, -48.6), (4.0, 3.6, -56), 76, 1280, 720),
                 plan=('plan', (0, 92, -2), (0, 0, -1.9), 60, 900, 900))
        want = opt('--views', 'front,photo,plan').split(',')
        pictures(M, I, light, [V[v] for v in want])
