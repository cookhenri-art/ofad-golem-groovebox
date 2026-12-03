// Groovebox — OFAD — AGPL-3.0-or-later
// Orbitorium v2 (28 nov. 2026, soir ; v3 le 29 nov. : pas et décalage des motifs, nouveaux motifs et progressions) :
// le générateur des coups, recopié À L'IDENTIQUE du moteur
// (src/instruments/Orbitorium.h, tourHits) pour « Imprimer dans le pattern » et pour les marques de l'écran.
// Toute modification d'un côté doit être reportée de l'autre (même ordre de calcul, mêmes tirages).

/** Gammes (demi-tons depuis la tonique), comme le moteur. */
export const SCALES: number[][] = [[0, 2, 4, 5, 7, 9, 11], [0, 2, 3, 5, 7, 8, 10], [0, 2, 3, 5, 7, 8, 11], [0, 2, 3, 5, 7, 9, 10], [0, 1, 3, 5, 7, 8, 10],
  [0, 2, 4, 6, 7, 9, 11], [0, 2, 4, 5, 7, 9, 10], [0, 1, 4, 5, 7, 8, 10], [0, 2, 4, 7, 9], [0, 3, 5, 7, 10], [0, 3, 5, 6, 7, 10], [0, 2, 4, 6, 8, 10],
  [0, 2, 3, 7, 8], [0, 1, 5, 7, 8], [0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11],
  // 29 nov. 2026 : gammes du monde (à la fin, comme le moteur)
  [0, 2, 5, 7, 10], [0, 1, 3, 7, 8], [0, 1, 3, 6, 7, 8, 10], [0, 2, 3, 7, 9], [0, 1, 5, 6, 10], [0, 2, 5, 7, 9], [0, 4, 5, 7, 11],
  [0, 1, 4, 5, 7, 8, 11], [0, 1, 3, 6, 7, 8, 11], [0, 2, 3, 6, 7, 8, 11], [0, 1, 4, 5, 6, 8, 11], [0, 1, 3, 5, 7, 8, 11],
  [0, 2, 3, 5, 7, 9, 11], [0, 1, 3, 5, 6, 8, 10], [0, 1, 4, 6, 8, 10, 11], [0, 2, 3, 5, 6, 8, 9, 11], [0, 2, 4, 5, 7, 9, 10, 11],
  [0, 2, 4, 6, 9, 10]];
export const degreeSemis = (scale: number, deg: number) => {
  const sc = SCALES[Math.max(0, Math.min(SCALES.length - 1, scale))];
  const o = Math.floor(deg / sc.length);
  return o * 12 + sc[deg - o * sc.length];
};
/** Longueur du cycle en noires (-1 : libre). */
export const LEN_Q = [0.25, 0.5, 1, 2, 3, 4, 5, 6, 7, 8, 12, 16, 32, 64, -1];
export const FREE = 14;
export const GRID_SPQ = [0, 2, 4, 8, 3, 6];
export const PHRASE = [2, 4, 8, 16];
export const CHORD_Q = [2, 4, 8, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16];
/** 3 déc. 2026 : rythmes irréguliers (accords, tonalités), en noires, comme le moteur. */
export const RHYTHM_PATS: number[][] = [[4, 4, 8], [8, 4, 4], [4, 4, 4, 2, 2], [4, 4, 2, 2], [8, 8, 4, 4], [8, 4, 2, 2], [6, 2], [12, 4], [2, 2, 4], [6, 6, 4], [16, 8, 8], [4, 2, 2]];
export function patStep(pat: number, q: number): number {
  const P = RHYTHM_PATS[Math.max(0, Math.min(RHYTHM_PATS.length - 1, pat))];
  const total = P.reduce((a, b) => a + b, 0);
  q = Math.max(0, q);
  const cyc = Math.floor(q / total + 1e-9);
  const r = q - cyc * total;
  let i = 0, acc = P[0];
  while (i < P.length - 1 && r >= acc - 1e-9) { ++i; acc += P[i]; }
  return cyc * P.length + i;
}
/** Rythme irrégulier d'une durée d'accord (-1 : régulier). */
export const chordPatOf = (i: number) => (i >= 4 && i <= 13 ? i - 4 : -1);
/** Durée totale (en noires) de n accords. */
export function chordsQ(x: { chordQ: number; chordPat?: number }, count: number): number {
  if ((x.chordPat ?? -1) < 0) return count * x.chordQ;
  const P = RHYTHM_PATS[x.chordPat as number];
  let t = 0; for (let i = 0; i < count; ++i) t += P[i % P.length];
  return t;
}
export const chordIndexAt = (x: { chordQ: number; chordPat?: number }, q: number) =>
  (x.chordPat ?? -1) >= 0 ? patStep(x.chordPat as number, q) : Math.floor(q / Math.max(0.5, x.chordQ) + 1e-9);
export const EVOL_Q = [16, 32, 64, 128];
/** Progressions : fondamentales en degrés (comme le moteur). */
export const PROGS: number[][] = [[0], [0, -2, 2, -1], [0, -2, -1, 0], [-2, -1, 0, 0], [0, -1, -2, -1], [0, 3, -2, -3], [0, -1], [0, 3], [0, 1], [0, 0, 0, 1], [0, -3, -2, -4],
  // 29 nov. 2026 : progressions trance et psytrance ajoutées à la fin (comme le moteur)
  [0, -2, 3, -1], [0, 3, -1, 2], [-2, 2, -1, 0], [0, 2, -1, -2], [0, -2, -1, -3], [0, -3, -2, 3], [0, -2, 2, -1, 3, -2, 2, -1], [0, -1, -2, -3],
  [0, 0, -2, -1], [0, 1, 0, -1], [0, 1, 2, 1], [0, 3, 1, 0], [0, -1, -2, 1], [0, 2, 3, 2], [0, 1, 2, 3]];

// accents, variations, motifs (mêmes numéros que le moteur)
export const A = { none: 0, first: 1, strong: 2, off: 3, cresc: 4, decresc: 5, random: 6, psy: 7,
  // 29 nov. 2026 : accents de volume par style (comme le moteur : styleAccent)
  shaker: 8, goa: 9, trance: 10, house: 11, gallop: 12, ghost: 13, swing16: 14, beatCresc: 15, backbeat: 16, tribe: 17, human: 18 } as const;
export function styleAccent(acc: number, tempo: boolean, tq: number, j: number, key: bigint): number {
  const s16 = tq * 4, r16 = Math.round(s16);
  const grid16 = tempo && Math.abs(s16 - r16) < 1e-6;
  const p4 = grid16 ? ((r16 % 4) + 4) % 4 : j & 3;
  switch (acc) {
    case A.shaker: return [1, 0.5, 0.85, 0.5][p4];
    case A.goa: return [1, 0.45, 0.85, 0.6][p4];
    case A.trance: return [0.35, 0.6, 1, 0.55][p4];
    case A.house: return [0.4, 0.3, 1, 0.3][p4];
    case A.gallop: return [1, 0.3, 0.75, 0.9][p4];
    case A.ghost: return [1, 0.3, 0.4, 0.3][p4];
    case A.swing16: return [1, 0.55, 0.9, 0.55][p4];
    case A.beatCresc: return [0.5, 0.67, 0.83, 1][p4];
    case A.backbeat: {
      if (!tempo) return j & 1 ? 1 : 0.7;
      const beat = Math.floor(tq + 1e-9);
      const onBeat = Math.abs(tq - Math.round(tq)) < 1e-6;
      return !onBeat ? 0.6 : ((beat % 2) + 2) % 2 === 1 ? 1 : 0.7;
    }
    case A.tribe: {
      const e8 = tempo ? Math.floor(tq * 2 + 1e-9) : j;
      return [1, 0.5, 0.7, 0.55, 0.9, 0.5, 0.7, 0.85][((e8 % 8) + 8) % 8];
    }
    case A.human: return 0.82 + 0.18 * hash01(key);
    default: return 1;
  }
}
export const MV = { none: 0, answer: 1, transpose: 2, octave: 3, invert: 4, retro: 5, dense: 6, breath: 7, soar: 8,
  // 30 nov. 2026 (« Composition », comme le moteur, à la fin)
  inv1: 9, inv2: 10, invUp: 11, antic: 12, rit: 13, trip: 14, legato: 15, shiftStep: 16, echo: 17, appog: 18, brod: 19 } as const;
