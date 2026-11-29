// Groovebox — OFAD — AGPL-3.0-or-later
// Mycélium (28 nov. 2026) : l'écran vivant (le réseau : l'étincelle, les trois chambres qui battent au rythme de
// leur temps et brillent de leur énergie, les filaments de réinjection, les spores qui voyagent, la FM entre
// chambres), les 16 gestes avec leur valeur réelle (ORB compris), l'écran des liens d'un geste et la page ORB
// (pavé fixe à gauche, onglets à droite, un geste dans chaque coin). Tout est lu dans l'état de l'instrument.

import { useEffect, useRef, useState } from "react";
import { actions, hasNative, useStore } from "../../engine/store";
import type { ModuleDesc } from "../../engine/protocol";
import { FolderBrowser } from "../../controls/FolderBrowser";
import { Control, type Ctl } from "./SynthPanel";
import { MYC, useInst, useStatus } from "./mycShared";

export { MYC };
const GESTE_COLORS = [MYC.orange, MYC.magenta, MYC.cyan, MYC.acid, MYC.violet];

/* ---------- les 16 gestes ---------- */

/** Les 16 gestes : chacun bouge plusieurs réglages à la fois ; la jauge montre sa valeur réelle (ORB compris). */
export function MycGestes({ channel, module: m }: { channel: number; module: ModuleDesc }) {
  const status = useStatus(channel);
  return (
    <div className="myc-gestes">
      {Array.from({ length: 16 }, (_, g) => {
        const id = `g${g + 1}`;
        const eff = Math.max(0, Math.min(1, status[16 + g] ?? 0));
        const col = GESTE_COLORS[g % GESTE_COLORS.length];
        return (
          <div key={id} className="myc-geste" style={{ "--gc": col } as React.CSSProperties}>
            <Control channel={channel} module={m} ctl={{ id, k: "big" }} />
            <div className="myc-geste-bar" title="Valeur réelle du geste (bouton + part de l'ORB)"><i style={{ width: `${eff * 100}%` }} /></div>
          </div>
        );
      })}
    </div>
  );
}

/* ---------- les liens d'un geste ---------- */

const KIND_TEXT = ["Ensemble : suit le geste", "Conservation : va à l'inverse", "Seuil : bouge au-delà du point", "Cycle : repart du début"];

/** Les quatre liens du geste choisi, dessinés : comment chaque réglage répond quand on tourne le geste. */
export function MycLinks({ channel, module: m, geste }: { channel: number; module: ModuleDesc; geste: string }) {
  const { get, choice } = useInst(channel, m);
  const status = useStatus(channel);
  const g = Math.max(1, Math.min(16, Number(geste) || 1));
  const cv = useRef<HTMLCanvasElement>(null);
  const links = [1, 2, 3, 4].map((l) => ({
    dst: Math.round(get(`g${g}l${l}dst`)), name: choice(`g${g}l${l}dst`), kind: Math.round(get(`g${g}l${l}kind`)),
    amt: get(`g${g}l${l}amt`) / 100, th: get(`g${g}l${l}th`) / 100,
  }));
  const value = (k: number, amt: number, th: number, x: number) => {
    switch (k) {
      case 1: return -amt * x;
      case 2: return th >= 1 ? 0 : amt * Math.max(0, (x - th) / (1 - th));
      case 3: { const c = x * (1 + 7 * th); return amt * (c - Math.floor(c)) * (x < 1 ? 1 : 0); }
      default: return amt * x;
    }
  };
  const now = Math.max(0, Math.min(1, status[15 + g] ?? get(`g${g}`) / 100));
  useEffect(() => {
    const c = cv.current, ctx = c?.getContext("2d");
    if (!c || !ctx) return;
    const W = c.width, H = c.height;
    ctx.fillStyle = MYC.deep; ctx.fillRect(0, 0, W, H);
    ctx.strokeStyle = "rgba(244,236,255,0.15)"; ctx.lineWidth = 1;
    ctx.beginPath(); ctx.moveTo(0, H / 2); ctx.lineTo(W, H / 2); ctx.stroke();
    links.forEach((L, i) => {
      if (L.dst === 0) return;
      ctx.strokeStyle = GESTE_COLORS[(i + 1) % GESTE_COLORS.length]; ctx.lineWidth = 2;
      ctx.beginPath();
      for (let k = 0; k <= 100; ++k) { const x = k / 100, y = H / 2 - value(L.kind, L.amt, L.th, x) * (H / 2 - 6); if (k === 0) ctx.moveTo(x * W, y); else ctx.lineTo(x * W, y); }
      ctx.stroke();
    });
    ctx.strokeStyle = "#ffffff"; ctx.setLineDash([4, 4]);
    ctx.beginPath(); ctx.moveTo(now * W, 0); ctx.lineTo(now * W, H); ctx.stroke(); ctx.setLineDash([]);
  });
  return (
    <div className="myc-links">
      <canvas ref={cv} width={420} height={120} className="myc-links-cv" aria-label="Réponse des quatre liens du geste" />
      <ul className="myc-links-legend">
        {links.map((L, i) => (
          <li key={i} style={{ color: GESTE_COLORS[(i + 1) % GESTE_COLORS.length] }}>
            <b>{i + 1}</b> {L.dst === 0 ? "— (aucune cible)" : `${L.name} · ${KIND_TEXT[L.kind] ?? ""}`}
          </li>
        ))}
      </ul>
    </div>
  );
}

