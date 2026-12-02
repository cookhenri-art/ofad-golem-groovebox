# Groovebox — OFAD — AGPL-3.0-or-later
# 2 déc. 2026 : rendu 3D du piano de concert (couvercle ouvert, vu de la place du pianiste).
# blender --background --python piano_concert.py -- <sortie.png> [échantillons]
import sys, os, math, random
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from common import *

out = sys.argv[sys.argv.index("--") + 1] if "--" in sys.argv else "/tmp/piano.png"
samples = int(sys.argv[sys.argv.index("--") + 2]) if "--" in sys.argv and len(sys.argv) > sys.argv.index("--") + 2 else 48
reset()
random.seed(3)

lacquer = mat("laque", base=(0.006, 0.006, 0.007), rough=0.18, coat=1.0, coat_rough=0.02)
ivory = mat("ivoire", base=(0.88, 0.85, 0.77), rough=0.32, sss=0.05)
ebony = mat("ebene", base=(0.015, 0.014, 0.014), rough=0.25, coat=0.6)
steel = mat("acier", base=(0.85, 0.86, 0.88), metal=1.0, rough=0.18)
copper = mat("cuivre", base=(0.80, 0.45, 0.25), metal=1.0, rough=0.28)
pin = mat("cheville", base=(0.75, 0.76, 0.78), metal=1.0, rough=0.25)
felt_black = mat("feutre-noir", base=(0.02, 0.02, 0.02), rough=0.95, sheen=0.4)
felt_red = mat("feutre-rouge", base=(0.16, 0.012, 0.015), rough=0.95, sheen=0.5)
gold = mat("fonte-doree", base=(0.86, 0.56, 0.20), metal=1.0, rough=0.32)
# grain de la peinture dorée (fonte martelée)
nz = node(gold, "ShaderNodeTexNoise"); nz.inputs["Scale"].default_value = 260; nz.inputs["Detail"].default_value = 8
bp = node(gold, "ShaderNodeBump"); bp.inputs["Strength"].default_value = 0.35
link(gold, nz.outputs["Fac"], bp.inputs["Height"]); link(gold, bp.outputs["Normal"], bsdf(gold).inputs["Normal"])
spruce = wood_mat("epicea", light=(0.86, 0.68, 0.42), dark=(0.62, 0.42, 0.22), scale=60, stretch=0.08, distortion=1.5, rough=0.5, axis="Y", bump=0.05)
bridge_wood = wood_mat("chevalet", light=(0.45, 0.25, 0.10), dark=(0.20, 0.09, 0.03), scale=12, stretch=6, rough=0.4)

X0, X1 = -0.72, 0.72
def yend(u):  # bout des cordes (bass long, aigus courts)
    return 1.55 - 1.05 * (u ** 0.85)

# caisse : fond et éclisse en laque
box("fond", (1.7, 1.9, 0.02), (0, 0.75, -0.06), lacquer)
# éclisse : segments le long de la courbe, côté droit, et côté gauche droit

box("eclisse-g", (0.07, 1.65, 0.16), (X0 - 0.05, 0.80, 0.02), lacquer, bevel=0.01)

# table d'harmonie
box("table", (1.44, 1.55, 0.01), (0, 0.85, -0.04), spruce)
# chevalet (courbe)
for u0 in [i / 24 for i in range(24)]:
    u1 = u0 + 1 / 24
    ax, ay = X0 + (X1 - X0) * u0, yend(u0) - 0.12; bx, by = X0 + (X1 - X0) * u1, yend(u1) - 0.12
    L = math.hypot(bx - ax, by - ay)
    o = box("chevalet", (L + 0.004, 0.03, 0.025), ((ax + bx) / 2, (ay + by) / 2, -0.022), bridge_wood, bevel=0.004)
    o.rotation_euler[2] = math.atan2(by - ay, bx - ax)

# cadre en fonte : avant (chevilles) et zone du fond avec des ouvertures
front = box("cadre-avant", (1.44, 0.17, 0.02), (0, 0.13, 0.0), gold, bevel=0.006)
def strip(name, us, lo, hi, z, thick, material):
    """Bande courbe le long du bout des cordes (lo / hi : décalages en y depuis yend)."""
    import bmesh
    me = bpy.data.meshes.new(name); bm = bmesh.new()
    top = [bm.verts.new((X0 + (X1 - X0) * u, yend(u) + lo, z)) for u in us]
    bot = [bm.verts.new((X0 + (X1 - X0) * u, yend(u) + hi, z)) for u in us]
    for i in range(len(us) - 1):
        bm.faces.new((top[i], top[i + 1], bot[i + 1], bot[i]))
    bm.normal_update()
    for f in bm.faces:
        if f.normal.z < 0: f.normal_flip()
    bm.to_mesh(me); o = bpy.data.objects.new(name, me); bpy.context.collection.objects.link(o)
    sol = o.modifiers.new("e", "SOLIDIFY"); sol.thickness = thick
    bv = o.modifiers.new("b", "BEVEL"); bv.width = 0.005; bv.segments = 3
    o.data.materials.append(material)
    for poly in me.polygons: poly.use_smooth = True
    return o