export const NUM_MEL_VARS = 20;
/** 30 nov. 2026 : « Composition » (comme le moteur). */
export const VO = { root: 0, inv1: 1, inv2: 2, lead: 3, turn: 4, open: 5 } as const;
export const FM = { free: 0, qa: 1, marchDown: 2, marchUp: 3, marchThirds: 4, aaba: 5 } as const;
export const ON = { none: 0, pass: 1, appog: 2, brod: 3, hold: 4, echo: 5, random: 6 } as const;
export const PL = { note: 0, chord: 1, stab: 2 } as const;
export const FL = { none: 0, transpose: 1, magnetStrong: 2, magnetAll: 3 } as const;
export const AT = { vel: 0, dur: 1, both: 2 } as const;
/** Place (en degrés depuis la fondamentale) de la i-ème note de l'accord par tierces dans une gamme de n notes. */
export const chordOff = (i: number, n: number) => Math.trunc((4 * i * n + 7) / 14);
const floorDivI = (a: number, b: number) => Math.floor(a / b);
export type Voicing = { m: number; w: number[] };
export function invVoicing(t: number, m: number, n: number, shift: number): Voicing {
  const w: number[] = [];
  for (let i = 0; i < m; ++i) { const s = i + t; w.push(chordOff(s % m, n) + (s >= m ? n : 0) + shift); }
  return { m, w };
}
export function chooseVoicing(mode: number, ci: number, r: number, m: number, n: number): Voicing {
  switch (mode) {
    case VO.inv1: return invVoicing(1, m, n, 0);
    case VO.inv2: return invVoicing(2, m, n, -n);
    case VO.lead: {
      let s0 = 0;
      for (let i = 0; i < m; ++i) s0 += chordOff(i, n);
      let best = invVoicing(0, m, n, 0), bd = -1;
      for (let t = 0; t < m; ++t)
        for (let si = 0; si < 3; ++si) {
          const v = invVoicing(t, m, n, si === 0 ? 0 : si === 1 ? -n : n);
          let s = 0;
          for (let i = 0; i < m; ++i) s += r + v.w[i];
          const d = Math.abs(s - s0);
          if (bd < 0 || d < bd) { bd = d; best = v; }
        }
      return best;
    }
    case VO.turn: { const t = ((ci % m) + m) % m; return invVoicing(t, m, n, t >= 2 ? -n : 0); }
    case VO.open: return m === 4 ? { m, w: [0, chordOff(2, n), chordOff(3, n), n + chordOff(1, n)] } : { m, w: [0, chordOff(2, n), n + chordOff(1, n)] };
    default: return invVoicing(0, m, n, 0);
  }
}
export function mapVoicing(d: number, v: Voicing, n: number): number {
  const o = floorDivI(d, n), rem = d - o * n;
  let ci = 0;
  while (ci + 1 < v.m && chordOff(ci + 1, n) <= rem) ++ci;
  return o * n + v.w[ci] + rem - chordOff(ci, n);
}
export function snapToChord(d: number, r: number, m: number, n: number): number {
  let best = d, bd = 1 << 30;
  for (let i = 0; i < m; ++i) {
    const c = r + chordOff(i, n);
    const lo = c + floorDivI(d - c, n) * n, hi = lo + n;
    if (d - lo < bd || (d - lo === bd && lo < best)) { bd = d - lo; best = lo; }
    if (hi - d < bd || (hi - d === bd && hi < best)) { bd = hi - d; best = hi; }
  }
  return best;
}
export function snapToClass(d: number, c: number, n: number): number {
  const lo = c + floorDivI(d - c, n) * n, hi = lo + n;
  return hi - d < d - lo ? hi : lo;
}
export function borrowAlt(scale: number, rc: number, cls: number): number {
  const sc = SCALES[Math.max(0, Math.min(SCALES.length - 1, scale))];
  if (sc.length !== 7) return 0;
  const st = (d: number) => sc[((d % 7) + 7) % 7];
  const t3 = (st(rc + 2) - st(rc) + 12) % 12, t5 = (st(rc + 4) - st(rc) + 12) % 12;
  if ((rc === 0 || rc === 3 || rc === 4) && t5 === 7) return cls === (rc + 2) % 7 ? (t3 === 3 ? 1 : t3 === 4 ? -1 : 0) : 0;
  const major = st(2) === 4 && st(6) === 11;
  if (major && rc === 5) return cls === 5 || cls === 2 ? -1 : 0;
  if (major && rc === 6) return cls === 6 ? -1 : 0;
  return 0;
}
/** Durée d'une note d'orbite en secondes (gatePct : « Durée » en %), comme le moteur. */
export const hitLenSec = (h: { gapSec: number; len?: number }, gatePct: number) => {
  const l = h.len ?? 1;
  return Math.min(8, Math.max(0.02, l < 0 ? h.gapSec * -l : ((h.gapSec * gatePct) / 100) * l));
};
export const DV = { none: 0, fill: 1, dense: 2, breath: 3, shift: 4, roll: 5, brk: 6 } as const;
/** 29 nov. 2026 : variation d'ensemble des batteries (comme le moteur). */
export const EV = { none: 0, fill: 1, fillTri: 2, dense: 3, silence: 4, break1: 5, break2: 6, roll: 7,
  // 30 nov. 2026 : breaks qui roulent, roulements, toms, kick, groove transformé (comme le moteur, à la fin)
  brRoll1: 8, brRoll2: 9, brTri: 10, brToms: 11, brKick: 12, roll2: 13, rollAccel: 14, rollTri: 15, rollBar: 16, build: 17, build2: 18, poly3: 19,
  tomsDown: 20, tomsUp: 21, tomsTri: 22, rockFill: 23, kickRoll: 24, kickRollBar: 25,
  stutter: 26, stutterAcc: 27, half: 28, reverse: 29, off: 30, noKick: 31, kickOnly: 32, hatsOnly: 33, gate: 34, cresc: 35, ratchet: 36, shuffle: 37, breathe: 38 } as const;
/** Variations qui jouent des coups à elles (fills sur des sons du kit). */
export const ensHasFill = (v: number) => v === EV.roll || (v >= EV.brRoll1 && v <= EV.kickRollBar);
/** Où le groove des orbites s'arrête dans la dernière mesure (en noires). */
export function ensCut(v: number): number {
  switch (v) {
    case EV.silence: return 0;
    case EV.break1: case EV.brRoll1: return 3;
    case EV.break2: case EV.brRoll2: case EV.brTri: case EV.brToms: case EV.brKick: case EV.half: return 2;
    case EV.stutter: case EV.stutterAcc: return 1;
    case EV.breathe: return 3.5;
    default: return 4;
  }
}
/** Les sons du kit pour les fills (comme le moteur, fillPadsOf). */
export type FillPads = { kick: number; low: number; mid: number; high: number; kickMask: number; hatMask: number };
export function fillPadsOf(kinds: string[], names: string[]): FillPads {
  let kickMask = 0, hatMask = 0, kick = -1;
  const toms: number[] = [];
  for (let p = 0; p < kinds.length && p < 16; ++p) {
    const k = kinds[p];
    if (k === "kick") { kickMask |= 1 << p; if (kick < 0) kick = p; }
    if (k === "hatClosed" || k === "hatOpen") hatMask |= 1 << p;
    if (k === "tom") toms.push(p);
  }
  let lo = -1, hi = -1, mi = -1;
  for (const p of toms) {
    const nm = (names[p] ?? "").toLowerCase();
    if (lo < 0 && (nm.includes("grave") || nm.includes("low") || nm.includes("basse"))) lo = p;
    else if (hi < 0 && (nm.includes("aigu") || nm.includes("high") || nm.includes("haut"))) hi = p;
    else if (mi < 0) mi = p;
  }
  if (lo < 0 && toms.length) lo = toms[0];
  if (hi < 0 && toms.length > 1) hi = toms[toms.length - 1];
  if (mi < 0 && toms.length > 2) mi = toms[Math.floor(toms.length / 2)];
  if (mi < 0) mi = lo >= 0 && hi >= 0 ? (lo < hi ? lo : hi) : Math.max(lo, hi);
  if (hi < 0) hi = mi;
  if (lo < 0) lo = mi;
  return { kick: Math.max(0, kick), low: lo, mid: mi, high: hi, kickMask: kickMask || 1, hatMask };
}
export const EF = { none: 0, accent: 1, pad: 2, both: 3 } as const;
export const ENS_BARS = [1, 2, 4, 8, 16];
export const M = { fixed: 0, up: 1, down: 2, upDown: 3, stairs: 4, waves: 5, pedalUp: 6, pedalDown: 7, neighbor: 8, trill: 9, octave: 10,
  arp135: 11, arp1358: 12, arp158: 13, arp135853: 14, arpDown: 15, answer: 16, psy: 17, goa: 18, techno: 19, acid: 20, accPsy: 21, gallop: 22,
  gate: 23, walk: 24, random: 25,
  // 29 nov. 2026 (à la fin, comme le moteur)
  stepsUp: 26, stepsDown: 27, seqUp: 28, seqDown: 29, spiral: 30, pedalTop: 31, cascade: 32, converge: 33,
  // 1er déc. 2026 (comme le moteur, à la fin) : accroches, puis Mon motif A / B
  rep5: 34, rep8: 35, hook1154: 36, desc5431: 37, turn1321: 38, rise1235: 39, sway: 40, question: 41, psyHook: 42, technoHook: 43, song: 44, fifths: 45,
  customA: 46, customB: 47 } as const;
export const NUM_MOTIFS = 48;
/** 1er déc. 2026 (comme le moteur, v7) : fin de phrase par orbite, « Joue », motif de fin, Mon motif A / B. */
export const FG = { none: 0, double: 1, triplet: 2, ratchet: 3, pickup: 4, shift: 5, accent: 6, drop: 7, cutBeat: 8, roll: 9, rollTri: 10, rollAcc: 11,
  rise: 12, fall: 13, approach: 14, octave: 15, tonic: 16, fifth: 17, chord: 18, hold: 19 } as const;
export const NUM_DRUM_GESTURES = 12, NUM_MEL_GESTURES = 20;
export const FIN_BARS = [0, 1, 2, 4, 8, 16, 32];
export const finSpanQ = (g: number) => (g === FG.cutBeat || g === FG.roll || g === FG.rollTri || g === FG.rise || g === FG.fall ? 1 : g === FG.rollAcc ? 2 : 0);
export const WH = { all: 0, of2a: 1, of2b: 2, of4a: 3, of4b: 4, of4last: 5, of8a: 6, of8b: 7, of8last: 8, of4notLast: 9, of8notLast: 10, of4first: 11, of4notFirst: 12 } as const;
export function barPlays(w: number, bar: number): boolean {
  const m = (p: number) => ((bar % p) + p) % p;
  switch (w) {
    case WH.of2a: return m(2) === 0; case WH.of2b: return m(2) === 1;
    case WH.of4a: return m(4) < 2; case WH.of4b: return m(4) >= 2; case WH.of4last: return m(4) === 3;
    case WH.of8a: return m(8) < 4; case WH.of8b: return m(8) >= 4; case WH.of8last: return m(8) === 7;
    // 3 déc. 2026 : tout sauf la dernière, et l'inverse (comme le moteur)
    case WH.of4notLast: return m(4) < 3; case WH.of8notLast: return m(8) < 7; case WH.of4first: return m(4) === 0; case WH.of4notFirst: return m(4) >= 1;
    default: return true;
  }
}
export const FM_DENSE = 10;
export const finMotifRhythm = (i: number) => [0, 7, 3, 4, 5, 6, 10, 11, 9, 8, 0][Math.max(0, Math.min(10, i))]; // R.gallop, ratchet2… (comme le moteur)
export const CM_MAX = 16, CM_REST = -8;
export const R = { fixed: 0, build: 1, slow: 2, ratchet2: 3, ratchet3: 4, flam: 5, echo: 6, gallop: 7, ghostBefore: 8, drag: 9, triplet: 10, stutter: 11 } as const;
export const NUM_RMOTIFS = 12;
/** Pas du motif : 0 seconde, 1 tierce, 2 quarte, 3 quinte. */
export const STEP_NAMES = ["Seconde", "Tierce", "Quarte", "Quinte"];

