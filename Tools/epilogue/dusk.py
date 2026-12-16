"""Shared Blender helpers: empty Cycles scene and the evening sky of the epilogue."""
import bpy


def scene(samples=32):
    bpy.ops.wm.read_factory_settings(use_empty=True)
    s = bpy.context.scene
    s.render.engine = 'CYCLES'
    s.cycles.samples = samples
    s.cycles.use_denoising = False
    s.cycles.max_bounces = 4
    s.cycles.transparent_max_bounces = 24
    s.render.image_settings.file_format = 'OPEN_EXR'
    s.render.image_settings.color_mode = 'RGBA'
    s.view_settings.view_transform = 'Raw'
    return s


# elevation (sine) -> colour, linear; the visible sky is also the sky material of the engine, matched to reference U04 through the filmic curve
SKY = [(0.0, (0.74, 0.60, 0.69)), (0.07, (0.66, 0.60, 0.75)), (0.20, (0.40, 0.58, 0.98)), (0.45, (0.215, 0.475, 1.03)), (1.0, (0.135, 0.315, 0.74))]
# the light that reaches the ground: less blue, as the eye adapts to it
LIGHT = [(0.0, (1.22, 1.10, 1.06)), (0.12, (1.16, 1.12, 1.10)), (0.40, (1.02, 1.08, 1.14)), (1.0, (0.90, 1.00, 1.12))]
BELOW = (0.07, 0.07, 0.05)
WEST = 0.30             # relative gain towards -x


def sky(s, ramp=SKY, gain=1.0, west=WEST):
    wd = bpy.data.worlds.new('dusk')
    s.world = wd
    wd.use_nodes = True
    nt = wd.node_tree
    bg = nt.nodes['Background']
    tc, sx = nt.nodes.new('ShaderNodeTexCoord'), nt.nodes.new('ShaderNodeSeparateXYZ')
    rp, ad, wm = nt.nodes.new('ShaderNodeValToRGB'), nt.nodes.new('ShaderNodeMath'), nt.nodes.new('ShaderNodeMath')
    ad.operation = wm.operation = 'MULTIPLY_ADD'
    ad.inputs[1].default_value, ad.inputs[2].default_value = 0.5, 0.5
    wm.inputs[1].default_value, wm.inputs[2].default_value = -west * gain, gain
    L = nt.links.new
    L(tc.outputs['Generated'], sx.inputs[0])
    L(sx.outputs['Z'], ad.inputs[0])
    L(ad.outputs[0], rp.inputs[0])
    L(sx.outputs['X'], wm.inputs[0])
    L(rp.outputs[0], bg.inputs['Color'])
    L(wm.outputs[0], bg.inputs['Strength'])
    cr = rp.color_ramp
    while len(cr.elements) > 1:
        cr.elements.remove(cr.elements[-1])
    cr.elements[0].position, cr.elements[0].color = 0.0, (*BELOW, 1)
    cr.elements.new(0.4995).color = (*BELOW, 1)
    for e, c in ramp:
        cr.elements.new(0.5 + 0.5 * e).color = (*c, 1)
