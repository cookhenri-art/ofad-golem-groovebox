// Groovebox — OFAD — AGPL-3.0-or-later
// 29 nov. 2026 (retour d'Henrico) : cycle des quintes de l'Orbitorium mélodique — pour changer de tonalité en
// restant entre tons voisins. Anneau extérieur : les tonalités majeures (une altération de plus à chaque cran vers
// la droite) ; anneau intérieur : leurs relatives mineures (mêmes notes). La tonalité choisie est en jaune, ses
// tons voisins (une altération d'écart : dominante, sous-dominante et leurs relatifs) en clair. Toucher une case
// change la tonique et la gamme : les orbites suivent (leurs notes sont des degrés de la gamme). Boutons : quinte
// au-dessus, quinte en dessous, relatif (majeur ↔ mineur, mêmes notes), homonyme (même tonique). Le changement
// automatique (cycle des quintes, tous les N mesures) se règle dessous ; la tonalité qui joue est cerclée de vert.

import { useState } from "react";
import { Control } from "./SynthPanel";
import { PATH_SLOTS, fixedModeScale, foldKey, majorLike, otherModeScale, pathRoot } from "./orbiCore";
import type { ModuleDesc } from "../../engine/protocol";

const ROOTS = ["Do", "Do♯", "Ré", "Mi♭", "Mi", "Fa", "Fa♯", "Sol", "La♭", "La", "Si♭", "Si"];
/** Tonalités majeures dans l'ordre du cycle (de Do, une quinte au-dessus à chaque cran). */
const MAJ = [0, 7, 2, 9, 4, 11, 6, 1, 8, 3, 10, 5];
const MIN = MAJ.map((r) => (r + 9) % 12);
const MAJ_NAMES = ["Do", "Sol", "Ré", "La", "Mi", "Si", "Fa♯", "Ré♭", "La♭", "Mi♭", "Si♭", "Fa"];
const MIN_NAMES = ["La m", "Mi m", "Si m", "Fa♯ m", "Do♯ m", "Sol♯ m", "Mi♭ m", "Si♭ m", "Fa m", "Do m", "Sol m", "Ré m"];
const ARMURE = ["", "1♯", "2♯", "3♯", "4♯", "5♯", "6♯", "5♭", "4♭", "3♭", "2♭", "1♭"];

const fixedScale = fixedModeScale; // par tons, chromatique, gammes du monde : ni majeur ni mineur

/* 29 nov. 2026 (retour d'Henrico) : ordre manuel des tonalités (indépendant de la progression d'accords, qui continue dans chaque tonalité) — 5 cases ; une case se remplit en touchant une tonalité sur
   la roue, ou d'un coup par un parcours du cycle à partir de la case 1. Case : 1-12 majeures dans l'ordre du cycle,
   13-24 leurs relatives mineures. */
type PK = { maj: boolean; i: number };
const pkOf = (v: number): PK | null => (v >= 1 && v <= 12 ? { maj: true, i: v - 1 } : v >= 13 && v <= 24 ? { maj: false, i: v - 13 } : null);
const vOf = (k: PK) => (k.maj ? k.i + 1 : k.i + 13);
const pkName = (v: number) => { const k = pkOf(v); return k ? (k.maj ? MAJ_NAMES[k.i] : MIN_NAMES[k.i]) : "—"; };
const rel = (k: PK): PK => ({ maj: !k.maj, i: k.i });
const up = (k: PK): PK => ({ maj: k.maj, i: (k.i + 1) % 12 });
const down = (k: PK): PK => ({ maj: k.maj, i: (k.i + 11) % 12 });
const PATH_FILLS: { label: string; tip: string; make: (k: PK, n: number) => PK[] }[] = [
  { label: "Relatif + quinte", tip: "On passe au relatif, puis à la quinte, et on recommence : La m → Do → Mi m → Sol → Si m",
    make: (k, n) => { const r = [k]; for (let j = 1; j < n; ++j) r.push(j % 2 ? rel(r[j - 1]) : up(rel(r[j - 1]))); return r; } },
  { label: "Relatif + quarte", tip: "On passe au relatif, puis à la quarte (une quinte en dessous) : La m → Do → Ré m → Fa → Sol m",
    make: (k, n) => { const r = [k]; for (let j = 1; j < n; ++j) r.push(j % 2 ? rel(r[j - 1]) : down(rel(r[j - 1]))); return r; } },
  { label: "Quintes ♯", tip: "Une quinte au-dessus à chaque fois (un dièse de plus) : Do → Sol → Ré → La → Mi",
    make: (k, n) => { const r = [k]; for (let j = 1; j < n; ++j) r.push(up(r[j - 1])); return r; } },
  { label: "Quintes ♭", tip: "Une quinte en dessous à chaque fois (un bémol de plus) : Do → Fa → Si♭ → Mi♭ → La♭",
    make: (k, n) => { const r = [k]; for (let j = 1; j < n; ++j) r.push(down(r[j - 1])); return r; } },
  { label: "I · IV · V · I", tip: "Le tour classique : la tonalité, sa sous-dominante, sa dominante, retour (sur 4 cases)",
    make: (k) => [k, down(k), up(k), k] },
];