const OCT = 1000;
type Table = { level: boolean; v: number[] };
const TABLES: Record<number, Table> = {
  [M.stairs]: { level: true, v: [25, 50, 75, 100] }, [M.accPsy]: { level: true, v: [100, 40, 70, 40] }, [M.gallop]: { level: true, v: [100, 0, 100, 100] },
  [M.gate]: { level: true, v: [100, 0, 100, 100, 0, 100, 100, 0, 100, 0, 100, 100, 0, 100, 100, 0] },
  [M.neighbor]: { level: false, v: [0, 1, 0, -1] }, [M.trill]: { level: false, v: [0, 1] }, [M.octave]: { level: false, v: [0, OCT] },
  [M.arp135]: { level: false, v: [0, 2, 4] }, [M.arp1358]: { level: false, v: [0, 2, 4, OCT] }, [M.arp158]: { level: false, v: [0, 4, OCT] },
  [M.arp135853]: { level: false, v: [0, 2, 4, OCT, 4, 2] }, [M.arpDown]: { level: false, v: [OCT, 4, 2, 0] }, [M.answer]: { level: false, v: [0, 2, 4, 4, 3, 2, 1, 0] },
  [M.psy]: { level: false, v: [0, 0, 1, 0] }, [M.goa]: { level: false, v: [0, OCT, 4, OCT] }, [M.techno]: { level: false, v: [0, -1, 0, 4] },
  [M.acid]: { level: false, v: [0, 0, OCT, 0, 2, 0, OCT, 1] },
  // 1er déc. 2026 : accroches (comme le moteur)
  [M.rep5]: { level: false, v: [0, 0, 0, 4] }, [M.rep8]: { level: false, v: [0, 0, OCT, 0] }, [M.hook1154]: { level: false, v: [0, 0, 4, 3] },
  [M.desc5431]: { level: false, v: [4, 3, 2, 0] }, [M.turn1321]: { level: false, v: [0, 2, 1, 0] }, [M.rise1235]: { level: false, v: [0, 1, 2, 4] },
  [M.sway]: { level: false, v: [2, 1, 0, 1] }, [M.question]: { level: false, v: [0, 2, 4, 4, 3, 2, 1, 1] }, [M.psyHook]: { level: false, v: [0, 1, 0, 3] },
  [M.technoHook]: { level: false, v: [0, 0, 2, 0] }, [M.song]: { level: false, v: [0, 1, 2, 0, 4] }, [M.fifths]: { level: false, v: [0, 4] },
};

// --- tirages (mêmes nombres que le moteur, en entiers de 64 bits) --------------------------------------------
const M64 = (1n << 64n) - 1n;
const U = (v: bigint) => BigInt.asUintN(64, v);
export function hash01(seed: bigint): number {
  let n = seed & M64;
  n ^= n >> 33n; n = (n * 0xff51afd7ed558ccdn) & M64; n ^= n >> 33n; n = (n * 0xc4ceb9fe1a85ec53n) & M64; n ^= n >> 33n;
  return Number(n >> 11n) / 9007199254740992;
}
/** std::lround (le demi s'arrondit en s'éloignant de zéro). */
const lround = (v: number) => (v < 0 ? -Math.round(-v) : Math.round(v));
const clamp = (v: number, a: number, b: number) => Math.min(b, Math.max(a, v));

export function motifPeriod(motif: number, amb: number, mlen: number): number {
  if (motif <= M.fixed) return 1;
  if (mlen > 0) return mlen;
  amb = Math.max(1, amb);
  const t = TABLES[motif];
  if (t) return t.v.length;
  switch (motif) {
    case M.up: case M.down: return amb + 1;
    case M.upDown: case M.pedalUp: case M.pedalDown: return 2 * amb;
    case M.waves: case M.random: return 8;
    case M.walk: return 16;
    case M.stepsUp: case M.stepsDown: return 2 * (amb + 1);
    case M.seqUp: case M.seqDown: case M.cascade: return 3 * Math.max(1, amb - 1);
    case M.spiral: return amb >= 2 ? 2 * (amb - 1) : 2;
    case M.pedalTop: return 2 * amb;
    case M.converge: return amb + 1;
    default: return 1;
  }
}

export function motifDegree(motif: number, i: number, P: number, amb: number, n: number, seed: number, k: number): number {
  if (motif <= M.fixed || P <= 0) return 0;
  const Am = Math.max(1, amb);
  const t = TABLES[motif];
  if (t) {
    const v = t.v[i % t.v.length];
    if (t.level) return lround((v / 100) * Am);
    return v === OCT ? n : v;
  }
  const up = () => (P > 1 ? lround((i * Am) / (P - 1)) : 0);
  const key = (s: number) => U(BigInt(seed + 1) * 2654435761n + BigInt(k + 1) * 40503n + BigInt(s) * 9176n);
  switch (motif) {
    case M.up: return up();
    case M.down: return Am - up();
    case M.upDown: { const x = P > 1 ? i / P : 0; return lround((x <= 0.5 ? 2 * x : 2 - 2 * x) * Am); }
    case M.waves: return lround((0.5 - 0.5 * Math.cos((6.283185307179586 * i) / P)) * Am);
    case M.pedalUp: return i & 1 ? 1 + (Math.floor((i - 1) / 2) % Am) : 0;
    case M.pedalDown: return i & 1 ? Am - (Math.floor((i - 1) / 2) % Am) : 0;
    case M.walk: {
      let d = 0;
      for (let s = 1; s <= i; ++s) { const p = 2 * d <= Am ? 0.68 : 0.32; d += hash01(key(s)) < p ? 1 : -1; d = clamp(d, 0, Am); }
      return d;
    }
    case M.random: return Math.min(Am, Math.floor(hash01(key(i + 77)) * (Am + 1)));
    case M.stepsUp: return Math.min(Am, Math.floor(i / 2));
    case M.stepsDown: return Am - Math.min(Am, Math.floor(i / 2));
    case M.seqUp: return Math.min(Am, Math.floor(i / 3) + (i % 3));
    case M.seqDown: return Am - Math.min(Am, Math.floor(i / 3) + (i % 3));
    case M.cascade: return Math.min(Am, Math.floor(i / 3) + 2 - (i % 3));
    case M.spiral: return Math.min(Am, i & 1 ? Math.floor(i / 2) + 2 : Math.floor(i / 2));
    case M.pedalTop: return i & 1 ? Math.floor((i - 1) / 2) % Am : Am;
    case M.converge: return i & 1 ? Math.max(0, Am - Math.floor(i / 2)) : Math.min(Am, Math.floor(i / 2));
    default: return 0;
  }
}

/** Le motif avance-t-il degré par degré (le pas l'agrandit) ? (comme le moteur) */
export function motifScalable(motif: number): boolean {
  return ![M.octave, M.arp135, M.arp1358, M.arp158, M.arp135853, M.arpDown, M.answer, M.goa, M.techno, M.acid,
    M.rep5, M.rep8, M.hook1154, M.desc5431, M.turn1321, M.rise1235, M.sway, M.question, M.psyHook, M.technoHook, M.song, M.fifths, M.customA, M.customB].includes(motif as never);
}
/** Pas du motif : chaque cran vaut 1 à 4 degrés, repli d'octave au-delà de deux octaves (comme le moteur). */
export function stepScale(motif: number, d: number, step: number, n: number): number {
  if (step <= 0 || !motifScalable(motif)) return d;
  n = Math.max(1, n);
  let v = d * (Math.min(step, 3) + 1);
  while (v > 2 * n) v -= n;
  while (v < -n) v += n;
  return v;
}

/** Une orbite (comme le moteur). lq > 0 : au tempo (noires) ; sinon cycle libre de T secondes. */
export type Orb = {
  k: number; hits: number; value: number; lq: number; T: number; rot: number; vel: number; prob: number; back: boolean;
  mel: boolean; follow: number; grid: number; acc: number; vari: number; phrase: number; motif: number; amb: number; mlen: number;
  step?: number; shift?: number; // v3 (synthés) : pas et décalage du motif
  play?: number; orn?: number; ornp?: number; antic?: number; // v6 (synthés) : jeu, ornement, probabilités
  fper?: number; fges?: number; when?: number; fmot?: number; // v7 : fin de phrase (mesures), geste, mesures jouées, motif de fin
};
export type Ctx = {
  qps: number; swingQ: number; ppqNow: number; scale: number; scaleSize: number; scaleOnly: boolean; prog: number; chordQ: number; evol: number; evolQ: number; seed: number;
  chordPat?: number; // 3 déc. 2026 : rythme irrégulier des accords
  ensVar?: number; ensBars?: number; ensCentre?: boolean; ensFirst?: number; // 29 nov. 2026 : variation d'ensemble (batteries)
  fp?: FillPads; // 30 nov. 2026 : sons du kit pour les fills
  voice?: number; sev?: boolean; bassInv?: boolean; form?: number; borrow?: number; accF?: number; accT?: number; // 30 nov. 2026 : « Composition »
  cmLen?: number[]; cm?: number[][]; // 1er déc. 2026 : Mon motif A / B
};
/** t en noires (au tempo) ou en secondes (libre). len, alt, kind, ci : comme le moteur (synthés). */
export type Hit = { t: number; vel: number; value: number; gapSec: number; j: number; len?: number; alt?: number; kind?: number; ci?: number };

