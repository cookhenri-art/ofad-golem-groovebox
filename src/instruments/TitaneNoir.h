/*
    Groovebox — OFAD — AGPL-3.0-or-later

    « Titane Noir » (7 déc. 2026, pour la 1.7) — principe de la génération suivante des synthés « analogiques
    virtuels » allemands à saturation entre les filtres (architecture et fonctions seulement : ni nom, ni logo,
    ni dessin de façade, ni contenu de mémoire morte ; tables et ondes calculées par GOLEM).

    Voix (12 notes, unisson jumeau ou à 4 voix par note) :
      - oscillateur 1 à quatre modes :
          · Classique : la forme continue de Fièvre Rouge (onde spectrale ↔ scie ↔ impulsion) ;
          · Hyper-scie : jusqu'à 9 scies désaccordées dans un seul oscillateur (écart, mélange des scies
            latérales) — la nappe « supersaw » sans unisson de voix ;
          · Table : balayage continu dans les 64 ondes (position, fondu entre ondes voisines), modulable par
            l'enveloppe du filtre, le LFO 1 et le LFO 3 ;
          · Formants : l'onde lue à 1 à 8 fois la fréquence sous une fenêtre d'une période (synthèse par
            impulsions fenêtrées) — une bosse de timbre qui se déplace sans changer la note ;
      - oscillateur 2 (Classique ou Table) : demi-tons, désaccord, synchro et FM par l'oscillateur 1 ;
      - oscillateur 3 (forme continue), modulateur en anneau (osc. 1 × osc. 2), sous-oscillateur, bruit ;
      - filtres et montages de Fièvre Rouge (SER 4, SER 6, PAR 4, SPLIT) ; le filtre 1 a en plus un mode
        ÉCHELLE (4 pôles à transistors, 24 ou 12 dB, qui oscille seul en haut de la résonance) ;
      - saturation entre les filtres : les sept courbes de Fièvre Rouge, plus redresseur, réduction de bits et
        réduction d'échantillonnage ;
      - 2 enveloppes ADSTR, 3 LFO, vélocité ; effets : chorus, délai stéréo au tempo, réverbération.
    Les briques communes (ondes spectrales, saturation, ADSTR, LFO) viennent de Fièvre Rouge.
*/

#pragma once

#include "FievreRouge.h"
#include "../effects/Reverb.h"

namespace grv::instruments
{

namespace titane
{
    enum Slot
    {
        voices = 0, unison, uniDetune, uniPan, glide, tune, level, velAmp,
        o1Mode, o1Shape, o1Wave, o1Pw, o1Semi, o1Saws, o1Spread, o1SideMix, o1Index, o1Formant,
        o2Mode, o2Shape, o2Wave, o2Index, o2Pw, o2Semi, o2Detune, o2Sync, fmAmt,
        o3Shape, o3Wave, o3Semi, o3Detune,
        o1Lvl, o2Lvl, o3Lvl, ring, sub, noise, noiseCol, vol,
        routing, f1Mode, f2Mode, cutoff, cut2, reso1, reso2, env1, env2, key1, fBal, satCurve,
        fA, fD, fS, fT, fR, aA, aD, aS, aT, aR,
        envIdx, velEnv,
        l1Shape, l1Rate, l1Sync, l1Osc, l1Idx,
        l2Shape, l2Rate, l2Sync, l2Cut, l2Pan,
        l3Shape, l3Rate, l3Sync, l3Dest, l3Amt,
        chMix, chRate, chDepth, dlSend, dlTime, dlFb, rvMix, rvSize, rvDecay,
        numSlots
    };

    inline const std::vector<std::string>& filter1Modes() { static const std::vector<std::string> v { "Passe-bas", "Passe-haut", "Passe-bande", "Réjection", "Échelle 24 dB", "Échelle 12 dB" }; return v; }
    inline const std::vector<std::string>& curves()
    {
        static const std::vector<std::string> v = []
        {
            auto c = fievre::curves();
            for (const char* s : { "Redresseur", "Bits", "Échantillonnage" }) c.push_back (s);
            return c;
        }();
        return v;
    }

