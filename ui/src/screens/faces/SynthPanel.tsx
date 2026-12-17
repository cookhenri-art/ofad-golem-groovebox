// Groovebox — OFAD — AGPL-3.0-or-later
// Façades « comme la vraie machine » : chaque instrument décrit son panneau (layouts.ts) en
// sections disposées comme sur la machine dont il reprend l'architecture — boutons rotatifs,
// gros bouton de coupure, curseurs, interrupteurs à LED, sélecteurs à plusieurs positions,
// banques (bus de modulation 1 / 2…). L'aspect évoque la famille de machines (couleurs, joues
// en bois, curseurs…) sans reprendre de nom, de logo ni de dessin d'origine.
// Chaque commande se comporte comme un encodeur : glisser, molette, double-clic, clic droit
// (valeur exacte, modulation, MIDI), verrous de pas et de scène.

import { createContext, Fragment, useContext, useEffect, useLayoutEffect, useRef, useState, type ReactNode } from "react";
import type { ModuleDesc } from "../../engine/protocol";
import { paramAddress, useParam } from "../../controls/bindings";
import { Encoder, ParamMenuZone, type EncoderBinding } from "../../controls/Encoder";
import { makeSectionMenu, SectionMenuContext, SectionMenuRow } from "../../controls/sectionMenu";
import { useValueDrag } from "../../controls/useValueDrag";
import { SectionVisual } from "../ModuleView";
import { actions, useStore } from "../../engine/store";
import { knobVars, type KnobName } from "../../skin/skins";
import { StepStrip } from "./StepStrip";
import { StepsChoice } from "./StepsChoice";
import { AccentKnob, ElektronPages, KitColumns, PadSoundKnobs, StepKeys } from "./KitPanels";
import { MatrixPanel, StepsEditor } from "./MatrixPanel";
import { OctaPanel } from "./OctaPanel";
import { WaveScanPanel } from "./WaveScanPanel";
import { SoleilScreen } from "./SoleilPanel";
import { OrbiterPanel, OrbWavesPanel } from "./OrbiterPanel";
import { GlutaLane, GlutaOsc, GlutaPad } from "./GlutaPanel";
import { GoodDocMix, GoodDocOsc, GoodDocRoute } from "./GoodDocPanel";
import { Gd2Chain, Gd2Env, Gd2Lfo, Gd2Mix, Gd2ModeKnobs, Gd2Osc } from "./Gd2Panel";
import { Gd2TableEditor } from "./Gd2TableEditor";
import { MtChannels, MtKit, MtShape } from "./MtPanel";
import { KfBrowser, KfDisplay, KfLayers, KfModule, KfRack, KfTop } from "./KfPanel";
import { GamerAkai, GamerTv } from "./GamerPanel";
import { CrocCorners, CrocOrb, CrocOrbPage, CrocSteps, CrocWav } from "./CrocPanel";
import { MycGate, MycGestes, MycLinks, MycOrbPage, MycPattern, MycSample } from "./MyceliumPanel";
import { MycEnv, MycGenWarn, MycHome, MycNet } from "./MycHome";
import { OrbitoriumPanel } from "./OrbitoriumPanel";
import { DfamSeqPanel, DfamTransport } from "./DfamPanel";
import { ImpactOut, ImpactStrips } from "./ImpactPanel";
import { NervePads } from "./NervePanel";
import { VocBandsPanel, VocSourcePanel } from "./VocoderPanel";
import { BigWave, ZonePads } from "./SamplerPanels";
import { BigKnobView } from "./BigKnob";
import { Fm4AlgoPanel, FmAlgoPanel, setGroupBank, useGroupBank } from "./FmPanels";
import { MaskPanel } from "./DronePanels";
import { Fm1Firmware, Fm1Panel } from "./FmPlayerPanel";
import { figureChoiceGroups } from "./orbiCircle";