export function extraLookQ(o: Orb): number {
  const fin = (o.fper ?? 0) > 0 && ((o.fges ?? 0) > 0 || (o.fmot ?? 0) > 0) ? 2 : 0;
  if (o.mel) return Math.max(fin, 0.25);
  switch (o.motif) { case R.ratchet2: return Math.max(fin, 0.125); case R.ratchet3: return Math.max(fin, 2 / 12); case R.flam: return Math.max(fin, 1 / 24);
    case R.echo: return Math.max(fin, 0.25); case R.gallop: return Math.max(fin, 0.75);
    case R.triplet: return Math.max(fin, 1 / 3); case R.stutter: return Math.max(fin, 0.375); default: return fin; }
}
export function extraAheadQ(o: Orb): number {
  const fin = (o.fper ?? 0) > 0 && ((o.fges ?? 0) > 0 || (o.fmot ?? 0) > 0) ? 0.5 : 0;
  if (o.mel) return Math.max(fin, 0.25);
  switch (o.motif) { case R.ghostBefore: return Math.max(fin, 0.25); case R.drag: return Math.max(fin, 1 / 6); default: return fin; }
}

/** Tous les coups du tour c (comme le moteur, même ordre). */
export function tourHits(o: Orb, x: Ctx, c: number, emit: (h: Hit) => void) {
  if (c < 0 || o.hits <= 0) return;
  const tempo = o.lq > 0;
  const L = tempo ? o.lq : Math.max(0.1, o.T);
  const N = Math.max(1, o.phrase);
  const tin = c % N;
  let last = tin === N - 1;
  const form = x.form ?? 0;
  if (o.mel && form === FM.aaba && o.lq > 0 && o.lq < 16 - 1e-9) last = Math.floor((c * o.lq) / 4 + 1e-9) % 4 === 2;
  const v = o.vari;
  if (last && (o.mel ? v === MV.breath : v === DV.breath)) return;
  let h = clamp(o.hits, 0, 16);
  const spq = tempo ? GRID_SPQ[clamp(o.grid, 0, 5)] : 0;
  const S = spq > 0 ? Math.max(1, lround(o.lq * spq)) : 0;
  if (S > 0 && h > S) h = S;
  let mult = 1;
  if (!o.mel && (o.motif === R.build || o.motif === R.slow)) {
    const lvl = Math.min(3, Math.floor((4 * tin) / N));
    mult = 1 << (o.motif === R.build ? lvl : 3 - lvl);
  }
  if (last && (o.mel ? v === MV.dense || v === MV.soar : v === DV.dense || v === DV.fill)) mult *= 2;
  const hc = Math.min(h * mult, 128);
  let Sc = S * mult;
  if (Sc > 4096) Sc = 0;
  let rotSteps = S > 0 ? lround(o.rot * S) : 0;
  let rotF = o.rot;
  if (last && (o.mel ? v === MV.shiftStep : v === DV.shift)) { if (S > 0) ++rotSteps; else rotF += 0.5 / h; }
  const gapSec = L / hc / (tempo ? x.qps : 1);
  const n = Math.max(1, x.scaleSize);
  // v7 : Mon motif A / B (longueur réglée en commun, ou celle de l'orbite) ; fin de phrase (comme le moteur)
  const cw = o.motif === M.customA ? 0 : o.motif === M.customB ? 1 : -1;
  const cmOf = (w: number, i: number) => x.cm?.[w]?.[i] ?? 0;
  const P = o.mel ? (cw >= 0 ? (o.mlen > 0 ? o.mlen : clamp(x.cmLen?.[cw] ?? 8, 1, CM_MAX)) : motifPeriod(o.motif, o.amb, o.mlen)) : 1;
  const fper = o.fper ?? 0, fges = o.fges ?? 0, when = o.when ?? 0, fmot = o.fmot ?? 0;
  const finOn = tempo && fper > 0 && fges > 0;
  const finSpan = finOn ? finSpanQ(fges) : 0;
  const phaseOf = (j: number) => {
    let ph: number;
    if (Sc > 0) { const pos = Math.floor((j * Sc + hc - 1) / hc); ph = ((pos + rotSteps * mult) % Sc) / Sc; }
    else { ph = j / hc + rotF; ph -= Math.floor(ph); }
    if (o.back) { ph = 1 - ph; if (ph >= 1) ph -= 1; }
    return ph;
  };
  const phs: number[] = [];
  if (finOn) { for (let j = 0; j < hc && j < 128; ++j) phs.push(phaseOf(j)); phs.sort((a, b) => a - b); }
  const nextHitQ = (ph: number) => {
    for (const p2 of phs) if (p2 > ph + 1e-9) return (c + p2) * L;
    return (c + 1 + (phs.length ? phs[0] : 0)) * L;
  };
  const finWindows = (fn: (start: number, barEnd: number) => void) => {
    if (!finOn || finSpan <= 0) return;
    const t0 = c * L, t1 = t0 + L;
    for (let bar = Math.max(0, Math.floor(t0 / 4) - 1); bar <= Math.floor(t1 / 4) + 1; ++bar) {
      if ((bar + 1) % fper !== 0 || !barPlays(when, bar)) continue;
      const barEnd = 4 * (bar + 1), start = barEnd - finSpan;
      if (start >= t0 - 1e-9 && start < t1 - 1e-9) fn(start, barEnd);
    }
  };
  const toQ = tempo ? 1 : x.qps;
  // 30 nov. 2026 (« Composition ») : tampon des notes des synthés (comme le moteur)
  type MelNote = { t: number; tq: number; gs: number; vel: number; len: number; j: number; m: number; kind: number; rc: number; F: number[]; skip: boolean; fin?: boolean; fe?: number };
  const buf: MelNote[] = [];
  const maxMel = 96;
  let tripJ = -1;
  const unitSec = tempo ? 1 / x.qps : 1;
  const gapNomT = L / hc;
  const voice = x.voice ?? 0, sev = !!x.sev, bassInv = !!x.bassInv, borrow = x.borrow ?? 0, accF = x.accF ?? 0, accT = x.accT ?? AT.both;
  const play = o.play ?? 0, orn0 = o.orn ?? 0, ornp = o.ornp ?? 0.25, antic = o.antic ?? 0;
  const melMo = (jj: number, q: number, jIdx: number) => {
    const idx = c * h + jj + (o.shift ?? 0);
    let i = idx % P;
    let retro = last && v === MV.retro, inv = last && v === MV.invert;
    let add = 0;
    if (last && v === MV.transpose) add += 2;
    if (last && v === MV.octave) add += n;
    if (o.k > 0 && x.evol > 0) {
      const ph8 = Math.floor(q / Math.max(1, x.evolQ));
      const ek = U(BigInt(x.seed + 3) * 1000003n + BigInt(ph8) * 7919n + BigInt(o.k) * 104729n);
      if (ph8 >= 1 && hash01(ek) < x.evol) {
        switch (Math.floor(hash01(U(ek + 5555n)) * 6)) {
          case 0: add += 1; break;
          case 1: add -= 1; break;
          case 2: add += 2; break;
          case 3: add += n; break;
          case 4: retro = !retro; break;
          default: inv = !inv; break;
        }
      }
    }
    if (retro) i = P - 1 - i;
    let mo: number;
    if (cw >= 0) { const cv = cmOf(cw, ((i % P) + P) % P); mo = cv === CM_REST ? 0 : cv; }
    else mo = stepScale(o.motif, motifDegree(o.motif, i, P, o.amb, n, x.seed, o.k), o.step ?? 0, n);
    if (inv) mo = -mo;
    if (last && v === MV.answer && jIdx === hc - 1) mo = 4;
    if (last && v === MV.soar) mo = Math.min(jIdx, 2 * n);
    return mo + add;
  };
  const melNotes = (b: MelNote, jj: number, tq: number, jIdx: number, gapQnom: number, asChord = false) => {
    const chordPlay = play !== PL.note || asChord;
    const q = tempo ? tq : x.ppqNow;
    let mo = melMo(jj, q, jIdx);
    const fm = o.k > 0 && tempo;
    const barPos = ((Math.floor(tq / 4 + 1e-9) % 4) + 4) % 4;
    if (fm && form === FM.marchDown) mo -= barPos;
    if (fm && form === FM.marchUp) mo += barPos;
    if (fm && form === FM.marchThirds) mo -= 2 * barPos;
    const ci = (x.chordPat ?? -1) >= 0 ? patStep(x.chordPat as number, q) : Math.floor(q / Math.max(0.5, x.chordQ));
    let r = 0;
    if (x.prog > 0 && x.prog < PROGS.length) { const pr = PROGS[x.prog]; r = pr[((ci % pr.length) + pr.length) % pr.length]; }
    const m = sev ? 4 : 3;
    const rEff = o.follow === FL.none ? 0 : r;
    let V = invVoicing(0, m, n, 0);
    if (o.follow !== FL.none || chordPlay) {
      let mode = o.k === 0 && !bassInv ? VO.root : voice;
      if (last && v === MV.inv1) mode = VO.inv1;
      if (last && v === MV.inv2) mode = VO.inv2;
      V = last && v === MV.invUp ? invVoicing(jIdx % m, m, n, Math.min(1, Math.trunc(jIdx / m)) * n) : chooseVoicing(mode, ci, rEff, m, n);
    }
    b.m = 1;
    b.F = [0, 0, 0, 0];
    if (chordPlay) { b.m = m; for (let i = 0; i < m; ++i) b.F[i] = rEff + mapVoicing(mo + chordOff(i, n), V, n); }
    else if (o.follow === FL.none) b.F[0] = mo;
    else if (o.follow === FL.transpose) b.F[0] = r + mapVoicing(mo, V, n);
    else {
      const strong = tempo ? Math.abs(tq - Math.round(tq)) < 1e-6 : jIdx === 0;
      b.F[0] = o.follow === FL.magnetAll || strong ? snapToChord(mo, r, m, n) : mo;
    }
    if (fm && form === FM.qa && play === PL.note && (barPos === 1 || barPos === 3) && Math.floor((tq + gapQnom) / 4 + 1e-9) > Math.floor(tq / 4 + 1e-9)) {
      const base = x.scaleOnly ? o.value : 0;
      b.F[0] = snapToClass(base + b.F[0], barPos === 1 ? chordOff(2, n) : 0, n) - base;
    }
    b.rc = -1;
    if (borrow > 0 && x.prog > 0 && n === 7 && hash01(U(BigInt(x.seed + 41) * 2654435761n + BigInt(ci) * 40503n + 1234567n)) < (borrow === 1 ? 0.2 : 0.45))
      b.rc = ((r % 7) + 7) % 7;
  };
  let finJ0 = -1;
  for (let j = 0; j < hc; ++j) {
    const ph = phaseOf(j);
    if (!o.mel && last && v === DV.fill && (j & 1) !== 0 && ph < 0.5) continue;
    if (!o.mel && last && v === DV.brk && (tempo ? ph * L >= L - Math.min(1, L) - 1e-9 : ph >= 0.75)) continue;
    const tq = (c + ph) * L;
    // v7 : mesures jouées et fin de phrase (comme le moteur)
    const barQ = tempo ? Math.floor(tq / 4 + 1e-9) : 0;
    if (tempo && when !== WH.all && !barPlays(when, barQ)) continue;
    let finHit = false;
    let finEnd = 0;
    const finBar = tempo && fper > 0 && (barQ + 1) % fper === 0;
    const fMot = finBar ? fmot : 0;
    if (finBar) finEnd = 4 * (barQ + 1);
    if (finOn && finBar) {
      if (finSpan > 0 && tq >= finEnd - finSpan - 1e-9) { if (finJ0 < 0) finJ0 = j; continue; }
      finHit = nextHitQ(ph) >= finEnd - 1e-9;
      if (finHit && fges === FG.drop) continue;
    }
    // 29 nov. 2026 : variation d'ensemble (dernière mesure de la phrase, toutes les orbites au tempo)
    const eVar = x.ensVar ?? 0, eFirst = x.ensFirst ?? 0, eBars = Math.max(1, x.ensBars ?? 4);
    const ens = !o.mel && tempo && (eVar !== EV.none || eFirst !== EF.none);
    const bar = ens ? Math.floor(tq / 4 + 1e-9) : 0;
    const inBar = ens ? tq - 4 * bar : 0;
    const ensBar = ens && eVar !== EV.none && bar % eBars === eBars - 1;
    const ensLast = ensBar && (o.k > 0 || !!x.ensCentre);
    if (ensLast && inBar >= ensCut(eVar) - 1e-9) continue;
    if (ensLast && eVar === EV.off && Math.abs(inBar - Math.round(inBar)) < 1e-6) continue;
    if (ensLast && eVar === EV.gate && (Math.floor(inBar * 4 + 1e-6) & 1) !== 0) continue;
    if (ensBar && o.value >= 0 && o.value < 32) {
      const fp = x.fp ?? { kickMask: 1, hatMask: 0 };
      const isKick = ((fp.kickMask >>> o.value) & 1) !== 0, isHat = ((fp.hatMask >>> o.value) & 1) !== 0;
      if ((eVar === EV.noKick && isKick) || (eVar === EV.kickOnly && !isKick) || (eVar === EV.hatsOnly && !isHat)) continue;
    }
    let tqe = tq;
    if (ensLast && eVar === EV.half) tqe = 4 * bar + inBar * 2;
    if (ensLast && eVar === EV.reverse && inBar > 1e-9) tqe = 4 * bar + 4 - inBar;
    let t = tqe;
    const shuf = ensLast && eVar === EV.shuffle && Math.abs(tqe * 4 - Math.round(tqe * 4)) < 1e-6 && (Math.round(tqe * 4) & 1) !== 0;
    if (shuf) t += 1 / 12;
    else if (tempo && x.swingQ > 0) { const s16 = t * 4, r16 = Math.round(s16); if (Math.abs(s16 - r16) < 1e-6 && (r16 & 1) !== 0) t += x.swingQ; }
    if (finHit && fges === FG.shift) t += tq + 0.25 < finEnd - 1e-9 ? 0.25 : -0.25;
    if (o.prob < 1 && hash01(U(BigInt(c) * 7919n + BigInt(o.k * 131 + j) * 104729n + 17n + BigInt(x.seed) * 2654435761n)) >= o.prob) continue;
    const prog = (tin + ph) / N;
    let a = 1;
    switch (o.acc) {
      case A.first: a = j === 0 ? 1 : 0.65; break;
      case A.strong: a = tempo ? (Math.abs(tq - Math.round(tq)) < 1e-6 ? 1 : 0.65) : j === 0 ? 1 : 0.65; break;
      case A.off: { const f = tq - Math.floor(tq); a = tempo && Math.abs(f - 0.5) < 1e-6 ? 1 : 0.65; break; }
      case A.cresc: a = 0.35 + 0.65 * prog; break;
      case A.decresc: a = 1 - 0.65 * prog; break;
      case A.random: a = 0.5 + 0.5 * hash01(U(BigInt(x.seed + 7) * 2246822519n + BigInt(o.k + 1) * 3266489917n + BigInt(tin * 131 + j) * 668265263n)); break;
      case A.psy: a = [1, 0.4, 0.7, 0.4][j & 3]; break;
      default:
        if (o.acc >= A.shaker) a = styleAccent(o.acc, tempo, tq, j, U(BigInt(x.seed + 29) * 2246822519n + BigInt(c) * 3266489917n + BigInt(o.k * 64 + j) * 668265263n));
        break;
    }
    if (!o.mel && o.motif === R.build) a *= 0.35 + 0.65 * prog;
    if (!o.mel && o.motif === R.slow) a *= 1 - 0.65 * prog;
    if (ensLast && eVar === EV.cresc) a *= 0.35 + 0.65 * (inBar / 4);
    const ensOne = ens && (eFirst === EF.accent || eFirst === EF.both) && inBar < 1e-6 && bar % eBars === 0;
    let velD = ensOne ? Math.max(o.vel * a * 1.3 + 0.1, 0.9) : o.vel * a;
    let lenMul = 1;
    if (o.mel && accF > 0 && o.acc !== A.none) {
      const a2 = clamp(1 - (1 - a) * (1 + 0.5 * accF), 0.12, 1);
      if (accT !== AT.dur) { let vv = o.vel * a2; vv += (1 - vv) * Math.min(1, 2 * accF) * clamp((a2 - 0.85) / 0.15, 0, 1); velD = vv; }
      if (accT !== AT.vel) lenMul = Math.fround(1 + accF * (a2 - 0.6) * 1.25);
    }
    if (finHit && fges === FG.accent) { velD = 1; lenMul = Math.max(lenMul, Math.fround(1.25)); }
    const vel = Math.fround(clamp(velD, 0.02, 1));
    if (o.mel) {
      if (cw >= 0 && cmOf(cw, (((c * h + j + (o.shift ?? 0)) % P) + P) % P) === CM_REST) continue;
      if (last && v === MV.rit && (j & 1) !== 0) continue;
      if (last && v === MV.trip && (tempo ? ph * L >= L - Math.min(1, L) - 1e-9 : ph >= 0.75)) { if (tripJ < 0) tripJ = j; continue; }
      if (buf.length >= maxMel) continue;
      const b: MelNote = { t, tq, gs: gapSec, vel, j, kind: 0, skip: false, len: last && v === MV.legato ? Math.fround(-1.02) : last && v === MV.rit ? Math.fround(-1.95) : lenMul, m: 1, rc: -1, F: [0, 0, 0, 0] };
      b.fin = finHit; b.fe = finEnd;
      melNotes(b, j, tq, j, tempo ? gapNomT : 0);
      buf.push(b);
      continue;
    }
    const value = o.value;
    const rmo = fMot > 0 ? finMotifRhythm(fMot) : o.motif;
    const flam = !o.mel && rmo === R.flam;
    emit({ t, vel: flam ? Math.fround(Math.max(0.02, vel * 0.55)) : vel, value, gapSec, j });
    {
      const sub = (offQ: number, g: number) => emit({ t: t + offQ / toQ, vel: Math.fround(clamp(vel * g, 0.02, 1)), value, gapSec, j });
      if (fMot === FM_DENSE && L / hc >= 0.25 - 1e-9 && tq + (0.5 * L) / hc < finEnd - 1e-9) sub((0.5 * L) / hc, 0.7);
      switch (rmo) {
        case R.ratchet2: sub(0.125, 0.7); break;
        case R.ratchet3: sub(1 / 12, 0.65); sub(2 / 12, 0.8); break;
        case R.flam: sub(1 / 24, 1); break;
        case R.echo: sub(0.25, 0.35); break;
        case R.gallop: sub(0.5, 0.7); sub(0.75, 0.85); break;
        case R.ghostBefore: sub(-0.25, 0.35); break;
        case R.drag: sub(-1 / 6, 0.45); sub(-1 / 12, 0.6); break;
        case R.triplet: sub(1 / 6, 0.6); sub(2 / 6, 0.75); break;
        case R.stutter: sub(0.125, 0.75); sub(0.25, 0.6); sub(0.375, 0.45); break;
        default: break;
      }
      if (ensLast) {
        const gapQ = L / hc;
        if (eVar === EV.dense && gapQ >= 0.25 - 1e-9 && inBar + gapQ * 0.5 < 4 - 1e-9) sub(gapQ * 0.5, 0.7);
        if ((eVar === EV.fill || eVar === EV.fillTri) && inBar >= 2 - 1e-9) {
          const g = eVar === EV.fill ? 0.25 : 1 / 6;
          for (let e = 1; e < 24 && e * g < gapQ - 1e-9 && inBar + e * g < 4 - 1e-9; ++e) sub(e * g, 0.55 + 0.45 * clamp((inBar + e * g - 2) / 2, 0, 1));
        }
        if (eVar === EV.stutter) for (let r = 1; r <= 3; ++r) sub(r, 0.75 + 0.08 * r);
        if (eVar === EV.stutterAcc) {
          if (inBar < 0.5 - 1e-9) for (let r = 0; r < 2; ++r) sub(1 + 0.5 * r, 0.6 + 0.05 * r);
          if (inBar < 0.25 - 1e-9) for (let r = 0; r < 4; ++r) sub(2 + 0.25 * r, 0.7 + 0.04 * r);
          if (inBar < 0.125 - 1e-9) for (let r = 0; r < 8; ++r) sub(3 + 0.125 * r, 0.82 + 0.025 * r);
        }
        if (eVar === EV.ratchet && inBar + 0.125 < 4 - 1e-9) sub(0.125, 0.7);
      }
      if (finHit) {
        const room = finEnd - tq;
        switch (fges) {
          case FG.double: if (room > 0.25 + 1e-9) sub(0.25, 0.85); else sub(-0.25, 0.85); break;
          case FG.triplet: if (room > 1 / 3 + 1e-9) { sub(1 / 6, 0.75); sub(2 / 6, 0.9); } else { sub(-2 / 6, 0.7); sub(-1 / 6, 0.85); } break;
          case FG.ratchet: if (room > 0.375 + 1e-9) { sub(0.125, 0.7); sub(0.25, 0.8); sub(0.375, 0.9); } else { sub(-0.375, 0.65); sub(-0.25, 0.75); sub(-0.125, 0.85); } break;
          case FG.pickup: sub(-0.25, 0.45); break;
          default: break;
        }
      }
    }
  }
  if (o.mel) {
    // v7 : fin de phrase des synthés (comme le moteur)
    const finCopy = (src: MelNote, offQ: number, g: number) => {
      if (buf.length >= maxMel) return;
      buf.push({ ...src, F: [...src.F], t: src.t + offQ / toQ, tq: src.tq + offQ, vel: Math.fround(clamp(src.vel * g, 0.02, 1)), len: 1, fin: false, kind: 0 });
    };
    const nextRoot = (barEnd: number) => {
      if (x.prog <= 0 || x.prog >= PROGS.length) return 0;
      const pr = PROGS[x.prog];
      const ci = chordIndexAt(x, barEnd);
      return pr[((ci % pr.length) + pr.length) % pr.length];
    };
    const near = (d: number, ref: number) => { while (d - ref > Math.trunc(n / 2)) d -= n; while (ref - d > Math.trunc(n / 2)) d += n; return d; };
    const nb0 = buf.length;
    for (let i = 0; i < nb0; ++i) {
      const b = buf[i];
      if (b.skip) continue;
      const bar = Math.floor(b.tq / 4 + 1e-9);
      const fBar = tempo && fper > 0 && (bar + 1) % fper === 0;
      if (fBar && fmot > 0) {
        const be = 4 * (bar + 1), gq = b.gs * x.qps;
        if (fmot === FM_DENSE) { if (gq >= 0.25 - 1e-9 && b.tq + 0.5 * gq < be - 1e-9) finCopy(b, 0.5 * gq, 0.7); }
        else
          switch (finMotifRhythm(fmot)) {
            case R.ratchet2: finCopy(b, 0.125, 0.7); break;
            case R.ratchet3: finCopy(b, 1 / 12, 0.65); finCopy(b, 2 / 12, 0.8); break;
            case R.flam: finCopy(b, -1 / 24, 0.55); break;
            case R.echo: finCopy(b, 0.25, 0.35); break;
            case R.gallop: finCopy(b, 0.5, 0.7); finCopy(b, 0.75, 0.85); break;
            case R.ghostBefore: finCopy(b, -0.25, 0.35); break;
            case R.drag: finCopy(b, -1 / 6, 0.45); finCopy(b, -1 / 12, 0.6); break;
            case R.triplet: finCopy(b, 1 / 6, 0.6); finCopy(b, 2 / 6, 0.75); break;
            case R.stutter: finCopy(b, 0.125, 0.75); finCopy(b, 0.25, 0.6); finCopy(b, 0.375, 0.45); break;
            default: break;
          }
      }
      if (!b.fin) continue;
      const fe = b.fe ?? 0, room = fe - b.tq;
      const base = x.scaleOnly ? o.value : 0;
      switch (fges) {
        case FG.double: finCopy(b, room > 0.25 + 1e-9 ? 0.25 : -0.25, 0.85); break;
        case FG.triplet: if (room > 1 / 3 + 1e-9) { finCopy(b, 1 / 6, 0.75); finCopy(b, 2 / 6, 0.9); } else { finCopy(b, -2 / 6, 0.7); finCopy(b, -1 / 6, 0.85); } break;
        case FG.ratchet: if (room > 0.375 + 1e-9) { finCopy(b, 0.125, 0.7); finCopy(b, 0.25, 0.8); finCopy(b, 0.375, 0.9); } else { finCopy(b, -0.375, 0.65); finCopy(b, -0.25, 0.75); finCopy(b, -0.125, 0.85); } break;
        case FG.pickup: finCopy(b, -0.25, 0.45); break;
        case FG.octave: for (let ci = 0; ci < b.m; ++ci) b.F[ci] += n; break;
        case FG.tonic: case FG.fifth: if (b.m === 1) b.F[0] = snapToClass(base + b.F[0], fges === FG.tonic ? 0 : chordOff(2, n), n) - base; break;
        case FG.chord: {
          let r = 0;
          if (x.prog > 0 && x.prog < PROGS.length) { const pr = PROGS[x.prog]; const ci = chordIndexAt(x, b.tq); r = pr[((ci % pr.length) + pr.length) % pr.length]; }
          const m = x.sev ? 4 : 3, top = near(r + chordOff(m - 1, n), b.F[0]), sh = top - (r + chordOff(m - 1, n));
          b.m = m;
          for (let ci = 0; ci < m; ++ci) b.F[ci] = r + chordOff(ci, n) + sh;
          break;
        }
        case FG.hold: b.len = Math.fround(-Math.max(0.05, ((fe - b.tq) * 0.98) / Math.max(1e-6, b.gs * x.qps))); break;
        case FG.approach: {
          const nx: MelNote = { ...b, F: [...b.F] };
          const jn = (Math.floor(fe / L + 1e-9) - c) * h;
          melNotes(nx, jn, fe, jn, 0.25);
          let target = near(nextRoot(fe) - 1, nx.F[0]);
          if (target === b.F[0]) target = near(nextRoot(fe) + 1, nx.F[0]);
          if (Math.abs(b.tq - (fe - 0.25)) < 1e-6) { b.m = 1; b.F[0] = target; }
          else if (room > 0.25 + 1e-9 && buf.length < maxMel)
            buf.push({ ...b, m: 1, F: [target, 0, 0, 0], t: b.t + (fe - 0.25 - b.tq) / toQ, tq: fe - 0.25, vel: Math.fround(clamp(b.vel * 0.85, 0.02, 1)), gs: 0.25 / x.qps, len: 1, fin: false, kind: 0 });
          break;
        }
        default: break;
      }
    }
    finWindows((start, barEnd) => {
      if (fges === FG.cutBeat) return;
      const j0 = finJ0 >= 0 ? finJ0 : hc;
      const ref: MelNote = { t: start, tq: start, gs: 0.25 / x.qps, vel: Math.fround(o.vel), len: 1, kind: 0, skip: false, rc: -1, j: j0, m: 1, F: [0, 0, 0, 0] };
      melNotes(ref, j0, start, j0, 0.25);
      let best = -1;
      for (let i = 0; i < nb0; ++i)
        if (!buf[i].skip && buf[i].tq < start - 1e-9 && buf[i].tq > start - 4 - 1e-9 && (best < 0 || buf[i].tq > buf[best].tq)) {
          best = i; ref.m = buf[i].m; ref.F = [...buf[i].F]; ref.rc = buf[i].rc;
        }
      const total = fges === FG.rollTri || fges === FG.rollAcc ? 6 : 4;
      let target = 0;
      if (fges === FG.rise || fges === FG.fall) {
        const nx: MelNote = { ...ref, F: [...ref.F] };
        const jn = (Math.floor(barEnd / L + 1e-9) - c) * h;
        melNotes(nx, jn, barEnd, jn, 0.25);
        target = near(nextRoot(barEnd) + (fges === FG.rise ? -1 : 1), nx.F[0]);
      }
      for (let e = 0; e < total && buf.length < maxMel; ++e) {
        const off = fges === FG.rollAcc ? (e < 2 ? 0.5 * e : 1 + 0.25 * (e - 2)) : fges === FG.rollTri ? e / 6 : 0.25 * e;
        const st = fges === FG.rollAcc ? (e < 2 ? 0.5 : 0.25) : fges === FG.rollTri ? 1 / 6 : 0.25;
        const d: MelNote = { ...ref, F: [...ref.F], t: start + off, tq: start + off, gs: st / x.qps, len: 1, j: j0 + e, vel: Math.fround(clamp(o.vel * (0.55 + (0.45 * e) / Math.max(1, total - 1)), 0.02, 1)) };
        if (fges === FG.rise || fges === FG.fall) { d.m = 1; d.F[0] = fges === FG.rise ? target - (total - 1 - e) : target + (total - 1 - e); }
        buf.push(d);
      }
    });
    if (last && v === MV.trip) {
      const span = tempo ? Math.min(1, L) : 0.25 * L;
      const j0 = tripJ >= 0 ? tripJ : hc;
      for (let e = 0; e < 3 && buf.length < maxMel; ++e) {
        const bt = c * L + L - span + (e * span) / 3;
        const b: MelNote = { t: bt, tq: bt, gs: (span / 3) * unitSec, vel: Math.fround(clamp(o.vel * (0.75 + 0.125 * e), 0.02, 1)), len: 1, j: j0 + e, kind: 0, skip: false, m: 1, rc: -1, F: [0, 0, 0, 0] };
        melNotes(b, j0 + e, bt, j0 + e, tempo ? span / 3 : 0);
        buf.push(b);
      }
    }
    buf.sort((p1, p2) => (p1.t < p2.t ? -1 : p2.t < p1.t ? 1 : 0));
    const nb = buf.length;
    if (tempo)
      for (let i = 0; i < nb; ++i) {
        const b = buf[i];
        if (Math.abs(b.tq - Math.round(b.tq)) >= 1e-6) continue;
        const want = (last && v === MV.antic) || (antic > 0 && hash01(U(BigInt(x.seed + 53) * 2654435761n + BigInt(c) * 40503n + BigInt(o.k * 131 + b.j) * 9176n)) < antic);
        if (want && (i > 0 ? buf[i - 1].t : b.t - gapNomT) < b.t - 0.25 - 1e-9) { b.t -= 0.25; b.kind = 2; }
      }
    const put = (b: MelNote, tt: number, vv: number, Fv: number, gs: number, lm: number, kind: number, ci: number) => {
      const ad = x.scaleOnly ? o.value + Fv : Fv;
      const value = x.scaleOnly ? o.value + Fv : o.value + degreeSemis(x.scale, Fv);
      const alt = b.rc >= 0 ? borrowAlt(x.scale, b.rc, ((ad % n) + n) % n) : 0;
      emit({ t: tt, vel: vv, value, gapSec: gs, j: b.j, len: lm, alt, kind, ci });
    };
    for (let i = 0; i < nb; ++i) {
      const b = buf[i];
      if (b.skip) continue;
      const hasNext = i + 1 < nb;
      const gapT = hasNext ? buf[i + 1].t - b.t : gapNomT;
      const gapQ = gapT * toQ;
      let orn = ON.none as number;
      if (last && v === MV.echo) orn = ON.echo;
      else if (last && v === MV.appog) orn = ON.appog;
      else if (last && v === MV.brod) orn = ON.brod;
      else if (orn0 > ON.none && ornp > 0) {
        const key = U(BigInt(x.seed + 31) * 2246822519n + BigInt(c) * 3266489917n + BigInt(o.k * 131 + b.j) * 668265263n);
        if (hash01(key) < ornp) orn = orn0 === ON.random ? 1 + Math.min(4, Math.floor(hash01(U(key + 77n)) * 5)) : orn0;
      }
      if (b.m > 1 && orn !== ON.hold && orn !== ON.echo) orn = ON.none;
      let len = play === PL.stab ? Math.fround(b.len * Math.fround(0.35)) : b.len;
      const main = () => { for (let ci = 0; ci < b.m; ++ci) put(b, b.t, b.vel, b.F[ci], b.gs, len, b.kind, ci); };
      const soft = (g: number) => Math.fround(Math.max(0.02, b.vel * g));
      switch (orn) {
        case ON.pass:
          if (hasNext && buf[i + 1].m === 1 && Math.abs(buf[i + 1].F[0] - b.F[0]) >= 2) {
            len = Math.fround(len * 0.5);
            main();
            put(b, b.t + gapT * 0.5, soft(0.6), b.F[0] + Math.trunc((buf[i + 1].F[0] - b.F[0]) / 2), gapT * 0.5 * unitSec, 1, 1, 0);
          } else main();
          break;
        case ON.appog:
          if (gapQ >= 0.25 - 1e-9) { const off = gapQ >= 0.5 - 1e-9 ? 0.25 : 0.125; put(b, b.t - off / toQ, soft(0.6), b.F[0] + 1, off / x.qps, 1, 1, 0); }
          main();
          break;
        case ON.brod:
          if (gapQ >= 0.375 - 1e-9) {
            len = Math.fround(len * Math.fround(0.34));
            main();
            put(b, b.t + gapT / 3, soft(0.6), b.F[0] + 1, (gapT / 3) * unitSec, 1, 1, 0);
            put(b, b.t + (2 * gapT) / 3, soft(0.7), b.F[0], (gapT / 3) * unitSec, 1, 1, 0);
          } else main();
          break;
        case ON.hold:
          if (hasNext) {
            const end = i + 2 < nb ? buf[i + 2].t : buf[i + 1].t + gapNomT;
            len = Math.fround(-(((end - b.t) * 0.95 * unitSec) / Math.max(1e-6, b.gs)));
            buf[i + 1].skip = true;
          }
          main();
          break;
        case ON.echo:
          main();
          for (let ci = 0; ci < b.m; ++ci) put(b, b.t + 0.1875 / toQ, soft(0.4), b.F[ci], 0.1875 / x.qps, 1, 1, ci);
          break;
        default: main(); break;
      }
    }
    return;
  }
  if (!o.mel && last && v === DV.roll && tempo && L >= 1)
    for (let e = 4; e >= 1; --e) emit({ t: (c + 1) * L - e * 0.25, vel: Math.fround(clamp(o.vel * (1 - 0.12 * e), 0.02, 1)), value: o.value, gapSec: 0.25 / x.qps, j: 100 + e });
  // v7 : roulements de fin de phrase (comme le moteur)
  if (!o.mel && (fges === FG.roll || fges === FG.rollTri || fges === FG.rollAcc))
    finWindows((start) => {
      const total = fges === FG.roll ? 4 : 6;
      for (let e = 0; e < total; ++e) {
        const off = fges === FG.rollAcc ? (e < 2 ? 0.5 * e : 1 + 0.25 * (e - 2)) : fges === FG.rollTri ? e / 6 : 0.25 * e;
        const st = fges === FG.rollAcc ? (e < 2 ? 0.5 : 0.25) : fges === FG.rollTri ? 1 / 6 : 0.25;
        emit({ t: start + off, vel: Math.fround(clamp(o.vel * (0.55 + (0.45 * e) / (total - 1)), 0.02, 1)), value: o.value, gapSec: st / x.qps, j: 120 + e });
      }
    });
}

