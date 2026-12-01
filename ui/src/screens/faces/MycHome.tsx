// Groovebox — OFAD — AGPL-3.0-or-later
// Mycélium — page d'accueil (28 nov. 2026, retours d'essais d'Henrico) : la maquette validée, tout sur un seul
// écran (étincelle, enveloppes, générations, le réseau vivant, les trois chambres, l'intrication du geste choisi,
// l'orbe, les 16 gestes, la mémoire, le son). Le réseau s'allume sur la partie que touche le réglage manipulé.
// Aussi : le réseau seul (page Son), les trois enveloppes en onglets, l'avertissement des générations muettes.

import { useEffect, useRef, useState } from "react";
import { actions, useStore } from "../../engine/store";
import { toNorm } from "../../engine/params";
import type { ModuleDesc } from "../../engine/protocol";
import { Control, type Ctl } from "./SynthPanel";
import { CH_COLORS, GESTE_COLORS, MYC, type NetPart, partOfDest, useInst, useStatus } from "./mycShared";
import { MycGate } from "./MyceliumPanel";
import { translate } from "../../i18n";

/** 29 nov. 2026 (soir) : textes dessinés sur le canevas (le traducteur de la page ne les voit pas). */
const tr = (t: string) => (document.documentElement.lang === "en" ? translate(t) : t);

type Focus = { parts: NetPart[] } | null;

/* ---------- petites commandes de la maquette ---------- */

function fmt(v: number, unit?: string) {
  const a = Math.abs(v);
  const s = a >= 1000 && unit === "ms" ? `${(v / 1000).toFixed(2)} s` : a >= 100 ? v.toFixed(0) : a >= 10 ? v.toFixed(1).replace(/\.0$/, "") : v.toFixed(2).replace(/\.?0+$/, "");
  return unit && !(a >= 1000 && unit === "ms") ? `${s} ${unit}` : s;
}

/** Anneau de la maquette : on le tourne en glissant vers le haut ou le bas (Maj : fin), double clic : valeur d'usine. */
function Ring({ channel, m, id, color, size = 38, label, inner, onHover, eff }: {
  channel: number; m: ModuleDesc; id: string; color: string; size?: number; label?: string; inner?: string;
  onHover?: (on: boolean) => void; eff?: number;
}) {
  const { get, norm, setNorm, desc } = useInst(channel, m);
  const P = desc(id);
  const drag = useRef<{ y: number; n: number } | null>(null);
  if (!P) return null;
  const n = norm(id);
  const shown = eff !== undefined ? Math.max(0, Math.min(1, eff)) : n;
  const plain = get(id);
  const text = P.choices ? P.choices[Math.round(plain)] ?? "" : fmt(plain, P.unit);
  const ring = `conic-gradient(from 220deg, ${color} 0 ${Math.round(shown * 78)}%, #2e2560 0 78%, transparent 0)`;
  return (
    <div className="mh-ring" onMouseEnter={() => onHover?.(true)} onMouseLeave={() => onHover?.(false)}>
      <div className="mh-ring-o" style={{ width: size, height: size, background: ring, boxShadow: `0 0 14px ${color}55` }}
        role="slider" aria-label={P.name} aria-valuetext={text} tabIndex={0} title={`${P.name} : ${text} — glisser vers le haut ou le bas (Maj : fin), double clic : valeur d'usine`}
        onPointerDown={(e) => { e.preventDefault(); (e.currentTarget as HTMLElement).setPointerCapture(e.pointerId); drag.current = { y: e.clientY, n }; onHover?.(true); }}
        onPointerMove={(e) => { if (drag.current) setNorm(id, drag.current.n + (drag.current.y - e.clientY) / (e.shiftKey ? 700 : 170)); }}
        onPointerUp={() => { drag.current = null; }} onPointerCancel={() => { drag.current = null; }}
        onDoubleClick={() => setNorm(id, toNorm(P, P.def))}
        onWheel={(e) => setNorm(id, n - Math.sign(e.deltaY) * 0.02)}
        onKeyDown={(e) => { if (e.key === "ArrowUp" || e.key === "ArrowRight") setNorm(id, n + 0.02); if (e.key === "ArrowDown" || e.key === "ArrowLeft") setNorm(id, n - 0.02); }}>
        <div className="mh-ring-i" style={{ width: size * 0.68, height: size * 0.68 }}>{inner ?? ""}</div>
      </div>
      {label && <span className="mh-ring-l">{label}</span>}
    </div>
  );
}

/** Barre horizontale (couleur, force…) : glisser dessus. */
function Bar({ channel, m, id, label, color }: { channel: number; m: ModuleDesc; id: string; label: string; color: string }) {
  const { get, norm, setNorm, desc } = useInst(channel, m);
  const P = desc(id);
  const drag = useRef(false);
  if (!P) return null;
  const n = norm(id);
  const at = (e: React.PointerEvent) => { const r = (e.currentTarget as HTMLElement).getBoundingClientRect(); setNorm(id, (e.clientX - r.left) / r.width); };
  return (
    <div className="mh-bar">
      <div className="mh-bar-h"><span>{label}</span><span style={{ color }}>{P.choices ? P.choices[Math.round(get(id))] : fmt(get(id), P.unit)}</span></div>
      <div className="mh-bar-t" style={{ background: `linear-gradient(90deg, ${color} ${n * 100}%, #2e2560 ${n * 100}%)` }} role="slider" aria-label={label} tabIndex={0}
        onPointerDown={(e) => { e.preventDefault(); (e.currentTarget as HTMLElement).setPointerCapture(e.pointerId); drag.current = true; at(e); }}
        onPointerMove={(e) => { if (drag.current) at(e); }} onPointerUp={() => { drag.current = false; }} onPointerCancel={() => { drag.current = false; }}
        onDoubleClick={() => setNorm(id, toNorm(P, P.def))}
        onKeyDown={(e) => { if (e.key === "ArrowRight") setNorm(id, n + 0.02); if (e.key === "ArrowLeft") setNorm(id, n - 0.02); }} />
    </div>
  );
}

/** Menu déroulant d'un réglage à choix. */
function Pick({ channel, m, id, label, className, style }: { channel: number; m: ModuleDesc; id: string; label?: string; className?: string; style?: React.CSSProperties }) {
  const { get, set, desc } = useInst(channel, m);
  const P = desc(id);
  if (!P?.choices) return null;
  return (
    <label className={`mh-pick ${className ?? ""}`} style={style} title={P.name}>
      {label && <span>{label}</span>}
      <select value={String(Math.round(get(id)))} onChange={(e) => set(id, Number(e.target.value))} aria-label={P.name}>
        {P.choices.map((c, i) => <option key={i} value={String(i)}>{c}</option>)}
      </select>
    </label>
  );
}