/** Sections particulières (autre chose que des commandes de réglage). */
const CUSTOM: Record<string, (p: { channel: number; module: ModuleDesc; args: string[] }) => ReactNode> = {
  matrix: ({ channel, module }) => <MatrixPanel channel={channel} module={module} />,
  octa: ({ channel, module }) => <OctaPanel channel={channel} module={module} />,
  // « steps:préfixe:longueur » — pas d'un LFO à pas, transposition / vélocité de l'arpège
  steps: ({ channel, module, args }) => <StepsEditor channel={channel} module={module} prefix={args[0] ?? ""} count={args[1]} />,
  steps303: () => <StepsChoice kind="synth"><StepStrip /></StepsChoice>,
  elektron: ({ channel, module }) => <ElektronPages channel={channel} module={module} />,
  // « kitcols:3 » : trois boutons au plus par instrument (le pad choisi a tous ses réglages au-dessus)
  kitcols: ({ channel, module, args }) => <KitColumns channel={channel} module={module} max={args[0] ? Number(args[0]) : undefined} />,
  stepkeys8: () => <StepsChoice kind="drum"><StepKeys palette="boum" /></StepsChoice>,
  stepkeys9: () => <StepsChoice kind="drum"><StepKeys palette="club" /></StepsChoice>,
  stepkeysR: () => <StepsChoice kind="drum"><StepKeys palette="machine" /></StepsChoice>,
  accent: () => <AccentKnob />,
  vu: ({ channel }) => <FaceVu channel={channel} />,
  wavescan: ({ channel, module }) => <WaveScanPanel channel={channel} module={module} />,
  orbiter: ({ channel, module }) => <OrbiterPanel channel={channel} module={module} />,
  // 1.8 : Soleil Noir — l'écran « éclipse » (orbites, essaim, courbe tournante)
  soleilscreen: ({ channel, module }) => <SoleilScreen channel={channel} module={module} />,
  // v0.47 : Glutamake — pavé de la physique, écran d'un oscillateur (« glutaosc:1 »), couloir (« glutalane:a »)
  // 1.3 : Gamer Lover — téléviseur à tube qui suit la puce, cartouches de choix de la puce
  gamertv: ({ channel, module }) => <GamerTv channel={channel} module={module} />,
  gamerakai: ({ channel, module }) => <GamerAkai channel={channel} module={module} />,
  glutapad: ({ channel, module }) => <GlutaPad channel={channel} module={module} />,
  // 1.3 : Croc Glacé — pavé de l'ORB, quatre coins, couloir de 32 pas (« crocsteps:1 »), tables perso (WAV)
  crocorb: ({ channel, module }) => <CrocOrb channel={channel} module={module} />,
  croccorners: ({ channel, module }) => <CrocCorners channel={channel} module={module} />,
  crocorbpage: ({ channel, module }) => <CrocOrbPage channel={channel} module={module} />,
  crocsteps: ({ channel, module, args }) => <CrocSteps channel={channel} module={module} lane={args[0] ?? "1"} />,
  crocwav: ({ channel, module }) => <CrocWav channel={channel} module={module} />,
  // 28 nov. 2026 : Mycélium — réseau vivant, 16 gestes, liens d'un geste (« myclinks:3 »), page ORB
  mycnet: ({ channel, module }) => <MycNet channel={channel} module={module} />,
  // 28 nov. 2026 (après-midi) : page d'accueil de la maquette, enveloppes en onglets, générations muettes, couloirs
  mychome: ({ channel, module }) => <MycHome channel={channel} module={module} />,
  mycenv: ({ channel, module }) => <MycEnv channel={channel} module={module} />,
  mycgenwarn: ({ channel, module }) => <MycGenWarn channel={channel} module={module} />,
  mycsteps: ({ channel, module, args }) => <CrocSteps channel={channel} module={module} lane={args[0] ?? "1"} prefix="co" lfoPrefix="lf" stepBase={39} valueBase={43} />,
  mycgestes: ({ channel, module }) => <MycGestes channel={channel} module={module} />,
  myclinks: ({ channel, module, args }) => <MycLinks channel={channel} module={module} geste={args[0] ?? "1"} />,
  mycorbpage: ({ channel, module }) => <MycOrbPage channel={channel} module={module} />,
  mycpattern: ({ channel, module }) => <MycPattern channel={channel} module={module} />,
  mycsample: ({ channel, module }) => <MycSample channel={channel} module={module} />,
  // 29 nov. 2026 : Mycélium 2 — les 16 pas de l'autorythme du réseau
  mycgate: ({ channel, module }) => <MycGate channel={channel} module={module} />,
  // 28 nov. 2026 : Orbitorium (essai sur Club 90) : les sons de la batterie tournent sur des orbites
  orbitorium: ({ channel, module }) => <OrbitoriumPanel channel={channel} module={module} />,
  glutaosc: ({ channel, module, args }) => <GlutaOsc channel={channel} module={module} osc={args[0] ?? "1"} />,
  glutalane: ({ channel, module, args }) => <GlutaLane channel={channel} module={module} lane={args[0] ?? "a"} />,
  // v0.47 (maj. 5 nov.) : Good Doctor — écran d'un oscillateur (« gdosc:a »), schéma des sorties
  gdosc: ({ channel, module, args }) => <GoodDocOsc channel={channel} module={module} osc={args[0] ?? "a"} />,
  gdroute: ({ channel, module }) => <GoodDocRoute channel={channel} module={module} />,
  // 18 nov. : mélangeur de Good Doctor (A, B, C, sous-oscillateur, bruit côte à côte)
  gdmix: ({ channel, module }) => <GoodDocMix channel={channel} module={module} />,
  // après la 1.1 : Good Doctor 2 — écran et réglages du mode de l'oscillateur, enveloppes et LFO dessinés,
  // mélangeur, chaîne d'effets, éditeur de tables
  gd2osc: ({ channel, module, args }) => <Gd2Osc channel={channel} module={module} osc={args[0] ?? "a"} />,
  gd2modes: ({ channel, module, args }) => <Gd2ModeKnobs channel={channel} module={module} osc={args[0] ?? "a"} />,
  gd2env: ({ channel, module, args }) => <Gd2Env channel={channel} module={module} env={args[0] ?? "1"} />,
  gd2lfo: ({ channel, module, args }) => <Gd2Lfo channel={channel} module={module} lfo={args[0] ?? "1"} />,
  gd2mix: ({ channel, module }) => <Gd2Mix channel={channel} module={module} />,
  gd2chain: ({ channel, module }) => <Gd2Chain channel={channel} module={module} />,
  gd2editor: ({ channel, module }) => <Gd2TableEditor channel={channel} module={module} />,
  // après la 1.1 : Micro Tonnerre — les 8 canaux, l'allure du canal choisi, le kit en colonnes
  mtchans: ({ channel, module }) => <MtChannels channel={channel} module={module} />,
  mtshape: ({ channel, module }) => <MtShape channel={channel} module={module} />,
  mtkit: ({ channel, module }) => <MtKit channel={channel} module={module} />,
  // 1.2 : Kick Forge — bandeau, afficheur, couches, bibliothèque, rack et module choisi
  kftop: ({ channel, module }) => <KfTop channel={channel} module={module} />,
  kfdisplay: ({ channel, module, args }) => <KfDisplay channel={channel} module={module} top={args[0] === "top"} />,
  kflayers: ({ channel, module }) => <KfLayers channel={channel} module={module} />,
  kfbrowser: ({ channel, module }) => <KfBrowser channel={channel} module={module} />,
  kfrack: ({ channel, module }) => <KfRack channel={channel} module={module} />,
  kfmodule: ({ channel, module }) => <KfModule channel={channel} module={module} />,
  // v0.49 : FM Player — la machine émulée (écran, commandes, clavier) et la section du firmware
  fm1: ({ channel }) => <Fm1Panel channel={channel} />,
  fm1fw: ({ channel }) => <Fm1Firmware channel={channel} />,
  dfamseq: ({ channel, module }) => <DfamSeqPanel channel={channel} module={module} />,
  dfamtransport: ({ channel, module }) => <DfamTransport channel={channel} module={module} />,
  impstrips: ({ channel, module }) => <ImpactStrips channel={channel} module={module} />,
  impout: ({ channel, module }) => <ImpactOut channel={channel} module={module} />,
  stepkeysI: () => <StepsChoice kind="drum"><StepKeys palette="dragon" /></StepsChoice>,
  // 1.1 : réglages du son du pad choisi (remplace l'éditeur de motif de la batterie à échantillons)
  padsound: ({ channel, module }) => <PadSoundKnobs channel={channel} module={module} />,
  nervepads: ({ channel, module }) => <NervePads channel={channel} module={module} />,
  vocsrc: ({ channel, module }) => <VocSourcePanel channel={channel} module={module} />,
  vocbands: ({ channel, module }) => <VocBandsPanel channel={channel} module={module} />,
  // « orbwaves:a » : les ondes des deux générateurs du coin choisi
  orbwaves: ({ channel, module, args }) => <OrbWavesPanel channel={channel} module={module} corner={args[0] ?? ""} />,
  // « bigwave:zone3 » : forme d'onde en grand d'une section (« {n} » = zone choisie)
  bigwave: ({ channel, module, args }) => <BigWave channel={channel} module={module} sectionId={args[0] ?? ""} />,
  zonepads: ({ module, args }) => <ZonePads module={module} big={args[0] === "big"} />,
  fmalgo: ({ channel, module }) => <FmAlgoPanel channel={channel} module={module} />,
  fm4algo: ({ channel, module }) => <Fm4AlgoPanel channel={channel} module={module} />,
  bitmask: ({ channel, module }) => <MaskPanel channel={channel} module={module} />,
};