/** 29 nov. 2026 : coups propres à la variation d'ensemble (roulement final, son du premier temps) dans [q0, q1[. */
export function ensembleHits(x: Ctx, rollPad: number, firstPad: number, q0: number, q1: number, emit: (h: Hit) => void) {
  const B = Math.max(1, x.ensBars ?? 4), P = 4 * B, eVar = x.ensVar ?? 0, eFirst = x.ensFirst ?? 0;
  const fp = x.fp ?? { kick: 0, low: -1, mid: -1, high: -1, kickMask: 1, hatMask: 0 };
  const sn = rollPad, kk = fp.kick, lo = fp.low >= 0 ? fp.low : rollPad, mi = fp.mid >= 0 ? fp.mid : rollPad, hi = fp.high >= 0 ? fp.high : rollPad;
  const put = (t: number, vel: number, pad: number, stepQ: number) => {
    if (t >= q0 - 1e-12 && t < q1 - 1e-12) emit({ t, vel: Math.fround(clamp(vel, 0.02, 1)), value: pad, gapSec: stepQ / x.qps, j: 200 });
  };
  const roll = (t0: number, t1: number, step: number, v0: number, v1: number, pad: number) => {
    const n = Math.max(1, Math.round((t1 - t0) / step));
    for (let e = 0; e < n; ++e) put(t0 + e * step, v0 + ((v1 - v0) * e) / Math.max(1, n - 1), pad, step);
  };
  const seq = (t0: number, step: number, pads: number[], v0: number, v1: number) => {
    const n = pads.length;
    pads.forEach((pd, e) => put(t0 + e * step, v0 + ((v1 - v0) * e) / Math.max(1, n - 1), pd, step));
  };
  for (let ph = Math.max(0, Math.floor(q0 / P) - 1); ph <= Math.floor(q1 / P) + 1; ++ph) {
    const start = ph * P, end = start + P;
    if ((eFirst === EF.pad || eFirst === EF.both) && start >= q0 - 1e-12 && start < q1 - 1e-12) emit({ t: start, vel: 1, value: firstPad, gapSec: 0.5 / x.qps, j: 201 });
    switch (eVar) {
      case EV.roll:
        for (let e = 0; e < 4; ++e) {
          const t = start + P - 1 + e * 0.25;
          if (t >= q0 - 1e-12 && t < q1 - 1e-12) emit({ t, vel: Math.fround(0.5 + 0.15 * e), value: rollPad, gapSec: 0.25 / x.qps, j: 200 });
        }
        break;
      case EV.brRoll1: roll(end - 1, end, 0.125, 0.45, 1, sn); break;
      case EV.brRoll2: roll(end - 2, end - 1, 0.25, 0.45, 0.7, sn); roll(end - 1, end, 0.125, 0.72, 1, sn); break;
      case EV.brTri: case EV.rollTri: roll(end - 2, end, 1 / 6, 0.42, 1, sn); break;
      case EV.brToms: seq(end - 2, 0.25, [sn, sn, hi, hi, mi, mi, lo, lo], 0.6, 1); break;
      case EV.brKick: roll(end - 2, end - 1, 0.5, 0.7, 0.8, kk); roll(end - 1, end, 0.25, 0.82, 1, kk); break;
      case EV.roll2: roll(end - 2, end, 0.25, 0.4, 1, sn); break;
      case EV.rollAccel:
        roll(end - 4, end - 3, 0.5, 0.35, 0.45, sn); roll(end - 3, end - 2, 1 / 3, 0.5, 0.6, sn);
        roll(end - 2, end - 1, 0.25, 0.62, 0.8, sn); roll(end - 1, end, 0.125, 0.82, 1, sn);
        break;
      case EV.rollBar: roll(end - 4, end, 0.25, 0.3, 1, sn); break;
      case EV.build: case EV.build2: {
        const s0 = eVar === EV.build ? start : Math.max(start, end - 8), seg = (end - s0) / 4;
        const steps = [1, 0.5, 0.25, 0.125];
        for (let g = 0; g < 4; ++g) {
          const a = s0 + g * seg, st = Math.min(steps[g], seg);
          const n = Math.max(1, Math.round(seg / st));
          for (let e = 0; e < n; ++e) { const t = a + e * st; put(t, 0.3 + (0.7 * (t - s0)) / (end - s0), sn, st); }
        }
        break;
      }
      case EV.poly3: for (let e = 0; e < 6; ++e) put(end - 4 + e * 0.75, 0.5 + 0.1 * e, sn, 0.75); break;
      case EV.tomsDown: seq(end - 1, 0.25, [hi, hi, mi, lo], 0.7, 1); break;
      case EV.tomsUp: seq(end - 2, 0.25, [lo, lo, mi, mi, hi, hi, sn, sn], 0.55, 1); break;
      case EV.tomsTri: seq(end - 2, 1 / 6, [hi, hi, hi, hi, mi, mi, mi, mi, lo, lo, lo, lo], 0.55, 1); break;
      case EV.rockFill: seq(end - 2, 0.25, [sn, sn, sn, sn, hi, mi, lo, lo], 0.55, 1); break;
      case EV.kickRoll: roll(end - 1, end, 0.25, 0.7, 1, kk); break;
      case EV.kickRollBar:
        roll(end - 4, end - 2, 0.5, 0.6, 0.75, kk); roll(end - 2, end - 1, 0.25, 0.78, 0.88, kk); roll(end - 1, end, 0.125, 0.9, 1, kk);
        break;
      default: break;
    }
  }
}