/* ---------- le réseau vivant (maquette) ---------- */

type Pt = [number, number];
type Seg = [Pt, Pt, Pt, Pt];
// chemins de la maquette (repère 760 × 420)
const P0: Seg[] = [[[70, 330], [150, 300], [170, 220], [200, 200]]];
const P1: Seg[] = [[[200, 200], [280, 120], [320, 110], [380, 130]]];
const P2: Seg[] = [[[200, 200], [290, 260], [330, 300], [380, 300]]];
const P3: Seg[] = [[[380, 130], [460, 150], [500, 200], [560, 210]]];
const P4: Seg[] = [[[380, 300], [450, 290], [500, 250], [560, 210]]];
const P5: Seg[] = [[[560, 210], [620, 300], [520, 380], [380, 370]], [[380, 370], [250, 360], [190, 300], [200, 200]]];
const FIL: [Seg, string, number][] = [
  [[[380, 130], [370, 70], [300, 50], [250, 70]], MYC.magenta, 1.5],
  [[[560, 210], [640, 160], [680, 110], [720, 90]], MYC.cyan, 1.5],
  [[[560, 210], [650, 230], [700, 280], [735, 320]], MYC.acid, 1.5],
  [[[200, 200], [150, 150], [110, 120], [60, 110]], MYC.violet, 1.5],
  [[[380, 300], [360, 350], [330, 390], [290, 410]], MYC.violet, 1.5],
  [[[380, 130], [420, 90], [470, 70], [520, 60]], MYC.magenta, 1],
];
const bez = (s: Seg, t: number): Pt => {
  const u = 1 - t;
  return [u * u * u * s[0][0] + 3 * u * u * t * s[1][0] + 3 * u * t * t * s[2][0] + t * t * t * s[3][0],
    u * u * u * s[0][1] + 3 * u * u * t * s[1][1] + 3 * u * t * t * s[2][1] + t * t * t * s[3][1]];
};
const along = (p: Seg[], t: number): Pt => { const k = Math.min(p.length - 1, Math.floor(t * p.length)); return bez(p[k], t * p.length - k); };

/** Mot qui dit ce que fait une chambre (selon son mode et son temps). */
function chamberWord(c: number, mode: number, ms: number) {
  if (mode === 1) return c === 0 ? "CORDE" : "RÉSONATEUR";
  if (mode === 2) return "ÉCHO";
  return ms < 40 ? "RÉSONATEUR" : "ÉCHO";
}

/** Le réseau de la maquette, vivant : les chambres battent à leur temps et brillent de leur énergie, les spores
    voyagent, la chambre 3 est la boucle extérieure, la FM fait des éclairs, l'intrication relie les notes,
    la mémoire tisse des filaments. focus : la partie touchée par le réglage manipulé s'allume. */
