// Groovebox — OFAD — AGPL-3.0-or-later
// Orbitorium v2 (28 nov. 2026, soir) : préréglages par style (réglages de l'Orbitorium seuls, pas le son de
// l'instrument). Modèles génériques tirés de la compétence « Mélodies et rythmes électro » : cellules
// (offbeat, roulante, 3-3-2, galop, euclidiens, triolets, demi-temps, two-step), contours et progressions de
// degrés — aucune mélodie ni rythme reconnaissable d'un morceau existant. Le tempo indiqué est un conseil
// (il ne change pas le tempo du morceau) ; la tonique et l'octave du morceau sont gardées, sauf l'octave
// quand le préréglage la donne (basse, lead).
//
// Numéros (mêmes que le moteur, src/instruments/Orbitorium.h) :
//   cycle (len) : 0 1/4 t · 1 1/2 t · 2 1 t · 3 2 t · 4 3 t · 5 1 mes. · 6 5 t · 7 6 t · 8 7 t · 9 2 mes. · 10 3 mes. · 11 4 mes. · 12 8 mes.
//   grille : 0 libre · 1 croches · 2 doubles · 3 triples · 4 triolets de croches · 5 triolets de doubles
//   phrase : 0 = 2 tours · 1 = 4 · 2 = 8 · 3 = 16
//   progressions (omprog) : 1 i–VI–III–VII · 2 i–VI–VII–i · 3 VI–VII–i–i · 4 i–VII–VI–VII · 5 i–iv–VI–V · 6 i–♭VII · 7 i–iv
//     · 8 i–♭II · 9 pédale goa · 10 I–V–vi–IV · 11 i–VI–iv–VII · 12 i–iv–VII–III · 13 VI–III–VII–i · 14 i–III–VII–VI
//     · 15 i–VI–VII–v · 16 i–v–VI–iv · 17 uplifting 8 accords · 18 andalouse · 19 progressive i i VI VII · 20 psy i–♭II–i–♭VII
//     · 21 psy i–♭II–♭III–♭II · 22 psy sombre i–iv–♭II–i · 23 goa i–♭VII–♭VI–♭II · 24 full-on i–♭III–iv–♭III · 25 montée psy
//   durée de l'accord (omchord) : 0 1/2 mesure · 1 1 mesure · 2 2 mesures · 3 4 mesures

import { A, DV, EV, FG, FM, M, MV, ON, PL, R, VO, WH } from "./orbiCore";

/** Une orbite d'un préréglage. v : degré (synthé) ou rôle du son (batterie). */
export type PO = {
  v?: number | string; len?: number; hits?: number; rot?: number; vel?: number; prob?: number; dir?: number; gate?: number;
  grid?: number; acc?: number; var?: number; phrase?: number; motif?: number; amb?: number; mlen?: number; follow?: number;
  step?: number; shift?: number; // v3 (synthés) : pas du motif (0 seconde, 1 tierce, 2 quarte, 3 quinte) et décalage
  play?: number; orn?: number; ornp?: number; antic?: number; // 30 nov. 2026 (synthés) : jeu, ornement, probabilités
  fper?: number; fges?: number; fmot?: number; when?: number; // 1er déc. 2026 : fin de phrase (indice de la période), geste, motif de fin, mesures jouées
};
/** 1er déc. 2026 : fin de phrase toutes les N mesures (N = 1, 2, 4, 8, 16, 32), un geste et un motif de fin (FIN_MOT). */
const FIN_IDX: Record<number, number> = { 1: 1, 2: 2, 4: 3, 8: 4, 16: 5, 32: 6 };
export const FIN_MOT = { none: 0, gallop: 1, ratchet2: 2, ratchet3: 3, flam: 4, echo: 5, triplet: 6, stutter: 7, drag: 8, ghost: 9, dense: 10 } as const;
export const FIN = (bars: number, ges: number, mot = 0): Partial<PO> => ({ fper: FIN_IDX[bars] ?? 0, fges: ges, fmot: mot });
export type OrbPreset = { name: string; style: string; bpm: number; tip: string; g?: Record<string, number>; o: PO[] };

