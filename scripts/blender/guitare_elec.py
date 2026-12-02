# Groovebox — OFAD — AGPL-3.0-or-later
# 2 déc. 2026 : rendu 3D de la guitare électrique (forme de caisse originale, dessinée ici).
# blender --background --python guitare_elec.py -- <sortie.png> [échantillons]
import sys, os, math
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from common import *

args = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []
out = args[0] if args else "/tmp/guitare.png"
samples = int(args[1]) if len(args) > 1 else 48
reset()

# --- matières ---------------------------------------------------------------------------------
# table en érable ondé : flammes transversales (bandes déformées), vernis épais
top = mat("erable-onde", rough=0.3, coat=1.0, coat_rough=0.015)
tc = node(top, "ShaderNodeTexCoord")
fl = node(top, "ShaderNodeTexWave", wave_type="BANDS", bands_direction="X")
fl.inputs["Scale"].default_value = 26; fl.inputs["Distortion"].default_value = 5; fl.inputs["Detail"].default_value = 6
fl.inputs["Detail Scale"].default_value = 1.5
link(top, tc.outputs["Object"], fl.inputs["Vector"])
fr = node(top, "ShaderNodeValToRGB")
fr.color_ramp.elements[0].color = (0.80, 0.42, 0.08, 1); fr.color_ramp.elements[1].color = (1.0, 0.70, 0.22, 1)
fr.color_ramp.elements[1].position = 0.65
link(top, fl.outputs["Fac"], fr.inputs["Fac"])
mp = node(top, "ShaderNodeMapping")
mp.inputs["Scale"].default_value = (4.4, 6.2, 1); mp.inputs["Location"].default_value = (1.2, 0, 0)
link(top, tc.outputs["Object"], mp.inputs["Vector"])
gr = node(top, "ShaderNodeTexGradient", gradient_type="SPHERICAL"); link(top, mp.outputs["Vector"], gr.inputs["Vector"])
ramp = node(top, "ShaderNodeValToRGB")
ramp.color_ramp.elements[0].color = (0.04, 0.008, 0.002, 1); ramp.color_ramp.elements[0].position = 0.0
ramp.color_ramp.elements[1].color = (1, 1, 1, 1); ramp.color_ramp.elements[1].position = 0.6
e = ramp.color_ramp.elements.new(0.22); e.color = (0.30, 0.025, 0.005, 1)
e2 = ramp.color_ramp.elements.new(0.42); e2.color = (0.85, 0.30, 0.06, 1)
link(top, gr.outputs["Fac"], ramp.inputs["Fac"])
mul = node(top, "ShaderNodeMix", data_type="RGBA", blend_type="MULTIPLY"); mul.inputs["Factor"].default_value = 1.0
link(top, fr.outputs["Color"], mul.inputs[6]); link(top, ramp.outputs["Color"], mul.inputs[7])
link(top, mul.outputs[2], bsdf(top).inputs["Base Color"])


side = mat("eclisse", base=(0.05, 0.01, 0.005), rough=0.3, coat=1.0)
binding = mat("filet", base=(0.85, 0.80, 0.68), rough=0.3, coat=0.6)
chrome = mat("chrome", base=(0.92, 0.92, 0.93), metal=1.0, rough=0.06)
nickel = mat("nickel", base=(0.80, 0.80, 0.78), metal=1.0, rough=0.15)
black = mat("noir", base=(0.015, 0.015, 0.016), rough=0.35, coat=0.3)
rosewood = wood_mat("palissandre", light=(0.10, 0.04, 0.02), dark=(0.025, 0.01, 0.005), scale=40, stretch=10, rough=0.55, bump=0.1)
pearl = mat("nacre", base=(0.92, 0.92, 0.88), rough=0.15, coat=0.5)
steel = mat("acier", base=(0.85, 0.86, 0.88), metal=1.0, rough=0.15)
wound = mat("filee", base=(0.82, 0.74, 0.55), metal=1.0, rough=0.25)
brass = mat("laiton", base=(0.88, 0.68, 0.32), metal=1.0, rough=0.22)
amber = mat("ambre", base=(0.80, 0.55, 0.20), rough=0.2, coat=1.0)
floor = mat("fond", base=(0.018, 0.018, 0.02), rough=0.9)

# --- caisse (forme originale : contour lissé à partir de points de contrôle) ---------------------
ctrl = [(-0.50, 0.00), (-0.49, 0.10), (-0.43, 0.16), (-0.33, 0.165), (-0.24, 0.12), (-0.17, 0.115),
        (-0.10, 0.15), (-0.035, 0.16), (-0.02, 0.10), (-0.07, 0.045), (-0.05, -0.04), (-0.06, -0.12),
        (-0.11, -0.16), (-0.19, -0.12), (-0.26, -0.13), (-0.36, -0.17), (-0.46, -0.13)]