export type CtlKind = "knob" | "big" | "small" | "fader" | "toggle" | "switch" | "vswitch" | "screen" | "menu";

/** Façade à grandes inscriptions (v0.29) : noms et valeurs des boutons écrits hors du bouton. */
export const BigTextContext = createContext(false);

export interface Ctl {
  id: string;            // identifiant du réglage ; « {b} » est remplacé par la banque choisie
  k?: CtlKind;
  label?: string;        // libellé de façade (sinon celui du réglage)
  short?: string[];      // libellés courts des positions (interrupteurs)
  on?: number;           // interrupteur : position allumée (par défaut toute position autre que 0)
  bit?: number;          // interrupteur qui allume / éteint un bit de la valeur (chorus I et II cumulables)
  vcols?: number;        // 1.0 (6 nov.) : sélecteur vertical rangé sur n colonnes en façade « en flux » (téléphone)
  tip?: string;          // 1.3 : bulle d'aide (survol) qui explique la commande
  dimUnless?: DimRule; // 1.3 : commande grisée tant que le réglage id ne vaut pas eq (ex. vitesse libre hors tempo)
  /** 2 déc. 2026 : valeurs charnières (en unités du réglage) qui « accrochent » le bouton, avec leur nom affiché à la
      place du nombre (ex. départ de l'Orbitorium : 6,25 % = « 1 double ») ; entre deux, la valeur s'affiche normalement. */
  marks?: { v: number; name: string }[];
  /** 4 déc. 2026 : matière propre de ce bouton (façades d'après les maquettes : crème, ivoire, cuivre, laiton, bronze, noir) */
  knob?: KnobName;
}
/** Condition d'un réglage (valeur affichée : indice du choix, ou valeur moins le minimum). 28 nov. 2026 : « in » (une des
    valeurs), conditions multiples (any : l'une d'elles, all : toutes) et message propre (msg). */
export interface DimCond { id: string; eq?: number; in?: number[] }
export interface DimRule { id?: string; eq?: number; in?: number[]; any?: DimCond[]; all?: DimCond[]; msg?: string }
export type CtlSpec = string | Ctl | { stack: (string | Ctl)[] } | { gap: true };

export interface Panel {
  title: string;
  ctl: CtlSpec[];
  cols?: number;          // colonnes de la grille des commandes
  grow?: number;          // part de la largeur de la rangée
  visual?: string;        // identifiant d'une section de l'instrument : son graphique en petit écran
  banks?: { label: string; value: string }[]; // banques (« {b} » dans les identifiants)
  tone?: string;          // couleur propre de la section (bandeau, curseurs)
  custom?: string;        // section particulière (voir CUSTOM)
  copyExtra?: string[];   // réglages copiés avec la section sans être des boutons (ondes W de l'orbiteur, v0.39)
  wideLabels?: boolean;   // v0.43.6 : noms des boutons plus larges que le bouton (section aérée : noms entiers)
  bankGroup?: string;     // v0.44 : banque partagée par plusieurs sections (même opérateur choisi partout)
  bankAll?: boolean;      // 1.0 (6 nov.) : en façade « en flux » (téléphone), toutes les banques l'une sous l'autre, sans onglets
  flowCols?: number;      // 1.0 (6 nov.) : colonnes en façade « en flux » (sinon calculées)
}

/** 1.0 : la page est « en flux » (téléphone, ou PC agrandi) : sections à la suite, la façade défile. */
const FlowContext = createContext(false);

/** 4 déc. 2026 : rendu 3D de l'instrument en tête de page (image de ui/public/skin, « sk-… »), hauteur en pixels */
export interface FacePage { id: string; label: string; rows: Panel[][]; hero?: { img: string; h?: number; label?: string; pos?: string } }
export interface FaceLayout {
  theme: string;          // habillage : fatsub, five, chorus, pointe, onde, nappe, acid, boum, club, machine…
  pages: FacePage[];
  phonePages?: FacePage[]; // 1.3 (essai, Gamer Lover) : pages propres au téléphone (écran façon machine à pads)
  wheels?: boolean;       // molettes de hauteur et de modulation à gauche du clavier
  bigText?: boolean;      // noms et valeurs des boutons en grandes inscriptions, hors du bouton (v0.29)
}

const normCtl = (c: string | Ctl): Ctl => (typeof c === "string" ? { id: c } : c);

