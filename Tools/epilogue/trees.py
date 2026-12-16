"""Renders eight trees of the forest edge into one atlas (colour under the evening sky + alpha).  Sources: CC0 models of Poly Haven.
usage: python trees.py MODELS_DIR OUT_DIR [samples]"""
import json
import math
import os
import random
import sys

import bpy
import mathutils
import numpy as np

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import dusk

SRC, OUT = sys.argv[1], sys.argv[2]
SPP = int(sys.argv[3]) if len(sys.argv) > 3 else 48
W, H = 512, 1024
S = dusk.scene(SPP)
S.render.film_transparent = True
S.render.resolution_x, S.render.resolution_y = W, H


def load(path, names):
    with bpy.data.libraries.load(path, link=False) as (a, b):
        b.objects = [n for n in a.objects if n in names]
    for im in bpy.data.images:
        if im.filepath and not os.path.isabs(bpy.path.abspath(im.filepath)):
            pass
    return {o.name: o for o in b.objects}


firs = load(os.path.join(SRC, 'fir_tree_01/fir_tree_01_1k.blend'), ['fir_tree_01_a_LOD1', 'fir_tree_01_b_LOD1', 'fir_tree_01_c_LOD1'])
small = load(os.path.join(SRC, 'tree_small_02/tree_small_02_1k.blend'), ['tree_small_02_LOD1', 'tree_small_02_trunk'])
isl = load(os.path.join(SRC, 'island_tree_01/island_tree_01_1k.blend'), ['island_tree_01_LOD1'])
missing = [i.filepath for i in bpy.data.images if i.source == 'FILE' and not os.path.exists(bpy.path.abspath(i.filepath, library=i.library))]
for i in bpy.data.images:          # texture paths are relative to their own library
    if i.source == 'FILE':
        b = os.path.basename(i.filepath.replace('\\', '/'))
        for d in ('fir_tree_01', 'tree_small_02', 'island_tree_01'):
            q = os.path.join(SRC, d, 'textures', b)
            if os.path.exists(q):
                i.filepath = q
                i.reload()
print('images', len(bpy.data.images), 'missing before remap', len(missing))


def tint(mat, hue, sat, val):
    """Copy of a material whose base colour passes a hue/saturation node."""
    m = mat.copy()
    nt = m.node_tree
    for n in nt.nodes:          # the leaves come with a group that already has these controls
        if n.type == 'GROUP' and 'Hue' in n.inputs:
            n.inputs['Hue'].default_value, n.inputs['Saturation'].default_value, n.inputs['Value'].default_value = hue, sat, val
    for n in [n for n in nt.nodes if n.type == 'BSDF_PRINCIPLED']:
        s = n.inputs['Base Color']
        if s.is_linked:
            f = s.links[0].from_socket
            h = nt.nodes.new('ShaderNodeHueSaturation')
            h.inputs['Hue'].default_value, h.inputs['Saturation'].default_value, h.inputs['Value'].default_value = hue, sat, val
            nt.links.new(f, h.inputs['Color'])
            nt.links.new(h.outputs['Color'], s)
    return m


def recolor(o, leaf, bark=(0.5, 0.7, 0.8)):
    me = o.data.copy()
    for k, m in enumerate(me.materials):
        if m:
            me.materials[k] = tint(m, *(leaf if ('leaves' in m.name or 'twig' in m.name) else bark))
    return me


def crown_of(o, leaf):
    """The tree without its trunk: only branches and leaves."""
    me = recolor(o, leaf)
    drop = [k for k, m in enumerate(me.materials) if m and ('trunk' in m.name or m.name.split('.')[0] == 'island_tree_01')]
    import bmesh
    b = bmesh.new()
    b.from_mesh(me)
    bmesh.ops.delete(b, geom=[f for f in b.faces if f.material_index in drop], context='FACES')
    b.to_mesh(me)
    b.free()
    return me


def inst(me, loc, s, yaw, tilt=0.0):
    o = bpy.data.objects.new('t', me)
    o.location, o.scale = loc, (s, s, s)
    o.rotation_euler = (tilt, 0, yaw)
    S.collection.objects.link(o)
    return o


def trunk(h, r, col, lean=0.0):
    """Plain tapered stem for the tall broadleaved trees."""
    c = bpy.data.curves.new('stem', 'CURVE')
    c.dimensions, c.bevel_depth, c.bevel_resolution = '3D', 1.0, 2
    sp = c.splines.new('POLY')
    n = 12
    sp.points.add(n - 1)
    for i in range(n):
        q = i / (n - 1)
        sp.points[i].co = (0.16 * math.sin(3.1 * q + lean) + lean * q, 0.12 * math.sin(4.3 * q), h * q, 1)
        sp.points[i].radius = r * (1 - 0.85 * q) + 0.01
    m = bpy.data.materials.new('stem')
    m.use_nodes = True
    b = m.node_tree.nodes['Principled BSDF']
    b.inputs['Base Color'].default_value = (*col, 1)
    b.inputs['Roughness'].default_value = 0.9
    c.materials.append(m)
    o = bpy.data.objects.new('stem', c)
    S.collection.objects.link(o)


dusk.sky(S, dusk.LIGHT, 1.15)
cam = bpy.data.cameras.new('c')
cam.type = 'ORTHO'
co = bpy.data.objects.new('c', cam)
S.collection.objects.link(co)
S.camera = co


def clear():
    for o in list(S.collection.objects):
        if o != co:
            bpy.data.objects.remove(o, do_unlink=True)