/* ---------- l'ORB : un geste dans chaque coin ---------- */

const CORNER_IDS = ["ka", "kb", "kc", "kd"];
const CORNER_COLORS = [MYC.orange, MYC.cyan, MYC.magenta, MYC.acid];

/** Le pavé de l'ORB : le point (au doigt ou en orbite) pousse les gestes des quatre coins. */
export function MycOrb({ channel, module: m, compact = false }: { channel: number; module: ModuleDesc; compact?: boolean }) {
  const { get, set, choice } = useInst(channel, m);
  const status = useStatus(channel);
  const cv = useRef<HTMLCanvasElement>(null);
  const trail = useRef<[number, number][]>([]);
  const dragging = useRef(false);
  const px = status[0] ?? get("morphx") / 100, py = status[1] ?? get("morphy") / 100;
  const ox = status[2] ?? px, oy = status[3] ?? py, qx = status[4] ?? 0, qy = status[5] ?? 0;
  const morphOn = get("morphon") > 0.5, orbitOn = get("orbon") > 0.5;
  const w = [status[11] ?? 0.25, status[12] ?? 0.25, status[13] ?? 0.25, status[14] ?? 0.25];
  useEffect(() => {
    const c = cv.current, g = c?.getContext("2d");
    if (!c || !g) return;
    const W = c.width, H = c.height;
    g.fillStyle = MYC.deep; g.fillRect(0, 0, W, H);
    ([[0, 0], [W, 0], [0, H], [W, H]] as [number, number][]).forEach(([x, y], i) => {
      const r = g.createRadialGradient(x, y, 0, x, y, W * 0.85);
      const a = morphOn ? 0.1 + w[i] * 0.6 : 0.07;
      r.addColorStop(0, CORNER_COLORS[i] + Math.round(a * 255).toString(16).padStart(2, "0"));
      r.addColorStop(1, "#00000000");
      g.fillStyle = r; g.fillRect(0, 0, W, H);
    });
    // spirale de fond (mycélium)
    g.strokeStyle = "rgba(155,107,255,0.18)"; g.lineWidth = 1;
    g.beginPath();
    for (let k = 0; k < 400; ++k) { const t = k / 400, r = t * W * 0.48, a = t * Math.PI * 10; const x = W / 2 + Math.cos(a) * r, y = H / 2 + Math.sin(a) * r; if (k === 0) g.moveTo(x, y); else g.lineTo(x, y); }
    g.stroke();
    const X = ((px + 1) / 2) * W, Y = (1 - (py + 1) / 2) * H;
    const tr = trail.current;
    tr.push([X, Y]); if (tr.length > 48) tr.shift();
    for (let i = 1; i < tr.length; i++) {
      g.strokeStyle = `rgba(34,230,255,${(i / tr.length) * 0.8})`; g.lineWidth = 1 + i / 12;
      g.beginPath(); g.moveTo(tr[i - 1][0], tr[i - 1][1]); g.lineTo(tr[i][0], tr[i][1]); g.stroke();
    }
    const cx = ((get("morphx") / 100 + 1) / 2) * W, cy = (1 - (get("morphy") / 100 + 1) / 2) * H;
    g.strokeStyle = "rgba(244,236,255,0.6)"; g.lineWidth = 1.5;
    g.beginPath(); g.arc(cx, cy, W / 40, 0, Math.PI * 2); g.stroke();
    if (orbitOn) {
      const OX = ((ox + 1) / 2) * W, OY = (1 - (oy + 1) / 2) * H, QX = ((qx + 1) / 2) * W, QY = (1 - (qy + 1) / 2) * H;
      g.setLineDash([3, 4]); g.strokeStyle = "rgba(244,236,255,0.45)";
      g.beginPath(); g.moveTo(cx, cy); g.lineTo(OX, OY); g.lineTo(X, Y); g.stroke(); g.setLineDash([]);
      g.fillStyle = MYC.magenta; g.beginPath(); g.arc(QX, QY, W / 70, 0, Math.PI * 2); g.fill();
    }
    const R = W / 30;
    const rg = g.createRadialGradient(X - R / 3, Y - R / 3, R / 8, X, Y, R * 1.3);
    rg.addColorStop(0, "#ffffff"); rg.addColorStop(0.45, MYC.acid); rg.addColorStop(1, "#2a6b00");
    g.shadowColor = MYC.acid; g.shadowBlur = R * 1.5;
    g.fillStyle = rg; g.beginPath(); g.arc(X, Y, R, 0, Math.PI * 2); g.fill(); g.shadowBlur = 0;
  });
  const at = (e: React.PointerEvent) => {
    const r = (e.currentTarget as HTMLElement).getBoundingClientRect();
    return [Math.max(-1, Math.min(1, ((e.clientX - r.left) / r.width) * 2 - 1)), Math.max(-1, Math.min(1, 1 - ((e.clientY - r.top) / r.height) * 2))];
  };
  const put = (e: React.PointerEvent) => { const [x, y] = at(e); set("morphx", Math.round(x * 100)); set("morphy", Math.round(y * 100)); };
  return (
    <div className={`cg-orb myc-orb${compact ? " cg-orb--compact" : ""}`}>
      <div className="cg-orb-pad">
        <canvas ref={cv} width={480} height={480} className="cg-orb-cv"
          onPointerDown={(e) => { e.preventDefault(); (e.currentTarget as HTMLElement).setPointerCapture(e.pointerId); dragging.current = true; put(e); }}
          onPointerMove={(e) => { if (dragging.current) put(e); }}
          onPointerUp={() => { dragging.current = false; }} onPointerCancel={() => { dragging.current = false; }}
          title="Tenir et glisser : le point pousse les gestes des quatre coins (avec l'orbite en marche, l'orbite tourne autour de lui)" />
        {CORNER_IDS.map((id, i) => (
          <span key={id} className={`cg-orb-corner cg-orb-corner--${i}`} style={{ color: CORNER_COLORS[i] }}>
            {"ABCD"[i]}<b>{choice(id)}</b><em>{Math.round(w[i] * 100)} %</em>
          </span>
        ))}
      </div>
      <p className="cg-hint">{morphOn ? "Le point pousse les gestes des coins : plus il en est proche, plus le geste monte." : "ORB à l'arrêt : mettez-le en marche (onglet Coins)."}</p>
    </div>
  );
}

