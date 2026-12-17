// Groovebox — OFAD — AGPL-3.0-or-later
// Soleil Noir (1.8) : l'écran « système solaire ». Le soleil noir et sa couronne, une planète par harmonique
// (images rendues en 3D, embarquées dans ui/public/soleil/), leurs orbites et leurs traînées ; à droite l'essaim
// (les voix se resserrent selon le couplage : modèle de Kuramoto, comme le moteur) ; en bas la courbe tournante.
// Le dessin est calculé depuis les RÉGLAGES (nombre d'harmoniques, vitesse, rapports, poids, couplage…) : il
// montre ce que le son va faire, pas une lecture de l'état du moteur. 30 images par seconde au plus.

import { useEffect, useRef } from "react";
import { useStore } from "../../engine/store";
import { toPlain } from "../../engine/params";
import type { ModuleDesc } from "../../engine/protocol";
import { translate } from "../../i18n";

const tr = (t: string) => (document.documentElement.lang === "en" ? translate(t) : t);
const RATIOS = [1, 2, 1.5, 4, 3, 0.5];
const NP = 12;
const RINGED = new Set([4, 8]);                 // planètes à anneaux (image plus large : 5,4 rayons au lieu de 2,5)
// teinte de l'orbite et de la traînée de chaque planète
const HUES = ["#ff7a3a", "#ffb36b", "#6fd6ff", "#ff9a7a", "#d49bff", "#b8f0ff", "#8affd0", "#ffe07a", "#ff8fa8", "#9ba8ff", "#ffb8e6", "#7ae6f0"];
const ORDER = [1, 2, 0, 4, 5, 3, 8, 6, 9, 7, 10, 11]; // ordre des planètes du centre vers le bord

function load(src: string) { const i = new Image(); i.src = src; return i; }

