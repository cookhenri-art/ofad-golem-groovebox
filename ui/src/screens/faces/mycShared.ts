// Groovebox — OFAD — AGPL-3.0-or-later
// Mycélium : couleurs et lecture / écriture des réglages, communes à la page d'accueil et aux autres pages.

import { actions, useStore } from "../../engine/store";
import { toNorm, toPlain } from "../../engine/params";
import type { ModuleDesc } from "../../engine/protocol";
import { paramAddress } from "../../controls/bindings";

/** Couleurs psytrance du réseau (maquette validée par Henrico). */
export const MYC = { magenta: "#ff3df2", cyan: "#22e6ff", acid: "#b6ff3b", violet: "#9b6bff", orange: "#ffb02e", deep: "#0d0a1f", deep2: "#171233" };
export const CH_COLORS = [MYC.magenta, MYC.cyan, MYC.acid];
export const GESTE_COLORS = [MYC.magenta, MYC.cyan, MYC.acid, MYC.violet, MYC.orange];

/** Lecture et écriture des réglages de la piste (valeurs réelles, et normalisées pour les boutons). */
export function useInst(channel: number, m: ModuleDesc) {
  const values = useStore((s) => s.channels[channel]?.inst);
  const idx = (id: string) => m.params.findIndex((p) => p.id === id);
  const get = (id: string) => {
    const i = idx(id);
    return i < 0 || !values ? 0 : toPlain(m.params[i], values[i] ?? 0);
  };
  const norm = (id: string) => { const i = idx(id); return i < 0 || !values ? 0 : values[i] ?? 0; };
  const set = (id: string, plain: number) => {
    const i = idx(id);
    if (i >= 0) actions.setParam(paramAddress(channel, "inst", 0, i), toNorm(m.params[i], plain));
  };
  const setNorm = (id: string, n: number) => {
    const i = idx(id);
    if (i >= 0) actions.setParam(paramAddress(channel, "inst", 0, i), Math.max(0, Math.min(1, n)));
  };
  const choice = (id: string) => { const i = idx(id); const p = i >= 0 ? m.params[i] : undefined; return p?.choices?.[Math.round(get(id))] ?? ""; };
  const desc = (id: string) => { const i = idx(id); return i >= 0 ? m.params[i] : undefined; };
  return { get, set, norm, setNorm, choice, desc };
}

export function useStatus(channel: number) {
  return useStore((s) => (s.focus === channel ? s.tick.inst : undefined)) ?? [];
}

/** Ce que touche une cible des liens des gestes (pour allumer le réseau). */
export type NetPart = "spark" | "c1" | "c2" | "c3" | "fm" | "gen" | "mem" | "intric" | "out" | "orb";
export function partOfDest(d: number): NetPart | null {
  if (d <= 0) return null;
  if (d === 1) return "c1";
  if (d <= 6) return "spark";
  if (d <= 42) return (["c1", "c2", "c3"] as NetPart[])[Math.floor((d - 7) / 12)];
  if (d <= 45) return "fm";
  if (d === 46) return "gen";
  if (d === 47) return "intric";
  if (d === 48) return "mem";
  return "out";
}
