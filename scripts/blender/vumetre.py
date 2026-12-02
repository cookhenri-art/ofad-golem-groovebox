# Groovebox — OFAD — AGPL-3.0-or-later
# 2 déc. 2026 : boîtier de vumètre (cadre et vis ; la fenêtre est transparente). L'échelle et l'aiguille sont
# dessinées par l'interface par-dessus, pour bouger avec le son.
import sys, os, math
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from common import *
args = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []
out = args[0] if args else "/tmp/vu.png"
reset()
bakelite = mat("bakelite", base=(0.02, 0.02, 0.022), rough=0.3, coat=0.4)
face = bpy.data.materials.new("trou"); face.use_nodes = True
ho = face.node_tree.nodes.new("ShaderNodeHoldout")
face.node_tree.links.new(ho.outputs[0], face.node_tree.nodes["Material Output"].inputs["Surface"])
glass = mat("vitre", base=(1, 1, 1), rough=0.02)
bsdf(glass).inputs["Transmission Weight"].default_value = 1.0
screw = mat("vis", base=(0.6, 0.6, 0.62), metal=1.0, rough=0.3)
box("boitier", (0.112, 0.082, 0.02), (0, 0, 0.01), bakelite, bevel=0.008, segs=5)
box("creux", (0.094, 0.058, 0.004), (0, 0.005, 0.0205), mat("ombre", base=(0.01, 0.01, 0.01), rough=0.8), bevel=0.003)
box("cadran", (0.090, 0.054, 0.002), (0, 0.005, 0.0215), face, bevel=0.002)
cyl("vis", 0.0028, 0.002, (0, -0.031, 0.0205), screw, verts=24)
box("fente", (0.004, 0.0006, 0.001), (0, -0.031, 0.0216), bakelite)
area("haut", (-0.08, -0.08, 0.25), 0.15, 2.0, (1, 0.95, 0.9), target=(0, 0, 0))
area("reflet", (0.1, 0.1, 0.2), 0.05, 1.0, (1, 1, 1), target=(0, 0, 0))
camera((0, 0, 0.5), (0, 0, 0), ortho=0.13)
render(out, 900, 700, 48, transparent=True)