const TABS = [
  { id: "corners", label: "Coins" },
  { id: "orbit", label: "Orbite" },
  { id: "phys", label: "Physique" },
  { id: "routes", label: "Routes" },
] as const;
type TabId = (typeof TABS)[number]["id"];

const GAP: Ctl = { id: "_", label: "" };
const ORBIT_BLOCKS: { title: string; menus: Ctl[]; knobs: Ctl[] }[] = [
  { title: "Orbite",
    menus: [{ id: "orbon", k: "toggle", label: "Orbite", on: 1, tip: "Le point tourne tout seul autour de la position choisie au doigt" },
      { id: "o1shape", k: "menu", label: "Forme" }, { id: "o1dir", k: "menu", label: "Sens" },
      { id: "o1sync", k: "menu", label: "Tempo", tip: "« Libre » : la vitesse se règle en Hz ; sinon un tour par division du tempo" }],
    knobs: [{ id: "o1rate", label: "Vitesse", dimUnless: { id: "o1sync", eq: 0 } }, { id: "o1size", label: "Taille", tip: "Taille 0 : le point reste où on le pose" },
      { id: "o1rot", label: "Rotation" }, { id: "o1chaos", label: "Chaos" }] },
  { title: "Sous-orbite (sens opposé)",
    menus: [GAP, { id: "o2shape", k: "menu", label: "Forme" }, { id: "o2dir", k: "menu", label: "Sens" }, GAP],
    knobs: [{ id: "o2ratio", label: "Vitesse ×" }, { id: "o2size", label: "Taille" }, { id: "o2phase", label: "Phase" }, GAP] },
  { title: "Orbe 3",
    menus: [GAP, { id: "o3shape", k: "menu", label: "Forme" }, { id: "o3dir", k: "menu", label: "Sens" }, GAP],
    knobs: [{ id: "o3ratio", label: "Vitesse ×" }, { id: "o3size", label: "Taille" }, { id: "o3phase", label: "Phase" }, GAP] },
];
const PHYS: Ctl[] = [
  { id: "orbphys", k: "vswitch", label: "Mode", short: ["Rigide", "Élastique", "Gravité"], tip: "Rigide : le point suit l'orbite ; Élastique : il est tiré par un ressort ; Gravité : l'orbe 3 est attiré et rebondit" },
  { id: "orbspring", k: "big", label: "Élasticité" }, { id: "orbdamp", label: "Amortissement" },
  { id: "orbbounce", label: "Rebond" }, { id: "orbretrig", k: "menu", label: "Départ", tip: "Où repart l'orbite à chaque note" },
];