/** 29 nov. 2026 : cycle des quintes (synthés) — la tonalité à l'instant q (comme le moteur : keyAt). */
export const KM = { none: 0, fifthUp: 1, fifthDown: 2, relative: 3, parallel: 4, dominant: 5, subdominant: 6, i4v: 7, neighbours: 8, toneUp: 9, semiUp: 10 } as const;
/** Durée d'une tonalité en noires ; négative : -(rythme irrégulier + 1) (comme le moteur). */
export const KEY_PER_Q = [8, 16, 32, 64, 128, 4, 2, -2, -1, -11, -5, -12, -6];
export const keyStep = (perQ: number, q: number) => (perQ < 0 ? patStep(Math.round(-perQ) - 1, q) : Math.floor(Math.max(0, q) / Math.max(1, perQ)));
/** Durée (en noires) d'un tour complet de n tonalités. */
export function keysQ(perQ: number, count: number): number {
  if (perQ >= 0) return count * perQ;
  const P = RHYTHM_PATS[Math.round(-perQ) - 1];
  let t = 0; for (let i = 0; i < count; ++i) t += P[i % P.length];
  return t;
}
/** 29 nov. 2026 : gammes sans majeur ni mineur (comme le moteur : fixedModeScale). */
export const fixedModeScale = (sc: number) => sc === 11 || sc === 14 || (sc >= 15 && sc !== 27 && sc !== 28 && sc !== 31);
export const majorLike = (sc: number) => sc === 0 || sc === 5 || sc === 6 || sc === 8 || sc === 31;
export function otherModeScale(sc: number): number {
  if (fixedModeScale(sc)) return sc;
  switch (sc) { case 0: case 5: case 6: case 31: return 1; case 8: return 9; case 9: case 10: return 8; default: return 0; }
}
export const foldKey = (x: number) => ((((x % 12) + 12 + 5) % 12) - 5);
export type Key = { add: number; scale: number };
/** 29 nov. 2026 : ordre manuel des tonalités (comme le moteur : pathKeyAt) — cases 0 vide, 1-12 majeures dans l'ordre du
    cycle (Do, Sol, Ré…), 13-24 leurs relatives mineures (La m, Mi m…) ; les cases remplies jouent dans l'ordre. */
