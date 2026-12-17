// Groovebox — OFAD — AGPL-3.0-or-later
// Orbitorium (28 nov. 2026, essai sur la batterie Club 90) : une autre façon d'écrire un rythme, sans poser de
// notes. Le centre (la grosse caisse) et les orbites des autres sons ; chaque planète tourne à la vitesse de son
// cycle et s'allume à chaque coup (position lue dans l'état de l'instrument) ; quand deux planètes frappent
// ensemble, un trait les relie (alignement). On choisit une orbite en la touchant : son (les places s'échangent),
// cycle (au tempo ou libre, en secondes), coups par tour, départ, sens, vélocité, probabilité, coupure, solo,
// cadenas. Swing et gravité communs. Hasard (places, cycles, coups) qui respecte les cadenas, avec retour en
// arrière. « Imprimer » recopie N mesures dans le pattern de la piste ; « Lire le pattern » fait l'inverse.
// 28 nov. 2026 (après-midi) : mode MÉLODIQUE pour les synthés (essai sur Good Doctor 2) — 8 orbites qui jouent des
// notes (degrés de la gamme choisie, ou demi-tons), le centre joue la tonique ; hasard des notes limité à la gamme ;
// durée des notes ; « Imprimer » écrit notes et durées dans le pattern (une ligne par orbite).
// 28 nov. 2026 (soir) : v2 — grille musicale par orbite (croches, doubles, triples croches, triolets ; coups
// répartis à l'euclidienne), départ et coups écrits en musique (temps 2, contretemps, croches pointées…),
// rythme du tour en grille « x..x..x. », accents, phrase et variation de fin de phrase ; synthés : motif
// mélodique, ambitus, longueur, progression d'accords, évolution ; batteries : motifs rythmiques (montée de
// caisse claire, ralenti, roulements, flam, écho, galop), fill, roulement final, break. Préréglages par style,
// hasard guidé par style (Nouveau / Varier) ; « Annuler » revient sur tout le dernier changement.
// 29 nov. 2026 : v3 — synthés : pas du motif (seconde, tierce, quarte, quinte) et décalage (canon entre orbites),
// 8 motifs de plus, 15 progressions de plus ; batteries : 4 motifs rythmiques de plus (fantôme avant, drag,
// triolet, bégaiement) ; l'arpège de la piste en marche joue les notes des orbites (indiqué en tête).
// 29 nov. 2026 (retours d'Henrico) : l'Orbitorium mélodique sur tous les synthés (son écran à partir de la valeur 64
// de l'état de l'instrument) ; le système d'orbites reste visible quand on fait défiler la page ; les noms des notes
// décalés de l'axe, sur fond sombre ; copier / coller les réglages d'une orbite sur une autre (ou sur l'orbite d'un
// autre synthé) ; coupure, solo et cadenas sur une ligne ; batteries : variation d'ENSEMBLE (fill, plus dense,
// silence, break, roulement final sur la dernière mesure de la phrase) et premier temps de la phrase (accent, crash).
// 30 nov. 2026 (demande d'Henrico) : « Init » (tout muet sauf le centre, un coup par temps) ; « Mes orbites » : tout
// l'Orbitorium enregistré sous un nom (sans le son), en tête du menu des préréglages, rappelé sur n'importe quel synthé
// (ou n'importe quelle batterie : les sons sont remis à leur place sur un autre kit) ; types d'orbite : une orbite
// enregistrée seule, rappelée sur l'orbite choisie (mêmes règles que Copier / Coller).

import { useEffect, useRef, useState } from "react";
import { actions, cutIfKitAsks, hasNative, showMessage, useStore, type OrbiPresetKind } from "../../engine/store";
import { cleanName } from "../../controls/PresetPanel";
import { translate } from "../../i18n";
import { toNorm, toPlain } from "../../engine/params";
import { STEPS_PER_BAR, type ModuleDesc } from "../../engine/protocol";
import { paramAddress } from "../../controls/bindings";
import { Control, type Ctl } from "./SynthPanel";
import { CHORD_Q, RHYTHM_PATS, chordIndexAt, chordPatOf, chordsQ, keysQ, CM_MAX, CM_REST, ENS_BARS, EVOL_Q, FIN_BARS, FREE, GRID_SPQ, KEY_PER_Q, LEN_Q, M, MV, PHRASE, PROGS, SCALES, chooseVoicing, chordOff, degreeSemis, ensembleHits, fillPadsOf, hitLenSec, keyAt, motifScalable, pathKeyAt, noteValueName, orbitHitsQ, positionName, tourHits, type Ctx, type Orb } from "./orbiCore";
import { OrbiFifths } from "./OrbiFifths";
import { SliceCards } from "./SliceCards";
import { DRUM_PRESETS, MEL_PRESETS, STYLES, STYLE_DRUM, STYLE_MEL, resolveRoles, roleAccent, type OrbPreset } from "./orbiPresets";
import { initValues, presetValues } from "./orbiApply";
import { CIRCLE_PRESETS, ROLES, N_FIGS, N_TRANS, RING_NAMES, circCell, circleNotes, circleSpan, circlePresetValues, readCircle, type CirclePreset } from "./orbiCircle";

/** 29 nov. 2026 (soir) : nombre de degrés de chaque accordage de Mycélium (src/synth/Tuning.h, même ordre). */
const TUN_COUNT = [12, 12, 12, 12, 12, 24, 19, 22, 31, 7, 5, 5, 7, 7, 8, 13];
/** Arrondi comme std::lround (la moitié s'éloigne de zéro). */
const lround = (x: number) => Math.sign(x) * Math.round(Math.abs(x));

const COLORS = ["#ffd166", "#ef476f", "#06d6a0", "#118ab2", "#f78c6b", "#9b6bff", "#22e6ff", "#b6ff3b", "#ff3df2", "#ffb02e", "#8ecae6", "#e9c46a", "#f4a261", "#2ec4b6", "#cdb4db", "#90be6d"];
const LEN_SHORT = ["1/4 t", "1/2 t", "1 t", "2 t", "3 t", "1 mes.", "5 t", "6 t", "7 t", "2 mes.", "3 mes.", "4 mes.", "8 mes.", "16 mes.", "libre"];
const GRID_NAMES = ["", "croches", "doubles croches", "triples croches", "triolets de croches", "triolets de doubles"];
const BARS = [1, 2, 4, 8, 16, 32];
/** 2 déc. 2026 : grilles du pattern pour « Imprimer » : [division du pattern, pas par mesure] (de la plus simple à la plus fine) */
const GRIDS: [number, number][] = [[2, 16], [3, 24], [4, 32], [6, 48], [7, 64]];
/** 30 nov. 2026 : variations des synthés rangées par groupes (mêmes numéros que le moteur). */
const MEL_VAR_GROUPS: [string, number[]][] = [
  ["Mélodie", [1, 2, 3, 4, 5, 8]],
  ["Accords", [9, 10, 11]],
  ["Rythme", [6, 7, 12, 13, 14, 15, 16]],
  ["Ornements", [17, 18, 19]],
];
const NOTE_FR = ["Do", "Do♯", "Ré", "Mi♭", "Mi", "Fa", "Fa♯", "Sol", "La♭", "La", "Si♭", "Si"];
const NOTE_EN = ["C", "C♯", "D", "E♭", "E", "F", "F♯", "G", "A♭", "A", "B♭", "B"];
// 1er déc. 2026 (soir) : noms des notes des orbites écrits dans la tonalité (do mineur : La♭, Si♭ ; mi majeur : Sol♯),
// comme les accords ; avant, toujours en dièses (Sol#, La#). Gamme à 7 notes : l'écriture qui donne 7 lettres
// différentes ; sinon : bémols sur les toniques noires (sauf fa♯) et sur les gammes mineures à tonique blanche ≠ si, mi, la.
const SPELL = { fr: [["Do", "Do♯", "Ré", "Ré♯", "Mi", "Fa", "Fa♯", "Sol", "Sol♯", "La", "La♯", "Si"], ["Do", "Ré♭", "Ré", "Mi♭", "Mi", "Fa", "Sol♭", "Sol", "La♭", "La", "Si♭", "Si"]],
  en: [["C", "C♯", "D", "D♯", "E", "F", "F♯", "G", "G♯", "A", "A♯", "B"], ["C", "D♭", "D", "E♭", "E", "F", "G♭", "G", "A♭", "A", "B♭", "B"]] };
const LETTER = [[0, 0, 1, 1, 2, 3, 3, 4, 4, 5, 5, 6], [0, 1, 1, 2, 2, 3, 4, 4, 5, 5, 6, 6]];
const flatsFor = (scale: number, root: number) => {
  const r = ((root % 12) + 12) % 12, pcs = (SCALES[scale] ?? SCALES[0]).map((x) => (x + r) % 12);
  const [ds, df] = LETTER.map((L) => new Set(pcs.map((q) => L[q])).size);
  if (ds !== df) return df > ds;
  if ([1, 3, 8, 10].includes(r)) return true;
  if (r === 6) return false;
  return pcs.includes((r + 3) % 12) && [0, 2, 5, 7].includes(r);
};
/** 1er déc. 2026 : textes dessinés sur le schéma (la traduction de la page ne voit pas le canevas). */
const tc = (x: string) => (document.documentElement.lang === "en" ? translate(x) : x);

/** 29 nov. 2026 : réglages d'une orbite copiés (en unités réelles, par nom de champ) ; le son ou la note, la coupure,
    le solo et le cadenas de l'orbite qui reçoit restent les siens. Se colle sur une orbite du même genre (synthé ou
    batterie), aussi sur un autre instrument. */
let orbitClip: { mel: boolean; from: string; values: Record<string, number> } | null = null;

type Orbit = {
  pad: number; gate: number; len: number; hits: number; rot: number; free: number; vel: number; prob: number; back: boolean; mute: boolean; solo: boolean; lock: boolean;
  grid: number; acc: number; vari: number; phrase: number; motif: number; amb: number; mlen: number; follow: number;
  step: number; shift: number;
  play: number; orn: number; ornp: number; antic: number; // 30 nov. 2026 : « Composition »
  fper: number; fges: number; when: number; fmot: number; // 1er déc. 2026 : fin de phrase, mesures jouées
};

function useInst(channel: number, m: ModuleDesc) {
  const values = useStore((s) => s.channels[channel]?.inst);
  const idx = (id: string) => m.params.findIndex((p) => p.id === id);
  const has = (id: string) => idx(id) >= 0;
  const get = (id: string) => { const i = idx(id); return i < 0 || !values ? 0 : toPlain(m.params[i], values[i] ?? 0); };
  // 2 déc. 2026 (Henrico) : pendant un hasard ou une variation, seuls les réglages choisis sur la ligne « Touche »
  // (orbites et familles de réglages) changent ; le reste garde la même base
  const scopeRef = useRef<((id: string) => boolean) | null>(null);
  const set = (id: string, plain: number) => { if (scopeRef.current && !scopeRef.current(id)) return; const i = idx(id); if (i >= 0) actions.setParam(paramAddress(channel, "inst", 0, i), toNorm(m.params[i], plain)); };
  const def = (id: string) => { const i = idx(id); return i < 0 ? 0 : m.params[i].def; };
  return { get, set, has, def, scopeRef };
}

const rnd = (n: number) => Math.floor(Math.random() * n);
const pick = <T,>(a: T[]): T => a[rnd(a.length)];