US = [i / 80 for i in range(81)]
strip("cadre-fond", US, -0.05, 0.10, 0.012, 0.022, gold)
# traverses du cadre (barres en biais) avec leurs « jours »
for k, (u, ang) in enumerate([(0.10, 0.10), (0.33, 0.20), (0.55, 0.32), (0.78, 0.45)]):
    x = X0 + (X1 - X0) * u; L = yend(u) - 0.25
    box("traverse", (0.045, L, 0.03), (x, 0.22 + L / 2, 0.0), gold, bevel=0.01)
strip("eclisse", US, 0.10, 0.17, 0.10, 0.16, lacquer)
box("eclisse-d", (0.07, 0.6, 0.16), (X1 + 0.06, 0.22, 0.02), lacquer, bevel=0.01)
box("cadre-gauche", (0.06, 1.45, 0.02), (X0 + 0.02, 0.85, 0.0), gold, bevel=0.006)

# chevilles d'accord : 2 à 3 rangées
for k in range(88 * 2):
    u = k / (88 * 2 - 1)
    x = X0 + 0.03 + (X1 - X0 - 0.06) * u
    y = 0.09 + 0.03 * (k % 3)
    cyl("cheville", 0.0035, 0.03, (x, y, 0.02), pin, verts=10)

# cordes
idx = 0
for k in range(88):
    u = k / 87
    n = 1 if k < 12 else 2 if k < 30 else 3
    xc = X0 + 0.04 + (X1 - X0 - 0.08) * (u ** 0.95)
    for s in range(n):
        x = xc + (s - (n - 1) / 2) * 0.0045
        y0, y1 = 0.10, yend(u) + 0.02
        r = 0.0024 if k < 12 else 0.0011 if k < 30 else 0.0008
        cyl("corde", r, y1 - y0, (x, (y0 + y1) / 2, 0.028), copper if k < 12 else steel, rot=(math.pi / 2, 0, 0), verts=8)

# étouffoirs : blocs noirs sur feutre (jusqu'au deux tiers du clavier)
for k in range(66):
    u = k / 87
    xc = X0 + 0.04 + (X1 - X0 - 0.08) * (u ** 0.95)
    box("etouffoir", (0.012, 0.035, 0.022), (xc, 0.27, 0.045), ebony, bevel=0.002)
    box("feutre", (0.012, 0.03, 0.008), (xc, 0.27, 0.031), felt_black)
box("feutre-rouge", (1.44, 0.01, 0.006), (0, 0.205, 0.03), felt_red)

# bloc du clavier : listel et touches
box("listel", (1.62, 0.06, 0.10), (0, 0.01, 0.0), lacquer, bevel=0.008)
nw = 52; kw = (X1 - X0) / nw
for i in range(nw):
    x = X0 + (i + 0.5) * kw
    box("blanche", (kw - 0.0015, 0.15, 0.022), (x, -0.11, -0.02), ivory, bevel=0.0015)
seq = [1, 0, 1, 1, 0, 1, 1]
for i in range(nw - 1):
    if seq[i % 7]:
        x = X0 + (i + 1) * kw
        box("noire", (kw * 0.55, 0.095, 0.02), (x, -0.08, 0.0), ebony, bevel=0.002)
box("joue-g", (0.08, 0.2, 0.07), (X0 - 0.06, -0.1, -0.01), lacquer, bevel=0.01)
box("joue-d", (0.08, 0.2, 0.07), (X1 + 0.06, -0.1, -0.01), lacquer, bevel=0.01)

# lumières : grande boîte douce au-dessus, lumière chaude de côté, reflet pour la laque
area("haut", (-0.4, 0.4, 2.2), 1.6, 120, (1.0, 0.97, 0.92), target=(0, 0.6, 0), size_y=0.8)
area("cote", (1.8, 0.3, 0.9), 0.8, 60, (1.0, 0.85, 0.65), target=(0, 0.5, 0))
area("reflet", (-1.2, -1.2, 1.2), 1.0, 70, (0.85, 0.9, 1.0), target=(0, 0, 0))
camera((0.0, -1.05, 1.5), (0.0, 0.30, -0.05), lens=29)
render(out, 2240, 700, samples)