export const PATH_SLOTS = 5;
const PATH_MAJ = [0, 7, 2, 9, 4, 11, 6, 1, 8, 3, 10, 5];
export const pathRoot = (v: number) => (v <= 12 ? PATH_MAJ[Math.max(1, Math.min(12, v)) - 1] : (PATH_MAJ[Math.max(13, Math.min(24, v)) - 13] + 9) % 12);
export function pathKeyAt(slots: number[], perQ: number, tonic: number, baseScale: number, q: number): Key | null {
  const filled = slots.slice(0, PATH_SLOTS).filter((v) => v >= 1 && v <= 24);
  if (filled.length === 0) return null;
  const st = keyStep(perQ, q);
  const v = filled[st % filled.length];
  const minor = v > 12;
  const fixedMode = fixedModeScale(baseScale);
  return { add: foldKey(pathRoot(v) - tonic), scale: fixedMode || majorLike(baseScale) === !minor ? baseScale : otherModeScale(baseScale) };
}
export function keyAt(move: number, perQ: number, seed: number, baseScale: number, q: number): Key {
  const k: Key = { add: 0, scale: baseScale };
  if (move <= KM.none || move > KM.semiUp) return k;
  const st = keyStep(perQ, q);
  const odd = (st & 1) !== 0;
  const fixedMode = fixedModeScale(baseScale);
  const relative = (x: Key) => { if (fixedMode) return; x.add += majorLike(x.scale) ? -3 : 3; x.scale = otherModeScale(x.scale); };
  switch (move) {
    case KM.fifthUp: k.add = foldKey((7 * st) % 12); break;
    case KM.fifthDown: k.add = foldKey((5 * st) % 12); break;
    case KM.relative: if (odd) relative(k); break;
    case KM.parallel: if (odd && !fixedMode) k.scale = otherModeScale(k.scale); break;
    case KM.dominant: if (odd) k.add = foldKey(7); break;
    case KM.subdominant: if (odd) k.add = foldKey(5); break;
    case KM.i4v: k.add = foldKey([0, 5, 7, 0][st % 4]); break;
    case KM.neighbours:
      if (st > 0) {
        const pick = Math.min(5, Math.floor(hash01(U(BigInt(seed + 11) * 2654435761n + BigInt(st) * 40503n)) * 6));
        if (pick === 1 || pick === 4) k.add = foldKey(7);
        if (pick === 2 || pick === 5) k.add = foldKey(5);
        if (pick >= 3) relative(k);
        k.add = foldKey(k.add);
      }
      break;
    case KM.toneUp: k.add = foldKey((2 * st) % 12); break;
    case KM.semiUp: k.add = foldKey(st % 12); break;
    default: break;
  }
  return k;
}