/** Une page de façade : ses rangées de sections. */
export function PanelPage({ channel, module: m, page, lane, bigText = false }: { channel: number; module: ModuleDesc; page: FacePage; lane: number; bigText?: boolean }) {
  // Le panneau garde ses proportions : il est mis à l'échelle pour tenir dans la façade.
  // v0.28, « Agrandir » (réglage gardé) : une page qui devrait être réduite sous la taille
  // normale pour tenir passe en grand — sections à la suite, passées à la ligne, et la façade
  // défile vers le bas. Une page qui tient déjà à sa taille normale garde sa disposition.
  const ref = useRef<HTMLDivElement>(null);
  // v0.46 fix20 : sur téléphone, toujours « grand » : les sections passent à la ligne et la façade défile
  const phone = useStore((s) => !!s.ui.phone);
  const big = useStore((s) => s.ui.faceBig) || phone;
  const [flow, setFlow] = useState(false);
  // v0.31 : une page qui déborde en largeur même passée à la ligne (bandeau de pistes d'une
  // batterie, d'un seul tenant) n'est pas mise en grand : elle reste ajustée à l'écran.
  const noFlow = useRef(false);
  useLayoutEffect(() => {
    setFlow(phone); noFlow.current = false;
    // v1.4.0 : une autre page (ou un autre instrument) repart du haut, pas de la position de défilement de la précédente
    const host = ref.current?.parentElement; if (host) host.scrollTop = 0;
    // 29 nov. 2026 : selon l'identifiant de la page (et le type de l'instrument), pas l'objet : un objet recréé à
    // chaque rendu faisait remonter la page en haut dès qu'on touchait un réglage
  }, [page.id, m.type, big, phone]);
  useLayoutEffect(() => {
    const el = ref.current, host = el?.parentElement;
    if (!el || !host) return;
    host.classList.toggle("is-flow", flow);
    host.classList.remove("is-scroll");
    if (flow) {
      let w0 = host.clientWidth;
      const fitBig = () => {
        const W = host.clientWidth * 0.99;
        if (W <= 0) return;
        // fenêtre nettement agrandie : on revoit si la page tient sans défiler
        if (Math.abs(host.clientWidth - w0) > 0.1 * w0) { w0 = host.clientWidth; setFlow(false); return; }
        let z = Math.floor(Math.max(1, Math.min(1.5, W / 1500)) * 50) / 50;
        el.style.width = `${W / z}px`;
        el.style.zoom = String(z);
        // v0.45.2 : une section plus large que la page ne fait plus repasser la façade en « ajustée » :
        // la page grande est un peu réduite en largeur pour la contenir, et défile toujours vers le bas.
        for (let k = 0; k < 4 && el.scrollWidth > el.clientWidth + 2; ++k) {
          z = Math.floor((W / (el.scrollWidth + 4)) * 100) / 100;
          el.style.width = `${W / z}px`;
          el.style.zoom = String(z);
        }
        // seule une page impossible à contenir même très réduite reste ajustée à l'écran
        if (z < 0.55) { noFlow.current = true; setFlow(false); }
      };
      fitBig();
      const ro = new ResizeObserver(fitBig);
      ro.observe(host);
      return () => { ro.disconnect(); host.classList.remove("is-flow"); };
    }
    // Le plus grand agrandissement (jusqu'à 1,8) qui tient dans la place, en largeur comme en
    // hauteur (plein écran, grande fenêtre : boutons et inscriptions plus grands).
    const fit = () => {
      const W = host.clientWidth * 0.99, H = host.clientHeight * 0.99;
      if (W <= 0 || H <= 0) return;
      el.style.zoom = "1";
      const fits = (z: number) => {
        el.style.width = `${W / z}px`;
        return el.scrollHeight * z <= H && el.scrollWidth <= W / z + 3; // tolérance : arrondis de sous-pixels (filets des sections)
      };
      let lo = 0.5, hi = 1.8;
      if (fits(hi)) lo = hi;
      else if (!fits(lo)) hi = lo;
      else for (let k = 0; k < 8; ++k) { const mid = (lo + hi) / 2; if (fits(mid)) lo = mid; else hi = mid; }
      const z = Math.floor(lo * 50) / 50;
      // grandes inscriptions : déjà 40 % plus grandes, on accepte de les réduire jusqu'à 0,88
      if (big && !noFlow.current && z < (bigText ? 0.88 : 1)) { setFlow(true); return; }
      el.style.width = `${W / z}px`;
      el.style.zoom = String(z);
      // v1.4.0 : une page trop haute pour tenir même réduite au plus petit (accueil de Mycélium) n'est
      // plus coupée en bas : elle reste à cette taille et défile à la molette (ou au doigt).
      host.classList.toggle("is-scroll", el.scrollHeight * z > H + 2);
    };
    fit();
    const ro = new ResizeObserver(fit);
    ro.observe(host);
    // v0.35.1 : les polices de l'habillage arrivent après le premier calcul ; on recalcule une fois chargées
    let live = true;
    void document.fonts?.ready.then(() => { if (live) fit(); });
    return () => { live = false; ro.disconnect(); host.classList.remove("is-scroll"); };
  }, [page, m, big, flow, bigText]);
  return (
    <BigTextContext.Provider value={bigText}>
    <FlowContext.Provider value={flow}>
    <div ref={ref} className={`fp-page${flow ? " fp-page--big" : ""}${bigText ? " fp-page--bigtext" : ""}`}>
      {page.hero && <div className="fp-hero" role="img" aria-label={page.hero.label ?? ""} style={{ height: page.hero.h ?? 240, backgroundPosition: page.hero.pos, backgroundImage: `url("${new URL(`skin/sk-${page.hero.img}.webp`, document.baseURI).href}")` }} />}
      {flow ? (
        <div className="fp-row fp-row--flow">
          {page.rows.flatMap((row, r) => row.map((p, i) => <PanelSection key={`${r}:${i}:${p.title}`} channel={channel} module={m} panel={p} lane={lane} />))}
        </div>
      ) : page.rows.map((row, r) => (
        <div key={r} className="fp-row">
          {row.map((p, i) => <PanelSection key={`${r}:${i}:${p.title}`} channel={channel} module={m} panel={p} lane={lane} />)}
        </div>
      ))}
    </div>
    </FlowContext.Provider>
    </BigTextContext.Provider>
  );
}