def tall(seed, h, crown, sources, stem, r=0.17):
    """Tall broadleaved tree: a stem that carries several crowns of small trees."""
    q = random.Random(seed)
    trunk(h * 0.93, r, stem, q.uniform(-0.3, 0.3))
    n = crown
    for i in range(n):
        t = i / (n - 1)
        z = h * (0.16 + 0.60 * t)
        a = q.uniform(0, 6.28)
        d = (1 - abs(t - 0.35) * 1.1) * h * 0.06
        me, base = sources[i % len(sources)]
        s = base * h / 15.0 * q.uniform(0.85, 1.2) * (1.12 - 0.45 * t)
        inst(me, (d * math.cos(a), d * math.sin(a), z - 0.4), s, q.uniform(0, 6.28), q.uniform(-0.25, 0.25))


F = [firs[k] for k in ('fir_tree_01_a_LOD1', 'fir_tree_01_b_LOD1', 'fir_tree_01_c_LOD1')]
T, I = small['tree_small_02_LOD1'], isl['island_tree_01_LOD1']
green, olive, ochre, rust = (0.48, 0.75, 0.9), (0.43, 0.8, 1.1), (0.36, 0.85, 1.6), (0.30, 0.9, 1.35)
brown = (0.35, 0.6, 0.95)
L = crown_of
jobs = [
    lambda: inst(recolor(F[0], (0.5, 0.75, 0.75)), (0, 0, 0), 1.0, 0.4),
    lambda: inst(recolor(F[1], (0.5, 0.8, 0.8)), (0, 0, 0), 1.0, 2.2),
    lambda: tall(11, 15.0, 9, [(L(T, olive), 1.15), (L(I, green), 1.05)], (0.16, 0.14, 0.12)),
    lambda: tall(12, 16.0, 8, [(L(T, ochre), 1.1), (L(T, olive), 1.1)], (0.45, 0.44, 0.42), 0.14),
    lambda: tall(13, 14.0, 10, [(L(I, brown), 1.1), (L(T, rust), 1.15)], (0.15, 0.13, 0.11)),
    lambda: inst(recolor(T, olive), (0, 0, 0), 2.7, 0.0),
    lambda: tall(15, 15.0, 6, [(L(I, ochre), 0.95), (L(I, olive), 0.9)], (0.48, 0.47, 0.45), 0.12),
    lambda: inst(recolor(F[2], (0.5, 0.7, 0.65)), (0, 0, 0), 1.0, 1.0),
]
os.makedirs(OUT, exist_ok=True)
only = [int(v) for v in os.environ.get('TREES', '0,1,2,3,4,5,6,7').split(',')]
for k in only:
    clear()
    jobs[k]()
    bpy.context.view_layer.update()
    dg = bpy.context.evaluated_depsgraph_get()
    lo, hi = np.full(3, 1e9), np.full(3, -1e9)
    for it in dg.object_instances:
        o = it.object
        if o.type in ('MESH', 'CURVE'):
            for c in o.bound_box:
                v = np.array(it.matrix_world @ mathutils.Vector(c))
                lo, hi = np.minimum(lo, v), np.maximum(hi, v)
    h = max(hi[2], (hi[0] - lo[0]) * 2.0) * 1.01
    cam.ortho_scale = h
    co.location = ((hi[0] + lo[0]) / 2, -60, h / 2)
    co.rotation_euler = (math.pi / 2, 0, 0)
    S.render.filepath = os.path.join(OUT, 'tree%d.exr' % k)
    bpy.ops.render.render(write_still=True)
    print('tree', k, 'height %.1f width %.1f' % (hi[2], hi[0] - lo[0]))
    json.dump(dict(fill=float(hi[2] / h)), open(os.path.join(OUT, 'tree%d.json' % k), 'w'))

# atlas of 4 x 2 cells; colours of the neighbours flow into the empty pixels, so that small mips keep clean edges
import cv2
cell, fill = [], []
for k in range(8):
    im = bpy.data.images.load(os.path.join(OUT, 'tree%d.exr' % k), check_existing=False)
    im.colorspace_settings.name = 'Non-Color'
    a = np.array(im.pixels[:], np.float32).reshape(H, W, 4)[::-1].copy()
    cell.append(a)
    fill.append(json.load(open(os.path.join(OUT, 'tree%d.json' % k)))['fill'])
A = np.concatenate([np.concatenate(cell[:4], 1), np.concatenate(cell[4:], 1)], 0)
rgb, al = A[..., :3], A[..., 3:]
acc, w = rgb.copy(), al.copy()
lv = [(acc, w)]
while min(lv[-1][0].shape[:2]) > 4:
    c, q = lv[-1]
    lv.append((cv2.resize(c, None, fx=0.5, fy=0.5, interpolation=cv2.INTER_AREA), cv2.resize(q, None, fx=0.5, fy=0.5, interpolation=cv2.INTER_AREA)[..., None]))
up = lv[-1][0] / np.maximum(lv[-1][1], 1e-4)
for c, q in reversed(lv[:-1]):
    up = cv2.resize(up, (c.shape[1], c.shape[0]), interpolation=cv2.INTER_LINEAR)
    k = np.clip(q * 4, 0, 1)
    up = c / np.maximum(q, 1e-4) * k + up * (1 - k)
out = np.concatenate([np.clip(up, 0, 1) ** (1 / 2.2), np.clip(al, 0, 1)], -1)
cv2.imwrite(os.path.join(OUT, 'T_Trees_BC.png'), (out[..., [2, 1, 0, 3]] * 255 + 0.5).astype(np.uint8))
json.dump(fill, open(os.path.join(OUT, 'trees.json'), 'w'))
print('atlas', out.shape, 'mean colour', rgb.sum((0, 1)) / al.sum(), 'fill', [round(f, 2) for f in fill])