// ---------------------------------------------------------------------------------------------------------
// SYNTHÉS (orbites mélodiques : le centre puis 7 orbites ; v = degré de la gamme, 7 = l'octave en 7 notes)
// g : omscale (gamme), omoct (octave), omprog (progression), omchord (durée de l'accord), omswing, omevol
// 1er déc. 2026 — REFAITS (retour d'Henrico : « aucun préréglage qui vaut le coup », des notes au hasard). Règles
// (compétences « Mélodies et rythmes électro » et « Compositeur électro ») :
//   · un préréglage = un rôle (basse, arpège, pluck, lead, accords, nappe) : plus de basse et de lead mélangés ;
//   · cycles de 1 temps, 2 temps, 1 ou 2 mesures sur la grille des doubles (ou croches) : la ligne retombe juste ;
//   · une progression simple du style (un accord par mesure ou par 2 mesures) ; basses et arpèges transposés sur
//     l'accord (« suit l'accord : transposer »), mélodies aimantées : notes de l'accord sur les temps (« aimant ») ;
//   · rien d'ajouté au hasard : pas d'ornement ni d'anticipation automatiques, la voix des accords donnée ;
//   · notes vérifiées sur 8 mesures avec le moteur (outil de vidage des notes jouées).
// Le centre porte la basse ; les lignes et les accords jouent sur l'orbite 1 (les formes de phrase ne touchent que
// les orbites autour du centre). Les orbites que le préréglage n'utilise pas restent sur leur note de la gamme.
const FL_T = 1, FL_MAG = 2, FL_ALL = 3; // suit l'accord : transposer, aimant sur les temps, aimant partout (src/instruments/Orbitorium.h)
const MUTE = { hits: 0 } as const; // orbite muette
export const MEL_PRESETS: OrbPreset[] = [
  // ---------------------------------------------------------------- Trance (mineur, i–VI–III–VII, un accord par mesure)
  { name: "Basse offbeat", style: "Trance", bpm: 138, tip: "La fondamentale de l'accord sur chaque contretemps (croche), sous le kick qui reste seul sur le temps ; toutes les 4 mesures : approche de l'accord suivant",
    g: { omscale: 1, omoct: 2, omprog: 1, omchord: 1, omvoice: VO.root },
    o: [{ v: 0, len: 2, hits: 1, rot: 50, gate: 50, vel: 100, follow: FL_T, ...FIN(4, FG.approach) }] },
  { name: "Basse roulante", style: "Trance", bpm: 138, tip: "Trois doubles entre les kicks (pas 2, 3, 4 de chaque temps), le contretemps appuyé ; toutes les 8 mesures : le dernier temps coupé",
    g: { omscale: 1, omoct: 2, omprog: 1, omchord: 1, omvoice: VO.root },
    o: [{ v: 0, len: 2, hits: 3, grid: 2, rot: 75, acc: A.trance, gate: 45, vel: 100, follow: FL_T, ...FIN(8, FG.cutBeat) }] },
  { name: "Arpège 1-3-5-8 en doubles", style: "Trance", bpm: 138, tip: "L'accord monté en doubles (1-3-5-octave), un temps par tour, accent sur le temps ; toutes les 4 mesures : montée vers l'accord suivant",
    g: { omscale: 1, omoct: 4, omprog: 1, omchord: 1, omvoice: VO.root },
    o: [MUTE, { v: 0, len: 2, hits: 4, grid: 2, motif: M.arp1358, acc: A.first, gate: 50, vel: 95, follow: FL_T, ...FIN(4, FG.rise) }] },
  { name: "Pluck 3-3-2", style: "Trance", bpm: 138, tip: "Croches pointées (3-3-2) en arpège 1-3-5 sur chaque demi-mesure, qui suit l'accord ; toutes les 4 mesures : approche de l'accord suivant",
    g: { omscale: 1, omoct: 4, omprog: 1, omchord: 1, omvoice: VO.root },
    o: [MUTE, { v: 0, len: 3, hits: 3, grid: 2, motif: M.arp135, acc: A.first, gate: 35, vel: 95, follow: FL_T, ...FIN(4, FG.approach) }] },
  { name: "Lead question / réponse", style: "Trance", bpm: 138, tip: "Six notes par mesure en 3-3-2-3-3-2 ; la 2e mesure finit sur la quinte (question), la 4e sur la tonique (réponse) ; notes de l'accord sur les temps ; toutes les 4 mesures : dernière note tenue",
    g: { omscale: 2, omoct: 4, omprog: 5, omchord: 1, omvoice: VO.root, omform: FM.qa },
    o: [MUTE, { v: 0, len: 5, hits: 6, grid: 2, motif: M.answer, acc: A.first, gate: 80, vel: 95, follow: FL_MAG, ...FIN(4, FG.hold) }] },
  { name: "Question / réponse à deux orbites", style: "Trance", bpm: 138, tip: "Orbite 1 : la question (1-2-3-5 en croches, elle monte et reste en suspens) aux mesures 1-2 ; orbite 2 : la réponse (5-4-3-1, elle retombe sur la tonique) aux mesures 3-4 ; notes de l'accord sur les temps ; toutes les 4 mesures : la réponse tient sa dernière note",
    g: { omscale: 1, omoct: 4, omprog: 2, omchord: 1, omvoice: VO.root },
    o: [MUTE, { v: 0, len: 3, hits: 4, grid: 1, motif: M.rise1235, acc: A.first, gate: 70, vel: 95, follow: FL_MAG, when: WH.of4a },
      { v: 0, len: 3, hits: 4, grid: 1, motif: M.desc5431, acc: A.first, gate: 70, vel: 95, follow: FL_MAG, when: WH.of4b, ...FIN(4, FG.hold) }] },
  { name: "Accords hachés (porte)", style: "Trance", bpm: 138, tip: "L'accord haché en x.xx.xx. deux fois par mesure (porte de trance), voix conduites au plus près d'un accord à l'autre ; toutes les 8 mesures : le dernier temps coupé",
    g: { omscale: 1, omoct: 3, omprog: 1, omchord: 1, omvoice: VO.lead },
    o: [MUTE, { v: 0, len: 3, hits: 5, grid: 2, rot: 75, play: PL.chord, gate: 40, vel: 85, follow: FL_T, ...FIN(8, FG.cutBeat) }] },
  { name: "Nappe d'accords", style: "Trance", bpm: 138, tip: "Un accord ouvert tenu par mesure (fondamentale, quinte, tierce au-dessus)",
    g: { omscale: 1, omoct: 3, omprog: 1, omchord: 1, omvoice: VO.open },
    o: [MUTE, { v: 0, len: 5, hits: 1, play: PL.chord, gate: 100, vel: 70, follow: FL_T }] },
  { name: "Hymne en noires", style: "Trance", bpm: 138, tip: "Une note par temps qui monte et redescend sur 2 mesures (1-3-5-5 · 4-3-2-1), aimantée sur l'accord ; toutes les 4 mesures : montée vers l'accord suivant",
    g: { omscale: 1, omoct: 4, omprog: 1, omchord: 1, omvoice: VO.root },
    o: [MUTE, { v: 0, len: 5, hits: 4, motif: M.answer, gate: 90, vel: 95, follow: FL_MAG, ...FIN(4, FG.rise) }] },
  // ---------------------------------------------------------------- Psytrance (phrygien dominant, sur la tonique)
  { name: "Basse K-b-b-b", style: "Psytrance", bpm: 145, tip: "Trois doubles entre chaque kick (pas 2, 3, 4), courtes, sur la tonique ; toutes les 8 mesures : le dernier temps coupé",
    g: { omscale: 7, omoct: 2, omvoice: VO.root },
    o: [{ v: 0, len: 2, hits: 3, grid: 2, rot: 75, gate: 30, vel: 100, ...FIN(8, FG.cutBeat) }] },
  { name: "Lead pédale montante", style: "Psytrance", bpm: 145, tip: "Doubles continues : la tonique revient entre chaque note qui monte (1-2-1-3-1-4-1-5), deux temps par tour ; les deux derniers temps de 4 mesures montent d'une tierce ; toutes les 8 mesures : roulement en triolets",
    g: { omscale: 7, omoct: 4, omvoice: VO.root },
    o: [MUTE, { v: 0, len: 3, hits: 8, grid: 2, motif: M.pedalUp, amb: 4, acc: A.psy, var: MV.transpose, phrase: 2, gate: 35, vel: 90, ...FIN(8, FG.rollTri) }] },
  { name: "Arpège goa 1-8-5-8", style: "Psytrance", bpm: 145, tip: "Tonique, octave, quinte, octave en doubles, accents goa ; ♭II une mesure sur quatre ; toutes les 4 mesures : descente vers l'accord suivant",
    g: { omscale: 4, omoct: 3, omprog: 9, omchord: 1, omvoice: VO.root },
    o: [MUTE, { v: 0, len: 2, hits: 4, grid: 2, motif: M.goa, acc: A.goa, gate: 35, vel: 90, follow: FL_T, ...FIN(4, FG.fall) }] },
  { name: "Lead en croches pointées", style: "Psytrance", bpm: 145, tip: "Cellule 3-3-2 en broderie (1-♭2-1-7) : le motif de 4 notes tourne contre les 3 coups ; toutes les 4 mesures : approche de l'accord suivant",
    g: { omscale: 4, omoct: 4, omvoice: VO.root },
    o: [MUTE, { v: 0, len: 3, hits: 3, grid: 2, motif: M.neighbor, acc: A.first, gate: 40, vel: 90, ...FIN(4, FG.approach) }] },
  { name: "Accroche psy 7 sur 16", style: "Psytrance", bpm: 145, tip: "Accroche 1-♭2-1-4 sur 7 doubles sur 16 : les 4 notes tournent contre les 7 coups et reviennent au même endroit toutes les 4 mesures ; toutes les 4 mesures : la fin monte d'une octave",
    g: { omscale: 7, omoct: 4, omvoice: VO.root },
    o: [MUTE, { v: 0, len: 5, hits: 7, grid: 2, motif: M.psyHook, acc: A.psy, gate: 35, vel: 90, ...FIN(4, FG.octave) }] },
  // ---------------------------------------------------------------- Techno (mineur)
  { name: "Séquence hypnotique 3 contre 4", style: "Techno", bpm: 130, tip: "Croches pointées sur un cycle de 3 temps (1-♭7-1-5) : la séquence tourne contre la mesure et revient au même endroit toutes les 3 mesures ; toutes les 8 mesures : le dernier coup enlevé",
    g: { omscale: 1, omoct: 3, omvoice: VO.root },
    o: [MUTE, { v: 0, len: 4, hits: 4, grid: 2, motif: M.techno, gate: 30, vel: 90, ...FIN(8, FG.drop) }] },
  { name: "Mon motif (à réécrire)", style: "Techno", bpm: 130, tip: "Un motif à soi en doubles sur deux temps (Mon motif A : 1 · 8 1 · ♭3 1 ♭7, « — » = silence) : change ses notes sous le motif de l'orbite ; toutes les 8 mesures : le dernier temps coupé",
    g: { omscale: 1, omoct: 3, omvoice: VO.root, omcmalen: 8, omcma1: 0, omcma2: -8, omcma3: 7, omcma4: 0, omcma5: -8, omcma6: 2, omcma7: 0, omcma8: -1 },
    o: [MUTE, { v: 0, len: 3, hits: 8, grid: 2, motif: M.customA, gate: 35, vel: 95, ...FIN(8, FG.cutBeat) }] },
  { name: "Arpège sombre 1-5-8", style: "Techno", bpm: 126, tip: "Fondamentale, quinte, octave en doubles continues : 3 notes contre 4 doubles, l'accent tourne ; un accord toutes les 2 mesures ; toutes les 8 mesures : le dernier temps coupé",
    g: { omscale: 1, omoct: 3, omprog: 1, omchord: 2, omvoice: VO.root },
    o: [MUTE, { v: 0, len: 2, hits: 4, grid: 2, motif: M.arp158, acc: A.first, gate: 45, vel: 90, follow: FL_T, ...FIN(8, FG.cutBeat) }] },
  { name: "Stab dub techno", style: "Techno", bpm: 122, tip: "Accord m7 ouvert, court, sur chaque contretemps, i–iv toutes les 2 mesures ; un écho plus doux de temps en temps ; toutes les 8 mesures : écho sur toute la dernière mesure",
    g: { omscale: 1, omoct: 3, omprog: 7, omchord: 2, omvoice: VO.open, om7th: 1 },
    o: [MUTE, { v: 0, len: 2, hits: 1, rot: 50, play: PL.stab, orn: ON.echo, ornp: 30, gate: 25, vel: 85, follow: FL_T, ...FIN(8, FG.none, FIN_MOT.echo) }] },
  { name: "Basse techno roulée", style: "Techno", bpm: 130, tip: "La tonique sur le contretemps et la double qui suit, plus douce ; toutes les 4 mesures : le dernier coup enlevé",
    g: { omscale: 1, omoct: 2, omvoice: VO.root },
    o: [{ v: 0, len: 2, hits: 1, rot: 50, gate: 40, vel: 100, ...FIN(4, FG.drop) }, { v: 0, len: 2, hits: 1, rot: 75, gate: 30, vel: 70 }] },
  { name: "Acid 303", style: "Techno", bpm: 132, tip: "Ligne acide en doubles (tonique, octave, tierce, seconde), accents au hasard figé, 15 % de notes qui sautent ; toutes les 4 mesures : dernière note à l'octave",
    g: { omscale: 1, omoct: 2, omvoice: VO.root },
    o: [MUTE, { v: 0, len: 5, hits: 16, grid: 2, motif: M.acid, acc: A.random, prob: 85, gate: 55, vel: 95, ...FIN(4, FG.octave) }] },
  // ---------------------------------------------------------------- House (dorien)
  { name: "Accords piano", style: "House", bpm: 124, tip: "Accords de septième syncopés (x...x..x..x..x..), i m7 puis IV7 (dorien), voix conduites au plus près ; toutes les 4 mesures : dernier accord décalé d'une double",
    g: { omscale: 3, omoct: 3, omprog: 7, omchord: 1, omvoice: VO.lead, om7th: 1 },
    o: [MUTE, { v: 0, len: 5, hits: 5, grid: 2, play: PL.chord, acc: A.first, gate: 45, vel: 85, follow: FL_T, ...FIN(4, FG.shift) }] },
  { name: "Basse house", style: "House", bpm: 124, tip: "Contretemps en octaves (bas, haut), sur la fondamentale de l'accord ; toutes les 4 mesures : approche de l'accord suivant",
    g: { omscale: 3, omoct: 2, omprog: 7, omchord: 1, omvoice: VO.root },
    o: [{ v: 0, len: 2, hits: 1, rot: 50, motif: M.octave, gate: 45, vel: 100, follow: FL_T, ...FIN(4, FG.approach) }] },
  // ---------------------------------------------------------------- Drum & bass (mineur)
  { name: "Reese (notes longues)", style: "Drum & bass", bpm: 174, tip: "Une note tenue par 2 mesures, i–VII–VI–VII",
    g: { omscale: 1, omoct: 2, omprog: 4, omchord: 2, omvoice: VO.root },
    o: [{ v: 0, len: 9, hits: 1, gate: 98, vel: 100, follow: FL_T }] },
  { name: "Nappe liquid en septièmes", style: "Drum & bass", bpm: 174, tip: "Accords de septième ouverts tenus 2 mesures, i–VI–VII–i",
    g: { omscale: 1, omoct: 3, omprog: 2, omchord: 2, omvoice: VO.open, om7th: 1 },
    o: [MUTE, { v: 0, len: 9, hits: 1, play: PL.chord, gate: 100, vel: 65, follow: FL_T }] },
  { name: "Arpège liquid en croches", style: "Drum & bass", bpm: 174, tip: "1-3-5-octave en croches, doux, sur les mêmes accords que la nappe ; toutes les 4 mesures : approche de l'accord suivant",
    g: { omscale: 1, omoct: 4, omprog: 2, omchord: 2, omvoice: VO.root },
    o: [MUTE, { v: 0, len: 3, hits: 4, grid: 1, motif: M.arp1358, acc: A.first, gate: 60, vel: 75, follow: FL_T, ...FIN(4, FG.approach) }] },
  // ---------------------------------------------------------------- Dubstep (mineur, demi-temps)
  { name: "Sub demi-temps", style: "Dubstep", bpm: 140, tip: "Une note grave longue sur le 1 de chaque mesure, i puis ♭VII",
    g: { omscale: 1, omoct: 2, omprog: 6, omchord: 1, omvoice: VO.root },
    o: [{ v: 0, len: 5, hits: 1, gate: 85, vel: 100, follow: FL_T }] },
  { name: "Wobble en triolets", style: "Dubstep", bpm: 140, tip: "Un triolet sur deux (noires de triolet), tonique et octave ; toutes les 4 mesures : roulement en triolets",
    g: { omscale: 4, omoct: 2, omvoice: VO.root },
    o: [{ v: 0, len: 5, hits: 6, grid: 4, motif: M.octave, gate: 60, vel: 100, ...FIN(4, FG.rollTri) }] },
  // ---------------------------------------------------------------- Hardcore (mineur harmonique, i–iv–VI–V)
  { name: "Lead offbeat", style: "Hardcore", bpm: 180, tip: "Une note par contretemps, la phrase 1-3-5-5-4-3-2-1 sur 2 mesures, chaque note aimantée sur l'accord du moment ; toutes les 4 mesures : montée vers l'accord suivant",
    g: { omscale: 2, omoct: 4, omprog: 5, omchord: 1, omvoice: VO.root },
    o: [MUTE, { v: 0, len: 2, hits: 1, rot: 50, motif: M.answer, gate: 60, vel: 95, follow: FL_ALL, ...FIN(4, FG.rise) }] },
  { name: "Mélodie en croches", style: "Hardcore", bpm: 180, tip: "Huit croches par mesure (1-3-5-5-4-3-2-1), notes de l'accord sur les temps ; question sur la quinte, réponse sur la tonique ; toutes les 8 mesures : dernière note tenue",
    g: { omscale: 2, omoct: 4, omprog: 5, omchord: 1, omvoice: VO.root, omform: FM.qa },
    o: [MUTE, { v: 0, len: 5, hits: 8, grid: 1, motif: M.answer, acc: A.strong, gate: 70, vel: 95, follow: FL_MAG, ...FIN(8, FG.hold) }] },
  // ---------------------------------------------------------------- Free party (phrygien)
  { name: "Basse hardtek", style: "Free party", bpm: 175, tip: "Contretemps tonique / octave, un sur deux ; toutes les 8 mesures : le dernier temps coupé",
    g: { omscale: 4, omoct: 2, omvoice: VO.root },
    o: [{ v: 0, len: 2, hits: 1, rot: 50, motif: M.octave, gate: 50, vel: 100, ...FIN(8, FG.cutBeat) }] },
  { name: "Acid tribe", style: "Free party", bpm: 175, tip: "Ligne acide sur 11 doubles sur 16, accents au hasard figé, 15 % de notes qui sautent ; toutes les 4 mesures : triples croches sur la dernière note",
    g: { omscale: 4, omoct: 3, omvoice: VO.root },
    o: [MUTE, { v: 0, len: 5, hits: 11, grid: 2, motif: M.acid, acc: A.random, prob: 85, gate: 55, vel: 95, ...FIN(4, FG.ratchet) }] },
];