    inline const ModuleDesc& desc()
    {
        static const ModuleDesc d = []
        {
            const std::vector<std::string> onOff { "Non", "Oui" };
            ModuleDesc m;
            m.type = "titane";
            m.name = "Titane Noir";
            m.family = "Nappes";
            m.principle = "Analogique virtuel à hyper-scie, tables et formants, 2 filtres (dont une échelle) et saturation entre les filtres";
            m.params = {
                I ("voices", "Voix", "", 1, 12, 8),
                C ("unison", "Unisson", { "Arrêt", "Jumeau", "4 voix" }),
                P ("unidetune", "Désaccord unisson", "ct", 0, 60, 12),
                P ("unipan", "Écart stéréo", "%", 0, 100, 60),
                P ("glide", "Portamento", "ms", 0, 2000, 0, 0.4f),
                P ("tune", "Accord", "dt", -24, 24, 0),
                P ("level", "Volume", "dB", -24, 6, -12),
                P ("velamp", "Vél. ampli", "%", 0, 100, 30),

                C ("o1mode", "Mode osc. 1", { "Classique", "Hyper-scie", "Table", "Formants" }),
                P ("o1shape", "Forme 1", "%", -100, 100, 0),
                I ("o1wave", "Onde 1", "", 1, 64, 3),
                P ("o1pw", "Largeur 1", "%", 0, 100, 0),
                I ("o1semi", "Demi-tons 1", "dt", -48, 48, 0),
                I ("o1saws", "Scies", "", 1, 9, 7),
                P ("o1spread", "Écart des scies", "%", 0, 100, 35),
                P ("o1sidemix", "Scies latérales", "%", 0, 100, 70),
                P ("o1index", "Position dans la table", "%", 0, 100, 0),
                P ("o1formant", "Formant", "%", 0, 100, 30),
                C ("o2mode", "Mode osc. 2", { "Classique", "Table" }),
                P ("o2shape", "Forme 2", "%", -100, 100, 0),
                I ("o2wave", "Onde 2", "", 1, 64, 3),
                P ("o2index", "Position dans la table 2", "%", 0, 100, 0),
                P ("o2pw", "Largeur 2", "%", 0, 100, 0),
                I ("o2semi", "Demi-tons 2", "dt", -48, 48, 0),
                P ("o2detune", "Désaccord 2", "ct", 0, 100, 8),
                C ("o2sync", "Synchro 2 sur 1", onOff),
                P ("fmamt", "FM 1 → 2", "%", 0, 100, 0),
                P ("o3shape", "Forme 3", "%", -100, 100, 0),
                I ("o3wave", "Onde 3", "", 1, 64, 1),
                I ("o3semi", "Demi-tons 3", "dt", -48, 48, -12),
                P ("o3detune", "Désaccord 3", "ct", 0, 100, 4),

                P ("o1lvl", "Niveau osc. 1", "%", 0, 100, 80),
                P ("o2lvl", "Niveau osc. 2", "%", 0, 100, 0),
                P ("o3lvl", "Niveau osc. 3", "%", 0, 100, 0),
                P ("ring", "Anneau 1 × 2", "%", 0, 100, 0),
                P ("sub", "Sous-oscillateur", "%", 0, 100, 0),
                P ("noise", "Bruit", "%", 0, 100, 0),
                P ("noisecol", "Couleur du bruit", "%", -100, 100, 0),
                P ("vol", "Volume / saturation", "%", 0, 100, 50),

                C ("routing", "Montage des filtres", { "SER 4", "SER 6", "PAR 4", "SPLIT" }),
                C ("f1mode", "Mode filtre 1", filter1Modes()),
                C ("f2mode", "Mode filtre 2", fievre::filterModes()),
                P ("cutoff", "Coupure", "Hz", 20, 18000, 2400, 0.3f),
                P ("cut2", "Coupure 2 (décalage)", "%", -100, 100, 0),
                P ("reso1", "Résonance 1", "%", 0, 100, 20),
                P ("reso2", "Résonance 2", "%", 0, 100, 0),
                P ("env1", "Env. filtre 1", "%", -100, 100, 25),
                P ("env2", "Env. filtre 2", "%", -100, 100, 0),
                P ("key1", "Suivi clavier", "%", -100, 100, 30),
                P ("fbal", "Balance des filtres", "%", 0, 100, 0),
                C ("satcurve", "Saturation", curves()),

                P ("fa", "Attaque", "ms", 0.5f, 10000, 5, 0.3f),
                P ("fd", "Déclin", "ms", 5, 10000, 900, 0.3f),
                P ("fs", "Maintien", "%", 0, 100, 40),
                P ("ft", "Temps (chute ↔ montée)", "%", -100, 100, 0),
                P ("fr", "Relâchement", "ms", 5, 10000, 900, 0.3f),
                P ("aa", "Attaque", "ms", 0.5f, 10000, 20, 0.3f),
                P ("ad", "Déclin", "ms", 5, 10000, 1200, 0.3f),
                P ("as", "Maintien", "%", 0, 100, 85),
                P ("at", "Temps (chute ↔ montée)", "%", -100, 100, 0),
                P ("ar", "Relâchement", "ms", 5, 10000, 1200, 0.3f),
                P ("envidx", "Env. filtre → tables", "%", -100, 100, 0),
                P ("velenv", "Vél. → env. filtres", "%", 0, 100, 30),

                C ("l1shape", "Forme", fievre::lfoShapes(), 1),
                P ("l1rate", "Vitesse", "Hz", 0.02f, 40, 4, 0.35f),
                C ("l1sync", "Synchro", lfoSyncChoices()),
                P ("l1osc", "→ hauteurs", "%", 0, 100, 0),
                P ("l1idx", "→ tables et formants", "%", 0, 100, 0),
                C ("l2shape", "Forme", fievre::lfoShapes()),
                P ("l2rate", "Vitesse", "Hz", 0.02f, 40, 0.3f, 0.35f),
                C ("l2sync", "Synchro", lfoSyncChoices()),
                P ("l2cut", "→ coupures", "%", 0, 100, 0),
                P ("l2pan", "→ panoramique", "%", 0, 100, 0),
                C ("l3shape", "Forme", fievre::lfoShapes()),
                P ("l3rate", "Vitesse", "Hz", 0.02f, 40, 0.15f, 0.35f),
                C ("l3sync", "Synchro", lfoSyncChoices()),
                C ("l3dest", "Destination", { "Hauteurs", "Tables", "Formant", "Écart des scies", "Volume", "Coupure 2" }),
                P ("l3amt", "Quantité", "%", 0, 100, 0),

                P ("chmix", "Chorus", "%", 0, 100, 0),
                P ("chrate", "Vitesse", "Hz", 0.05f, 5, 0.4f, 0.4f),
                P ("chdepth", "Profondeur", "%", 0, 100, 50),
                P ("dlsend", "Délai", "%", 0, 100, 0),
                C ("dltime", "Temps", fievre::delayTimes(), 5),
                P ("dlfb", "Retour", "%", 0, 95, 35),
                P ("rvmix", "Réverbération", "%", 0, 100, 0),
                P ("rvsize", "Espace", "%", 0, 100, 70),
                P ("rvdecay", "Durée", "s", 0.3f, 12, 3.5f, 0.4f),
            };
            m.sections = {
                { "global", "Global", "global", { "voices", "unison", "unidetune", "unipan", "glide", "tune", "level", "velamp" }, "global" },
                { "osc1", "Oscillateur 1", "osc", { "o1mode", "o1shape", "o1wave", "o1pw", "o1semi", "o1saws", "o1spread", "o1sidemix", "o1index", "o1formant" }, "osc" },
                { "osc2", "Oscillateurs 2 et 3", "osc", { "o2mode", "o2shape", "o2wave", "o2index", "o2pw", "o2semi", "o2detune", "o2sync", "fmamt", "o3shape", "o3wave", "o3semi", "o3detune" }, "osc" },
                { "mix", "Mélangeur", "mixer", { "o1lvl", "o2lvl", "o3lvl", "ring", "sub", "noise", "noisecol", "vol" }, "osc" },
                { "filter", "Filtres et saturation", "filter", { "routing", "f1mode", "f2mode", "cutoff", "cut2", "reso1", "reso2", "env1", "env2", "key1", "fbal", "satcurve" }, "filter" },
                { "fenv", "Enveloppe filtre", "env", { "fa", "fd", "fs", "ft", "fr", "envidx", "velenv" }, "filter" },
                { "aenv", "Enveloppe ampli", "env", { "aa", "ad", "as", "at", "ar" }, "amp" },
                { "lfo1", "LFO 1", "lfo", { "l1shape", "l1rate", "l1sync", "l1osc", "l1idx" }, "mod" },
                { "lfo2", "LFO 2", "lfo", { "l2shape", "l2rate", "l2sync", "l2cut", "l2pan" }, "mod" },
                { "lfo3", "LFO 3", "lfo", { "l3shape", "l3rate", "l3sync", "l3dest", "l3amt" }, "mod" },
                { "fx", "Effets", "fx", { "chmix", "chrate", "chdepth", "dlsend", "dltime", "dlfb", "rvmix", "rvsize", "rvdecay" }, "fx" },
            };
            using V = std::vector<std::pair<std::string, float>>;
            const auto pr = [&m] (const char* name, const char* cat, V v) { m.presets.push_back ({ name, std::move (v), cat }); };
            pr ("Init", "Init", { { "level", -14.2f } });
            pr ("Hyper-nappe titane", "Nappes", { { "level", -11.1f }, { "o1mode", 1 }, { "o1saws", 9 }, { "o1spread", 45 }, { "cutoff", 3200 }, { "env1", 10 }, { "aa", 900 }, { "ar", 2500 }, { "chmix", 35 }, { "rvmix", 35 } });
            pr ("Table qui respire", "Nappes", { { "level", -7.4f }, { "o1mode", 2 }, { "o1wave", 11 }, { "o1index", 20 }, { "l1idx", 35 }, { "l1rate", 0.12f }, { "l1shape", 0 }, { "o2mode", 1 }, { "o2wave", 23 }, { "o2index", 40 }, { "o2lvl", 55 }, { "o2detune", 12 }, { "cutoff", 5000 }, { "aa", 1500 }, { "ar", 3000 }, { "rvmix", 40 } });
            pr ("Chœur de formants", "Nappes", { { "level", -7.7f }, { "o1mode", 3 }, { "o1wave", 62 }, { "o1formant", 25 }, { "l3dest", 2 }, { "l3amt", 40 }, { "l3rate", 0.08f }, { "unison", 1 }, { "cutoff", 4500 }, { "aa", 1200 }, { "ar", 2800 }, { "chmix", 40 }, { "rvmix", 45 } });
            pr ("Lead hyper", "Leads", { { "level", -8.2f }, { "o1mode", 1 }, { "o1saws", 7 }, { "o1spread", 25 }, { "voices", 1 }, { "glide", 60 }, { "cutoff", 4000 }, { "reso1", 25 }, { "env1", 30 }, { "aa", 3 }, { "ar", 300 }, { "satcurve", 3 }, { "vol", 65 }, { "dlsend", 25 }, { "rvmix", 15 } });
            pr ("Échelle grasse", "Basses", { { "level", 1.9f }, { "o1shape", 0 }, { "o2lvl", 60 }, { "o2semi", -12 }, { "o2shape", 60 }, { "f1mode", 4 }, { "cutoff", 300 }, { "reso1", 45 }, { "env1", 55 }, { "fd", 280 }, { "fs", 10 }, { "aa", 1 }, { "ad", 600 }, { "as", 70 }, { "ar", 150 }, { "voices", 1 }, { "satcurve", 2 }, { "vol", 70 } });
            pr ("Basse de formants", "Basses", { { "level", -0.3f }, { "o1mode", 3 }, { "o1wave", 62 }, { "o1formant", 10 }, { "envidx", 45 }, { "sub", 50 }, { "f1mode", 4 }, { "cutoff", 900 }, { "reso1", 25 }, { "env1", 35 }, { "fd", 250 }, { "fs", 15 }, { "aa", 1 }, { "ar", 150 }, { "voices", 1 } });
            pr ("Pluck de table", "Plucks", { { "level", -5.3f }, { "o1mode", 2 }, { "o1wave", 33 }, { "envidx", 60 }, { "fd", 250 }, { "fs", 0 }, { "cutoff", 2500 }, { "env1", 45 }, { "aa", 1 }, { "ad", 700 }, { "as", 0 }, { "ar", 400 }, { "dlsend", 30 }, { "rvmix", 20 } });
            pr ("Cloches réduites", "Claviers", { { "level", -4.5f }, { "o1mode", 2 }, { "o1wave", 34 }, { "o1index", 30 }, { "satcurve", 8 }, { "vol", 75 }, { "cutoff", 9000 }, { "env1", 10 }, { "aa", 1 }, { "ad", 1500 }, { "as", 0 }, { "ar", 1200 }, { "rvmix", 30 } });
            pr ("Cordes anneau", "Cordes", { { "level", -13.1f }, { "o1mode", 1 }, { "o1saws", 5 }, { "o1spread", 30 }, { "o2lvl", 40 }, { "o2semi", 7 }, { "ring", 25 }, { "cutoff", 2800 }, { "env1", 10 }, { "aa", 700 }, { "ar", 1800 }, { "l2cut", 15 }, { "l2rate", 0.2f }, { "chmix", 45 }, { "rvmix", 35 } });
            pr ("Texture échantillonnée", "Effets", { { "level", 1.0f }, { "o1mode", 3 }, { "o1wave", 50 }, { "o1formant", 60 }, { "l1idx", 60 }, { "l1shape", 4 }, { "l1rate", 6 }, { "satcurve", 9 }, { "vol", 80 }, { "noise", 20 }, { "cutoff", 6000 }, { "aa", 400 }, { "ar", 2500 }, { "dlsend", 35 }, { "dlfb", 55 }, { "rvmix", 40 } });
            HubSpec hub;
            hub.envs = 0; hub.lfos = 0; hub.slots = 0; hub.arp = true;
            addModHub (m, hub);
            addFactoryBank (m);
            orbi::addMelodicAll (m);
            return m;
        }();
        return d;
    }
}

class TitaneVoice
{
public:
    static constexpr int maxSaws = 9;
    void prepare (double s) { sr = s; fenv.prepare (s); aenv.prepare (s); reset(); }
    void reset() noexcept
    {
        for (auto& o : saws) o.reset();
        for (auto* o : { &pul1, &saw2, &pul2, &saw3, &pul3, &subO }) o->reset();
        for (auto* f : { &f1a, &f1b, &f2, &f2b }) f->reset();
        lad.reset();
        fenv.reset(); aenv.reset(); dcL.reset(); dcR.reset(); active = false; ph1 = ph2 = ph3 = 0.0; noiseLp = 0.0; held = 0.0; holdN = 0;
        // les scies de l'hyper-scie partent de phases différentes (pas de pic au départ)
        for (int k = 0; k < maxSaws; ++k) saws[(size_t) k].reset (std::fmod (0.137 * k + 0.31 * (k & 1), 1.0));
    }
    void setSpread (int index, int count) noexcept { spread = count > 1 ? (2.0 * index / (count - 1) - 1.0) : 0.0; }
    void seed (std::uint32_t s) noexcept { rng = s; l1.rng = s ^ 0x55u; }

