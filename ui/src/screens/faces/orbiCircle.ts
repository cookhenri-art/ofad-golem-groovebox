// Groovebox — OFAD — AGPL-3.0-or-later
// 2 déc. 2026 (soir, décidé avec Henrico) : le CERCLE de l'Orbitorium mélodique — la fondamentale et ses sept écarts.
// Recopie à l'identique du moteur (circleNotes, src/instruments/Orbitorium.h) pour l'écran et « Imprimer » ; puis les
// préréglages par style (le même système pour tous les instruments : seuls les préréglages changent).

import { chordOff, degreeSemis, tourHits, type Ctx, type Hit, type Orb } from "./orbiCore";

export const RING_NAMES = ["Fondamentale", "2de", "3ce", "4te", "5te", "6te", "7e", "Octave"];
export const RING_SHORT = ["F", "2", "3", "4", "5", "6", "7", "8"];
export const CA = { all: 0, first: 1, last: 2, everyOther: 3, strong: 4 } as const;
export const CF = { note: 0, repeat: 1, riseShort: 2, arp: 3, fall: 4, brod: 5, trill: 6, octBounce: 7, appog: 8, doubled: 9 } as const;
export const CB = { higher: 0, octave: 1, invert: 2, triplet: 3, doubled: 4, glide: 5, firstUp: 6 } as const;
export const CR = { same: 0, first: 1, last: 2, both: 3 } as const;
export const CP_COUNTER = 7;
const PLACE_Q = [0, 1 / 16, 0.125, 1 / 6, 0.25, 1 / 3, 0.5, 0, -0.125, -0.25];
const VAL_Q = [0.5, 0.25, 1 / 6, 0.125, 0.0625];
export const LIFE_Q = [4, 8, 2];
export const CIRC_FIELDS = ["moth", "ans", "place", "fig", "val", "glide", "varb", "acc", "l1", "l2", "l3", "l4", "l5", "l6", "l7", "l8"];

export type CircleSet = {
  on: boolean; ret: number; cycQ: number;
  mother: number[]; ans: number[]; place: number[]; fig: number[]; val: number[]; varb: number[]; glide: boolean[]; acc: boolean[];
  life: number[][]; vel: number[];
};

/** Les réglages du cercle lus par get (valeurs réelles). */
export function readCircle(get: (id: string) => number, has: (id: string) => boolean): CircleSet {
  const r = (id: string) => Math.round(get(id));
  const s: CircleSet = { on: has("omcircle") && get("omcircle") > 0.5, ret: r("omret"), cycQ: LIFE_Q[r("omlife")] ?? 4,
    mother: [], ans: [], place: [], fig: [], val: [], varb: [], glide: [], acc: [], life: [], vel: [] };
  for (let k = 0; k < 8; ++k) {
    const id = `om${k + 1}c`;
    s.mother.push(r(`${id}moth`)); s.ans.push(r(`${id}ans`)); s.place.push(r(`${id}place`)); s.fig.push(r(`${id}fig`)); s.val.push(r(`${id}val`));
    s.glide.push(get(`${id}glide`) > 0.5); s.varb.push(r(`${id}varb`)); s.acc.push(get(`${id}acc`) > 0.5);
    s.life.push(Array.from({ length: 8 }, (_, i) => r(`${id}l${i + 1}`)));
    s.vel.push(Math.min(1, Math.max(0, get(`om${k + 1}vel`) / 100)));
  }
  return s;
}

/** Case de vie effective : jamais deux B côte à côte (la seconde joue A). */
export function circCell(s: CircleSet, k: number, cyc: number): number {
  const i = ((cyc % 8) + 8) % 8;
  const v = s.life[k][i];
  if (v === 2 && s.life[k][(i + 7) % 8] === 2) return 1;
  return v;
}
export const circInterval = (k: number, n: number) => (k >= 7 ? n : Math.min(k, n));