/** Les coups d'une orbite entre 0 et totalQ noires (libre : converti en noires au tempo donné). */
export function orbitHitsQ(o: Orb, x: Ctx, totalQ: number): Hit[] {
  const out: Hit[] = [];
  const tempo = o.lq > 0;
  const toQ = tempo ? 1 : x.qps;
  const L = tempo ? o.lq : Math.max(0.1, o.T);
  for (let c = 0; c * L * toQ < totalQ + L * toQ && c < 100000; ++c)
    tourHits(o, { ...x, ppqNow: c * L * toQ }, c, (h) => { const tq = h.t * toQ; if (tq >= 0 && tq < totalQ - 1e-9) out.push({ ...h, t: tq }); });
  out.sort((a, b) => a.t - b.t);
  return out;
}

/** Valeur musicale d'un écart (en noires), ou "" quand elle n'a pas de nom simple. */
export function noteValueName(gapQ: number): string {
  const names: [number, string][] = [[4, "rondes"], [2, "blanches"], [3, "blanches pointées"], [1, "noires"], [1.5, "noires pointées"], [0.5, "croches"],
    [0.75, "croches pointées"], [0.25, "doubles croches"], [0.125, "triples croches"], [2 / 3, "triolets de noires"], [1 / 3, "triolets de croches"], [1 / 6, "triolets de doubles"]];
  for (const [q, nm] of names) if (Math.abs(gapQ - q) < 1e-6) return nm;
  return "";
}

/** Position musicale (en noires depuis le début du tour) : « temps 2 + 1 croche », « contretemps »… */
export function positionName(q: number, cycleQ: number): string {
  const beat = Math.floor(q + 1e-6), f = q - beat;
  const fracs: [number, string][] = [[0, ""], [0.5, "1 croche"], [0.25, "1 double"], [0.75, "3 doubles"], [1 / 3, "1 triolet"], [2 / 3, "2 triolets"],
    [0.125, "1 triple croche"], [0.375, "3 triples croches"], [0.625, "5 triples croches"], [0.875, "7 triples croches"], [1 / 6, "1 triolet de double"], [5 / 6, "5 triolets de doubles"]];
  const fr = fracs.find(([v]) => Math.abs(f - v) < 1e-3);
  if (!fr) return "";
  if (cycleQ <= 1) return fr[1] === "" ? "sur le temps" : fr[1] === "1 croche" ? "contretemps (+ 1 croche)" : `+ ${fr[1]}`;
  return fr[1] === "" ? `temps ${beat + 1}` : fr[1] === "1 croche" ? `temps ${beat + 1}, contretemps` : `temps ${beat + 1} + ${fr[1]}`;
}
