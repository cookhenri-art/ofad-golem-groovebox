# Groovebox — OFAD — AGPL-3.0-or-later
# 2 déc. 2026 : outils communs des rendus 3D des façades (Blender en module Python, « bpy »).
# Tout est modélisé et texturé ici (aucune image ni modèle pris ailleurs).
import bpy, math, sys
from mathutils import Vector

def reset():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    sc = bpy.context.scene
    sc.render.engine = "CYCLES"
    sc.cycles.device = "CPU"
    sc.cycles.use_denoising = True
    sc.view_settings.view_transform = "AgX"
    sc.view_settings.look = "AgX - Punchy"
    sc.view_settings.exposure = -0.35
    sc.render.film_transparent = False
    w = bpy.data.worlds.new("w"); sc.world = w
    w.use_nodes = True
    w.node_tree.nodes["Background"].inputs[0].default_value = (0.012, 0.012, 0.014, 1)
    w.node_tree.nodes["Background"].inputs[1].default_value = 1.0
    return sc

def mat(name, base=(0.8, 0.8, 0.8), metal=0.0, rough=0.5, coat=0.0, coat_rough=0.03, sheen=0.0, sss=0.0, spec=0.5):
    m = bpy.data.materials.new(name); m.use_nodes = True
    p = m.node_tree.nodes["Principled BSDF"]
    p.inputs["Base Color"].default_value = (*base, 1)
    p.inputs["Metallic"].default_value = metal
    p.inputs["Roughness"].default_value = rough
    p.inputs["Coat Weight"].default_value = coat
    p.inputs["Coat Roughness"].default_value = coat_rough
    p.inputs["Sheen Weight"].default_value = sheen
    p.inputs["Subsurface Weight"].default_value = sss
    p.inputs["Specular IOR Level"].default_value = spec
    return m

def node(m, kind, **kw):
    n = m.node_tree.nodes.new(kind)
    for k, v in kw.items():
        if k in n.inputs: n.inputs[k].default_value = v
        else: setattr(n, k, v)
    return n

def link(m, a, b):
    m.node_tree.links.new(a, b)

def bsdf(m):
    return m.node_tree.nodes["Principled BSDF"]

def wood_mat(name, light=(0.55, 0.33, 0.16), dark=(0.25, 0.12, 0.05), scale=6.0, stretch=12.0, distortion=4.0, coat=0.0, rough=0.45, axis="X", bump=0.15, figure=0.0):
    """Bois : cernes étirés (texture d'ondes + bruit), ondes transversales optionnelles (érable ondé)."""
    m = mat(name, rough=rough, coat=coat)
    tc = node(m, "ShaderNodeTexCoord"); mp = node(m, "ShaderNodeMapping")
    mp.inputs["Scale"].default_value = (stretch, 1, 1) if axis == "X" else (1, stretch, 1)
    link(m, tc.outputs["Object"], mp.inputs["Vector"])
    nz = node(m, "ShaderNodeTexNoise"); nz.inputs["Scale"].default_value = 1.6; nz.inputs["Detail"].default_value = 6
    link(m, mp.outputs["Vector"], nz.inputs["Vector"])
    wv = node(m, "ShaderNodeTexWave", wave_type="BANDS", bands_direction="Y" if axis == "X" else "X")
    wv.inputs["Scale"].default_value = scale; wv.inputs["Distortion"].default_value = distortion
    wv.inputs["Detail"].default_value = 3; wv.inputs["Detail Roughness"].default_value = 0.6
    link(m, mp.outputs["Vector"], wv.inputs["Vector"])
    ramp = node(m, "ShaderNodeValToRGB")
    ramp.color_ramp.elements[0].color = (*dark, 1); ramp.color_ramp.elements[0].position = 0.1
    ramp.color_ramp.elements[1].color = (*light, 1); ramp.color_ramp.elements[1].position = 0.75
    link(m, wv.outputs["Fac"], ramp.inputs["Fac"])
    col = ramp.outputs["Color"]
    if figure > 0:
        fw = node(m, "ShaderNodeTexWave", wave_type="BANDS", bands_direction="X" if axis == "X" else "Y")
        fw.inputs["Scale"].default_value = 40; fw.inputs["Distortion"].default_value = 6
        link(m, tc.outputs["Object"], fw.inputs["Vector"])
        mix = node(m, "ShaderNodeMix", data_type="RGBA", blend_type="OVERLAY")
        mix.inputs["Factor"].default_value = figure
        link(m, col, mix.inputs[6]); link(m, fw.outputs["Color"], mix.inputs[7])
        col = mix.outputs[2]
    link(m, col, bsdf(m).inputs["Base Color"])
    bp = node(m, "ShaderNodeBump"); bp.inputs["Strength"].default_value = bump; bp.inputs["Distance"].default_value = 0.0005
    link(m, wv.outputs["Fac"], bp.inputs["Height"]); link(m, bp.outputs["Normal"], bsdf(m).inputs["Normal"])
    return m

def box(name, size, loc, material, bevel=0.0, segs=3):
    bpy.ops.mesh.primitive_cube_add(size=1, location=loc)
    o = bpy.context.active_object; o.name = name; o.scale = size
    bpy.ops.object.transform_apply(scale=True)
    if bevel > 0:
        md = o.modifiers.new("b", "BEVEL"); md.width = bevel; md.segments = segs
    o.data.materials.append(material)
    return o

def cyl(name, r, depth, loc, material, rot=(0, 0, 0), verts=24):
    bpy.ops.mesh.primitive_cylinder_add(radius=r, depth=depth, location=loc, rotation=rot, vertices=verts)
    o = bpy.context.active_object; o.name = name
    o.data.materials.append(material)
    bpy.ops.object.shade_smooth()
    return o

def area(name, loc, size, energy, color=(1, 1, 1), target=(0, 0, 0), shape="RECTANGLE", size_y=None):
    bpy.ops.object.light_add(type="AREA", location=loc)
    l = bpy.context.active_object; l.name = name
    l.data.energy = energy; l.data.color = color; l.data.shape = shape
    l.data.size = size; l.data.size_y = size_y or size
    d = Vector(target) - Vector(loc); l.rotation_euler = d.to_track_quat("-Z", "Y").to_euler()
    return l

def camera(loc, target, lens=50, ortho=None):
    bpy.ops.object.camera_add(location=loc)
    c = bpy.context.active_object
    d = Vector(target) - Vector(loc); c.rotation_euler = d.to_track_quat("-Z", "Y").to_euler()
    c.data.lens = lens
    if ortho:
        c.data.type = "ORTHO"; c.data.ortho_scale = ortho
    bpy.context.scene.camera = c
    return c

def render(path, w, h, samples=64, transparent=False):
    sc = bpy.context.scene
    sc.render.resolution_x = w; sc.render.resolution_y = h; sc.render.resolution_percentage = 100
    sc.cycles.samples = samples
    sc.render.film_transparent = transparent
    sc.render.image_settings.file_format = "PNG"
    sc.render.image_settings.color_mode = "RGBA" if transparent else "RGB"
    sc.render.filepath = path
    bpy.ops.render.render(write_still=True)