/** 30 nov. 2026 : cadres « Composition » par style et par préréglage (réglages communs, ornement et anticipation des
    lignes). 1er déc. 2026 : vides — les préréglages refaits donnent eux-mêmes tout ce qu'ils jouent (les ornements et
    anticipations ajoutés à chaque ligne d'un style donnaient des notes au hasard). */
export type CompoFrame = { g?: Record<string, number>; line?: Partial<PO>; orbs?: Record<number, Partial<PO>> };
export const STYLE_FRAMES: Record<string, CompoFrame> = {};
export const PRESET_FRAMES: Record<string, CompoFrame> = {};

// ---------------------------------------------------------------------------------------------------------
// BATTERIES (v = rôle du son : kick, snare, clap, rim, hh, oh, t1, t2, t3, crash, ride, bass, perc, shaker)
// 29 nov. 2026 (retour d'Henrico : « pas assez variés, pas trop dans le style ») : refaits et beaucoup plus nombreux,
// écrits en grilles de 16 ou 32 pas (compétence « Mélodies et rythmes électro », bibliothèque de grilles par genre).
// Grilles génériques : cellules et placements typiques de chaque genre, aucune reprise d'un break enregistré.
const K4 = { v: "kick", len: 2, hits: 1 };                  // un coup par temps
const BACK = (v: string, vel = 90) => ({ v, len: 3, hits: 1, rot: 50, vel });      // temps 2 et 4
const OFF = (v: string, vel = 80) => ({ v, len: 2, hits: 1, rot: 50, vel });       // contretemps
type PatOpt = { vel?: number; prob?: number; motif?: number; var?: number; phrase?: number; acc?: number };
/** Une ligne de batterie écrite en grille (16 pas = 1 mesure, 32 = 2 mesures ; x coup, o accent, g note fantôme,
    . silence) traduite en orbites : une seule orbite par force de coup quand les coups sont répartis à l'euclidienne
    (rotation comprise : le moteur place le j-ième coup au pas ⌈j × pas / coups⌉ + départ), sinon une orbite par coup.
    Les notes fantômes sont à 40 % de la force. */