    void start (int note, float velocity, bool legato, int prevNote) noexcept
    {
        if (velocity >= 0.0f) vel = velocity;
        target = note; from = prevNote; legatoPending = legato; pending = true; active = true;
    }
    void release() noexcept
    {
        if (pending) { pending = false; if (! aenv.isActive()) active = false; }
        fenv.gate (false); aenv.gate (false);
    }
    bool isActive() const noexcept { return active; }

    void render (float* L, float* R, int n, const float* p, const fievre::Shared& sh) noexcept
    {
        using namespace titane;
        const auto& wb = fievre::waves();
        const int nw = wb.size();
        if (pending)
        {
            pending = false;
            if (p[glide] > 0.5f && from >= 0) pitch.jump ((double) from); else pitch.jump ((double) target);
            pitch.to ((double) target);
            if (! legatoPending || ! aenv.isActive()) { fenv.gate (true); aenv.gate (true); l1.restart(); }
        }
        fenv.set (p[fA], p[fD], p[fS] / 100.0, p[fT] / 100.0, p[fR]);
        aenv.set (p[aA], p[aD], p[aS] / 100.0, p[aT] / 100.0, p[aR]);

        const auto lf1 = l1.step ((int) p[l1Shape], lfoSyncHz ((int) p[l1Sync], p[l1Rate], sh.bpm), n, sr, false);
        const auto lf2 = sh.l2;
        const auto lf3 = sh.l3 * p[l3Amt] / 100.0;
        const int d3 = (int) p[l3Dest];

        const auto glideCoef = p[glide] < 0.5f ? 0.0 : std::exp (-1.0 / (p[glide] * 0.001 * sr * 0.35));
        const auto detune = spread * p[uniDetune] / 100.0;
        const auto gain = dbToGain (p[level] + 6.0) * velocityGain (vel, p[velAmp] / 100.0) * (1.0 + (d3 == 4 ? 0.5 * lf3 : 0.0));
        const auto pitchMod = lf1 * p[l1Osc] / 100.0 * 2.0 + (d3 == 0 ? lf3 * 12.0 : 0.0);
        const int mode1 = (int) p[o1Mode], mode2 = (int) p[o2Mode];
        const auto shp1 = std::clamp (p[o1Shape] / 100.0, -1.0, 1.0), shp2 = std::clamp (p[o2Shape] / 100.0, -1.0, 1.0), shp3 = std::clamp (p[o3Shape] / 100.0, -1.0, 1.0);
        const auto pw1 = std::clamp (0.5 - 0.48 * p[o1Pw] / 100.0, 0.02, 0.98), pw2 = std::clamp (0.5 - 0.48 * p[o2Pw] / 100.0, 0.02, 0.98);
        const int w1 = std::clamp ((int) p[o1Wave] - 1, 0, nw - 1), w2 = std::clamp ((int) p[o2Wave] - 1, 0, nw - 1), w3 = std::clamp ((int) p[o3Wave] - 1, 0, nw - 1);
        // hyper-scie : écarts symétriques (la scie du milieu sur la note), les latérales dosées
        const int nSaws = std::clamp ((int) p[o1Saws], 1, maxSaws);
        const auto sprd = std::clamp (p[o1Spread] / 100.0 + (d3 == 3 ? lf3 * 0.5 : 0.0), 0.0, 1.0);
        const auto side = p[o1SideMix] / 100.0;
        const auto sawNorm = 1.0 / std::sqrt (1.0 + side * side * (nSaws - 1));
        const bool sync = p[o2Sync] > 0.5f;
        const auto fmA = p[fmAmt] / 100.0;
        const auto velE = 1.0 + (p[velEnv] / 100.0) * (vel - 0.6);
        const auto l1i = lf1 * p[l1Idx] / 100.0;
        const auto lvl1 = p[o1Lvl] / 100.0, lvl2 = p[o2Lvl] / 100.0, lvl3 = p[o3Lvl] / 100.0, rng1 = p[ring] / 100.0, subL = p[sub] / 100.0, noiseL = p[noise] / 100.0;
        const auto ncol = p[noiseCol] / 100.0;
        const auto nk = 1.0 - std::exp (-kTwoPi * std::clamp (2000.0 * fastExp2 (ncol * 3.0), 50.0, 0.45 * sr) / sr);
        const auto v = p[vol] / 100.0;
        const int curve = (int) p[satCurve];
        const auto preGain = v <= 0.5 ? 2.0 * v : 1.0;
        const auto drive = v > 0.5 ? (v - 0.5) * 2.0 : 0.0;
        const auto satDb = curve > 0 ? drive * (curve == 5 ? 24.0 : 12.0) : 0.0;
        const auto satG = dbToGain (satDb) * 1.6, satMk = 1.0 / std::sqrt (dbToGain (satDb));
        const auto bits = std::exp2 (12.0 - 9.0 * drive);         // réduction de bits : 12 à 3 bits
        const int holdLen = 1 + (int) (drive * drive * 31.0);       // réduction d'échantillonnage : 1 à 32
        const int route = (int) p[routing], m1 = (int) p[f1Mode], m2 = (int) p[f2Mode];
        const bool ladder = m1 >= 4;
        const auto e1 = p[env1] / 100.0 * velE * 8.0, e2 = p[env2] / 100.0 * velE * 8.0;
        const auto r1 = std::clamp (p[reso1] / 100.0, 0.0, 1.0) * (ladder ? 1.0 : 0.985), r2 = std::clamp (p[reso2] / 100.0, 0.0, 1.0) * 0.985;
        const auto c2 = p[cut2] / 100.0 * 4.0 + (d3 == 5 ? lf3 * 3.0 : 0.0);
        const auto cutLfo = lf2 * p[l2Cut] / 100.0 * 4.0;
        const auto fb = p[fBal] / 100.0;
        const auto pan = std::clamp (spread * p[uniPan] / 100.0 + lf2 * p[l2Pan] / 100.0, -1.0, 1.0);
        const auto panL = std::sqrt (0.5 * (1.0 - pan)) * 1.4142, panR = std::sqrt (0.5 * (1.0 + pan)) * 1.4142;
        const auto splitPan = route == 3 ? p[uniPan] / 100.0 * 0.6 : 0.0;
        const auto pick = [] (const StateFilter::Out& o, int mode) { switch (mode) { case 1: return o.high; case 2: return o.band; case 3: return o.low + o.high; default: return o.low; } };

        // lecture d'une table : position continue entre l'onde de départ et 15 ondes plus loin
        const auto table = [&wb, nw] (int base, double pos, WaveBank::Mip mip, double ph)
        {
            const auto x = std::clamp ((double) base + pos * 15.0, 0.0, (double) (nw - 1));
            const int a = (int) x;
            const auto f = x - a;
            const auto ya = (double) wb.read (a, mip, ph);
            return f <= 0.0 || a >= nw - 1 ? ya : ya + ((double) wb.read (a + 1, mip, ph) - ya) * f;
        };

        for (int i = 0; i < n; ++i)
        {
            const auto fe = fenv.next();
            const auto ae = aenv.next();
            const auto note = pitch.next (glideCoef) + p[tune] + detune + sh.bend + pitchMod;
            const auto idxMod = fe * p[envIdx] / 100.0 + l1i;

            // ---- oscillateur 1
            const auto n1 = note + std::round (p[o1Semi]);
            const auto dt1 = std::clamp (noteHz (n1) / sr, 1.0e-7, 0.45);
            double wrap = -1.0;
            double o1;
            const auto s1 = saws[0].next (Osc::saw, dt1, 0.5, -1.0, &wrap);   // la scie centrale reste le maître de la synchro
            switch (mode1)
            {
                case 1:
                {
                    double acc = s1;
                    for (int k = 1; k < nSaws; ++k)
                    {
                        const auto off = (double) ((k + 1) / 2) * ((k & 1) ? 1.0 : -1.0) / (double) std::max (1, nSaws / 2);
                        const auto dtk = std::clamp (dt1 * fastExp2 (off * sprd * 0.5 / 12.0 * 1.2), 1.0e-7, 0.45);
                        acc += side * saws[(size_t) k].next (Osc::saw, dtk, 0.5);
                    }
                    o1 = acc * sawNorm;
                    break;
                }
                case 2:
                {
                    ph1 += dt1; if (ph1 >= 1.0) ph1 -= 1.0;
                    const auto pos = std::clamp (p[o1Index] / 100.0 + idxMod + (d3 == 1 ? lf3 * 0.5 : 0.0), 0.0, 1.0);
                    o1 = table (w1, pos, WaveBank::mipFor (dt1), ph1);
                    break;
                }
                case 3:
                {
                    // formants : onde lue à k et k+1 fois la fréquence, fondue, sous une fenêtre d'une période
                    ph1 += dt1; if (ph1 >= 1.0) ph1 -= 1.0;
                    const auto fr = 1.0 + 7.0 * std::clamp (p[o1Formant] / 100.0 + idxMod + (d3 == 2 ? lf3 * 0.5 : 0.0), 0.0, 1.0);
                    const int k = (int) fr;
                    const auto f = fr - k;
                    const auto win = 0.5 - 0.5 * fastSin2Pi (ph1 + 0.25);
                    const auto ya = (double) wb.read (w1, WaveBank::mipFor (dt1 * k), std::fmod (ph1 * k, 1.0));
                    const auto yb = (double) wb.read (w1, WaveBank::mipFor (dt1 * (k + 1)), std::fmod (ph1 * (k + 1), 1.0));
                    o1 = (ya + (yb - ya) * f) * win * 1.6;
                    break;
                }
                default:
                {
                    if (shp1 > 0.0) o1 = s1 + (pul1.next (Osc::pulse, dt1, pw1) - s1) * shp1;
                    else if (shp1 < 0.0) { ph1 += dt1; if (ph1 >= 1.0) ph1 -= 1.0; o1 = s1 + ((double) wb.read (w1, WaveBank::mipFor (dt1), ph1) - s1) * (-shp1); }
                    else o1 = s1;
                    break;
                }
            }
            const auto tri1 = 1.0 - 4.0 * std::abs (saws[0].getPhase() - 0.5);

            // ---- oscillateur 2 : FM linéaire par l'oscillateur 1 (triangle), synchro
            const auto n2 = note + std::round (p[o2Semi]) + p[o2Detune] / 100.0 * 0.5;
            const auto dt2 = std::clamp (noteHz (n2) / sr * (1.0 + fmA * 3.0 * tri1), 1.0e-7, 0.45);
            const auto syncAt = sync ? wrap : -1.0;
            const auto s2 = saw2.next (Osc::saw, dt2, 0.5, syncAt);
            double o2;
            if (mode2 == 1 || shp2 < 0.0)
            {
                ph2 += dt2; if (ph2 >= 1.0) ph2 -= 1.0;
                if (syncAt > 0.0) ph2 = (1.0 - syncAt) * dt2;
                const auto y = mode2 == 1 ? table (w2, std::clamp (p[o2Index] / 100.0 + idxMod, 0.0, 1.0), WaveBank::mipFor (dt2), ph2)
                                          : (double) wb.read (w2, WaveBank::mipFor (dt2), ph2);
                o2 = mode2 == 1 ? y : s2 + (y - s2) * (-shp2);
            }
            else if (shp2 > 0.0) o2 = s2 + (pul2.next (Osc::pulse, dt2, pw2, syncAt) - s2) * shp2;
            else o2 = s2;

            // ---- oscillateur 3 (forme continue), sous-oscillateur, bruit
            const auto n3 = note + std::round (p[o3Semi]) - p[o3Detune] / 100.0 * 0.5;
            const auto dt3 = std::clamp (noteHz (n3) / sr, 1.0e-7, 0.45);
            const auto s3 = saw3.next (Osc::saw, dt3, 0.5);
            double o3;
            if (shp3 > 0.0) o3 = s3 + (pul3.next (Osc::pulse, dt3, 0.5) - s3) * shp3;
            else if (shp3 < 0.0) { ph3 += dt3; if (ph3 >= 1.0) ph3 -= 1.0; o3 = s3 + ((double) wb.read (w3, WaveBank::mipFor (dt3), ph3) - s3) * (-shp3); }
            else o3 = s3;
            const auto so = subO.next (Osc::pulse, dt1 * 0.5, 0.5);
            rng = rng * 1664525u + 1013904223u;
            const auto white = (double) (rng >> 8) / 8388608.0 - 1.0;
            noiseLp += (white - noiseLp) * nk;
            const auto nz = ncol >= 0.0 ? white - noiseLp * (1.0 - ncol) : noiseLp;

            // ---- mélangeur (SPLIT : osc. 1, sous-osc. et anneau → filtre 1 ; osc. 2, osc. 3 et bruit → filtre 2)
            const auto a = (o1 * lvl1 + so * subL + o1 * o2 * rng1) * preGain * 0.5;
            const auto b = (o2 * lvl2 + o3 * lvl3 + nz * noiseL * 0.7) * preGain * 0.5;

            // ---- filtres
            const auto kt = (note - 36.0) / 12.0 * p[key1] / 100.0;
            const auto fc1 = std::clamp ((double) p[cutoff] * fastExp2 (e1 * fe + kt + cutLfo), 16.0, 0.45 * sr);
            const auto fc2 = std::clamp ((double) p[cutoff] * fastExp2 (e2 * fe + kt + cutLfo + c2), 16.0, 0.45 * sr);
            const auto filt1 = [&] (double x)
            {
                if (ladder) return lad.process (x, fc1, r1, sr, m1 == 4 ? Ladder::lp24 : Ladder::lp12) * 0.8;
                auto y = pick (f1a.process (x, fc1, r1, sr), m1);
                if (route == 1) y = pick (f1b.process (y, fc1, r1 * 0.6, sr), m1);
                return y;
            };
            const auto sat = [&] (double x)
            {
                if (curve == 0) return x;
                if (curve <= 6) return fievre::saturate (x * satG, curve) * satMk / 1.6;
                if (curve == 7) return (fastTanh (std::abs (x) * satG) * 2.0 - 0.6) * satMk / 1.6;   // redresseur (le continu part au bloqueur)
                if (curve == 8) return std::round (std::clamp (x, -1.0, 1.0) * bits) / bits;         // bits
                if (holdN <= 0) { held = x; holdN = holdLen; }                                            // échantillonnage
                --holdN;
                return held;
            };
            double yl, yr;
            if (route <= 1)
            {
                const auto x = sat (filt1 (a + b));
                const auto ser = pick (f2.process (x, fc2, r2, sr), m2);
                double y;
                if (fb <= 0.5) y = x + (ser - x) * (fb * 2.0);
                else { const auto only2 = pick (f2b.process (a + b, fc2, r2, sr), m2); y = ser + (only2 - ser) * ((fb - 0.5) * 2.0); }
                yl = yr = y;
            }
            else
            {
                const auto in1 = route == 3 ? a * 1.4 : a + b, in2 = route == 3 ? b * 1.4 : a + b;
                const auto x1 = sat (filt1 (in1));
                const auto x2 = pick (f2.process (in2, fc2, r2, sr), m2);
                const auto g1 = std::min (1.0, 2.0 * (1.0 - fb)), g2 = std::min (1.0, 2.0 * fb);
                yl = x1 * g1 * (1.0 + splitPan) + x2 * g2 * (1.0 - splitPan);
                yr = x1 * g1 * (1.0 - splitPan) + x2 * g2 * (1.0 + splitPan);
            }
            const auto amp = ae * gain;
            L[i] += (float) (dcL.process (yl) * amp * panL);
            R[i] += (float) (dcR.process (yr) * amp * panR);
        }
        if (! aenv.isActive()) active = false;
    }

private:
    double sr = 48000.0, spread = 0.0, ph1 = 0.0, ph2 = 0.0, ph3 = 0.0, noiseLp = 0.0, held = 0.0;
    float vel = 1.0f;
    int target = 60, from = -1, holdN = 0;
    bool pending = false, legatoPending = false, active = false;
    std::uint32_t rng = 0x7A1Eu;
    std::array<Osc, maxSaws> saws;
    Osc pul1, saw2, pul2, saw3, pul3, subO;
    StateFilter f1a, f1b, f2, f2b;
    Ladder lad;
    fievre::Adstr fenv, aenv;
    fievre::Lfo l1;
    Glide pitch;
    DcBlocker dcL, dcR;
};

class TitaneNoir final : public Instrument
{
public:
    TitaneNoir() { for (int i = 0; i < maxVoices; ++i) voices[(size_t) i].seed (0x71A3u * (std::uint32_t) (i + 11)); }

