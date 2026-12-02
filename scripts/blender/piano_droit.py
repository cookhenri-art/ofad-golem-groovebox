# Groovebox — OFAD — AGPL-3.0-or-later
# 2 déc. 2026 : rendu 3D du piano droit feutré (panneau avant ouvert : marteaux, bande de feutre, cordes).
import sys, os, math
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from common import *

args = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []
out = args[0] if args else "/tmp/droit.png"
samples = int(args[1]) if len(args) > 1 else 48
reset()

walnut = wood_mat("noyer", light=(0.30, 0.15, 0.07), dark=(0.10, 0.045, 0.02), scale=34, stretch=12, distortion=2.5, rough=0.32, coat=0.7, bump=0.03)
ivory = mat("ivoire", base=(0.88, 0.85, 0.77), rough=0.32, sss=0.05)
ebony = mat("ebene", base=(0.015, 0.014, 0.014), rough=0.25, coat=0.6)
felt = mat("feutre-marteau", base=(0.90, 0.87, 0.80), rough=0.95, sheen=0.6)
felt_strip = mat("bande-feutre", base=(0.30, 0.34, 0.26), rough=0.98, sheen=0.7)
maple = wood_mat("erable", light=(0.85, 0.70, 0.48), dark=(0.70, 0.54, 0.34), scale=40, stretch=6, rough=0.5)
steel = mat("acier", base=(0.85, 0.86, 0.88), metal=1.0, rough=0.2)
copper = mat("cuivre", base=(0.80, 0.45, 0.25), metal=1.0, rough=0.3)
gold = mat("fonte-doree", base=(0.80, 0.55, 0.22), metal=1.0, rough=0.4)
red = mat("feutre-rouge", base=(0.18, 0.015, 0.02), rough=0.95, sheen=0.5)
X0, X1 = -0.66, 0.66
# meuble
box("dos", (1.5, 0.02, 0.9), (0, 0.18, 0.45), walnut)
box("joue-g", (0.05, 0.4, 0.9), (X0 - 0.05, 0.0, 0.45), walnut, bevel=0.01)
box("joue-d", (0.05, 0.4, 0.9), (X1 + 0.05, 0.0, 0.45), walnut, bevel=0.01)
box("dessus", (1.5, 0.42, 0.03), (0, 0.0, 0.92), walnut, bevel=0.008)
# cadre doré et cordes (en biais pour les graves)
box("cadre", (1.32, 0.01, 0.78), (0, 0.16, 0.48), gold, bevel=0.01)
for k in range(88):
    u = k / 87; x = X0 + 0.04 + (X1 - X0 - 0.08) * u
    n = 1 if k < 12 else 2 if k < 30 else 3
    for s in range(n):
        xx = x + (s - (n - 1) / 2) * 0.004
        cyl("corde", 0.0022 if k < 12 else 0.0009, 0.74, (xx, 0.14, 0.50), copper if k < 12 else steel, rot=(0, 0.12 if k < 12 else 0.0, 0), verts=8)
# bande de feutre devant les cordes, puis marteaux
box("feutre", (1.30, 0.004, 0.06), (0, 0.115, 0.36), felt_strip)
for k in range(88):
    u = k / 87; x = X0 + 0.04 + (X1 - X0 - 0.08) * u
    box("manche", (0.004, 0.06, 0.004), (x, 0.08, 0.33), maple)
    box("tete", (0.011, 0.022, 0.034), (x, 0.095, 0.36), felt, bevel=0.005)
    box("sous-feutre", (0.0115, 0.012, 0.034), (x, 0.107, 0.36), red, bevel=0.003)
box("barre", (1.30, 0.03, 0.03), (0, 0.06, 0.29), maple, bevel=0.004)
# clavier
box("listel", (1.42, 0.03, 0.05), (0, -0.04, 0.215), walnut, bevel=0.006)
nw = 52; kw = (X1 - X0) / nw
for i in range(nw):
    box("blanche", (kw - 0.0015, 0.15, 0.022), (X0 + (i + 0.5) * kw, -0.13, 0.20), ivory, bevel=0.0015)
seq = [1, 0, 1, 1, 0, 1, 1]
for i in range(nw - 1):
    if seq[i % 7]:
        box("noire", (kw * 0.55, 0.095, 0.02), (X0 + (i + 1) * kw, -0.10, 0.22), ebony, bevel=0.002)
box("sol", (4, 4, 0.01), (0, 0, 0.0), mat("sol", base=(0.03, 0.025, 0.02), rough=0.9))
w = bpy.context.scene.world.node_tree.nodes["Background"]; w.inputs[0].default_value = (0.05, 0.045, 0.04, 1)
area("lampe", (-0.6, -0.9, 1.4), 0.8, 90, (1.0, 0.86, 0.66), target=(0, 0.1, 0.4))
area("douce", (0.8, -1.2, 0.9), 1.4, 50, (0.95, 0.95, 1.0), target=(0, 0.1, 0.4))
camera((0.0, -2.0, 1.05), (0.0, 0.05, 0.40), lens=34)
render(out, 2240, 700, samples)