export function OrbiFifths({ channel, module: m, get, set, before, status, so, running }: {
  channel: number; module: ModuleDesc; get: (id: string) => number; set: (id: string, v: number) => void; before: () => void;
  status: number[]; so: number; running: boolean;
}) {
  const root = ((Math.round(get("omroot")) % 12) + 12) % 12, sc = Math.round(get("omscale"));
  const scaleNames = m.params.find((p) => p.id === "omscale")?.choices ?? [];
  const keyName = (r: number, s: number) => { const n = ROOTS[((r % 12) + 12) % 12]; return s === 0 ? `${n} majeur` : s === 1 ? `${n} mineur` : `${n} · ${scaleNames[s] ?? ""}`; };
  const place = (r: number, s: number): [boolean, number] => (majorLike(s) || fixedScale(s) ? [true, MAJ.indexOf(r)] : [false, MIN.indexOf(r)]);
  const [outer, idx] = place(root, sc);
  const near = (i: number) => [(idx + 11) % 12, idx, (idx + 1) % 12].includes(i);
  const move = Math.round(get("omkeymove"));
  const slots = Array.from({ length: PATH_SLOTS }, (_, j) => Math.round(get(`omkp${j + 1}`)));
  const pathOn = slots.some((v) => v >= 1 && v <= 24);
  const liveAdd = status[so + 41], liveSc = status[so + 42];
  const liveOk = (move > 0 || pathOn) && running && Number.isFinite(liveAdd) && Number.isFinite(liveSc);
  const live = liveOk ? place((((root + Math.round(liveAdd)) % 12) + 12) % 12, Math.round(liveSc)) : null;
  const liveName = live ? keyName(root + Math.round(liveAdd), Math.round(liveSc)) : "";
  // au centre : la tonique en grand, la gamme dessous (nom court)
  const mode = (s: number) => (s === 0 ? "majeur" : s === 1 ? "mineur" : (scaleNames[s] ?? "").replace(/\s*\(.*\)$/, ""));

  // ordre manuel des tonalités : cases remplies, case choisie (la roue la remplit), case qui joue
  const [sel, setSel] = useState<number | null>(null);
  const [fillN, setFillN] = useState(4);
  const fill = (k: number) => {
    const first = pkOf(slots[0]) ?? (majorLike(sc) || fixedScale(sc) ? { maj: true, i: MAJ.indexOf(root) } : { maj: false, i: MIN.indexOf(root) });
    const keys = PATH_FILLS[k].make(first, fillN);
    before();
    for (let j = 0; j < PATH_SLOTS; ++j) set(`omkp${j + 1}`, j < keys.length ? vOf(keys[j]) : 0);
    setSel(null);
  };
  const clearPath = () => { before(); for (let j = 0; j < PATH_SLOTS; ++j) set(`omkp${j + 1}`, 0); setSel(null); };
  const putSlot = (v: number) => { if (sel === null) return false; before(); set(`omkp${sel + 1}`, v); setSel(sel + 1 < PATH_SLOTS ? sel + 1 : null); return true; };
  const slotKey = (v: number) => { // tonalité d'une case, comme le moteur (décalage, gamme)
    const minor = v > 12;
    return { add: foldKey(pathRoot(v) - root), scale: fixedScale(sc) || majorLike(sc) === !minor ? sc : otherModeScale(sc) };
  };
  const choose = (r: number, s: number) => { before(); set("omroot", ((r % 12) + 12) % 12); set("omscale", s); };
  const pickMajor = (i: number) => { if (!putSlot(i + 1)) choose(MAJ[i], majorLike(sc) || fixedScale(sc) ? sc : otherModeScale(sc)); };
  const pickMinor = (i: number) => { if (!putSlot(i + 13)) choose(MIN[i], !majorLike(sc) && !fixedScale(sc) ? sc : fixedScale(sc) ? sc : otherModeScale(sc)); };
  const relative = () => { if (!fixedScale(sc)) choose(root + (majorLike(sc) ? 9 : 3), otherModeScale(sc)); };
  const parallel = () => { if (!fixedScale(sc)) choose(root, otherModeScale(sc)); };

  const C = 110, R0 = 104, R1 = 74, R2 = 46;
  const pt = (a: number, r: number) => `${(C + Math.cos(a) * r).toFixed(2)} ${(C + Math.sin(a) * r).toFixed(2)}`;
  const sector = (i: number, ro: number, ri: number) => {
    const a0 = ((i * 30 - 105) * Math.PI) / 180, a1 = ((i * 30 - 75) * Math.PI) / 180;
    return `M${pt(a0, ro)} A${ro} ${ro} 0 0 1 ${pt(a1, ro)} L${pt(a1, ri)} A${ri} ${ri} 0 0 0 ${pt(a0, ri)} Z`;
  };
  const at = (i: number, r: number) => { const a = ((i * 30 - 90) * Math.PI) / 180; return { x: C + Math.cos(a) * r, y: C + Math.sin(a) * r }; };
  const cls = (isOuter: boolean, i: number) => {
    const cur = outer === isOuter && i === idx;
    const isLive = live && live[0] === isOuter && live[1] === i;
    return `ofq-cell${cur ? " cur" : near(i) ? " near" : ""}${isLive ? " live" : ""}`;
  };

  return (
    <div className="ofq">
      <svg className="ofq-wheel" viewBox="0 0 220 220" role="group" aria-label="Cycle des quintes : choisir la tonalité">
        {MAJ.map((r, i) => {
          const p = at(i, 94), q = at(i, 80);
          return (
            <g key={`M${i}`} className={cls(true, i)} onClick={() => pickMajor(i)}>
              <title>{`${MAJ_NAMES[i]} majeur${ARMURE[i] ? ` (${ARMURE[i]})` : ""}${r === root && outer ? " — la tonalité choisie" : ""}`}</title>
              <path d={sector(i, R0, R1)} />
              <text x={p.x} y={p.y} className="ofq-maj">{MAJ_NAMES[i]}</text>
              <text x={q.x} y={q.y + 2} className="ofq-arm">{ARMURE[i]}</text>
            </g>
          );
        })}
        {MIN.map((_, i) => {
          const p = at(i, 60);
          return (
            <g key={`m${i}`} className={cls(false, i)} onClick={() => pickMinor(i)}>
              <title>{`${MIN_NAMES[i].replace(" m", "")} mineur — relatif de ${MAJ_NAMES[i]} majeur (mêmes notes)`}</title>
              <path d={sector(i, R1, R2)} />
              <text x={p.x} y={p.y} className="ofq-min">{MIN_NAMES[i]}</text>
            </g>
          );
        })}
        <circle cx={C} cy={C} r={R2 - 2} className="ofq-core" />
        <text x={C} y={live ? C - 14 : C - 6} className="ofq-key">{ROOTS[root]}</text>
        <text x={C} y={live ? C - 2 : C + 9} className="ofq-mode">{mode(sc)}</text>
        {live && <text x={C} y={C + 14} className="ofq-live"><title>{`En cours : ${liveName}`}</title>{`→ ${ROOTS[(((root + Math.round(liveAdd)) % 12) + 12) % 12]} ${mode(Math.round(liveSc))}`}</text>}
      </svg>
      <div className="ofq-side">
        <div className="ofq-btns">
          <button type="button" onClick={() => choose(root + 5, sc)} title="Une quinte en dessous (un bémol de plus) : la sous-dominante, un ton voisin">♭ Quinte en dessous</button>
          <button type="button" onClick={() => choose(root + 7, sc)} title="Une quinte au-dessus (un dièse de plus) : la dominante, un ton voisin">Quinte au-dessus ♯</button>
          <button type="button" onClick={relative} disabled={fixedScale(sc)} title="Relatif : majeur ↔ mineur avec les mêmes notes (Do majeur ↔ La mineur)">Relatif</button>
          <button type="button" onClick={parallel} disabled={fixedScale(sc)} title="Homonyme : même tonique, majeur ↔ mineur (Do majeur ↔ Do mineur)">Homonyme</button>
        </div>
        <div className="ofq-auto">
          <Control channel={channel} module={m} ctl={{ id: "omkeymove", k: "menu", label: "Changement de tonalité", tip: "La tonalité change toute seule, toutes les N mesures, en restant entre tons voisins : quintes montantes ou descendantes, relatif, homonyme, aller-retour à la dominante ou à la sous-dominante, tour I-IV-V, tons voisins au hasard (toujours le même pour une même graine), montée d'un ton ou d'un demi-ton. Les orbites suivent (leurs notes sont des degrés)",
            dimUnless: { all: [1, 2, 3, 4, 5].map((j) => ({ id: `omkp${j}`, eq: 0 })), msg: "l'ordre des tonalités ci-dessous joue : videz-le pour revenir au changement automatique" } }} />
          <Control channel={channel} module={m} ctl={{ id: "omkeyper", k: "menu", label: "Tous les", dimUnless: { any: [{ id: "omkeymove", in: [1, 2, 3, 4, 5, 6, 7, 8, 9, 10] }, ...[1, 2, 3, 4, 5].map((j) => ({ id: `omkp${j}`, in: Array.from({ length: 24 }, (_, x) => x + 1) }))], msg: "Choisissez un changement de tonalité ou remplissez l'ordre des tonalités" }, tip: "Durée de chaque tonalité" }} />
        </div>
        <div className="ofq-path">
          <div className="ofq-path-head">
            <b>Ordre des tonalités</b>
            <span>{sel !== null ? `Touchez une tonalité sur la roue pour la case ${sel + 1}` : pathOn ? "Les cases remplies jouent dans l'ordre, une tonalité tous les N mesures ; la progression d'accords continue dans chacune" : "Votre ordre à vous : touchez une case, puis une tonalité sur la roue (ou remplissez d'un coup à partir de la case 1)"}</span>
          </div>
          <div className="ofq-slots" role="group" aria-label="Ordre des tonalités">
            {slots.map((v, j) => {
              const k = slotKey(v), isLive = liveOk && v >= 1 && Math.round(liveAdd) === k.add && Math.round(liveSc) === k.scale;
              return (
                <button key={j} type="button" className={`ofq-slot${sel === j ? " sel" : ""}${v >= 1 ? " full" : ""}${isLive ? " live" : ""}`}
                  onClick={() => setSel(sel === j ? null : j)} onContextMenu={(e) => { e.preventDefault(); before(); set(`omkp${j + 1}`, 0); }}
                  title={`Case ${j + 1} : toucher, puis choisir une tonalité sur la roue (clic droit : vider la case)`}>
                  <i>{j + 1}</i><span>{pkName(v)}</span>
                </button>
              );
            })}
          </div>
          <div className="ofq-fill">
            <span className="ofq-fill-n" role="group" aria-label="Nombre de cases">
              {[2, 3, 4, 5].map((n) => <button key={n} type="button" className={fillN === n ? "on" : ""} onClick={() => setFillN(n)} title={`Remplir ${n} cases`}>{n}</button>)}
            </span>
            {PATH_FILLS.map((f, k) => <button key={f.label} type="button" onClick={() => fill(k)} title={f.tip}>{f.label}</button>)}
            <button type="button" className="ofq-clear" onClick={clearPath} disabled={!pathOn} title="Vider l'ordre des tonalités (retour au changement automatique)">Vider</button>
          </div>
        </div>
        <p className="ofq-hint">{`En clair : les tons voisins (une altération d'écart) — on passe de l'un à l'autre sans heurt.${live ? " Cerclée de vert : la tonalité qui joue." : ""}`}</p>
      </div>
    </div>
  );
}