function PanelSection({ channel, module: m, panel, lane }: { channel: number; module: ModuleDesc; panel: Panel; lane: number }) {
  const [localBank, setLocalBank] = useState(0);
  const shared = useGroupBank(panel.bankGroup);
  const bank = shared ?? localBank;
  const setBank = (i: number) => { if (panel.bankGroup) setGroupBank(panel.bankGroup, i); else setLocalBank(i); };
  const b = panel.banks?.[Math.min(bank, panel.banks.length - 1)]?.value ?? "";
  const flow = useContext(FlowContext);
  const all = !!(flow && panel.bankAll && panel.banks);
  // « {z} » : numéro de la zone / du pad choisi sur 2 chiffres, « {n} » : sans zéro (samplers)
  const z = String(lane + 1).padStart(2, "0"), n = String(lane + 1);
  const subB = (bb: string) => (c: Ctl): Ctl => ({ ...c, id: c.id.replace("{b}", bb).replace("{z}", z).replace("{n}", n), ...(c.label ? { label: c.label.replace("{b}", bb) } : {}),
    ...(c.dimUnless ? { dimUnless: subDim(c.dimUnless, bb) } : {}), ...(c.tip ? { tip: c.tip.replace("{b}", bb) } : {}) });
  const sub = subB(b);
  const visual = panel.visual ? m.sections.find((s) => s.id === panel.visual) : undefined;
  // v0.32.1 : copier / coller / remettre à zéro la section (enveloppes, LFO, oscillateurs, filtres)
  const bankLabel = panel.banks?.[Math.min(bank, panel.banks.length - 1)]?.label;
  const sectionTitle = bankLabel && !all ? `${panel.title} · ${bankLabel}` : panel.title.replace("{n}", n);
  const idsOf = (f: (c: Ctl) => Ctl) => panel.ctl.flatMap((c) => (typeof c === "object" && "gap" in c ? [] : typeof c === "object" && "stack" in c ? c.stack.map((x) => f(normCtl(x)).id) : [f(normCtl(c as string | Ctl)).id]));
  const ctlIds = all ? panel.banks!.flatMap((x) => idsOf(subB(x.value))) : idsOf(sub);
  if (panel.copyExtra) ctlIds.push(...panel.copyExtra.map((id) => id.replace("{b}", b)));
  useStore((s) => s.channels[channel]?.inst); // valeurs à jour pour « Copier »
  const sectionMenu = makeSectionMenu(channel, m, sectionTitle, ctlIds);
  const [sectionOpen, setSectionOpen] = useState(false);
  // v0.46 fix26 : façade « en flux » (téléphone, grande taille) : un petit panneau rangé en colonne
  // (Mélangeur, Séquence…) passe à l'horizontale : une colonne par commande, jusqu'à 6
  const nItems = panel.ctl.filter((c) => !(typeof c === "object" && "gap" in c)).length;
  const flowCols = panel.flowCols ?? ((panel.cols ?? 4) < nItems && nItems <= 6 ? nItems : panel.cols ?? 4);
  return (
    <SectionMenuContext.Provider value={sectionMenu}>
    <section className={panel.wideLabels ? "fp fp--wide-labels" : "fp"} style={{ "--cols": panel.cols ?? 4, "--cols-flow": flowCols, "--grow": panel.grow ?? 1, ...(panel.tone ? { "--tone": panel.tone } : {}),
      // le bandeau (titre + banques) est posé au-dessus du cadre : la section garde assez de largeur pour lui
      ...(panel.banks && !all ? { minWidth: `${36 + panel.title.length * 9 + panel.banks.reduce((n, x) => n + 30 + x.label.length * 7, 0)}px` } : {}) } as React.CSSProperties}>
      <header className="fp-head">
        <h3 className="fp-title">{panel.title.replace("{n}", n)}</h3>
        {panel.banks && !all && (
          <span className="fp-banks" role="tablist" aria-label={`${panel.title} : banque`}>
            {panel.banks.map((x, i) => (
              <button key={x.value} type="button" role="tab" aria-selected={i === bank} className={i === bank ? "on" : ""} onClick={() => setBank(i)}>
                <span className="fc-led" aria-hidden />{x.label}
              </button>
            ))}
          </span>
        )}
        {sectionMenu && <SectionCopyButton open={sectionOpen} setOpen={setSectionOpen} />}
      </header>
      {visual && (
        <div className="fp-screen">
          <SectionVisual channel={channel} area="inst" slot={0} module={m} section={visual} lane={lane} />
        </div>
      )}
      {(() => {
        if (!panel.custom) return null;
        const [key, ...args] = panel.custom.replace(/\{b\}/g, b).replace(/\{n\}/g, n).split(":");
        return CUSTOM[key] ? CUSTOM[key]({ channel, module: m, args }) : null;
      })()}
      {(all ? panel.banks! : [null]).map((x) => {
        const f = x ? subB(x.value) : sub;
        const grid = (
          <div className="fp-grid">
            {panel.ctl.map((c, i) => {
              if (typeof c === "object" && "gap" in c) return <span key={i} className="fc-gap" />;
              if (typeof c === "object" && "stack" in c)
                return <div key={i} className="fc-stack">{c.stack.map((y, k) => <Control key={k} channel={channel} module={m} ctl={f(normCtl(y))} />)}</div>;
              return <Control key={i} channel={channel} module={m} ctl={f(normCtl(c as string | Ctl))} />;
            })}
          </div>
        );
        // 1.0 : banques l'une sous l'autre, chacune avec son numéro à gauche
        return x ? <div key={x.value} className="fp-bank-row"><span className="fp-bank-tag">{x.label}</span>{grid}</div> : <Fragment key="g">{grid}</Fragment>;
      })}
    </section>
    </SectionMenuContext.Provider>
  );
}

/** Petit bouton « ⧉ » du titre d'une section : copier, coller, remettre à zéro (v0.32.1). */
function SectionCopyButton({ open, setOpen }: { open: boolean; setOpen: (v: boolean) => void }) {
  const root = useRef<HTMLSpanElement>(null);
  useEffect(() => {
    if (!open) return;
    const close = (e: PointerEvent | KeyboardEvent) => {
      if (e instanceof KeyboardEvent) { if (e.key === "Escape") setOpen(false); }
      else if (!root.current?.contains(e.target as Node)) setOpen(false);
    };
    window.addEventListener("pointerdown", close, true);
    window.addEventListener("keydown", close, true);
    return () => { window.removeEventListener("pointerdown", close, true); window.removeEventListener("keydown", close, true); };
  }, [open, setOpen]);
  return (
    <span ref={root} className="fp-copy-wrap">
      <button type="button" className={`fp-copy${open ? " on" : ""}`} onClick={() => setOpen(!open)}
        title="Copier, coller ou remettre à zéro cette section (aussi au clic droit sur ses boutons)" aria-label="Copier / coller la section">⧉</button>
      {open && <div className="mod-menu fp-copy-menu" role="menu"><SectionMenuRow onDone={() => setOpen(false)} /></div>}
    </span>
  );
}

/** Une commande de façade (aussi utilisée par les panneaux particuliers : Good Doctor 2). 1.3 : bulle d'aide
    (tip) et commande grisée quand un autre réglage la rend sans effet (dimUnless). */
export function Control({ channel, module: m, ctl }: { channel: number; module: ModuleDesc; ctl: Ctl }) {
  const body = !ctl.tip && !ctl.dimUnless ? <ControlBody channel={channel} module={m} ctl={ctl} /> : <ControlWrap channel={channel} module={m} ctl={ctl} />;
  return ctl.knob ? <div className="fc-knobskin" style={knobVars(ctl.knob) as React.CSSProperties}>{body}</div> : body;
}

