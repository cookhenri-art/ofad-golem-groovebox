// Groovebox — OFAD — AGPL-3.0-or-later
// 2 déc. 2026 (soir, décidé avec Henrico) : le CERCLE de l'Orbitorium mélodique — la fondamentale et ses sept écarts.
// Recopie à l'identique du moteur (circleNotes, src/instruments/Orbitorium.h) pour l'écran et « Imprimer » ; puis les
// préréglages par style (le même système pour tous les instruments : seuls les préréglages changent).

import { chordOff, degreeSemis, tourHits, type Ctx, type Hit, type Orb } from "./orbiCore";

export const RING_NAMES = ["Fondamentale", "2de", "3ce", "4te", "5te", "6te", "7e", "Octave"];
export const RING_SHORT = ["F", "2", "3", "4", "5", "6", "7", "8"];
export const CA = { all: 0, first: 1, last: 2, everyOther: 3, strong: 4 } as const;
export const CF = { note: 0, repeat: 1, riseShort: 2, arp: 3, fall: 4, brod: 5, trill: 6, octBounce: 7, appog: 8, doubled: 9 } as const;
export const CB = { higher: 0, octave: 1, invert: 2, triplet: 3, doubled: 4, glide: 5, firstUp: 6, retro: 7, octDown: 8, accent: 9, slower: 10, faster: 11,
  lastOct: 12, thirdUp: 13, thirdDown: 14, lower: 15 } as const;
/** Les figures (même liste que le moteur) : [nom, jetons, serré]. Jetons : écart en degrés ; 100 + i = i-e note de
    l'accord au-dessus, -100 - i = en dessous ; 1000 + v = octave + v ; -1000 + v = octave en dessous + v. */
export const CIRC_FIGS: [string, number[], number][] = [
  ["Note", [0], 0],
  ["Répétée (3-3-3)", [0, 0, 0], 0],
  ["Montée courte (3-4-5)", [0, 1, 2], 0],
  ["Montée arpège (3-5-8)", [0, 101, 102], 0],
  ["Descente (5-4-3)", [0, -1, -2], 0],
  ["Broderie (3-4-3)", [0, 1, 0], 0],
  ["Trille (3-4-3-4)", [0, 1, 0, 1], 0],
  ["Rebond d'octave (1-8-1)", [0, 1000, 0], 0],
  ["Appoggiature (4 → 3)", [1, 0], 0],
  ["Doublée", [0, 0], 1],
  ["Montée longue (1-2-3-4-5)", [0, 1, 2, 3, 4], 0],
  ["Descente longue (5-4-3-2-1)", [0, -1, -2, -3, -4], 0],
  ["Gamme jusqu'à l'octave (1 → 8)", [0, 1, 2, 3, 4, 5, 6, 1000], 0],
  ["Gamme qui tombe (8 → 1)", [0, -1, -2, -3, -4, -5, -6, -1000], 0],
  ["Arpège 1-3-5-8", [0, 101, 102, 103], 0],
  ["Arpège descendant (8-5-3)", [0, -101, -102], 0],
  ["Arpège descendant long (8-5-3-1)", [0, -101, -102, -103], 0],
  ["Arpège aller-retour (1-3-5-3)", [0, 101, 102, 101], 0],
  ["Arpège en vague (1-3-5-8-5-3)", [0, 101, 102, 103, 102, 101], 0],
  ["Accord brisé bas-haut (1-5-3)", [0, 102, 101], 0],
  ["Broderie inférieure (3-2-3)", [0, -1, 0], 0],
  ["Double broderie (3-4-2-3)", [0, 1, -1, 0], 0],
  ["Gruppetto (4-3-2-3)", [1, 0, -1, 0], 0],
  ["Mordant (3-4-3 serré)", [0, 1, 0], 1],
  ["Trille long (3-4-3-4-3-4)", [0, 1, 0, 1, 0, 1], 0],
  ["Trille en dessous (3-2-3-2)", [0, -1, 0, -1], 0],
  ["Appoggiature inférieure (2 → 3)", [-1, 0], 0],
  ["Retard (4-4-3)", [1, 1, 0], 0],
  ["Double appoggiature (4-2-3)", [1, -1, 0], 0],
  ["Pédale montante (1-2-1-3)", [0, 1, 0, 2], 0],
  ["Pédale descendante (1-7-1-6)", [0, -1, 0, -2], 0],
  ["Spirale (1-2-1-3-1-4)", [0, 1, 0, 2, 0, 3], 0],
  ["Escalier montant (1-3-2-4)", [0, 2, 1, 3], 0],
  ["Escalier descendant (5-3-4-2)", [0, -2, -1, -3], 0],
  ["Tierces montantes (1-3-2-4-3-5)", [0, 2, 1, 3, 2, 4], 0],
  ["Tierces descendantes (5-3-4-2-3-1)", [0, -2, -1, -3, -2, -4], 0],
  ["Rebond d'octave inverse (8-1-8)", [0, -1000, 0], 0],
  ["Saut d'octave (1-8)", [0, 1000], 0],
  ["Chute d'octave (8-1)", [0, -1000], 0],
  ["Saut de quinte (1-5-1)", [0, 4, 0], 0],
  ["Saut de quarte (1-4-1)", [0, 3, 0], 0],
  ["Sixte qui retombe (1-6-5)", [0, 5, 4], 0],
  ["Question (1-2-5)", [0, 1, 4], 0],
  ["Réponse (5-4-1)", [0, -1, -4], 0],
  ["Appel (1-1-5)", [0, 0, 4], 0],
  ["Cascade (8-7-5-3)", [0, -1, -101, -102], 0],
  ["Fusée (1-3-5-8 serré)", [0, 101, 102, 103], 1],
  ["Glissade (1-2-3-4 serré)", [0, 1, 2, 3], 1],
  ["Acid (1-8-1-1)", [0, 1000, 0, 0], 0],
  ["Acid tierce (1-1-3-1)", [0, 0, 2, 0], 0],
  ["Acid octave-tierce (1-8-3-8)", [0, 1000, 2, 1000], 0],
  ["Psy (1-1-2-1)", [0, 0, 1, 0], 0],
  ["Psy roulé (1-2-1-1)", [0, 1, 0, 0], 0],
  ["Goa (1-8-5-8)", [0, 1000, 4, 1000], 0],
  ["Goa descendant (8-5-3-5)", [0, -101, -102, -101], 0],
  ["Hoover (1-1-8-7)", [0, 0, 1000, 999], 0],
  ["Stab répété (1-1)", [0, 0], 0],
  ["Oiseau (8-7-8-5)", [0, -1, 0, -101], 0],
  ["Valse (1-5-5)", [0, 4, 4], 0],
  ["Basse marchée (1-2-3-5)", [0, 1, 2, 4], 0],
  ["Fin de phrase (5-4-2-1)", [0, -1, -3, -4], 0],
  ["Répétée ×4 (1-1-1-1)", [0, 0, 0, 0], 0],
  ["Appel tierce (1-1-3)", [0, 0, 2], 0],
  ["Appel quarte (1-1-4)", [0, 0, 3], 0],
  ["Appel octave (1-1-8)", [0, 0, 1000], 0],
  ["Appel long seconde (1-1-1-2)", [0, 0, 0, 1], 0],
  ["Appel long tierce (1-1-1-3)", [0, 0, 0, 2], 0],
  ["Appel long quarte (1-1-1-4)", [0, 0, 0, 3], 0],
  ["Appel long quinte (1-1-1-5)", [0, 0, 0, 4], 0],
  ["Appel long octave (1-1-1-8)", [0, 0, 0, 1000], 0],
  ["Saut de tierce (1-3-1)", [0, 2, 0], 0],
  ["Saut de sixte (1-6-1)", [0, 5, 0], 0],
  ["Saut de septième (1-7-1)", [0, 6, 0], 0],
  ["Septième en dessous (1-7↓-1)", [0, -1, 0], 0],
  ["Septième en dessous ×2 (1-7↓-1-7↓)", [0, -1, 0, -1], 0],
  ["Quinte en dessous (1-5↓-1)", [0, -3, 0], 0],
  ["Octave en dessous (1-8↓-1)", [0, -1000, 0], 0],
  ["Montée par la sensible (7↓-1-2-3)", [-1, 0, 1, 2], 0],
  ["Envolée (5-6-7-8)", [4, 5, 6, 1000], 0],
  ["Retombée (5-4-3-1)", [4, 3, 2, 0], 0],
  ["Question longue (1-3-5-4)", [0, 2, 4, 3], 0],
  ["Chant (1-1-6-5)", [0, 0, 5, 4], 0],
  ["Réponse courte (1-3-2-1)", [0, 2, 1, 0], 0],
  ["Sensible (7-8)", [6, 1000], 0],
  ["Techno (1-7↓-1-5)", [0, -1, 0, 4], 0],
  ["Techno tierce-septième (3-1-1-7↓)", [2, 0, 0, -1], 0],
  ["Acid quinte (1-1-5-1)", [0, 0, 4, 0], 0],
  ["Acid septième (1-7↓-1-8)", [0, -1, 0, 1000], 0],
  ["Psy octave (1-1-8-1)", [0, 0, 1000, 0], 0],
  ["Psy tierce (1-1-3-2)", [0, 0, 2, 1], 0],
  ["Goa quinte (1-5-8-5)", [0, 4, 1000, 4], 0],
  ["Goa descente (1-8-7-5)", [0, 1000, 6, 4], 0],
  ["Hardtek (1-8-1-7↓)", [0, 1000, 0, -1], 0],
  ["Tribe (1-7↓-1-3)", [0, -1, 0, 2], 0],
];
export const CIRC_TRANS = ["Arrivée plus haute (3 → 5 → 8)", "À l'octave", "Renversée", "En triolet", "Notes doublées", "Glissée", "Première note +1", "À l'envers (rétrograde)", "Octave en dessous", "Accentuée", "Plus lente (valeur × 2)", "Plus rapide (valeur ÷ 2)", "Dernière note à l'octave", "Une tierce plus haut", "Une tierce plus bas", "Arrivée plus basse"];
export const N_TRANS = CIRC_TRANS.length;
export const N_FIGS = CIRC_FIGS.length;
/** Retour du motif : comment change la note (par défaut, un intervalle, puis une figure : N_RET + figure). */
export const N_RET = 13;
export function circRetStep(i: number, n: number, first: boolean): number {
  const c = Math.max(0, Math.min(N_RET - 1, i));
  if (c === 0) return chordOff(first ? 1 : 2, n);
  if (c === 7) return n;
  if (c >= 8 && c <= 11) return -(c - 7);
  if (c === 12) return -n;
  return Math.min(c, n);
}
/** Index d'une figure par le début de son nom (préréglages). */
export const FI = (name: string) => { const i = CIRC_FIGS.findIndex((f) => f[0].startsWith(name)); if (i < 0) throw new Error(`figure ${name}`); return i; };
/** Enchaînement des figures A : cases par figure. */
export const CHAIN_CELLS = [0, 2, 3, 4, 8, 1];   // 3 déc. 2026 : + chaque case (à la fin)
export const CR = { same: 0, first: 1, last: 2, both: 3 } as const;
export const CP_COUNTER = 7;
const PLACE_Q = [0, 1 / 16, 0.125, 1 / 6, 0.25, 1 / 3, 0.5, 0, -0.125, -0.25];
const VAL_Q = [0.5, 0.25, 1 / 6, 0.125, 0.0625];
export const LIFE_Q = [4, 8, 2];
export const CIRC_FIELDS = ["moth", "ans", "place", "fig", "val", "glide", "varb", "acc", "l1", "l2", "l3", "l4", "l5", "l6", "l7", "l8"];