function Grid({ channel, module: m, ctls, cols, even }: { channel: number; module: ModuleDesc; ctls: Ctl[]; cols: number; even?: boolean }) {
  return (
    <div className={`fp-grid cg-grid${even ? " cg-grid--even" : ""}`} style={{ "--cols": cols } as React.CSSProperties}>
      {ctls.map((c, i) => c.id === "_" ? <div key={"_" + i} className="cg-gap" aria-hidden /> : <Control key={c.id} channel={channel} module={m} ctl={c} />)}
    </div>
  );
}

/** Page ORB : le pavé reste à gauche (en haut sur téléphone), les réglages sont dans des onglets à droite. */
export function MycOrbPage({ channel, module: m }: { channel: number; module: ModuleDesc }) {
  const phone = useStore((s) => !!s.ui.phone);
  const [tab, setTab] = useState<TabId>("corners");
  return (
    <div className={`cg-orbpage${phone ? " cg-orbpage--phone" : ""}`}>
      <div className="cg-orbpage-pad"><MycOrb channel={channel} module={m} compact={phone} /></div>
      <div className="cg-orbpage-side">
        <div className="cg-tabs" role="tablist" aria-label="Réglages de l'ORB">
          {TABS.map((t) => (
            <button key={t.id} type="button" role="tab" aria-selected={tab === t.id} className={tab === t.id ? "on" : ""} onClick={() => setTab(t.id)}>
              <span className="fc-led" aria-hidden />{t.label}
            </button>
          ))}
        </div>
        <div className="cg-tab-body" role="tabpanel">
          {tab === "corners" && (<>
            <Grid channel={channel} module={m} cols={4} ctls={[
              { id: "morphon", k: "toggle", label: "ORB", on: 1, tip: "Le point pousse les gestes des quatre coins" },
              { id: "morphx", k: "big", label: "X" }, { id: "morphy", k: "big", label: "Y" },
              { id: "morphamt", label: "Profondeur", tip: "Jusqu'où le point pousse le geste d'un coin (100 : tout au bout)" },
            ]} />
            <Grid channel={channel} module={m} cols={4} ctls={[
              { id: "ka", k: "menu", label: "Coin A" }, { id: "kb", k: "menu", label: "Coin B" },
              { id: "kc", k: "menu", label: "Coin C" }, { id: "kd", k: "menu", label: "Coin D" },
            ]} />
          </>)}
          {tab === "orbit" && ORBIT_BLOCKS.map((bl) => (
            <section key={bl.title} className="cg-orbblock">
              <h4 className="cg-orbblock-title">{bl.title}</h4>
              <Grid channel={channel} module={m} cols={4} even ctls={bl.menus} />
              <Grid channel={channel} module={m} cols={4} even ctls={bl.knobs} />
            </section>
          ))}
          {tab === "phys" && <Grid channel={channel} module={m} cols={5} ctls={PHYS} />}
          {tab === "routes" && (
            <div className="cg-routes">
              <p className="cg-hint">ORB X, ORB Y et l'orbe 3 modulent directement le son, sans passer par la matrice.</p>
              {[1, 2, 3, 4, 5, 6].map((r) => (
                <div key={r} className="cg-route"><span className="cg-route-n">{r}</span>
                  <Grid channel={channel} module={m} cols={3} ctls={[
                    { id: `r${r}src`, k: "menu", label: "Source" }, { id: `r${r}dst`, k: "menu", label: "Destination" }, { id: `r${r}amt`, label: "Quantité" },
                  ]} />
                </div>
              ))}
            </div>
          )}
        </div>
      </div>
    </div>
  );
}