/** Les degrés d'une figure (depuis la note de l'anneau, d = son écart) ; step : valeur en noires (peut changer). */
export function circFigure(fig: number, vb: number, d: number, n: number): { off: number[]; step: number; stepSet?: number } {
  const c1 = chordOff(1, n), c2 = chordOff(2, n);
  const chordAbove = (from: number) => {
    for (let o = 0; o < 4; ++o) for (const t of [0, c1, c2]) if (t + o * n > from) return t + o * n;
    return from + n;
  };
  let off: number[];
  let cap = Infinity, set = 0;
  switch (fig) {
    case CF.repeat: off = [0, 0, 0]; break;
    case CF.riseShort: off = [0, 1, 2]; break;
    case CF.arp: { const a = chordAbove(d), b = chordAbove(a); off = [0, a - d, b - d]; break; }
    case CF.fall: off = [0, -1, -2]; break;
    case CF.brod: off = [0, 1, 0]; break;
    case CF.trill: off = [0, 1, 0, 1]; break;
    case CF.octBounce: off = [0, n, 0]; break;
    case CF.appog: off = [1, 0]; break;
    case CF.doubled: off = [0, 0]; cap = 0.0625; break;
    default: off = [0]; break;
  }
  let mul = 1;
  if (vb >= 0) {
    const m = off.length;
    switch (vb) {
      case CB.higher: off[m - 1] = chordAbove(d + off[m - 1]) - d; break;
      case CB.octave: off = off.map((x) => x + n); break;
      case CB.invert: off = off.map((x) => -x); break;
      case CB.triplet: while (off.length < 3) off.push(off[off.length - 1]); set = 1 / 6; break;
      case CB.doubled: off = off.slice(0, 4).flatMap((x) => [x, x]); mul = 0.5; break;
      case CB.firstUp: off[0] += 1; break;
      default: break;
    }
  }
  return { off, step: cap, stepSet: set ? set : undefined, ...(mul !== 1 ? { mul } : {}) } as { off: number[]; step: number; stepSet?: number };
}

const circAdd = (x: Ctx, value: number, d: number) => (x.scaleOnly ? value + d : value + degreeSemis(x.scale, d));