/** 4 déc. 2026 : vumètre à aiguille de la sortie de la piste (façades d'après les maquettes : pianos, guitares). */
function FaceVu({ channel }: { channel: number }) {
  const peak = useStore((s) => s.tick.peaks[channel] ?? 0);
  const [db, setDb] = useState(-40);
  useEffect(() => { const d = 20 * Math.log10(Math.max(1e-5, peak)); setDb((o) => (d > o ? d : o + (d - o) * 0.25)); }, [peak]);
  const vals = [-20, -10, -7, -5, -3, -1, 0, 1, 2, 3];
  const ang = (v: number) => ((-50 + (100 * (Math.max(-20, Math.min(3, v)) + 20)) / 23) * Math.PI) / 180;
  const na = ang(db + 3); // 0 VU vers -3 dB de crête
  return (
    <div className="fvu" aria-label={`Vumètre ${db.toFixed(0)} dB`}>
      <svg viewBox="0 0 180 140" width="180" height="140">
        <defs><radialGradient id="fvu-glow" cx="50%" cy="85%" r="75%"><stop offset="0" stopColor="#ffd48a" /><stop offset="0.7" stopColor="#e9b866" /><stop offset="1" stopColor="#b9843c" /></radialGradient></defs>
        <rect x="26" y="24" width="128" height="78" fill="url(#fvu-glow)" />
        <path d="M 46 82 A 52 52 0 0 1 134 82" fill="none" stroke="#2a1c10" strokeWidth="1.2" />
        <path d="M 117 52 A 52 52 0 0 1 134 82" fill="none" stroke="#b3261e" strokeWidth="3" />
        {vals.map((v) => { const a = ang(v), si = Math.sin(a), co = Math.cos(a), c = v > 0 ? "#b3261e" : "#2a1c10";
          return <g key={v}><line x1={90 + 52 * si} y1={100 - 52 * co} x2={90 + 46 * si} y2={100 - 46 * co} stroke={c} strokeWidth="1.3" />
            <text x={90 + 60 * si} y={100 - 60 * co} fontSize="7" textAnchor="middle" fill={c}>{v > 0 ? `+${v}` : v}</text></g>; })}
        <text x="90" y="80" fontSize="12" textAnchor="middle" fill="#2a1c10" fontWeight="600">VU</text>
        <line x1="90" y1="100" x2={90 + 50 * Math.sin(na)} y2={100 - 50 * Math.cos(na)} stroke="#1a120a" strokeWidth="1.4" />
        <circle cx="90" cy="100" r="5" fill="#2a1c10" />
      </svg>
      <div className="fvu-frame" aria-hidden style={{ backgroundImage: `url("${new URL("skin/sk-ma-vu.webp", document.baseURI).href}")` }} />
    </div>
  );
}

function subDim(r: DimRule, bb: string): DimRule {
  const f = (c: DimCond): DimCond => ({ ...c, id: c.id.replace("{b}", bb) });
  return { ...r, ...(r.id ? { id: r.id.replace("{b}", bb) } : {}), ...(r.any ? { any: r.any.map(f) } : {}), ...(r.all ? { all: r.all.map(f) } : {}) };
}
function ControlWrap({ channel, module: m, ctl }: { channel: number; module: ModuleDesc; ctl: Ctl }) {
  const r = ctl.dimUnless;
  // jusqu'à 8 conditions (crochets d'état appelés toujours dans le même ordre ; 29 nov. 2026 : 4 → 8, les cinq cases
  // de l'ordre des tonalités de l'Orbitorium)
  const conds: { c: DimCond; group: "one" | "any" | "all" }[] = [];
  if (r?.id) conds.push({ c: { id: r.id, eq: r.eq, in: r.in }, group: "one" });
  for (const c of r?.any ?? []) conds.push({ c, group: "any" });
  for (const c of r?.all ?? []) conds.push({ c, group: "all" });
  const addr = (k: number) => {
    const c = conds[k];
    const i = c ? m.params.findIndex((p) => p.id === c.c.id) : -1;
    return i >= 0 ? paramAddress(channel, "inst", 0, i) : null;
  };
  const b0 = useParam(addr(0)), b1 = useParam(addr(1)), b2 = useParam(addr(2)), b3 = useParam(addr(3));
  const b4 = useParam(addr(4)), b5 = useParam(addr(5)), b6 = useParam(addr(6)), b7 = useParam(addr(7));
  const bs = [b0, b1, b2, b3, b4, b5, b6, b7];
  const ok = (k: number): boolean | null => {
    const b = bs[k], c = conds[k]?.c;
    if (!b?.entry || !c) return null;
    const v = Math.round(b.entry.choices ? b.entry.plain : b.entry.plain - b.entry.min);
    return c.in ? c.in.includes(v) : v === (c.eq ?? 0);
  };
  let dim = false;
  if (r && conds.length) {
    const res = conds.map((_, k) => ok(k));
    if (!res.some((x) => x === null)) {
      const one = conds.every((x, k) => x.group !== "one" || res[k]);
      const anyL = conds.filter((x) => x.group === "any");
      const any = anyL.length === 0 || conds.some((x, k) => x.group === "any" && res[k]);
      const all = conds.every((x, k) => x.group !== "all" || res[k]);
      dim = !(one && any && all);
    }
  }
  const tip = dim
    ? `${ctl.tip ? ctl.tip + " — " : ""}${r?.msg ?? `sans effet ici : réglez d'abord « ${b0?.label ?? r?.id ?? ""} »${r?.eq === 0 && b0?.entry?.choices ? ` sur « ${b0.entry.choices[0]} »` : ""}`}`
    : ctl.tip;
  return <div className={`fc-wrap${dim ? " fc-dim" : ""}`} title={tip}><ControlBody channel={channel} module={m} ctl={ctl} /></div>;
}

function ControlBody({ channel, module: m, ctl }: { channel: number; module: ModuleDesc; ctl: Ctl }) {
  const index = m.params.findIndex((p) => p.id === ctl.id);
  if (index < 0) return null;
  const global = paramAddress(channel, "inst", 0, index);
  const d = m.params[index];
  const kind: CtlKind = ctl.k ?? (ctl.bit !== undefined || (d.choices && d.choices.length === 2) ? "toggle" : "knob");
  // v0.43.6 : marche / arrêt de l'arpège (le mode reste choisi)
  if (ctl.id === "arp_on") {
    const mi = m.params.findIndex((p) => p.id === "arp_mode");
    if (mi >= 0) return <ArpToggle global={global} modeGlobal={paramAddress(channel, "inst", 0, mi)} ctl={ctl} />;
  }
  switch (kind) {
    case "toggle": return <Toggle global={global} ctl={ctl} />;
    case "switch": case "vswitch": return <Switch global={global} ctl={ctl} vertical={kind === "vswitch"} />;
    case "fader": return <Fader global={global} ctl={ctl} />;
    case "menu": return <Menu global={global} ctl={ctl} />;
    default: return <KnobCtl global={global} ctl={ctl} size={kind} selector={!!d.choices?.length} />;
  }
}