    const ModuleDesc& desc() const noexcept override { return titane::desc(); }
    void prepare (double s, int block) override
    {
        sr = s;
        for (auto& v : voices) v.prepare (s);
        pbRange = titane::desc().indexOf ("pb_range");
        orbiHost.bind (titane::desc());
        dlL.assign ((size_t) (s * 2.2) + 8, 0.0f); dlR.assign (dlL.size(), 0.0f);
        verb.prepare (s, block);
        for (size_t i = 0; i < vp.size(); ++i) vp[i] = effects::verb::desc().params[i].def;
        reset();
    }
    void reset() noexcept override
    {
        for (auto& v : voices) v.reset();
        alloc.clear(); orbiHost.reset(); qn = 0;
        chBuf.fill (0.0f); chW = 0; chPh = 0.0;
        std::fill (dlL.begin(), dlL.end(), 0.0f); std::fill (dlR.begin(), dlR.end(), 0.0f); dlW = 0; dlLpL = dlLpR = 0.0; tail = 0;
        verb.reset();
    }

    /** Notes en file, jouées au début du rendu suivant (mode d'unisson connu), comme Fièvre Rouge. */
    void noteOn (int note, float velocity) noexcept override { queue (note, velocity); }
    void noteOff (int note) noexcept override { queue (note, -1.0f); }
    void allNotesOff() noexcept override { qn = 0; releaseAll(); }
    void setTempo (double b) noexcept override { bpm = b; }
    void setExpression (float b, float, float) noexcept override { bendT = b; }