export function MycNetCanvas({ channel, module: m, focus, compact }: { channel: number; module: ModuleDesc; focus?: Focus; compact?: boolean }) {
  const { get, choice } = useInst(channel, m);
  const status = useStatus(channel);
  const cv = useRef<HTMLCanvasElement>(null);
  const live = useRef({ status, v: {} as Record<string, number>, spark: "", law: "", focus: null as Focus, words: ["", "", ""] });
  const ids = ["c1fb", "c2fb", "c3fb", "c1level", "c2level", "c3level", "c1mode", "c2mode", "c3mode", "fm12", "fm23", "fm31", "genon", "gench",
    "c1freeze", "c2freeze", "c3freeze", "memamt", "intric", "fmmode"];
  live.current.status = status;
  live.current.v = Object.fromEntries(ids.map((id) => [id, get(id)]));
  live.current.spark = choice("spa") + (get("spb") > 0.5 ? " + " + choice("spb") : "");
  live.current.law = choice("genlaw");
  live.current.focus = focus ?? null;
  const [hud, setHud] = useState({ gen: 0, spores: 0 });

  useEffect(() => {
    let raf = 0, frame = 0;
    const spores: { p: Seg[]; t: number; sp: number; col: string; r: number; next?: number }[] = [];
    const web: [number, number, number, number][] = [];
    for (let k = 0; k < 40; ++k) { const a = (k * 2.399) % (Math.PI * 2), r0 = 18 + (k * 37) % 70; web.push([Math.cos(a), Math.sin(a), r0, 0.4 + ((k * 53) % 100) / 160]); }
    const t0 = performance.now();
    const draw = () => {
      raf = requestAnimationFrame(draw);
      const c = cv.current, g = c?.getContext("2d");
      if (!c || !g) return;
      const dpr = Math.min(2, window.devicePixelRatio || 1);
      const cw = Math.max(50, Math.round(c.clientWidth * dpr)), ch = Math.max(50, Math.round(c.clientHeight * dpr));
      if (c.width !== cw || c.height !== ch) { c.width = cw; c.height = ch; }
      const { status: st, v, spark, law, focus: fc } = live.current;
      const now = (performance.now() - t0) / 1000;
      const lit = (p: NetPart) => !!fc && fc.parts.includes(p);
      g.setTransform(1, 0, 0, 1, 0, 0);
      const bg = g.createRadialGradient(cw * 0.5, ch * 0.55, 0, cw * 0.5, ch * 0.55, Math.max(cw, ch) * 0.6);
      bg.addColorStop(0, "rgba(155,107,255,0.25)"); bg.addColorStop(0.6, "rgba(13,10,31,0.6)"); bg.addColorStop(1, "#0d0a1f");
      g.fillStyle = "#0d0a1f"; g.fillRect(0, 0, cw, ch); g.fillStyle = bg; g.fillRect(0, 0, cw, ch);
      const sc = Math.min(cw / 760, ch / 420);
      g.setTransform(sc, 0, 0, sc, (cw - 760 * sc) / 2, (ch - 420 * sc) / 2);
      const energy = [0, 1, 2].map((k) => Math.min(1, (st[6 + k] ?? 0) * 3));
      const ms = [0, 1, 2].map((k) => st[32 + k] ?? 100);
      const sounding = (st[10] ?? 0) > 0.5;
      const lvl = [0, 1, 2].map((k) => (v[`c${k + 1}level`] ?? 0) / 100);
      const fb = [0, 1, 2].map((k) => (v[`c${k + 1}fb`] ?? 0) / 100);
      const intricX = st[36] ?? 0, memFill = st[37] ?? 0, sporeAct = st[38] ?? 0;
      const genOn = (v.genon ?? 0) > 0.5, gch = Math.round(v.gench ?? 1);
      const stroke = (p: Seg[], col: string | CanvasGradient, w: number, alpha = 0.9, dash?: number[], off = 0) => {
        g.globalAlpha = alpha; g.strokeStyle = col; g.lineWidth = w; g.lineCap = "round";
        if (dash) { g.setLineDash(dash); g.lineDashOffset = off; }
        g.beginPath(); g.moveTo(p[0][0][0], p[0][0][1]);
        for (const s of p) g.bezierCurveTo(s[1][0], s[1][1], s[2][0], s[2][1], s[3][0], s[3][1]);
        g.stroke(); g.setLineDash([]); g.globalAlpha = 1;
      };
      const lin = (a: string, b: string, x0: number, x1: number) => { const gr = g.createLinearGradient(x0, 0, x1, 0); gr.addColorStop(0, a); gr.addColorStop(1, b); return gr; };
      // filaments fins (et la toile de la mémoire, qui pousse quand la mémoire se remplit)
      FIL.forEach(([s, col, w]) => stroke([s], col, w, 0.55));
      if (memFill > 0.01 || lit("mem")) {
        const n = Math.round((lit("mem") ? Math.max(memFill, 0.5) : memFill) * web.length);
        g.strokeStyle = MYC.violet;
        for (let k = 0; k < n; ++k) {
          const [dx, dy, r0, a] = web[k];
          const wob = Math.sin(now * 0.7 + k) * 6;
          g.globalAlpha = a * (lit("mem") ? 1 : 0.7); g.lineWidth = 0.8;
          g.beginPath(); g.moveTo(200 + dx * 30, 200 + dy * 30);
          g.quadraticCurveTo(200 + dx * (r0 + 30) + wob, 200 + dy * (r0 + 30) - wob, 200 + dx * (r0 + 70), 200 + dy * (r0 + 70));
          g.stroke();
        }
        g.globalAlpha = 1;
      }
      // trajet du son
      stroke(P0, MYC.orange, lit("spark") ? 6 : 3, 0.95);
      const w1 = 5 + 4 * (0.5 + 0.5 * Math.sin(now * 2.6)) * (0.3 + energy[0]);
      stroke(P1, lin(MYC.magenta, MYC.cyan, 200, 380), lit("c1") ? w1 + 4 : w1);
      stroke(P2, lin(MYC.magenta, MYC.cyan, 200, 380), lit("c1") ? 5 : 3);
      const w3 = (3 + 9 * Math.min(1, lvl[1] + fb[1]) * (0.6 + 0.4 * Math.sin(now * 2.0))) * (0.4 + energy[1]);
      stroke(P3, lin(MYC.cyan, MYC.acid, 380, 560), Math.max(1.5, lit("c2") ? w3 + 4 : w3), 0.5 + 0.5 * Math.min(1, lvl[1] + 0.3));
      stroke(P4, lin(MYC.cyan, MYC.acid, 380, 560), lit("c2") ? 5 : 3, 0.4 + 0.4 * Math.min(1, lvl[1] + 0.2));
      // chambre 3 : la boucle extérieure en pointillé (elle défile quand elle tourne)
      const a3 = Math.max(0.25, Math.min(1, lvl[2] + fb[2] + energy[2]));
      stroke(P5, lin(MYC.acid, MYC.magenta, 560, 200), (lit("c3") ? 8 : 5) * (0.6 + 0.6 * a3), a3, [2, 10], -now * 30 * (0.3 + a3));
      // FM : éclairs entre chambres
      const NODE: Pt[] = [[200, 200], [560, 210], [380, 370]];
      ([[0, 1, v.fm12], [1, 2, v.fm23], [2, 0, v.fm31]] as [number, number, number][]).forEach(([a, b, amt]) => {
        if ((amt ?? 0) < 0.5) return;
        const A = NODE[a], B = NODE[b];
        g.strokeStyle = (v.fmmode ?? 0) > 0.5 ? MYC.orange : MYC.violet; g.globalAlpha = 0.35 + 0.5 * (amt / 100) + (lit("fm") ? 0.3 : 0); g.lineWidth = lit("fm") ? 2.5 : 1.5;
        g.beginPath(); g.moveTo(A[0], A[1]);
        for (let k = 1; k < 12; ++k) { const t = k / 12, j = Math.sin(now * 23 + k * 7.1) * 12 * (amt / 100); g.lineTo(A[0] + (B[0] - A[0]) * t + j, A[1] + (B[1] - A[1]) * t - j); }
        g.lineTo(B[0], B[1]); g.stroke(); g.globalAlpha = 1;
      });
      // intrication : les chambres des autres notes, reliées à la chambre 1
      if (intricX > 0.01 || lit("intric")) {
        const a = lit("intric") ? Math.max(0.5, intricX) : intricX;
        ([[118, 128], [112, 262], [262, 92]] as Pt[]).forEach(([x, y], k) => {
          const pulse = 0.5 + 0.5 * Math.sin(now * (3 + k) + k);
          g.globalAlpha = Math.min(1, a * (0.5 + 0.5 * pulse)); g.strokeStyle = MYC.magenta; g.lineWidth = 1 + 2 * a;
          g.setLineDash([4, 4]); g.lineDashOffset = -now * 20;
          g.beginPath(); g.moveTo(x, y); g.quadraticCurveTo((x + 200) / 2 + 20, (y + 200) / 2 - 20, 200, 200); g.stroke(); g.setLineDash([]);
          const rg = g.createRadialGradient(x, y, 0, x, y, 16);
          rg.addColorStop(0, "#ffd1fb"); rg.addColorStop(0.5, MYC.magenta); rg.addColorStop(1, "rgba(255,61,242,0)");
          g.fillStyle = rg; g.beginPath(); g.arc(x, y, 16, 0, Math.PI * 2); g.fill();
        });
        g.globalAlpha = 1;
      }
      // spores : naissent à l'étincelle (et dans la mémoire), voyagent le long des chemins
      const birth = sounding ? 0.35 : 0;
      if (Math.random() < birth) spores.push({ p: P0, t: 0, sp: 0.55 + Math.random() * 0.4, col: MYC.orange, r: 4 });
      if (sounding && Math.random() < sporeAct * 0.4) spores.push({ p: P2, t: 0, sp: 0.4, col: MYC.violet, r: 3 });
      for (let k = spores.length - 1; k >= 0; --k) {
        const s = spores[k];
        s.t += s.sp / 60 / s.p.length;
        if (s.t >= 1) {
          s.t = 0;
          if (s.p === P0) { if (Math.random() < 0.6) { s.p = P1; s.col = "#ffffff"; } else { s.p = P2; s.col = MYC.cyan; } }
          else if (s.p === P1 || s.p === P2) { s.p = Math.random() < 0.6 ? P3 : P4; s.col = s.p === P3 ? MYC.acid : "#ffffff"; }
          else if ((s.p === P3 || s.p === P4) && Math.random() < Math.min(0.9, lvl[2] + fb[2])) { s.p = P5; s.col = MYC.magenta; s.sp = 0.3; }
          else if (s.p === P5 && Math.random() < fb[2]) { s.p = P1; s.col = MYC.magenta; }
          else { spores.splice(k, 1); continue; }
        }
        const [x, y] = along(s.p, s.t);
        g.fillStyle = s.col; g.shadowColor = s.col; g.shadowBlur = 10;
        g.beginPath(); g.arc(x, y, s.r, 0, Math.PI * 2); g.fill();
      }
      if (spores.length > 140) spores.splice(0, spores.length - 140);
      g.shadowBlur = 0;
      // les nœuds (chambre 1 à gauche, chambre 2 à droite, nœuds intermédiaires, chambre 3 au cœur de la 2)
      const glow = (x: number, y: number, r: number, inner: string, col: string, alpha = 1) => {
        const rg = g.createRadialGradient(x, y, 0, x, y, r);
        rg.addColorStop(0, inner); rg.addColorStop(0.45, col); rg.addColorStop(1, col + "00");
        g.globalAlpha = alpha; g.fillStyle = rg; g.beginPath(); g.arc(x, y, r, 0, Math.PI * 2); g.fill(); g.globalAlpha = 1;
      };
      const beat = (k: number) => { const per = Math.max(0.12, ms[k] / 1000 * (ms[k] < 30 ? 40 : 1)); return 0.5 + 0.5 * Math.cos((now / per) * Math.PI * 2); };
      glow(200, 200, 50 + 12 * beat(0) * (0.3 + energy[0]) + 10 * energy[0], "#ffd1fb", MYC.magenta, 0.55 + 0.45 * Math.max(energy[0], 0.4));
      glow(380, 130, 34, "#ffd1fb", MYC.magenta, 0.4 + 0.5 * (0.5 + 0.5 * Math.sin(now * 2.6)));
      glow(380, 300, 30, "#d6fbff", MYC.cyan, 0.6);
      glow(560, 210, 62 + 14 * beat(1) * (0.3 + energy[1]), "#d6fbff", MYC.cyan, 0.35 + 0.65 * Math.max(energy[1], lvl[1] * 0.6, 0.25));
      glow(560, 210, 22 + 12 * beat(2) * (0.3 + energy[2]), "#f1ffd6", MYC.acid, 0.4 + 0.5 * Math.max(energy[2], lvl[2] * 0.6));
      // anneaux : chambre gelée, chambre touchée, chambre comptée par les générations
      const ringAt = (x: number, y: number, r: number, col: string, dash?: number[]) => { g.strokeStyle = col; g.lineWidth = 2; if (dash) g.setLineDash(dash); g.beginPath(); g.arc(x, y, r, 0, Math.PI * 2); g.stroke(); g.setLineDash([]); };
      const CPOS: [number, number, number][] = [[200, 200, 46], [560, 210, 56], [560, 210, 26]];
      CPOS.forEach(([x, y, r], k) => {
        if ((v[`c${k + 1}freeze`] ?? 0) > 0.5) ringAt(x, y, r + 6, "#e8f8ff", [3, 3]);
        if (lit((["c1", "c2", "c3"] as NetPart[])[k])) ringAt(x, y, r + 12, "#ffffff");
        if (genOn && gch === k) { g.globalAlpha = lit("gen") ? 1 : 0.6; ringAt(x, y, r + 18 + 3 * Math.sin(now * 4), MYC.acid, [6, 6]); g.globalAlpha = 1; }
      });
      if (lit("spark")) ringAt(70, 330, 14, "#ffffff");
      // l'étincelle
      g.fillStyle = MYC.orange; g.shadowColor = MYC.orange; g.shadowBlur = sounding ? 18 : 5;
      g.beginPath(); g.arc(70, 330, 7, 0, Math.PI * 2); g.fill(); g.shadowBlur = 0;
      // inscriptions
      g.textAlign = "center"; g.fillStyle = "#efeaff"; g.font = "600 13px Unbounded, 'Space Grotesk', system-ui, sans-serif";
      const w = live.current.words;
      w[0] = chamberWord(0, Math.round(v.c1mode ?? 1), ms[0]); w[1] = chamberWord(1, Math.round(v.c2mode ?? 0), ms[1]); w[2] = chamberWord(2, Math.round(v.c3mode ?? 2), ms[2]);
      const t = (x: number) => (x < 1 ? `${(x * 1000).toFixed(0)} µs` : x < 1000 ? `${x.toFixed(x < 10 ? 1 : 0)} ms` : `${(x / 1000).toFixed(2)} s`);
      g.fillText(`${tr("CHAMBRE")} 1 · ${tr(w[0])}`, 200, 278); g.fillText(`${tr("CHAMBRE")} 2 · ${tr(w[1])}`, 560, 300);
      g.font = "11px 'Space Grotesk', system-ui, sans-serif"; g.fillStyle = "#c7bdf0";
      g.fillText(t(ms[0]), 200, 294); g.fillText(t(ms[1]), 560, 316);
      g.fillText(`${tr("CHAMBRE")} 3 · ${tr(w[2])} ${tr("(boucle extérieure)")} · ${t(ms[2])}`, 380, 398);
      g.fillStyle = MYC.orange; g.fillText(`${tr("étincelle")} · ${spark.split(" + ").map(tr).join(" + ")}`, 92, 352);
      g.textAlign = "right"; g.fillStyle = lit("out") ? "#ffffff" : "#c7bdf0"; g.fillText(tr("sortie"), 740, 340);
      g.setTransform(1, 0, 0, 1, 0, 0);
      void law;
      if ((frame++ & 15) === 0) setHud({ gen: genOn ? Math.round(st[9] ?? 0) + 1 : 0, spores: spores.length });
    };
    draw();
    return () => cancelAnimationFrame(raf);
  }, []);
  const intric = Math.round(get("intric"));
  const genOn = get("genon") > 0.5;
  const memFill = status[37] ?? 0;
  return (
    <div className={`mh-net${compact ? " mh-net--compact" : ""}`}>
      <canvas ref={cv} aria-label="Réseau de Mycélium : l'étincelle traverse les trois chambres, des spores circulent" />
      <div className="mh-net-hud">LE RÉSEAU{genOn ? ` · génération ${hud.gen}` : ""} · {hud.spores} spores</div>
      <div className="mh-net-chips">
        <span className="mh-chip mh-chip--m" title="Intrication : les notes d'un accord s'échangent de l'énergie">Intrication {intric} %</span>
        {memFill > 0.01 && <span className="mh-chip mh-chip--v" title="Remplissage de la mémoire">Mémoire {Math.round(memFill * 100)} %</span>}
        {genOn && <span className="mh-chip mh-chip--c" title="Loi des générations">{choice("genlaw")}</span>}
      </div>
    </div>
  );
}