/** 2 déc. 2026 : bouton qui accroche les valeurs charnières de ctl.marks et affiche leur nom. */
function withMarks(b: EncoderBinding | null, marks?: { v: number; name: string }[]): EncoderBinding | null {
  if (!b || !marks?.length || b.kind !== "continuous" || !b.entry) return b;
  const e = b.entry, span = e.max - e.min;
  if (!(span > 0)) return b;
  const tol = span * 0.008;
  const hit = (plain: number) => marks.find((m) => Math.abs(m.v - plain) <= tol);
  const cur = hit(e.plain);
  return {
    ...b,
    text: cur ? cur.name : b.text,
    onChange: (v) => {
      const plain = e.min + v * span;
      const m = marks.find((mk) => Math.abs(mk.v - plain) <= span * 0.012);
      if (m) e.set(m.v); else b.onChange(v);
    },
  };
}

function KnobCtl({ global, ctl, size, selector = false }: { global: number; ctl: Ctl; size: CtlKind; selector?: boolean }) {
  const b = withMarks(useParam(global, ctl.label), ctl.marks);
  const bigText = useContext(BigTextContext);
  if (bigText) return <BigKnobView binding={b} label={ctl.label ?? b?.label} size={size === "big" ? 1.3 : size === "small" ? 0.85 : 1} className={`fc fc-bk fc-bk--${size}`} />;
  // v0.35.1 : un sélecteur à crans (liste de choix) prend le bouton à bec de l'habillage
  return <div className={`fc fc--${size}${selector ? " fc--sel" : ""}`}><Encoder binding={b} variant="knob" /></div>;
}

/** Afficheur à flèches (v0.29) : ◀ valeur ▶, pour les listes de plus de quatre choix. */
function Menu({ global, ctl }: { global: number; ctl: Ctl }) {
  const b = useParam(global, ctl.label);
  const e = b?.entry;
  if (!b || !e) return null;
  const count = e.choices ? e.choices.length : Math.round(e.max - e.min) + 1;
  const cur = Math.round(e.choices ? e.plain : e.plain - e.min);
  // 3 déc. 2026 : les flèches suivent l'ordre des familles de figures (Orbitorium)
  const order = e.choices ? figureChoiceGroups(e.choices)?.flatMap((g) => g.items) : undefined;
  const go = (d: number) => {
    if (order && order.length === count) { const at = Math.max(0, order.indexOf(cur)); e.pick(order[(at + d + count) % count]); return; }
    const n = (cur + d + count) % count; e.pick(e.choices ? n : e.min + n);
  };
  // après la 1.1 : largeur fixée sur le choix le plus long — l'afficheur ne change plus de taille d'un choix à
  // l'autre, et les sections voisines ne passent plus à la ligne (ni ne remontent) en faisant défiler les noms
  const names: readonly string[] = ctl.short ?? e.choices ?? [];
  const longest = names.reduce((n, x) => Math.max(n, String(x).length), 0);
  const boxWidth = longest > 0 ? `min(300px, max(150px, calc(${(longest * 0.6).toFixed(1)}em + 64px)))` : undefined;
  return (
    <ParamMenuZone binding={b}>
    <div className={`fc fc-menu${b.locked ? ` fc--lock-${b.locked}` : ""}`}>
      <span className="fc-menu-label">{ctl.label ?? b.label}</span>
      <div className="fc-menu-box" style={boxWidth ? { width: boxWidth, fontSize: 15 } : undefined}>
        <button type="button" onClick={() => go(-1)} aria-label={`${b.label} : précédent`}>◀</button>
        <span className="fc-menu-value" aria-live="polite">{ctl.short?.[cur] ?? b.text}</span>
        <button type="button" onClick={() => go(1)} aria-label={`${b.label} : suivant`}>▶</button>
      </div>
    </div>
    </ParamMenuZone>
  );
}

/** Interrupteur à LED : deux positions, ou plusieurs (chaque appui passe à la suivante). */
function Toggle({ global, ctl }: { global: number; ctl: Ctl }) {
  const b = useParam(global, ctl.label);
  const e = b?.entry;
  if (!b || !e) return null;
  const count = e.choices ? e.choices.length : Math.round(e.max - e.min) + 1;
  const cur = Math.round(e.choices ? e.plain : e.plain - e.min);
  const lit = ctl.bit !== undefined ? (cur & ctl.bit) !== 0 : ctl.on !== undefined ? cur === ctl.on : cur !== 0;
  const press = () => {
    const next = ctl.bit !== undefined ? Math.min(count - 1, cur ^ ctl.bit)
      : ctl.on !== undefined && count === 2 ? (lit ? 1 - ctl.on : ctl.on) : (cur + 1) % count;
    e.pick(e.choices ? next : e.min + next);
  };
  return (
    <ParamMenuZone binding={b} className="pm-zone--toggle">
    <button type="button" className={`fc-toggle${lit ? " on" : ""}${b.locked ? ` fc--lock-${b.locked}` : ""}`} aria-pressed={lit}
      title={`${b.label} : ${b.text}`} onClick={press} onDoubleClick={(ev) => ev.preventDefault()}>
      <span className="fc-led" aria-hidden />
      <span className="fc-toggle-label">{ctl.label ?? b.label}</span>
      {count > 2 && ctl.bit === undefined && <span className="fc-toggle-value">{b.text}</span>}
    </button>
    </ParamMenuZone>
  );
}

/** v0.43.6 : arpège en marche / à l'arrêt. Allumé = en marche avec un mode choisi ; l'arrêter garde le
    mode ; le remettre en marche sans mode choisi (« Arrêt ») prend « Haut ». */