    void render (float* L, float* R, int n, const float* p) noexcept override
    {
        if (! orbiHost.needed (p)) { renderBlock (L, R, n, p); return; }
        for (int o = 0; o < n; o += 64)
        {
            const int k = std::min (64, n - o);
            orbiHost.run (p, k, sr, bpm, [this] (int nt, float v) { noteOn (nt, v); }, [this] (int nt) { noteOff (nt); });
            renderBlock (L + o, R + o, k, p);
        }
    }
    void setPosition (double ppq, bool playing) noexcept override { orbiHost.setPosition (ppq, playing); }
    int status (float* out, int max) const noexcept override { return orbiHost.status (out, max); }
    bool isActive() const noexcept override { if (tail > 0 || qn > 0) return true; for (const auto& v : voices) if (v.isActive()) return true; return false; }

private:
    struct QEv { int note; float vel; };
    std::array<QEv, 128> q {};
    int qn = 0;
    void queue (int note, float vel) noexcept { if (qn == (int) q.size()) flushQueue(); q[(size_t) qn++] = { note, vel }; }
    void flushQueue() noexcept
    {
        for (int i = 0; i < qn; ++i) { if (q[(size_t) i].vel >= 0.0f) startNote (q[(size_t) i].note, q[(size_t) i].vel); else stopNote (q[(size_t) i].note); }
        qn = 0;
    }
    void startNote (int note, float velocity) noexcept
    {
        const auto prev = lastNote; lastNote = note;
        const auto g = alloc.noteOn (note, groups, [this] (int k) { return groupActive (k); });
        for (int i = 0; i < uniN; ++i)
        {
            auto& v = voices[(size_t) (g * uniN + i)];
            v.setSpread (i, uniN);
            v.start (note, velocity, false, prev);
        }
    }
    void stopNote (int note) noexcept
    {
        const auto g = alloc.noteOff (note);
        if (g >= 0) for (int i = 0; i < uniN; ++i) voices[(size_t) (g * uniN + i)].release();
    }
    void releaseAll() noexcept { for (auto& v : voices) v.release(); alloc.clear(); }
    bool groupActive (int g) const noexcept { for (int i = 0; i < uniN; ++i) if (voices[(size_t) (g * uniN + i)].isActive()) return true; return false; }

