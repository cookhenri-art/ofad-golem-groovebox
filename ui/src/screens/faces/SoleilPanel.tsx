// Groovebox — OFAD — AGPL-3.0-or-later
// Soleil Noir (1.8) : l'écran « éclipse ». Un soleil noir au centre, une couronne d'or ; autour, une orbite par
// harmonique (leur nombre, leur vitesse, leurs rapports et leur poids viennent des réglages) ; à droite, l'essaim
// (les voix se resserrent selon le couplage, comme dans le moteur : modèle de Kuramoto) ; en bas, la courbe
// tournante. C'est une image calculée depuis les RÉGLAGES (pas une lecture de l'état du moteur) : elle montre
// ce que le son va faire, pas ce qu'il fait à l'instant.

import { useEffect, useRef } from "react";
import { useStore } from "../../engine/store";
import { toPlain } from "../../engine/params";
import type { ModuleDesc } from "../../engine/protocol";

const RATIOS = [1, 2, 1.5, 4, 3, 0.5];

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
    let W = 0, H = 0, raf = 0, last = performance.now(), t = 0;
    const fit = () => {
      const dpr = Math.min(2, window.devicePixelRatio || 1);
      W = Math.max(200, b.clientWidth); H = Math.max(150, b.clientHeight);
      c.width = W * dpr; c.height = H * dpr; c.style.width = `${W}px`; c.style.height = `${H}px`;
      g.setTransform(dpr, 0, 0, dpr, 0, 0);
    };
    fit();
    const NS = 9;
    const sw = Array.from({ length: NS }, (_, i) => ({ ph: (i / NS) * 6.2832 + 0.4 * Math.sin(i * 7.3), f: Math.sin(i * 12.9898) }));
    const draw = (now: number) => {
      if (Math.abs(b.clientWidth - W) > 1 || Math.abs(b.clientHeight - H) > 1) fit();
      const dt = Math.min(0.05, (now - last) / 1000); last = now; t += dt;
      const v = vref.current;
      const hn = Math.max(1, Math.min(24, Math.round(v("hn"))));
      const rate = v("orbrate"), mode = Math.round(v("orbmode")), depth = v("orbdepth") / 100, slope = v("slope");
      const nSw = Math.max(1, Math.min(NS, Math.round(v("swarm")))), couple = v("couple") / 100, radius = v("radius");
      const drive = v("drive") / 100, rot = v("rot"), curve = Math.round(v("curve"));
      const energy = v("energy") / 100;
      g.clearRect(0, 0, W, H);
      // fond : ciel d'ivoire, une lueur chaude derrière le soleil
      const cx = W * 0.4, cy = H * 0.5, R0 = Math.min(H * 0.15, W * 0.08);
      const bg = g.createRadialGradient(cx, cy, R0 * 0.8, cx, cy, Math.max(W, H) * 0.7);
      bg.addColorStop(0, "rgba(255, 214, 120, 0.55)"); bg.addColorStop(0.35, "rgba(240, 190, 110, 0.16)"); bg.addColorStop(1, "rgba(240, 230, 205, 0)");
      g.fillStyle = bg; g.fillRect(0, 0, W, H);
      // orbites : ellipses inclinées, une par harmonique
      const tilt = 0.36, maxR = Math.min(W * 0.34, H * 0.47 / tilt);
      for (let k = 1; k <= hn; k++) {
        const r = R0 * 1.55 + (maxR - R0 * 1.55) * (k / (hn + 0.6));
        const w = Math.pow(1 / k, Math.max(0, slope)); // poids de l'harmonique
        g.beginPath(); g.ellipse(cx, cy, r, r * tilt, 0, 0, Math.PI * 2);
        g.strokeStyle = `rgba(40, 28, 12, ${0.2 + 0.3 * w})`; g.lineWidth = 0.8 + depth * 0.8 * w; g.stroke();
        const ratio = mode === 1 ? RATIOS[(k - 1) % 6] / (1 + Math.floor((k - 1) / 6)) : k;
        const a = t * rate * 0.5 * ratio * 0.6 + k * 1.7;
        const x = cx + Math.cos(a) * r, y = cy + Math.sin(a) * r * tilt;
        const behind = Math.sin(a) < 0 && Math.abs(Math.cos(a)) < R0 / r; // passe derrière le soleil
        if (behind) continue;
        const s = 2.2 + 4.2 * w * (0.5 + depth * 0.5);
        const halo = g.createRadialGradient(x, y, 0, x, y, s * 3);
        halo.addColorStop(0, "rgba(255, 190, 60, 0.9)"); halo.addColorStop(1, "rgba(255, 190, 60, 0)");
        g.fillStyle = halo; g.beginPath(); g.arc(x, y, s * 3, 0, 7); g.fill();
        g.fillStyle = "#1a1208"; g.beginPath(); g.arc(x, y, s, 0, 7); g.fill();
      }
      // couronne
      const pulse = 1 + 0.04 * Math.sin(t * 2.2) * (0.4 + energy);
      const co = g.createRadialGradient(cx, cy, R0, cx, cy, R0 * 2.1 * pulse);
      co.addColorStop(0, "rgba(255, 196, 70, 0.95)"); co.addColorStop(0.18, "rgba(255, 170, 40, 0.55)"); co.addColorStop(1, "rgba(255, 170, 40, 0)");
      g.fillStyle = co; g.beginPath(); g.arc(cx, cy, R0 * 2.1 * pulse, 0, 7); g.fill();
      for (let i = 0; i < 36; i++) { // rayons
        const a = (i / 36) * Math.PI * 2 + t * 0.03, l = R0 * (1.25 + 0.35 * Math.abs(Math.sin(i * 2.3 + t * 0.6)) * (0.5 + energy));
        g.strokeStyle = "rgba(255, 176, 50, 0.55)"; g.lineWidth = 1.1; g.beginPath();
        g.moveTo(cx + Math.cos(a) * R0 * 1.04, cy + Math.sin(a) * R0 * 1.04); g.lineTo(cx + Math.cos(a) * l, cy + Math.sin(a) * l); g.stroke();
      }
      g.fillStyle = "#0b0805"; g.beginPath(); g.arc(cx, cy, R0, 0, 7); g.fill();
      g.strokeStyle = "rgba(255, 205, 100, 0.9)"; g.lineWidth = 1.4; g.beginPath(); g.arc(cx, cy, R0, 0, 7); g.stroke();
      // moitié avant des orbites (devant le soleil)
      for (let k = 1; k <= hn; k++) {
        const r = R0 * 1.55 + (maxR - R0 * 1.55) * (k / (hn + 0.6)), w = Math.pow(1 / k, Math.max(0, slope));
        const ratio = mode === 1 ? RATIOS[(k - 1) % 6] / (1 + Math.floor((k - 1) / 6)) : k;
        const a = t * rate * 0.5 * ratio * 0.6 + k * 1.7;
        if (!(Math.sin(a) < 0 && Math.abs(Math.cos(a)) < R0 / r)) continue;
        const s = 2.2 + 4.2 * w * (0.5 + depth * 0.5);
        g.fillStyle = "rgba(255, 190, 60, 0.35)"; g.beginPath(); g.arc(cx + Math.cos(a) * r, cy + Math.sin(a) * r * tilt, s, 0, 7); g.fill();
      }
      // essaim : cercle à droite, phases couplées (Kuramoto à champ moyen)
      const sx = W * 0.82, sy = H * 0.46, sr = Math.min(W * 0.11, H * 0.3);
      g.strokeStyle = "rgba(40, 28, 12, 0.35)"; g.lineWidth = 1; g.beginPath(); g.arc(sx, sy, sr, 0, 7); g.stroke();
      g.strokeStyle = "rgba(40, 28, 12, 0.12)"; g.beginPath(); g.arc(sx, sy, sr * 0.5, 0, 7); g.stroke();
      let S = 0, C = 0;
      for (let i = 0; i < nSw; i++) { S += Math.sin(sw[i].ph); C += Math.cos(sw[i].ph); }
      S /= nSw; C /= nSw;
            const K = 0.5 + couple * couple * 9;
      for (let i = 0; i < nSw; i++) {
        const o = sw[i], th = o.ph;
        o.ph += (1.1 + (radius / 100) * 3 * o.f + K * (S * Math.cos(th) - C * Math.sin(th))) * dt;
      }
      for (let i = 0; i < nSw; i++) {
        const a = sw[i].ph;
        g.fillStyle = "#1a1208"; g.beginPath(); g.arc(sx + Math.cos(a) * sr, sy + Math.sin(a) * sr, 4, 0, 7); g.fill();
        g.fillStyle = "rgba(255, 190, 60, 0.9)"; g.beginPath(); g.arc(sx + Math.cos(a) * sr, sy + Math.sin(a) * sr, 1.8, 0, 7); g.fill();
      }
      const coh = Math.hypot(S, C), mean = Math.atan2(S, C);
      g.strokeStyle = "rgba(200, 120, 10, 0.95)"; g.lineWidth = 2.2; g.beginPath(); g.moveTo(sx, sy);
      g.lineTo(sx + Math.cos(mean) * sr * coh, sy + Math.sin(mean) * sr * coh); g.stroke();
      g.fillStyle = "rgba(40, 28, 12, 0.7)"; g.font = "9.5px ui-sans-serif, system-ui"; g.textAlign = "center";
      g.fillText(`ESSAIM · cohésion ${Math.round(coh * 100)} %`, sx, sy + sr + 16);
      // courbe tournante (bandeau en bas à gauche)
      const bx = W * 0.04, bw = W * 0.2, by = H * 0.86, bh = H * 0.07;
      g.strokeStyle = "rgba(40, 28, 12, 0.7)"; g.lineWidth = 1.4; g.beginPath();
      for (let i = 0; i <= 60; i++) {
        const x = (i / 60) * 2 - 1, th = t * rot * 2 * Math.PI;
        let y = curve === 1 ? 0.7 * Math.sin(2 * (0.2 + drive) * Math.PI * x * 1.28 + th) + 0.3 * Math.sin(4 * (0.2 + drive) * Math.PI * x * 1.28 - 2 * th)
          : Math.sin(Math.PI * x + th);
        y = Math.tanh((0.6 + 4 * drive) * y);
        const px = bx + (i / 60) * bw, py = by - y * bh;
        i ? g.lineTo(px, py) : g.moveTo(px, py);
      }
      g.stroke();
      g.fillStyle = "rgba(40, 28, 12, 0.7)"; g.textAlign = "left"; g.fillText("COURBE TOURNANTE", bx, by + bh + 14);
      raf = requestAnimationFrame(draw);
    };
    raf = requestAnimationFrame(draw);
    return () => { cancelAnimationFrame(raf); };
  }, []);

  return <div ref={box} className="soleil-screen"><canvas ref={cv} role="img" aria-label="Soleil noir, orbites des harmoniques et essaim" /></div>;
}