/** Toutes les notes du cercle dont la mère frappe pendant le cycle de vie cyc (comme le moteur) : emit (k, hit). */
export function circleNotes(f: Orb, x: Ctx, s: CircleSet, cyc: number, emit: (k: number, h: Hit) => void) {
  if (cyc < 0 || f.lq <= 0 || f.hits <= 0) return;
  const cq = s.cycQ, t0 = cyc * cq, t1 = t0 + cq;
  const n = Math.max(1, x.scaleSize);
  type Ev = { t: number; vel: number; value: number; gs: number; len: number; alt: number; kind: number };
  const ev: Ev[] = [];
  const L = f.lq;
  for (let c = Math.max(0, Math.floor((t0 - 1) / L)); c <= Math.floor((t1 + cq) / L) && ev.length < 160; ++c)
    tourHits(f, x, c, (h) => {
      if (ev.length >= 160 || h.t < t0 - 1e-9 || h.t >= t1 + cq - 1e-9) return;
      ev.push({ t: h.t, vel: h.vel, value: h.value, gs: h.gapSec, len: h.len ?? 1, alt: h.alt ?? 0, kind: h.kind ?? 0 });
    });
  // tri stable (comme le tri par insertion du moteur)
  for (let i = 1; i < ev.length; ++i) { const e = ev[i]; let j = i - 1; while (j >= 0 && e.t < ev[j].t) { ev[j + 1] = ev[j]; --j; } ev[j + 1] = e; }
  const idx: number[] = [];
  let nextT = t1 + cq;
  for (let i = 0; i < ev.length; ++i) {
    if (ev[i].kind !== 0) continue;
    if (ev[i].t < t1 - 1e-9) { if (idx.length < 64) idx.push(i); }
    else { nextT = ev[i].t; break; }
  }
  const ni = idx.length;
  const starts: number[] = [];
  const room = (t: number) => starts.filter((q) => Math.abs(q - t) < 1 / 48).length < 3;
  const note = (k: number, t: number, vel: number, value: number, gsQ: number, len: number, alt: number, j: number) => {
    if (!room(t)) return false;
    if (starts.length < 256) starts.push(t);
    emit(k, { t, vel: Math.min(1, Math.max(0.02, vel)), value, gapSec: Math.max(1 / 64, gsQ) / x.qps, j, len, alt, kind: 0, ci: 0 });
    return true;
  };
  const figure = (k: number, t: number, base: number, d: number, cell: number, until: number, vel: number, alt: number, jBase: number, last?: { t: number }) => {
    let stepQ = VAL_Q[Math.max(0, Math.min(4, s.val[k]))];
    const fr = circFigure(s.fig[k], cell === 2 ? s.varb[k] : -1, d, n) as { off: number[]; step: number; stepSet?: number; mul?: number };
    stepQ = Math.min(stepQ, fr.step);
    if (fr.stepSet) stepQ = fr.stepSet;
    if (fr.mul) stepQ *= fr.mul;
    const m = fr.off.length;
    const glide = s.glide[k] || (cell === 2 && s.varb[k] === CB.glide);
    let any = false, cnt = 0;
    for (let i = 0; i < m; ++i) if (i === 0 || t + i * stepQ < until - 1e-9) cnt = i + 1;
    for (let i = 0; i < cnt; ++i) {
      const tt = t + i * stepQ;
      const lastN = i === cnt - 1;
      const gsQ = lastN ? Math.min(4, Math.max(stepQ, until - tt)) : stepQ;
      let len = glide && !lastN ? -1.15 : 1;
      let v = vel * (i === 0 ? 1 : 0.85);
      if (s.acc[k] && i === 0) { v = Math.min(1, v * 1.2 + 0.15); if (len > 0) len *= 1.25; }
      if (note(k, tt, v, circAdd(x, base, d + fr.off[i]), gsQ, len, alt, jBase + i)) { any = true; if (last) last.t = tt; }
    }
    return any;
  };
  type Anchor = { t: number; base: number; alt: number; vel: number };
  const anc: Anchor[][] = Array.from({ length: 8 }, () => []);
  {
    const cell = circCell(s, 0, cyc);
    for (let q = 0; q < ni; ++q) {
      const e = ev[idx[q]];
      anc[0].push({ t: e.t, base: e.value, alt: e.alt, vel: e.vel });
      if (cell === 0) continue;
      let value = e.value;
      if ((s.ret === CR.first || s.ret === CR.both) && q === 0 && (cyc & 1) !== 0) value = circAdd(x, value, chordOff(1, n));
      if ((s.ret === CR.last || s.ret === CR.both) && q === ni - 1 && ni > 1 && (cyc & 1) === 0) value = circAdd(x, value, chordOff(2, n));
      const until = q + 1 < ni ? ev[idx[q + 1]].t : nextT;
      if (s.fig[0] === CF.note && cell === 1 && !s.acc[0] && !s.glide[0]) note(0, e.t, e.vel, value, e.gs * x.qps, e.len, e.alt, q);
      else figure(0, e.t, value, 0, cell, until, e.vel, e.alt, q * 8);
    }
    if (cell !== 0)
      for (let i = 0; i < ev.length; ++i)
        if (ev[i].kind !== 0 && ev[i].t >= t0 - 1e-9 && ev[i].t < t1 - 1e-9) note(0, ev[i].t, ev[i].vel, ev[i].value, ev[i].gs * x.qps, ev[i].len, ev[i].alt, 500 + i);
  }
  for (let k = 1; k < 8; ++k) {
    const cell = circCell(s, k, cyc);
    if (cell === 0) continue;
    const mo = s.mother[k] < k ? Math.max(0, s.mother[k]) : 0;
    const list = anc[mo], cntM = list.length;
    const d = circInterval(k, n);
    for (let q = 0; q < cntM; ++q) {
      const a = list[q];
      let take = true;
      switch (s.ans[k]) {
        case CA.first: take = q === 0; break;
        case CA.last: take = q === cntM - 1; break;
        case CA.everyOther: take = (q & 1) === 0; break;
        case CA.strong: take = Math.abs(a.t - Math.round(a.t)) < 1e-6; break;
        default: break;
      }
      if (!take) continue;
      const nextMother = q + 1 < cntM ? list[q + 1].t : mo === 0 ? nextT : t1;
      let t = a.t;
      if (s.place[k] === CP_COUNTER) t += 0.5 * (nextMother - a.t);
      else t += PLACE_Q[Math.max(0, Math.min(9, s.place[k]))];
      if (t < t0 - 1 || t >= nextMother - 1e-9) continue;
      const last = { t };
      const vel = s.vel[k] * Math.min(1, Math.max(0.6, a.vel / Math.max(0.05, s.vel[0])));
      if (figure(k, t, a.base, d, cell, nextMother, vel, a.alt, k * 1000 + q * 8, last) && anc[k].length < 64)
        anc[k].push({ t: last.t, base: a.base, alt: a.alt, vel: a.vel });
    }
  }
}