/** Le réseau seul (page Son). */
export function MycNet({ channel, module: m }: { channel: number; module: ModuleDesc }) {
  return <MycNetCanvas channel={channel} module={m} compact />;
}

/* ---------- enveloppes en onglets ---------- */

const ENV_TABS: { label: string; ids: string[]; amt?: string; amts?: [string, string][]; tip: string }[] = [
  { label: "Étincelle", ids: ["sa", "sd", "ss", "sr"], tip: "Combien de temps l'étincelle nourrit les chambres" },
  // 1er déc. 2026 (retour d'Henrico) : une quantité par chambre, chacune aussi cible des gestes et de l'ORB
  { label: "Filtre", ids: ["ofenva", "ofenvd", "fes", "fer"], amts: [["feamt", "Chambre 1"], ["fe2amt", "Chambre 2"], ["fe3amt", "Chambre 3"]], tip: "La coupure de chaque chambre (ses boutons Chambre 1, 2, 3) et du double filtre de sortie (leurs boutons Enveloppe) suit cette enveloppe ; les trois quantités sont aussi des cibles des gestes, de l'ORB et des couloirs" },
  { label: "Hauteur", ids: ["pea", "ped", "pes", "per"], amt: "peamt", tip: "La note monte ou descend au fil de l'enveloppe (demi-tons) : zaps, chutes de kick, montées" },
];