export function pat(v: string, grid: string, opt: PatOpt = {}): PO[] {
  const S = grid.length;
  const len = ({ 4: 2, 8: 3, 16: 5, 32: 9, 64: 11 } as Record<number, number>)[S];
  if (len === undefined) throw new Error(`grille de ${S} pas (${v}) : 4, 8, 16, 32 ou 64 attendus`);
  const base = opt.vel ?? 90;
  // départ euclidien des coups P (pas croissants), ou -1
  const euclid = (P: number[]) => {
    const h = P.length;
    for (let r = 0; r < S; ++r) {
      const E = Array.from({ length: h }, (_, j) => (Math.floor((j * S + h - 1) / h) + r) % S).sort((x, y) => x - y);
      if (E.every((e, i) => e === P[i])) return r;
    }
    return -1;
  };
  const out: PO[] = [];
  for (const [ch, vel] of [["o", Math.min(100, base + 12)], ["x", base], ["g", Math.round(base * 0.4)]] as [string, number][]) {
    const P: number[] = [];
    for (let i = 0; i < S; ++i) if (grid[i] === ch) P.push(i);
    if (P.length === 0) continue;
    const o: PO = { ...opt, v, len, grid: 2, vel };
    // une orbite si possible ; sinon des groupes réguliers (même place dans le temps : pas modulo 2, 4 ou 8), le
    // découpage qui donne le moins d'orbites ; sinon une orbite par coup
    let best: number[][] | null = null;
    for (const m of [S, 2, 4, 8]) {
      const groups = new Map<number, number[]>();
      for (const q of P) { const key = m === S ? 0 : q % m; groups.set(key, [...(groups.get(key) ?? []), q]); }
      const gs = [...groups.values()];
      const parts: number[][] = [];
      for (const g of gs) { if (euclid(g) >= 0) parts.push(g); else for (const q of g) parts.push([q]); }
      if (!best || parts.length < best.length) best = parts;
    }
    for (const g of best ?? []) out.push({ ...o, hits: g.length, rot: (euclid(g) / S) * 100 });
  }
  return out;
}
export const DRUM_PRESETS: OrbPreset[] = [
  // --- Trance (136-145)
  { name: "Trance 4/4", style: "Trance", bpm: 138, tip: "Kick 4/4, clap 2 et 4, charley ouvert à contretemps, doubles faibles, crash toutes les 8 mesures",
    o: [K4, BACK("clap"), OFF("oh"), { v: "hh", len: 2, hits: 2, grid: 2, rot: 25, vel: 50 }, { v: "crash", len: 12, hits: 1, vel: 70 }] },
  { name: "Trance + montée de caisse claire", style: "Trance", bpm: 138, tip: "La caisse claire monte sur 8 mesures : noires, croches, doubles, triples croches, en crescendo",
    o: [K4, BACK("clap"), OFF("oh"), { v: "snare", len: 5, hits: 4, motif: R.build, phrase: 2, vel: 100 }, { v: "crash", len: 12, hits: 1, vel: 70 }] },
  { name: "Trance roulante (shaker en doubles)", style: "Trance", bpm: 138, tip: "Charley ouvert à contretemps, charley fermé en doubles accentué à contretemps, ride sur les temps, rim 3-3-2",
    o: [K4, BACK("clap", 85), OFF("oh", 75), ...pat("hh", "xxxxxxxxxxxxxxxx", { vel: 45, acc: A.off }), ...pat("ride", "x...x...x...x...", { vel: 40 }),
      ...pat("rim", "x..x..x.........", { vel: 50 }), { v: "crash", len: 12, hits: 1, vel: 70 }] },
  { name: "Tech trance", style: "Trance", bpm: 140, tip: "Charley 7 sur 16 au hasard figé, rim en galop, tom grave en écho toutes les 2 mesures",
    o: [K4, BACK("clap", 85), OFF("oh", 70), ...pat("hh", "x..x.x.x..x.x.x.", { vel: 55, acc: A.random }), { v: "rim", len: 2, hits: 3, grid: 2, vel: 50 },
      ...pat("t1", ".............x..................", { vel: 70, motif: R.echo })] },
  { name: "Hard trance (galop)", style: "Trance", bpm: 145, tip: "Charleys en galop, tom en roulement final toutes les 4 mesures",
    o: [K4, BACK("clap"), OFF("oh"), { v: "hh", len: 2, hits: 3, grid: 2, vel: 60 }, { v: "t2", len: 5, hits: 1, rot: 87.5, var: DV.roll, phrase: 1, vel: 80 }] },
  { name: "Trance : break et crash", style: "Trance", bpm: 138, tip: "Le dernier temps de chaque phrase de 8 se tait (kick, charleys), la caisse claire roule, crash sur le 1",
    o: [{ ...K4, var: DV.brk, phrase: 2 }, BACK("clap"), { ...OFF("oh"), var: DV.brk, phrase: 2 }, { v: "snare", len: 5, hits: 2, rot: 25, var: DV.roll, phrase: 2, vel: 90 },
      { v: "crash", len: 12, hits: 1, vel: 75 }] },
  // --- Psytrance / goa (140-148)
  { name: "Psytrance roulante", style: "Psytrance", bpm: 145, tip: "Charleys en doubles et accents psy, basse longue K b b b, rim euclidien 5 sur 32",
    o: [K4, { v: "hh", len: 2, hits: 4, grid: 2, acc: A.psy, vel: 70 }, OFF("oh"), BACK("clap", 70), { v: "rim", len: 9, hits: 5, grid: 2, prob: 80, vel: 60 },
      { v: "bass", len: 2, hits: 3, grid: 2, rot: 75, vel: 70 }] },
  { name: "Psy : break et roulement", style: "Psytrance", bpm: 145, tip: "Le kick se tait sur le dernier temps toutes les 4 mesures, la caisse claire roule à la fin de chaque phrase de 8",
    o: [{ ...K4, var: DV.brk, phrase: 3 }, { v: "hh", len: 2, hits: 4, grid: 2, acc: A.psy, vel: 70 }, OFF("oh"),
      { v: "bass", len: 2, hits: 3, grid: 2, rot: 75, vel: 70 }, { v: "clap", len: 5, hits: 2, rot: 25, var: DV.roll, phrase: 2, vel: 80 }] },
  { name: "Full-on (bégaiement)", style: "Psytrance", bpm: 146, tip: "Basse K b b b, charleys en doubles accents psy, rim qui bégaie en triples croches sur la 4e double, percussion 5 sur 16",
    o: [K4, { v: "bass", len: 2, hits: 3, grid: 2, rot: 25, vel: 75 }, ...pat("hh", "xxxxxxxxxxxxxxxx", { vel: 60, acc: A.psy }), OFF("oh", 75),
      ...pat("rim", "...x...........x", { vel: 55, motif: R.stutter, prob: 85 }), ...pat("perc", "x..x..x..x..x...", { vel: 50, prob: 80 }), BACK("clap", 60)] },
  { name: "Psy progressive (offbeat)", style: "Psytrance", bpm: 138, tip: "Basse sur les deux dernières doubles de chaque temps, shaker en doubles, charley ouvert à contretemps, clap sur le 2 et le 4",
    o: [K4, ...pat("bass", "..xx", { vel: 75 }), ...pat("hh", "xxxxxxxxxxxxxxxx", { vel: 40, acc: A.off }), OFF("oh", 70), BACK("clap", 80),
      ...pat("rim", "......x.......x.", { vel: 45, motif: R.ghostBefore })] },
  { name: "Dark psy (triolets)", style: "Psytrance", bpm: 148, tip: "Charleys en triolets de doubles par moments (probabilité), toms en triolets, break toutes les 4 mesures",
    o: [{ ...K4, var: DV.brk, phrase: 3 }, { v: "bass", len: 2, hits: 3, grid: 2, rot: 25, vel: 75 }, { v: "hh", len: 2, hits: 6, grid: 5, vel: 50, prob: 75, acc: A.psy },
      ...pat("t2", ".......x.......x", { vel: 60, motif: R.triplet }), ...pat("t1", "...............x", { vel: 65, motif: R.drag, prob: 80 }), OFF("oh", 70)] },
  { name: "Goa (percussions euclidiennes)", style: "Psytrance", bpm: 142, tip: "Cloche 5 sur 8, conga 3 sur 8 décalée, charleys en doubles, clap 2 et 4",
    o: [K4, { v: "bass", len: 2, hits: 3, grid: 2, rot: 25, vel: 70 }, ...pat("hh", "x.xxx.xxx.xxx.xx", { vel: 50 }), OFF("oh", 70), BACK("clap", 75),
      ...pat("perc", "x.xx.xx.", { vel: 50 }), ...pat("t3", "..x..x.x", { vel: 50, prob: 85 })] },
  // --- Techno (125-150)
  { name: "Techno hypnotique", style: "Techno", bpm: 130, tip: "Charley 7 sur 16, rim 5 sur 16 décalé, ride en croches à contretemps",
    o: [K4, { v: "hh", len: 5, hits: 7, grid: 2, acc: A.random, vel: 60 }, { v: "rim", len: 5, hits: 5, grid: 2, rot: 12.5, vel: 65 }, { v: "ride", len: 2, hits: 2, acc: A.off, vel: 50 }, BACK("clap", 70)] },
  { name: "Techno + montée 4 mesures", style: "Techno", bpm: 130, tip: "La même, avec une montée de caisse claire sur 4 mesures",
    o: [K4, { v: "hh", len: 5, hits: 7, grid: 2, acc: A.random, vel: 60 }, { v: "rim", len: 5, hits: 5, grid: 2, rot: 12.5, vel: 65 }, { v: "ride", len: 2, hits: 2, acc: A.off, vel: 50 },
      { v: "snare", len: 5, hits: 4, motif: R.build, phrase: 1, vel: 100 }] },
  { name: "Hard techno", style: "Techno", bpm: 150, tip: "Kick 4/4 avec break toutes les 4 mesures, charleys en doubles, tom grave euclidien",
    o: [{ ...K4, var: DV.brk, phrase: 3 }, BACK("clap"), { v: "hh", len: 2, hits: 4, grid: 2, acc: A.strong, vel: 50 }, OFF("oh", 60), { v: "t1", len: 9, hits: 3, grid: 2, vel: 70 }] },
  { name: "Techno roulante (rumble)", style: "Techno", bpm: 136, tip: "Rumble grave sur les trois doubles entre les kicks, charleys en doubles accents au hasard, clap 2 et 4, ride à contretemps",
    o: [K4, { v: "bass", len: 2, hits: 3, grid: 2, rot: 25, vel: 60 }, ...pat("hh", "xxxxxxxxxxxxxxxx", { vel: 45, acc: A.random }), BACK("clap", 85), ...pat("ride", "..x...x...x...x.", { vel: 45 })] },
  { name: "Techno groovy (minimale)", style: "Techno", bpm: 126, tip: "Charley ouvert à contretemps, rim 3-3-2 avec fantôme avant, clap sur le 4 seul, cloche 5 sur 16 à 80 %",
    o: [K4, OFF("oh", 65), ...pat("rim", "x..x..x...x..x..", { vel: 55, motif: R.ghostBefore }), ...pat("clap", "............x...", { vel: 80 }),
      ...pat("perc", "..x..x...x..x..x", { vel: 45, prob: 80 }), ...pat("hh", "x.x.x.x.x.x.x.x.", { vel: 35 })] },
  { name: "Techno industrielle", style: "Techno", bpm: 140, tip: "Kick 4/4 avec drag tous les 2 mesures, tom grave en bégaiement, charleys 9 sur 16, clap doublé en flam",
    o: [K4, ...pat("kick", "...............x................", { vel: 70, motif: R.drag }), ...pat("hh", "x.xx.x.xx.x.xx.x", { vel: 50, acc: A.random }),
      ...pat("clap", "....x.......x...", { vel: 85, motif: R.flam }), ...pat("t1", "..........x.....", { vel: 60, motif: R.stutter, prob: 70 })] },
  // --- Breakbeat (128-140)
  { name: "Breakbeat funky", style: "Breakbeat", bpm: 132, tip: "Kick sur le 1, la 11e et la 13e double ; caisse claire 2 et 4 avec deux fantômes ; charleys en croches, ouvert sur la dernière",
    g: { orbiswing: 54 },
    o: [...pat("kick", "x.........x.x..."), ...pat("snare", "....x..g.g..x..."), ...pat("hh", "x.x.x.x.x.x.x...", { vel: 60, acc: A.strong }), ...pat("oh", "..............x.", { vel: 65 })] },
  { name: "Breakbeat syncopé (2 mesures)", style: "Breakbeat", bpm: 134, tip: "Kick qui répond d'une mesure à l'autre, caisse claire 2 et 4 avec fantômes, charleys en doubles au hasard figé",
    g: { orbiswing: 55 },
    o: [...pat("kick", "x.........x.....x.x.......x....."), ...pat("snare", "....x......g....g...x..g....x..."),
      ...pat("hh", "xxxxxxxxxxxxxxxx", { vel: 45, acc: A.random, prob: 90 }), ...pat("oh", "..............x.", { vel: 60 })] },
  { name: "Nu skool breaks", style: "Breakbeat", bpm: 136, tip: "Kick 1 et pas 7 et 11, caisse claire en drag sur le 4, charleys 16 doubles accentués à contretemps, rim fantôme",
    o: [...pat("kick", "x.....x...x....."), ...pat("snare", "....x.......x...", { vel: 95, motif: R.drag }), ...pat("hh", "xxxxxxxxxxxxxxxx", { vel: 40, acc: A.off }),
      ...pat("rim", ".......x......x.", { vel: 40, prob: 70 }), { v: "crash", len: 12, hits: 1, vel: 65 }] },
  { name: "Breaks + roulement", style: "Breakbeat", bpm: 130, tip: "Breakbeat simple ; la caisse claire roule sur le dernier temps toutes les 4 mesures, le kick casse toutes les 8",
    g: { orbiswing: 56 },
    o: [...pat("kick", "x.....x...x.....", { var: DV.brk, phrase: 2 }), ...pat("snare", "....x.......x...", { vel: 95 }), { v: "snare", len: 5, hits: 2, rot: 25, var: DV.roll, phrase: 1, vel: 70 },
      ...pat("hh", "x.x.x.x.x.x.x.x.", { vel: 55 }), ...pat("oh", "......x.......x.", { vel: 55, prob: 70 })] },
  { name: "Breakbeat rave", style: "Breakbeat", bpm: 140, tip: "Kick 1 et pas 11, caisse claire 2 et 4 avec fantôme, charleys en doubles, la caisse claire bégaie en fin de phrase de 4",
    o: [...pat("kick", "x.........x....."), ...pat("snare", "....x.......x..g", { vel: 95 }), ...pat("hh", "xxxxxxxxxxxxxxxx", { vel: 40, acc: A.strong }),
      { v: "snare", len: 11, hits: 1, rot: 93.75, motif: R.stutter, vel: 85 }, ...pat("oh", "......x.......x.", { vel: 50, prob: 75 })] },
  // --- Big beat (100-135)
  { name: "Big beat lourd", style: "Big beat", bpm: 120, tip: "Deux kicks en début de mesure, caisse claire grasse 2 et 4, charleys en croches swinguées, ouvert sur le dernier contretemps, crash toutes les 4 mesures",
    g: { orbiswing: 58 },
    o: [...pat("kick", "x.....x.x.......", { vel: 100 }), ...pat("snare", "....x.......x...", { vel: 100 }), ...pat("clap", "....x.......x...", { vel: 60 }),
      ...pat("hh", "x.x.x.x.x.x.x...", { vel: 60, acc: A.strong }), ...pat("oh", "..............x.", { vel: 70 }), { v: "crash", len: 11, hits: 1, vel: 75 }] },
  { name: "Big beat roulé", style: "Big beat", bpm: 126, tip: "Kick syncopé, caisse claire 2 et 4 qui roule toutes les 2 mesures (dernier temps), tambourin en doubles fantômes",
    g: { orbiswing: 57 },
    o: [...pat("kick", "x..x......x.x..."), ...pat("snare", "....x.......x...", { vel: 100 }), { v: "snare", len: 5, hits: 2, rot: 25, var: DV.roll, phrase: 0, vel: 75 },
      ...pat("shaker", "xxxxxxxxxxxxxxxx", { vel: 35, acc: A.off }), ...pat("hh", "x.x.x.x.x.x.x.x.", { vel: 50 })] },
  { name: "Big beat breaké (toms)", style: "Big beat", bpm: 112, tip: "Kick lourd et syncopé, caisse claire en flam, toms en fill toutes les 4 mesures, cloche à contretemps",
    g: { orbiswing: 58 },
    o: [...pat("kick", "x.......x.x....."), ...pat("snare", "....x.......x...", { vel: 100, motif: R.flam }), ...pat("t1", "..........x.x.x.", { vel: 75, var: DV.fill, phrase: 1 }),
      ...pat("hh", "x.x.x.x.x.x.x.x.", { vel: 55 }), ...pat("perc", "..x...x...x...x.", { vel: 45, prob: 80 })] },
  { name: "Big beat shuffle", style: "Big beat", bpm: 108, tip: "Gros swing : kick 1, la 9e et la 12e double, caisse claire 2 et 4, charleys en triolets, tambourin à contretemps",
    g: { orbiswing: 64 },
    o: [...pat("kick", "x.......x..x....", { vel: 100 }), ...pat("snare", "....x.......x...", { vel: 100 }), { v: "hh", len: 2, hits: 3, grid: 4, acc: A.first, vel: 50 },
      ...pat("shaker", "..x...x...x...x.", { vel: 45 })] },
  // --- Électro (115-135)
  { name: "Électro 808", style: "Électro", bpm: 125, tip: "Kick sur le 1, la 7e et la 11e double, clap 2 et 4, charleys en doubles, cloche euclidienne 5 sur 16",
    o: [...pat("kick", "x.....x...x....."), ...pat("clap", "....x.......x...", { vel: 95 }), ...pat("hh", "xxxxxxxxxxxxxxxx", { vel: 45, acc: A.off }),
      ...pat("perc", "x..x..x...x..x..", { vel: 50 }), ...pat("rim", "...........x....", { vel: 50 })] },
  { name: "Électro syncopée (2 mesures)", style: "Électro", bpm: 128, tip: "Kick qui avance sur la 2e mesure, clap 2 et 4 avec fantôme, charleys en croches, tom en écho",
    o: [...pat("kick", "x.....x...x.....x..x..x...x....."), ...pat("clap", "....x.......x...", { vel: 95 }), ...pat("snare", "...............g", { vel: 80 }),
      ...pat("hh", "x.x.x.x.x.x.x.x.", { vel: 55, acc: A.off }), ...pat("t2", "......x.........", { vel: 55, motif: R.echo })] },
  { name: "Électro breakée (bass)", style: "Électro", bpm: 130, tip: "Basse longue qui répond au kick, clap 2 et 4 en drag, charleys en doubles qui bégaient en fin de mesure",
    o: [...pat("kick", "x.........x.x..."), ...pat("bass", "......x.......x.", { vel: 80 }), ...pat("clap", "....x.......x...", { vel: 95, motif: R.drag }),
      ...pat("hh", "xxxxxxxxxxxx....", { vel: 45, acc: A.random }), ...pat("hh", "..............x.", { vel: 45, motif: R.stutter })] },
  { name: "Électro (cloche et claves)", style: "Électro", bpm: 122, tip: "Kick 1, 4e et 11e doubles, clap 2 et 4, cloche syncopée, claves 3-3-2, charleys en croches",
    o: [...pat("kick", "x..x......x....."), ...pat("clap", "....x.......x...", { vel: 95 }), ...pat("perc", "..x...x...x.x...", { vel: 50 }),
      ...pat("rim", "x..x..x.", { vel: 45 }), ...pat("hh", "x.x.x.x.x.x.x.x.", { vel: 50, acc: A.off })] },
  // --- Drum & bass (170-178)
  { name: "Two-step", style: "Drum & bass", bpm: 174, tip: "Kick sur le 1 et sur la 11e double, caisse claire 2 et 4, charleys en croches, ghost notes au rim",
    o: [{ v: "kick", len: 5, hits: 1 }, { v: "kick", len: 5, hits: 1, rot: 62.5 }, BACK("snare", 100), { v: "hh", len: 2, hits: 2, acc: A.off, vel: 55 },
      { v: "rim", len: 5, hits: 3, grid: 2, rot: 18.75, prob: 70, vel: 35 }] },
  { name: "Halftime DnB", style: "Drum & bass", bpm: 174, tip: "Caisse claire sur le temps 3 seulement, charleys en doubles accents psy",
    o: [{ v: "kick", len: 5, hits: 1 }, { v: "snare", len: 5, hits: 1, rot: 50, vel: 100 }, { v: "hh", len: 2, hits: 4, grid: 2, acc: A.psy, vel: 45 }, { v: "kick", len: 9, hits: 1, rot: 81.25, vel: 80 }] },
  { name: "Rollers", style: "Drum & bass", bpm: 174, tip: "Two-step, charleys en doubles à 85 % au hasard figé, ouvert sur la dernière double, caisse claire fantôme avant le 4",
    o: [...pat("kick", "x.........x....."), ...pat("snare", "....x.......x...", { vel: 100 }), ...pat("snare", "...........g....", { vel: 90 }),
      ...pat("hh", "xxxxxxxxxxxxxxxx", { vel: 45, acc: A.random, prob: 85 }), ...pat("oh", "...............x", { vel: 55 })] },
  { name: "Jungle (coupé)", style: "Drum & bass", bpm: 172, tip: "Kick et caisse claire hachés façon break coupé, fantômes, la 2e mesure décalée d'une double toutes les 2 ; ride en croches, crash toutes les 8 mesures",
    o: [...pat("kick", "x.........x..x..", { var: DV.shift, phrase: 0 }), ...pat("snare", "....x..g.g..x..g"), ...pat("ride", "x.x.x.x.x.x.x.x.", { vel: 45 }),
      ...pat("hh", "..x...x...x...x.", { vel: 40, prob: 80 }), { v: "crash", len: 12, hits: 1, vel: 70 }] },
  { name: "Neuro stepper", style: "Drum & bass", bpm: 174, tip: "Kick 1 et pas 11, caisse claire en flam 2 et 4, charleys en croches, tom en bégaiement et break toutes les 4 mesures",
    o: [...pat("kick", "x.........x.....", { var: DV.brk, phrase: 1 }), ...pat("snare", "....x.......x...", { vel: 100, motif: R.flam }), ...pat("hh", "x.x.x.x.x.x.x.x.", { vel: 50 }),
      ...pat("t2", "..............x.", { vel: 60, motif: R.stutter, prob: 75 })] },
  { name: "Liquid", style: "Drum & bass", bpm: 172, tip: "Two-step doux, charleys en doubles avec fantômes, ride à contretemps, shaker en triolets par moments",
    o: [...pat("kick", "x.........x.....", { vel: 85 }), ...pat("snare", "....x.......x...", { vel: 90 }), ...pat("hh", "x.gxx.gxx.gxx.gx", { vel: 55 }),
      ...pat("ride", "..x...x...x...x.", { vel: 40 }), { v: "shaker", len: 2, hits: 3, grid: 4, vel: 35, prob: 60 }] },
  // --- Dubstep (140)
  { name: "Dubstep demi-temps", style: "Dubstep", bpm: 140, tip: "Kick sur le 1, caisse claire sur le 3, charleys en triolets, tom au hasard",
    o: [{ v: "kick", len: 5, hits: 1 }, { v: "snare", len: 5, hits: 1, rot: 50, vel: 100 }, { v: "hh", len: 2, hits: 3, grid: 4, acc: A.first, vel: 50 },
      { v: "oh", len: 9, hits: 1, rot: 87.5, vel: 60 }, { v: "t2", len: 9, hits: 3, grid: 2, prob: 75, vel: 55 }] },
  { name: "Riddim triolets", style: "Dubstep", bpm: 140, tip: "Caisse claire en flam sur le 3, charleys en triolets de doubles",
    o: [{ v: "kick", len: 5, hits: 2, grid: 4 }, { v: "snare", len: 5, hits: 1, rot: 50, motif: R.flam, vel: 100 }, { v: "hh", len: 2, hits: 4, grid: 5, vel: 45 }] },
  { name: "Dubstep : kick qui avance", style: "Dubstep", bpm: 140, tip: "Kick sur le 1 et en drag avant le 3 de la 2e mesure, caisse claire sur le 3 avec fantôme avant, charleys en doubles fantômes",
    o: [...pat("kick", "x.........x.....x...............", { vel: 100 }), ...pat("snare", "........x.......", { vel: 100, motif: R.ghostBefore }),
      ...pat("hh", "x.g.x.g.x.g.x.g.", { vel: 50 }), ...pat("perc", "......x.......x.", { vel: 45, prob: 70 })] },
  // --- Hardcore, frenchcore, uptempo (160-210)
  { name: "Hardcore 4/4 + offbeat", style: "Hardcore", bpm: 175, tip: "Roulement de kick sur le dernier temps toutes les 2 mesures, clap à contretemps",
    o: [{ ...K4, var: DV.roll, phrase: 2 }, OFF("oh"), OFF("clap", 70)] },
  { name: "Frenchcore", style: "Hardcore", bpm: 195, tip: "Le dernier temps toutes les 2 mesures joue deux kicks, charleys sur les doubles faibles",
    o: [{ ...K4, var: DV.dense, phrase: 2 }, OFF("oh"), { v: "hh", len: 2, hits: 2, grid: 2, rot: 25, vel: 45 }, BACK("clap", 60)] },
  { name: "Gabber (kick roulé)", style: "Hardcore", bpm: 180, tip: "Kick 4/4, un kick en plus en roulement ×2 sur la dernière double toutes les mesures, charleys en doubles accentués, clap 2 et 4",
    o: [K4, ...pat("kick", "..............x.", { vel: 75, motif: R.ratchet2, prob: 70 }), ...pat("hh", "xxxxxxxxxxxxxxxx", { vel: 45, acc: A.off }), OFF("oh", 70), BACK("clap", 70)] },
  { name: "Industrial hardcore", style: "Hardcore", bpm: 170, tip: "Kick 4/4 qui casse toutes les 4 mesures, tom grave en drag, rim au hasard figé 7 sur 16, crash toutes les 8",
    o: [{ ...K4, var: DV.brk, phrase: 3 }, ...pat("t1", "......x.......x.", { vel: 70, motif: R.drag }), ...pat("rim", "x..x.x.x..x.x.x.", { vel: 45, acc: A.random, prob: 80 }),
      BACK("clap", 75), { v: "crash", len: 12, hits: 1, vel: 70 }] },
  { name: "Uptempo", style: "Hardcore", bpm: 200, tip: "Kick 4/4, deux kicks sur le dernier temps toutes les 2 mesures, charley ouvert à contretemps, clap en bégaiement en fin de phrase",
    o: [{ ...K4, var: DV.dense, phrase: 0 }, OFF("oh", 75), ...pat("clap", "....x.......x...", { vel: 70 }), { v: "clap", len: 9, hits: 1, rot: 93.75, motif: R.stutter, vel: 70 }] },
  // --- Free party : tribe, tekno, hardtek (165-185)
  { name: "Tribe (toms)", style: "Free party", bpm: 175, tip: "Trois toms en motifs euclidiens de 2 mesures et d'une mesure",
    o: [K4, { v: "t1", len: 9, hits: 5, grid: 2, vel: 80 }, { v: "t2", len: 9, hits: 3, grid: 2, rot: 25, vel: 75 }, { v: "t3", len: 5, hits: 3, grid: 2, rot: 50, prob: 85, vel: 70 },
      { v: "hh", len: 2, hits: 2, vel: 50 }, OFF("oh", 70)] },
  { name: "Tribe roulante (toms qui se répondent)", style: "Free party", bpm: 178, tip: "Basse K b b b, toms grave et aigu en question / réponse sur 2 mesures, charleys en doubles accents psy, cloche 5 sur 16",
    o: [K4, { v: "bass", len: 2, hits: 3, grid: 2, rot: 25, vel: 70 }, ...pat("t1", "...x..x.......x....x..x...x....."), ...pat("t3", "........x..x....x.......x...x.x.", { vel: 75 }),
      ...pat("hh", "xxxxxxxxxxxxxxxx", { vel: 50, acc: A.psy }), OFF("oh", 70), ...pat("perc", "x..x..x...x..x..", { vel: 45, prob: 85 })] },
  { name: "Tekno mentale", style: "Free party", bpm: 182, tip: "Charleys en doubles, ouvert à contretemps, rim 7 sur 16 à 80 %, toms qui bégaient en fin de phrase, break toutes les 8 mesures",
    o: [{ ...K4, var: DV.brk, phrase: 2 }, ...pat("hh", "xxxxxxxxxxxxxxxx", { vel: 50, acc: A.strong }), OFF("oh", 75), ...pat("rim", "x..x.x.x..x.x.x.", { vel: 50, prob: 80 }),
      ...pat("t2", "..............x.", { vel: 70, motif: R.stutter, var: DV.fill, phrase: 1 }), BACK("clap", 70)] },
  { name: "Hardtek", style: "Free party", bpm: 175, tip: "Basse longue à contretemps, charleys en doubles accents psy",
    o: [K4, OFF("bass", 85), BACK("clap"), { v: "hh", len: 2, hits: 4, grid: 2, acc: A.psy, vel: 55 }] },
  { name: "Hardtek roulante", style: "Free party", bpm: 178, tip: "Basse à contretemps doublée d'une double, clap 2 et 4 en flam, charleys en galop, crash toutes les 8",
    o: [K4, ...pat("bass", "..xx", { vel: 80 }), ...pat("clap", "....x.......x...", { vel: 90, motif: R.flam }), { v: "hh", len: 2, hits: 3, grid: 2, vel: 55 },
      OFF("oh", 70), { v: "crash", len: 12, hits: 1, vel: 70 }] },
  { name: "Acidcore", style: "Free party", bpm: 185, tip: "Kick 4/4 qui roule toutes les 4 mesures, charley ouvert à contretemps, rim en triolets, clap 2 et 4",
    o: [{ ...K4, var: DV.roll, phrase: 1 }, OFF("oh", 80), ...pat("rim", "......x.......x.", { vel: 50, motif: R.triplet }), BACK("clap", 75), ...pat("hh", "x.x.x.x.x.x.x.x.", { vel: 40 })] },
  // --- Montées et breaks
  { name: "Montée 8 mesures (caisse claire + clap)", style: "Montées et breaks", bpm: 138, tip: "Caisse claire et clap montent ensemble sur 8 mesures, en crescendo",
    o: [K4, { v: "snare", len: 5, hits: 4, motif: R.build, phrase: 2, vel: 100 }, { v: "clap", len: 5, hits: 4, motif: R.build, phrase: 2, vel: 60 }, OFF("oh")] },
  { name: "Montée 4 mesures (clap)", style: "Montées et breaks", bpm: 138, tip: "Le clap monte sur 4 mesures : noires, croches, doubles, triples",
    o: [K4, { v: "clap", len: 5, hits: 4, motif: R.build, phrase: 1, vel: 100 }, OFF("oh")] },
  { name: "Montée 16 mesures", style: "Montées et breaks", bpm: 138, tip: "Caisse claire sur 16 mesures (4 par palier), le kick passe en croches sur la fin de phrase",
    o: [{ ...K4, var: DV.dense, phrase: 3 }, { v: "snare", len: 5, hits: 4, motif: R.build, phrase: 3, vel: 100 }, OFF("oh", 60)] },
  { name: "Roulement de toms", style: "Montées et breaks", bpm: 138, tip: "Trois toms en roulements ×2 et ×3, fill toutes les 4 mesures",
    o: [K4, { v: "t1", len: 5, hits: 4, grid: 2, rot: 6.25, motif: R.ratchet2, var: DV.fill, phrase: 1, vel: 80 }, { v: "t2", len: 5, hits: 3, grid: 2, rot: 31.25, motif: R.ratchet3, vel: 70 },
      { v: "t3", len: 9, hits: 3, grid: 2, rot: 50, var: DV.fill, phrase: 1, vel: 75 }] },
  { name: "Roulement de toms en triolets", style: "Montées et breaks", bpm: 140, tip: "Toms en triolets qui descendent sur la dernière mesure de chaque phrase de 4",
    o: [K4, ...pat("t3", "........x.......", { vel: 75, motif: R.triplet, var: DV.dense, phrase: 1 }), ...pat("t2", "..........x.....", { vel: 75, motif: R.triplet }),
      ...pat("t1", "............x...", { vel: 80, motif: R.triplet }), OFF("oh", 60)] },
  { name: "Break toutes les 8 mesures", style: "Montées et breaks", bpm: 138, tip: "Le dernier temps de la 8e mesure : kick et charleys se taisent, la caisse claire roule, crash sur le 1",
    o: [{ v: "kick", len: 5, hits: 4, var: DV.brk, phrase: 2 }, { v: "snare", len: 5, hits: 2, rot: 25, var: DV.roll, phrase: 2, vel: 95 },
      { v: "hh", len: 5, hits: 4, grid: 2, rot: 12.5, var: DV.brk, phrase: 2, vel: 70 }, { v: "crash", len: 12, hits: 1, vel: 75 }] },
  { name: "Break + bégaiement", style: "Montées et breaks", bpm: 140, tip: "Le kick se tait sur le dernier temps toutes les 4 mesures, la caisse claire bégaie en triples croches à sa place",
    o: [{ ...K4, var: DV.brk, phrase: 1 }, BACK("clap", 80), { v: "snare", len: 11, hits: 1, rot: 93.75, motif: R.stutter, vel: 90 }, OFF("oh", 70)] },
];