    void renderBlock (float* L, float* R, int n, const float* p) noexcept
    {
        using namespace titane;
        const int u = std::clamp ((int) p[unison], 0, 2);
        const int wantN = u == 0 ? 1 : (u == 1 ? 2 : 4);
        if (wantN != uniN) { releaseAll(); uniN = wantN; }
        groups = std::clamp ((int) p[titane::voices], 1, std::min (12, maxVoices / uniN));
        flushQueue();
        bend += (bendT - bend) * std::min (1.0, (double) n / (0.004 * sr));

        fievre::Shared sh;
        sh.bpm = bpm;
        sh.bend = pbRange >= 0 ? bend * p[pbRange] : bend * 2.0;
        sh.l2 = gl2.step ((int) p[l2Shape], lfoSyncHz ((int) p[l2Sync], p[l2Rate], bpm), n, sr, false);
        sh.l3 = gl3.step ((int) p[l3Shape], lfoSyncHz ((int) p[l3Sync], p[l3Rate], bpm), n, sr, false);

        bool any = false;
        for (int i = 0; i < maxVoices; ++i)
        {
            auto& v = voices[(size_t) i];
            if (! v.isActive()) continue;
            if (i >= groups * uniN) v.release();
            v.render (L, R, n, p, sh);
            any = true;
        }
        chorus (L, R, n, p);
        const bool echo = delay (L, R, n, p);
        if (p[rvMix] > 0.0f)
        {
            vp[(size_t) effects::verb::size] = p[rvSize]; vp[(size_t) effects::verb::decay] = p[rvDecay];
            vp[(size_t) effects::verb::mix] = p[rvMix]; vp[(size_t) effects::verb::freeze] = 0.0f;
            verb.process (L, R, n, vp.data(), bpm);
        }
        const auto tailSec = 2.5 + (p[rvMix] > 0.0f ? (double) p[rvDecay] : 0.0);
        tail = (any || echo) ? (int) (sr * tailSec / std::max (1, n)) + 2 : (tail > 0 ? tail - 1 : 0);
    }

