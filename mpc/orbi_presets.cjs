// Groovebox — OFAD — AGPL-3.0-or-later
// 29 nov. 2026 (soir) : préréglages de l'Orbitorium pour un greffon MPC / Force, avec le même calcul que la page
// Orbitorium de GOLEM (ui/src/screens/faces/orbiApply.ts). Appelé par mpc/build_mpc.py.
// node orbi_presets.cjs <bundle.cjs> <catalog.json> <type> → JSON { presets: [{ name, style, vals: [[index GOLEM, valeur], …] }] }
const [bundle, catalog, key] = process.argv.slice(2);
const o = require(bundle);
const cat = require(catalog);
const m = [...cat.instruments, ...cat.effects].find((x) => x.type === key);
const out = { presets: [] };
if (m) {
  const mel = m.params.some((p) => p.id === "omon"), drum = m.params.some((p) => p.id === "orbion");
  const v2 = m.params.some((p) => p.id === (mel ? "om1grid" : "ob1grid"));
  if ((mel || drum) && v2) {
    const index = new Map(m.params.map((p, i) => [p.id, i]));
    const defs = m.params.map((q) => [q.id, q.def]);
    const circ = mel && index.has("omcircle") && o.CIRCLE_PRESETS;
    const vals = (pairs) => pairs.filter(([id]) => index.has(id)).map(([id, v]) => [index.get(id), v]);
    if (circ) {
      // 7 déc. 2026 (MPC 1.4.0) : synthés : le Cercle (comme GOLEM 1.5+) — Init = la fondamentale seule, un coup par temps,
      // puis les préréglages du cercle par rôle (même calcul que la page Orbitorium : circlePresetValues)
      out.presets.push({ name: "Init", style: "", bpm: 0, vals: vals(o.circlePresetValues({ name: "", style: "", role: "Basse", bpm: 120, tip: "", root: 0, oct: 3, scale: 0, f: { len: 2, hits: 1, life: "AAAAAAAA" }, r: {} }, defs)) });
      for (const p of o.CIRCLE_PRESETS)
        out.presets.push({ name: p.name, style: p.style, bpm: p.bpm, vals: vals(o.circlePresetValues(p, defs)) });
    } else {
      // 1er déc. 2026 : « Init » en tête (comme dans GOLEM : orbites muettes sauf le centre, un coup par temps)
      out.presets.push({ name: "Init", style: "", bpm: 0, vals: o.initValues(m).map(([id, v]) => [index.get(id), v]) });
      for (const p of mel ? o.MEL_PRESETS : o.DRUM_PRESETS)
        out.presets.push({ name: p.name, style: p.style, bpm: p.bpm, vals: o.presetValues(m, p).map(([id, v]) => [index.get(id), v]) });
    }
  }
}
process.stdout.write(JSON.stringify(out));
