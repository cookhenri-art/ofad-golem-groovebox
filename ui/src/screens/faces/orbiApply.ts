// Groovebox — OFAD — AGPL-3.0-or-later
// 29 nov. 2026 (soir) : les valeurs qu'un préréglage de l'Orbitorium écrit, calculées sans l'interface. Le même
// calcul sert à la page Orbitorium de GOLEM et aux greffons MPC / Force (mpc/orbi_presets.cjs l'appelle à la
// construction : les valeurs de chaque préréglage sont écrites dans le greffon). Seuls les réglages de
// l'Orbitorium changent, jamais le son de l'instrument.

import { PRESET_FRAMES, STYLE_FRAMES, resolveRoles, roleAccent, type OrbPreset } from "./orbiPresets";

/** Ce qu'il faut savoir du module : ses réglages (identifiant, valeur d'origine, choix) et ses sons (batteries). */
export type OrbiModule = { params: { id: string; def: number; choices?: string[] }[]; padNames?: string[]; padKinds?: string[] };

const MEL_FIELDS = ["note", "len", "hits", "rot", "free", "vel", "prob", "dir", "mute", "solo", "gate", "grid", "acc", "var", "phrase", "motif", "amb", "mlen", "follow"];
const DRUM_FIELDS = ["len", "hits", "rot", "free", "vel", "prob", "dir", "mute", "solo", "grid", "acc", "var", "phrase", "rmotif"];
// pour un préréglage, les champs qu'il ne donne pas prennent des valeurs neutres (les réglages d'origine varient d'une
// orbite à l'autre : départ à contretemps du charley, etc.)
const NEUTRAL: Record<string, number> = { len: 2, hits: 0, rot: 0, free: 2.7, vel: 100, prob: 100, dir: 0, mute: 0, solo: 0, gate: 60, grid: 0, acc: 0, var: 0, phrase: 1, motif: 0, rmotif: 0, amb: 4, mlen: 0, follow: 1, note: 0, step: 0, shift: 0,
  play: 0, orn: 0, ornp: 25, antic: 0, fper: 0, fges: 0, fmot: 0, when: 0 };
// 1er déc. 2026 : boîte à outils d'écriture — fin de phrase, geste, motif de fin, mesures jouées (synthés et batteries)
const V7_FIELDS = ["fper", "fges", "fmot", "when"];
// 30 nov. 2026 : « Composition » (synthés) — champs des orbites et réglages communs remis au départ avec le reste
const COMPO_FIELDS = ["play", "orn", "ornp", "antic"];
const COMPO_GLOBALS = ["omvoice", "om7th", "ombass", "omform", "omborrow", "omaccf", "omacct"];

/** Valeurs réelles (réglage → valeur) qu'écrit un préréglage, dans l'ordre ; p = null : réglages d'origine. Les
    cadenas ne comptent pas ici (la page de GOLEM les applique de la même façon : tout revient, puis le préréglage). */