    /** Chorus stéréo : deux lectures en opposition. */
    bool chorus (float* L, float* R, int n, const float* p) noexcept
    {
        using namespace titane;
        const auto mix = p[chMix] / 100.0;
        if (mix <= 0.0) return false;
        const auto depth = p[chDepth] / 100.0 * 6.0;
        for (int i = 0; i < n; ++i)
        {
            chPh += p[chRate] / sr; if (chPh >= 1.0) chPh -= 1.0;
            const auto s = fastSin2Pi (chPh);
            const auto dL = std::clamp ((8.0 + depth * s) * 0.001 * sr, 1.0, (double) chSize - 4.0);
            const auto dR = std::clamp ((8.0 - depth * s) * 0.001 * sr, 1.0, (double) chSize - 4.0);
            const auto yL = read (dL, 0), yR = read (dR, 1);
            chBuf[(size_t) (chW * 2)] = L[i];
            chBuf[(size_t) (chW * 2 + 1)] = R[i];
            chW = (chW + 1) & (chSize - 1);
            L[i] = (float) (L[i] * (1.0 - 0.5 * mix) + yL * mix);
            R[i] = (float) (R[i] * (1.0 - 0.5 * mix) + yR * mix);
        }
        return true;
    }
    double read (double d, int c) const noexcept
    {
        auto pos = (double) chW - d; if (pos < 0.0) pos += chSize;
        const auto i0 = (int) pos; const auto f = pos - i0;
        auto at = [this, c] (int k) { return (double) chBuf[(size_t) ((k & (chSize - 1)) * 2 + c)]; };
        return hermite4 (at (i0 - 1), at (i0), at (i0 + 1), at (i0 + 2), f);
    }