export type CircleSet = {
  on: boolean; ret: number; cycQ: number;
  chain: number[]; seq: number[][]; valb: number[];
  retF?: number; retL?: number;
  aseq?: number[][]; vseq?: number[][];   // 4 déc. : valeur A de chaque étape + 1 (0 : comme A)
    // 3 déc. 2026 : « Répond à » de chaque étape de l'enchaînement + 1 (0 : comme ans)
  mother: number[]; ans: number[]; place: number[]; fig: number[]; val: number[]; varb: number[]; glide: boolean[]; acc: boolean[];
  life: number[][]; vel: number[];
  noteSel?: number[]; octSel?: number[]; own?: boolean[];   // 4 déc. 2026 : note de la ligne (0 : celle de l'anneau) et octave (-2… +3)
};

/** Les réglages du cercle lus par get (valeurs réelles). */
export function readCircle(get: (id: string) => number, has: (id: string) => boolean): CircleSet {
  const r = (id: string) => Math.round(get(id));
  const s: CircleSet = { on: has("omcircle") && get("omcircle") > 0.5, ret: r("omret"), cycQ: LIFE_Q[r("omlife")] ?? 4,
    mother: [], ans: [], place: [], fig: [], val: [], varb: [], glide: [], acc: [], life: [], vel: [], chain: [], seq: [], valb: [],
    retF: has("omretf") ? r("omretf") : 0, retL: has("omretl") ? r("omretl") : 0 };
  for (let k = 0; k < 8; ++k) {
    const id = `om${k + 1}c`;
    s.mother.push(r(`${id}moth`)); s.ans.push(r(`${id}ans`)); s.place.push(r(`${id}place`)); s.fig.push(r(`${id}fig`)); s.val.push(r(`${id}val`));
    s.glide.push(get(`${id}glide`) > 0.5); s.varb.push(r(`${id}varb`)); s.acc.push(get(`${id}acc`) > 0.5);
    s.life.push(Array.from({ length: 8 }, (_, i) => r(`${id}l${i + 1}`)));
    s.vel.push(Math.min(1, Math.max(0, get(`om${k + 1}vel`) / 100)));
    const ch = has(`${id}chain`);
    s.chain.push(ch ? CHAIN_CELLS[Math.max(0, Math.min(5, r(`${id}chain`)))] : 0);
    const seq = [s.fig[k]], aseq = [0], vseq = [0];
    if (ch) for (let j = 2; j <= 4; ++j) {
      // une étape compte si sa figure ou sa réponse est choisie (comme le moteur)
      const f = r(`${id}fig${j}`) - 1, an = has(`${id}ans${j}`) ? r(`${id}ans${j}`) - 1 : -1;
      const vv = has(`${id}val${j}`) ? r(`${id}val${j}`) : 0;
      const fOk = f >= 0 && f < N_FIGS, aOk = an >= 0 && an < 5, vOk = vv > 0 && vv <= 5;
      if (!fOk && !aOk && !vOk) continue;
      seq.push(fOk ? f : s.fig[k]); aseq.push(aOk ? an + 1 : 0); vseq.push(vOk ? vv : 0);
    }
    s.seq.push(seq); (s.aseq ??= []).push(aseq); (s.vseq ??= []).push(vseq);
    s.valb.push(ch ? Math.max(0, Math.min(5, r(`${id}valb`))) : 0);
    (s.noteSel ??= []).push(has(`${id}note`) ? Math.max(0, Math.min(7, r(`${id}note`))) : 0);
    (s.octSel ??= []).push(has(`${id}oct`) ? Math.max(0, Math.min(5, r(`${id}oct`))) - 2 : 0);
    (s.own ??= []).push(k > 0 && has(`${id}rhy`) && get(`${id}rhy`) > 0.5);
  }
  return s;
}

/** « Répond à » d'un anneau pour le cycle cyc (comme le moteur) : il suit l'enchaînement, comme la figure A. */
export function circAnsAt(s: CircleSet, k: number, cyc: number): number {
  const seq = s.seq[k] ?? [s.fig[k]];
  if (!(s.chain[k] > 0) || seq.length <= 1) return s.ans[k];
  const a = s.aseq?.[k]?.[Math.floor(Math.max(0, cyc) / s.chain[k]) % seq.length] ?? 0;
  return a > 0 ? Math.min(a - 1, 4) : s.ans[k];
}

/** Valeur A d'un anneau pour le cycle cyc (comme le moteur, 4 déc. 2026). */
export function circValAt(s: CircleSet, k: number, cyc: number): number {
  const seq = s.seq[k] ?? [s.fig[k]];
  if (!(s.chain[k] > 0) || seq.length <= 1) return s.val[k];
  const v = s.vseq?.[k]?.[Math.floor(Math.max(0, cyc) / s.chain[k]) % seq.length] ?? 0;
  return v > 0 ? Math.min(v - 1, 4) : s.val[k];
}

/** Case de vie effective (3 déc. 2026 : deux B côte à côte permis, on peut ne jouer que des B). */
export function circCell(s: CircleSet, k: number, cyc: number): number {
  const i = ((cyc % 8) + 8) % 8;
  const v = s.life[k][i];
  return v;
}
export const circInterval = (k: number, n: number) => (k >= 7 ? n : Math.min(k, n));
/** 4 déc. 2026 : l'écart joué par une ligne (comme le moteur : circLineD). */
export const circLineD = (s: CircleSet, k: number, n: number) => {
  const ns = s.noteSel?.[k] ?? 0, oc = s.octSel?.[k] ?? 0;
  return (ns <= 0 ? (k === 0 ? 0 : circInterval(k, n)) : Math.min(ns - 1, n)) + oc * n;
};

/** La figure A d'une note pour le cycle cyc (enchaînement compris). */
export function circFigA(s: CircleSet, k: number, cyc: number): number {
  const seq = s.seq[k] ?? [s.fig[k]];
  if (!(s.chain[k] > 0) || seq.length <= 1) return s.fig[k];
  return seq[Math.floor(Math.max(0, cyc) / s.chain[k]) % seq.length];
}

/** Les degrés d'une figure (depuis la note de l'anneau, d = son écart), comme le moteur ; vb : transformation ou -1. */
export function circFigure(fig: number, vb: number, d: number, n: number, stepQ: number): { off: number[]; step: number; accent: boolean } {
  const c1 = chordOff(1, n), c2 = chordOff(2, n);
  const chordAbove = (from: number) => {
    for (let o = 0; o < 4; ++o) for (const t of [0, c1, c2]) if (t + o * n > from) return t + o * n;
    return from + n;
  };
  const chordBelow = (from: number) => {
    for (let o = 3; o >= -4; --o) for (const t of [c2, c1, 0]) if (t + o * n < from) return t + o * n;
    return from - n;
  };
  const F = CIRC_FIGS[Math.max(0, Math.min(N_FIGS - 1, fig))];
  let off = F[1].slice(0, 16).map((t) => {
    if (t >= 500) return n + (t - 1000);
    if (t <= -500) return -n + (t + 1000);
    if (t >= 100) { let x = d; for (let j = 0; j < t - 100; ++j) x = chordAbove(x); return x - d; }
    if (t <= -100) { let x = d; for (let j = 0; j < -t - 100; ++j) x = chordBelow(x); return x - d; }
    return t;
  });
  let step = F[2] ? Math.min(stepQ, 0.0625) : stepQ, accent = false;
  const m = off.length;
  switch (vb) {
    case CB.higher: off[m - 1] = chordAbove(d + off[m - 1]) - d; break;
    case CB.octave: off = off.map((x) => x + n); break;
    case CB.invert: off = off.map((x) => -x); break;
    case CB.triplet: while (off.length < 3) off.push(off[off.length - 1]); step = 1 / 6; break;
    case CB.doubled: off = off.slice(0, 8).flatMap((x) => [x, x]); step *= 0.5; break;
    case CB.firstUp: off[0] += 1; break;
    case CB.retro: off.reverse(); break;
    case CB.octDown: off = off.map((x) => x - n); break;
    case CB.accent: accent = true; break;
    case CB.slower: step *= 2; break;
    case CB.faster: step = Math.max(1 / 32, step * 0.5); break;
    case CB.lastOct: off[m - 1] += n; break;
    case CB.thirdUp: off = off.map((x) => x + 2); break;
    case CB.thirdDown: off = off.map((x) => x - 2); break;
    case CB.lower: off[m - 1] = chordBelow(d + off[m - 1]) - d; break;
    default: break;
  }
  return { off, step, accent };
}

const circAdd = (x: Ctx, value: number, d: number) => (x.scaleOnly ? value + d : value + degreeSemis(x.scale, d));