cu = bpy.data.curves.new("caisse", "CURVE"); cu.dimensions = "2D"; cu.fill_mode = "BOTH"
sp = cu.splines.new("BEZIER"); sp.bezier_points.add(len(ctrl) - 1); sp.use_cyclic_u = True
for bp_, (x, y) in zip(sp.bezier_points, ctrl):
    bp_.co = (x, y, 0); bp_.handle_left_type = bp_.handle_right_type = "AUTO"
cu.extrude = 0.022; cu.bevel_depth = 0.006; cu.bevel_resolution = 4; cu.resolution_u = 24
body = bpy.data.objects.new("caisse", cu); bpy.context.collection.objects.link(body)
body.data.materials.append(top); body.data.materials.append(side)
body.location = (0, 0, 0.022)

# --- manche et touche ---------------------------------------------------------------------------
box("manche", (0.66, 0.054, 0.02), (0.30, 0, 0.034), side, bevel=0.006)
box("touche", (0.62, 0.052, 0.006), (0.30, 0, 0.047), rosewood, bevel=0.0015)
scale = 0.648; nut_x = 0.61
for f in range(1, 23):
    x = nut_x - scale * (1 - 2 ** (-f / 12))
    if x < 0.0: break
    box("frette", (0.0022, 0.052, 0.002), (x, 0, 0.051), nickel, bevel=0.0008)
for f in (3, 5, 7, 9, 12, 15, 17, 19, 21):
    x0 = nut_x - scale * (1 - 2 ** (-(f - 1) / 12)); x1 = nut_x - scale * (1 - 2 ** (-f / 12))
    ys = (-0.012, 0.012) if f == 12 else (0,)
    for y in ys:
        cyl("repere", 0.0032, 0.0012, ((x0 + x1) / 2, y, 0.0505), pearl, verts=16)
box("sillet", (0.004, 0.052, 0.006), (nut_x + 0.002, 0, 0.052), binding, bevel=0.001)
# tête (coupée par le cadre)
box("tete", (0.18, 0.09, 0.016), (0.72, 0, 0.032), black, bevel=0.008)

# --- micros, chevalet, boutons, sélecteur --------------------------------------------------------
for px in (-0.10, -0.205):
    box("micro-cadre", (0.04, 0.085, 0.006), (px, 0, 0.047), black, bevel=0.003)
    box("micro", (0.034, 0.072, 0.012), (px, 0, 0.051), chrome, bevel=0.004)
    for k in range(6):
        cyl("plot", 0.0028, 0.002, (px, -0.027 + k * 0.0108, 0.0575), nickel, verts=12)
box("chevalet", (0.022, 0.085, 0.012), (-0.255, 0, 0.049), chrome, bevel=0.003)
box("cordier", (0.016, 0.09, 0.01), (-0.30, 0, 0.048), chrome, bevel=0.004)
for k, (x, y) in enumerate([(-0.33, -0.09), (-0.30, -0.125), (-0.39, -0.10), (-0.36, -0.135)]):
    cyl("bouton", 0.0115, 0.016, (x, y, 0.053), amber, verts=32)
    cyl("bouton-dessus", 0.0095, 0.002, (x, y, 0.0615), brass, verts=32)
cyl("selecteur-base", 0.007, 0.004, (-0.09, 0.115, 0.046), chrome, verts=20)
cyl("selecteur", 0.0035, 0.03, (-0.09, 0.115, 0.06), chrome, rot=(0.35, 0, 0), verts=12)
cyl("selecteur-tete", 0.0055, 0.012, (-0.09, 0.12, 0.074), amber, verts=16)
cyl("prise", 0.009, 0.004, (-0.42, -0.06, 0.046), chrome, verts=24)

# --- cordes ---------------------------------------------------------------------------------------
for k in range(6):
    y = -0.0225 + k * 0.009
    r = [0.00065, 0.0005, 0.0004, 0.0003, 0.00022, 0.00016][k]
    L = (nut_x + 0.002) - (-0.30)
    cyl("corde", r, L, ((nut_x - 0.30) / 2, y, 0.0585), wound if k < 3 else steel, rot=(0, math.pi / 2, 0), verts=8)

box("fond", (3, 2, 0.01), (0, 0, -0.005), floor)

# --- lumières et caméra --------------------------------------------------------------------------
area("boite", (-0.35, -0.45, 0.75), 0.9, 34, (1.0, 0.96, 0.9), target=(-0.2, 0, 0), size_y=0.25)
area("bande", (0.15, 0.45, 0.6), 0.6, 18, (0.9, 0.93, 1.0), target=(-0.1, 0, 0), size_y=0.08)
area("chaude", (-0.9, 0.3, 0.35), 0.4, 14, (1.0, 0.8, 0.6), target=(-0.25, 0, 0))
w = bpy.context.scene.world.node_tree.nodes["Background"]; w.inputs[0].default_value = (0.09, 0.09, 0.1, 1)
area("reflet-chrome", (-0.2, 0.0, 1.2), 1.4, 30, (1, 1, 1), target=(-0.2, 0, 0), size_y=0.5)
camera((-0.02, -0.62, 1.0), (0.02, 0.0, 0.02), lens=35)
render(out, 2240, 700, samples)
