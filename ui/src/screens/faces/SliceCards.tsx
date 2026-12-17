// Groovebox — OFAD — AGPL-3.0-or-later
// 13 déc. 2026 (Henrico) : les CARTES DES DÉCOUPES dans l'Orbitorium des samplers (Cutsample, Poussière de Vinyle).
// Les orbites donnent le rythme et choisissent la découpe ; chaque découpe a sa carte (hauteur, début, fin, sens,
// vitesse, répétitions, chance, hasard, porte, effet, envois, effets de piste, groupe de coupure, cadenas), appliquée
// chaque fois qu'elle joue. « Nouveau tirage » retire au hasard les cartes non verrouillées et l'ordre des découpes.
// Inspiré des trancheurs d'échantillons de performance ; rien n'est copié (ni nom, ni écran, ni son).

import { useState } from "react";
import { actions, useStore } from "../../engine/store";
import { toNorm, toPlain } from "../../engine/params";
import type { ModuleDesc } from "../../engine/protocol";
import { paramAddress } from "../../controls/bindings";
import { translate } from "../../i18n";
import { Control, type Ctl } from "./SynthPanel";

const tr = (t: string) => (document.documentElement.lang === "en" ? translate(t) : t);
const zid = (z: number, name: string) => `z${z < 9 ? "0" : ""}${z + 1}_${name}`;
const N = 16;
type AimKey = "tune" | "speed" | "dir" | "ratchet" | "chance" | "rnd" | "dur" | "mode" | "fx" | "order";
/** Ce que « Nouveau tirage » change (17 déc. 2026) : par défaut, pas la chance, la durée, le mode ni les effets. */
const AIM_DEFAULT: Record<AimKey, boolean> = { tune: true, speed: true, dir: true, ratchet: true, chance: false, rnd: true, dur: false, mode: false, fx: false, order: true };
const AIM_LIST: [AimKey, string, string][] = [
  ["tune", "Hauteur", "Accord de la découpe et hauteur au hasard"], ["speed", "Vitesse", "×0,5, ×0,75, ×2, freinage"],
  ["dir", "Sens", "Sens à chaque coup et inversé"], ["ratchet", "Répétitions", "Répétitions dans le coup"],
  ["chance", "Chance", "Chance de jouer : peut faire des trous"], ["rnd", "Début au hasard", "Début déplacé au hasard"],
  ["dur", "Durée", "Durée de la note"], ["mode", "Mode", "Coup unique, porte ou boucle"],
  ["fx", "Effets", "Effet de la zone et effets de piste"], ["order", "Ordre", "Nouvel ordre pour « Hasard figé » et « Ordre mélangé »"],
];
/** Réglages de jeu de la carte (en plus des réglages de la zone) : actifs seulement l'Orbitorium allumé. */
const PLAY = new Set(["speed", "dir", "ratchet", "chance", "tuneRnd", "startRnd", "dur", "trackFx", "group"]);

/** Tirage pondéré : [valeur, poids][] */
function pick<T>(r: () => number, list: [T, number][]): T {
  const tot = list.reduce((a, [, w]) => a + w, 0);
  let x = r() * tot;
  for (const [v, w] of list) { if ((x -= w) <= 0) return v; }
  return list[list.length - 1][0];
}