/* ---------- rafale dessinée et échantillon de l'étincelle ---------- */

/** Rafale dessinée : 16 pas à allumer ou éteindre (étincelle « Rafale », mode « Dessinée »). */
export function MycPattern({ channel, module: m }: { channel: number; module: ModuleDesc }) {
  const { get, set } = useInst(channel, m);
  const drawn = get("sprafmode") > 0.5;
  return (
    <div className={`myc-pattern${drawn ? "" : " is-off"}`} title={drawn ? "Touchez un pas pour l'allumer ou l'éteindre" : "Rafale en mode euclidien : passez en « Dessinée » pour jouer ce motif"}>
      {Array.from({ length: 16 }, (_, k) => {
        const id = `spr${k + 1}`, on = get(id) > 0.5;
        return <button key={id} type="button" className={`myc-step${on ? " on" : ""}${k % 4 === 0 ? " beat" : ""}`} aria-pressed={on} aria-label={`Pas ${k + 1}`} onClick={() => set(id, on ? 0 : 1)} />;
      })}
    </div>
  );
}

/** Échantillon de l'étincelle « Échantillon / piste » (source Échantillon) : pris dans la Bibliothèque ou un fichier. */
export function MycSample({ channel }: { channel: number; module: ModuleDesc }) {
  const samples = useStore((s) => s.channels[channel]?.samples);
  const [lib, setLib] = useState(false);
  return (
    <div className="cg-wav">
      <div className="cg-wav-row">
        <span title={samples?.[0] ?? undefined}>Échantillon · {samples?.[0] ?? "aucun"}</span>
        <span className="cg-wav-btns">
          <button type="button" className={`fc-toggle${lib ? " on" : ""}`} onClick={() => setLib(!lib)} title="Prendre un son dans la Bibliothèque de GOLEM : il traverse les chambres à la hauteur de la note jouée">Bibliothèque</button>
          {hasNative("chooseSample") && <button type="button" className="fc-toggle" onClick={() => actions.chooseSample(channel, 0)} title="Choisir un fichier ailleurs sur l'ordinateur">Fichier…</button>}
        </span>
      </div>
      {lib && (
        <div className="cg-wav-lib">
          <FolderBrowser kind="samples" compact title="Échantillon de l'étincelle" onPick={(rel) => { actions.loadSampleFile(channel, 0, rel); setLib(false); }} onClose={() => setLib(false)} />
        </div>
      )}
    </div>
  );
}

/* ---------- 29 nov. 2026 : Mycélium 2 — les 16 pas de l'autorythme ---------- */