/** Les notes du cercle entre q0 et q1 (en noires) : [k, hit]. */
export function circleSpan(f: Orb, x: Ctx, s: CircleSet, q0: number, q1: number): [number, Hit][] {
  const out: [number, Hit][] = [];
  const y0 = Math.max(0, Math.floor((q0 - 2) / s.cycQ)), y1 = Math.floor((q1 + 0.5) / s.cycQ);
  for (let y = y0; y <= y1 && y - y0 < 512; ++y) circleNotes(f, x, s, y, (k, h) => { if (h.t >= q0 - 1e-9 && h.t < q1 - 1e-9) out.push([k, h]); });
  return out;
}

//----------------------------------------------------------------------------------------------------------------
// Préréglages du cercle (compétence ecriture-melodique-orbitorium : fiches par style ; jamais une mélodie existante)

/** Une note du cercle : ce qu'on ne donne pas reste au neutre (muette, note simple, après une double). life : 8 cases
    « ·AB ». */
export type CNote = { life: string; moth?: number; ans?: number; place?: number; fig?: number; val?: number; glide?: boolean; varb?: number; acc?: boolean; vel?: number; gate?: number };
/** Fondamentale : rythme d'orbite (cycle, coups, départ en %, grille) en plus. */
export type CFund = CNote & { len: number; hits: number; rot?: number; grid?: number; accent?: number };
export type CirclePreset = { name: string; style: string; bpm: number; tip: string; g?: Record<string, number>; f: CFund; r: Partial<Record<1 | 2 | 3 | 4 | 5 | 6 | 7, CNote>> };