/** Les trois enveloppes de Mycélium : Étincelle, Filtre, Hauteur (comme Croc Glacé). */
export function MycEnv({ channel, module: m }: { channel: number; module: ModuleDesc }) {
  const [tab, setTab] = useState(0);
  const T = ENV_TABS[tab];
  return (
    <div className="mh-env">
      <div className="mh-tabs" role="tablist" aria-label="Enveloppe">
        {ENV_TABS.map((x, i) => <button key={x.label} type="button" role="tab" aria-selected={i === tab} className={i === tab ? "on" : ""} onClick={() => setTab(i)} title={x.tip}>{x.label}</button>)}
      </div>
      <div className="mh-env-ctl">
        {T.ids.map((id, k) => <Control key={id} channel={channel} module={m} ctl={{ id, k: "fader", label: "ADSR"[k] } as Ctl} />)}
        {T.amt && <Control channel={channel} module={m} ctl={{ id: T.amt, k: "big", label: "Quantité", tip: T.tip } as Ctl} />}
        {T.amts?.filter(([id]) => m.params.some((q) => q.id === id)).map(([id, lb]) => <Control key={id} channel={channel} module={m} ctl={{ id, k: "knob", label: lb, tip: T.tip } as Ctl} />)}
      </div>
    </div>
  );
}

/** Les mêmes trois enveloppes, en anneaux (page d'accueil : peu de place). */
function MycEnvRings({ channel, m }: { channel: number; m: ModuleDesc }) {
  const [tab, setTab] = useState(0);
  const T = ENV_TABS[tab];
  return (
    <div className="mh-env">
      <div className="mh-tabs" role="tablist" aria-label="Enveloppe">
        {ENV_TABS.map((x, i) => <button key={x.label} type="button" role="tab" aria-selected={i === tab} className={i === tab ? "on" : ""} onClick={() => setTab(i)} title={x.tip}>{x.label}</button>)}
      </div>
      <div className="mh-row mh-row--knobs">
        {T.ids.map((id, k) => <Ring key={id} channel={channel} m={m} id={id} color={MYC.orange} size={32} label={"ADSR"[k]} />)}
        {T.amt && <Ring channel={channel} m={m} id={T.amt} color={MYC.magenta} size={32} label="Quantité" />}
        {T.amts?.filter(([id]) => m.params.some((q) => q.id === id)).map(([id, lb]) => <Ring key={id} channel={channel} m={m} id={id} color={MYC.magenta} size={32} label={lb.replace("Chambre ", "Ch. ")} />)}
      </div>
    </div>
  );
}

/* ---------- générations : la chambre comptée est-elle audible ? ---------- */

/** Avertit quand les générations tournent sur une chambre muette (on n'entend pas les mutations) et propose de l'ouvrir. */
export function MycGenWarn({ channel, module: m }: { channel: number; module: ModuleDesc }) {
  const { get, set } = useInst(channel, m);
  const on = get("genon") > 0.5, k = Math.round(get("gench")) + 1;
  const muted = on && get(`c${k}level`) < 0.5 && (k === 1 || get(`c${k}fb`) < 5);
  if (!muted) return null;
  return (
    <div className="mh-warn" role="status">
      <span>La chambre {k} comptée est muette : on n'entend pas les mutations.</span>
      <button type="button" className="fc-toggle" onClick={() => { set(`c${k}level`, 60); if (get(`c${k}fb`) < 30) set(`c${k}fb`, 50); }}>Ouvrir la chambre {k}</button>
    </div>
  );
}

/* ---------- la page d'accueil ---------- */

const QUICK_SPARKS: [string, number][] = [["Clic", 0], ["Souffle", 5], ["Grain", 7], ["Échantillon", 11]];
const MUT_CHIPS = ["transposé", "filtré", "raccourci", "retourné", "saturé", "tout"];
const KIND_COL = ["#b6ff3b", "#22e6ff", "#ffb02e", "#ff3df2"];
const CH_KNOBS: [string, string][] = [["time", "Temps"], ["fb", "Réinj."], ["verb", "Réverb"], ["level", "Niveau"], ["shift", "Transpo"], ["sat", "Satur."], ["phaser", "Phaser"], ["cut", "Filtre"]];
const MODE_WORDS = ["libre", "note jouée", "tempo"];