/** Toutes les notes du cercle dont la mère frappe pendant le cycle de vie cyc (comme le moteur) : emit (k, hit). */
export function circleNotes(f: Orb, x: Ctx, s: CircleSet, cyc: number, emit: (k: number, h: Hit) => void, orbs?: Orb[]) {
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
  let nextV = -99999;
  for (let i = 0; i < ev.length; ++i) {
    if (ev[i].kind !== 0) continue;
    if (ev[i].t < t1 - 1e-9) { if (idx.length < 64) idx.push(i); }
    else { nextT = ev[i].t; nextV = ev[i].value; break; }
  }
  const ni = idx.length;
  const starts: number[] = [];
  const room = (t: number) => starts.filter((q) => Math.abs(q - t) < 1 / 48).length < 4;
  const note = (k: number, t: number, vel: number, value: number, gsQ: number, len: number, alt: number, j: number) => {
    if (!room(t)) return false;
    if (starts.length < 256) starts.push(t);
    emit(k, { t, vel: Math.min(1, Math.max(0.02, vel)), value, gapSec: Math.max(1 / 64, gsQ) / x.qps, j, len, alt, kind: 0, ci: 0 });
    return true;
  };
  const figure = (k: number, t: number, base: number, d: number, cell: number, until: number, vel: number, alt: number, jBase: number, last?: { t: number }, figOv = -1, nextHit = -1, nextVal = -99999) => {
    const vq = cell === 2 && s.valb[k] > 0 ? s.valb[k] - 1 : circValAt(s, k, cyc);
    let fg = circFigA(s, k, cyc), vb = -1;
    if (figOv >= 0) fg = figOv;
    else if (cell === 2) { if (s.varb[k] >= N_TRANS) fg = s.varb[k] - N_TRANS; else vb = s.varb[k]; }
    const fr = circFigure(fg, vb, d, n, VAL_Q[Math.max(0, Math.min(4, vq))]);
    const stepQ = fr.step;
    const m = fr.off.length;
    const glide = s.glide[k] || vb === CB.glide;
    const accF = s.acc[k] || fr.accent;
    let any = false, cnt = 0;
    for (let i = 0; i < m; ++i) if (i === 0 || t + i * stepQ < until - 1e-9) cnt = i + 1;
    for (let i = 0; i < cnt; ++i) {
      const tt = t + i * stepQ;
      const lastN = i === cnt - 1;
      let gsQ = lastN ? Math.min(cnt > 1 ? Math.max(stepQ, 1) : 4, Math.max(stepQ, until - tt)) : stepQ;
      // glissé seulement vers une hauteur différente (comme le moteur)
      const vNow = circAdd(x, base, d + fr.off[i]);
      const vNext = lastN ? nextVal : circAdd(x, base, d + fr.off[i + 1]);
      const slide = glide && vNext !== vNow;
      let len = slide && !lastN ? -1.15 : 1;
      if (slide && lastN && nextHit > tt + 1e-6) { gsQ = Math.min(4, nextHit - tt); len = -1.12; }
      let v = vel * (i === 0 ? 1 : 0.85);
      if (accF && i === 0) { v = Math.min(1, v * 1.2 + 0.15); if (len > 0) len *= 1.25; }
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
      const d0 = circLineD(s, 0, n);
      let value = d0 !== 0 ? circAdd(x, e.value, d0) : e.value;
      let chg = -1, first = false;
      if ((s.ret === CR.first || s.ret === CR.both) && q === 0 && (cyc & 1) !== 0) { chg = s.retF ?? 0; first = true; }
      if ((s.ret === CR.last || s.ret === CR.both) && q === ni - 1 && ni > 1 && (cyc & 1) === 0) chg = s.retL ?? 0;
      let figOv = -1;
      if (chg >= 0) {
        if (chg >= N_RET) figOv = Math.min(chg - N_RET, N_FIGS - 1);
        else value = circAdd(x, value, circRetStep(chg, n, first));
      }
      const until = q + 1 < ni ? ev[idx[q + 1]].t : nextT;
      if (figOv < 0 && circFigA(s, 0, cyc) === CF.note && cell === 1 && !s.acc[0] && !s.glide[0]) note(0, e.t, e.vel, value, e.gs * x.qps, e.len, e.alt, q);
      else figure(0, e.t, value, 0, cell, until, e.vel, e.alt, q * 8, undefined, figOv, until, (q + 1 < ni ? ev[idx[q + 1]].value : nextV) + (d0 !== 0 ? circAdd(x, 0, d0) : 0));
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
    const d = circLineD(s, k, n);
    // 4 déc. 2026 : rythme propre (comme le moteur) — ses propres coups, sur la note de la fondamentale du moment
    const ob = orbs?.[k];
    if (ob && s.own?.[k] && ob.lq > 0 && ob.hits > 0 && anc[0].length > 0) {
      const hs: { t: number; vel: number }[] = [];
      for (let c = Math.max(0, Math.floor((t0 - 1) / ob.lq)); c <= Math.floor(t1 / ob.lq) && hs.length < 64; ++c)
        tourHits(ob, x, c, (h) => { if (hs.length < 64 && (h.kind ?? 0) === 0 && h.t >= t0 - 1e-9 && h.t < t1 - 1e-9) hs.push({ t: h.t, vel: h.vel }); });
      hs.sort((a, b) => a.t - b.t);
      hs.forEach((h, q) => {
        let a = anc[0][0];
        for (const r of anc[0]) if (r.t <= h.t + 1e-9) a = r;
        const until = q + 1 < hs.length ? hs[q + 1].t : t1;
        const last = { t: h.t };
        const vel = s.vel[k] * Math.min(1, Math.max(0.3, h.vel));
        if (figure(k, h.t, a.base, d, cell, until, vel, a.alt, k * 1000 + q * 8, last, -1, until, a.base) && anc[k].length < 64)
          anc[k].push({ t: last.t, base: a.base, alt: a.alt, vel: a.vel });
      });
      continue;
    }
    // les coups auxquels elle répond ; une figure court jusqu'au prochain d'entre eux (comme le moteur)
    const ans = circAnsAt(s, k, cyc);
    const take = list.map((a, q) => {
      switch (ans) {
        case CA.first: return q === 0;
        case CA.last: return q === cntM - 1;
        case CA.everyOther: return (q & 1) === 0;
        case CA.strong: return Math.abs(a.t - Math.round(a.t)) < 1e-6;
        default: return true;
      }
    });
    for (let q = 0; q < cntM; ++q) {
      if (!take[q]) continue;
      const a = list[q];
      const nextMother = q + 1 < cntM ? list[q + 1].t : mo === 0 ? nextT : t1;
      let until = ans === CA.all && mo === 0 ? nextT : t1;
      for (let r = q + 1; r < cntM; ++r) if (take[r]) { until = list[r].t; break; }
      let t = a.t;
      if (s.place[k] === CP_COUNTER) t += 0.5 * (nextMother - a.t);
      else t += PLACE_Q[Math.max(0, Math.min(9, s.place[k]))];
      if (t < t0 - 1 || t >= nextMother - 1e-9) continue;
      const last = { t };
      const vel = s.vel[k] * Math.min(1, Math.max(0.6, a.vel / Math.max(0.05, s.vel[0])));
      if (figure(k, t, a.base, d, cell, until, vel, a.alt, k * 1000 + q * 8, last, -1, nextMother, q + 1 < cntM ? list[q + 1].base : a.base) && anc[k].length < 64)
        anc[k].push({ t: last.t, base: a.base, alt: a.alt, vel: a.vel });
    }
  }
}

/** Les notes du cercle entre q0 et q1 (en noires) : [k, hit]. */
export function circleSpan(f: Orb, x: Ctx, s: CircleSet, q0: number, q1: number, orbs?: Orb[]): [number, Hit][] {
  const out: [number, Hit][] = [];
  const y0 = Math.max(0, Math.floor((q0 - 2) / s.cycQ)), y1 = Math.floor((q1 + 0.5) / s.cycQ);
  for (let y = y0; y <= y1 && y - y0 < 512; ++y) circleNotes(f, x, s, y, (k, h) => { if (h.t >= q0 - 1e-9 && h.t < q1 - 1e-9) out.push([k, h]); }, orbs);
  return out;
}

//----------------------------------------------------------------------------------------------------------------
// Préréglages du cercle — 3 déc. 2026, réécrits avec Henrico (compétences ecriture-melodique-orbitorium et
// melodies-rythmes-electro). Peu de notes, des silences, des contretemps, la dernière note en contretemps, l'octave qui
// glisse. Rangés par RÔLE (basse, lead, pluck / stab, arpège, nappe) puis par style. Un préréglage règle TOUT
// l'Orbitorium mélodique (gamme, tonique, octave, accords, swing, notes) : le même préréglage donne toujours la même
// chose. Modèles génériques seulement (jamais une ligne reconnaissable d'un morceau).

export type Role = "Basse" | "Lead" | "Pluck / stab" | "Arpège" | "Nappe" | "Piano / guitare";
export const ROLES: Role[] = ["Basse", "Lead", "Pluck / stab", "Arpège", "Nappe", "Piano / guitare"];
/** Une note du cercle : ce qu'on ne donne pas reste au neutre (muette, note simple, après une double). life : 8 cases
    « ·AB ». valb : valeur de B (1 = croche… 5 = quadruple ; 0 = comme A) ; chain : enchaînement (0, 2, 3, 4, 8 cases). */
export type CNote = { life: string; moth?: number; ans?: number; place?: number; fig?: number; val?: number; glide?: boolean; varb?: number; acc?: boolean; vel?: number; gate?: number;
  valb?: number; chain?: 0 | 1 | 2 | 3 | 4 | 8; figs?: number[];
  anss?: number[] };   // 3 déc. 2026 : « Répond à » 2e à 4e de l'enchaînement (CA.*, absent : comme le 1er)
/** Variante B = une autre figure (index dans CIRC_FIGS). */
export const BF = (fig: number) => N_TRANS + fig;
/** La fondamentale : son rythme d'orbite (cycle, coups, départ en %, grille, accents), son motif, sa fin de phrase. */
export type CFund = CNote & { len: number; hits: number; rot?: number; grid?: number; accent?: number; motif?: number; amb?: number; follow?: number; prob?: number;
  fper?: number; fges?: number; fmot?: number; when?: number; shift?: number };
export type CirclePreset = {
  name: string; style: string; role: Role; bpm: number; tip: string;
  /** tonique (0 = Do… 11 = Si), octave, gamme, swing (50-75) */
  root: number; oct: number; scale: number; swing?: number;
  /** progression, durée d'accord, septièmes, voix ; retour du motif (et comment changent la 1re / la dernière note) */
  prog?: number; chord?: number; sev?: boolean; ret?: number; retF?: number; retL?: number;
  /** durée d'une case de vie (0 = 1 mesure, 1 = 2 mesures, 2 = 1/2 mesure) : 2 mesures pour une ligne sur 2 mesures */
  lifeLen?: number;
  f: CFund; r: Partial<Record<1 | 2 | 3 | 4 | 5 | 6 | 7, CNote>>;
  /** Mon motif A (et B) : la ligne de la fondamentale en degrés, comme un séquenceur (« 1 . 1 8 | . 1 3 . »…) */
  line?: string; lineB?: string;
};
// raccourcis : placements, valeurs, gammes, motifs, longueurs de cycle, grilles, accents, gestes de fin
const P = { with: 0, q64: 1, t32: 2, tri16: 3, d16: 4, tri8: 5, e8: 6, off: 7, b32: 8, b16: 9 } as const;
const V = { e8: 0, d16: 1, tri16: 2, t32: 3, q64: 4 } as const;
const SC = { major: 0, minor: 1, harmMinor: 2, dorian: 3, phrygian: 4, phrygDom: 7, pentaMin: 9 } as const;
const MO = { fixed: 0, octJump: 10, arp135: 11, arp1358: 12, arp158: 13, arpWave: 14, arpDown: 15, psy1121: 17, goa: 18, techno1715: 19, mineA: 46, mineB: 47 } as const;
const LEN = { beat: 2, half: 3, bar: 5, twoBars: 9 } as const;
const GR = { even: 0, e8: 1, d16: 2, t32: 3, tri8: 4, tri16: 5 } as const;
const AC = { none: 0, first: 1, strong: 2, off: 3, psy: 7, goa: 9, trance: 10, gallop: 12, ghosts: 13, balanced: 14, tribe: 17 } as const;
const FG = { none: 0, roll: 9, rise: 12, fall: 13, octave: 15 } as const;
const FP = { no: 0, bar: 1, b2: 2, b4: 3, b8: 4 } as const;
// progressions (indices du moteur)
const PR = { none: 0, trance: 1, trance2: 2, harm: 5, techno: 6, dub: 7, psyII: 8, goaPedal: 9, major: 10, epic: 11, uplift: 13, descent: 14, andalusian: 18 } as const;
const CH = { half: 0, bar: 1, two: 2, four: 3, threeOne: 11 } as const;
// tonique
const K = { C: 0, D: 2, E: 4, F: 5, Fs: 6, G: 7, A: 9, B: 11 } as const;

/** Ligne en degrés → Mon motif : « 1 » = tonique, « 3 », « 8 » (octave), « 9 »… ; « 7, » = 7e en dessous ; « . » = silence. */
export function ml(s: string): number[] {
  return s.split(/\s+/).filter((t) => t && t !== "|").map((t) => {
    if (t === ".") return -8;
    const low = t.endsWith(",");
    const d = parseInt(t, 10) - 1;
    return low ? d - 7 : d;
  });
}

/** 3 déc. 2026 : figures utiles aux préréglages (index dans CIRC_FIGS). */
const FX = { note: 0, octBounce: 7, oct18: 37, leap5: 39, leap4: 40, call5: 44, repeat4: 61, call8: 64, callLong8: 69, leap3: 70, leap7: 72,
  sev7Down: 73, fifthDown: 75, oct8Down: 76, soar: 78, song: 81, answerShort: 82, techno1715: 84, techno3117: 85, acid7: 87,
  repeat: 1, riseArp: 3, trill: 6, arp1358: 14, arpDownLong: 16, arpBack: 17, brodLow: 20, gruppetto: 22, octBounceInv: 36, question: 42, answer: 43,
  cascade: 45, fusee: 46, psy: 51, psyRoll: 52, goa: 53, goaDesc: 54, stab2: 56, riseSens: 77, fallBack: 79, questionLong: 80, sens: 83,
  psyOct: 88, psy3rd: 89, goaFifth: 90, goaFall: 91 } as const;
export const CIRCLE_PRESETS: CirclePreset[] = [
  //================================================================ ACID (303)
  { name: "Acid — classique 303", style: "Acid", role: "Basse", bpm: 130, root: K.A, oct: 2, scale: SC.minor, swing: 54,
    tip: "La ligne de 303 : tonique, octave sur le « et », tierce mineure et 7e en dessous, des silences ; l'octave glisse et s'accentue sur la dernière double, une mesure sur deux, et monte à la tierce à la 8e",
    line: "1 . 1 8 | . 1 3 . | 1 1 . 8 | 7, . 1 .",
    f: { len: LEN.bar, hits: 16, grid: GR.d16, motif: MO.mineA, accent: AC.off, gate: 45, life: "AAAAAAAA" },
    r: { 7: { life: "·A·A·A·B", ans: CA.last, place: P.d16, glide: true, acc: true, varb: CB.higher, vel: 95 } } },
  { name: "Acid — octaves qui glissent", style: "Acid", role: "Basse", bpm: 132, root: K.F, oct: 2, scale: SC.minor, swing: 52,
    tip: "La tonique martelée et trouée ; les coups des temps partent à l'octave et glissent vers le suivant (le « squelch ») ; la tierce mineure en fin de phrase de 8",
    line: "1 . 1 . | 1 . 1 1 | . 1 . 1 | 1 . 1 .",
    f: { len: LEN.bar, hits: 16, grid: GR.d16, motif: MO.mineA, accent: AC.strong, gate: 40, life: "AAAAAAAA" },
    r: { 7: { life: "AAAAAAAA", ans: CA.strong, place: P.with, glide: true, vel: 90 },
         2: { life: "·······A", ans: CA.last, place: P.with, acc: true, vel: 90 } } },
  { name: "Acid — minimal hypnotique", style: "Acid", role: "Basse", bpm: 128, root: K.C, oct: 2, scale: SC.dorian,
    tip: "Cinq notes courtes, beaucoup de vide ; tous les 4 temps l'octave glisse au contretemps, la 8e mesure elle retombe sur la 7e",
    line: "1 . . 1 | . . 1 . | . 1 . . | 1 . . .",
    f: { len: LEN.bar, hits: 16, grid: GR.d16, motif: MO.mineA, accent: AC.first, gate: 30, life: "AAAAAAAA" },
    r: { 7: { life: "···A···B", ans: CA.last, place: P.e8, glide: true, acc: true, varb: CB.lower, vel: 95 } } },
  { name: "Acid house — jack", style: "Acid", role: "Basse", bpm: 124, root: K.G, oct: 2, scale: SC.minor, swing: 58,
    tip: "Ligne swinguée à la Chicago : tonique, octave, 7e en dessous, tierce ; l'octave glisse sur la dernière double une mesure sur deux",
    line: "1 . 1 . | 8 . 1 . | . 7, . 1 | 3 . 1 .",
    f: { len: LEN.bar, hits: 16, grid: GR.d16, motif: MO.mineA, accent: AC.strong, gate: 50, life: "AAAAAAAA" },
    r: { 7: { life: "·A·A·A·B", ans: CA.last, place: P.d16, glide: true, acc: true, varb: CB.octDown, vel: 90 } } },
  { name: "Acid — polyrythme 3 contre 4", style: "Acid", role: "Basse", bpm: 135, root: K.D, oct: 2, scale: SC.minor,
    tip: "Un motif de 3 doubles (tonique, octave, silence) qui tourne contre la mesure : il ne revient au même endroit qu'après 3 mesures ; la 6te mineure en fin de phrase de 8",
    line: "1 8 .",
    f: { len: LEN.bar, hits: 16, grid: GR.d16, motif: MO.mineA, accent: AC.balanced, gate: 40, life: "AAAAAAAA" },
    r: { 6: { life: "·······A", ans: CA.last, place: P.with, glide: true, acc: true, vel: 90 } } },
  { name: "Acid trance — lead en pédale", style: "Acid", role: "Lead", bpm: 138, root: K.A, oct: 3, scale: SC.minor,
    tip: "Ligne aiguë en pédale d'octave (1-8-7-8, 5-8-7-8…) ; une montée de fin toutes les 4 mesures",
    line: "1 8 7 8 | 5 8 7 8 | 1 8 7 8 | 6 8 7 8",
    f: { len: LEN.bar, hits: 16, grid: GR.d16, motif: MO.mineA, accent: AC.balanced, gate: 50, fper: FP.b4, fges: FG.rise, life: "AAAAAAAA" },
    r: {} },
  //================================================================ PSYTRANCE
  // 3 déc. 2026 (méthode d'Henrico) : la fondamentale porte tout ; les figures enchaînées case par case et la variante B
  // font ressortir le mode (♭2 du phrygien, octave) ; peu ou pas de changement d'accord
  { name: "Psy — basse roulante, la ♭2 qui répond", style: "Psytrance", role: "Basse", bpm: 142, root: K.Fs, oct: 2, scale: SC.phrygian,
    tip: "K b b b : trois doubles après chaque coup de grosse caisse ; toutes les 4 mesures, la première double monte à la ♭2",
    f: { len: LEN.beat, hits: 1, rot: 25, grid: GR.d16, accent: AC.psy, gate: 35, life: "AAABAAAB",
         fig: FX.repeat, val: V.d16, varb: CB.firstUp }, r: {} },
  { name: "Psy — basse full-on (i – ♭II)", style: "Psytrance", role: "Basse", bpm: 145, root: K.E, oct: 2, scale: SC.phrygian, prog: PR.psyII, chord: CH.threeOne,
    tip: "La basse roulante qui passe sur la ♭II la 4e mesure ; la 8e mesure, chaque temps finit à l'octave (1-1-8)",
    f: { len: LEN.beat, hits: 1, rot: 25, grid: GR.d16, accent: AC.psy, gate: 35, life: "AAAAAAAB",
         fig: FX.repeat, val: V.d16, varb: BF(FX.call8) }, r: {} },
  { name: "Psy — basse dark en triolets", style: "Psytrance", role: "Basse", bpm: 148, root: K.D, oct: 2, scale: SC.phrygian,
    tip: "Deux triolets après chaque coup ; une mesure sur deux le dernier passe à la ♭2 puis à l'octave en dessous ; la 8e, rebond d'octave",
    f: { len: LEN.beat, hits: 1, rot: 33.3, grid: GR.tri16, accent: AC.psy, gate: 30, life: "AAAAAAAB",
         fig: FX.stab2, val: V.tri16, chain: 1, figs: [FX.psyRoll, FX.stab2, FX.oct8Down], varb: BF(FX.octBounce) }, r: {} },
  { name: "Psy — lead roulé", style: "Psytrance", role: "Lead", bpm: 143, root: K.A, oct: 3, scale: SC.phrygDom,
    tip: "Deux roulés par mesure : 1-1-2-1, 1-2-1-1, 1-1-8-1, 1-1-3-2 — une mesure chacun ; la 8e mesure, un trille en triples croches",
    f: { len: LEN.bar, hits: 2, grid: GR.d16, accent: AC.psy, gate: 40, life: "AAAAAAAB",
         fig: FX.psy, val: V.d16, chain: 1, figs: [FX.psyRoll, FX.psyOct, FX.psy3rd], varb: BF(FX.trill), valb: V.t32 + 1 }, r: {} },
  { name: "Psy — lead question / réponse", style: "Psytrance", role: "Lead", bpm: 142, root: K.G, oct: 3, scale: SC.phrygian,
    tip: "Deux coups par mesure : question 1-2-5, réponse 5-4-1, question longue, réponse courte ; la 8e mesure, la même à l'octave en triolets",
    f: { len: LEN.bar, hits: 2, grid: GR.d16, accent: AC.first, gate: 45, life: "AAAAAAAB",
         fig: FX.question, val: V.d16, chain: 1, figs: [FX.answer, FX.questionLong, FX.answerShort], varb: CB.octave, valb: V.tri16 + 1 }, r: {} },
  { name: "Psy — squelch, l'octave", style: "Psytrance", role: "Lead", bpm: 145, root: K.F, oct: 3, scale: SC.phrygian,
    tip: "Au contretemps de chaque temps : appel 1-1-8 en triolets, puis rebond 8-1-8 deux mesures sur quatre ; la 8e mesure, saut de quinte",
    f: { len: LEN.bar, hits: 4, rot: 12.5, grid: GR.d16, accent: AC.off, gate: 30, life: "AAAAAAAB",
         fig: FX.call8, val: V.tri16, chain: 2, figs: [FX.octBounceInv], varb: BF(FX.leap5), glide: true }, r: {} },
  { name: "Psy — pluck 1-1-2-1", style: "Psytrance", role: "Pluck / stab", bpm: 140, root: K.C, oct: 3, scale: SC.phrygian,
    tip: "Trois coups en 3-3-2, le roulé psy une mesure sur deux, la note seule l'autre ; la 8e mesure, une cascade",
    f: { len: LEN.bar, hits: 3, grid: GR.d16, accent: AC.first, gate: 30, life: "AAAAAAAB",
         fig: FX.note, val: V.d16, chain: 1, figs: [FX.psy, FX.note, FX.psyOct], varb: BF(FX.cascade) }, r: {} },
  //================================================================ GOA
  { name: "Goa — arpège 1-8-5-8 qui tourne", style: "Goa", role: "Arpège", bpm: 146, root: K.E, oct: 3, scale: SC.phrygDom,
    tip: "Doubles en continu : 1-8-5-8, 1-5-8-5, 8-5-3-5, 1-8-7-5 — une mesure chacun ; la 8e mesure, une cascade en triples croches",
    f: { len: LEN.beat, hits: 1, grid: GR.d16, accent: AC.goa, gate: 40, life: "AAAAAAAB",
         fig: FX.goa, val: V.d16, chain: 1, figs: [FX.goaFifth, FX.goaDesc, FX.goaFall], varb: BF(FX.cascade), valb: V.t32 + 1 }, r: {} },
  { name: "Goa — basse roulante, pédale (i i i ♭II)", style: "Goa", role: "Basse", bpm: 145, root: K.A, oct: 2, scale: SC.phrygDom, prog: PR.goaPedal, chord: CH.bar,
    tip: "K b b b sur la tonique, la 4e mesure sur la ♭II ; toutes les 4 mesures, chaque temps finit à l'octave",
    f: { len: LEN.beat, hits: 1, rot: 25, grid: GR.d16, accent: AC.goa, gate: 35, life: "AAABAAAB",
         fig: FX.repeat, val: V.d16, varb: BF(FX.call8) }, r: {} },
  { name: "Goa — lead oriental", style: "Goa", role: "Lead", bpm: 145, root: K.D, oct: 3, scale: SC.phrygDom,
    tip: "Deux ornements par mesure : gruppetto, broderie inférieure, descente goa, trille ; la 8e mesure, une cascade en triples croches",
    f: { len: LEN.bar, hits: 2, grid: GR.d16, accent: AC.goa, gate: 45, life: "AAAAAAAB",
         fig: FX.gruppetto, val: V.d16, chain: 1, figs: [FX.brodLow, FX.goaDesc, FX.trill], varb: BF(FX.cascade), valb: V.t32 + 1 }, r: {} },
  { name: "Goa — lead acid", style: "Goa", role: "Lead", bpm: 146, root: K.Fs, oct: 3, scale: SC.phrygian,
    tip: "Contretemps : rebond d'octave glissé, rebond inverse, saut de quinte, appel 1-1-8 — une mesure chacun ; la 8e, l'arpège goa",
    f: { len: LEN.bar, hits: 4, rot: 12.5, grid: GR.d16, accent: AC.off, gate: 35, life: "AAAAAAAB", glide: true,
         fig: FX.octBounce, val: V.d16, chain: 1, figs: [FX.octBounceInv, FX.leap5, FX.call8], varb: BF(FX.goa) }, r: {} },
  { name: "Goa — arpège qui descend", style: "Goa", role: "Arpège", bpm: 144, root: K.C, oct: 3, scale: SC.harmMinor,
    tip: "Un arpège par temps : 8-5-3-5 deux mesures, puis la descente 1-8-7-5 deux mesures ; la 8e mesure, une envolée vers l'octave",
    f: { len: LEN.beat, hits: 1, grid: GR.d16, accent: AC.goa, gate: 40, life: "AAAAAAAB",
         fig: FX.goaDesc, val: V.d16, chain: 2, figs: [FX.goaFall], varb: BF(FX.soar) }, r: {} },
  //================================================================ TRANCE
  // les accords de la progression restent ; ce sont les figures de la fondamentale (arpèges, sauts, montées) qui les dessinent
  { name: "Trance — arpège uplifting", style: "Trance", role: "Arpège", bpm: 138, root: K.A, oct: 3, scale: SC.minor, prog: PR.uplift, chord: CH.bar,
    tip: "Un arpège par temps sur VI – III – VII – i : 1-3-5-8, aller-retour, descendant, aller-retour ; la 8e mesure, une fusée en triples croches",
    f: { len: LEN.beat, hits: 1, grid: GR.d16, accent: AC.trance, gate: 40, life: "AAAAAAAB",
         fig: FX.arp1358, val: V.d16, chain: 1, figs: [FX.arpBack, FX.arpDownLong, FX.arpBack], varb: BF(FX.fusee), valb: V.t32 + 1 }, r: {} },
  { name: "Trance — basse offbeat", style: "Trance", role: "Basse", bpm: 138, root: K.F, oct: 2, scale: SC.minor, prog: PR.trance, chord: CH.bar,
    tip: "Une double au contretemps, la fondamentale de chaque accord (i – VI – III – VII) ; la 8e mesure monte à l'octave",
    f: { len: LEN.beat, hits: 1, rot: 50, grid: GR.d16, accent: AC.off, gate: 40, life: "AAAAAAAB",
         fig: FX.note, val: V.d16, varb: BF(FX.oct18) }, r: {} },
  { name: "Trance — basse roulante", style: "Trance", role: "Basse", bpm: 140, root: K.D, oct: 2, scale: SC.minor, prog: PR.trance2, chord: CH.two,
    tip: "Trois doubles après chaque coup de grosse caisse, i – VI – VII – i ; toutes les 4 mesures, la dernière double monte à l'octave",
    f: { len: LEN.beat, hits: 1, rot: 25, grid: GR.d16, accent: AC.trance, gate: 35, life: "AAABAAAB",
         fig: FX.repeat, val: V.d16, varb: BF(FX.call8) }, r: {} },
  { name: "Trance — pluck 3-3-2, les sauts", style: "Trance", role: "Pluck / stab", bpm: 138, root: K.G, oct: 3, scale: SC.minor, prog: PR.trance, chord: CH.bar,
    tip: "Trois coups en 3-3-2 ; chaque mesure un saut dans l'accord : tierce, quinte, rebond d'octave, quinte ; la 8e mesure, l'arpège 3-5-8",
    f: { len: LEN.bar, hits: 3, grid: GR.d16, accent: AC.trance, gate: 35, life: "AAAAAAAB",
         fig: FX.leap3, val: V.d16, chain: 1, figs: [FX.leap5, FX.octBounce, FX.leap5], varb: BF(FX.riseArp) }, r: {} },
  { name: "Trance — lead question / réponse", style: "Trance", role: "Lead", bpm: 138, root: K.E, oct: 3, scale: SC.minor, prog: PR.epic, chord: CH.two,
    tip: "Deux phrases par mesure en croches : question longue 1-3-5-4, retombée 5-4-3-1, question 1-2-5, réponse 5-4-1 ; la 8e mesure, une envolée en triolets",
    f: { len: LEN.bar, hits: 2, grid: GR.d16, accent: AC.first, gate: 60, life: "AAAAAAAB",
         fig: FX.questionLong, val: V.e8, chain: 1, figs: [FX.fallBack, FX.question, FX.answer], varb: BF(FX.soar), valb: V.tri16 + 1 }, r: {} },
  { name: "Trance — lead à la sensible", style: "Trance", role: "Lead", bpm: 140, root: K.B, oct: 3, scale: SC.harmMinor, prog: PR.harm, chord: CH.bar,
    tip: "Mineur harmonique (i – iv – VI – V) : montée par la sensible, envolée 5-6-7-8, retombée, sensible 7-8 ; la 8e mesure à l'octave",
    f: { len: LEN.bar, hits: 2, grid: GR.d16, accent: AC.first, gate: 60, life: "AAAAAAAB",
         fig: FX.riseSens, val: V.e8, chain: 1, figs: [FX.soar, FX.fallBack, FX.sens], varb: CB.octave }, r: {} },
  { name: "Trance — porte (gate) sur accords", style: "Trance", role: "Nappe", bpm: 138, root: K.E, oct: 3, scale: SC.minor, prog: PR.trance2, chord: CH.two,
    tip: "Accords hachés en doubles (la « porte » trance x.xx.xx.) qui suivent i – VI – VII – i, deux mesures par accord",
    f: { len: LEN.half, hits: 5, grid: GR.d16, gate: 35, life: "AAAAAAAA" },
    r: { 2: { life: "AAAAAAAA", place: P.with, vel: 75 }, 4: { life: "AAAAAAAA", place: P.with, vel: 70 }, 7: { life: "AAAAAAAA", place: P.with, vel: 60 } } },
  //================================================================ HARDCORE
  { name: "Hardcore — stab offbeat", style: "Hardcore", role: "Pluck / stab", bpm: 175, root: K.A, oct: 3, scale: SC.harmMinor, prog: PR.harm, chord: CH.bar,
    tip: "Accord mineur plaqué sur chaque contretemps (mainstream), i – iv – VI – V du mineur harmonique (le V majeur relance)",
    f: { len: LEN.beat, hits: 1, rot: 50, grid: GR.d16, gate: 45, life: "AAAAAAAA" },
    r: { 2: { life: "AAAAAAAA", place: P.with, vel: 80 }, 4: { life: "AAAAAAAA", place: P.with, vel: 75 } } },
  { name: "Hardcore mainstream — lead chanté", style: "Hardcore", role: "Lead", bpm: 175, root: K.A, oct: 4, scale: SC.harmMinor,
    tip: "Une mélodie en croches qu'on chante, sur deux mesures (1-1-3-5, 3-1, 7 en dessous, 2-1) ; la dernière note monte à la quinte une phrase sur deux (question) puis retombe sur la tonique (réponse)",
    line: "1 . 1 3 | 5 . 3 1 | 7, . 7, 1 | 2 . 1 .", ret: CR.last, retL: 4, lifeLen: 1,
    f: { len: LEN.twoBars, hits: 16, grid: GR.e8, motif: MO.mineA, gate: 70, life: "AAAAAAAA" },
    r: {} },
  { name: "Hardcore — lead offbeat à l'octave", style: "Hardcore", role: "Lead", bpm: 172, root: K.C, oct: 4, scale: SC.minor, prog: PR.trance, chord: CH.bar,
    tip: "Une note sur chaque contretemps qui saute d'octave une fois sur deux, et suit i – VI – III – VII",
    f: { len: LEN.beat, hits: 1, rot: 50, grid: GR.d16, motif: MO.octJump, gate: 50, life: "AAAAAAAA" },
    r: {} },
  { name: "Frenchcore — lead joyeux (majeur)", style: "Hardcore", role: "Lead", bpm: 195, root: K.C, oct: 4, scale: SC.major, prog: PR.major, chord: CH.bar,
    tip: "En majeur : arpège chanté en croches (1-3-5-3-8-5-3-5) sur I – V – vi – IV ; une fin de phrase qui monte toutes les 4 mesures",
    line: "1 3 5 3 8 5 3 5",
    f: { len: LEN.bar, hits: 8, grid: GR.e8, motif: MO.mineA, gate: 60, fper: FP.b4, fges: FG.rise, life: "AAAAAAAA" },
    r: {} },
  { name: "Hardcore — screech uptempo", style: "Hardcore", role: "Lead", bpm: 200, root: K.E, oct: 3, scale: SC.phrygian,
    tip: "Tonique et octave en doubles trouées ; l'octave glisse sur la dernière note, la ♭2 en fin de phrase",
    line: "1 . 8 . | 1 . 8 1 | . 8 . 1 | 8 . 1 .",
    f: { len: LEN.bar, hits: 16, grid: GR.d16, motif: MO.mineA, accent: AC.strong, gate: 40, life: "AAAAAAAA" },
    r: { 7: { life: "·A·A·A·A", ans: CA.last, place: P.d16, glide: true, acc: true, vel: 95 }, 1: { life: "·······A", ans: CA.first, place: P.with, vel: 90 } } },
  { name: "Hardcore — arpège en triolets", style: "Hardcore", role: "Arpège", bpm: 170, root: K.A, oct: 4, scale: SC.harmMinor, prog: PR.harm, chord: CH.bar,
    tip: "Arpège 1-3-5 en triolets de croches qui suit i – iv – VI – V",
    f: { len: LEN.beat, hits: 3, grid: GR.tri8, motif: MO.arp135, gate: 50, life: "AAAAAAAA" },
    r: {} },
  // 3 déc. 2026 (Henrico) : hardcore et frenchcore bougent moins — trois mesures pareilles, la 4e change
  { name: "Hardcore — offbeat, la 4e bouge", style: "Hardcore", role: "Lead", bpm: 175, root: K.A, oct: 3, scale: SC.harmMinor,
    tip: "La note au contretemps de chaque temps, trois mesures pareilles ; la 4e, une envolée 5-6-7-8 en triolets",
    f: { len: LEN.bar, hits: 4, rot: 12.5, grid: GR.d16, accent: AC.off, gate: 50, life: "AAABAAAB",
         fig: FX.note, val: V.e8, varb: BF(FX.soar), valb: V.tri16 + 1 }, r: {} },
  { name: "Frenchcore — basse offbeat, la 4e saute", style: "Hardcore", role: "Basse", bpm: 200, root: K.F, oct: 2, scale: SC.major,
    tip: "Contretemps, trois mesures pareilles ; la 4e, un saut de tierce en triples croches",
    f: { len: LEN.bar, hits: 4, rot: 12.5, grid: GR.d16, accent: AC.off, gate: 40, life: "AAABAAAB",
         fig: FX.note, val: V.d16, varb: BF(FX.leap3), valb: V.t32 + 1 }, r: {} },
  { name: "Hardcore — chant 1-1-6-5, réponse à la 4e", style: "Hardcore", role: "Lead", bpm: 172, root: K.D, oct: 3, scale: SC.harmMinor,
    tip: "Le chant 1-1-6-5 deux fois par mesure, trois mesures ; la 4e répond 1-3-2-1",
    f: { len: LEN.bar, hits: 2, grid: GR.d16, accent: AC.strong, gate: 55, life: "AAABAAAB",
         fig: FX.song, val: V.e8, varb: BF(FX.answerShort) }, r: {} },
  //================================================================ TECHNO
  // 3 déc. 2026 (méthode d'Henrico) : la fondamentale seule, toute en A, et un enchaînement de sauts case par case
  // (tierce → quarte → octave → quarte…), sans changer de tonalité ; la variante B (autre figure, triolets, quadruples)
  // en fin de phrase ; au plus une octave ou une tierce à côté, ou deux accords simples (i – ♭VII)
  { name: "Techno — sauts qui tournent (3ce, 4te, 8ve)", style: "Techno", role: "Basse", bpm: 128, root: K.A, oct: 2, scale: SC.minor,
    tip: "Deux coups par mesure au contretemps ; chaque mesure son saut : tierce, quarte, octave, quarte ; la 8e mesure tombe à l'octave en dessous",
    f: { len: LEN.bar, hits: 2, rot: 12.5, grid: GR.d16, accent: AC.first, gate: 35, life: "AAAAAAAB",
         fig: FX.leap3, val: V.d16, chain: 1, figs: [FX.leap4, FX.octBounce, FX.leap4], varb: BF(FX.oct8Down) }, r: {} },
  { name: "Techno — offbeat et 7e en dessous", style: "Techno", role: "Basse", bpm: 130, root: K.F, oct: 2, scale: SC.minor,
    tip: "La basse au contretemps de chaque temps ; une mesure sur deux elle passe par la 7e puis la quinte en dessous ; la 8e, un appel à l'octave",
    f: { len: LEN.bar, hits: 4, rot: 12.5, grid: GR.d16, accent: AC.off, gate: 30, life: "AAAAAAAB",
         fig: FX.note, val: V.d16, chain: 1, figs: [FX.sev7Down, FX.note, FX.fifthDown], varb: BF(FX.call8) }, r: {} },
  { name: "Techno — appels 1-1-5 / 1-1-8", style: "Techno", role: "Lead", bpm: 130, root: K.D, oct: 3, scale: SC.minor,
    tip: "Deux appels par mesure en doubles : à la quinte, à l'octave, à la quinte, puis trois notes et l'octave ; la 8e mesure monte d'une octave en triolets",
    f: { len: LEN.bar, hits: 2, grid: GR.d16, accent: AC.first, gate: 40, life: "AAAAAAAB",
         fig: FX.call5, val: V.d16, chain: 1, figs: [FX.call8, FX.call5, FX.callLong8], varb: CB.octave, valb: V.tri16 + 1 }, r: {} },
  { name: "Techno — riff 1-7-1-5 qui tourne", style: "Techno", role: "Basse", bpm: 134, root: K.A, oct: 2, scale: SC.minor,
    tip: "Le riff 1-7↓-1-5 deux fois par mesure, puis 3-1-1-7↓ deux mesures ; la 8e mesure, le riff acid 1-7↓-1-8",
    f: { len: LEN.bar, hits: 2, rot: 12.5, grid: GR.d16, accent: AC.first, gate: 35, life: "AAAAAAAB",
         fig: FX.techno1715, val: V.d16, chain: 2, figs: [FX.techno3117], varb: BF(FX.acid7) }, r: {} },
  { name: "Techno — hypnotique, la quinte", style: "Techno", role: "Basse", bpm: 128, root: K.E, oct: 2, scale: SC.minor,
    tip: "Trois coups en 3-3-2 ; une mesure sur deux, saut de quinte ou octave en dessous ; la 8e mesure, saut de septième",
    f: { len: LEN.bar, hits: 3, grid: GR.d16, accent: AC.first, gate: 25, life: "AAAAAAAB",
         fig: FX.note, val: V.d16, chain: 1, figs: [FX.leap5, FX.note, FX.oct8Down], varb: BF(FX.leap7) }, r: {} },
  { name: "Techno — rebond et octave", style: "Techno", role: "Basse", bpm: 130, root: K.G, oct: 2, scale: SC.minor,
    tip: "Contretemps de chaque temps ; saut de tierce, puis de quarte, une mesure sur deux ; l'octave glissée répond toutes les 4 mesures ; la 8e mesure se répète en quadruples croches",
    f: { len: LEN.bar, hits: 4, rot: 12.5, grid: GR.d16, accent: AC.off, gate: 30, life: "AAAAAAAB",
         fig: FX.note, val: V.d16, chain: 1, figs: [FX.leap3, FX.note, FX.leap4], varb: BF(FX.repeat4), valb: V.q64 + 1 },
    r: { 7: { life: "···A···A", ans: CA.last, place: P.off, glide: true, vel: 80 } } },
  { name: "Techno — tierce en réponse", style: "Techno", role: "Lead", bpm: 126, root: K.C, oct: 3, scale: SC.minor,
    tip: "Deux coups par mesure : saut d'octave, note, saut de quinte, note ; la tierce répond une mesure sur deux ; la 8e mesure en triolets",
    f: { len: LEN.bar, hits: 2, grid: GR.d16, accent: AC.first, gate: 45, life: "AAAAAAAB",
         fig: FX.oct18, val: V.e8, chain: 1, figs: [FX.note, FX.leap5, FX.note], varb: CB.triplet },
    r: { 2: { life: "·A·A·A·B", ans: CA.last, place: P.e8, varb: CB.octave, vel: 70 } } },
  { name: "Techno — deux accords (i – ♭VII)", style: "Techno", role: "Basse", bpm: 128, root: K.A, oct: 2, scale: SC.minor, prog: PR.techno, chord: CH.two,
    tip: "La tonique puis la ♭VII, deux mesures chacune ; contretemps, saut de tierce et d'octave en alternance ; la 8e mesure, une envolée 5-6-7-8 en triolets",
    f: { len: LEN.bar, hits: 4, rot: 12.5, grid: GR.d16, accent: AC.off, gate: 30, life: "AAAAAAAB",
         fig: FX.note, val: V.d16, chain: 1, figs: [FX.leap3, FX.note, FX.oct18], varb: BF(FX.soar), valb: V.tri16 + 1 }, r: {} },
  { name: "Hard techno — quinte et octave en dessous", style: "Techno", role: "Basse", bpm: 150, root: K.E, oct: 2, scale: SC.phrygian,
    tip: "Contretemps serrés ; quinte en dessous et octave en dessous une mesure sur deux ; la 8e mesure se répète en triples croches",
    f: { len: LEN.bar, hits: 4, rot: 12.5, grid: GR.d16, accent: AC.off, gate: 25, life: "AAAAAAAB",
         fig: FX.note, val: V.d16, chain: 1, figs: [FX.fifthDown, FX.note, FX.oct8Down], varb: BF(FX.repeat4), valb: V.t32 + 1 }, r: {} },
  //================================================================ HARDTEK / FREE PARTY
  { name: "Hardtek — basse offbeat octave", style: "Hardtek", role: "Basse", bpm: 180, root: K.E, oct: 2, scale: SC.minor,
    tip: "Une double sur chaque contretemps ; les temps 2 et 4 montent à l'octave ; la 7e en dessous en fin de phrase",
    f: { len: LEN.beat, hits: 1, rot: 50, grid: GR.d16, gate: 45, life: "AAAAAAAA" },
    r: { 7: { life: "AAAAAAAA", ans: CA.everyOther, place: P.with, vel: 90 } } },
  { name: "Hardtek — basse roulante ..xx", style: "Hardtek", role: "Basse", bpm: 178, root: K.D, oct: 2, scale: SC.minor,
    tip: "Deux doubles sur la fin de chaque temps ; l'octave remplace la dernière une mesure sur deux, la ♭7 à la 8e",
    line: ". . 1 1 | . . 1 1 | . . 1 1 | . . 1 1",
    f: { len: LEN.bar, hits: 16, grid: GR.d16, motif: MO.mineA, accent: AC.first, gate: 40, life: "AAAAAAAA" },
    r: { 7: { life: "·A·A·A·B", ans: CA.last, place: P.with, varb: CB.lower, vel: 90 } } },
  { name: "Tribe — acid roulante", style: "Hardtek", role: "Basse", bpm: 175, root: K.E, oct: 2, scale: SC.minor,
    tip: "Acid en doubles serrées (tonique, octave, tierce mineure, 7e en dessous), quelques notes qui sautent ; l'octave glisse sur la dernière ; un roulement en fin de phrase de 8",
    line: "1 1 8 1 | 1 3 1 1 | 1 8 1 7, | 1 1 3 1",
    f: { len: LEN.bar, hits: 16, grid: GR.d16, motif: MO.mineA, accent: AC.tribe, prob: 88, gate: 35, fper: FP.b8, fges: FG.roll, life: "AAAAAAAA" },
    r: { 7: { life: "·A·A·A·B", ans: CA.last, place: P.d16, glide: true, acc: true, varb: CB.higher, vel: 95 } } },
  { name: "Hardtek — stab galop", style: "Hardtek", role: "Pluck / stab", bpm: 180, root: K.A, oct: 3, scale: SC.minor,
    tip: "Quinte et octave plaquées en galop (x.xx) sur chaque temps",
    line: "1 . 1 1 | 1 . 1 1 | 1 . 1 1 | 1 . 1 1",
    f: { len: LEN.bar, hits: 16, grid: GR.d16, motif: MO.mineA, accent: AC.gallop, gate: 30, life: "AAAAAAAA" },
    r: { 4: { life: "AAAAAAAA", place: P.with, vel: 75 }, 7: { life: "AAAAAAAA", place: P.with, vel: 70 } } },
  { name: "Tekno mentale — lead phrygien", style: "Hardtek", role: "Lead", bpm: 182, root: K.E, oct: 4, scale: SC.phrygian,
    tip: "Doubles trouées sur la tonique et la ♭2, l'octave en fin de mesure ; accents tribe",
    line: "1 2 1 . | 1 2 1 . | 1 . 2 . | 1 8 . .",
    f: { len: LEN.bar, hits: 16, grid: GR.d16, motif: MO.mineA, accent: AC.tribe, gate: 40, life: "AAAAAAAA" },
    r: {} },
  { name: "Acidcore — octave qui glisse", style: "Hardtek", role: "Lead", bpm: 190, root: K.Fs, oct: 3, scale: SC.phrygian,
    tip: "Tonique martelée en doubles, l'octave glissée et accentuée sur la dernière note ; la ♭2 doublée une phrase sur deux",
    line: "1 1 . 1 | 1 . 1 1 | . 1 1 . | 1 . 1 1",
    f: { len: LEN.bar, hits: 16, grid: GR.d16, motif: MO.mineA, accent: AC.tribe, gate: 35, life: "AAAAAAAA" },
    r: { 7: { life: "AAAAAAAA", ans: CA.last, place: P.with, glide: true, acc: true, vel: 95 }, 1: { life: "···A···A", ans: CA.first, place: P.with, fig: CF.doubled, vel: 85 } } },
  //================================================================ PIANO / GUITARE (4 déc. 2026, Henrico : accords plaqués, toutes les notes)
  // Pour le piano de concert, le piano électrique et les deux guitares (les guitares rejouent les accords « comme un
  // guitariste »). Accords brisés et motifs écrits en degrés depuis la fondamentale de l'accord en cours (ils suivent
  // la progression). Modèles génériques (compétence « Écriture mélodique » § 5.5).
  { name: "Piano — ballade, accords brisés", style: "Piano", role: "Piano / guitare", bpm: 72, root: K.C, oct: 2, scale: SC.major, prog: PR.major, chord: CH.bar,
    tip: "La main gauche brise l'accord en croches (1-5-8-10-8-5-8-10) sur I – V – vi – IV ; la dernière mesure de la phrase remonte à la 6te",
    line: "1 5 8 10 8 5 8 10", ret: CR.last, retL: 6,
    f: { len: LEN.bar, hits: 8, grid: GR.e8, motif: MO.mineA, gate: 95, life: "AAAAAAAA" },
    r: { 7: { life: "AAAAAAAA", place: P.with, vel: 62, gate: 95 }, 2: { life: "·A·A·A·A", ans: CA.first, place: P.off, vel: 58, gate: 90 } } },
  { name: "Piano — pop, accords plaqués", style: "Piano", role: "Piano / guitare", bpm: 96, root: K.G, oct: 3, scale: SC.major, prog: PR.major, chord: CH.bar,
    tip: "L'accord entier plaqué en croches régulières (main droite), la basse au premier temps ; l'accent sur les temps",
    f: { len: LEN.beat, hits: 2, grid: GR.e8, accent: AC.strong, gate: 80, life: "AAAAAAAA" },
    r: { 2: { life: "AAAAAAAA", place: P.with, vel: 72, gate: 80 }, 4: { life: "AAAAAAAA", place: P.with, vel: 70, gate: 80 }, 7: { life: "AAAAAAAA", place: P.with, vel: 66, gate: 80 } } },
  { name: "Piano — house (3-3-2, septièmes)", style: "Piano", role: "Piano / guitare", bpm: 124, root: K.F, oct: 3, scale: SC.minor, prog: PR.dub, chord: CH.two, sev: true,
    tip: "Accords de septième plaqués sur le rythme 3-3-2 (croches pointées), i – iv deux mesures chacun : le piano house",
    f: { len: LEN.half, hits: 3, grid: GR.d16, accent: AC.first, gate: 45, life: "AAAAAAAA" },
    r: { 2: { life: "AAAAAAAA", place: P.with, vel: 80, gate: 45 }, 4: { life: "AAAAAAAA", place: P.with, vel: 76, gate: 45 }, 6: { life: "AAAAAAAA", place: P.with, vel: 72, gate: 45 } } },
  { name: "Piano — Alberti (grave, aigu, milieu, aigu)", style: "Piano", role: "Piano / guitare", bpm: 88, root: K.D, oct: 3, scale: SC.major, prog: PR.major, chord: CH.bar,
    tip: "La basse d'Alberti en doubles croches : 1-5-3-5 sur chaque temps, qui suit I – V – vi – IV",
    line: "1 5 3 5 1 5 3 5 1 5 3 5 1 5 3 5",
    f: { len: LEN.bar, hits: 16, grid: GR.d16, motif: MO.mineA, accent: AC.strong, gate: 70, life: "AAAAAAAA" }, r: {} },
  { name: "Piano — électro-jazz (accords de 7e)", style: "Piano", role: "Piano / guitare", bpm: 110, root: K.A, oct: 3, scale: SC.dorian, prog: PR.dub, chord: CH.bar, sev: true, swing: 58,
    tip: "Accords de septième en dorien, i – iv, plaqués en syncope (1, le « et » du 2, le 4) avec du swing : électro-jazz, nu-jazz",
    f: { len: LEN.bar, hits: 3, grid: GR.e8, rot: 0, accent: AC.first, gate: 55, life: "AAAAAAAA" },
    r: { 2: { life: "AAAAAAAA", place: P.with, vel: 74, gate: 55 }, 4: { life: "AAAAAAAA", place: P.with, vel: 70, gate: 55 }, 6: { life: "AAAAAAAA", place: P.with, vel: 72, gate: 55 }, 1: { life: "···A···A", ans: CA.last, place: P.d16, fig: CF.appog, vel: 60 } } },
  { name: "Guitare — grattage pop (bas, bas-haut…)", style: "Guitare", role: "Piano / guitare", bpm: 100, root: K.G, oct: 3, scale: SC.major, prog: PR.major, chord: CH.bar,
    tip: "Les accords grattés en croches sur le rythme pop x.xx.xx. (la guitare les rejoue comme un guitariste, réglez « Sens » sur Alterné pour l'aller-retour)",
    f: { len: LEN.bar, hits: 5, grid: GR.e8, accent: AC.first, gate: 85, life: "AAAAAAAA" },
    r: { 2: { life: "AAAAAAAA", place: P.with, vel: 78, gate: 85 }, 4: { life: "AAAAAAAA", place: P.with, vel: 76, gate: 85 }, 7: { life: "AAAAAAAA", place: P.with, vel: 74, gate: 85 } } },
  { name: "Guitare — arpège aux doigts", style: "Guitare", role: "Piano / guitare", bpm: 84, root: K.E, oct: 2, scale: SC.minor, prog: PR.descent, chord: CH.bar,
    tip: "Basse, puis les cordes aiguës en croches (1-5-8-10-8-5-8-10) sur i – III – VII – VI : la ballade aux doigts",
    line: "1 5 8 10 8 5 8 10",
    f: { len: LEN.bar, hits: 8, grid: GR.e8, motif: MO.mineA, gate: 98, life: "AAAAAAAA" }, r: {} },
  { name: "Guitare — picking pouce alterné", style: "Guitare", role: "Piano / guitare", bpm: 96, root: K.C, oct: 2, scale: SC.major, prog: PR.major, chord: CH.bar,
    tip: "Le pouce alterne la basse (1 puis 5) sur les temps, les doigts jouent la 10e et l'octave sur les contretemps (picking folk)",
    line: "1 10 5 8 1 10 5 8",
    f: { len: LEN.bar, hits: 8, grid: GR.e8, motif: MO.mineA, accent: AC.strong, gate: 98, life: "AAAAAAAA" }, r: {} },
  { name: "Guitare — contretemps (reggae, funk)", style: "Guitare", role: "Piano / guitare", bpm: 92, root: K.A, oct: 3, scale: SC.minor, prog: PR.dub, chord: CH.bar,
    tip: "L'accord court et étouffé sur chaque contretemps (le « skank ») ; i – iv",
    f: { len: LEN.beat, hits: 1, rot: 50, grid: GR.d16, gate: 25, life: "AAAAAAAA" },
    r: { 2: { life: "AAAAAAAA", place: P.with, vel: 80, gate: 25 }, 4: { life: "AAAAAAAA", place: P.with, vel: 78, gate: 25 }, 7: { life: "AAAAAAAA", place: P.with, vel: 74, gate: 25 } } },
  { name: "Guitare — andalouse (flamenca)", style: "Guitare", role: "Piano / guitare", bpm: 104, root: K.A, oct: 2, scale: SC.minor, prog: PR.andalusian, chord: CH.bar,
    tip: "La descente andalouse i – VII – VI – v en accords grattés sur chaque temps, la dernière mesure de la phrase en coups doublés (rasgueado)",
    f: { len: LEN.bar, hits: 4, grid: GR.e8, accent: AC.first, gate: 70, life: "AAAAAAAB", varb: CB.doubled },
    r: { 2: { life: "AAAAAAAA", place: P.with, vel: 80, gate: 70 }, 4: { life: "AAAAAAAA", place: P.with, vel: 78, gate: 70 }, 7: { life: "AAAAAAAA", place: P.with, vel: 74, gate: 70 } } },
];
export const CIRCLE_STYLES = [...new Set(CIRCLE_PRESETS.map((p) => p.style))];

const LIFE_OF = (s: string) => Array.from({ length: 8 }, (_, i) => (s[i] === "A" ? 1 : s[i] === "B" ? 2 : 0));

/** Valeurs réelles qu'écrit un préréglage du cercle : d'abord TOUT l'Orbitorium mélodique à son départ (sauf la marche),
    puis le préréglage. defs : [id, valeur de départ] des réglages du module. */
export function circlePresetValues(p: CirclePreset, defs: [string, number][] = []): [string, number][] {
  const out = new Map<string, number>();
  for (const [id, v] of defs) if (id.startsWith("om") && id !== "omon") out.set(id, v);
  const put = (id: string, v: number) => out.set(id, v);
  put("omcircle", 1); put("omroot", p.root); put("omoct", p.oct); put("omscale", p.scale); put("omscaleonly", 1); put("omswing", p.swing ?? 50);
  put("omprog", p.prog ?? 0); put("omchord", p.chord ?? 1); put("om7th", p.sev ? 1 : 0);
  put("omret", p.ret ?? 0); put("omretf", p.retF ?? 0); put("omretl", p.retL ?? 0); put("omlife", p.lifeLen ?? 0);
  const note = (k: number, c: CNote | undefined) => {
    const id = `om${k + 1}c`;
    put(`${id}moth`, c?.moth ?? 0); put(`${id}ans`, c?.ans ?? 0); put(`${id}place`, c?.place ?? (k === 0 ? 0 : P.d16)); put(`${id}fig`, c?.fig ?? 0);
    put(`${id}val`, c?.val ?? V.d16); put(`${id}glide`, c?.glide ? 1 : 0); put(`${id}varb`, c?.varb ?? (k === 0 ? CB.firstUp : CB.higher)); put(`${id}acc`, c?.acc ? 1 : 0);
    LIFE_OF(c?.life ?? "").forEach((v, i) => put(`${id}l${i + 1}`, v));
    put(`${id}chain`, Math.max(0, CHAIN_CELLS.indexOf(c?.chain ?? 0))); put(`${id}valb`, c?.valb ?? 0); for (let j = 2; j <= 4; ++j) put(`${id}ans${j}`, c?.anss?.[j - 2] !== undefined ? c.anss[j - 2] + 1 : 0);
    for (let j = 0; j < 3; ++j) put(`${id}fig${j + 2}`, c?.figs?.[j] !== undefined ? c.figs[j] + 1 : 0);
    put(`om${k + 1}vel`, c?.vel ?? (k === 0 ? 100 : 75)); put(`om${k + 1}gate`, c?.gate ?? 60); put(`om${k + 1}mute`, 0); put(`om${k + 1}solo`, 0);
  };
  note(0, p.f);
  for (let k = 1; k < 8; ++k) note(k, p.r[k as 1]);
  const f = p.f;
  put("om1note", 0); put("om1len", f.len); put("om1hits", f.hits); put("om1rot", f.rot ?? 0); put("om1grid", f.grid ?? 0); put("om1acc", f.accent ?? 0);
  put("om1prob", f.prob ?? 100); put("om1motif", f.motif ?? 0); put("om1amb", f.amb ?? 4); put("om1follow", f.follow ?? 1); put("om1shift", f.shift ?? 0);
  put("om1fper", f.fper ?? 0); put("om1fges", f.fges ?? 0); put("om1fmot", f.fmot ?? 0); put("om1when", f.when ?? 0);
  // Mon motif A / B : la ligne de la fondamentale
  for (const [w, line] of [["a", p.line], ["b", p.lineB]] as const) {
    if (!line) continue;
    const v = ml(line).slice(0, 16);
    put(`omcm${w}len`, v.length);
    for (let i = 0; i < 16; ++i) put(`omcm${w}${i + 1}`, v[i] ?? 0);
  }
  return [...out.entries()];
}

/** 3 déc. 2026 (Henrico) : les figures rangées par familles dans les menus (l'ordre des réglages ne change pas). */
export const FIG_GROUPS: { name: string; figs: number[] }[] = [
  { name: "Note et répétitions", figs: [0, 56, 1, 61, 9] },
  { name: "Appels (la note, puis un saut)", figs: [44, 62, 63, 64, 65, 66, 67, 68, 69] },
  { name: "Montées et gammes", figs: [2, 77, 10, 78, 12, 47, 29, 31, 32, 34] },
  { name: "Descentes", figs: [4, 11, 79, 13, 45, 30, 33, 35, 60] },
  { name: "Arpèges", figs: [3, 14, 15, 16, 17, 18, 19, 46] },
  { name: "Sauts et octaves", figs: [37, 38, 7, 36, 76, 70, 40, 39, 75, 71, 41, 72, 73, 74, 58] },
  { name: "Ornements (broderies, trilles, appoggiatures)", figs: [5, 20, 21, 22, 23, 6, 24, 25, 8, 26, 27, 28, 83] },
  { name: "Phrases", figs: [42, 43, 80, 82, 81, 59, 57] },
  { name: "Styles (techno, acid, psy, goa, tekno, hoover)", figs: [84, 85, 48, 49, 50, 86, 87, 51, 52, 88, 89, 53, 54, 90, 91, 92, 93, 55] },
];

/** Groupes d'un menu qui contient la liste des figures (figure A, enchaînement, variante B, retour du motif) ;
    null pour tout autre menu. Les choix d'avant les figures (« — », transformations) forment le premier groupe. */
export function figureChoiceGroups(choices: readonly string[]): { name: string; items: number[] }[] | null {
  const off = choices.length - N_FIGS;
  if (![0, 1, N_TRANS, N_RET].includes(off) || !/doubl/i.test(String(choices[off + 9] ?? ""))) return null;
  const out: { name: string; items: number[] }[] = [];
  if (off > 0) out.push({ name: off === N_TRANS ? "Transformations" : off === N_RET ? "Changements de note" : "", items: Array.from({ length: off }, (_, i) => i) });
  for (const g of FIG_GROUPS) out.push({ name: g.name, items: g.figs.filter((f) => f < N_FIGS).map((f) => f + off) });
  const seen = new Set(out.flatMap((g) => g.items));
  const rest = Array.from({ length: choices.length }, (_, i) => i).filter((i) => !seen.has(i));
  if (rest.length) out.push({ name: "Autres", items: rest });
  return out;
}