    /** Délai stéréo ping-pong au tempo (envoi), retour adouci. */
    bool delay (float* L, float* R, int n, const float* p) noexcept
    {
        using namespace titane;
        const auto send = p[dlSend] / 100.0;
        if ((send <= 0.0 && tail <= 0) || dlL.empty()) return false;
        const auto len = (int) dlL.size();
        const auto beat = 60.0 / std::max (40.0, bpm) * sr;
        const auto d = std::clamp ((int) (fievre::delayBeats ((int) std::round (p[dlTime])) * beat), 16, len - 4);
        const auto fbk = p[dlFb] / 100.0;
        const auto k = 1.0 - std::exp (-kTwoPi * 5000.0 / sr);
        bool loud = false;
        for (int i = 0; i < n; ++i)
        {
            int rp = dlW - d; if (rp < 0) rp += len;
            const double eL = dlL[(size_t) rp], eR = dlR[(size_t) rp];
            dlLpL += (eL - dlLpL) * k; dlLpR += (eR - dlLpR) * k;
            dlL[(size_t) dlW] = (float) (send * 0.5 * (L[i] + R[i]) + fbk * dlLpR);
            dlR[(size_t) dlW] = (float) (fbk * dlLpL);
            if (++dlW >= len) dlW = 0;
            L[i] += (float) eL; R[i] += (float) eR;
            if (std::abs (eL) + std::abs (eR) > 1.0e-5) loud = true;
        }
        return loud;
    }

    static constexpr int maxVoices = 24, chSize = 4096;
    std::array<TitaneVoice, maxVoices> voices;
    VoiceAllocator<12> alloc;
    fievre::Lfo gl2, gl3;
    orbi::MelodicHost orbiHost;
    std::array<float, chSize * 2> chBuf {};
    std::vector<float> dlL, dlR;
    effects::Reverb verb;
    std::array<float, effects::verb::numSlots> vp {};
    double sr = 48000.0, bpm = 120.0, bend = 0.0, bendT = 0.0, chPh = 0.0, dlLpL = 0.0, dlLpR = 0.0;
    int uniN = 1, groups = 8, lastNote = -1, pbRange = -1, chW = 0, dlW = 0, tail = 0;
};

} // namespace grv::instruments