export function MycHome({ channel, module: m }: { channel: number; module: ModuleDesc }) {
  const { get, set, choice, desc } = useInst(channel, m);
  const status = useStatus(channel);
  const tracks = useStore((s) => s.tracks.tracks);
  const preset = tracks[channel]?.preset ?? "";
  const [geste, setGeste] = useState(1);
  const [focus, setFocus] = useState<Focus>(null);
  const hover = (parts: NetPart[]) => (on: boolean) => setFocus(on ? { parts } : null);
  const linkParts = (g: number) => {
    const ps: NetPart[] = [];
    for (let l = 1; l <= 4; ++l) { const p = partOfDest(Math.round(get(`g${g + 1}l${l}dst`))); if (p && !ps.includes(p)) ps.push(p); }
    return ps;
  };
  const trace = Math.round(get("memtrace"));
  const gch = Math.round(get("gench"));
  const genOn = get("genon") > 0.5;
  const mut = Math.round(get("genmut"));
  const spa = Math.round(get("spa"));
  const orbOn = get("morphon") > 0.5;
  const w = [status[11] ?? 0.25, status[12] ?? 0.25, status[13] ?? 0.25, status[14] ?? 0.25];
  const gName = (i: number) => desc(`g${i + 1}`)?.name ?? `Geste ${i + 1}`;
  const vmode = Math.round(get("vmode"));
  const intricOk = vmode === 0 || vmode === 3;
  const vider = () => { set("memclear", 1); window.setTimeout(() => set("memclear", 0), 160); };
  const netOn = get("neton") > 0.5;
  return (
    <div className="mh" onMouseLeave={() => setFocus(null)}>
      {/* en-tête : titre, son, volume, mémoire */}
      <div className="mh-top">
        <div className="mh-title">
          <div className="mh-logo">MYCÉLIUM</div>
          <div className="mh-sub">Synthèse par réseau de délais vivants · le son naît dans les échos</div>
        </div>
        <div className="mh-flex" />
        <div className="mh-field">
          <span>SON</span>
          <select className="mh-select" value={preset} onChange={(e) => void actions.applyPreset(channel, -1, e.target.value)} aria-label="Son d'usine">
            {!m.presets.includes(preset) && <option value={preset}>{preset || "Aucun préréglage"}</option>}
            {m.presets.map((p) => <option key={p} value={p}>{p}</option>)}
          </select>
        </div>
        <div className="mh-field mh-field--knob"><Ring channel={channel} m={m} id="level" color={MYC.violet} size={40} label="Volume" /></div>
        <div className="mh-field" onMouseEnter={hover(["mem"]).bind(null, true)} onMouseLeave={hover(["mem"]).bind(null, false)}>
          <span>MÉMOIRE</span>
          <div className="mh-row">
            <button type="button" className={`mh-btn${trace > 0 ? " mh-btn--acid" : ""}`} onClick={() => set("memtrace", (trace + 1) % 3)}
              title="Trace : ce que la mémoire enregistre (Arrêt, Mycélium, Piste précédente) — toucher : suivant">● Trace{trace === 2 ? " · piste préc." : trace === 0 ? " · arrêt" : ""}</button>
            <button type="button" className={`mh-btn${get("memhold") > 0.5 ? " mh-btn--on" : ""}`} onClick={() => set("memhold", get("memhold") > 0.5 ? 0 : 1)} title="Récolte : fige la mémoire telle qu'elle est">Récolte</button>
            <button type="button" className="mh-btn" onClick={vider} title="Vider : efface toute la mémoire">Vider</button>
            <Ring channel={channel} m={m} id="memamt" color={MYC.violet} size={34} />
          </div>
        </div>
        <div className={`mh-field mh-field--knob${intricOk ? "" : " mh-dim"}`} title={intricOk ? "Intrication : les notes d'un accord s'échangent de l'énergie" : "Intrication : agit seulement en Poly ou Unisson, entre plusieurs notes"}>
          <Ring channel={channel} m={m} id="intric" color={MYC.magenta} size={40} label="Intrication" onHover={hover(["intric"])} />
        </div>
      </div>

      <div className="mh-mid">
        {/* gauche : étincelle, enveloppes, générations */}
        <div className="mh-col mh-col--left">
          <section className="mh-card" onMouseEnter={hover(["spark"]).bind(null, true)} onMouseLeave={hover(["spark"]).bind(null, false)}>
            <h4 style={{ color: MYC.orange }}>ÉTINCELLE</h4>
            <div className="mh-grid4 mh-quick">
              {QUICK_SPARKS.map(([n, k]) => <button key={n} type="button" className={`mh-btn mh-btn--sq${spa === k ? " mh-btn--orange" : ""}`} onClick={() => set("spa", k)}>{n}</button>)}
            </div>
            <div className="mh-grid2">
              <Pick channel={channel} m={m} id="spa" label="A" className="mh-pick--row" />
              <Pick channel={channel} m={m} id="spb" label="B" className="mh-pick--row" />
            </div>
            <div className="mh-row mh-row--knobs">
              <Ring channel={channel} m={m} id="spcolor" color={MYC.orange} size={32} label="Couleur" />
              <Ring channel={channel} m={m} id="spforce" color={MYC.orange} size={32} label="Force" />
              {get("spb") > 0.5 && <Ring channel={channel} m={m} id="spmix" color={MYC.orange} size={32} label="A → B" />}
              <Ring channel={channel} m={m} id="vie" color={MYC.magenta} size={32} label="Vie" />
            </div>
            <div className="mh-small mh-sep">Enveloppes</div>
            <MycEnvRings channel={channel} m={m} />
          </section>
          <section className="mh-card" onMouseEnter={hover(["gen", (["c1", "c2", "c3"] as NetPart[])[gch]]).bind(null, true)} onMouseLeave={hover(["gen"]).bind(null, false)}>
            <h4 style={{ color: MYC.acid }}>GÉNÉRATIONS
              <button type="button" className={`mh-pill${genOn ? " on" : ""}`} onClick={() => set("genon", genOn ? 0 : 1)} title="Générations en marche : le son mute à chaque tour de la boucle comptée">{genOn ? "Marche" : "Arrêt"}</button>
            </h4>
            <div className="mh-laws">
              {(desc("genlaw")?.choices ?? []).map((n, i) => (
                <button key={n} type="button" className={`mh-law${Math.round(get("genlaw")) === i ? " on" : ""}`} onClick={() => { set("genlaw", i); if (!genOn) set("genon", 1); }}>{n}</button>
              ))}
            </div>
            <div className="mh-small">Chaque écho est…</div>
            <div className="mh-chips">
              {MUT_CHIPS.map((n, i) => <button key={n} type="button" className={`mh-chipb${mut === i || (mut === 5 && i < 5) ? " on" : ""}`} onClick={() => set("genmut", i)}>{n}</button>)}
            </div>
            <div className="mh-row mh-row--knobs">
              <Ring channel={channel} m={m} id="genamt" color={MYC.acid} size={34} label="Ampleur" />
              <Ring channel={channel} m={m} id="genlen" color={MYC.acid} size={34} label="Cycle" />
              <Ring channel={channel} m={m} id="genchaos" color={MYC.acid} size={34} label="Vivacité" />
            </div>
            <Pick channel={channel} m={m} id="gench" label="Boucle comptée" className="mh-pick--row" />
            <MycGenWarn channel={channel} module={m} />
          </section>
        </div>

        {/* centre : le réseau, puis les trois chambres */}
        <div className="mh-col mh-col--center">
          <MycNetCanvas channel={channel} module={m} focus={focus} />
          <div className="mh-chambers">
            {[0, 1, 2].map((c) => {
              const id = `c${c + 1}`, mode = Math.round(get(`${id}mode`));
              const ms = status[32 + c] ?? get(`${id}time`);
              const knobs = CH_KNOBS.map(([f, l]) => (f === "time" ? (mode === 1 ? ["pitch", "Hauteur"] : mode === 2 ? ["div", "Div."] : ["time", "Temps"]) : [f, l]) as [string, string]);
              return (
                <section key={c} className="mh-card mh-ch" onMouseEnter={hover([(["c1", "c2", "c3"] as NetPart[])[c]]).bind(null, true)} onMouseLeave={hover([]).bind(null, false)}>
                  <div className="mh-ch-head">
                    <span style={{ color: CH_COLORS[c] }}>CHAMBRE {c + 1}</span>
                    <button type="button" className="mh-mode" onClick={() => set(`${id}mode`, (mode + 1) % 3)} title="Temps sur : libre (ms), note jouée (la chambre chante la note), tempo — toucher : suivant">
                      {chamberWord(c, mode, ms).toLowerCase()} · {MODE_WORDS[mode]} · {ms < 1000 ? `${ms.toFixed(ms < 10 ? 1 : 0)} ms` : `${(ms / 1000).toFixed(2)} s`}
                    </button>
                  </div>
                  <div className="mh-grid4">
                    {knobs.map(([f, l]) => <Ring key={f} channel={channel} m={m} id={`${id}${f}`} color={CH_COLORS[c]} size={32} label={l} />)}
                  </div>
                  <div className="mh-row">
                    <div className="mh-flex"><Bar channel={channel} m={m} id={`${id}stretch`} label="Étirer" color={CH_COLORS[c]} /></div>
                    <button type="button" className={`mh-btn${get(`${id}freeze`) > 0.5 ? " mh-btn--on" : ""}`} onClick={() => set(`${id}freeze`, get(`${id}freeze`) > 0.5 ? 0 : 1)} title="Geler : la boucle tourne seule">❄ Geler</button>
                  </div>
                </section>
              );
            })}
          </div>
        </div>

        {/* droite : intrication du geste choisi, orbe */}
        <div className="mh-col mh-col--right">
          <section className="mh-card" onMouseEnter={hover(linkParts(geste)).bind(null, true)} onMouseLeave={hover([]).bind(null, false)}>
            <h4 style={{ color: MYC.magenta }}>INTRICATION · {gName(geste)}</h4>
            <div className="mh-small">Ce que ce geste touche en même temps</div>
            {[1, 2, 3, 4].map((l) => {
              const k = Math.round(get(`g${geste + 1}l${l}kind`));
              const dst = choice(`g${geste + 1}l${l}dst`);
              return (
                <div key={l} className="mh-link">
                  <span className={dst === "Aucune" ? "mh-faint" : ""}>{dst}</span>
                  <button type="button" className="mh-badge" style={{ borderColor: KIND_COL[k], color: KIND_COL[k] }}
                    onClick={() => set(`g${geste + 1}l${l}kind`, (k + 1) % 4)} title="Sorte du lien — toucher : suivante (le détail : page Gestes)">{choice(`g${geste + 1}l${l}kind`).toLowerCase()}</button>
                </div>
              );
            })}
            <div className="mh-legend">ensemble : montent ensemble · conservation : l'un monte, l'autre baisse · seuil : bouge au-delà d'un point · cycle : repart du début</div>
          </section>
          <section className="mh-card mh-orbcard" onMouseEnter={hover(["orb"]).bind(null, true)} onMouseLeave={hover([]).bind(null, false)}>
            <h4 style={{ color: MYC.cyan }}>ORBE
              <span className="mh-small">un geste par coin</span>
              <button type="button" className={`mh-pill${orbOn ? " on" : ""}`} onClick={() => { const on = !orbOn; set("morphon", on ? 1 : 0); set("orbon", on ? 1 : 0); }} title="L'orbe en marche : le point tourne et pousse les gestes des coins">{orbOn ? "Marche" : "Arrêt"}</button>
            </h4>
            <div className="mh-row mh-between">
              <CornerPick channel={channel} m={m} id="ka" w={w[0]} color={MYC.magenta} />
              <CornerPick channel={channel} m={m} id="kb" w={w[1]} color={MYC.cyan} />
            </div>
            <OrbPad channel={channel} m={m} />
            <div className="mh-row mh-between">
              <CornerPick channel={channel} m={m} id="kc" w={w[2]} color={MYC.violet} />
              <CornerPick channel={channel} m={m} id="kd" w={w[3]} color={MYC.acid} />
            </div>
            <div className="mh-grid2">
              <Pick channel={channel} m={m} id="o1shape" label="Orbite" className="mh-pick--btn" />
              <Pick channel={channel} m={m} id="orbphys" label="Physique" className="mh-pick--btn" />
              <button type="button" className="mh-btn mh-btn--m" onClick={() => set("o2size", get("o2size") > 0.5 ? 0 : 25)} title="Sous-orbite : petite boucle autour du point">Sous-orbite ×{fmt(get("o2ratio"))} {get("o2size") > 0.5 ? "⟲" : "·"}</button>
              <button type="button" className="mh-btn mh-btn--c" onClick={() => set("o3size", get("o3size") > 0.5 ? 0 : 60)} title="Orbe 3 : une deuxième source qui tourne (matrice, routes)">Orbe 3 · ×{fmt(get("o3ratio"))} {get("o3size") > 0.5 ? "⟲" : "·"}</button>
            </div>
          </section>
          {/* 29 nov. 2026 : Mycélium 2 — le réseau vivant, la réverbération, le mordant et la densité (le détail : page Réseau) */}
          <section className="mh-card" title="Le détail : pages Réseau et Sortie">
            <h4 style={{ color: MYC.acid }}>RÉSEAU VIVANT
              <button type="button" className={`mh-pill${netOn ? " on" : ""}`} onClick={() => set("neton", netOn ? 0 : 1)}
                title="Le réseau : toutes les notes nourrissent le même écho, qui peut s'entretenir seul et revenir dans leurs cordes">{netOn ? "Marche" : "Arrêt"}</button>
            </h4>
            <div className="mh-row mh-row--knobs">
              <Ring channel={channel} m={m} id="netsend" color={MYC.acid} size={32} label="Envoi" />
              <Ring channel={channel} m={m} id="netfb" color={MYC.acid} size={32} label="Réinj." />
              <Ring channel={channel} m={m} id="netdrive" color={MYC.acid} size={32} label="Morsure" />
              <Ring channel={channel} m={m} id="netback" color={MYC.acid} size={32} label="Cordes" />
            </div>
            <div className="mh-row mh-row--knobs">
              <Ring channel={channel} m={m} id="rvmix" color={MYC.violet} size={32} label="Réverb." />
              <Ring channel={channel} m={m} id="punch" color={MYC.magenta} size={32} label="Mordant" />
              <Ring channel={channel} m={m} id="dense" color={MYC.magenta} size={32} label="Densité" />
              <Ring channel={channel} m={m} id="selfosc" color={MYC.acid} size={32} label="Vie" />
            </div>
            <Pick channel={channel} m={m} id="ngmode" label="Autorythme" className="mh-pick--row" />
            <MycGate channel={channel} module={m} compact />
          </section>
        </div>
      </div>

      {/* les 16 gestes */}
      <section className="mh-card mh-gestes">
        <div className="mh-row mh-between"><h4>GESTES</h4><span className="mh-small">16 gestes = les 16 Q-Links · un geste bouge plusieurs réglages à la fois · touchez-en un pour voir ses liens</span></div>
        <div className="mh-grid8">
          {Array.from({ length: 16 }, (_, i) => {
            const col = GESTE_COLORS[i % 5];
            const val = Math.round(get(`g${i + 1}`));
            return (
              <div key={i} className={`mh-geste${geste === i ? " on" : ""}`} style={{ borderColor: geste === i ? col : "transparent" }} onPointerDown={() => setGeste(i)}
                onMouseEnter={() => setFocus({ parts: linkParts(i) })}>
                <Ring channel={channel} m={m} id={`g${i + 1}`} color={col} size={46} inner={String(val)} eff={status[16 + i]} />
                <span className="mh-geste-n">{gName(i)}</span>
              </div>
            );
          })}
        </div>
      </section>
    </div>
  );
}