// 30 nov. 2026 (demande d'Henrico : des fins de phrase plus riches) : la variation d'ensemble de chaque style, sur la
// dernière mesure de la phrase (4 ou 8 mesures). Choix tirés des compétences de composition électro : roulement
// accéléré et montée en trance, kick qui saute en psy et en techno hypnotique, stutter en hard techno et en
// uptempo, toms en breakbeat, big beat et tribe, triolets en drum & bass et en dubstep, roulements de kick en
// hardcore, frenchcore, gabber et hardtek. Les préréglages « Montées et breaks » gardent leurs orbites seules.
const ENS_STYLE: Record<string, [number, number]> = {
  "Trance 4/4": [EV.rollAccel, 3], "Trance + montée de caisse claire": [EV.breathe, 3], "Trance roulante (shaker en doubles)": [EV.roll2, 2],
  "Tech trance": [EV.stutterAcc, 3], "Hard trance (galop)": [EV.brRoll2, 3], "Trance : break et crash": [EV.brRoll1, 3],
  "Psytrance roulante": [EV.noKick, 3], "Psy : break et roulement": [EV.brTri, 3], "Full-on (bégaiement)": [EV.stutter, 2],
  "Psy progressive (offbeat)": [EV.breathe, 2], "Dark psy (triolets)": [EV.tomsTri, 3], "Goa (percussions euclidiennes)": [EV.poly3, 3],
  "Techno hypnotique": [EV.noKick, 3], "Techno + montée 4 mesures": [EV.stutterAcc, 2], "Hard techno": [EV.kickRollBar, 3],
  "Techno roulante (rumble)": [EV.gate, 2], "Techno groovy (minimale)": [EV.off, 3], "Techno industrielle": [EV.ratchet, 2],
  "Breakbeat funky": [EV.rockFill, 2], "Breakbeat syncopé (2 mesures)": [EV.reverse, 2], "Nu skool breaks": [EV.rollTri, 2],
  "Breaks + roulement": [EV.brToms, 3], "Breakbeat rave": [EV.stutterAcc, 3],
  "Big beat lourd": [EV.tomsDown, 2], "Big beat roulé": [EV.rollBar, 3], "Big beat breaké (toms)": [EV.tomsUp, 2], "Big beat shuffle": [EV.shuffle, 2],
  "Électro 808": [EV.tomsDown, 2], "Électro syncopée (2 mesures)": [EV.ratchet, 2], "Électro breakée (bass)": [EV.half, 3], "Électro (cloche et claves)": [EV.hatsOnly, 3],
  "Two-step": [EV.tomsTri, 3], "Halftime DnB": [EV.stutterAcc, 3], Rollers: [EV.ratchet, 2], "Jungle (coupé)": [EV.stutter, 2],
  "Neuro stepper": [EV.brRoll2, 3], Liquid: [EV.roll2, 3],
  "Dubstep demi-temps": [EV.brTri, 3], "Riddim triolets": [EV.stutterAcc, 2], "Dubstep : kick qui avance": [EV.kickRoll, 2],
  "Hardcore 4/4 + offbeat": [EV.kickRollBar, 3], Frenchcore: [EV.brKick, 3], "Gabber (kick roulé)": [EV.kickRoll, 2],
  "Industrial hardcore": [EV.gate, 2], Uptempo: [EV.stutterAcc, 3],
  "Tribe (toms)": [EV.tomsUp, 2], "Tribe roulante (toms qui se répondent)": [EV.tomsTri, 3], "Tekno mentale": [EV.noKick, 3],
  Hardtek: [EV.kickRoll, 3], "Hardtek roulante": [EV.brRoll1, 2], Acidcore: [EV.ratchet, 2],
};
/** 1er déc. 2026 (demande d'Henrico : « la caisse toutes les deux mesures fait tac-tac en dernière note ») : fins de phrase
    par son, dans le style (compétence « Mélodies et rythmes électro » : relances, roulements, trous, triolets). */