function ArpToggle({ global, modeGlobal, ctl }: { global: number; modeGlobal: number; ctl: Ctl }) {
  const b = useParam(global, ctl.label);
  const mb = useParam(modeGlobal);
  const e = b?.entry, me = mb?.entry;
  if (!b || !e || !me) return null;
  const lit = Math.round(e.plain) !== 0 && Math.round(me.plain) > 0;
  const press = () => {
    if (lit) { e.pick(0); return; }
    e.pick(1);
    if (Math.round(me.plain) === 0) me.pick(1);
  };
  return (
    <ParamMenuZone binding={b} className="pm-zone--toggle">
    <button type="button" className={`fc-toggle${lit ? " on" : ""}${b.locked ? ` fc--lock-${b.locked}` : ""}`} aria-pressed={lit}
      title={lit ? "Arrêter l'arpège (le mode reste choisi)" : "Mettre l'arpège en marche"} onClick={press} onDoubleClick={(ev) => ev.preventDefault()}>
      <span className="fc-led" aria-hidden />
      <span className="fc-toggle-label">{ctl.label ?? b.label}</span>
    </button>
    </ParamMenuZone>
  );
}

/** Sélecteur à positions (une LED par position), horizontal ou vertical. */
function Switch({ global, ctl, vertical }: { global: number; ctl: Ctl; vertical: boolean }) {
  const b = useParam(global, ctl.label);
  const e = b?.entry;
  if (!b || !e) return null;
  const labels = e.choices ?? Array.from({ length: Math.round(e.max - e.min) + 1 }, (_, i) => String(e.min + i));
  const cur = Math.round(e.choices ? e.plain : e.plain - e.min);
  return (
    <ParamMenuZone binding={b}>
    <div className={`fc-switch${vertical ? " fc-switch--v" : ""}${ctl.vcols ? ` fc-switch--cols${ctl.vcols}` : ""}${b.locked ? ` fc--lock-${b.locked}` : ""}`} role="radiogroup" aria-label={b.label}>
      <span className="fc-switch-label">{ctl.label ?? b.label}</span>
      <div className="fc-switch-opts">
        {labels.map((l, i) => (
          <button key={i} type="button" role="radio" aria-checked={i === cur} className={i === cur ? "on" : ""} title={l}
            onClick={() => e.pick(e.choices ? i : e.min + i)}>
            <span className="fc-led" aria-hidden /><span>{ctl.short?.[i] ?? l}</span>
          </button>
        ))}
      </div>
    </div>
    </ParamMenuZone>
  );
}

/** Curseur vertical (principe des polyphoniques à curseurs) : tirer la manette ou la piste. */
function Fader({ global, ctl }: { global: number; ctl: Ctl }) {
  const b = useParam(global, ctl.label);
  const track = useRef<HTMLDivElement>(null);
  // v0.45.1 : course de toute la plage sur ~300 px (ou deux hauteurs de piste) — ni trop lent
  // (plusieurs reprises), ni trop vif (un petit geste qui balaie tout) ; Maj : réglage fin
  const { handlers } = useValueDrag(b, { span: () => Math.max(300, 2 * ((track.current?.getBoundingClientRect().height ?? 0) - 14)) });
  if (!b) return null;
  const n = b.normalised;
  return (
    <ParamMenuZone binding={b}>
    <div className={`fc fc-fader${b.locked ? ` fc--lock-${b.locked}` : ""}`}>
      <span className="fc-fader-label" title={b.label}>{ctl.label ?? b.label}</span>
      <div ref={track} className="fc-fader-track" role="slider" aria-label={b.label} aria-valuemin={0} aria-valuemax={1}
        aria-valuenow={Number(n.toFixed(3))} aria-valuetext={b.text} tabIndex={0} {...handlers}>
        <span className="fc-fader-cap" style={{ bottom: `calc(${n} * (100% - 14px))` }} />
      </div>
      <span className="fc-fader-value tabular">{b.text}</span>
    </div>
    </ParamMenuZone>
  );
}

/** Molettes de hauteur (revient au centre) et de modulation (reste où on la laisse). */
export function Wheels({ track }: { track: number }) {
  // v0.32.1 : les molettes suivent aussi celles du contrôleur MIDI (valeurs appliquées par le moteur)
  const bend = useStore((s) => (s.focus === track ? s.tick.whl?.[0] : undefined));
  const wheel = useStore((s) => (s.focus === track ? s.tick.whl?.[1] : undefined));
  return (
    <div className="wheels">
      <Wheel label="Hauteur" spring ext={bend} onValue={(v) => actions.expression(track, 0, v)} />
      <Wheel label="Modulation" ext={wheel} onValue={(v) => actions.expression(track, 1, v)} />
    </div>
  );
}

function Wheel({ label, spring, ext, onValue }: { label: string; spring?: boolean; ext?: number; onValue: (v: number) => void }) {
  const [local, setV] = useState(0);
  const drag = useRef<{ y: number; v: number; id: number } | null>(null);
  // pendant qu'on la tire à l'écran : la valeur locale ; sinon celle du moteur (contrôleur compris)
  const v = drag.current || ext === undefined || !Number.isFinite(ext) ? local : Math.max(spring ? -1 : 0, Math.min(1, ext));
  const set = (x: number) => {
    const c = Math.max(spring ? -1 : 0, Math.min(1, x));
    setV(c);
    onValue(c);
  };
  const span = spring ? 2 : 1;
  const pos = spring ? (v + 1) / 2 : v;
  return (
    <div className="wheel">
      <div className={`wheel-slot${spring ? " wheel-slot--spring" : ""}`} role="slider" aria-label={label} tabIndex={0}
        aria-valuemin={spring ? -1 : 0} aria-valuemax={1} aria-valuenow={Number(v.toFixed(2))}
        onPointerDown={(e) => { e.currentTarget.setPointerCapture(e.pointerId); drag.current = { y: e.clientY, v, id: e.pointerId }; }}
        onPointerMove={(e) => { const d = drag.current; if (d && d.id === e.pointerId) set(d.v + ((d.y - e.clientY) / 70) * span); }}
        onPointerUp={() => { drag.current = null; if (spring) set(0); }}
        onPointerCancel={() => { drag.current = null; if (spring) set(0); }}
        onWheel={(e) => { if (!spring) set(v + (e.deltaY < 0 ? 0.05 : -0.05)); }}
        onDoubleClick={() => set(0)}
        onKeyDown={(e) => { if (e.key === "ArrowUp") set(v + 0.05); if (e.key === "ArrowDown") set(v - 0.05); }}>
        <span className="wheel-drum" style={{ backgroundPositionY: `${-pos * 40}px` }} />
        <span className="wheel-mark" style={{ top: `calc(${1 - pos} * (100% - 6px))` }} />
      </div>
      <span className="wheel-label">{label}</span>
    </div>
  );
}

export function PanelHint({ children }: { children: ReactNode }) { return <p className="fp-hint">{children}</p>; }
