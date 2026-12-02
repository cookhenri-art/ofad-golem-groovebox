# Groovebox — OFAD — AGPL-3.0-or-later
# 2 déc. 2026 : rendu 3D de la guitare classique (table épicéa, rosace, cordes nylon).
import sys, os, math
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from common import *

args = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []
out = args[0] if args else "/tmp/classique.png"
samples = int(args[1]) if len(args) > 1 else 48
reset()

spruce = wood_mat("epicea", light=(0.86, 0.60, 0.30), dark=(0.66, 0.40, 0.17), scale=140, stretch=0.06, distortion=0.6,
                  rough=0.35, axis="Y", bump=0.01, coat=0.8)
bsdf(spruce).inputs["Coat Roughness"].default_value = 0.05
side = wood_mat("palissandre-eclisse", light=(0.30, 0.13, 0.06), dark=(0.10, 0.04, 0.02), scale=30, stretch=6, rough=0.3, coat=1.0)
rosewood = wood_mat("palissandre", light=(0.12, 0.05, 0.025), dark=(0.03, 0.012, 0.006), scale=40, stretch=10, rough=0.5, bump=0.08)
cedar = wood_mat("cedre", light=(0.42, 0.20, 0.08), dark=(0.20, 0.08, 0.03), scale=20, stretch=8, rough=0.35, coat=0.8)
bone = mat("os", base=(0.90, 0.87, 0.78), rough=0.35)
nickel = mat("nickel", base=(0.82, 0.80, 0.76), metal=1.0, rough=0.18)
nylon = mat("nylon", base=(0.92, 0.90, 0.85), rough=0.2, coat=0.6, sss=0.2)
wound = mat("filee", base=(0.86, 0.86, 0.88), metal=1.0, rough=0.22)
hole = mat("bouche", base=(0.01, 0.006, 0.004), rough=0.9)
binding = mat("filet", base=(0.85, 0.78, 0.62), rough=0.3, coat=0.8)
floor = mat("fond", base=(0.018, 0.018, 0.02), rough=0.9)
# rosace : anneaux en mosaïque (damier de couleurs sur coordonnées polaires approchées)
ros = mat("rosace", rough=0.3, coat=0.8)
tc = node(ros, "ShaderNodeTexCoord"); ck = node(ros, "ShaderNodeTexChecker"); ck.inputs["Scale"].default_value = 420
ck.inputs["Color1"].default_value = (0.55, 0.08, 0.04, 1); ck.inputs["Color2"].default_value = (0.08, 0.20, 0.12, 1)
link(ros, tc.outputs["Object"], ck.inputs["Vector"]); link(ros, ck.outputs["Color"], bsdf(ros).inputs["Base Color"])

# caisse : forme en huit classique (contour lissé)
ctrl = [(-0.50, 0.0), (-0.48, 0.13), (-0.41, 0.185), (-0.32, 0.18), (-0.25, 0.135), (-0.205, 0.12), (-0.15, 0.14),
        (-0.08, 0.145), (-0.025, 0.10), (-0.01, 0.0), (-0.025, -0.10), (-0.08, -0.145), (-0.15, -0.14), (-0.205, -0.12),
        (-0.25, -0.135), (-0.32, -0.18), (-0.41, -0.185), (-0.48, -0.13)]
cu = bpy.data.curves.new("caisse", "CURVE"); cu.dimensions = "2D"; cu.fill_mode = "BOTH"
sp = cu.splines.new("BEZIER"); sp.bezier_points.add(len(ctrl) - 1); sp.use_cyclic_u = True
for b, (x, y) in zip(sp.bezier_points, ctrl):
    b.co = (x, y, 0); b.handle_left_type = b.handle_right_type = "AUTO"
cu.extrude = 0.05; cu.bevel_depth = 0.004; cu.bevel_resolution = 3; cu.resolution_u = 24
body = bpy.data.objects.new("caisse", cu); bpy.context.collection.objects.link(body)
body.data.materials.append(side)
body.location = (0, 0, 0.05)
cu2 = cu.copy(); cu2.extrude = 0.0006; cu2.bevel_depth = 0.0; cu2.materials.clear(); cu2.materials.append(spruce)
tab = bpy.data.objects.new("table", cu2); bpy.context.collection.objects.link(tab); tab.location = (0, 0, 0.1035)
tab.scale = (0.985, 0.975, 1)
# bouche et rosace
cyl("rosace-ext", 0.062, 0.0012, (-0.135, 0, 0.1046), binding, verts=96)
cyl("rosace", 0.058, 0.0014, (-0.135, 0, 0.1048), ros, verts=96)
cyl("rosace-int", 0.046, 0.0016, (-0.135, 0, 0.1050), binding, verts=96)
cyl("bouche", 0.043, 0.002, (-0.135, 0, 0.1053), hole, verts=96)
# chevalet avec son sillet en os et ses nœuds
box("chevalet", (0.03, 0.18, 0.009), (-0.36, 0, 0.1085), rosewood, bevel=0.003)
box("sillet-chevalet", (0.003, 0.08, 0.004), (-0.352, 0, 0.1135), bone, bevel=0.001)
# manche (touche plate, large)
box("manche", (0.50, 0.056, 0.022), (0.22, 0, 0.086), cedar, bevel=0.008)
box("touche", (0.46, 0.056, 0.006), (0.21, 0, 0.1), rosewood, bevel=0.0015)
scale = 0.65; nut_x = 0.44
for f in range(1, 20):
    x = nut_x - scale * (1 - 2 ** (-f / 12))
    if x < -0.02: break
    box("frette", (0.0022, 0.056, 0.002), (x, 0, 0.104), nickel, bevel=0.0008)
box("sillet", (0.005, 0.056, 0.007), (nut_x + 0.003, 0, 0.105), bone, bevel=0.001)
box("tete", (0.18, 0.075, 0.018), (0.55, 0, 0.088), side, bevel=0.006)
# cordes : 3 nylon (aigus), 3 filées (graves)
for k in range(6):
    y = -0.026 + k * 0.0104
    r = [0.0005, 0.00045, 0.0004, 0.0005, 0.00042, 0.00036][k]
    L = (nut_x + 0.005) - (-0.352)
    cyl("corde", r, L, ((nut_x + 0.005 - 0.352) / 2, y, 0.1158), wound if k < 3 else nylon, rot=(0, math.pi / 2, 0), verts=8)
box("fond", (3, 2, 0.01), (0, 0, -0.005), floor)
w = bpy.context.scene.world.node_tree.nodes["Background"]; w.inputs[0].default_value = (0.09, 0.085, 0.08, 1)
area("boite", (-0.35, -0.45, 0.8), 0.9, 34, (1.0, 0.95, 0.88), target=(-0.2, 0, 0), size_y=0.3)
area("reflet", (-0.2, 0.0, 1.25), 1.4, 26, (1, 1, 1), target=(-0.2, 0, 0), size_y=0.5)
area("chaude", (-0.9, 0.3, 0.4), 0.4, 14, (1.0, 0.8, 0.6), target=(-0.25, 0, 0))
camera((-0.05, -0.62, 1.05), (-0.03, 0.0, 0.06), lens=35)
render(out, 2240, 700, samples)