const DRUM_FINS: Record<string, Record<string, Partial<PO>>> = {
  "Trance 4/4": { clap: FIN(8, FG.double) },
  "Trance roulante (shaker en doubles)": { clap: FIN(4, FG.pickup) },
  "Psytrance roulante": { kick: FIN(8, FG.drop), clap: FIN(4, FG.double) },
  "Psy progressive (offbeat)": { clap: FIN(8, FG.triplet) },
  "Techno hypnotique": { clap: FIN(4, FG.double) },
  "Hard techno": { clap: FIN(4, FG.triplet) },
  "Techno groovy (minimale)": { rim: FIN(2, FG.pickup) },
  "Breakbeat funky": { snare: FIN(2, FG.pickup) },
  "Nu skool breaks": { snare: FIN(4, FG.roll) },
  "Électro 808": { clap: FIN(4, FG.double) },
  "Two-step": { snare: FIN(4, FG.roll) },
  "Rollers": { snare: FIN(8, FG.rollAcc) },
  "Dubstep demi-temps": { snare: FIN(4, FG.rollTri) },
  "Hardcore 4/4 + offbeat": { kick: FIN(4, FG.rollAcc) },
  "Tribe (toms)": { t1: FIN(4, FG.rollTri) },
  "Hardtek": { clap: FIN(4, FG.double) },
};
for (const p of DRUM_PRESETS) {
  const f = DRUM_FINS[p.name];
  if (f) p.o = p.o.map((o) => (typeof o.v === "string" && f[o.v] && (o.hits ?? 0) > 0 ? { ...o, ...f[o.v] } : o));
  const e = ENS_STYLE[p.name];
  if (e) p.g = { ...(p.g ?? {}), orbiensvar: e[0], orbiensphr: e[1] };
}