export function presetValues(m: OrbiModule, p: OrbPreset | null): [string, number][] {
  const out = new Map<string, number>();
  const has = (id: string) => m.params.some((q) => q.id === id);
  const def = (id: string) => m.params.find((q) => q.id === id)?.def ?? 0;
  const set = (id: string, v: number) => { if (has(id)) { out.delete(id); out.set(id, v); } };
  const mel = has("omon");
  const PX = mel ? "om" : "ob", ON = mel ? "omon" : "orbion", N = mel ? 8 : 16;
  const v3 = mel && has("om1step");
  const pads = mel ? [] : m.padNames?.length ? m.padNames : m.params.find((q) => q.id === "ob1pad")?.choices ?? [];
  const kinds = m.padKinds?.length ? m.padKinds : pads.map(() => "kick");
  const v6 = mel && has("om1play");
  const v7 = has(`${PX}1fper`);
  const fields = [...(mel ? [...MEL_FIELDS, ...(v3 ? ["step", "shift"] : []), ...(v6 ? COMPO_FIELDS : [])] : DRUM_FIELDS), ...(v7 ? V7_FIELDS : [])];
  // tout revient aux réglages d'origine, puis le préréglage. 1er déc. 2026 : la note d'une orbite revient à sa
  // place dans la gamme (centre do, 1 ré… 7 do à l'octave) : une orbite que le préréglage n'utilise pas, rallumée,
  // donne sa note de la gamme (avant : toutes au do)
  for (let k = 0; k < N; ++k) for (const f of fields) set(`${PX}${k + 1}${f}`, p && f !== "note" ? NEUTRAL[f] ?? def(`${PX}${k + 1}${f}`) : mel && f === "note" ? k : def(`${PX}${k + 1}${f}`));
  for (const gid of mel ? ["omswing", "omscale", "omoct", "omscaleonly", "omprog", "omchord", "omevol", "omevolper", ...COMPO_GLOBALS] : ["orbiswing", "orbiensvar", "orbiensphr", "orbiensscope", "orbiensfirst"]) set(gid, def(gid));
  if (!mel) {
    // l'ordre d'origine des sons, puis les rôles du préréglage
    const kick = kinds.indexOf("kick");
    const order = [Math.max(0, kick), ...pads.map((_, i) => i).filter((i) => i !== Math.max(0, kick))];
    for (let k = 0; k < N; ++k) set(`${PX}${k + 1}pad`, order[k] ?? 0);
  }
  if (p) {
    // 30 nov. 2026 : cadre « Composition » du préréglage (ou de son style) d'abord, puis ce que le préréglage donne
    const frame = mel ? PRESET_FRAMES[p.name] ?? STYLE_FRAMES[p.style] : undefined;
    const styleFrame = mel ? STYLE_FRAMES[p.style] : undefined;
    if (frame) for (const [gid, v] of Object.entries({ ...(styleFrame?.g ?? {}), ...(frame.g ?? {}) })) set(gid, v);
    for (const [gid, v] of Object.entries(p.g ?? {})) set(gid, v);
    if (mel) {
      for (let k = 0; k < N; ++k) {
        const o0 = p.o[k];
        if (!o0) { set(`${PX}${k + 1}hits`, 0); continue; }
        // les orbites autour du centre qui jouent reçoivent l'ornement et l'anticipation du cadre (le préréglage passe avant)
        const o = { ...(frame && k > 0 && (o0.hits ?? 0) > 0 ? frame.line ?? {} : {}), ...(frame?.orbs?.[k] ?? {}), ...o0 };
        const id = `${PX}${k + 1}`;
        set(`${id}note`, typeof o.v === "number" ? o.v : 0); set(`${id}hits`, o.hits ?? 0);
        if (o.len !== undefined) set(`${id}len`, o.len);
        for (const [f, val] of [["rot", o.rot], ["vel", o.vel], ["prob", o.prob], ["dir", o.dir], ["gate", o.gate], ["grid", o.grid], ["acc", o.acc], ["var", o.var], ["phrase", o.phrase],
          ["motif", o.motif], ["amb", o.amb], ["mlen", o.mlen], ["follow", o.follow], ...(v3 ? [["step", o.step], ["shift", o.shift]] : []),
          ...(v6 ? [["play", o.play], ["orn", o.orn], ["ornp", o.ornp], ["antic", o.antic]] : []),
          ...(v7 ? [["fper", o.fper], ["fges", o.fges], ["fmot", o.fmot], ["when", o.when]] : [])] as [string, number | undefined][]) if (val !== undefined) set(`${id}${f}`, val);
      }
    } else {
      const roles = resolveRoles(pads, kinds);
      const used: number[] = [];
      const list = p.o.filter((o) => typeof o.v === "string" && (roles[o.v] ?? -1) >= 0);
      list.forEach((o, k) => { if (k < N) used.push(roles[o.v as string]); });
      const rest = pads.map((_, i) => i).filter((i) => !used.includes(i));
      for (let k = 0; k < N; ++k) {
        const id = `${PX}${k + 1}`;
        const o = list[k];
        if (!o) { set(`${id}pad`, rest.shift() ?? 0); set(`${id}hits`, 0); continue; }
        set(`${id}pad`, roles[o.v as string]); set(`${id}hits`, o.hits ?? 0);
        if (o.len !== undefined) set(`${id}len`, o.len);
        for (const [f, val] of [["rot", o.rot], ["vel", o.vel], ["prob", o.prob], ["dir", o.dir], ["grid", o.grid], ["acc", o.acc ?? roleAccent(p.style, list, o)], ["var", o.var], ["phrase", o.phrase], ["rmotif", o.motif],
          ...(v7 ? [["fper", o.fper], ["fges", o.fges], ["fmot", o.fmot], ["when", o.when]] : [])] as [string, number | undefined][])
          if (val !== undefined) set(`${id}${f}`, val);
      }
    }
  }
  set(ON, 1);
  return [...out.entries()];
}

/** 30 nov. 2026 : « Init » — toutes les orbites muettes sauf le centre, un coup par temps (batterie : la grosse
    caisse ; synthé : la tonique) ; le reste au neutre (pas de grille, de motif, de variation, d'accent), variation
    d'ensemble et changement de tonalité coupés. L'Orbitorium se met en marche.
    1er déc. 2026 (Henrico) : synthé — les orbites dans l'ordre de la gamme choisie (en do majeur : centre do, 1 ré,
    2 mi, 3 fa, 4 sol, 5 la, 6 si, 7 do à l'octave ; en la mineur : la, si, do…), les accords en « Accord ouvert » ;
    la gamme, la tonique et l'octave du morceau restent. */
export function initValues(m: OrbiModule): [string, number][] {
  const out = new Map(presetValues(m, null)); // réglages d'origine (ordre des sons d'une batterie compris)
  const has = (id: string) => m.params.some((q) => q.id === id);
  const set = (id: string, v: number) => { if (has(id)) { out.delete(id); out.set(id, v); } };
  const mel = has("omon");
  const PX = mel ? "om" : "ob", N = mel ? 8 : 16;
  const v3 = mel && has("om1step");
  const v6 = mel && has("om1play");
  const v7 = has(`${PX}1fper`);
  const fields = [...(mel ? [...MEL_FIELDS, ...(v3 ? ["step", "shift"] : []), ...(v6 ? COMPO_FIELDS : [])] : DRUM_FIELDS), ...(v7 ? V7_FIELDS : [])];
  for (let k = 0; k < N; ++k)
    for (const f of fields) if (f !== "note") set(`${PX}${k + 1}${f}`, NEUTRAL[f] ?? 0);
  set(`${PX}1hits`, 1);
  set(`${PX}1len`, 2); // 1 temps
  if (mel) {
    for (let k = 0; k < N; ++k) set(`om${k + 1}note`, k);
    set("omvoice", 5); // accord ouvert (src/instruments/Orbitorium.h : voOpen)
    for (const gid of ["omscale", "omroot", "omoct"]) out.delete(gid); // la gamme du morceau reste
    for (const gid of ["omprog", "omevol", "omkeymove", "omswing"]) set(gid, 0);
  } else {
    for (const gid of ["orbiswing", "orbiensvar"]) set(gid, 0);
  }
  set(mel ? "omon" : "orbion", 1);
  return [...out.entries()];
}