export function SoleilScreen({ channel, module: m }: { channel: number; module: ModuleDesc }) {
  const values = useStore((s) => s.channels[channel]?.inst);
  const cv = useRef<HTMLCanvasElement>(null);
  const box = useRef<HTMLDivElement>(null);
  const vref = useRef<(id: string) => number>(() => 0);
  vref.current = (id: string) => {
    const i = m.params.findIndex((p) => p.id === id);
    return i < 0 || !values ? 0 : toPlain(m.params[i], values[i] ?? 0);
  };

  useEffect(() => {
    const c = cv.current, b = box.current;
    const g = c?.getContext("2d");
    if (!c || !b || !g) return;
    const sun = load("soleil/sun.webp"), neb = load("soleil/neb.webp");
    const pl = Array.from({ length: NP }, (_, i) => load(`soleil/p${i}.webp`));
    const ok = (i: HTMLImageElement) => i.complete && i.naturalWidth > 0;
    let W = 0, H = 0, raf = 0, last = performance.now(), t = 0, skip = false;
    const fit = () => {
      const dpr = Math.min(2, window.devicePixelRatio || 1);
      W = Math.max(200, b.clientWidth); H = Math.max(150, b.clientHeight);
      c.width = W * dpr; c.height = H * dpr; c.style.width = `${W}px`; c.style.height = `${H}px`;
      g.setTransform(dpr, 0, 0, dpr, 0, 0);
    };
    fit();
    const rnd = (n: number) => { const x = Math.sin(n * 127.1) * 43758.5453; return x - Math.floor(x); };
    const stars = Array.from({ length: 170 }, (_, i) => ({ x: rnd(i + 1), y: rnd(i + 71), s: 0.4 + 1.3 * rnd(i + 151) ** 3, p: rnd(i + 311) * 6.28, c: i % 7 === 0 ? "#ffd9a8" : i % 5 === 0 ? "#a8d8ff" : "#ffffff" }));
    const NS = 9;
    const sw = Array.from({ length: NS }, (_, i) => ({ ph: (i / NS) * 6.2832 + 0.4 * Math.sin(i * 7.3), f: Math.sin(i * 12.9898) }));
    const reduce = window.matchMedia?.("(prefers-reduced-motion: reduce)").matches ?? false;

    const draw = (now: number) => {
      raf = requestAnimationFrame(draw);
      skip = !skip; if (skip) return;                       // une image sur deux : le son passe avant le dessin
      if (Math.abs(b.clientWidth - W) > 1 || Math.abs(b.clientHeight - H) > 1) fit();
      const dt = reduce ? 0 : Math.min(0.1, (now - last) / 1000); last = now; t += dt;
      const v = vref.current;
      const hn = Math.max(1, Math.min(24, Math.round(v("hn"))));
      const rate = v("orbrate"), mode = Math.round(v("orbmode")), depth = v("orbdepth") / 100, slope = v("slope");
      const nSw = Math.max(1, Math.min(NS, Math.round(v("swarm")))), couple = v("couple") / 100, radius = v("radius");
      const drive = v("drive") / 100, rot = v("rot"), curve = Math.round(v("curve")), energy = v("energy") / 100;

      // ---- fond : nébuleuse, étoiles
      g.globalCompositeOperation = "source-over";
      g.fillStyle = "#06040f"; g.fillRect(0, 0, W, H);
      if (ok(neb)) {
        const k = Math.max(W / neb.naturalWidth, H / neb.naturalHeight), nw = neb.naturalWidth * k, nh = neb.naturalHeight * k;
        g.globalAlpha = 0.85; g.drawImage(neb, (W - nw) / 2, (H - nh) / 2, nw, nh); g.globalAlpha = 1;
      }
      for (const s of stars) {
        g.globalAlpha = 0.35 + 0.65 * (0.5 + 0.5 * Math.sin(t * 1.3 + s.p));
        g.fillStyle = s.c; g.beginPath(); g.arc(s.x * W, s.y * H, s.s, 0, 7); g.fill();
      }
      g.globalAlpha = 1;

      // ---- système : orbites inclinées, planètes derrière puis devant le soleil
      const cx = W * 0.44, cy = H * 0.5, R0 = Math.min(H * 0.105, W * 0.06);
      const tilt = 0.34, r1 = R0 * 2.0, maxR = Math.min(W * 0.36, (H * 0.47) / tilt);
      const P = [] as { x: number; y: number; a: number; r: number; w: number; k: number }[];
      for (let k = 1; k <= hn; k++) {
        const r = r1 + (maxR - r1) * ((k - 0.4) / (hn + 0.2));
        const w = Math.pow(1 / k, Math.max(0, slope));
        const ratio = mode === 1 ? RATIOS[(k - 1) % 6] / (1 + Math.floor((k - 1) / 6)) : 1 + (k - 1) * 0.35;
        const a = t * rate * 0.22 * ratio + k * 2.4;
        P.push({ x: cx + Math.cos(a) * r, y: cy + Math.sin(a) * r * tilt, a, r, w, k });
        const col = HUES[ORDER[(k - 1) % NP]];
        g.strokeStyle = col; g.globalAlpha = 0.1 + 0.16 * w; g.lineWidth = 1;
        g.beginPath(); g.ellipse(cx, cy, r, r * tilt, 0, 0, Math.PI * 2); g.stroke();
        // traînée : l'arc que la planète vient de parcourir, qui s'éteint
        g.globalCompositeOperation = "lighter"; g.lineCap = "round";
        const len = Math.min(1.4, 0.25 + rate * ratio * 0.12) * (0.4 + depth);
        for (let s = 0; s < 10; s++) {
          g.globalAlpha = 0.34 * (1 - s / 10) * (0.5 + 0.5 * w); g.lineWidth = (2.4 + 3 * w) * (1 - s / 12);
          g.beginPath(); g.ellipse(cx, cy, r, r * tilt, 0, a - (len * (s + 1)) / 10, a - (len * s) / 10); g.stroke();
        }
        g.globalCompositeOperation = "source-over"; g.globalAlpha = 1;
      }
      const planet = (q: (typeof P)[number]) => {
        const id = ORDER[(q.k - 1) % NP], im = pl[id], ring = RINGED.has(id);
        const near = 0.86 + 0.14 * Math.sin(q.a);                // un peu plus grosse quand elle passe devant
        const rad = Math.max(5, H * 0.042 * (0.62 + 0.9 * q.w * (0.6 + 0.4 * depth)) * near);
        if (!ok(im)) { g.fillStyle = HUES[id]; g.beginPath(); g.arc(q.x, q.y, rad, 0, 7); g.fill(); return; }
        const size = rad * 2 * (ring ? 5.4 / 2 : 2.5 / 2);
        g.save(); g.translate(q.x, q.y);
        if (ring) { if (q.x < cx) g.scale(-1, 1); }               // anneaux : on retourne seulement l'image, côté éclairé vers le soleil
        else g.rotate(Math.atan2(cy - q.y, cx - q.x) - Math.PI);   // le côté éclairé (à gauche de l'image) regarde le soleil
        g.drawImage(im, -size / 2, -size / 2, size, size); g.restore();
      };
      P.filter((q) => Math.sin(q.a) < 0).sort((a, b2) => a.y - b2.y).forEach(planet);
      // ---- le soleil noir : couronne qui respire avec l'énergie, tourne très lentement
      const ss = R0 * 9 * (1 + 0.035 * Math.sin(t * 1.7) * (0.5 + energy));
      if (ok(sun)) {
        g.save(); g.translate(cx, cy); g.rotate(t * 0.015);
        g.globalCompositeOperation = "lighter"; g.globalAlpha = 0.55 + 0.4 * energy; g.drawImage(sun, -ss / 2, -ss / 2, ss, ss);
        g.globalCompositeOperation = "source-over"; g.globalAlpha = 1; g.drawImage(sun, -ss / 2, -ss / 2, ss, ss);
        g.restore();
      } else { g.fillStyle = "#000"; g.beginPath(); g.arc(cx, cy, R0, 0, 7); g.fill(); }
      P.filter((q) => Math.sin(q.a) >= 0).sort((a, b2) => a.y - b2.y).forEach(planet);

      // ---- essaim : les voix sur leur cercle, attirées vers la phase moyenne
      const sx = W * 0.885, sy = H * 0.44, sr = Math.min(W * 0.075, H * 0.27);
      let S = 0, C = 0;
      for (let i = 0; i < nSw; i++) { S += Math.sin(sw[i].ph); C += Math.cos(sw[i].ph); }
      S /= nSw; C /= nSw;
      const K = 0.5 + couple * couple * 9;
      for (let i = 0; i < nSw; i++) { const o = sw[i], th = o.ph; o.ph += (1.1 + (radius / 100) * 3 * o.f + K * (S * Math.cos(th) - C * Math.sin(th))) * dt; }
      const coh = Math.hypot(S, C), mean = Math.atan2(S, C);
      const halo = g.createRadialGradient(sx, sy, 0, sx, sy, sr * 1.5);
      halo.addColorStop(0, `rgba(120, 220, 255, ${0.1 + 0.25 * coh})`); halo.addColorStop(1, "rgba(120, 220, 255, 0)");
      g.fillStyle = halo; g.beginPath(); g.arc(sx, sy, sr * 1.5, 0, 7); g.fill();
      g.strokeStyle = "rgba(160, 225, 255, 0.4)"; g.lineWidth = 1; g.beginPath(); g.arc(sx, sy, sr, 0, 7); g.stroke();
      g.globalCompositeOperation = "lighter";
      g.strokeStyle = "#ff7ad6"; g.lineWidth = 3; g.lineCap = "round"; g.globalAlpha = 0.9;   // flèche de cohésion
      g.beginPath(); g.moveTo(sx, sy); g.lineTo(sx + Math.cos(mean) * sr * coh, sy + Math.sin(mean) * sr * coh); g.stroke();
      for (let i = 0; i < nSw; i++) {
        const a = sw[i].ph, x = sx + Math.cos(a) * sr, y = sy + Math.sin(a) * sr;
        const gl = g.createRadialGradient(x, y, 0, x, y, 11);
        gl.addColorStop(0, "rgba(255,255,255,1)"); gl.addColorStop(0.25, "rgba(120, 225, 255, 0.9)"); gl.addColorStop(1, "rgba(120, 225, 255, 0)");
        g.globalAlpha = 1; g.fillStyle = gl; g.beginPath(); g.arc(x, y, 11, 0, 7); g.fill();
      }
      g.globalCompositeOperation = "source-over"; g.globalAlpha = 1;
      g.fillStyle = "rgba(220, 240, 255, 0.92)"; g.font = "600 11px ui-sans-serif, system-ui, sans-serif"; g.textAlign = "center";
      g.fillText(`${tr("Essaim")} · ${Math.round(coh * 100)} %`, sx, sy + sr + 24);

      // ---- courbe tournante : ruban lumineux en bas à gauche
      const bx = W * 0.03, bw = W * 0.17, by = H * 0.8, bh = H * 0.085;
      const grad = g.createLinearGradient(bx, 0, bx + bw, 0);
      grad.addColorStop(0, "#6fd6ff"); grad.addColorStop(0.5, "#ff7ad6"); grad.addColorStop(1, "#ffc24a");
      g.globalCompositeOperation = "lighter"; g.lineJoin = "round";
      for (const [lw, al] of [[7, 0.22], [2.2, 1]] as const) {
        g.strokeStyle = grad; g.lineWidth = lw; g.globalAlpha = al; g.beginPath();
        for (let i = 0; i <= 80; i++) {
          const x = (i / 80) * 2 - 1, th = t * rot * 2 * Math.PI, d = 0.25 + drive;
          let y = curve === 1 ? 0.7 * Math.sin(2 * d * Math.PI * x * 1.28 + th) + 0.3 * Math.sin(4 * d * Math.PI * x * 1.28 - 2 * th) : Math.sin(Math.PI * x + th);
          y = Math.tanh((0.7 + 4 * drive) * y);
          const px = bx + (i / 80) * bw, py = by - y * bh;
          if (i) g.lineTo(px, py); else g.moveTo(px, py);
        }
        g.stroke();
      }
      g.globalCompositeOperation = "source-over"; g.globalAlpha = 1;
      g.fillStyle = "rgba(255, 235, 215, 0.92)"; g.textAlign = "left"; g.fillText(tr("Courbe tournante"), bx, by + bh + 22);
    };
    raf = requestAnimationFrame(draw);
    return () => { cancelAnimationFrame(raf); };
  }, []);

  return <div ref={box} className="soleil-screen"><canvas ref={cv} role="img" aria-label="Soleil noir, planètes des harmoniques sur leurs orbites, essaim et courbe tournante" /></div>;
}