/** Les rôles de sons d'une batterie (d'après les noms et les sortes de pads). */
export function resolveRoles(padNames: string[], padKinds: string[]): Record<string, number> {
  const r: Record<string, number> = {};
  const idx = (pred: (i: number) => boolean) => padNames.findIndex((_, i) => pred(i));
  const kinds = (k: string) => padKinds.map((x, i) => (x === k ? i : -1)).filter((i) => i >= 0);
  const kicks = kinds("kick");
  r.kick = kicks[0] ?? 0;
  const bassName = idx((i) => /basse|bass|808|sub/i.test(padNames[i]));
  r.bass = bassName >= 0 ? bassName : kicks[1] ?? -1;
  r.snare = kinds("snare")[0] ?? -1;
  r.clap = kinds("clap")[0] ?? -1;
  r.rim = kinds("rim")[0] ?? -1;
  r.hh = kinds("hatClosed")[0] ?? -1;
  const crash = idx((i) => /crash|cymb/i.test(padNames[i])), ride = idx((i) => /ride/i.test(padNames[i]));
  const opens = kinds("hatOpen").filter((i) => i !== crash && i !== ride);
  r.oh = opens[0] ?? -1;
  r.crash = crash >= 0 ? crash : opens[1] ?? -1;
  r.ride = ride >= 0 ? ride : opens[2] ?? -1;
  const toms = kinds("tom");
  r.t1 = toms[0] ?? -1; r.t2 = toms[1] ?? toms[0] ?? -1; r.t3 = toms[2] ?? toms[0] ?? -1;
  // 29 nov. 2026 : percussion (cloche, tambour FM, percussion) et shaker (shaker, maracas, sinon le charley fermé)
  r.perc = kinds("cowbell")[0] ?? kinds("fm")[0] ?? idx((i) => /perc|conga|bongo/i.test(padNames[i]));
  const shk = idx((i) => /shaker|maracas|tambourin/i.test(padNames[i]));
  r.shaker = shk >= 0 ? shk : r.hh;
  if (r.snare < 0) r.snare = r.clap; if (r.clap < 0) r.clap = r.snare; if (r.rim < 0) r.rim = r.snare;
  return r;
}