// raccourcis : placements, valeurs
const P = { with: 0, q64: 1, t32: 2, tri16: 3, d16: 4, tri8: 5, e8: 6, off: 7, b32: 8, b16: 9 } as const;
const V = { e8: 0, d16: 1, tri16: 2, t32: 3, q64: 4 } as const;
// gammes (même ordre que le moteur) ; longueurs de cycle : 2 = 1 temps, 3 = 2 temps, 5 = 1 mesure, 9 = 2 mesures
const SC = { major: 0, minor: 1, harmMinor: 2, dorian: 3, phrygian: 4, phrygDom: 7, pentaMin: 9 } as const;
// progressions (indices du moteur) : 0 aucune, 1 i–VI–III–VII…
export const CIRCLE_PRESETS: CirclePreset[] = [
  // Techno
  { name: "Acid techno — octave glissée", style: "Techno", bpm: 132, tip: "Fondamentale en doubles ; l'octave glissée et accentuée sur le dernier coup, une mesure sur deux, en triolet à la 8e ; la ♭3 répétée revient de temps en temps",
    g: { omscale: SC.minor, omprog: 0 },
    f: { len: 2, hits: 4, grid: 2, life: "AAAAAAAA", gate: 45, accent: 7 },
    r: { 7: { life: "·A·A·A·B", ans: CA.last, place: P.with, glide: true, acc: true, varb: CB.triplet, vel: 90 }, 2: { life: "···A···A", ans: CA.first, place: P.d16, fig: CF.repeat, val: V.t32, vel: 70 } } },
  { name: "Techno hypnotique — quinte", style: "Techno", bpm: 130, tip: "Une note sur un rythme 5 sur 16 ; la quinte avec, à l'octave toutes les 8 mesures",
    g: { omscale: SC.dorian, omprog: 0 },
    f: { len: 5, hits: 5, grid: 2, life: "AAAAAAAA", gate: 35 },
    r: { 4: { life: "·A·A·A·B", ans: CA.everyOther, place: P.with, varb: CB.octave, vel: 70 } } },
  { name: "Techno mélodique — arpège sombre", style: "Techno", bpm: 124, tip: "Fondamentale en croches qui suit i–VI–III–VII ; la 3ce part en arpège 3-5-8 sur le premier temps, la variante monte plus haut",
    g: { omscale: SC.minor, omprog: 1, omchord: 1 },
    f: { len: 2, hits: 2, grid: 1, life: "AAAAAAAA", gate: 70 },
    r: { 2: { life: "AAAB AAAB".replace(/ /g, ""), ans: CA.first, place: P.d16, fig: CF.arp, val: V.d16, varb: CB.higher, vel: 75 } } },
  // Trance
  { name: "Lead trance — question / réponse", style: "Trance", bpm: 138, tip: "Fondamentale en 3-3-2 ; la 3ce juste après chaque coup, la 5te en montée courte, la 4te en appoggiature sur le dernier ; la dernière note change d'une mesure à l'autre",
    g: { omscale: SC.harmMinor, omprog: 1, omchord: 1, omret: CR.last },
    f: { len: 3, hits: 3, grid: 2, life: "AAAAAAAA", gate: 60 },
    r: { 2: { life: "AAAAAAAA", ans: CA.strong, place: P.t32, vel: 80 },
         4: { life: "·A·B·A·B", ans: CA.first, place: P.e8, fig: CF.riseShort, val: V.d16, varb: CB.higher, vel: 75 },
         3: { life: "·A···A··", ans: CA.last, place: P.d16, fig: CF.appog, val: V.d16, vel: 65 } } },
  { name: "Arpège uplifting", style: "Trance", bpm: 138, tip: "La 3ce, la 5te et l'octave chaînées en doubles (1-3-5-8) ; une montée rapide en quadruples toutes les 4 mesures",
    g: { omscale: SC.harmMinor, omprog: 1, omchord: 1 },
    f: { len: 2, hits: 1, life: "AAAAAAAA", gate: 50 },
    r: { 2: { life: "AAAAAAAA", place: P.d16, vel: 75 }, 4: { life: "AAAAAAAA", moth: 2, place: P.d16, vel: 72 }, 7: { life: "AAABAAAB", moth: 4, place: P.d16, varb: CB.octave, vel: 70 },
         5: { life: "···A···A", ans: CA.last, place: P.e8, fig: CF.riseShort, val: V.q64, vel: 60 } } },
  // Psytrance
  { name: "Basse psy roulante", style: "Psytrance", bpm: 145, tip: "K b b b sur la tonique, accents psy ; la tonique répétée en quadruples de temps en temps, la ♭2 au contretemps en fin de phrase",
    g: { omscale: SC.phrygian, omprog: 0 },
    f: { len: 2, hits: 3, rot: 25, grid: 2, life: "AAAAAAAA", gate: 40, accent: 7 },
    r: { 1: { life: "·······B", ans: CA.last, place: P.with, varb: CB.glide, vel: 70 }, 7: { life: "···A···A", ans: CA.first, place: P.with, fig: CF.repeat, val: V.q64, vel: 60 } } },
  { name: "Lead psy — phrygien", style: "Psytrance", bpm: 145, tip: "La ♭2 répond un coup sur deux, l'octave rebondit en triples ; la première note change d'une mesure à l'autre",
    g: { omscale: SC.phrygDom, omprog: 0, omret: CR.first },
    f: { len: 2, hits: 4, grid: 2, life: "AAAAAAAA", gate: 45 },
    r: { 1: { life: "AAAAAAAA", ans: CA.everyOther, place: P.d16, vel: 70 }, 7: { life: "A·A·A·AB", ans: CA.first, place: P.e8, fig: CF.octBounce, val: V.t32, varb: CB.invert, vel: 75 } } },
  { name: "Goa 1-8-5-8", style: "Psytrance", bpm: 146, tip: "L'octave, la 5te et l'octave chaînées après la fondamentale ; la 7e brode en triolet",
    g: { omscale: SC.phrygian, omprog: 0 },
    f: { len: 2, hits: 1, life: "AAAAAAAA", gate: 45 },
    r: { 7: { life: "AAAAAAAA", place: P.d16, vel: 75 }, 4: { life: "AAAAAAAA", moth: 7, place: P.d16, vel: 70 }, 6: { life: "·A·A·A·B", ans: CA.first, place: P.tri8, fig: CF.brod, val: V.tri16, vel: 60 } } },
  // Hardcore / free party
  { name: "Mainstream hardcore — chant", style: "Hardcore", bpm: 172, tip: "Croches offbeat ; la 3ce sur les temps forts, la 5te en arpège en triolet sur le dernier, la 7e en appoggiature ; première et dernière note qui changent",
    g: { omscale: SC.harmMinor, omprog: 1, omchord: 1, omret: CR.both },
    f: { len: 2, hits: 1, rot: 50, life: "AAAAAAAA", gate: 70 },
    r: { 2: { life: "AAAAAAAA", ans: CA.first, place: P.with, vel: 75 }, 4: { life: "·A·A·A·B", ans: CA.last, place: P.d16, fig: CF.arp, val: V.tri16, varb: CB.invert, vel: 75 },
         6: { life: "···A···A", ans: CA.last, place: P.b16, fig: CF.appog, val: V.d16, vel: 60 } } },
  { name: "Hardtek — octave au contretemps", style: "Free party", bpm: 175, tip: "Basse offbeat ; l'octave au contretemps, la ♭7 en variante",
    g: { omscale: SC.minor, omprog: 0 },
    f: { len: 2, hits: 1, rot: 50, life: "AAAAAAAA", gate: 50 },
    r: { 7: { life: "·A·A·A·B", place: P.off, varb: CB.higher, vel: 70 } } },
  { name: "Tribe acid", style: "Free party", bpm: 178, tip: "Roulante ; l'octave glissée accentuée, la ♭3 qui rebondit",
    g: { omscale: SC.minor, omprog: 0 },
    f: { len: 2, hits: 3, rot: 25, grid: 2, life: "AAAAAAAA", gate: 40 },
    r: { 7: { life: "A·A·A·AB", ans: CA.last, place: P.with, glide: true, acc: true, varb: CB.triplet, vel: 80 }, 2: { life: "·A···A·B", ans: CA.first, place: P.d16, fig: CF.octBounce, val: V.d16, vel: 60 } } },
  // House, drum & bass
  { name: "Deep house — stab m7", style: "Libre", bpm: 122, tip: "Basse ronde ; 3ce, 5te et 7e plaquées avec, sur les temps forts ; la 9e (2de à l'octave) en appoggiature de temps en temps",
    g: { omscale: SC.dorian, omprog: 0, om7th: 1 },
    f: { len: 5, hits: 3, grid: 2, life: "AAAAAAAA", gate: 70 },
    r: { 2: { life: "AAAAAAAA", ans: CA.strong, place: P.with, vel: 65 }, 4: { life: "AAAAAAAA", ans: CA.strong, place: P.with, vel: 60 }, 6: { life: "···A···B", ans: CA.first, place: P.b16, fig: CF.appog, val: V.d16, varb: CB.octave, vel: 55 } } },
  { name: "Liquid — broderies", style: "Drum & bass", bpm: 174, tip: "Notes longues sur i–iv ; la 3ce et la 7e avec, la 2de brode en triples, la 5te descend en triolets en fin de phrase",
    g: { omscale: SC.dorian, omprog: 7, omchord: 1, om7th: 1 },
    f: { len: 3, hits: 1, life: "AAAAAAAA", gate: 95 },
    r: { 2: { life: "AAAAAAAA", place: P.with, vel: 60 }, 6: { life: "AAAAAAAA", place: P.with, vel: 55 }, 1: { life: "·A···A··", ans: CA.first, place: P.e8, fig: CF.brod, val: V.t32, vel: 55 },
         4: { life: "·······A", ans: CA.last, place: P.e8, fig: CF.fall, val: V.tri16, vel: 60 } } },
  // Instruments
  { name: "Piano — accords brisés", style: "Instruments", bpm: 92, tip: "Basse au temps 1, puis 5te, octave et 3ce à l'octave chaînées en croches ; une broderie en variante",
    g: { omscale: SC.major, omprog: 10, omchord: 1 },
    f: { len: 5, hits: 2, life: "AAAAAAAA", gate: 90 },
    r: { 4: { life: "AAAAAAAA", place: P.e8, vel: 70 }, 7: { life: "AAAAAAAA", moth: 4, place: P.e8, vel: 68 }, 2: { life: "AAABAAAB", moth: 7, place: P.e8, varb: CB.octave, vel: 65 },
         3: { life: "·A·A·A·B", ans: CA.last, place: P.e8, fig: CF.brod, val: V.d16, vel: 55 } } },
  { name: "Guitare aux doigts", style: "Instruments", bpm: 96, tip: "Pouce sur les temps 1 et 3, la 5te au pouce sur 2 et 4 ; 3ce et octave au contretemps ; une broderie de temps en temps",
    g: { omscale: SC.major, omprog: 10, omchord: 1 },
    f: { len: 3, hits: 1, life: "AAAAAAAA", gate: 80 },
    r: { 4: { life: "AAAAAAAA", place: P.off, vel: 65 }, 2: { life: "AAAAAAAA", place: P.e8, moth: 0, vel: 60 }, 7: { life: "AAAAAAAA", moth: 4, place: P.e8, vel: 58 },
         5: { life: "·A···A·B", ans: CA.first, place: P.d16, fig: CF.brod, val: V.t32, vel: 50 } } },
  { name: "Nappe — quinte et octave", style: "Instruments", bpm: 120, tip: "Une note par mesure, la quinte et l'octave avec, de temps en temps",
    g: { omscale: SC.minor, omprog: 1, omchord: 2 },
    f: { len: 5, hits: 1, life: "AAAAAAAA", gate: 100 },
    r: { 4: { life: "A·A·A·A·", place: P.with, vel: 55 }, 7: { life: "··A···A·", place: P.with, vel: 50 } } },
];
export const CIRCLE_STYLES = [...new Set(CIRCLE_PRESETS.map((p) => p.style))];