export function SliceCards({ channel, module: m }: { channel: number; module: ModuleDesc }) {
  const values = useStore((s) => s.channels[channel]?.inst);
  const [sel, setSel] = useState(0);
  // 13 déc. 2026 (Henrico : « savoir laquelle est jouée ») : la découpe lancée en dernier (état du moteur, case 33)
  const status = useStore((s) => (s.focus === channel ? s.tick.inst : undefined)) ?? [];
  const running = (status[0] ?? 0) > 0.5;
  const nowSlice = status.length >= 35 && (status[33] ?? -1) >= 0 ? Math.round(status[33]) : -1;
  const idx = (id: string) => m.params.findIndex((p) => p.id === id);
  const has = (id: string) => idx(id) >= 0;
  const get = (id: string) => { const i = idx(id); return i < 0 || !values ? 0 : toPlain(m.params[i], values[i] ?? 0); };
  const set = (id: string, plain: number) => { const i = idx(id); if (i >= 0) actions.setParam(paramAddress(channel, "inst", 0, i), toNorm(m.params[i], plain)); };
  if (!has("z01_speed")) return null;

  // Nouveau tirage : hasard musical (hauteurs dans une gamme mineure, surtout la découpe telle quelle)
  // 17 déc. 2026 (Henrico : « choisir directement ce qui bouge ou pas… il y a des gros trous et des durées pas
  // normales ») : comme pour l'Orbitorium mélodique, on choisit ce que le tirage a le droit de changer. Par défaut,
  // ni la chance (les trous), ni la durée, ni le mode, ni les effets.
  const [aim, setAim] = useState<Record<AimKey, boolean>>(() => {
    try { const v = JSON.parse(localStorage.getItem("golem.slice.aim") ?? ""); if (v && typeof v === "object") return { ...AIM_DEFAULT, ...v }; } catch { /* rien */ }
    return AIM_DEFAULT;
  });
  const toggleAim = (k: AimKey) => { const v = { ...aim, [k]: !aim[k] }; setAim(v); try { localStorage.setItem("golem.slice.aim", JSON.stringify(v)); } catch { /* rien */ } };
  const reroll = () => {
    let seed = (Date.now() & 0x7fffffff) || 1;
    const r = () => { seed = (seed * 1103515245 + 12345) & 0x7fffffff; return seed / 0x7fffffff; };
    for (let z = 0; z < N; z++) {
      if (get(zid(z, "lock")) > 0.5) continue;
      if (aim.speed) set(zid(z, "speed"), pick(r, [[0, 70], [1, 8], [2, 5], [3, 12], [4, 5]]));
      if (aim.dir) { set(zid(z, "dir"), pick(r, [[0, 75], [1, 15], [2, 10]])); set(zid(z, "reverse"), r() < 0.1 ? 1 : 0); }
      if (aim.ratchet) set(zid(z, "ratchet"), pick(r, [[0, 65], [1, 18], [2, 9], [3, 8]]));
      if (aim.chance) set(zid(z, "chance"), pick(r, [[100, 70], [85, 12], [70, 10], [50, 8]]));
      if (aim.tune) { set(zid(z, "tune"), pick(r, [[0, 50], [-12, 8], [12, 6], [7, 8], [-5, 8], [3, 6], [5, 6], [10, 4], [-2, 4]])); set(zid(z, "tuneRnd"), pick(r, [[0, 85], [5, 10], [12, 5]])); }
      if (aim.rnd) set(zid(z, "startRnd"), pick(r, [[0, 70], [10, 15], [25, 15]]));
      if (aim.dur) set(zid(z, "dur"), pick(r, [[0, 55], [1, 10], [2, 10], [4, 10], [5, 10], [7, 5]]));
      if (aim.mode) set(zid(z, "mode"), pick(r, [[0, 60], [1, 20], [2, 20]]));
      if (aim.fx) {
        if (has(zid(z, "fx"))) { set(zid(z, "fx"), pick(r, [[0, 60], [1, 10], [2, 10], [3, 8], [4, 6], [5, 6]])); set(zid(z, "fxAmt"), 30 + Math.round(r() * 50)); }
        set(zid(z, "trackFx"), pick(r, [[0, 75], [1, 15], [2, 10]]));
      }
    }
    if (aim.order && has("orbislseed")) set("orbislseed", Math.floor(r() * 99) + 1);   // nouvel ordre pour « Hasard figé » et « Ordre mélangé »
  };

  // 17 déc. 2026 (Henrico : « un réglage commun… sans se taper les 16 ») : mode et durée pour les 16 découpes d'un coup
  const common = (f: string) => { const v = Array.from({ length: N }, (_, z) => Math.round(get(zid(z, f)))); return v.every((x) => x === v[0]) ? v[0] : -1; };
  const setAll = (f: string, v: number) => { for (let z = 0; z < N; z++) set(zid(z, f), v); };
  const choicesOf = (f: string) => m.params[idx(zid(0, f))]?.choices ?? [];
  const allSelect = (f: string, label: string, tip: string) => has(zid(0, f)) && (
    <label className="slice-all" title={tr(tip)}>
      <span>{tr(label)}</span>
      <select value={common(f)} onChange={(e) => { const v = Number(e.target.value); if (v >= 0) setAll(f, v); }}>
        {common(f) < 0 && <option value={-1}>{tr("(différents)")}</option>}
        {choicesOf(f).map((c, i) => <option key={i} value={i}>{tr(c)}</option>)}
      </select>
    </label>
  );

  // 13 déc. 2026 (Henrico : « pouvoir réinitialiser facilement chaque découpe… repartir des 16 à la suite ») :
  // remettre une carte d'origine, ou tout remettre en « classique » (16 découpes égales jouées à la suite, au tempo)
  const toDef = (id: string) => { const i = idx(id); if (i >= 0) actions.setParam(paramAddress(channel, "inst", 0, i), toNorm(m.params[i], m.params[i].def)); };
  const resetSlice = (z: number) => { const pre = zid(z, ""); for (const p of m.params) if (p.id.startsWith(pre)) toDef(p.id); };
  const LEN_OF_LOOP = [5, 3, 5, 9, 11, 12];   // cycle de l'orbite du centre pour 1/2, 1, 2, 4, 8 mesures (« Non » : 1 mesure)
  const classic = () => {
    for (let z = 0; z < N; z++) resetSlice(z);
    if (has("slicecnt")) set("slicecnt", 0);
    if (has("slicepage")) set("slicepage", 0);
    if (has("loopsync") && Math.round(get("loopsync")) === 0) set("loopsync", 2);
    const loop = has("loopsync") ? Math.round(get("loopsync")) || 2 : 0;
    for (const p of m.params) if (/^ob1[a-z]/.test(p.id)) toDef(p.id);   // l'orbite du centre d'origine (sans variations)
    // les anciens jeux de découpe des orbites (masqués : tout se règle sur la carte) reviennent à leur valeur d'origine
    for (const p of m.params) if (/^ob\d+sl(rev|spd|tune|rnd|gate|stut|fx|ofs|orn|efs|ern)$/.test(p.id)) toDef(p.id);
    set("orbion", 1); set("ob1pad", 0); set("ob1hits", 16); set("ob1len", LEN_OF_LOOP[loop]); set("ob1slmode", 1);
    for (let k = 2; k <= 16; k++) if (has(`ob${k}hits`) && get(`ob${k}hits`) > 0) set(`ob${k}mute`, 1);   // les autres orbites se taisent (rien n'est effacé)
  };

  // constellation : 16 découpes en anneau ; chaque étoile montre ses signes
  // 13 déc. 2026 (retour d'Henrico) : anneau plus grand, signes rangés À L'EXTÉRIEUR de chaque étoile (ils se
  // chevauchaient), hauteur arrondie (l'aller-retour normalisé donnait « -2.00001600000022 »)
  const W = 380, H = 300, cx = W / 2, cy = H / 2, R = 112, RY = 0.82;
  const stars = Array.from({ length: N }, (_, z) => {
    const a = -Math.PI / 2 + (z / N) * Math.PI * 2;
    const tune = Math.round(get(zid(z, "tune")) * 10) / 10, spd = Math.round(get(zid(z, "speed"))), rat = Math.round(get(zid(z, "ratchet")));
    const rev = get(zid(z, "reverse")) > 0.5 || Math.round(get(zid(z, "dir"))) > 0;
    const ch = get(zid(z, "chance")), lock = get(zid(z, "lock")) > 0.5, grp = Math.round(get(zid(z, "group")));
    const hue = tune > 0 ? 40 : tune < 0 ? 200 : spd === 3 ? 20 : spd === 4 || spd === 1 || spd === 2 ? 260 : 320;
    const ca = Math.cos(a), sa = Math.sin(a);
    const signs = [tune !== 0 ? (tune > 0 ? `+${tune}` : `${tune}`) : "", rev ? "↺" : "", grp > 0 ? `G${grp}` : "", lock ? "🔒" : ""].filter(Boolean).join(" ");
    return { z, x: cx + ca * R, y: cy + sa * R * RY, lx: cx + ca * (R + 30), ly: cy + sa * (R + 30) * RY + 4,
      anchor: (Math.abs(ca) < 0.3 ? "middle" : ca > 0 ? "start" : "end") as "middle" | "start" | "end", signs, rat, ch, hue };
  });
  const c = (name: string, label: string, k?: Ctl["k"], tip?: string): Ctl => ({ id: zid(sel, name), label, k, tip });
  // 17 déc. 2026 : rangées de cinq colonnes (une liste = deux) ; le mode de la zone à côté de la durée de la note
  const card: Ctl[] = [
    c("tune", "Accord"), c("start", "Début"), c("end", "Fin"), c("level", "Niveau"), c("pan", "Pan"),
    c("mode", "Mode de la zone", "menu", "Coup unique : la découpe joue jusqu'au bout. Porte : elle sonne tant que le pad est tenu (à l'orbite : la durée de la note). Boucle : elle tourne en boucle pendant ce temps"), c("dur", "Durée de la note", "menu", "Combien de temps la découpe sonne à chaque coup d'orbite. Auto : en coup unique, jusqu'au bout de la découpe ; en porte ou en boucle, jusqu'au coup suivant. Ou une valeur de note : 1/16, 1/8, 1/4… La fin suit le fondu de sortie de la zone"), c("chance", "Chance", undefined, "Chance que la découpe joue quand elle est appelée"),
    c("dir", "Sens à chaque coup", "menu", "Comme la zone, un coup sur deux à l'envers (alterné), ou au hasard figé"), c("speed", "Vitesse", "menu", "×0,5 et ×0,75 : plus lent et plus grave ; ×2 : plus rapide et plus aigu ; Freinage : la découpe ralentit jusqu'au coup suivant"), c("sendA", "Envoi A"),
    c("ratchet", "Répétitions", "menu", "La découpe est rejouée 2, 3 ou 4 fois dans le temps du coup"), c("reverse", "Inversé", "menu"), c("sendB", "Envoi B"),
    c("tuneRnd", "Hauteur hasard", undefined, "Plage de demi-tons tirée au sort à chaque coup (figée par la graine)"), c("startRnd", "Début hasard", undefined, "Le début est déplacé au hasard à chaque coup (figé par la graine)"), c("attack", "Fondu entrée"), c("release", "Fondu sortie"),
    c("fx", "Effet", "menu"), c("trackFx", "Effets de piste", "menu", "Oui : passe dans les effets de la piste ; Non : passe à côté ; Hasard figé : un coup sur deux environ"),
    c("group", "Groupe", "menu", "Les découpes d'un même groupe se coupent (comme charleys ouvert et fermé), en jeu indépendant"), c("lock", "Cadenas", "menu", "Verrouillée : « Nouveau tirage » ne la change pas"),
  ].filter((x) => has(x.id))
    // 13 déc. 2026 (Henrico) : le jeu de la carte n'agit que l'Orbitorium allumé ; éteint, la zone joue ses réglages d'échantillon
    .map((x) => (PLAY.has(x.id.slice(4)) && has("orbion") ? { ...x, dimUnless: { id: "orbion", in: [1], msg: "Orbitorium éteint" } } : x));

  return (
    <div className="slice-cards">
      <div className="slice-cards-head">
        <h4>{tr("Cartes des découpes")}</h4>
        <p>{tr("Les orbites donnent le rythme et choisissent la découpe ; chaque découpe joue avec sa carte. La carte, ce sont les réglages de la zone : les mêmes que dans l'onglet Échantillon.")}</p>
        <details className="slice-help">
          <summary>{tr("Comment ça marche")}</summary>
          <ol>
            <li>{tr("Pour commencer : « Classique : les 16 à la suite » rejoue l'échantillon dans l'ordre, au tempo. On part de là, puis on change l'ordre et les cartes.")}</li>
            <li>{tr("Les orbites (le dessin à gauche) donnent le rythme. Sans orbite, rien ne joue : choisissez un préréglage plus bas, ou réglez des coups sur une orbite.")}</li>
            <li>{tr("À chaque coup, l'orbite appelle une découpe : toujours la même (Fixe), la suivante (Suite), ou au hasard figé (même tirage à chaque tour).")}</li>
            <li>{tr("La découpe joue alors avec SA carte : hauteur, début et fin, sens, vitesse, répétitions, chance, porte, effet, envois A et B.")}</li>
            <li>{tr("Un seul endroit par réglage : Hauteur, Début, Fin, Niveau, Pan, Inversé, Fondus, Effet et Envois sont ceux de la zone (onglet Échantillon). Durée de la note, Vitesse, Répétitions, Chance, Hasard et Groupe s'ajoutent pour le jeu. L'orbite ne choisit que l'ordre.")}</li>
            <li>{tr("Jeu : « Indépendants » laisse sonner plusieurs découpes ensemble (échantillon musical). « Un à la fois » n'en laisse qu'une (échantillon rythmique) ; la Priorité dit laquelle garde la main.")}</li>
            <li>{tr("Durée de la note : combien de temps la découpe sonne à chaque coup. Auto : en coup unique jusqu'au bout, en porte ou en boucle jusqu'au coup suivant. Ou une valeur de note (1/16, 1/8, 1/4…).")}</li>
            <li>{tr("Groupe : les découpes d'un même groupe se coupent entre elles, comme un charley ouvert et un fermé.")}</li>
            <li>{tr("Nouveau tirage : redistribue au hasard, sur les cartes sans cadenas, seulement ce qui est allumé dans « Le tirage touche ». La Graine retrouve un ordre. « Réinitialiser la découpe » remet une seule carte d'origine.")}</li>
            <li>{tr("Pour les 16 découpes : le mode et la durée de la note se règlent d'un coup pour toutes.")}</li>
            <li>{tr("Une découpe n'est jamais vide : si son début passe après sa fin, ils sont remis dans l'ordre, et elle garde au moins 30 ms d'échantillon.")}</li>
          </ol>
          <p>{tr("Sur l'anneau : couleur chaude = plus aigu, froide = plus grave ; cercles autour = répétitions ; étoile pâle = peu de chance de jouer ; ↺ = à l'envers ; G = groupe ; 🔒 = cadenas.")}</p>
        </details>
        <div className="slice-cards-global">
          {has("choke") && <Control channel={channel} module={m} ctl={{ id: "choke", k: "menu", label: "Jeu", tip: "Indépendants (poly) : plusieurs découpes ensemble, pour un échantillon musical. Un à la fois (mono) : une seule découpe à la fois, pour un échantillon rythmique" }} />}
          {has("slprio") && <Control channel={channel} module={m} ctl={{ id: "slprio", k: "menu", label: "Priorité", dimUnless: { id: "choke", in: [1], msg: "Jeu : un à la fois" }, tip: "En jeu « un à la fois » : la dernière jouée coupe la précédente ; la première jouée finit avant qu'une autre joue ; ou la découpe au numéro le plus bas (ou le plus haut) garde la main" }} />}
          {has("orbislseed") && <Control channel={channel} module={m} ctl={{ id: "orbislseed", k: "small", label: "Graine" }} />}
          {has("loopsync") && <Control channel={channel} module={m} ctl={{ id: "loopsync", k: "menu", label: "Boucle au tempo", tip: "Tout l'échantillon dure le nombre de mesures choisi : avec une boucle d'une mesure, chaque découpe dure une double croche juste. Non : l'échantillon garde sa vitesse" }} />}
          {has("ob1slmode") && <Control channel={channel} module={m} ctl={{ id: "ob1slmode", k: "menu", label: "Ordre (orbite du centre)", tip: "Fixe : toujours la même découpe. Suite : 1, 2, 3… 16 dans l'ordre. Hasard figé : au hasard, le même à chaque tour. Ordre mélangé : les 16, une fois chacune, dans un ordre tiré au sort" }} />}
          <button type="button" className="slice-classic" onClick={classic} title={tr("Remet les 16 découpes d'origine (égales, sans effet), l'orbite du centre en 16 coups à la suite sur la boucle, et fait taire les autres orbites. Annulable avec ↶")}>{tr("Classique : les 16 à la suite")}</button>
          <button type="button" className="slice-reroll" onClick={reroll} title={tr("Retire au hasard ce qui est allumé ci-dessous, sur les cartes sans cadenas")}>{tr("Nouveau tirage")}</button>
        </div>
        <div className="orbi-aim slice-aim">
          <span className="orbi-ens-tag" title={tr("Ce que Nouveau tirage a le droit de changer ; le reste ne bouge pas")}>{tr("Le tirage touche")}</span>
          {AIM_LIST.map(([k, label, tip]) => <button type="button" key={k} className={aim[k] ? "on" : ""} aria-pressed={aim[k]} onClick={() => toggleAim(k)} title={tr(tip)}>{tr(label)}</button>)}
        </div>
        <div className="slice-all-row">
          <span className="orbi-ens-tag">{tr("Pour les 16 découpes")}</span>
          {allSelect("mode", "Mode", "Coup unique, porte ou boucle pour les 16 découpes d'un coup")}
          {allSelect("dur", "Durée de la note", "La même durée pour les 16 découpes d'un coup (Auto : coup unique jusqu'au bout, porte et boucle jusqu'au coup suivant)")}
        </div>
      </div>
      <div className="slice-cards-body">
        <svg className="slice-constellation" viewBox={`0 0 ${W} ${H}`} role="listbox" aria-label={tr("Découpes")}>
          <ellipse cx={cx} cy={cy} rx={R} ry={R * RY} className="slice-ring" />
          {stars.map((s) => (
            <g key={s.z} className={"slice-star" + (s.z === sel ? " on" : "") + (s.z === nowSlice ? " now" : "")} role="option" aria-selected={s.z === sel} tabIndex={0}
               onClick={() => setSel(s.z)} onKeyDown={(e) => { if (e.key === "Enter" || e.key === " ") setSel(s.z); }}>
              <circle cx={s.x} cy={s.y} r={12} style={{ fill: `oklch(0.42 0.14 ${s.hue} / ${0.35 + 0.65 * (s.ch / 100)})` }} />
              {s.rat > 0 && Array.from({ length: s.rat }, (_, i) => <circle key={i} cx={s.x} cy={s.y} r={14.5 + i * 2.5} className="slice-rat" />)}
              <text x={s.x} y={s.y + 4} textAnchor="middle" className="slice-num">{s.z + 1}</text>
              {s.signs && <text x={s.lx} y={s.ly} textAnchor={s.anchor} className="slice-sign">{s.signs}</text>}
            </g>
          ))}
          <text x={cx} y={cy - 2} textAnchor="middle" className="slice-center">{tr("Découpe")} {sel + 1}</text>
          <text x={cx} y={cy + 14} textAnchor="middle" className="slice-center-sub">{tr("touchez une étoile")}</text>
          <text x={cx} y={cy + 34} textAnchor="middle" className="slice-center-now">{nowSlice >= 0 ? `${tr("Joue")} : ${nowSlice + 1}` : running ? "" : tr("Lancez la lecture")}</text>
        </svg>
        <div className="slice-card-bar">
          <span>{tr("Carte de la découpe")} {sel + 1}</span>
          <button type="button" className="slice-reset" onClick={() => resetSlice(sel)} title={tr("Remet cette découpe comme à l'origine : sa place dans l'échantillon, sa hauteur, son niveau, sans effet ni hasard")}>{tr("Réinitialiser la découpe")} {sel + 1}</button>
        </div>
        {has("orbion") && get("orbion") < 0.5 && <p className="slice-off">{tr("Orbitorium éteint : les zones jouent leurs réglages d'échantillon. Durée, Vitesse, Répétitions, Chance, Hasard et Groupe agissent quand il est allumé.")}</p>}
        <div className="slice-card">
          {/* chaque réglage dans sa case : les listes prennent deux colonnes (la case enveloppe la zone du menu, qui
              n'était pas l'enfant direct de la grille : les listes débordaient sur les boutons voisins) */}
          {card.map((x) => <div key={x.id} className={x.k === "menu" ? "slice-cell slice-cell--menu" : "slice-cell"}><Control channel={channel} module={m} ctl={x} /></div>)}
        </div>
      </div>
    </div>
  );
}