/** Hasard guidé : motifs, grilles et cellules par style. */
export const STYLES = ["Trance", "Psytrance", "Techno", "Breakbeat", "Big beat", "Électro", "Drum & bass", "Dubstep", "Hardcore", "Free party", "Libre"];
export const STYLE_MEL: Record<string, { motifs: number[]; grid: number; scales: number[]; lens: number[]; hits: number[]; steps?: number[] }> = {
  Trance: { motifs: [M.arp135, M.arp1358, M.arp135853, M.pedalUp, M.upDown, M.answer, M.arp158, M.up, M.seqUp, M.cascade, M.spiral, M.pedalTop, M.stepsUp, M.seqDown],
    grid: 2, scales: [1, 2], lens: [2, 3, 5, 9], hits: [1, 2, 3, 4, 3, 6], steps: [0, 0, 1, 1, 0, 2] },
  Psytrance: { motifs: [M.psy, M.accPsy, M.walk, M.pedalUp, M.octave, M.random, M.goa, M.seqUp, M.stepsUp, M.converge, M.pedalTop, M.spiral],
    grid: 2, scales: [7, 4], lens: [2, 2, 5, 9], hits: [3, 4, 5, 7, 3], steps: [0, 0, 0, 1] },
  Techno: { motifs: [M.techno, M.fixed, M.walk, M.upDown, M.gate, M.fixed], grid: 2, scales: [1, 3, 9], lens: [4, 6, 5, 3, 2], hits: [3, 4, 5, 7, 2] },
  Breakbeat: { motifs: [M.octave, M.fixed, M.neighbor, M.stepsUp, M.techno, M.acid], grid: 2, scales: [1, 3, 9], lens: [5, 9, 2], hits: [3, 4, 5], steps: [0, 0, 2] },
  "Big beat": { motifs: [M.acid, M.octave, M.fixed, M.stepsDown, M.neighbor], grid: 1, scales: [9, 10, 1], lens: [5, 9], hits: [2, 3, 4, 5], steps: [0, 0, 2, 3] },
  Électro: { motifs: [M.octave, M.fixed, M.acid, M.seqUp, M.techno, M.stepsUp], grid: 2, scales: [1, 4, 9], lens: [5, 9, 2], hits: [3, 4, 5, 6], steps: [0, 0, 1, 3] },
  "Drum & bass": { motifs: [M.arp135853, M.down, M.upDown, M.fixed, M.neighbor, M.seqDown, M.stepsDown], grid: 2, scales: [1, 3], lens: [2, 5, 9], hits: [2, 3, 4, 5] },
  Dubstep: { motifs: [M.trill, M.octave, M.fixed, M.neighbor], grid: 4, scales: [4, 1], lens: [5, 9], hits: [2, 3, 5] },
  Hardcore: { motifs: [M.answer, M.up, M.arp1358, M.pedalUp, M.down, M.seqUp, M.cascade, M.pedalTop], grid: 1, scales: [2, 1], lens: [2, 5, 9], hits: [1, 2, 4, 6], steps: [0, 0, 1] },
  "Free party": { motifs: [M.acid, M.octave, M.psy, M.random, M.walk, M.stepsUp, M.converge], grid: 2, scales: [4, 1, 7], lens: [2, 5], hits: [1, 3, 5, 7, 11] },
  Libre: { motifs: Array.from({ length: 34 }, (_, i) => i), grid: 2, scales: [1, 2, 3, 4, 7, 9], lens: [2, 3, 4, 5, 6, 9], hits: [1, 2, 3, 4, 5, 6, 7], steps: [0, 0, 1, 2, 3] },
};
/** Hasard guidé des batteries : motifs rythmiques et variations qui vont bien dans chaque style. */
/** 29 nov. 2026 (retour d'Henrico) : accents de volume selon le style et le son — posés sur les orbites denses (au moins
    des croches) d'un son qui n'a qu'une orbite dans le rythme et dont le préréglage ne donne pas d'accents. Le premier
    de chaque liste pour un préréglage (toujours pareil), au hasard pour « Nouveau ». */
export const STYLE_ACC: Record<string, Partial<Record<string, number[]>>> = {
  Trance: { hh: [A.trance, A.trance, A.swing16], shaker: [A.shaker], perc: [A.swing16], ride: [A.swing16] },
  Psytrance: { hh: [A.psy, A.goa], shaker: [A.goa], perc: [A.gallop, A.goa], ride: [A.goa] },
  Techno: { hh: [A.swing16, A.house], shaker: [A.shaker], perc: [A.human], rim: [A.ghost], ride: [A.swing16] },
  Breakbeat: { hh: [A.swing16, A.backbeat], shaker: [A.shaker], snare: [A.ghost], perc: [A.human] },
  "Big beat": { hh: [A.swing16, A.backbeat], shaker: [A.shaker], snare: [A.ghost] },
  Électro: { hh: [A.swing16, A.backbeat], perc: [A.human] },
  "Drum & bass": { hh: [A.swing16, A.ghost], shaker: [A.shaker], snare: [A.ghost], ride: [A.swing16] },
  Dubstep: { hh: [A.beatCresc, A.human], perc: [A.human] },
  Hardcore: { hh: [A.house, A.swing16], perc: [A.gallop] },
  "Free party": { hh: [A.tribe, A.gallop], shaker: [A.goa], perc: [A.tribe], t1: [A.tribe], t2: [A.tribe], t3: [A.tribe] },
  Libre: { hh: [A.shaker, A.goa, A.trance, A.swing16, A.human], shaker: [A.shaker, A.goa], perc: [A.human, A.tribe] },
};
/** Accent conseillé pour une orbite d'un rythme (undefined : on n'y touche pas). */
export function roleAccent(style: string, list: PO[], o: PO, random = false): number | undefined {
  if (o.acc !== undefined || typeof o.v !== "string") return undefined;
  const choices = STYLE_ACC[style]?.[o.v];
  if (!choices || choices.length === 0) return undefined;
  if (list.filter((x) => x.v === o.v).length > 1) return undefined; // accents déjà écrits par plusieurs orbites (o / x / g)
  const lq = [0.25, 0.5, 1, 2, 3, 4, 5, 6, 7, 8, 12, 16, 32, 64][o.len ?? 2] ?? 1;
  if ((o.hits ?? 0) / lq < 2) return undefined; // moins dense que des croches : rien à accentuer
  return random ? choices[Math.floor(Math.random() * choices.length)] : choices[0];
}

export const STYLE_DRUM: Record<string, { rm: number[]; vars: number[] }> = {
  Trance: { rm: [R.ratchet2, R.echo, R.flam], vars: [DV.roll, DV.brk, DV.fill] },
  Psytrance: { rm: [R.stutter, R.ratchet3, R.echo, R.triplet], vars: [DV.brk, DV.roll, DV.shift] },
  Techno: { rm: [R.ghostBefore, R.echo, R.flam, R.ratchet2], vars: [DV.brk, DV.shift, DV.breath] },
  Breakbeat: { rm: [R.ghostBefore, R.drag, R.flam, R.echo], vars: [DV.roll, DV.brk, DV.fill] },
  "Big beat": { rm: [R.flam, R.drag, R.ghostBefore], vars: [DV.roll, DV.fill, DV.brk] },
  Électro: { rm: [R.echo, R.stutter, R.drag, R.ghostBefore], vars: [DV.shift, DV.brk, DV.fill] },
  "Drum & bass": { rm: [R.ghostBefore, R.drag, R.flam, R.stutter], vars: [DV.brk, DV.fill, DV.roll] },
  Dubstep: { rm: [R.flam, R.triplet, R.ghostBefore], vars: [DV.brk, DV.fill] },
  Hardcore: { rm: [R.ratchet2, R.stutter, R.drag], vars: [DV.roll, DV.dense, DV.brk] },
  "Free party": { rm: [R.stutter, R.triplet, R.ratchet3, R.flam], vars: [DV.brk, DV.fill, DV.roll] },
  Libre: { rm: [R.ratchet2, R.ratchet3, R.flam, R.echo, R.gallop, R.ghostBefore, R.drag, R.triplet, R.stutter], vars: [DV.fill, DV.dense, DV.shift, DV.roll, DV.brk] },
};