const LIFE_OF = (s: string) => Array.from({ length: 8 }, (_, i) => (s[i] === "A" ? 1 : s[i] === "B" ? 2 : 0));

/** Valeurs réelles qu'écrit un préréglage du cercle (toutes les notes repartent du neutre). */
export function circlePresetValues(p: CirclePreset): [string, number][] {
  const out: [string, number][] = [["omcircle", 1], ["omret", 0], ["omlife", 0]];
  const neutral = (k: number, c: CNote | undefined) => {
    const id = `om${k + 1}c`;
    const life = LIFE_OF(c?.life ?? "");
    out.push([`${id}moth`, c?.moth ?? 0], [`${id}ans`, c?.ans ?? 0], [`${id}place`, c?.place ?? (k === 0 ? 0 : P.d16)], [`${id}fig`, c?.fig ?? 0], [`${id}val`, c?.val ?? V.d16],
      [`${id}glide`, c?.glide ? 1 : 0], [`${id}varb`, c?.varb ?? (k === 0 ? CB.firstUp : CB.higher)], [`${id}acc`, c?.acc ? 1 : 0]);
    life.forEach((v, i) => out.push([`${id}l${i + 1}`, v]));
    out.push([`om${k + 1}vel`, c?.vel ?? (k === 0 ? 100 : 70)], [`om${k + 1}gate`, c?.gate ?? 60], [`om${k + 1}mute`, 0], [`om${k + 1}solo`, 0]);
  };
  neutral(0, p.f);
  for (let k = 1; k < 8; ++k) neutral(k, p.r[k as 1]);
  // la fondamentale : son rythme d'orbite (et rien d'autre de l'ancien système)
  out.push(["om1note", 0], ["om1len", p.f.len], ["om1hits", p.f.hits], ["om1rot", p.f.rot ?? 0], ["om1grid", p.f.grid ?? 0], ["om1acc", p.f.accent ?? 0],
    ["om1prob", 100], ["om1dir", 0], ["om1motif", 0], ["om1var", 0], ["om1follow", 1], ["om1play", 0], ["om1orn", 0], ["om1antic", 0], ["om1fper", 0], ["om1fges", 0], ["om1fmot", 0], ["om1when", 0]);
  for (const [gid, v] of Object.entries({ omprog: 0, om7th: 0, omret: 0, ...(p.g ?? {}) })) {
    const i = out.findIndex(([id]) => id === gid);
    if (i >= 0) out.splice(i, 1);
    out.push([gid, v]);
  }
  return out;
}