function CornerPick({ channel, m, id, w, color }: { channel: number; m: ModuleDesc; id: string; w: number; color: string }) {
  return (
    <span className="mh-corner" style={{ borderColor: color, background: `${color}26` }}>
      <Pick channel={channel} m={m} id={id} />
      <b>{Math.round(w * 100)} %</b>
    </span>
  );
}

/** Le pavé de l'orbe de la maquette : le point (au doigt ou en orbite) et sa trace. */
function OrbPad({ channel, m }: { channel: number; m: ModuleDesc }) {
  const { get, set } = useInst(channel, m);
  const status = useStatus(channel);
  const cv = useRef<HTMLCanvasElement>(null);
  const trail = useRef<Pt[]>([]);
  const drag = useRef(false);
  const px = status[0] ?? get("morphx") / 100, py = status[1] ?? get("morphy") / 100;
  const qx = status[4] ?? 0, qy = status[5] ?? 0;
  useEffect(() => {
    const c = cv.current, g = c?.getContext("2d");
    if (!c || !g) return;
    const W = c.width, H = c.height;
    g.clearRect(0, 0, W, H);
    g.strokeStyle = "rgba(239,234,255,0.12)"; g.lineWidth = 1;
    g.beginPath(); g.moveTo(W / 2, 0); g.lineTo(W / 2, H); g.moveTo(0, H / 2); g.lineTo(W, H / 2); g.stroke();
    const X = ((px + 1) / 2) * W, Y = (1 - (py + 1) / 2) * H;
    const tr = trail.current; tr.push([X, Y]); if (tr.length > 60) tr.shift();
    g.setLineDash([3, 5]); g.strokeStyle = "rgba(239,234,255,0.45)";
    g.beginPath(); tr.forEach(([x, y], i) => (i ? g.lineTo(x, y) : g.moveTo(x, y))); g.stroke(); g.setLineDash([]);
    const cx = ((get("morphx") / 100 + 1) / 2) * W, cy = (1 - (get("morphy") / 100 + 1) / 2) * H;
    g.fillStyle = "rgba(239,234,255,0.7)"; g.beginPath(); g.arc(cx, cy, 4, 0, Math.PI * 2); g.fill();
    if (get("o3size") > 0.5) { g.fillStyle = MYC.cyan; g.beginPath(); g.arc(((qx + 1) / 2) * W, (1 - (qy + 1) / 2) * H, 5, 0, Math.PI * 2); g.fill(); }
    g.fillStyle = MYC.acid; g.shadowColor = MYC.acid; g.shadowBlur = 12; g.beginPath(); g.arc(X, Y, 9, 0, Math.PI * 2); g.fill(); g.shadowBlur = 0;
    g.strokeStyle = "rgba(255,61,242,0.6)"; g.beginPath(); g.arc(X, Y, 16, 0, Math.PI * 2); g.stroke();
  });
  const put = (e: React.PointerEvent) => {
    const r = (e.currentTarget as HTMLElement).getBoundingClientRect();
    set("morphx", Math.round(Math.max(-1, Math.min(1, ((e.clientX - r.left) / r.width) * 2 - 1)) * 100));
    set("morphy", Math.round(Math.max(-1, Math.min(1, 1 - ((e.clientY - r.top) / r.height) * 2)) * 100));
  };
  return (
    <div className="mh-orbpad">
      <canvas ref={cv} width={240} height={200}
        onPointerDown={(e) => { e.preventDefault(); (e.currentTarget as HTMLElement).setPointerCapture(e.pointerId); drag.current = true; put(e); }}
        onPointerMove={(e) => { if (drag.current) put(e); }} onPointerUp={() => { drag.current = false; }} onPointerCancel={() => { drag.current = false; }}
        title="Tenir et glisser : le point pousse les gestes des quatre coins" />
    </div>
  );
}