/** La page Orbitorium : le système d'orbites à gauche, l'orbite choisie, le hasard et l'impression à droite. */
export function OrbitoriumPanel({ channel, module: m }: { channel: number; module: ModuleDesc }) {
  const { get, set, has, def, scopeRef } = useInst(channel, m);
  const status = useStore((s) => (s.focus === channel ? s.tick.inst : undefined)) ?? [];
  const phone = useStore((s) => !!s.ui.phone);
  const focused = useStore((s) => s.focus === channel);
  const pattern = useStore((s) => s.pattern);
  const bpm = useStore((s) => s.tick.t.bpm);
  const tPos = useStore((s) => (s.tick.t.playing ? s.tick.t.ppq : -1)); // 30 nov. 2026 : accord en cours (lecture)
  const [sel, setSel] = useState(0);
  const [barsSel, setBars] = useState(0); // 2 déc. 2026 : 0 = « Phrase entière » (toute la longueur réglée, breaks compris)
  const [confirm, setConfirm] = useState(false);
  const [aimOrbs, setAimOrbs] = useState<boolean[]>(() => Array.from({ length: 16 }, () => true));
  const [aimKinds, setAimKinds] = useState<Record<string, boolean>>({ note: true, rythme: true, motif: true, fin: true, accent: true, global: true });
  const [style, setStyle] = useState("Trance");
  const [presetName, setPresetName] = useState("");
  // 30 nov. 2026 : préréglages de l'utilisateur (« Mes orbites » et types d'orbite), nom en cours d'enregistrement
  const catalog = useStore((s) => s.catalog);
  const [mine, setMine] = useState<string[]>([]);
  const [mineOrb, setMineOrb] = useState<string[]>([]);
  const [lastOrb, setLastOrb] = useState("");
  const [saving, setSaving] = useState<{ what: "orbs" | "orb"; name: string; exists?: boolean } | null>(null);
  const [trash, setTrash] = useState<{ what: "orbs" | "orb"; name: string } | null>(null);
  const cv = useRef<HTMLCanvasElement>(null);
  // 29 nov. 2026 : le ciel reste visible pendant le défilement (PC) et tient dans la hauteur du cadre qui défile
  const skyRef = useRef<HTMLDivElement>(null);
  const [skyMax, setSkyMax] = useState<number | null>(null);
  // batterie (16 orbites, des sons) ou synthé (8 orbites, des notes)
  const mel = m.params.some((p) => p.id === "omon");
  const PX = mel ? "om" : "ob", ON = mel ? "omon" : "orbion", SW = mel ? "omswing" : "orbiswing", VAL = mel ? "note" : "pad";
  const N = mel ? 8 : 16;
  // 29 nov. 2026 : l'écran de l'Orbitorium suit celui de l'instrument à partir de la valeur 64 (synthés, DFAM)
  const so = status.length >= 64 + 33 ? 64 : 0;
  const ens = !mel && has("orbiensvar"); // 29 nov. 2026 : variation d'ensemble des batteries
  const v2 = has(`${PX}1grid`);
  const v3 = mel && has("om1step");
  // 29 nov. 2026 : l'arpège de la piste en marche joue les notes des orbites (synthés qui ont un arpège)
  const arpOn = mel && has("arp_mode") && get("arp_mode") >= 0.5 && (!has("arp_on") || get("arp_on") > 0.5);
  const progIn = Array.from({ length: PROGS.length - 1 }, (_, i) => i + 1);
  const scale = Math.round(get("omscale")), scaleOnly = get("omscaleonly") > 0.5;
  const rootNote = 12 * (Math.round(get("omoct")) + 1) + Math.round(get("omroot"));
  // 29 nov. 2026 (soir) : synthé accordé (Mycélium) dont l'accordage n'a pas 12 degrés : une touche = un degré de
  // l'accordage, l'octave de l'Orbitorium vaut une période (même calcul que Runner::noteOf dans Orbitorium.h)
  const tunN = has("tunsys") ? TUN_COUNT[Math.round(get("tunsys"))] ?? 12 : 12;
  const tuned = mel && tunN !== 12;
  const tunRoot = has("tunroot") ? ((Math.round(get("tunroot")) % 12) + 12) % 12 : 0;
  const tunKey = (v: number, add = 0) => Math.max(0, Math.min(127, 60 + tunRoot + (Math.round(get("omoct")) - 4) * tunN
    + lround(((((Math.round(get("omroot")) % 12) + 12) % 12) - tunRoot + add) * tunN / 12) + v));
  const tunName = (key: number) => { const s = key - 60 - tunRoot, o = Math.floor(s / tunN); return `d${s - o * tunN + 1} o${o + 4}`; };
  const melNote = (v: number) => tuned ? tunKey(v) : Math.max(0, Math.min(127, rootNote + (scaleOnly ? degreeSemis(scale, v) : v)));
  const spell = SPELL[document.documentElement.lang === "en" ? "en" : "fr"][flatsFor(scale, Math.round(get("omroot"))) ? 1 : 0];
  const noteName = (key: number) => tuned ? tunName(key) : `${spell[((key % 12) + 12) % 12]}${Math.floor(key / 12) - 2}`;
  // batteries : les pads, ou le seul son des percussions à une voix (DFAM, Kick Forge)
  const pads = mel ? Array.from({ length: 49 }, (_, i) => noteName(melNote(i - 24))) : m.padNames?.length ? m.padNames : m.params.find((p) => p.id === "ob1pad")?.choices ?? [];
  const kinds = m.padKinds?.length ? m.padKinds : pads.map(() => "kick");
  const label = (v: number) => (mel ? noteName(melNote(v)) + (scaleOnly && !tuned ? ` · degré ${v >= 0 ? v + 1 : v}` : "") : pads[v] ?? "");
  const colorOf = (o: Orbit, k: number) => COLORS[(mel ? k : o.pad) % COLORS.length];
  const orbit = (k: number): Orbit => {
    const id = `${PX}${k + 1}`;
    return {
      pad: Math.round(get(`${id}${VAL}`)), gate: get(`${id}gate`) / 100, len: Math.round(get(`${id}len`)), hits: Math.round(get(`${id}hits`)), rot: get(`${id}rot`) / 100,
      free: get(`${id}free`), vel: get(`${id}vel`) / 100, prob: get(`${id}prob`) / 100, back: get(`${id}dir`) > 0.5,
      mute: get(`${id}mute`) > 0.5, solo: get(`${id}solo`) > 0.5, lock: get(`${id}lock`) > 0.5,
      grid: Math.round(get(`${id}grid`)), acc: Math.round(get(`${id}acc`)), vari: Math.round(get(`${id}var`)), phrase: Math.round(get(`${id}phrase`) || 0),
      motif: Math.round(get(mel ? `${id}motif` : `${id}rmotif`)), amb: Math.round(get(`${id}amb`)) || 4, mlen: Math.round(get(`${id}mlen`)), follow: !v2 ? 1 : Math.round(get(`${id}follow`)), // 30 nov. 2026 : 4 choix (Non, Transpose, Aimant temps forts / toutes)
      step: Math.round(get(`${id}step`)), shift: Math.round(get(`${id}shift`)),
      play: Math.round(get(`${id}play`)), orn: Math.round(get(`${id}orn`)), ornp: get(`${id}ornp`) / 100, antic: get(`${id}antic`) / 100,
      fper: FIN_BARS[Math.round(get(`${id}fper`))] ?? 0, fges: Math.round(get(`${id}fges`)), when: Math.round(get(`${id}when`)), fmot: Math.round(get(`${id}fmot`)),
    };
  };
  const orbits = Array.from({ length: N }, (_, k) => orbit(k));
  const on = get(ON) > 0.5;
  const running = (status[so] ?? 0) > 0.5;
  const anySolo = orbits.some((o) => o.solo);
  const qps = Math.max(20, bpm || 120) / 60;
  // le contexte et les orbites du générateur (mêmes calculs que le moteur)
  const ctx: Ctx = {
    qps, swingQ: (Math.min(75, Math.max(50, get(SW))) / 100 - 0.5) * 0.5, ppqNow: 0, scale, scaleSize: SCALES[Math.max(0, Math.min(SCALES.length - 1, scale))].length, scaleOnly,
    prog: v2 && mel ? Math.round(get("omprog")) : 0, chordQ: CHORD_Q[Math.round(get("omchord"))] ?? 4, chordPat: chordPatOf(Math.round(get("omchord"))), evol: v2 && mel ? get("omevol") / 100 : 0,
    evolQ: EVOL_Q[Math.round(get("omevolper"))] ?? 32, seed: Math.round(get(mel ? "omseed" : "orbiseed")),
    ensVar: ens ? Math.round(get("orbiensvar")) : 0, ensBars: ENS_BARS[Math.round(get("orbiensphr"))] ?? 4, ensCentre: ens && get("orbiensscope") > 0.5,
    ensFirst: ens ? Math.round(get("orbiensfirst")) : 0,
    fp: fillPadsOf(m.padKinds ?? [], m.padNames ?? []), // 30 nov. 2026 : sons du kit pour les fills (comme le moteur)
    // 30 nov. 2026 : « Composition » (comme le moteur)
    voice: mel ? Math.round(get("omvoice")) : 0, sev: mel && get("om7th") > 0.5, bassInv: mel && get("ombass") > 0.5, form: mel ? Math.round(get("omform")) : 0,
    borrow: mel ? Math.round(get("omborrow")) : 0, accF: mel && has("omaccf") ? get("omaccf") / 100 : 0, accT: has("omacct") ? Math.round(get("omacct")) : 2,
    // 1er déc. 2026 : Mon motif A / B (comme le moteur)
    cmLen: mel ? [Math.round(get("omcmalen")) || 8, Math.round(get("omcmblen")) || 8] : undefined,
    cm: mel ? ["a", "b"].map((w) => Array.from({ length: CM_MAX }, (_, i) => Math.round(get(`omcm${w}${i + 1}`)))) : undefined,
  };
  const coreOrb = (o: Orbit, k: number): Orb => ({
    k, hits: o.hits, value: o.pad, lq: LEN_Q[o.len] ?? 1, T: Math.max(0.1, o.free), rot: o.rot, vel: o.vel, prob: o.prob, back: o.back, mel, follow: o.follow,
    grid: o.grid, acc: o.acc, vari: o.vari, phrase: PHRASE[o.phrase] ?? 4, motif: o.motif, amb: o.amb, mlen: o.mlen, step: o.step, shift: o.shift,
    play: o.play, orn: o.orn, ornp: o.ornp, antic: o.antic,
    fper: o.fper, fges: o.fges, when: o.when, fmot: o.fmot,
  });
  // 2 déc. 2026 (soir) : le cercle — la fondamentale (orbite 0) et ses sept écarts (orbites 1 à 7), comme le moteur
  const cs = mel ? readCircle(get, has) : null;
  // 3 déc. 2026 (Henrico : « qu'il n'y ait que le Cercle ») : le mode Libre est retiré ; un réglage resté en Libre passe au Cercle
  const libreLeft = mel && has("omcircle") && get("omcircle") < 0.5;
  useEffect(() => { if (libreLeft) set("omcircle", 1); }, [libreLeft]); // eslint-disable-line react-hooks/exhaustive-deps
  const circ = !!cs && cs.on && (LEN_Q[orbits[0]?.len ?? 2] ?? 1) > 0;
  const cycNow = circ && cs && tPos >= 0 ? Math.floor(tPos / cs.cycQ) : 0;
  const cycNotes = (cyc: number) => { const out: [number, { t: number; value: number }][] = []; if (circ && cs) circleNotes(coreOrb(orbits[0], 0), ctx, cs, cyc, (k, h) => out.push([k, h]), orbits.slice(0, 8).map((o, i) => coreOrb(o, i))); return out; };
  /** Places des coups du premier tour (0..1), pour les marques de l'écran ; synthés : part du tour où la note est
      tenue (Durée : part de l'écart jusqu'au coup suivant). */
  const tourMarks = (o: Orbit, k: number) => {
    // 30 nov. 2026 : avec le genre du coup (0 note, 1 ornement, 2 anticipation : couleurs à part sur l'orbite)
    const b = coreOrb(o, k), L = b.lq > 0 ? b.lq : b.T, out: [number, number][] = [];
    tourHits({ ...b, prob: 1 }, ctx, 0, (h) => out.push([((h.t / L) % 1 + 1) % 1, h.kind ?? 0]));
    return out;
  };
  const tourHolds = (o: Orbit, k: number) => {
    const b = coreOrb(o, k), L = b.lq > 0 ? b.lq : b.T, out: [number, number][] = [];
    tourHits({ ...b, prob: 1 }, ctx, 0, (h) => {
      const lenSec = hitLenSec(h, o.gate * 100); // 30 nov. 2026 : accents sur la durée, notes liées, accords courts
      out.push([((h.t / L) % 1 + 1) % 1, Math.min(0.98, (lenSec * (b.lq > 0 ? qps : 1)) / L)]);
    });
    return out;
  };

  useEffect(() => {
    if (phone) { setSkyMax(null); return; }
    const sky = skyRef.current;
    let el = sky?.parentElement ?? null;
    while (el && !/auto|scroll/.test(getComputedStyle(el).overflowY)) el = el.parentElement;
    if (!el || typeof ResizeObserver === "undefined") return;
    const box = el;
    const ro = new ResizeObserver(() => setSkyMax(Math.max(220, Math.floor(box.clientHeight - 12))));
    ro.observe(box);
    return () => ro.disconnect();
  }, [phone]);

  useEffect(() => {
    const c = cv.current, g = c?.getContext("2d");
    if (!c || !g) return;
    const W = c.width, H = c.height, cx = W / 2, cy = H / 2;
    g.fillStyle = "#0b0b12"; g.fillRect(0, 0, W, H);
    if (circ && cs) {
      // le cercle : la fondamentale au centre, un anneau par écart (plus loin = plus haut), les notes du cycle de vie en
      // cours placées sur le tour, l'aiguille qui tourne ; une note de variante B en blanc
      const ringR = (k: number) => (k === 0 ? W * 0.06 : W * (0.13 + (k - 1) * 0.055));
      const t0 = cycNow * cs.cycQ;
      for (let k = 1; k < 8; ++k) {
        const used = cs.life[k].some((v) => v > 0);
        const o = orbits[k], silent = o.mute || (anySolo && !o.solo);
        g.strokeStyle = sel === k ? "rgba(255,255,255,0.8)" : used && !silent ? COLORS[k] + "88" : "rgba(255,255,255,0.08)";
        g.lineWidth = sel === k ? 2 : 1; g.setLineDash(used ? [] : [3, 5]);
        g.beginPath(); g.arc(cx, cy, ringR(k), 0, Math.PI * 2); g.stroke(); g.setLineDash([]);
      }
      // graduations des temps
      g.strokeStyle = "rgba(255,255,255,0.18)"; g.lineWidth = 1;
      for (let b = 0; b < cs.cycQ; ++b) { const a = (b / cs.cycQ) * Math.PI * 2 - Math.PI / 2; g.beginPath(); g.moveTo(cx + Math.cos(a) * W * 0.47, cy + Math.sin(a) * W * 0.47); g.lineTo(cx + Math.cos(a) * W * 0.49, cy + Math.sin(a) * W * 0.49); g.stroke(); }
      const notes = cycNotes(cycNow);
      for (const [k, h] of notes) {
        const ph = (h.t - t0) / cs.cycQ, a = ph * Math.PI * 2 - Math.PI / 2, r = k === 0 ? W * 0.1 : ringR(k);
        const o = orbits[k], silent = o.mute || (anySolo && !o.solo);
        const lit = tPos >= h.t - 0.01 && tPos < h.t + 0.12;
        const b = circCell(cs, k, cycNow) === 2;
        g.globalAlpha = silent ? 0.3 : 1;
        g.fillStyle = b ? "#ffffff" : COLORS[k]; g.shadowColor = COLORS[k]; g.shadowBlur = lit ? 18 : 0;
        g.beginPath(); g.arc(cx + Math.cos(a) * r, cy + Math.sin(a) * r, lit ? 6 : 3.5, 0, Math.PI * 2); g.fill();
        if (b) { g.strokeStyle = COLORS[k]; g.lineWidth = 1.5; g.stroke(); }
        g.shadowBlur = 0; g.globalAlpha = 1;
      }
      // la fondamentale
      const flash = status[so + 17] ?? 0;
      g.fillStyle = COLORS[0]; g.shadowColor = COLORS[0]; g.shadowBlur = 8 + 24 * flash;
      g.beginPath(); g.arc(cx, cy, ringR(0) * (1 + 0.3 * flash), 0, Math.PI * 2); g.fill(); g.shadowBlur = 0;
      if (sel === 0) { g.strokeStyle = "#fff"; g.lineWidth = 2; g.beginPath(); g.arc(cx, cy, ringR(0) + 6, 0, Math.PI * 2); g.stroke(); }
      const cn = running && (status[so + 33] ?? -1) >= 0 ? status[so + 33] : melNote(0);
      g.fillStyle = "#0b0b12"; g.font = "700 12px system-ui"; g.textAlign = "center"; g.textBaseline = "middle"; g.fillText(tc(noteName(cn)), cx, cy + 1);
      // l'aiguille
      if (tPos >= 0) {
        const a = ((tPos - t0) / cs.cycQ) * Math.PI * 2 - Math.PI / 2;
        g.strokeStyle = "rgba(255,255,255,0.55)"; g.lineWidth = 1.2;
        g.beginPath(); g.moveTo(cx + Math.cos(a) * ringR(0) * 1.3, cy + Math.sin(a) * ringR(0) * 1.3); g.lineTo(cx + Math.cos(a) * W * 0.48, cy + Math.sin(a) * W * 0.48); g.stroke();
      }
      // les noms des anneaux, à gauche de l'axe
      g.font = "10px ui-monospace, monospace"; g.textAlign = "right";
      for (let k = 1; k < 8; ++k) {
        const used = cs.life[k].some((v) => v > 0);
        g.fillStyle = used ? COLORS[k] : "rgba(255,255,255,0.3)";
        g.fillText(tc(RING_NAMES[k]), cx - 6, cy - ringR(k) + 0.5);
      }
      g.textBaseline = "alphabetic"; g.textAlign = "center"; g.fillStyle = "rgba(255,255,255,0.75)"; g.font = "11px ui-monospace, monospace";
      g.fillText(tc(on ? (running ? `Case ${(((cycNow % 8) + 8) % 8) + 1} / 8` : "Lancez la lecture : le cercle tourne avec le morceau.") : "Orbitorium à l'arrêt"), cx, H - 10);
      return;
    }
    g.strokeStyle = "rgba(255,255,255,0.06)"; g.lineWidth = 1;
    g.beginPath(); g.moveTo(cx, 8); g.lineTo(cx, H - 8); g.moveTo(8, cy); g.lineTo(W - 8, cy); g.stroke();
    const rMin = W * 0.1, rMax = W * 0.47;
    const pos: ([number, number] | null)[] = [];
    orbits.forEach((o, k) => {
      const col = colorOf(o, k);
      const phase = status[so + 1 + k] ?? -1, flash = status[so + 17 + k] ?? 0;
      const silent = o.mute || (anySolo && !o.solo);
      if (k === 0) {
        // le centre : bat à chaque coup
        const R = W * 0.055 * (1 + 0.35 * flash);
        g.fillStyle = col; g.shadowColor = col; g.shadowBlur = 10 + 30 * flash;
        g.globalAlpha = o.hits > 0 && !silent ? 1 : 0.3;
        g.beginPath(); g.arc(cx, cy, R, 0, Math.PI * 2); g.fill(); g.shadowBlur = 0; g.globalAlpha = 1;
        // 29 nov. 2026 : durée des notes du centre, en arcs sur un anneau autour de lui (synthés)
        if (mel && o.hits > 0) {
          const rr = W * 0.082;
          g.strokeStyle = col + (sel === 0 ? "aa" : "55"); g.lineWidth = sel === 0 ? 4 : 3;
          for (const [ph, d] of tourHolds(o, 0)) { const a0 = ph * Math.PI * 2 - Math.PI / 2; g.beginPath(); g.arc(cx, cy, rr, a0, a0 + d * Math.PI * 2); g.stroke(); }
        }
        if (sel === 0) { g.strokeStyle = "#fff"; g.lineWidth = 2; g.beginPath(); g.arc(cx, cy, R + 6, 0, Math.PI * 2); g.stroke(); }
        pos.push(flash > 0.85 ? [cx, cy] : null);
        return;
      }
      const r = rMin + (rMax - rMin) * ((k - 1) / (N - 2));
      const live = o.hits > 0;
      g.strokeStyle = sel === k ? "rgba(255,255,255,0.75)" : live && !silent ? col + "66" : "rgba(255,255,255,0.08)";
      g.lineWidth = sel === k ? 2 : 1;
      if (o.len === FREE && live) g.setLineDash([4, 4]);
      g.beginPath(); g.arc(cx, cy, r, 0, Math.PI * 2); g.stroke(); g.setLineDash([]);
      if (!live) { pos.push(null); return; }
      // v2 : graduations de la grille de l'orbite choisie
      const steps = o.len !== FREE && o.grid > 0 ? Math.round((LEN_Q[o.len] ?? 1) * GRID_SPQ[o.grid]) : 0;
      if (sel === k && steps > 0 && steps <= 64) {
        g.strokeStyle = "rgba(255,255,255,0.35)"; g.lineWidth = 1;
        for (let s = 0; s < steps; ++s) {
          const a = (s / steps) * Math.PI * 2 - Math.PI / 2;
          g.beginPath(); g.moveTo(cx + Math.cos(a) * (r - 4), cy + Math.sin(a) * (r - 4)); g.lineTo(cx + Math.cos(a) * (r + 4), cy + Math.sin(a) * (r + 4)); g.stroke();
        }
      }
      g.globalAlpha = silent ? 0.3 : 1;
      // 29 nov. 2026 : synthés — la durée de chaque note, en arc sur l'orbite (réglage Durée)
      if (mel) {
        g.strokeStyle = col + (sel === k ? "aa" : "44"); g.lineWidth = sel === k ? 4 : 3;
        for (const [ph, d] of tourHolds(o, k)) { const a0 = ph * Math.PI * 2 - Math.PI / 2; g.beginPath(); g.arc(cx, cy, r, a0, a0 + d * Math.PI * 2); g.stroke(); }
      }
      // coups sur le tour (petites marques), puis la planète
      for (const [ph, kind] of tourMarks(o, k)) {
        const a = ph * Math.PI * 2 - Math.PI / 2;
        // 30 nov. 2026 : ornement en blanc, anticipation en jaune
        g.fillStyle = kind === 1 ? "#ffffffcc" : kind === 2 ? "#ffd84a" : col + "aa";
        g.beginPath(); g.arc(cx + Math.cos(a) * r, cy + Math.sin(a) * r, kind ? 3 : 2.2, 0, Math.PI * 2); g.fill();
      }
      const a = (phase >= 0 ? phase : 0) * Math.PI * 2 - Math.PI / 2;
      const px = cx + Math.cos(a) * r, py = cy + Math.sin(a) * r;
      const R = 6 + 7 * flash;
      g.fillStyle = col; g.shadowColor = col; g.shadowBlur = 6 + 22 * flash;
      g.beginPath(); g.arc(px, py, R, 0, Math.PI * 2); g.fill(); g.shadowBlur = 0; g.globalAlpha = 1;
      if (o.lock) { g.fillStyle = "rgba(255,255,255,0.7)"; g.font = "10px system-ui"; g.fillText("🔒", px + R + 2, py - R); }
      pos.push(flash > 0.85 ? [px, py] : null);
    });
    // alignements : les planètes qui frappent ensemble sont reliées
    const lit = pos.filter((p): p is [number, number] => p !== null);
    if (lit.length >= 2) {
      g.strokeStyle = "rgba(255,255,255,0.85)"; g.lineWidth = 1.5; g.shadowColor = "#fff"; g.shadowBlur = 12;
      g.beginPath(); g.moveTo(lit[0][0], lit[0][1]); for (const p of lit.slice(1)) g.lineTo(p[0], p[1]); g.stroke(); g.shadowBlur = 0;
    }
    // 29 nov. 2026 : les noms (note ou son, cycle) décalés à gauche de l'axe, sur un fond sombre : lisibles quand une
    // planète passe (les coups tombent souvent sur le haut du cercle, le premier temps)
    g.font = "11px ui-monospace, monospace"; g.textAlign = "right"; g.textBaseline = "middle";
    orbits.forEach((o, k) => {
      if (k === 0 || o.hits === 0) return;
      const r = rMin + (rMax - rMin) * ((k - 1) / (N - 2));
      const playing = mel && running && (status[so + 33 + k] ?? -1) >= 0 ? noteName(status[so + 33 + k]) : "";
      const text = `${mel ? playing || noteName(melNote(o.pad)) : pads[o.pad] ?? ""} · ${o.len === FREE ? `${o.free.toFixed(1)} s` : LEN_SHORT[o.len] ?? ""}`;
      const x = cx - 20, y = cy - r, w = g.measureText(tc(text)).width;
      g.fillStyle = sel === k ? "rgba(11,11,18,0.9)" : "rgba(11,11,18,0.72)";
      g.beginPath(); if (g.roundRect) g.roundRect(x - w - 5, y - 7, w + 10, 14, 4); else g.rect(x - w - 5, y - 7, w + 10, 14); g.fill();
      g.fillStyle = colorOf(o, k); g.globalAlpha = o.mute || (anySolo && !o.solo) ? 0.5 : 1;
      g.fillText(tc(text), x, y + 0.5); g.globalAlpha = 1;
    });
    g.textBaseline = "alphabetic";
    g.textAlign = "center"; g.fillStyle = "rgba(255,255,255,0.75)";
    if (mel) {
      const cn = running && (status[so + 33] ?? -1) >= 0 ? status[so + 33] : melNote(orbits[0].pad);
      g.fillStyle = colorOf(orbits[0], 0); g.font = "600 12px system-ui"; g.fillText(tc(noteName(cn)), cx, cy + 4); g.font = "11px ui-monospace, monospace"; g.fillStyle = "rgba(255,255,255,0.75)";
    }
    g.fillText(tc(on ? (running ? (lit.length >= 2 ? (mel ? "Accord !" : "Alignement !") : "Tout tourne autour du centre.") : "Lancez la lecture : les orbites tournent avec le morceau.") : "Orbitorium à l'arrêt"), cx, H - 10);
  });

  // toucher : l'orbite la plus proche du point touché
  const pickOrbit = (e: React.PointerEvent<HTMLCanvasElement>) => {
    const c = e.currentTarget, r = c.getBoundingClientRect();
    const x = ((e.clientX - r.left) / r.width - 0.5) * c.width, y = ((e.clientY - r.top) / r.height - 0.5) * c.height;
    const d = Math.hypot(x, y), W = c.width, rMin = W * 0.1, rMax = W * 0.47;
    if (circ) { setSel(d < W * 0.1 ? 0 : Math.max(1, Math.min(7, Math.round((d / W - 0.13) / 0.055) + 1))); return; }
    if (d < rMin * 0.8) { setSel(0); return; }
    setSel(Math.max(1, Math.min(N - 1, Math.round(((d - rMin) / (rMax - rMin)) * (N - 2)) + 1)));
  };

  // changer le son d'une orbite : l'orbite qui l'avait prend l'ancien son (les places s'échangent)
  const swapPad = (k: number, pad: number) => {
    const old = orbits[k].pad;
    const other = orbits.findIndex((o, j) => j !== k && o.pad === pad);
    set(`${PX}${k + 1}${VAL}`, pad);
    if (other >= 0 && !mel) set(`${PX}${other + 1}${VAL}`, old);
  };

  // 2 déc. 2026 : plus de bouton « Annuler » ici (Henrico) : le retour en arrière général (↶, Ctrl+Z) défait aussi
  // les hasards et les préréglages
  const ownIds = m.params.filter((p) => p.id.startsWith(PX) || p.id.startsWith("orbi")).map((p) => p.id);
  const snapshot = () => undefined;
  const free = orbits.map((o, k) => k > 0 && !o.lock);
  // familles de réglages d'une orbite (ligne « Touche ») ; les réglages communs (gamme, accords, tout le kit) : « global »
  const AIM_FIELD: Record<string, string> = { note: "note", pad: "note", len: "rythme", hits: "rythme", rot: "rythme", grid: "rythme", dir: "rythme",
    free: "rythme", prob: "rythme", gate: "rythme", mute: "rythme", solo: "rythme", motif: "motif", rmotif: "motif", amb: "motif", mlen: "motif",
    step: "motif", shift: "motif", follow: "motif", play: "motif", fper: "fin", fges: "fin", fmot: "fin", when: "fin", var: "fin", phrase: "fin",
    acc: "accent", vel: "accent", orn: "accent", ornp: "accent", antic: "accent" };
  const aimAll = aimOrbs.slice(0, orbits.length).every(Boolean) && Object.values(aimKinds).every(Boolean);
  const aimAllows = (id: string) => {
    const r = /^o[mb](\d+)([a-z]+)$/.exec(id);
    if (!r) return id === ON || aimKinds.global; // gamme, accords, tout le kit…
    const k = Number(r[1]) - 1;
    if (!aimOrbs[k]) return false;
    const fam = AIM_FIELD[r[2]];
    return fam ? aimKinds[fam] : true;
  };
  const scoped = (fn: () => void) => () => {
    scopeRef.current = aimAll ? null : aimAllows;
    try { fn(); } finally { scopeRef.current = null; }
  };
  const shufflePlaces = () => {
    snapshot();
    const ks = orbits.map((_, k) => k).filter((k) => free[k]);
    const ps = ks.map((k) => orbits[k].pad);
    for (let i = ps.length - 1; i > 0; --i) { const j = rnd(i + 1); [ps[i], ps[j]] = [ps[j], ps[i]]; }
    ks.forEach((k, i) => set(`${PX}${k + 1}${VAL}`, ps[i]));
  };
  // synthé : de nouvelles notes (seulement celles de la gamme quand « notes de la gamme seulement » est en marche)
  const shuffleNotes = () => {
    snapshot();
    const range = Math.max(1, Math.round(get("omrange")));
    const n = SCALES[Math.max(0, Math.min(SCALES.length - 1, scale))].length;
    orbits.forEach((_, k) => { if (free[k]) set(`${PX}${k + 1}note`, scaleOnly ? rnd(range * n + 1) - Math.floor(n / 2) : rnd(range * 12 + 1) - 5); });
  };
  const shuffleCycles = () => {
    snapshot();
    const choices = [1, 2, 2, 3, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12];
    orbits.forEach((o, k) => { if (free[k] && o.hits > 0) set(`${PX}${k + 1}len`, choices[rnd(choices.length)]); });
  };
  const shuffleHits = () => {
    snapshot();
    orbits.forEach((_, k) => { if (free[k]) set(`${PX}${k + 1}hits`, Math.random() < 0.45 ? 0 : 1 + rnd(5)); });
  };

  // v2 : un départ sur un pas de la grille (en %)
  const gridRot = (len: number, grid: number, bias = true) => {
    const steps = Math.round((LEN_Q[len] ?? 1) * (GRID_SPQ[grid] || 4));
    if (bias && Math.random() < 0.5) return pick([0, 25, 50, 75]);
    return Math.round((rnd(Math.max(1, steps)) / Math.max(1, steps)) * 1000) / 10;
  };
  // hasard guidé : de nouvelles idées dans le style choisi (cadenas respectés, le centre ne bouge pas)
  // 2 déc. 2026 (soir) : hasard du cercle — un préréglage du style (des lignes vérifiées), puis une ou deux notes qui
  // changent de vie ou de figure ; les notes sous cadenas ne bougent pas
  const circVary = (count: number) => {
    if (!cs) return;
    const ks = [1, 2, 3, 4, 5, 6, 7].filter((k) => !orbits[k].lock && cs.life[k].some((v) => v > 0));
    const pool = ks.length ? ks : [1, 2, 3, 4, 5, 6, 7].filter((k) => !orbits[k].lock);
    for (let i = 0; i < count && pool.length; ++i) {
      const k = pick(pool), id = `om${k + 1}c`;
      switch (rnd(4)) {
        case 0: lifeModel(k, pick(LIFE_MODELS.slice(0, 5))[1]); break;
        case 1: set(`${id}fig`, rnd(N_FIGS)); break;
        case 2: set(`${id}place`, pick([0, 2, 4, 6, 7])); break;
        default: set(`${id}varb`, rnd(2) ? pick([0, 1, 2, 3, 5, 7, 10, 11, 12]) : N_TRANS + rnd(N_FIGS)); break;
      }
    }
  };
  const guidedCircle = () => {
    const pool = CIRCLE_PRESETS.filter((x) => x.style === style);
    applyCircle(pick(pool.length ? pool : CIRCLE_PRESETS));
    circVary(1 + rnd(2));
  };
  const guidedNew = () => {
    if (circ) { guidedCircle(); return; }
    // 29 nov. 2026 : batteries — un rythme du style (un des préréglages du style, au hasard), puis deux ou trois
    // retouches dans le style (motif rythmique, variation de fin de phrase, probabilité) ; centre et cadenas
    // respectés (le centre change seulement s'il n'est pas sous cadenas : un breakbeat n'a pas de kick 4/4)
    const pool = mel ? [] : DRUM_PRESETS.filter((x) => x.style === style);
    if (!mel && pool.length > 0) { guidedDrums(pick(pool)); return; }
    // 1er déc. 2026 (Henrico : « je touche un bouton, ça fait des mélodies rapidement ») : synthés — un préréglage du
    // style au hasard (des lignes vérifiées, qui sonnent), puis une retouche musicale ; les notes au hasard sur toutes
    // les orbites donnaient des sauts sans mélodie. Les orbites sous cadenas ne bougent pas.
    const mpool = mel ? MEL_PRESETS.filter((x) => x.style === style) : [];
    if (mel && mpool.length > 0) { guidedMel(pick(mpool)); return; }
    snapshot();
    const st = STYLE_MEL[style] ?? STYLE_MEL.Libre;
    orbits.forEach((o, k) => {
      if (!free[k]) return;
      const id = `${PX}${k + 1}`;
      if (mel) {
        const active = k <= 3 || Math.random() < 0.35;
        const len = pick(st.lens), grid = st.grid;
        set(`${id}hits`, active ? pick(st.hits) : 0);
        set(`${id}len`, len); set(`${id}grid`, grid); set(`${id}rot`, gridRot(len, grid));
        set(`${id}note`, pick([0, 0, 2, 4, 4, 7, -3, 1, 3, 5]) + (k >= 4 ? 7 : 0));
        const mo = pick(st.motifs);
        set(`${id}motif`, mo); set(`${id}amb`, 2 + rnd(6)); set(`${id}mlen`, 0); set(`${id}follow`, 1);
        if (v3) {
          // pas : surtout la seconde, parfois la tierce (une montée en tierces), rarement la quarte ; décalage : les
          // orbites qui partagent un motif partent décalées (canon), une sur deux
          set(`${id}step`, motifScalable(mo) && mo !== M.fixed ? pick(st.steps ?? [0, 0, 0, 1, 1, 2]) : 0);
          set(`${id}shift`, k > 0 && Math.random() < 0.5 ? pick([1, 2, 3, 4]) : 0);
        }
        set(`${id}gate`, 30 + rnd(50)); set(`${id}vel`, 60 + rnd(40)); set(`${id}acc`, pick([0, 0, 1, 2, 7]));
        set(`${id}var`, Math.random() < 0.3 ? pick([1, 2, 3, 8]) : 0); set(`${id}phrase`, 1);
        set(`${id}prob`, Math.random() < 0.2 ? 80 + rnd(20) : 100); set(`${id}dir`, 0);
      } else {
        const kind = kinds[o.pad] ?? "";
        const hatGrid = style === "Dubstep" ? 4 : 2;
        let hits = 0, len = 2, grid = 2, rot = 0, vel = 70, acc = 0, prob = 100, mo = 0;
        if (kind === "snare" || kind === "clap") { if (Math.random() < 0.7) { len = 3; hits = 1; rot = 50; grid = 0; vel = 90; } else { len = 5; hits = pick([2, 3]); rot = gridRot(5, 2); } if (Math.random() < 0.15) mo = 5; }
        else if (kind === "hatClosed") { hits = pick([2, 3, 4]); grid = hatGrid; acc = pick([0, 2, 3, 7, 6, 8, 9, 10, 14]); vel = 45 + rnd(30); if (style === "Techno") { len = 5; hits = 7; } }
        else if (kind === "hatOpen" && Math.random() < 0.7) { hits = 1; rot = 50; grid = 0; vel = 70; }
        else if (kind === "kick") { if (Math.random() < 0.4) { hits = pick([1, 3]); rot = hits === 3 ? 75 : 50; } }
        else if (Math.random() < 0.45) { len = pick([5, 9]); hits = pick([3, 5, 7]); rot = gridRot(len, 2, false); prob = 75 + rnd(26); vel = 50 + rnd(30); if (Math.random() < 0.15) mo = pick([3, 6]); }
        set(`${id}hits`, hits); set(`${id}len`, len); set(`${id}grid`, grid); set(`${id}rot`, rot); set(`${id}vel`, vel);
        set(`${id}acc`, acc); set(`${id}prob`, prob); set(`${id}rmotif`, mo); set(`${id}var`, 0); set(`${id}dir`, 0);
      }
    });
    showMessage(`Hasard guidé (${style}) : ${mel ? "notes, motifs et rythmes" : "rythmes"} dans le style. « ↶ » pour revenir.`, 3500);
  };
  const guidedMel = (p: OrbPreset) => {
    snapshot();
    const locked = new Set(orbits.map((o, k) => (o.lock ? k : -1)).filter((k) => k >= 0));
    for (const [id, v] of presetValues(m, p)) {
      const r = /^om(\d+)/.exec(id);
      if (r && locked.has(Number(r[1]) - 1)) continue;
      set(id, v);
    }
    // retouche : une variation de fin de phrase ou quelques notes qui sautent, sur une ligne (pas la basse du centre)
    const lines = p.o.map((o, k) => (k > 0 && (o.hits ?? 0) > 0 && !locked.has(k) ? k : -1)).filter((k) => k >= 0);
    let what = "";
    if (lines.length > 0 && Math.random() < 0.7) {
      const id = `${PX}${pick(lines) + 1}`;
      if (Math.random() < 0.6) { set(`${id}var`, pick([MV.answer, MV.octave, MV.transpose, MV.soar, MV.breath])); set(`${id}phrase`, pick([1, 2])); what = ", variation de fin de phrase"; }
      else { set(`${id}prob`, pick([85, 90, 95])); what = ", quelques notes qui sautent"; }
    }
    setPresetName(p.name);
    showMessage(`Hasard guidé (${style}) : « ${p.name} »${what}. « ↶ » pour revenir.`, 3500);
  };
  const guidedDrums = (p: OrbPreset) => {
    snapshot();
    const roles = resolveRoles(pads, kinds);
    const list = p.o.filter((o) => typeof o.v === "string" && (roles[o.v] ?? -1) >= 0);
    const ks = orbits.map((_, k) => k).filter((k) => !orbits[k].lock);
    const spice = STYLE_DRUM[style] ?? STYLE_DRUM.Libre;
    for (const [gid, v] of Object.entries(p.g ?? {})) set(gid, v);
    ks.forEach((k, i) => {
      const id = `${PX}${k + 1}`, o = list[i];
      if (!o) { set(`${id}hits`, 0); return; }
      set(`${id}pad`, roles[o.v as string]); set(`${id}hits`, o.hits ?? 0); set(`${id}len`, o.len ?? 2);
      set(`${id}rot`, o.rot ?? 0); set(`${id}vel`, o.vel ?? 100); set(`${id}prob`, o.prob ?? 100); set(`${id}dir`, 0); set(`${id}mute`, 0); set(`${id}solo`, 0);
      set(`${id}grid`, o.grid ?? 0); set(`${id}acc`, o.acc ?? roleAccent(style, list, o, true) ?? 0); set(`${id}var`, o.var ?? 0); set(`${id}phrase`, o.phrase ?? 1); set(`${id}rmotif`, o.motif ?? 0);
    });
    // retouches : sur les orbites qui jouent autre chose que le kick
    const live = ks.filter((_, i) => list[i] && list[i].v !== "kick" && (list[i].hits ?? 0) > 0);
    const n = Math.min(live.length, 2 + rnd(2));
    for (let i = 0; i < n; ++i) {
      const k = pick(live), id = `${PX}${k + 1}`, what = rnd(3);
      if (what === 0) set(`${id}rmotif`, pick(spice.rm));
      else if (what === 1) { set(`${id}var`, pick(spice.vars)); set(`${id}phrase`, pick([1, 1, 2])); }
      else set(`${id}prob`, pick([70, 80, 90]));
    }
    set(ON, 1);
    showMessage(`Hasard guidé (${style}) : un rythme du style (« ${p.name} ») retouché. « ↶ » pour revenir.`, 3500);
  };
  const guidedVary = () => {
    if (circ) { circVary(1 + rnd(2)); showMessage("Une ou deux notes changent de vie, de figure, de place ou de variante. « ↶ » pour revenir.", 3000); return; }
    const ks = orbits.map((_, k) => k).filter((k) => free[k] && orbits[k].hits > 0);
    if (ks.length === 0) { showMessage("Aucune orbite libre qui joue (cadenas ?)"); return; }
    snapshot();
    const st = STYLE_MEL[style] ?? STYLE_MEL.Libre;
    const n = 1 + rnd(Math.min(2, ks.length));
    for (let i = 0; i < n; ++i) {
      const k = pick(ks), o = orbits[k], id = `${PX}${k + 1}`;
      const kind = rnd(mel ? 5 : 4);
      if (kind === 0) set(`${id}rot`, Math.min(100, Math.max(0, o.rot * 100 + pick([-1, 1]) * (100 / Math.max(1, Math.round((LEN_Q[o.len] ?? 1) * (GRID_SPQ[o.grid] || 4)))))));
      else if (kind === 1) set(`${id}hits`, Math.max(1, Math.min(16, o.hits + pick([-1, 1]))));
      else if (kind === 2) mel ? set(`${id}var`, pick([0, 1, 2, 4, 5, 8])) : set(`${id}acc`, pick([0, 2, 3, 6, 7]));
      else if (kind === 3) mel ? set(`${id}motif`, pick(st.motifs)) : Math.random() < 0.5 ? set(`${id}prob`, pick([70, 85, 100])) : set(`${id}rmotif`, pick((STYLE_DRUM[style] ?? STYLE_DRUM.Libre).rm));
      else if (v3 && Math.random() < 0.5) Math.random() < 0.5 ? set(`${id}shift`, (o.shift + pick([1, 2, 3])) % 16) : set(`${id}step`, motifScalable(o.motif) ? pick(st.steps ?? [0, 1]) : 0);
      else set(`${id}note`, o.pad + pick([-2, -1, 1, 2]));
    }
    showMessage("Variation : une ou deux orbites changent un peu. « ↶ » pour revenir.", 3000);
  };

  // 2 déc. 2026 : boîtes à rythmes réglées sur « Coupe tout » — les sons en cours s'arrêtent au changement de préréglage
  const kitCut = () => cutIfKitAsks(channel);

  // préréglages par style : tous les réglages de l'Orbitorium (le son de l'instrument ne change pas)
  const presets = mel ? MEL_PRESETS : DRUM_PRESETS;
  const applyPreset = (p: OrbPreset | null) => {
    snapshot();
    // 29 nov. 2026 (soir) : le calcul est dans orbiApply.ts (le même sert aux greffons MPC / Force)
    for (const [id, v] of presetValues(m, p)) set(id, v);
    kitCut();
    if (!p) { setPresetName(""); showMessage("Réglages d'origine de l'Orbitorium"); return; }
    setPresetName(p.name);
    showMessage(`Préréglage « ${p.name} » (${p.style}, conseillé vers ${p.bpm} BPM). « ↶ » pour revenir.`, 4000);
  };

  // 2 déc. 2026 (soir) : préréglages du cercle (le même système pour tous les instruments : seuls les réglages changent)
  const applyCircle = (p: CirclePreset) => {
    for (const [id, v] of circlePresetValues(p, m.params.map((q) => [q.id, q.def] as [string, number]))) set(id, v);
    kitCut();
    setPresetName(p.name);
    showMessage(`Cercle « ${p.name} » (${p.style}, conseillé vers ${p.bpm} BPM). « ↶ » pour revenir.`, 4000);
  };
  // 30 nov. 2026 : « Init » — tout muet sauf le centre, un coup par temps
  const initAll = () => {
    snapshot();
    if (circ) {
      for (const [id, v] of circlePresetValues({ name: "", style: "", role: "Basse", bpm: 120, tip: "", root: 0, oct: 3, scale: 0, f: { len: 2, hits: 1, life: "AAAAAAAA" }, r: {} },
        m.params.map((q) => [q.id, q.def] as [string, number]))) set(id, v);
      kitCut(); setPresetName("");
      showMessage("Init : la fondamentale seule, un coup par temps ; les sept anneaux se taisent (cases « · »). « ↶ » pour revenir.", 4000);
      return;
    }
    for (const [id, v] of initValues(m)) set(id, v);
    kitCut();
    setPresetName("");
    showMessage(mel ? "Init : les orbites rangées sur la gamme (centre = 1re note… orbite 7 = l'octave), toutes muettes sauf le centre, qui joue la tonique sur chaque temps. « ↶ » pour revenir."
      : "Init : toutes les orbites muettes, le centre joue la grosse caisse sur chaque temps. « ↶ » pour revenir.", 4000);
  };

  // 30 nov. 2026 : « Mes orbites » (tout l'Orbitorium, sans le son) et types d'orbite (une orbite seule)
  const ORBS: OrbiPresetKind = mel ? "orbs-mel" : "orbs-drum";
  const ORB: OrbiPresetKind = mel ? "orb-mel" : "orb-drum";
  const userPresets = hasNative("listOrbiPresets");
  const reloadMine = () => {
    void actions.listOrbiPresets(ORBS).then(setMine);
    void actions.listOrbiPresets(ORB).then(setMineOrb);
  };
  useEffect(() => { reloadMine(); setLastOrb(""); setSaving(null); setTrash(null); }, [mel, m.type]); // eslint-disable-line react-hooks/exhaustive-deps
  /** Batteries : les sons des orbites (et ceux du roulement et du premier temps) viennent d'un autre kit : chacun
      reprend le son du même nom, sinon du même rôle (grosse caisse, caisse claire, charley…) ou de la même famille. */
  const remapPads = (vals: Record<string, number>, fromType: string): Record<string, number> => {
    const src = catalog?.instruments.find((i) => i.type === fromType);
    if (!src || fromType === m.type) return vals;
    const srcNames = src.padNames?.length ? src.padNames : src.params.find((p) => p.id === "ob1pad")?.choices ?? [];
    const srcKinds = src.padKinds?.length ? src.padKinds : srcNames.map(() => "kick");
    const srcRoles = resolveRoles(srcNames, srcKinds), dstRoles = resolveRoles(pads, kinds);
    const ROLE_ORDER = ["kick", "snare", "clap", "rim", "hh", "oh", "crash", "ride", "t1", "t2", "t3", "perc", "shaker", "bass"];
    // un même son du kit d'origine (plusieurs orbites de toms sur le même tom) garde un même son ici
    const used = new Set<number>(), memo = new Map<number, number>();
    const map = (v: number): number => {
      const known = memo.get(v);
      if (known !== undefined) return known;
      const role = ROLE_ORDER.find((r) => srcRoles[r] === v && (dstRoles[r] ?? -1) >= 0);
      const sameKind = kinds.findIndex((k, i) => k === srcKinds[v] && !used.has(i));
      const sameName = pads.findIndex((n, i) => n === srcNames[v] && !used.has(i)); // même nom (« Tom aigu ») d'abord
      const t = sameName >= 0 ? sameName : role !== undefined && !used.has(dstRoles[role]) ? dstRoles[role] : sameKind >= 0 ? sameKind : role !== undefined ? dstRoles[role] : v < pads.length ? v : 0;
      memo.set(v, t);
      used.add(t);
      return t;
    };
    const out = { ...vals };
    for (let k = 1; k <= N; ++k) {
      const id = `ob${k}pad`;
      if (typeof vals[id] === "number") out[id] = map(Math.round(vals[id]));
    }
    for (const id of ["orbiensroll", "orbiensfpad"]) if (typeof vals[id] === "number") out[id] = map(Math.round(vals[id]));
    return out;
  };
  const loadMine = async (name: string) => {
    const r = await actions.loadOrbiPreset(ORBS, name);
    if (!r) { showMessage("Préréglage illisible"); return; }
    snapshot();
    const vals = mel ? r.values : remapPads(r.values, r.tag);
    // tout l'Orbitorium : ce que le fichier n'a pas revient aux réglages d'origine ; 1er déc. 2026 : un fichier
    // d'avant la « Composition » garde son jeu (force des accents à 0 %, comme les anciens projets)
    const oldMel = mel && typeof vals.omaccf !== "number";
    for (const id of ownIds) set(id, typeof vals[id] === "number" ? vals[id] : oldMel && id === "omaccf" ? 0 : def(id));
    set(ON, 1);
    kitCut();
    setPresetName(`mine:${name}`);
    const other = !mel && r.tag && r.tag !== m.type;
    showMessage(other ? `Mes orbites : « ${name} » (faites sur un autre kit : chaque orbite a pris le son du même rôle). « ↶ » pour revenir.` : `Mes orbites : « ${name} ». « ↶ » pour revenir.`, other ? 5000 : 3500);
  };
  const loadOrb = async (name: string) => {
    const r = await actions.loadOrbiPreset(ORB, name);
    if (!r) { showMessage("Préréglage illisible"); return; }
    snapshot();
    let n = 0;
    for (const f of fieldsOf(sel)) if (typeof r.values[f] === "number") { set(`${PX}${s}${f}`, r.values[f]); ++n; }
    setLastOrb(name);
    showMessage(`« ${name} » sur ${orbitName(sel)} : ${n} réglages (${mel ? "la note" : "le son"}, la coupure, le solo et le cadenas restent). « ↶ » pour revenir.`, 4000);
  };
  const saveMine = async (overwrite: boolean) => {
    if (!saving) return;
    const name = cleanName(saving.name);
    if (!name) return;
    const vals: Record<string, number> = {};
    if (saving.what === "orbs") for (const id of ownIds) vals[id] = get(id);
    else for (const f of fieldsOf(sel)) vals[f] = get(`${PX}${s}${f}`);
    const r = await actions.saveOrbiPreset(saving.what === "orbs" ? ORBS : ORB, name, vals, saving.what === "orbs" && !mel ? m.type : "", overwrite);
    if (r === "exists") { setSaving({ ...saving, name, exists: true }); return; }
    if (r !== "ok") return;
    setSaving(null);
    reloadMine();
    if (saving.what === "orbs") {
      setPresetName(`mine:${name}`);
      showMessage(`« ${name} » rangé dans Mes orbites : il se rappelle sur ${mel ? "tous les synthés" : "toutes les batteries"} (le son ne change pas)`, 4000);
    } else {
      setLastOrb(name);
      showMessage(`Type d'orbite « ${name} » rangé : il se rappelle sur l'orbite choisie de ${mel ? "n'importe quel synthé" : "n'importe quelle batterie"}`, 4000);
    }
  };
  const removeMine = async () => {
    if (!trash) return;
    const ok = await actions.deleteOrbiPreset(trash.what === "orbs" ? ORBS : ORB, trash.name);
    if (ok) {
      if (trash.what === "orbs" && presetName === `mine:${trash.name}`) setPresetName("");
      if (trash.what === "orb" && lastOrb === trash.name) setLastOrb("");
    }
    setTrash(null);
    reloadMine();
  };

  // Imprimer : N mesures de l'Orbitorium recopiées dans le pattern édité de la piste (le pattern est remplacé)
  const computeHits = (nBars: number) => {
    const out: { pad: number; k: number; t: number; vel: number; gapSec: number; gate: number; len?: number; alt?: number; ci?: number }[] = [];
    if (circ && cs) {
      for (const [k, h] of circleSpan(coreOrb(orbits[0], 0), ctx, cs, 0, nBars * 4, orbits.slice(0, 8).map((o, i) => coreOrb(o, i)))) {
        const o = orbits[k];
        if (o.mute || (anySolo && !o.solo)) continue;
        out.push({ pad: h.value, k, t: h.t, vel: h.vel, gapSec: h.gapSec, gate: o.gate, len: h.len, alt: h.alt, ci: 0 });
      }
      return out;
    }
    orbits.forEach((o, k) => {
      if (o.hits <= 0 || o.mute || (anySolo && !o.solo)) return;
      for (const h of orbitHitsQ(coreOrb(o, k), ctx, nBars * 4)) out.push({ pad: h.value, k, t: h.t, vel: h.vel, gapSec: h.gapSec, gate: o.gate, len: h.len, alt: h.alt, ci: h.ci });
    });
    // variation d'ensemble : roulement final et son du premier temps (comme le moteur : pas en solo)
    if (ens && !anySolo) ensembleHits(ctx, Math.round(get("orbiensroll")), Math.round(get("orbiensfpad")), 0, nBars * 4, (h) => out.push({ pad: h.value, k: -1, t: h.t, vel: h.vel, gapSec: h.gapSec, gate: 1 }));
    return out;
  };
  // 2 déc. 2026 (Henrico) : la longueur qui contient toute la phrase — fins de phrase, variations, variation
  // d'ensemble, cycles longs, accords et changements de tonalité — arrondie à 1, 2, 4, 8, 16 ou 32 mesures
  const phraseBars = () => {
    let need = 1;
    const ensOn = ens && ((ctx.ensVar ?? 0) > 0 || (ctx.ensFirst ?? 0) > 0);
    if (ensOn) need = Math.max(need, ctx.ensBars ?? 4);
    orbits.forEach((o, k) => {
      if (o.hits <= 0 || o.mute || (anySolo && !o.solo) || (circ && k > 0)) return;
      const c = coreOrb(o, k);
      if (c.lq > 0) need = Math.max(need, c.lq / 4);
      if (c.lq > 0 && (c.fper ?? 0) > 0 && ((c.fges ?? 0) > 0 || (c.fmot ?? 0) > 0)) need = Math.max(need, c.fper ?? 0);
      if (c.lq > 0 && c.vari > 0) need = Math.max(need, (c.phrase * c.lq) / 4);
    });
    if (circ && cs) {
      need = Math.max(need, (8 * cs.cycQ) / 4); // les 8 cases de vie
      const f = coreOrb(orbits[0], 0);
      if ((f.fper ?? 0) > 0 && ((f.fges ?? 0) > 0 || (f.fmot ?? 0) > 0)) need = Math.max(need, f.fper ?? 0);
    }
    if (mel) {
      const pr = PROGS[ctx.prog];
      if (pr && pr.length > 1) {
        // un rythme irrégulier et la progression ne se retrouvent qu'après ppcm(accords, pas du rythme) accords
        const pl = (ctx.chordPat ?? -1) >= 0 ? RHYTHM_PATS[ctx.chordPat as number].length : 1;
        const g = (a: number, b: number): number => (b ? g(b, a % b) : a);
        need = Math.max(need, chordsQ(ctx, (pr.length * pl) / g(pr.length, pl)) / 4);
      }
      if (ctx.evol > 0) need = Math.max(need, ctx.evolQ / 4);
      if (Math.round(get("omkeymove")) > 0) { const kp = KEY_PER_Q[Math.round(get("omkeyper"))] ?? 32; need = Math.max(need, keysQ(kp, kp < 0 ? RHYTHM_PATS[Math.round(-kp) - 1].length : 2) / 4); }
    }
    return BARS.find((b) => b >= need - 1e-9) ?? 32;
  };
  // 2 déc. 2026 (Henrico) : le pattern a des grilles en triolets et en triples croches — l'impression prend la
  // plus simple qui tombe juste (doubles, triolets de doubles, triples croches, triolets de triples, quadruples),
  // dans la limite de 512 pas ; sinon la plus simple où deux coups d'une ligne ne tombent jamais dans le même pas
  // (le reste du décalage en micro-décalage) ; sinon la plus fine, et les coups serrés en répétitions dans le pas.
  const pickGrid = (hs: { t: number; lane: number }[], nBars: number) => {
    const fits = GRIDS.filter(([, spb]) => nBars * spb <= 512);
    const onGrid = (spb: number) => hs.every((h) => { const x = (h.t * spb) / 4; return Math.abs(x - Math.round(x)) < 0.02; });
    const noClash = (spb: number) => { const seen = new Set<string>(); for (const h of hs) { const k = `${h.lane}:${Math.round((h.t * spb) / 4)}`; if (seen.has(k)) return false; seen.add(k); } return true; };
    return fits.find(([, spb]) => onGrid(spb)) ?? fits.find(([, spb]) => noClash(spb)) ?? fits[fits.length - 1];
  };
  const gridName = (spb: number) => (spb === 16 ? "doubles croches" : spb === 24 ? "triolets de doubles" : spb === 32 ? "triples croches" : spb === 48 ? "triolets de triples (doubles et triolets mêlés)" : "quadruples croches");
  const print = async () => {
    setConfirm(false);
    if (!focused) { showMessage("Choisissez d'abord cette piste"); return; }
    const want = phraseBars();
    const bars = barsSel > 0 ? barsSel : want;
    const short = barsSel > 0 && barsSel < want ? ` La phrase entière fait ${want} mesures (fins de phrase, breaks) : choisissez « Phrase entière » pour tout avoir.` : "";
    const hits = computeHits(bars);
    const [div, spb] = pickGrid(hits.map((h) => ({ t: h.t, lane: mel ? h.k * 64 + (h.ci ?? 0) : h.pad })), bars);
    const sq = spb / 4; // pas par noire
    if (mel) {
      // synthé : une ligne par orbite, sa note et sa durée (en 1/8 de pas)
      const notes = new Map<string, [number, number, number, number, number, number]>();
      // 30 nov. 2026 : les autres notes d'un accord vont sur des lignes libres (9 à 16)
      const extraLane = new Map<string, number>();
      let nextLane = N;
      const laneOf = (k: number, ci: number) => {
        if (!ci) return k;
        const key = `${k}:${ci}`;
        if (!extraLane.has(key)) { if (nextLane >= 16) return -1; extraLane.set(key, nextLane++); }
        return extraLane.get(key)!;
      };
      for (const h of hits) {
        const s16 = h.t * sq, st = Math.round(s16);
        if (st >= bars * spb) continue;
        const micro = Math.max(-32, Math.min(32, Math.round((s16 - st) * 64)));
        const vel = Math.max(1, Math.min(127, Math.round(h.vel * 127)));
        const len8 = Math.max(1, Math.min(128, Math.round(hitLenSec(h, h.gate * 100) * qps * sq * 8)));
        const lane = laneOf(h.k, h.ci ?? 0);
        if (lane < 0) continue;
        // 29 nov. 2026 : dans la tonalité du moment (cycle des quintes)
        const kPer = KEY_PER_Q[Math.round(get("omkeyper"))] ?? 32;
        const ky = pathKeyAt([1, 2, 3, 4, 5].map((i) => Math.round(get(`omkp${i}`))), kPer, ((Math.round(get("omroot")) % 12) + 12) % 12, scale, h.t)
          ?? keyAt(Math.round(get("omkeymove")), kPer, ctx.seed, scale, h.t);
        notes.set(`${lane}:${st}`, [lane, st, vel, micro, tuned ? tunKey(h.pad, ky.add) : Math.max(0, Math.min(127, rootNote + ky.add + (scaleOnly ? degreeSemis(ky.scale, h.pad) : h.pad) + (h.alt ?? 0))), len8]);
      }
      await actions.seq("seqClearTrack");
      await actions.seq("seqDivision", div);
      await actions.seq("seqTrackLength", bars * spb);
      const flatN = [...notes.values()];
      if (hasNative("seqSetNotes")) {
        for (let i = 0; i < flatN.length; i += 170) await actions.seq("seqSetNotes", ...flatN.slice(i, i + 170).flat());
      } else {
        for (const [l, st, v, mi, nt, ln] of flatN) { await actions.seq("seqSetStep", l, st, v); await actions.seq("seqSetNote", l, st, nt); await actions.seq("seqSetLength8", l, st, ln); if (mi) await actions.seq("seqSetMicro", l, st, mi); }
      }
      set(ON, 0);
      showMessage(`${flatN.length} notes imprimées sur ${bars} mesure${bars > 1 ? "s" : ""} dans le pattern, en ${gridName(spb)} (une ligne par orbite). Orbitorium mis à l'arrêt (sinon il jouerait en double).${short}`, short ? 7000 : 5000);
      return;
    }
    const steps = new Map<string, [number, number, number, number]>();
    const count = new Map<string, number>(); // coups d'un même son dans un même pas : répétitions dans le pas
    for (const h of hits) {
      const s16 = h.t * sq, s = Math.round(s16);
      if (s >= bars * spb) continue;
      const micro = Math.max(-32, Math.min(32, Math.round((s16 - s) * 64)));
      const vel = Math.max(1, Math.min(127, Math.round(h.vel * 127)));
      const key = `${h.pad}:${s}`;
      count.set(key, (count.get(key) ?? 0) + 1);
      const prev = steps.get(key);
      if (!prev || prev[2] < vel) steps.set(key, [h.pad, s, vel, prev ? Math.min(prev[3], micro) : micro]);
    }
    await actions.seq("seqClearTrack");
    await actions.seq("seqDivision", div);
    await actions.seq("seqTrackLength", bars * spb);
    const flat = [...steps.values()];
    if (hasNative("seqSetSteps")) {
      for (let i = 0; i < flat.length; i += 256) await actions.seq("seqSetSteps", ...flat.slice(i, i + 256).flat());
    } else {
      for (const [l, s, v, mi] of flat) { await actions.seq("seqSetStep", l, s, v); if (mi) await actions.seq("seqSetMicro", l, s, mi); }
    }
    // coups plus serrés que la grille : répétitions dans le pas (2 à 8), groupées par nombre
    const byN = new Map<number, [number, number][]>();
    for (const [key, n] of count) if (n > 1) { const [l, st] = key.split(":").map(Number); byN.set(Math.min(8, n), [...(byN.get(Math.min(8, n)) ?? []), [l, st]]); }
    for (const [n, cells] of byN) await actions.extras("stepsRatchet", JSON.stringify(cells), n, 0);
    const ratcheted = [...byN.values()].reduce((a, c) => a + c.length, 0);
    set(ON, 0);
    showMessage(`${flat.length} coups imprimés sur ${bars} mesure${bars > 1 ? "s" : ""} dans le pattern, en ${gridName(spb)}${ratcheted ? ` (${ratcheted} pas avec répétitions pour les roulements plus serrés que la grille)` : ""}. Orbitorium mis à l'arrêt (sinon il jouerait en double).${short}`, short ? 7000 : 5500);
  };

  // Lire le pattern : chaque son du pattern édité devient une orbite (exacte quand ses coups sont réguliers)
  const readPattern = () => {
    if (!focused || !pattern) { showMessage("Choisissez d'abord cette piste"); return; }
    snapshot();
    const spb = STEPS_PER_BAR[pattern.division] ?? 16;
    const stepQ = 4 / spb, totalQ = pattern.length * stepQ;
    let exact = 0, approx = 0;
    let outOfScale = false;
    orbits.forEach((o, k) => {
      // v2 : l'orbite repart d'une grille libre, sans motif ni variation (le pattern est repris tel quel)
      if (v2) for (const f of ["grid", "acc", "var", mel ? "motif" : "rmotif", ...(v3 ? ["step", "shift"] : [])]) set(`${PX}${k + 1}${f}`, 0);
      const lane = pattern.lanes[mel ? k : o.pad];
      const ts: number[] = [];
      if (lane) for (let s = 0; s < pattern.length; ++s) if ((lane.vel[s] ?? 0) > 0) ts.push((s + (lane.micro[s] ?? 0) / 64) * stepQ);
      if (ts.length === 0) { set(`${PX}${k + 1}hits`, 0); return; }
      if (mel && lane) {
        // la note la plus jouée de la ligne : un degré de la gamme si elle en fait partie, sinon des demi-tons
        const count = new Map<number, number>();
        for (let s = 0; s < pattern.length; ++s) if ((lane.vel[s] ?? 0) > 0) { const nt = lane.note[s] ?? 60; count.set(nt, (count.get(nt) ?? 0) + 1); }
        const nt = [...count.entries()].sort((a, b) => b[1] - a[1])[0]?.[0] ?? rootNote;
        const sc = SCALES[Math.max(0, Math.min(SCALES.length - 1, scale))];
        const rel = nt - rootNote, oc = Math.floor(rel / 12), idx = sc.indexOf(rel - oc * 12);
        if (idx >= 0) set(`${PX}${k + 1}note`, oc * sc.length + idx);
        else { outOfScale = true; set(`${PX}${k + 1}note`, Math.max(-24, Math.min(24, rel))); }
      }
      const near = (a: number, b: number) => Math.abs(a - b) < 1e-3;
      let done = false;
      for (let li = 0; li < FREE && !done; ++li) {
        const lq = LEN_Q[li];
        if (lq > totalQ + 1e-9 || !near(totalQ / lq, Math.round(totalQ / lq))) continue;
        const first = ts.filter((t) => t < lq - 1e-9);
        if (first.length === 0 || first.length > 16) continue;
        const repeats = ts.every((t) => first.some((f) => near((t - f) / lq, Math.round((t - f) / lq))));
        const even = first.every((t, i) => i === 0 || near(t - first[i - 1], lq / first.length));
        if (repeats && even && ts.length === first.length * Math.round(totalQ / lq)) {
          set(`${PX}${k + 1}len`, li); set(`${PX}${k + 1}hits`, first.length); set(`${PX}${k + 1}rot`, Math.round((first[0] / lq) * 1000) / 10);
          set(`${PX}${k + 1}dir`, 0); done = true; ++exact;
        }
      }
      if (!done) {
        // motif irrégulier : un tour = la longueur du pattern la plus proche ; v2 : sur la grille des doubles quand
        // les coups y tombent (répartition euclidienne), sinon répartis régulièrement
        let li = 0; for (let i = 0; i < FREE; ++i) if (LEN_Q[i] <= totalQ + 1e-9) li = i;
        const lq = LEN_Q[li], first = ts.filter((t) => t < lq - 1e-9);
        set(`${PX}${k + 1}len`, li); set(`${PX}${k + 1}hits`, Math.min(16, Math.max(1, first.length))); set(`${PX}${k + 1}rot`, Math.round(((first[0] ?? 0) / lq) * 1000) / 10);
        if (v2 && first.every((t) => near(t * 4, Math.round(t * 4)))) set(`${PX}${k + 1}grid`, 2);
        ++approx;
      }
    });
    if (mel && outOfScale) set("omscaleonly", 0);
    set(ON, 1);
    if (mel) showMessage(`Pattern lu : ${exact} orbite${exact > 1 ? "s" : ""} reprise${exact > 1 ? "s" : ""} exactement${approx ? `, ${approx} approchée${approx > 1 ? "s" : ""} (coups irréguliers répartis régulièrement)` : ""}${outOfScale ? " ; des notes hors de la gamme : « Gamme seulement » coupé" : ""}. Coupez ou videz le pattern pour ne pas l'entendre en double.`, 6500);
    else showMessage(`Pattern lu : ${exact} son${exact > 1 ? "s" : ""} repris exactement${approx ? `, ${approx} approché${approx > 1 ? "s" : ""} (coups irréguliers répartis régulièrement)` : ""}. Coupez ou videz le pattern pour ne pas l'entendre en double.`, 6500);
  };

  const s = sel + 1;
  const cur = orbits[sel];
  // 29 nov. 2026 : copier / coller les réglages d'une orbite (le son ou la note, coupure, solo, cadenas restent)
  const [, setClipTick] = useState(0);
  const KEEP = new Set([VAL, "mute", "solo", "lock", "cnote", "coct"]); // 4 déc. : la note de la ligne reste (Cercle)
  const fieldsOf = (k: number) => {
    const re = new RegExp(`^${PX}(\\d+)(\\D.*)$`);
    return m.params.map((p) => re.exec(p.id)).filter((r): r is RegExpExecArray => !!r && Number(r[1]) === k + 1).map((r) => r[2]).filter((f) => !KEEP.has(f));
  };
  const orbitName = (k: number) => (k === 0 ? "le centre" : `l'orbite ${k}`);
  const copyOrbit = () => {
    const values: Record<string, number> = {};
    for (const f of fieldsOf(sel)) values[f] = get(`${PX}${s}${f}`);
    orbitClip = { mel, from: `${m.name} · ${sel === 0 ? "Centre" : `Orbite ${sel}`}`, values };
    setClipTick((x) => x + 1);
    showMessage(`Copié : ${orbitName(sel)} (${Object.keys(values).length} réglages) — choisissez une autre orbite, puis « Coller »`);
  };
  const clipOk = !!orbitClip && orbitClip.mel === mel;
  const pasteOrbit = () => {
    const c = orbitClip;
    if (!c || c.mel !== mel) return;
    snapshot();
    let n = 0;
    for (const f of fieldsOf(sel)) if (f in c.values) { set(`${PX}${s}${f}`, c.values[f]); ++n; }
    showMessage(`Collé sur ${orbitName(sel)} : ${n} réglages de ${c.from} (${mel ? "la note" : "le son"}, la coupure, le solo et le cadenas restent). « ↶ » pour revenir.`, 4000);
  };
  const resetOrbit = () => {
    snapshot();
    for (const f of fieldsOf(sel)) set(`${PX}${s}${f}`, def(`${PX}${s}${f}`));
    showMessage(`${orbitName(sel) === "le centre" ? "Le centre" : `L'orbite ${sel}`} revient aux réglages d'origine (${mel ? "la note" : "le son"} reste). « ↶ » pour revenir.`);
  };
  // 30 nov. 2026 : nom d'un préréglage de l'utilisateur (Mes orbites ou type d'orbite), puis confirmation de la corbeille
  const orbiSaveForm = saving && (
    <form className="orbi-save" onSubmit={(e) => { e.preventDefault(); void saveMine(!!saving.exists); }}>
      {saving.exists
        ? <span>{`« ${cleanName(saving.name)} » existe déjà. Le remplacer ?`}</span>
        : <label>{saving.what === "orbs" ? "Nom (Mes orbites)" : `Nom du type (${orbitName(sel)})`}
            <input type="text" autoFocus value={saving.name} maxLength={60} placeholder={saving.what === "orbs" ? (mel ? "Mon groove trance" : "Mon rythme tribe") : (mel ? "Basse roulante" : "Charley goa")}
              onChange={(e) => setSaving({ ...saving, name: e.target.value, exists: false })} />
          </label>}
      <button type="submit" className="orbi-go" disabled={!cleanName(saving.name)}>{saving.exists ? "Remplacer" : "Enregistrer"}</button>
      <button type="button" onClick={() => setSaving(null)}>Annuler</button>
    </form>
  );
  const orbiTrashConfirm = trash && (
    <div className="orbi-save">
      <span>{`Mettre « ${trash.name} » à la corbeille ?`}</span>
      <button type="button" className="orbi-go warn" onClick={() => void removeMine()}>Oui</button>
      <button type="button" onClick={() => setTrash(null)}>Non</button>
    </div>
  );
  const tempoOrbit = { id: `${PX}${s}len`, in: Array.from({ length: FREE }, (_, i) => i), msg: "Au tempo seulement (pas en cycle libre)" };
  // 30 nov. 2026 : variations des synthés en menu rangé par groupes (Mélodie, Accords, Rythme, Ornements)
  const melVarChoices = mel ? m.params.find((q) => q.id === "om1var")?.choices ?? [] : [];
  // langue de l'interface donnée par l'application (main.tsx), comme la traduction de la page
  const isEn = document.documentElement.lang === "en";
  const tr = (x: string) => (isEn ? translate(x) : x);
  const varSelect = mel && v2 && melVarChoices.length > 9 && (
    <label className="orbi-var" title={tr("Ce qui change sur le dernier tour de chaque phrase (ou sur la 3e mesure en forme A A A′ A). Les variations d'accords agissent sur les orbites qui suivent l'accord ou jouent des accords")}>
      <span>{tr("Variation")}</span>
      <select value={cur.vari} onChange={(e) => set(`${PX}${s}var`, Number(e.target.value))}>
        <option value={0}>{tr(melVarChoices[0] ?? "Aucune")}</option>
        {MEL_VAR_GROUPS.map(([g, list]) => (
          <optgroup key={g} label={tr(g)}>{list.filter((i) => i < melVarChoices.length).map((i) => <option key={i} value={i}>{tr(melVarChoices[i])}</option>)}</optgroup>
        ))}
      </select>
    </label>
  );
  // 30 nov. 2026 : les accords de la progression, rangés selon la Voix (l'accord en cours en lecture), et un petit clavier
  const chordView = (() => {
    if (!mel || !has("omvoice") || tuned) return null;
    const sc = SCALES[Math.max(0, Math.min(SCALES.length - 1, scale))], n = sc.length;
    const prog = Math.round(get("omprog"));
    const pr = prog > 0 && prog < PROGS.length ? PROGS[prog] : [0];
    const m4 = get("om7th") > 0.5 ? 4 : 3, voice = Math.round(get("omvoice"));
    const cq = CHORD_Q[Math.round(get("omchord"))] ?? 4;
    const root = ((Math.round(get("omroot")) % 12) + 12) % 12;
    const ciNow = tPos >= 0 ? chordIndexAt({ chordQ: cq, chordPat: chordPatOf(Math.round(get("omchord"))) }, tPos) : 0;
    const NN = isEn ? NOTE_EN : NOTE_FR;
    const chord = (ci: number) => {
      const r = pr[((ci % pr.length) + pr.length) % pr.length];
      const V = chooseVoicing(voice, ci, r, m4, n);
      const pc = (deg: number) => (((root + degreeSemis(scale, deg)) % 12) + 12) % 12;
      const iv = (a: number, b: number) => (((degreeSemis(scale, b) - degreeSemis(scale, a)) % 12) + 12) % 12;
      const third = iv(r, r + chordOff(1, n)), fifth = iv(r, r + chordOff(2, n)), sev = m4 === 4 ? iv(r, r + chordOff(3, n)) : -1;
      // nom d'accord : majeur, mineur, diminué, augmenté (ou suspendu), puis la septième (m7♭5, dim7, m(maj7)…)
      const q = third === 4 && fifth === 7 ? "" : third === 3 && fifth === 7 ? "m" : third === 3 && fifth === 6 ? "dim" : third === 4 && fifth === 8 ? "+" : "sus";
      let name = NN[pc(r)];
      if (sev < 0) name += q;
      else if (q === "dim") name += sev === 10 ? "m7♭5" : sev === 9 ? "dim7" : "dim";
      else name += q + (sev === 11 ? (q === "m" ? "(maj7)" : "maj7") : sev === 10 ? "7" : sev === 9 ? "6" : "");
      const low = V.w[0], bassIdx = Array.from({ length: m4 }, (_, i) => chordOff(i, n)).findIndex((o) => ((low - o) % n + n) % n === 0);
      if (pc(r + low) !== pc(r)) name += "/" + NN[pc(r + low)];
      const inv = voice === 5 ? "ouvert" : bassIdx <= 0 ? "fondamental" : bassIdx === 1 ? "1er renversement" : bassIdx === 2 ? "2e renversement" : "3e renversement";
      const keys = V.w.map((w) => rootNote + degreeSemis(scale, r + w));
      return { name, inv, keys };
    };
    const list = pr.map((_, i) => chord(i));
    const now = chord(ciNow);
    const lo = Math.floor(Math.min(...now.keys) / 12) * 12, span = 24;
    const white = [0, 2, 4, 5, 7, 9, 11];
    const kw = 9;
    const whites: number[] = [], blacks: number[] = [];
    for (let k = lo; k < lo + span; ++k) (white.includes(((k % 12) + 12) % 12) ? whites : blacks).push(k);
    const xOf = (k: number) => whites.filter((w) => w < k).length * kw;
    return (
      <div className="orbi-chords" title={tr("Les accords de la progression, rangés selon la Voix (Septièmes, Basse du renversement : le centre)")}>
        <span className="orbi-chord-now"><b>{now.name}</b> · {tr(now.inv)}</span>
        <svg className="orbi-kbd" width={whites.length * kw} height={30} viewBox={`0 0 ${whites.length * kw} 30`} aria-label={tr("Notes de l'accord")}>
          {whites.map((k) => <rect key={k} x={xOf(k)} y={0} width={kw - 1} height={30} rx={1.5} fill={now.keys.includes(k) ? "#ff3df2" : "#e8e6f0"} />)}
          {blacks.map((k) => <rect key={k} x={xOf(k) - kw * 0.32} y={0} width={kw * 0.64} height={18} rx={1} fill={now.keys.includes(k) ? "#ff3df2" : "#1c1b25"} />)}
        </svg>
        {pr.length > 1 && <span className="orbi-chord-list">{list.map((c, i) => <i key={i} className={tPos >= 0 && ((ciNow % pr.length) + pr.length) % pr.length === i ? "on" : ""}>{c.name}</i>)}</span>}
      </div>
    );
  })();
  // 2 déc. 2026 (Henrico) : départ en valeurs musicales aux points charnières (1 double = 6,25 % d'un tour d'une mesure…)
  const rotMarks = (o: Orbit) => {
    const lq = LEN_Q[o.len] ?? 1;
    if (!(lq > 0)) return undefined;
    const vals: [number, string][] = [[1 / 16, "1 quadruple"], [1 / 8, "1 triple"], [1 / 6, "1 triolet de doubles"], [1 / 4, "1 double"],
      [1 / 3, "1 triolet de croches"], [1 / 2, "1 croche"], [3 / 4, "croche pointée"], [1, "1 temps"], [1.5, "noire pointée"], [2, "2 temps"],
      [3, "3 temps"], [4, "1 mesure"], [8, "2 mesures"], [12, "3 mesures"], [16, "4 mesures"]];
    return vals.filter(([q]) => q < lq - 1e-9).map(([q, name]) => ({ v: (100 * q) / lq, name: `+ ${name}` }));
  };
  const ctls: Ctl[] = [
    ...(mel ? [{ id: `${PX}${s}gate`, label: "Durée", tip: "Durée de chaque note : part de l'écart jusqu'au coup suivant de l'orbite (dessinée en arc sur l'orbite). Elle s'entend sur un son qui tient (maintien de l'enveloppe au-dessus de 0 : nappes, leads, basses tenues) ; un pluck ou un son percussif s'éteint de lui-même avant la fin de la note : seules les durées très courtes le raccourcissent" } as Ctl] : []),
    { id: `${PX}${s}len`, k: "menu", label: "Cycle", tip: "Longueur d'un tour : de 1/4 de temps à 16 mesures, ou libre (en secondes, hors tempo)" },
    { id: `${PX}${s}hits`, k: "big", label: "Coups par tour", tip: "Coups par tour (0 : orbite muette) : répartis régulièrement, ou sur les pas de la grille (euclidien)" },
    { id: `${PX}${s}rot`, label: "Départ", tip: "Fait tourner les coups sur le cercle ; avec une grille, avance d'un pas de grille (la position en musique s'écrit dessous). Le bouton accroche les valeurs musicales (1 double, 1 croche, croche pointée, 1 temps…) et les nomme ; entre deux, la valeur reste en %", marks: rotMarks(cur) },
    // 2 déc. 2026 (Henrico) : le sens ne sert qu'aux synthés (ordre des notes) ; sur une batterie il ne change rien
    ...(mel ? [{ id: `${PX}${s}dir`, k: "menu", label: "Sens" } as Ctl] : []),
    { id: `${PX}${s}free`, label: "Cycle libre", dimUnless: { id: `${PX}${s}len`, eq: FREE }, tip: "Durée d'un tour en secondes : l'orbite tourne hors tempo" },
    { id: `${PX}${s}vel`, label: "Vélocité" },
    { id: `${PX}${s}prob`, label: "Probabilité", tip: "Chance de jouer chaque coup (le même tour rejoue toujours pareil)" },
    // 2 déc. 2026 (Henrico) : Coupure et Solo passent en M / S sur la liste des orbites (plus besoin de descendre)
    { id: `${PX}${s}lock`, k: "toggle", label: "Cadenas", on: 1, tip: "Le hasard ne touche pas cette orbite" },
  ];
  const musicCtls: Ctl[] = !v2 ? [] : [
    { id: `${PX}${s}grid`, k: "menu", label: "Grille", dimUnless: tempoOrbit, tip: "Libre : coups répartis exactement. Croches, doubles, triples croches, triolets : les coups se posent sur les pas de la grille, répartis au mieux (3 coups sur 8 doubles = 3-3-2)" },
    ...(mel
      ? [
        { id: `${PX}${s}motif`, k: "menu", label: "Motif", tip: "La note avance d'un pas du motif à chaque coup (en degrés de la gamme ; arpèges 1-3-5 en gammes à 7 notes)" } as Ctl,
        { id: `${PX}${s}amb`, k: "small", label: "Ambitus", dimUnless: { id: `${PX}${s}motif`, in: [1, 2, 3, 4, 5, 6, 7, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31, 32, 33], msg: "Pour les motifs qui montent, descendent ou tirent des notes" }, tip: "Nombre de degrés parcourus par le motif" } as Ctl,
        { id: `${PX}${s}mlen`, k: "small", label: "Longueur", dimUnless: { id: `${PX}${s}motif`, in: Array.from({ length: 33 }, (_, i) => i + 1), msg: "Pour un motif" }, tip: "Notes du motif avant de reboucler (0 : longueur naturelle du motif)" } as Ctl,
        ...(v3 ? [
          { id: `${PX}${s}step`, k: "menu", label: "Pas", dimUnless: { id: `${PX}${s}motif`, in: Array.from({ length: 33 }, (_, i) => i + 1).filter((x) => motifScalable(x)), msg: "Pour les motifs qui avancent degré par degré (pas les arpèges)" }, tip: "Taille de chaque cran du motif : seconde (degré voisin), tierce, quarte ou quinte. Une montée en tierces donne 1-3-5-7-9" } as Ctl,
          { id: `${PX}${s}shift`, k: "small", label: "Décalage", dimUnless: { id: `${PX}${s}motif`, in: Array.from({ length: 33 }, (_, i) => i + 1), msg: "Pour un motif" }, tip: "Le motif démarre plus loin : deux orbites avec le même motif décalé se répondent en canon (ou montent ensemble en tierces avec un pas de tierce)" } as Ctl,
        ] : []),
        ...((m.params.find((q) => q.id === `${PX}1follow`)?.choices?.length ?? 2) > 2
          ? [{ id: `${PX}${s}follow`, k: "menu", label: "Suit l'accord", tip: "Non : pédale (la note ne bouge pas avec les accords). Transpose : le motif part de la fondamentale de l'accord en cours (rangé selon la Voix). Aimant : la note est ramenée à la note de l'accord la plus proche — sur les temps forts (les autres notes restent libres : notes de passage), ou sur toutes les notes" } as Ctl]
          : [{ id: `${PX}${s}follow`, k: "toggle", label: "Suit l'accord", on: 1, dimUnless: { id: "omprog", in: progIn, msg: "Choisissez une progression" }, tip: "Les notes de l'orbite partent de la fondamentale de l'accord en cours (sinon : pédale)" } as Ctl]),
        // 30 nov. 2026 : « Composition » — jeu en accords, ornements, anticipation
        ...(has(`${PX}1play`) ? [
          { id: `${PX}${s}play`, k: "menu", label: "Jeu", tip: "Note : une note par coup. Accord plaqué : les notes de l'accord en cours ensemble, rangées selon la voix des accords (sur un synthé monophonique, seule la note du haut sonne). Accord court : plaqué et bref (stab)" } as Ctl,
          { id: `${PX}${s}orn`, k: "menu", label: "Ornement", tip: "Note de passage (entre deux notes éloignées), appoggiature (la voisine au-dessus juste avant), broderie (note, voisine, note), note tenue (couvre la suivante), écho (rejouée 3/16 plus tard, plus douce), au hasard ; à la probabilité choisie, toujours la même pour une même graine" } as Ctl,
          { id: `${PX}${s}ornp`, k: "small", label: "Proba. orn.", dimUnless: { id: `${PX}${s}orn`, in: [1, 2, 3, 4, 5, 6], msg: "Choisissez un ornement" }, tip: "Chance qu'un coup reçoive l'ornement" } as Ctl,
          { id: `${PX}${s}antic`, k: "small", label: "Anticip.", dimUnless: tempoOrbit, tip: "Chance qu'un coup qui tombe sur un temps arrive une double croche avant (syncope trance, house), s'il y a la place" } as Ctl,
        ] : []),
      ]
      : [{ id: `${PX}${s}rmotif`, k: "menu", label: "Motif rythmique", tip: "Montée : des noires aux triples croches sur la phrase, en crescendo (montée de caisse claire). Roulements, flam, écho fantôme, galop, triolet, bégaiement : de petits coups ajoutés après chaque coup ; fantôme avant, drag : juste avant" } as Ctl]),
    { id: `${PX}${s}acc`, k: "menu", label: "Accents", tip: "Volume des coups : premier coup, temps forts, contretemps, crescendo ou decrescendo de phrase, hasard figé, accents psy ; selon la place dans le temps (1, e, &, a) : shaker, goa (relance), trance (vers le contretemps), charley house, galop, fantômes, doubles balancées, crescendo par temps, temps 2 et 4, tribe ; hasard vivant (change à chaque tour)" },
    ...(mel && melVarChoices.length > 9 ? [] : [{ id: `${PX}${s}var`, k: "menu", label: "Variation", tip: mel ? "Ce qui change sur le dernier tour de chaque phrase : réponse à la quinte, tierce, octave, renversé, à l'envers, plus dense, silence, envolée" : "Ce qui change sur le dernier tour de chaque phrase : fill, plus dense, silence, décalé, roulement final, break du dernier temps" } as Ctl]),
    { id: `${PX}${s}phrase`, k: "menu", label: "Phrase", tip: "Longueur de la phrase en tours (la variation tombe sur son dernier tour ; la montée dure la phrase)" },
  ];

  // 1er déc. 2026 (boîte à outils d'écriture) : fin de phrase de l'orbite (toutes les N mesures : un geste sur le dernier
  // coup ou la fin de la mesure, un motif rythmique sur la dernière mesure), mesures jouées (« Joue »)
  const v7 = has(`${PX}1fper`);
  const finOn = { id: `${PX}${s}fper`, in: [1, 2, 3, 4, 5, 6], msg: "Choisissez une période de fin de phrase" };
  const finCtls: Ctl[] = !v7 ? [] : [
    { id: `${PX}${s}fper`, k: "menu", label: "Fin de phrase", tip: "Toutes les 1, 2, 4, 8, 16 ou 32 mesures (comptées depuis le début du morceau) : un geste sur la fin de la dernière mesure, et le motif de fin sur toute cette mesure" },
    { id: `${PX}${s}fges`, k: "menu", label: "Geste de fin", dimUnless: finOn, tip: mel
      ? "Sur le dernier coup de la mesure : relance (doublé d'une double, tac-tac), triolet, triples croches, coup avant, décalé, accent final, trou (enlevé) ; sur la fin de la mesure : dernier temps coupé, roulement (doubles, triolets, qui accélère), montée ou descente vers l'accord suivant ; sur la dernière note : approche de l'accord suivant, octave, fin sur la tonique (réponse) ou la quinte (question), accord plaqué, tenue"
      : "Sur le dernier coup de la mesure : relance (doublé d'une double, tac-tac), triolet, triples croches, coup avant (fantôme), décalé, accent final, trou (enlevé, le silence avant le 1) ; sur la fin de la mesure : dernier temps coupé, roulement en doubles, en triolets, ou qui accélère (croches puis doubles)" },
    { id: `${PX}${s}fmot`, k: "menu", label: "Motif de fin", dimUnless: finOn, tip: "Un motif rythmique joué seulement sur la dernière mesure de la phrase : un rythme fixe, et d'un coup un galop, des ratchets, un triolet, un bégaiement… à la fin" },
    { id: `${PX}${s}when`, k: "menu", label: "Joue", tip: "Toujours, ou seulement certaines mesures : une sur deux, les mesures 1-2 (ou 3-4) de chaque groupe de 4, la 4e seulement (un coup de fin de phrase), 1-4 ou 5-8 de 8, tout sauf la dernière (1-2-3 puis rien : une coupure), la 1re seule, 2-4… Deux orbites réglées 1-2 et 3-4 se répondent (question / réponse)" },
  ];
  const cmW = cur.motif === M.customA ? "a" : cur.motif === M.customB ? "b" : "";
  const motifEditor = mel && cmW && has(`omcm${cmW}len`) ? (() => {
    const len = Math.max(1, Math.min(CM_MAX, Math.round(get(`omcm${cmW}len`))));
    return (
      <div className="orbi-mymotif" title={tr("Votre suite de notes : chaque coup de l'orbite joue la note suivante (rangs dans la gamme à partir de la note de l'orbite ; « — » : silence). Commune à toutes les orbites qui choisissent ce motif.")}>
        <span className="orbi-ens-tag">{cmW === "a" ? tr("Mon motif A") : tr("Mon motif B")}</span>
        <Control channel={channel} module={m} ctl={{ id: `omcm${cmW}len`, k: "small", label: "Notes", tip: "Nombre de notes avant de reboucler (1 à 16)" }} />
        <div className="orbi-mymotif-notes">
          {Array.from({ length: len }, (_, i) => {
            const id = `omcm${cmW}${i + 1}`, v = Math.round(get(id));
            return (
              <select key={i} value={v} onChange={(e) => set(id, Number(e.target.value))} aria-label={`${tr("Note")} ${i + 1}`}>
                <option value={CM_REST}>—</option>
                {Array.from({ length: 22 }, (_, k) => k - 7).map((d) => <option key={d} value={d}>{noteName(melNote(cur.pad + d))}</option>)}
              </select>
            );
          })}
        </div>
      </div>
    );
  })() : null;

  // v2 : ce que joue l'orbite choisie, écrit en musique
  const musicLine = (() => {
    if (cur.hits <= 0) return "Orbite muette (0 coup).";
    if (cur.len === FREE) return `Cycle libre de ${cur.free.toFixed(1)} s (hors tempo) : ${cur.hits} coup${cur.hits > 1 ? "s" : ""} par tour.`;
    const lq = LEN_Q[cur.len] ?? 1;
    const S = cur.grid > 0 ? Math.round(lq * GRID_SPQ[cur.grid]) : 0;
    const h = S > 0 ? Math.min(cur.hits, S) : cur.hits;
    const gap = lq / h;
    const even = S === 0 || S % h === 0;
    const val = even ? noteValueName(gap) : "";
    const rhythm = S > 0 && S <= 32 ? (() => {
      const g = Array.from({ length: S }, () => ".");
      tourHits({ ...coreOrb(cur, sel), prob: 1, vari: 0, motif: mel ? cur.motif : 0 }, { ...ctx, swingQ: 0 }, 0, (x) => { const st = Math.round((x.t / lq) * S); if (st >= 0 && st < S) g[st] = "x"; });
      return g.join("");
    })() : "";
    const rotQ = (S > 0 ? Math.round(cur.rot * S) / S : cur.rot) * lq;
    const where = positionName(rotQ, lq);
    const parts = [
      S > 0 ? `${h} coup${h > 1 ? "s" : ""} sur ${S} ${GRID_NAMES[cur.grid]}${val ? ` = des ${val}` : " (répartis au mieux)"}` : val ? `${h} coup${h > 1 ? "s" : ""} par tour = des ${val}` : `${h} contre ${lq} temps (polyrythmie)`,
      where ? `départ : ${where}` : "",
      rhythm ? `rythme : ${rhythm}` : "",
    ].filter(Boolean);
    return parts.join(" · ");
  })();

  // 1er déc. 2026 (Henrico : « les choses qui vont ensemble doivent être proches, rien d'enfoui en bas ») : écran rangé
  // dans l'ordre où l'on compose — préréglages et hasard, gamme et accords, l'orbite choisie (la liste des orbites en
  // tête, puis son rythme, ses notes, sa fin de phrase, ses ornements), et replié : forme, emprunts, accents, évolution
  const sfx = (c: Ctl) => c.id.slice(`${PX}${s}`.length);
  const allCtls: Ctl[] = [...ctls, ...musicCtls, ...finCtls];
  const ctlsOf = (set: string[]) => set.flatMap((f) => allCtls.filter((c) => c.k !== "toggle" && sfx(c) === f)); // dans l'ordre donné
  const rhythmGroup = ctlsOf(["len", "hits", "rot", "grid", "dir", "free", "gate", "vel", "prob", "acc"]);
  // 2 déc. 2026 (Henrico) : « Joue » (quelles mesures) à côté du motif, car elle change la façon dont le motif est joué
  const notesGroup = ctlsOf(["motif", "amb", "mlen", "step", "shift", "follow", "play", "rmotif", "when"]);
  const finGroup = ctlsOf(["fper", "fges", "fmot", "var", "phrase"]);
  const ornGroup = ctlsOf(["orn", "ornp", "antic"]);
  const ctlGroup = (title: string, list: Ctl[], extra?: React.ReactNode) => (list.length > 0 || extra) && (
    <div className="orbi-sub">
      <span className="orbi-ens-tag">{tr(title)}</span>
      <div className="fp-grid cg-grid orbi-music-ctls" style={{ "--cols": 4 } as React.CSSProperties}>
        {list.map((c) => <Control key={c.id} channel={channel} module={m} ctl={c} />)}
        {extra}
      </div>
    </div>
  );

  // 2 déc. 2026 (soir) : le cercle — une ligne par note (la fondamentale, puis 2de… octave) avec ses 8 cases de vie, puis
  // les réglages de la note choisie
  const LIFE_MODELS: [string, string, string][] = [["Rare", "···A···B", "Une fois de temps en temps, la variante en fin de phrase"], ["Réponse", "A·A·A·AB", "Une mesure sur deux, la variante à la fin"],
    ["Vivant", "·A···A·B", "Irrégulier : on ne sait pas quand elle revient"], ["Question / réponse", "AAABAAAB", "Trois fois la même, la quatrième change"],
    ["Fin de phrase", "·······B", "Un événement sur la 8e case"], ["Toujours", "AAAAAAAA", "À chaque case"], ["Muette", "········", "Elle se tait"]];
  const lifeSet = (k: number, i: number) => { if (!cs) return; set(`om${k + 1}cl${i + 1}`, (cs.life[k][i] + 1) % 3); };
  const lifeModel = (k: number, model: string) => { for (let i = 0; i < 8; ++i) set(`om${k + 1}cl${i + 1}`, model[i] === "A" ? 1 : model[i] === "B" ? 2 : 0); };
  const cellNow = tPos >= 0 ? ((cycNow % 8) + 8) % 8 : -1;
  const circleRows = circ && cs ? RING_NAMES.map((nm, k) => {
    const o = orbits[k], used = cs.life[k].some((v) => v > 0);
    return (
      <div key={k} role="button" tabIndex={0} className={`orbi-chip orbi-ring${k === sel ? " on" : ""}${!used || o.mute || (anySolo && !o.solo) ? " mute" : ""}`}
        onClick={() => setSel(k)} onKeyDown={(e) => { if (e.key === "Enter" || e.key === " ") { e.preventDefault(); setSel(k); } }} style={{ "--oc": COLORS[k] } as React.CSSProperties}>
        <i /><span className="orbi-chip-name">{tr(nm)}</span>
        <span className="orbi-life" aria-label={tr("Ligne de vie")}>
          {cs.life[k].map((v, i) => (
            <button key={i} type="button" className={`orbi-cell c${v}${cellNow === i ? " now" : ""}${v === 2 && cs.life[k][(i + 7) % 8] === 2 ? " warn" : ""}`}
              onClick={(e) => { e.stopPropagation(); lifeSet(k, i); }}
              title={`${tr("Case")} ${i + 1} : ${v === 0 ? tr("se tait") : v === 1 ? tr("joue sa figure (A)") : tr("joue sa variante (B)")}`}>{v === 0 ? "·" : v === 1 ? "A" : "B"}</button>
          ))}
        </span>
        <button type="button" className={`orbi-ms${o.mute ? " is-m" : ""}`} title={tr("Coupure de la note")} aria-pressed={o.mute}
          onClick={(e) => { e.stopPropagation(); set(`om${k + 1}mute`, o.mute ? 0 : 1); }}>M</button>
        <button type="button" className={`orbi-ms${o.solo ? " is-s" : ""}`} title={tr("Solo de la note (plusieurs possibles)")} aria-pressed={o.solo}
          onClick={(e) => { e.stopPropagation(); set(`om${k + 1}solo`, o.solo ? 0 : 1); }}>S</button>
      </div>
    );
  }) : null;
  const cName = (f: string) => { const id = `om${s}c${f}`; const q = m.params.find((x) => x.id === id); return q?.choices?.[Math.round(get(id))] ?? ""; };
  // 4 déc. 2026 (Henrico) : la note jouée par une ligne — celle de son anneau, ou une autre note de la gamme décalée d'octaves
  const lineDeg = (k: number) => {
    const n = SCALES[Math.max(0, Math.min(SCALES.length - 1, scale))].length;
    const ns = has(`om${k + 1}cnote`) ? Math.round(get(`om${k + 1}cnote`)) : 0, oc = has(`om${k + 1}coct`) ? Math.round(get(`om${k + 1}coct`)) - 2 : 0;
    return (ns <= 0 ? (k === 0 ? 0 : k >= 7 ? n : Math.min(k, n)) : Math.min(ns - 1, n)) + oc * n;
  };
  const lineMoved = (k: number) => has(`om${k + 1}cnote`) && (Math.round(get(`om${k + 1}cnote`)) > 0 || Math.round(get(`om${k + 1}coct`)) !== 2);
  const ringNote = (k: number) => { const d = lineDeg(k); return noteName(melNote(scaleOnly ? d : degreeSemis(scale, d))); };
  const lineCtls: Ctl[] = has(`om${s}cnote`) ? [
    { id: `om${s}cnote`, k: "menu", label: "Note de la ligne", tip: "La note que joue cette ligne : celle de son anneau (par défaut), ou n'importe quelle autre note de la gamme — la ligne Octave peut jouer la quinte à l'octave" },
    { id: `om${s}coct`, k: "menu", label: "Octave de la ligne", tip: "Décale la ligne de -2 à +3 octaves (deux ou trois octaves au-dessus pour des réponses d'acid)" },
    ...(sel > 0 && has(`om${s}crhy`) ? [{ id: `om${s}crhy`, k: "menu", label: "Rythme", tip: "Répond à sa mère (comme d'habitude), ou suit son propre rythme : longueur, coups, grille, départ, comme la fondamentale (deux ou trois fois plus vite, polyrythmie…), toujours sur la note de la fondamentale du moment" } as Ctl] : []),
  ] : [];
  const ownRhy = sel > 0 && has(`om${s}crhy`) && get(`om${s}crhy`) > 0.5;
  // 3 déc. 2026 (Henrico) : une valeur pour A et une pour B ; la variante B peut être n'importe quelle figure ;
  // l'enchaînement automatique des figures A (2, 3, 4 ou 8 cases chacune)
  const chainOn = has(`om${s}cchain`) && Math.round(get(`om${s}cchain`)) > 0;
  const figCtls: Ctl[] = [
    { id: `om${s}cfig`, k: "menu", label: chainOn ? "Figure A (1re)" : "Figure A", tip: "Ce que joue la note sur une case A : la note seule ou une figure (94 : répétée ×3, ×4, stab répété, sauts de tierce, quarte, quinte, sixte, septième, octave, appels 1-1-3, 1-1-4, 1-1-5, 1-1-8, 1-1-1-2… 1-1-1-8, montées, descentes, gammes, arpèges, broderies, gruppetto, trilles, pédales, spirale, escaliers, tierces, sauts, question / réponse, cascade, acid, psy, goa…). Une figure s'arrête avant le coup suivant de la mère" },
    { id: `om${s}cval`, k: "menu", label: "Valeur A", tip: "Vitesse des notes de la figure A : croche, double, triolet de doubles, triple, quadruple" },
    { id: `om${s}cvarb`, k: "menu", label: "Variante B", tip: "Ce que joue une case B : la figure A transformée (arrivée plus haute ou plus basse, octave au-dessus ou en dessous, renversée, à l'envers, en triolet, doublée, glissée, accentuée, plus lente, plus rapide, dernière note à l'octave, une tierce plus haut ou plus bas) ou n'importe quelle autre figure (après les transformations) — A B A B = montée / descente" },
    ...(has(`om${s}cvalb`) ? [{ id: `om${s}cvalb`, k: "menu", label: "Valeur B", tip: "Vitesse des notes de la variante B : comme A, ou croche… quadruple (A en croches, B en triples croches…)" } as Ctl] : []),
    ...(has(`om${s}cchain`) ? [{ id: `om${s}cchain`, k: "menu", label: "Enchaînement", tip: "La figure A change toute seule : la 1re, puis la 2e, la 3e, la 4e (les « — » sont sautées), chacune pendant 2, 3, 4 ou 8 cases. Les cases B gardent leur variante" } as Ctl] : []),
    ...(chainOn ? [2, 3, 4].flatMap((j) => [
      { id: `om${s}cfig${j}`, k: "menu", label: `Figure A (${j}e)`, tip: "La figure suivante de l'enchaînement (« — » : la 1re ; une étape sans figure ni réponse est sautée)" } as Ctl,
      ...(has(`om${s}cval${j}`) ? [{ id: `om${s}cval${j}`, k: "menu", label: `Valeur A (${j}e)`, tip: "La vitesse de cette étape de l'enchaînement (« Comme A » : la valeur A de la 1re) : la 1re en croches, la 2e en doubles…" } as Ctl] : []),
      ...(sel > 0 && has(`om${s}cans${j}`) ? [{ id: `om${s}cans${j}`, k: "menu", label: `Répond à (${j}e)`, tip: "La réponse de cette étape de l'enchaînement (« — » : comme la 1re) : par ex. un sur deux, un sur deux, un sur deux, puis le premier" } as Ctl] : []),
    ]) : []),
  ];
  const circCtls: Ctl[] = sel === 0
    ? []
    : [{ id: `om${s}cmoth`, k: "menu", label: "Mère", tip: "La note à laquelle elle répond : la fondamentale, ou un anneau plus bas (pour chaîner 3 → 5 → 8). Une mère plus haute compte comme la fondamentale" },
       { id: `om${s}cans`, k: "menu", label: "Répond à", tip: "Quels coups de la mère, dans la case : tous, le premier, le dernier, un sur deux, ceux des temps forts" },
       { id: `om${s}cplace`, k: "menu", label: "Placement", tip: "Où elle se place par rapport au coup de la mère, en valeurs de notes : avec (accord), après une quadruple… une croche, au contretemps (milieu de l'écart), avant une triple ou une double (appoggiature)" },
       { id: `om${s}gate`, label: "Durée", tip: "Durée de la dernière note de la figure : part de l'écart jusqu'au coup suivant de la mère" },
       { id: `om${s}vel`, label: "Vélocité" }];
  // 3 déc. 2026 (Henrico) : les figures à gauche (larges, leur nom est long), les valeurs et l'enchaînement à droite
  // (étroits) ; un nom trop long finit par « … » et les deux flèches restent visibles
  const narrowFig = (id: string) => /c(val|valb|ans\d)$/.test(id);
  const figGroup = figCtls.length > 0 && (
    <div className="orbi-sub">
      <span className="orbi-ens-tag">{tr("Figure et variante")}</span>
      <div className="orbi-fig-ctls orbi-music-ctls">
        {figCtls.map((c) => <div key={c.id} className={narrowFig(c.id) ? "orbi-fig-narrow" : "orbi-fig-wide"}><Control channel={channel} module={m} ctl={c} /></div>)}
      </div>
    </div>
  );
  const circToggles: Ctl[] = [
    { id: `om${s}cglide`, k: "toggle", label: "Glissé", on: 1, tip: "Les notes de la figure se chevauchent : sur un synthé monophonique à glissé (acid, basses), la hauteur glisse" },
    { id: `om${s}cacc`, k: "toggle", label: "Accent", on: 1, tip: "La première note plus forte et plus longue (sur une 303, l'accent ouvre aussi le filtre). Rare : 1 à 3 par mesure" },
  ];
  const circLine = !cs ? "" : (() => {
    const used = cs.life[sel].some((v) => v > 0);
    if (!used) return tr("Elle se tait (toutes les cases à « · ») : touchez une case pour la faire vivre.");
    const fig = cName("fig") + (chainOn ? ` → ${[2, 3, 4].map((j) => cName(`fig${j}`)).filter((x) => x && x !== "—").join(" → ")} (${cName("chain").toLowerCase()})` : ""),
      val = cName("val").toLowerCase(), vb = cName("varb").replace(/^Figure : /, "").toLowerCase();
    if (sel === 0) return `${tr("La fondamentale joue sur son rythme d'orbite")} · ${tr(fig)}${cs.fig[0] > 0 ? ` ${tr("en")} ${tr(val)}` : ""} · ${tr("case B")} : ${tr(vb)}`;
    const mo = cs.mother[sel] < sel ? cs.mother[sel] : 0;
    return `${tr(RING_NAMES[sel])} (${ringNote(sel)}) ${tr("répond à")} ${tr(RING_NAMES[mo]).toLowerCase()} — ${tr(cName("ans")).toLowerCase()}, ${tr(cName("place")).toLowerCase()} : ${tr(fig).toLowerCase()}${cs.fig[sel] > 0 ? ` ${tr("en")} ${tr(val)}` : ""} · ${tr("case B")} : ${tr(vb)}`;
  })();
  // 4 déc. 2026 (Henrico) : Copier / Coller / Origine / Ranger aussi dans le Cercle — on clone une ligne sur une autre, qui
  // garde sa note (ou on la change ensuite : variation à la tierce, à la quinte…)
  const clipBar = (
    <span className="orbi-clip">
      <button type="button" onClick={copyOrbit} title={`Copie les réglages de ${orbitName(sel)} (cycle, coups, départ, grille, motif, variation…) pour les coller sur une autre orbite`}>Copier</button>
      <button type="button" onClick={pasteOrbit} disabled={!clipOk} title={clipOk ? `Colle les réglages de ${orbitClip?.from} sur ${orbitName(sel)} (${mel ? "la note" : "le son"}, la coupure, le solo et le cadenas restent)` : orbitClip ? `Copié sur ${orbitClip.mel ? "un synthé" : "une batterie"} : se colle sur une orbite du même genre` : "Copiez d'abord une orbite"}>Coller</button>
      <button type="button" onClick={resetOrbit} title={`Remet ${orbitName(sel)} aux réglages d'origine (${mel ? "la note" : "le son"} reste)`}>Origine</button>
      {/* 30 nov. 2026 : types d'orbite (une orbite enregistrée seule) */}
      {userPresets && <select className="orbi-types" value="" onChange={(e) => { if (e.target.value) void loadOrb(e.target.value); }}
        title={`Vos types d'orbite : rappelle les réglages rangés sur ${orbitName(sel)} (${mel ? "la note" : "le son"}, la coupure, le solo et le cadenas restent)`}>
        <option value="">{lastOrb ? `Type : ${lastOrb}` : mineOrb.length ? "Types d'orbite…" : "Types d'orbite (aucun)"}</option>
        {mineOrb.map((n) => <option key={n} value={n}>{n}</option>)}
      </select>}
      {userPresets && <button type="button" onClick={() => { setTrash(null); setSaving({ what: "orb", name: lastOrb }); }} title={`Range les réglages de ${orbitName(sel)} sous un nom (« Basse roulante », « Charley goa »…) pour les rappeler sur n'importe quelle orbite`}>Ranger</button>}
      {userPresets && lastOrb && <button type="button" className="orbi-trash" onClick={() => { setSaving(null); setTrash({ what: "orb", name: lastOrb }); }} title={`Mettre le type « ${lastOrb} » à la corbeille`}>×</button>}
    </span>
  );
  const circleSettings = circ && cs ? (
    <>
      <div className="orbi-title-row">
        <div className="orbi-title-row">
          <h4 className="orbi-title" style={{ color: COLORS[sel] }}>{tr(RING_NAMES[sel])}{sel > 0 || lineMoved(0) ? ` · ${ringNote(sel)}` : ""}{lineMoved(sel) ? ` (${tr(cName("note"))}${Math.round(get(`om${s}coct`)) !== 2 ? `, ${cName("oct")}` : ""})` : ""}</h4>
          {clipBar}
        </div>
        {saving?.what === "orb" && orbiSaveForm}
        {trash?.what === "orb" && orbiTrashConfirm}
      </div>
      <div className="orbi-lifemodels">
        <span className="orbi-ens-tag">{tr("Vie")}</span>
        {LIFE_MODELS.map(([nm, model, tip]) => (
          <button key={nm} type="button" onClick={() => lifeModel(sel, model)} title={`${tr(tip)} (${model.split("").join(" ")})`}>{tr(nm)}</button>
        ))}
      </div>
      <p className="orbi-music">{circLine}</p>
      {sel === 0 && ctlGroup("Rythme de la fondamentale", rhythmGroup)}
      {/* 3 déc. 2026 (Henrico : « des notes qui tournent sans rien qui les fasse tourner ») : le motif de la fondamentale
          (la ligne de notes d'un préréglage, « Mon motif A »…) était caché en mode Cercle ; il est maintenant visible ici. */}
      {sel === 0 && ctlGroup("Notes de la fondamentale (motif)", ctlsOf(["motif", "amb", "mlen", "step", "shift"]), motifEditor)}
      {lineCtls.length > 0 && ctlGroup("Note de la ligne", lineCtls)}
      {ownRhy && ctlGroup("Rythme de la ligne", rhythmGroup)}
      {sel > 0 && ctlGroup("Comment elle répond", ownRhy ? circCtls.filter((c) => !/c(moth|ans|place)$/.test(c.id)) : circCtls)}
      {figGroup}
      <div className="orbi-toggles">
        {circToggles.map((c) => <Control key={c.id} channel={channel} module={m} ctl={c} />)}
      </div>
      {sel === 0 && v7 && ctlGroup("Fin de phrase", [...finGroup.filter((c) => !c.id.endsWith("var") && !c.id.endsWith("phrase")), ...ctlsOf(["when"])])}
    </>
  ) : null;

  return (
    <div className={`orbi${phone ? " orbi--phone" : ""}`}>
      <div className="orbi-sky" ref={skyRef} style={skyMax ? { maxWidth: Math.min(520, skyMax) } : undefined}>
        <canvas ref={cv} width={520} height={520} className="orbi-cv" onPointerDown={pickOrbit} aria-label="Orbitorium : le centre et les orbites des sons" />
      </div>
      <div className="orbi-side">
        <div className="orbi-head">
          <Control channel={channel} module={m} ctl={{ id: ON, k: "toggle", label: "Orbitorium", on: 1, tip: mel ? "Les orbites jouent leurs notes pendant la lecture (le séquenceur à pas et le clavier jouent aussi)" : "Les orbites jouent la batterie pendant la lecture (le séquenceur à pas joue aussi)" }} />
          <Control channel={channel} module={m} ctl={{ id: SW, k: "small", label: "Swing", tip: "Retarde la deuxième double croche de chaque croche (50 % : droit, 66 % : ternaire)" }} />
          {!mel && pads.length > 1 && <Control channel={channel} module={m} ctl={{ id: "orbigrav", k: "small", label: "Gravité", tip: "À chaque coup du centre, les autres sons sont un instant baissés" }} />}
          {circ && <Control channel={channel} module={m} ctl={{ id: "omret", k: "menu", label: "Retour du motif", tip: "Le motif revient, mais pas à l'identique : la première note monte à la tierce une case sur deux, la dernière reste en suspens sur la quinte (question) puis se résout (réponse), ou les deux" }} />}
          {circ && has("omretf") && cs && (cs.ret === 1 || cs.ret === 3) && <Control channel={channel} module={m} ctl={{ id: "omretf", k: "menu", label: "1re note devient", tip: "Comment change la première note, une case sur deux : par défaut à la tierce, un intervalle au-dessus ou en dessous (2de… octave), ou une figure (la note devient une montée, une broderie, un rebond d'octave…)" }} />}
          {circ && has("omretl") && cs && (cs.ret === 2 || cs.ret === 3) && <Control channel={channel} module={m} ctl={{ id: "omretl", k: "menu", label: "Dernière note devient", tip: "Comment change la dernière note, l'autre case : par défaut en suspens sur la quinte, un intervalle au-dessus ou en dessous (2de… octave), ou une figure (une cascade, une fin de phrase, une chute d'octave…)" }} />}
          {circ && <Control channel={channel} module={m} ctl={{ id: "omlife", k: "menu", label: "Case de vie", tip: "Durée d'une case de la ligne de vie : une mesure (8 cases = 8 mesures), deux mesures ou une demi-mesure" }} />}
        </div>
        {!mel && <SliceCards channel={channel} module={m} />}
        {v2 && <div className="orbi-presets">
          <div className="orbi-presets-row">
          <label>Préréglage
            <select value={presetName} onChange={(e) => {
              const v = e.target.value;
              if (v.startsWith("mine:")) { void loadMine(v.slice(5)); return; }
              if (circ) { const cp = CIRCLE_PRESETS.find((x) => x.name === v); if (cp) applyCircle(cp); else initAll(); return; }
              const p = presets.find((x) => x.name === v); applyPreset(p ?? null);
            }} title="Réglages de l'Orbitorium : les vôtres (« Mes orbites »), puis par style (le son de l'instrument ne change pas)">
              <option value="">— Réglages d'origine —</option>
              {mine.length > 0 && <optgroup label={tr("Mes orbites")}>{mine.map((n) => <option key={n} value={`mine:${n}`}>{n}</option>)}</optgroup>}
              {circ
                ? ROLES.filter((ro) => CIRCLE_PRESETS.some((p) => p.role === ro)).map((ro) => (
                  // 3 déc. 2026 (Henrico) : rangés par rôle (basse, lead, pluck / stab, arpège, nappe), puis par style
                  <optgroup key={ro} label={tr(ro)}>{CIRCLE_PRESETS.filter((p) => p.role === ro).map((p) => <option key={p.name} value={p.name} title={p.tip}>{p.name} · {p.bpm} BPM</option>)}</optgroup>
                ))
                : [...new Set(presets.map((p) => p.style))].map((st) => (
                  <optgroup key={st} label={st}>{presets.filter((p) => p.style === st).map((p) => <option key={p.name} value={p.name} title={p.tip}>{p.name} · {p.bpm} BPM</option>)}</optgroup>
                ))}
            </select>
          </label>
          {/* 30 nov. 2026 : Init, enregistrer l'Orbitorium (« Mes orbites »), mettre à la corbeille */}
          <button type="button" onClick={initAll} title={`Toutes les orbites muettes, le centre joue ${mel ? "la tonique" : "la grosse caisse"} sur chaque temps ; pas de grille, de motif, de variation ni d'accent (« ↶ » revient en arrière)`}>Init</button>
          {userPresets && <button type="button" onClick={() => { setTrash(null); setSaving({ what: "orbs", name: presetName.startsWith("mine:") ? presetName.slice(5) : "" }); }}
            title={`Range tous les réglages de l'Orbitorium sous un nom (pas le son) : ils reviennent en tête du menu, sur ${mel ? "n'importe quel synthé" : "n'importe quelle batterie"}`}>Enregistrer</button>}
          {userPresets && presetName.startsWith("mine:") && <button type="button" className="orbi-trash" onClick={() => { setSaving(null); setTrash({ what: "orbs", name: presetName.slice(5) }); }} title="Mettre ce préréglage à la corbeille">×</button>}
          </div>
          {presetName && !presetName.startsWith("mine:") && <em>{(circ ? CIRCLE_PRESETS : presets).find((p) => p.name === presetName)?.tip}</em>}
        </div>}
        {saving?.what === "orbs" && orbiSaveForm}
        {trash?.what === "orbs" && orbiTrashConfirm}
        <div className="orbi-dice">
          {v2 && <>
            <select className="orbi-style" value={style} onChange={(e) => setStyle(e.target.value)} title="Style du hasard guidé">{STYLES.map((st) => <option key={st} value={st}>{st}</option>)}</select>
            <button type="button" onClick={scoped(guidedNew)} title={mel ? "De nouvelles notes, motifs et rythmes dans le style choisi (le centre et les cadenas restent)" : "De nouveaux rythmes dans le style choisi (le centre et les cadenas restent)"}>Nouveau</button>
            <button type="button" onClick={scoped(guidedVary)} title="Change un peu une ou deux orbites (départ, coups, motif, variation…)">Varier</button>
          </>}
          {!circ && <>
          <button type="button" onClick={scoped(shufflePlaces)} title={mel ? "Mélange les notes des orbites (le centre et les orbites sous cadenas restent)" : "Mélange les sons des orbites (le centre et les orbites sous cadenas restent)"}>Hasard : places</button>
          {mel && <button type="button" onClick={scoped(shuffleNotes)} title="De nouvelles notes pour les orbites (seulement celles de la gamme quand « Gamme seulement » est en marche ; cadenas respectés)">Hasard : notes</button>}
          <button type="button" onClick={scoped(shuffleCycles)} title="Garde les sons à leur place, tire de nouveaux temps de cycle">Hasard : cycles</button>
          <button type="button" onClick={scoped(shuffleHits)} title="Tire de nouveaux nombres de coups">Hasard : coups</button>
          </>}
        </div>
        {v2 && <div className="orbi-aim">
          <span className="orbi-ens-tag" title="Ce que Nouveau, Varier et les hasards ont le droit de changer ; le reste ne bouge pas">{tr("Le hasard touche")}</span>
          <button type="button" className={aimOrbs.slice(0, orbits.length).every(Boolean) ? "on" : ""} onClick={() => setAimOrbs(aimOrbs.map(() => !aimOrbs.slice(0, orbits.length).every(Boolean)))} title="Toutes les orbites (ou aucune)">{tr("Toutes")}</button>
          {orbits.map((_, k) => <button type="button" key={k} className={aimOrbs[k] ? "on" : ""} onClick={() => setAimOrbs(aimOrbs.map((v, j) => (j === k ? !v : v)))} title={k === 0 ? "Le centre" : `L'orbite ${k}`}>{k === 0 ? "C" : String(k)}</button>)}
          <i className="orbi-aim-sep" />
          {([["note", mel ? "Notes" : "Sons", mel ? "La note de chaque orbite" : "Le son de chaque orbite"], ["rythme", "Rythme", "Cycle, coups, départ, grille, sens, probabilité, durée"],
            ["motif", "Motif", mel ? "Motif, ambitus, pas, décalage, suit l'accord, jeu" : "Motif rythmique"], ["fin", "Fin de phrase", "Fin de phrase, geste, motif de fin, joue, variation"],
            ["accent", "Accents", "Accents, vélocité, ornements, anticipation"], ["global", mel ? "Gamme / accords" : "Tout le kit", mel ? "Gamme, progression, accords (préréglages de Nouveau)" : "Variation d'ensemble, premier temps"]] as const).map(([key, label, tip]) =>
            <button type="button" key={key} className={aimKinds[key] ? "on" : ""} onClick={() => setAimKinds({ ...aimKinds, [key]: !aimKinds[key] })} title={tip}>{tr(label)}</button>)}
        </div>}
        {mel && <div className="orbi-head orbi-compo">
          <span className="orbi-ens-tag" title="Pour toutes les orbites">{tr("Gamme et accords")}</span>
            <Control channel={channel} module={m} ctl={{ id: "omscale", k: "menu", label: "Gamme", tip: "Les notes des orbites sont des degrés de cette gamme (à la fin de la liste : gammes du monde — gamelan slendro et pelog, Japon, Inde, Hongrie, Perse…)" }} />
            <Control channel={channel} module={m} ctl={{ id: "omroot", k: "menu", label: "Tonique", tip: "La note du centre" }} />
            <Control channel={channel} module={m} ctl={{ id: "omoct", k: "small", label: "Octave" }} />
            <Control channel={channel} module={m} ctl={{ id: "omscaleonly", k: "toggle", label: "Gamme seulement", on: 1, tip: "Notes de la gamme seulement : les notes se choisissent par degré, les hasards ne tirent que des notes de la gamme (sinon : demi-tons libres)" }} />
            <Control channel={channel} module={m} ctl={{ id: "omrange", k: "small", label: "Étendue", tip: "Étendue du hasard des notes, en octaves" }} />
          <Control channel={channel} module={m} ctl={{ id: "omprog", k: "menu", label: "Progression", tip: "Grille d'accords commune : les orbites qui « suivent l'accord » partent de la fondamentale de l'accord en cours" }} />
          <Control channel={channel} module={m} ctl={{ id: "omchord", k: "menu", label: "Accord", dimUnless: { id: "omprog", in: progIn, msg: "Choisissez une progression" }, tip: "Durée de chaque accord" }} />
          <Control channel={channel} module={m} ctl={{ id: "omvoice", k: "menu", label: "Voix des accords", tip: "Comment l'accord est rangé pour les orbites qui le suivent ou le jouent : fondamental, 1er renversement (la tierce au grave), 2e (la quinte au grave), conduite des voix (chaque accord prend le renversement le plus proche du précédent : la mélodie bouge peu), renversement qui tourne (un autre à chaque accord), accord ouvert (la tierce une octave plus haut, pour nappes et pianos)" }} />
          <Control channel={channel} module={m} ctl={{ id: "om7th", k: "toggle", label: "Septièmes", on: 1, tip: "Les accords et l'aimant prennent la septième (m7, maj7 : dub techno, liquid, house)" }} />
          <Control channel={channel} module={m} ctl={{ id: "ombass", k: "toggle", label: "Basse du renv.", on: 1, tip: "Le centre (la basse) joue la note du bas de l'accord renversé (la m / do : do) ; sinon il garde la fondamentale" }} />
          {chordView}
          {/* 29 nov. 2026 : synthé accordé (Mycélium) dans un accordage qui n'a pas 12 degrés : une orbite = un degré */}
          {mel && m.params.some((q) => q.id === "tunsys") && Math.round(get("tunsys")) >= 5 && (
            <p className="orbi-tun" title="Slendro, Pelog, 19 égaux… : le moteur joue les vrais degrés de l'accordage du synthé">
              Accordage du synthé : chaque note d'orbite est un degré de l'accordage (vrai gamelan en Slendro ou Pelog) ; l'octave vaut une période, la gamme choisie ne compte plus. « d3 o4 » : degré 3, octave 4.
            </p>
          )}
        </div>}
        {mel && has("omkeymove") && <OrbiFifths channel={channel} module={m} get={get} set={set} before={snapshot} status={status} so={so} running={running} />}
        {ens && <div className="orbi-head orbi-ens">
          <span className="orbi-ens-tag" title="Pour tout le kit, sur la dernière mesure de chaque phrase (orbites au tempo)">Tout le kit</span>
          <Control channel={channel} module={m} ctl={{ id: "orbiensvar", k: "menu", label: "Variation d'ensemble", tip: "Sur la dernière mesure de chaque phrase, pour toutes les orbites au tempo. Breaks : le groove se coupe et un roulement remplit le trou (caisse, accéléré, triolets, caisse et toms, kick). Roulements par-dessus le groove (deux temps, accéléré, triolets, une mesure, montée de caisse sur la phrase ou sur 2 mesures, 3 contre 4). Toms (descente, montée, triolets, caisse puis toms). Kick (roulement du dernier temps ou de la mesure). Groove transformé : stutter, demi-temps, à l'envers, contretemps seuls, sans le kick, kick seul, charleys seuls, haché, crescendo, ratchets, shuffle, respiration. Trou et silence : rien sur la fin. S'ajoute à la variation de chaque orbite" }} />
          <Control channel={channel} module={m} ctl={{ id: "orbiensphr", k: "menu", label: "Phrase", tip: "Longueur de la phrase d'ensemble, en mesures : la variation tombe sur sa dernière mesure, le premier temps sur son 1" }} />
          <Control channel={channel} module={m} ctl={{ id: "orbiensscope", k: "toggle", label: "Avec le centre", on: 1, dimUnless: { id: "orbiensvar", in: [1, 2, 3, 4, 5, 6, 8, 9, 10, 11, 12, 26, 27, 28, 29, 30, 34, 35, 36, 37, 38], msg: "Choisissez une variation qui touche le groove" }, tip: "La variation touche aussi le centre (la grosse caisse) : roulement de kick au fill, break complet" }} />
          <Control channel={channel} module={m} ctl={{ id: "orbiensroll", k: "menu", label: "Son du roulement", dimUnless: { id: "orbiensvar", in: [7, 8, 9, 10, 11, 13, 14, 15, 16, 17, 18, 19, 21, 22, 23], msg: "Pour les roulements et fills de caisse" }, tip: "Le son des roulements et des fills de caisse (les toms et le kick du kit sont trouvés tout seuls)" }} />
          <Control channel={channel} module={m} ctl={{ id: "orbiensfirst", k: "menu", label: "Premier temps", tip: "Sur le 1 de chaque phrase (juste après la variation) : accent de tout ce qui frappe, un son choisi (une crash), ou les deux" }} />
          <Control channel={channel} module={m} ctl={{ id: "orbiensfpad", k: "menu", label: "Son du 1er temps", dimUnless: { id: "orbiensfirst", in: [2, 3], msg: "Choisissez « Son choisi »" }, tip: "Le son joué sur le 1 de chaque phrase" }} />
        </div>}
        {arpOn && <p className="orbi-arp" title="Les notes des orbites sont tenues le temps de leur durée ; l'arpège (mêmes réglages que celui de la piste) joue les notes tenues. Coupez l'arpège de la piste pour les entendre telles quelles.">Arpège en marche : les orbites jouent par l'arpège</p>}
        <div className="orbi-orbit">
          <div className="orbi-list">
          {circ && cs ? circleRows : orbits.map((o, k) => (
            // 2 déc. 2026 (Henrico) : M et S sur chaque ligne, pour couper ou isoler des orbites en jouant (plusieurs solos possibles)
            <div key={k} role="button" tabIndex={0} className={`orbi-chip${k === sel ? " on" : ""}${o.hits === 0 || o.mute || (anySolo && !o.solo) ? " mute" : ""}`}
              onClick={() => setSel(k)} onKeyDown={(e) => { if (e.key === "Enter" || e.key === " ") { e.preventDefault(); setSel(k); } }} style={{ "--oc": colorOf(o, k) } as React.CSSProperties}>
              <i /><span className="orbi-chip-name">{k === 0 ? "Centre" : String(k)} · {mel ? noteName(melNote(o.pad)) : pads[o.pad] ?? ""}{o.lock ? " 🔒" : ""}</span>
              <em>{o.hits > 0 ? `${o.hits} × ${o.len === FREE ? `${o.free.toFixed(1)} s` : LEN_SHORT[o.len]}` : "muette"}</em>
              <button type="button" className={`orbi-ms${o.mute ? " is-m" : ""}`} title={tr("Coupure de l'orbite")} aria-pressed={o.mute}
                onClick={(e) => { e.stopPropagation(); set(`${PX}${k + 1}mute`, o.mute ? 0 : 1); }}>M</button>
              <button type="button" className={`orbi-ms${o.solo ? " is-s" : ""}`} title={tr("Solo de l'orbite (plusieurs possibles)")} aria-pressed={o.solo}
                onClick={(e) => { e.stopPropagation(); set(`${PX}${k + 1}solo`, o.solo ? 0 : 1); }}>S</button>
            </div>
          ))}
        </div>
        {circ ? circleSettings : <>
        <div className="orbi-title-row">
          <h4 className="orbi-title" style={{ color: colorOf(cur, sel) }}>{sel === 0 ? "Centre" : `Orbite ${sel}`} · {label(cur.pad)}</h4>
          {clipBar}
        </div>
        {saving?.what === "orb" && orbiSaveForm}
        {trash?.what === "orb" && orbiTrashConfirm}
        {mel
          ? <label className="orbi-pad">Note
              <select value={cur.pad} onChange={(e) => swapPad(sel, Number(e.target.value))}>
                {Array.from({ length: 49 }, (_, i) => i - 24).map((v) => <option key={v} value={v}>{label(v)}</option>)}
              </select>
            </label>
          : <label className="orbi-pad">Son
              <select value={cur.pad} onChange={(e) => swapPad(sel, Number(e.target.value))}>
                {pads.map((p, i) => <option key={i} value={i}>{p}</option>)}
              </select>
            </label>}
        {v2 && <p className="orbi-music">{musicLine}</p>}
        {ctlGroup("Rythme", rhythmGroup)}
        {v2 && ctlGroup(mel ? "Notes" : "Motif", notesGroup, motifEditor)}
        {v2 && ctlGroup("Fin de phrase", finGroup, varSelect || undefined)}
        {mel && v2 && ctlGroup("Ornements", ornGroup)}
        {/* 12 déc. 2026 (Henrico) : Orbitorium des découpes (Cutsample) — façon de jouer la découpe de l'orbite */}
        {/* 13 déc. 2026 (Henrico : « que ça joue directement les vrais paramètres de l'échantillon… pas des paramètres
            différents ») : avec les cartes, l'orbite ne choisit plus que l'ORDRE des découpes ; tout le reste se règle à
            un seul endroit, la zone (sa carte). Les anciens jeux d'orbite restent dans le moteur, à leur valeur d'origine. */}
        {!mel && has(`ob${s}slmode`) && has("z01_speed") && ctlGroup("Ordre des découpes", [
          { id: `ob${s}slmode`, k: "menu", label: "Découpe jouée", tip: "Fixe : toujours la même découpe. Suite : 1, 2, 3… 16 dans l'ordre. Hasard figé : au hasard, le même à chaque tour. Ordre mélangé : les 16 une fois chacune, dans un ordre tiré au sort. Le son de chaque découpe se règle sur sa carte (ses réglages de zone)" },
          ...(has("orbislseed") ? [{ id: "orbislseed", k: "small", label: "Graine", tip: "Change le hasard figé et l'ordre mélangé" } as Ctl] : []),
        ] as Ctl[])}
        {/* 17 déc. 2026 (Henrico : « la durée de la note sur tous les samplers ») : Pieuvre 8, la durée d'un coup sur la piste jouée */}
        {!mel && has("odur1") && has(`ob${s}pad`) && (() => {
          const T = (Math.round(get(`ob${s}pad`)) % 8) + 1;
          return ctlGroup(`Durée de la note (piste T${T})`, [
            { id: `odur${T}`, k: "menu", label: "Durée de la note", tip: "Combien de temps la piste sonne à chaque coup d'orbite. Auto : jusqu'au coup suivant. Ou une valeur de note : 1/16, 1/8, 1/4… Elle s'entend quand le Déclenchement de la piste est sur « Tant qu'appuyé » (page Ampli)" },
          ] as Ctl[]);
        })()}
        {!mel && has(`ob${s}slmode`) && !has("z01_speed") && ctlGroup("Jeux de découpe", [
          { id: `ob${s}slmode`, k: "menu", label: "Découpe jouée", tip: "Fixe : la découpe choisie pour l'orbite. Suite : la découpe suivante à chaque coup. Hasard figé : une découpe tirée au sort (toujours la même pour une même graine). Ordre mélangé : les découpes dans un ordre mélangé, figé par la graine" },
          { id: `ob${s}slrev`, k: "menu", label: "Sens", tip: "Normal, à l'envers, un coup sur deux à l'envers (alterné), ou au hasard figé" },
          { id: `ob${s}slspd`, k: "menu", label: "Vitesse", tip: "×0,5 et ×0,75 : plus lent et plus grave, comme une bande ralentie ; ×2 : plus rapide et plus aigu ; Freinage : la découpe ralentit jusqu'au coup suivant, comme une platine qu'on arrête" },
          { id: `ob${s}sltune`, label: "Transposition", tip: "Transpose la découpe (demi-tons)" },
          { id: `ob${s}slrnd`, label: "Hasard (dt)", tip: "Plage de transposition tirée au sort à chaque coup (figée par la graine : le même tour rejoue pareil)" },
          { id: `ob${s}slgate`, label: "Porte", tip: "Part jouée de l'écart jusqu'au coup suivant : petite valeur = découpe hachée ; 100 % = la découpe joue entière" },
          { id: `ob${s}slstut`, k: "menu", label: "Bégaiement", tip: "La découpe est rejouée 2, 3 ou 4 fois dans l'écart jusqu'au coup suivant" },
          { id: `ob${s}slfx`, k: "menu", label: "Effets de piste", tip: "Oui : les coups de cette orbite passent dans les effets de la piste (insert 1 et 2 : Flingueur, delay, distorsion…). Non : ils passent à côté (les traînes continuent). Hasard figé : un coup sur deux environ. Tant que toutes les orbites sont sur Oui, les effets jouent comme d'habitude" },
          // 12 déc. 2026, après-midi (Henrico) : début et fin de la découpe déplacés, fixes et au hasard
          ...(has(`ob${s}slofs`) ? [
            { id: `ob${s}slofs`, label: "Début", tip: "La découpe démarre plus loin (part de sa longueur) : on entend une autre partie du son, sans son attaque" } as Ctl,
            { id: `ob${s}slorn`, label: "Début hasard", tip: "Plage tirée au sort pour le début à chaque coup — et à chaque répétition du bégaiement : chaque répétition repart d'ailleurs (hasard figé par la graine)" } as Ctl,
            { id: `ob${s}slefs`, label: "Fin", tip: "La découpe s'arrête plus tôt (part de sa longueur). À l'envers, la fin devient l'attaque : déplacer la fin change le son du début" } as Ctl,
            { id: `ob${s}slern`, label: "Fin hasard", tip: "Plage tirée au sort pour la fin à chaque coup et à chaque répétition (hasard figé par la graine). Il reste toujours au moins 10 % de la découpe" } as Ctl,
          ] : []),
          ...(has("orbislseed") ? [{ id: "orbislseed", k: "small", label: "Graine", tip: "Change le hasard figé des découpes (hasard figé, ordre mélangé, sens et transposition au hasard) pour toutes les orbites" } as Ctl] : []),
        ] as Ctl[])}
        <div className="orbi-toggles">
          {ctls.filter((c) => c.k === "toggle").map((c) => <Control key={c.id} channel={channel} module={m} ctl={c} />)}
        </div>
        </>}
        </div>
        {mel && v2 && <details className="orbi-more">
          <summary>{tr("Plus : forme de phrase, emprunts, force des accents, évolution, étendue du hasard")}</summary>
          <div className="orbi-head orbi-compo">
          <Control channel={channel} module={m} ctl={{ id: "omform", k: "menu", label: "Forme de phrase", tip: "Sur 4 mesures, pour les orbites autour du centre : question / réponse (la 2e mesure finit sur la quinte, la 4e sur la tonique), marches (le motif descend, monte, ou descend par tierces à chaque mesure), A A A′ A (la variation tombe sur la 3e mesure)" }} />
          <Control channel={channel} module={m} ctl={{ id: "omborrow", k: "menu", label: "Emprunts", dimUnless: { all: [{ id: "omprog", in: progIn }, { id: "omscale", in: SCALES.map((x, i) => (x.length === 7 ? i : -1)).filter((i) => i >= 0) }], msg: "Une progression et une gamme à 7 notes" }, tip: "De temps en temps (graine), un accord change de couleur pendant sa durée : en mineur, tierce picarde, IV et V majeurs ; en majeur, i, iv et v mineurs, ♭VI et ♭VII" }} />
          <Control channel={channel} module={m} ctl={{ id: "omaccf", k: "small", label: "Force acc.", tip: "Élargit l'écart des accents : notes faibles plus douces, accents à pleine vélocité, crescendo plus marqué ; sur la durée : note accentuée longue, note faible courte (s'entend même sur un synthé qui ignore la vélocité)" }} />
          <Control channel={channel} module={m} ctl={{ id: "omacct", k: "menu", label: "Accents sur", dimUnless: { id: "omaccf", in: Array.from({ length: 100 }, (_, i) => i + 1), msg: "Montez la force des accents" }, tip: "Vélocité, durée des notes, ou les deux" }} />
          <Control channel={channel} module={m} ctl={{ id: "omevol", k: "small", label: "Évolution", tip: "Chance qu'une orbite change un peu (transposée, octave, renversée, à l'envers) à chaque période ; toujours la même pour une même graine" }} />
          <Control channel={channel} module={m} ctl={{ id: "omevolper", k: "menu", label: "Tous les", dimUnless: { any: [{ id: "omevol", in: Array.from({ length: 100 }, (_, i) => i + 1) }], msg: "Montez l'évolution" }, tip: "Période de l'évolution" }} />
            <Control channel={channel} module={m} ctl={{ id: "omrange", k: "small", label: "Étendue", tip: "Étendue du hasard des notes, en octaves" }} />
          </div>
        </details>}
        <div className="orbi-print">
          <span>Imprimer</span>
          <button type="button" className={barsSel === 0 ? "on" : ""} onClick={() => setBars(0)} title={tr("Toute la longueur réglée dans l'Orbitorium : fins de phrase, breaks, variations, cycles longs (jusqu'à 32 mesures)")}>{tr("Phrase entière")} ({phraseBars()} {tr("mes.")})</button>
          {BARS.map((b) => <button key={b} type="button" className={barsSel === b ? "on" : ""} onClick={() => setBars(b)}>{b} mes.</button>)}
          {!confirm
            ? <button type="button" className="orbi-go" onClick={() => setConfirm(true)} title="Recopie ce que jouent les orbites dans le pattern de la piste, pour le retoucher à la main">Imprimer dans le pattern</button>
            : <><button type="button" className="orbi-go warn" onClick={() => void print()}>Remplacer le pattern</button><button type="button" onClick={() => setConfirm(false)}>Annuler</button></>}
          <button type="button" onClick={readPattern} title="L'inverse : chaque son du pattern édité devient une orbite (exacte quand ses coups sont réguliers)">Lire le pattern</button>
        </div>
      </div>
    </div>
  );
}