/** Motif euclidien (le même calcul que le moteur) : coups répartis régulièrement sur la longueur, décalés. */
function euclidMask(steps: number, hits: number, rot: number) {
  let m = 0;
  for (let k = 0; k < 16; ++k) { const pos = k % steps; if (((((pos + rot) % steps) * hits) % steps) < hits) m |= 1 << k; }
  return m;
}

/** Les 16 pas de l'autorythme : en mode Dessiné on les allume à la main ; en Euclidien et en Hasard ils montrent
    le motif qui joue (probabilité comprise) ; toucher un pas dans ces modes recopie le motif en Dessiné. Le pas en
    cours s'allume, avec l'état du réseau (gel, bégaiement, glitch, vie du régulateur). */
export function MycGate({ channel, module: m, compact }: { channel: number; module: ModuleDesc; compact?: boolean }) {
  const { get, set } = useInst(channel, m);
  const status = useStatus(channel);
  const mode = Math.round(get("ngmode"));
  const steps = Math.max(2, Math.min(16, Math.round(get("ngsteps")))), hits = Math.max(1, Math.min(steps, Math.round(get("nghits"))));
  const drawn = Array.from({ length: 16 }, (_, k) => get(`ngs${k + 1}`) > 0.5);
  const live = status.length >= 56 && (status[49] ?? -1) >= 0;
  const played = live ? Math.round(status[54] ?? 0) : mode === 1 ? euclidMask(steps, hits, Math.round(get("ngrot"))) : 0;
  const pos = live ? Math.round(status[49]) : -1;
  const flags = live ? Math.round(status[52] ?? 0) : 0;
  const life = status[51] ?? 0, level = status[48] ?? 0;
  const tip = mode === 2 ? "Touchez un pas pour l'allumer ou l'éteindre"
    : mode === 0 ? "Autorythme à l'arrêt : choisissez Euclidien, Dessiné ou Hasard (le gel, le bégaiement et le glitch suivent quand même ces pas)"
    : "Le motif qui joue (probabilité comprise) — toucher un pas : le recopier en Dessiné pour le modifier";
  const touch = (k: number) => {
    if (mode === 2) { set(`ngs${k + 1}`, drawn[k] ? 0 : 1); return; }
    for (let j = 0; j < 16; ++j) set(`ngs${j + 1}`, ((played >> j) & 1) ? 1 : 0);
    set(`ngs${k + 1}`, ((played >> k) & 1) ? 0 : 1);
    set("ngmode", 2);
  };
  return (
    <div className={`myc-gate${compact ? " is-compact" : ""}${mode === 0 ? " is-off" : ""}`} title={tip}>
      <div className="myc-gate-steps">
        {Array.from({ length: 16 }, (_, k) => {
          const on = mode === 2 ? drawn[k] && k < steps : ((played >> k) & 1) === 1;
          return <button key={k} type="button" className={`myc-step${on ? " on" : ""}${k % 4 === 0 ? " beat" : ""}${k === pos ? " now" : ""}${mode === 2 && k >= steps ? " out" : ""}`}
            aria-pressed={on} aria-label={`Pas ${k + 1}`} onClick={() => touch(k)} />;
        })}
      </div>
      {!compact && (
        <div className="myc-gate-state">
          <span className={flags & 1 ? "on" : ""} title="Gel par à-coups : le réseau rejoue ce qu'il tient">❄ gel</span>
          <span className={flags & 2 ? "on" : ""} title="Bégaiement : le premier morceau du pas est rejoué">⟲ bégaiement</span>
          <span className={flags & 4 ? "on" : ""} title="Glitch : un morceau relu autrement, puis réenregistré">⚡ glitch</span>
          <span className="myc-gate-meter" title="Niveau du réseau"><i style={{ width: `${Math.round(Math.min(1, level * 2) * 100)}%` }} /></span>
          <span className="myc-gate-life" title="Vie du régulateur : 100 % = la réinjection passe toute, moins = il retient le réseau qui s'emballe">vie {Math.round(life * 100)} %</span>
        </div>
      )}
    </div>
  );
}
