/*
    Groovebox — OFAD — AGPL-3.0-or-later

    « Acid Lover » — refonte du 5 déc. 2026 : copie sonore d'une basse acide « transistor » moderne
    (principe des émulations logicielles de la basse à séquenceur de 1981 qui ajoutent quelques
    réglages, une distorsion de pédale, un écho et une réverbération ; fonctions seulement : ni nom,
    ni façade, ni son d'origine).

    Son : le cœur commun acid303 (synth/Acid303.h, adapté d'Open303, licence MIT), c'est-à-dire la
    scie et le carré mesurés sur la vraie machine, le filtre à diodes calculé 4× plus vite, l'enveloppe
    à déclin seul avec sa plage mesurée, l'accent lissé qui s'accumule, le VCA et son petit clic.
    Réglages de la machine : forme (scie ou carré) et mélange de l'autre forme, accord, coupure,
    résonance, modulation, déclin, accent, volume.
    Réglages en plus (« tweaks ») : carré d'origine ou impulsion libre avec largeur et LFO, passe-haut
    d'entrée, déclin minimum (celui des notes accentuées), suivi du clavier, adoucissement du VCA
    (à fond à gauche : le clic de la machine), glissé, déclin du VCA.
    Effets de la machine : distorsion façon pédale à ampli opérationnel et diodes (passe-haut avant,
    drive, tonalité, sortie), écho stéréo synchronisé (temps gauche, décalage droit, retour, largeur,
    tonalité), réverbération (espace, durée, pré-délai, brillance, coupe-bas, coupe-haut, mélange).
    Les 15 premiers réglages gardent leur place (projets d'avant) ; tout le reste est ajouté à la fin.
*/

#pragma once

#include "../synth/SynthBase.h"
#include "../synth/Acid303.h"
#include "FactoryBanks.h"
#include "../effects/Reverb.h"
#include <vector>

namespace grv::instruments
{

using namespace grv::engine;
using namespace grv::synth;

namespace acid
{
    enum Slot { wave = 0, tune, fine, cutoff, reso, envmod, decay, accent, glide, drive, ampDecay,
                accentThreshold, level, keytrack, dist,
                // 5 déc. 2026 (refonte) : ajoutés à la fin
                blend, sq303, pw, lfopw, lforate, hp, mindecay, smooth,
                ratOn, ratHp, ratTone, ratOut,
                dlOn, dlMix, dlTime, dlRight, dlFb, dlWidth, dlTone,
                rvOn, rvMix, rvSize, rvDecay, rvPre, rvBright, rvLow, rvHigh,
                numSlots };

    inline const std::vector<std::string>& offOn() { static const std::vector<std::string> v { "Arr\xC3\xAAt", "Marche" }; return v; }
    inline const std::vector<std::string>& noteValues() { static const std::vector<std::string> v { "1/32", "1/16", "1/16 point\xC3\xA9" "e", "1/8 triolet", "1/8", "1/8 point\xC3\xA9" "e", "1/4", "1/4 point\xC3\xA9" "e", "1/2" }; return v; }
    inline double noteBeats (int i) { static constexpr double b[9] { 0.125, 0.25, 0.375, 1.0 / 3.0, 0.5, 0.75, 1.0, 1.5, 2.0 }; return b[std::clamp (i, 0, 8)]; }

    inline const ModuleDesc& desc()
    {
        static const ModuleDesc d = []
        {
            ModuleDesc m;
            m.type = "acid";
            m.name = "Acid Lover";
            m.family = "Basses";
            m.principle = "Basse acide transistor : carr\xC3\xA9 et scie mesur\xC3\xA9s, filtre \xC3\xA0 diodes, accent qui s'accumule, gliss\xC3\xA9, p\xC3\xA9" "dale, \xC3\xA9" "cho, r\xC3\xA9verb\xC3\xA9ration";
            m.params = {
                C ("wave", "Forme", { "Scie", "Carr\xC3\xA9" }),
                P ("tune", "Accord", "dt", -12, 12, 0),
                P ("fine", "Fin", "ct", -50, 50, 0),
                P ("cutoff", "Coupure", "Hz", 40, 8000, 500, 0.3f),
                P ("reso", "R\xC3\xA9sonance", "%", 0, 100, 70),
                P ("envmod", "Modulation", "%", 0, 100, 50),
                P ("decay", "D\xC3\xA9" "clin", "ms", 150, 2500, 700, 0.5f),
                P ("accent", "Accent", "%", 0, 100, 70),
                P ("glide", "Gliss\xC3\xA9", "ms", 10, 300, 60, 0.5f),
                P ("drive", "Saturation", "dB", 0, 24, 0),
                P ("ampdecay", "D\xC3\xA9" "clin ampli", "ms", 100, 4000, 1230, 0.4f),
                P ("accthr", "Seuil accent", "%", 50, 100, 80),
                P ("level", "Niveau", "dB", -24, 6, -4),
                P ("keytrack", "Suivi clavier", "%", 0, 100, 0),
                P ("dist", "Drive", "%", 0, 100, 45),
                P ("blend", "M\xC3\xA9lange", "%", 0, 100, 0),
                C ("sq303", "Carr\xC3\xA9 d'origine", offOn(), 1),
                P ("pw", "Largeur", "%", 5, 95, 50),
                P ("lfopw", "LFO \xE2\x86\x92 largeur", "%", 0, 100, 0),
                P ("lforate", "Vitesse LFO", "Hz", 0.05f, 20, 0.8f, 0.4f),
                P ("hp", "Passe-haut", "Hz", 10, 500, 44.5f, 0.4f),
                P ("mindecay", "D\xC3\xA9" "clin minimum", "ms", 30, 1000, 200, 0.5f),
                P ("smooth", "Adoucir le VCA", "%", 0, 100, 0),
                C ("raton", "Distorsion", offOn(), 0),
                P ("rathp", "Passe-haut avant", "Hz", 20, 1000, 60, 0.4f),
                P ("rattone", "Tonalit\xC3\xA9", "Hz", 400, 16000, 4500, 0.4f),
                P ("ratout", "Sortie", "dB", -24, 6, -6),
                C ("dlon", "\xC3\x89" "cho", offOn(), 0),
                P ("dlmix", "Quantit\xC3\xA9", "%", 0, 100, 25),
                C ("dltime", "Temps", noteValues(), 5),
                P ("dlright", "D\xC3\xA9" "calage droit", "%", 50, 150, 100),
                P ("dlfb", "Retour", "%", 0, 95, 40),
                P ("dlwidth", "Largeur", "%", 0, 100, 70),
                P ("dltone", "Tonalit\xC3\xA9", "Hz", 800, 16000, 4000, 0.4f),
                C ("rvon", "R\xC3\xA9verb\xC3\xA9ration", offOn(), 0),
                P ("rvmix", "M\xC3\xA9lange", "%", 0, 100, 18),
                P ("rvsize", "Espace", "%", 0, 100, 45),
                P ("rvdecay", "Dur\xC3\xA9" "e", "s", 0.2f, 10, 1.6f, 0.4f),
                P ("rvpre", "Pr\xC3\xA9-d\xC3\xA9lai", "ms", 0, 200, 20, 0.6f),
                P ("rvbright", "Brillance", "Hz", 1000, 16000, 5500, 0.4f),
                P ("rvlow", "Coupe-bas", "Hz", 20, 600, 180, 0.4f),
                P ("rvhigh", "Coupe-haut", "Hz", 1500, 20000, 9000, 0.4f),
            };
            m.sections = {
                { "main", "Machine", "filter", { "wave", "blend", "tune", "cutoff", "reso", "envmod", "decay", "accent", "level" }, "filter" },
                { "tweak", "R\xC3\xA9glages en plus", "global", { "sq303", "pw", "lfopw", "lforate", "hp", "mindecay", "keytrack", "smooth", "drive", "glide", "ampdecay", "accthr", "fine" }, "global" },
                { "rat", "Distorsion", "fx", { "raton", "rathp", "dist", "rattone", "ratout" }, "fx" },
                { "delay", "\xC3\x89" "cho", "fx", { "dlon", "dlmix", "dltime", "dlright", "dlfb", "dlwidth", "dltone" }, "fx" },
                { "reverb", "R\xC3\xA9verb\xC3\xA9ration", "fx", { "rvon", "rvmix", "rvsize", "rvdecay", "rvpre", "rvbright", "rvlow", "rvhigh" }, "fx" },
            };
            using V = std::vector<std::pair<std::string, float>>;
            const auto pr = [&m] (const char* name, const char* cat, V v) { m.presets.push_back ({ name, std::move (v), cat }); };
            // acide classique (la machine seule)
            pr ("Acide classique", "Acide", { { "cutoff", 420 }, { "reso", 78 }, { "envmod", 55 }, { "decay", 800 }, { "accent", 75 } });
            pr ("Carr\xC3\xA9 de Chicago", "Acide", { { "wave", 1 }, { "cutoff", 380 }, { "reso", 72 }, { "envmod", 50 }, { "decay", 900 }, { "accent", 70 } });
            pr ("Bulle ronde", "Acide", { { "cutoff", 300 }, { "reso", 60 }, { "envmod", 35 }, { "decay", 1200 }, { "accent", 55 } });
            pr ("Squelch", "Acide", { { "cutoff", 260 }, { "reso", 92 }, { "envmod", 85 }, { "decay", 450 }, { "accent", 95 } });
            pr ("Accent qui monte", "Acide", { { "cutoff", 330 }, { "reso", 88 }, { "envmod", 40 }, { "decay", 1500 }, { "accent", 100 }, { "mindecay", 260 } });
            pr ("Scie m\xC3\xA9lang\xC3\xA9" "e", "Acide", { { "blend", 35 }, { "cutoff", 450 }, { "reso", 80 }, { "envmod", 60 }, { "decay", 700 }, { "accent", 75 } });
            // acid house
            pr ("Acid house", "Acid house", { { "cutoff", 520 }, { "reso", 70 }, { "envmod", 45 }, { "decay", 1000 }, { "accent", 60 }, { "dlon", 1 }, { "dlmix", 18 }, { "dltime", 5 }, { "dlfb", 35 } });
            pr ("Entrep\xC3\xB4t", "Acid house", { { "wave", 1 }, { "cutoff", 340 }, { "reso", 82 }, { "envmod", 65 }, { "decay", 700 }, { "accent", 80 }, { "rvon", 1 }, { "rvmix", 16 }, { "rvsize", 60 } });
            pr ("Acide doux", "Acid house", { { "cutoff", 600 }, { "reso", 55 }, { "envmod", 35 }, { "decay", 1400 }, { "accent", 45 }, { "smooth", 40 } });
            // acid techno (pédale)
            pr ("Pédale grasse", "Acid techno", { { "cutoff", 380 }, { "reso", 85 }, { "envmod", 70 }, { "decay", 600 }, { "accent", 85 }, { "raton", 1 }, { "dist", 60 }, { "rattone", 3500 }, { "ratout", -10 } });
            pr ("Acide qui hurle", "Acid techno", { { "cutoff", 300 }, { "reso", 93 }, { "envmod", 80 }, { "decay", 500 }, { "accent", 95 }, { "raton", 1 }, { "dist", 75 }, { "rattone", 5000 }, { "ratout", -12 } });
            pr ("Rouleau compresseur", "Acid techno", { { "wave", 1 }, { "cutoff", 280 }, { "reso", 80 }, { "envmod", 75 }, { "decay", 450 }, { "accent", 85 }, { "raton", 1 }, { "dist", 85 }, { "rattone", 2500 }, { "ratout", -12 } });
            pr ("Acide sec et gras", "Acid techno", { { "cutoff", 480 }, { "reso", 72 }, { "envmod", 55 }, { "decay", 300 }, { "ampdecay", 350 }, { "accent", 70 }, { "raton", 1 }, { "dist", 35 }, { "ratout", -8 } });
            // acid trance
            pr ("Trance acide", "Acid trance", { { "cutoff", 520 }, { "reso", 86 }, { "envmod", 65 }, { "decay", 700 }, { "accent", 80 }, { "raton", 1 }, { "dist", 40 }, { "ratout", -8 }, { "dlon", 1 }, { "dlmix", 22 }, { "dltime", 5 }, { "dlfb", 45 }, { "rvon", 1 }, { "rvmix", 14 } });
            pr ("Lead acide", "Acid trance", { { "tune", 12 }, { "cutoff", 900 }, { "reso", 82 }, { "envmod", 55 }, { "decay", 800 }, { "accent", 70 }, { "keytrack", 50 }, { "glide", 90 }, { "dlon", 1 }, { "dlmix", 28 }, { "dltime", 5 }, { "dlfb", 50 }, { "rvon", 1 }, { "rvmix", 20 } });
            pr ("Largeur qui bouge", "Acid trance", { { "wave", 1 }, { "sq303", 0 }, { "pw", 35 }, { "lfopw", 50 }, { "lforate", 0.35f }, { "cutoff", 450 }, { "reso", 80 }, { "envmod", 60 }, { "decay", 700 }, { "dlon", 1 }, { "dlmix", 20 }, { "dlwidth", 100 } });
            // psytrance, goa
            pr ("Psy roulante", "Psytrance", { { "cutoff", 300 }, { "reso", 45 }, { "envmod", 45 }, { "decay", 220 }, { "accent", 50 }, { "ampdecay", 250 }, { "hp", 30 } });
            pr ("Squelch psy", "Psytrance", { { "cutoff", 240 }, { "reso", 94 }, { "envmod", 90 }, { "decay", 300 }, { "accent", 95 }, { "mindecay", 120 }, { "raton", 1 }, { "dist", 50 }, { "ratout", -10 }, { "dlon", 1 }, { "dlmix", 15 }, { "dltime", 2 } });
            pr ("Goa qui rebondit", "Psytrance", { { "cutoff", 450 }, { "reso", 85 }, { "envmod", 65 }, { "decay", 450 }, { "accent", 75 }, { "keytrack", 30 }, { "dlon", 1 }, { "dlmix", 28 }, { "dltime", 5 }, { "dlfb", 55 } });
            pr ("Goa vitreux", "Psytrance", { { "cutoff", 1100 }, { "reso", 80 }, { "envmod", 40 }, { "decay", 350 }, { "keytrack", 70 }, { "dlon", 1 }, { "dlmix", 32 }, { "dltime", 3 }, { "dlfb", 60 }, { "rvon", 1 }, { "rvmix", 18 } });
            // free party
            pr ("Hardtek", "Free party", { { "cutoff", 340 }, { "reso", 88 }, { "envmod", 78 }, { "decay", 450 }, { "accent", 90 }, { "raton", 1 }, { "dist", 70 }, { "rattone", 4000 }, { "ratout", -12 } });
            pr ("Tribe", "Free party", { { "cutoff", 280 }, { "reso", 94 }, { "envmod", 88 }, { "decay", 380 }, { "accent", 95 }, { "raton", 1 }, { "dist", 55 }, { "ratout", -10 }, { "dlon", 1 }, { "dlmix", 16 }, { "dltime", 4 } });
            pr ("Acidcore", "Free party", { { "cutoff", 400 }, { "reso", 90 }, { "envmod", 85 }, { "decay", 300 }, { "mindecay", 110 }, { "accent", 90 }, { "raton", 1 }, { "dist", 95 }, { "rattone", 6000 }, { "ratout", -14 } });
            // basses
            pr ("Basse ronde", "Basses", { { "wave", 1 }, { "cutoff", 260 }, { "reso", 30 }, { "envmod", 30 }, { "decay", 900 }, { "accent", 30 } });
            pr ("Basse offbeat", "Basses", { { "cutoff", 380 }, { "reso", 55 }, { "envmod", 50 }, { "decay", 250 }, { "ampdecay", 300 } });
            pr ("Sous-basse acide", "Basses", { { "tune", -12 }, { "cutoff", 220 }, { "reso", 45 }, { "envmod", 40 }, { "decay", 350 }, { "hp", 15 } });
            // effets
            pr ("Sir\xC3\xA8ne", "Effets", { { "cutoff", 600 }, { "reso", 95 }, { "envmod", 30 }, { "decay", 2000 }, { "glide", 300 }, { "dlon", 1 }, { "dlmix", 40 }, { "dlfb", 70 }, { "rvon", 1 }, { "rvmix", 30 } });
            pr ("Laser", "Effets", { { "tune", 12 }, { "cutoff", 2000 }, { "reso", 92 }, { "envmod", 100 }, { "decay", 220 }, { "glide", 250 }, { "dlon", 1 }, { "dlmix", 35 }, { "dltime", 1 }, { "dlfb", 60 } });
            pr ("Grotte", "Effets", { { "cutoff", 320 }, { "reso", 88 }, { "envmod", 70 }, { "decay", 600 }, { "rvon", 1 }, { "rvmix", 45 }, { "rvsize", 90 }, { "rvdecay", 6 } });
            addFactoryBank (m); // banque d'usine (FactoryBanks.h), sons d'avant la refonte sur le nouveau moteur
            orbi::addMelodicAll (m); // 29 nov. 2026 : Orbitorium mélodique (réglages à la fin : projets plus anciens à l'arrêt)
            return m;
        }();
        return d;
    }
}

/** Voix de l'Acid Lover : le cœur acid303 ; la note est jouée au début du bloc qui suit (réglages connus). */
class AcidVoice
{
public:
    void prepare (double s) { sr = s; core.prepare (s); reset(); }
    void reset() noexcept { core.reset(); pending = pendingOff = false; }
    void setSpread (int, int) noexcept {}
    void start (int n, float velocity, bool legatoStart, int) noexcept
    {
        if (velocity >= 0.0f) vel = velocity;
        startNote = n; startLegato = legatoStart; pending = true; pendingOff = false;
    }
    void release() noexcept { if (pending) pendingOff = true; else core.release(); }
    bool isActive() const noexcept { return pending || ! core.isIdle(); }

    void render (float* L, float* R, int n, const float* p) noexcept
    {
        using namespace acid;
        acid303::Params q;
        q.blend = p[wave] < 0.5f ? p[blend] / 100.0 : 1.0 - p[blend] / 100.0;
        q.sq303 = p[sq303] >= 0.5f;
        q.pw = p[pw] / 100.0;
        q.pwLfo = p[lfopw] / 100.0;
        q.lfoHz = p[lforate];
        q.tuneSemis = (double) p[tune] + p[fine] / 100.0;
        q.cutoff = p[cutoff];
        q.reso = p[reso] / 100.0;
        q.envMod = p[envmod] / 100.0;
        q.decayMs = std::max (p[decay], p[mindecay]);
        q.accDecayMs = p[mindecay];
        q.accent = p[accent] / 100.0;
        q.keytrack = p[keytrack] / 100.0;
        q.slideMs = p[glide];
        q.ampDecayMs = p[ampDecay];
        q.preHpHz = p[hp];
        // adoucir le VCA : à 0, le clic de la machine ; plus haut, attaque et relâchement plus doux
        const auto sm = p[smooth] / 100.0;
        q.clicks = sm < 0.01;
        q.declickHz = 200.0 * std::pow (0.2, sm);
        q.ampRelMs = 1.0 + 20.0 * sm;
        q.drive = p[drive] > 0.05f ? dbToGain (p[drive]) : 1.0;
        q.level = 1.0; // le volume (réglage « level ») est appliqué en toute fin, après les effets
        if (pending)
        {
            const bool accented = vel * 100.0f >= p[accentThreshold];
            core.play (startNote, accented, startLegato, q);
            pending = false;
            if (pendingOff) { pendingOff = false; core.release(); }
        }
        core.render (L, R, n, q);
    }

private:
    double sr = 48000.0;
    float vel = 1.0f;
    int startNote = 36;
    bool pending = false, pendingOff = false, startLegato = false;
    acid303::Core core;
};

class AcidBass final : public SynthBase<AcidVoice, 1>
{
public:
    const ModuleDesc& desc() const noexcept override { return acid::desc(); }

    void prepare (double sampleRate, int blockSize) override
    {
        SynthBase<AcidVoice, 1>::prepare (sampleRate, blockSize);
        up[0].lowpass (0.45 * sampleRate, 2.0 * sampleRate, 0.5412); up[1].lowpass (0.45 * sampleRate, 2.0 * sampleRate, 1.3066);
        dn[0].lowpass (0.45 * sampleRate, 2.0 * sampleRate, 0.5412); dn[1].lowpass (0.45 * sampleRate, 2.0 * sampleRate, 1.3066);
        const auto len = (size_t) (sampleRate * 2.2) + 8;
        dlL.assign (len, 0.0f); dlR.assign (len, 0.0f);
        verb.prepare (sampleRate, blockSize);
        for (size_t i = 0; i < vp.size(); ++i) vp[i] = effects::verb::desc().params[i].def;
        reset();
    }
    void reset() noexcept override
    {
        SynthBase<AcidVoice, 1>::reset();
        for (auto& b : up) b.reset();
        for (auto& b : dn) b.reset();
        ratHpL.reset(); ratOpL.reset(); ratToneL.reset();
        std::fill (dlL.begin(), dlL.end(), 0.0f); std::fill (dlR.begin(), dlR.end(), 0.0f);
        lpL = lpR = 0.0; wpos = 0; tail = 0;
        verb.reset();
    }
    bool isActive() const noexcept override { return SynthBase<AcidVoice, 1>::isActive() || tail > 0; }

protected:
    void configure (const float*) noexcept override { setMode (true, true, 1); }

    void postProcess (float* L, float* R, int n, const float* p) noexcept override
    {
        using namespace acid;
        bool loud = false;
        for (int i = 0; i < n; ++i) if (std::abs (L[i]) > 1.0e-6f) { loud = true; break; }

        // volume avant la distorsion (comme la machine) puis distorsion : ampli opérationnel à gain
        // limité par sa bande passante, diodes de silicium tête-bêche, filtre de tonalité, sortie.
        const double vol = 1.0;
        const bool ratActive = p[ratOn] >= 0.5f;
        if (ratActive)
        {
            const auto os = 2.0 * sr;
            const auto gainDb = 6.0 + p[dist] / 100.0 * 54.0;                      // jusqu'à 60 dB
            const auto g = dbToGain (gainDb);
            const auto opFc = std::clamp (1.0e6 / g, 2500.0, 0.45 * os);           // bande passante de l'ampli
            ratHpL.highpass (p[ratHp], os);
            ratOpL.lowpass (opFc, os);
            ratToneL.lowpass (std::min ((double) p[ratTone], 0.45 * os), os);
            const auto outG = dbToGain (p[ratOut]);
            for (int i = 0; i < n; ++i)
            {
                const double x = (double) L[i] * vol;
                double y = 0.0;
                for (int k = 0; k < 2; ++k)
                {
                    auto u = up[1].process (up[0].process (k == 0 ? 2.0 * x : 0.0));
                    u = ratHpL.process (u) * g;
                    u = ratOpL.process (u);
                    // diodes tête-bêche (dures) avec un peu de rondeur
                    const auto c = u / std::pow (1.0 + std::pow (std::abs (u), 2.4), 1.0 / 2.4);
                    y = dn[1].process (dn[0].process (ratToneL.process (c)));
                }
                L[i] = R[i] = (float) (y * outG * 0.9);
            }
        }

        // écho stéréo synchronisé
        const bool dOn = p[dlOn] >= 0.5f;
        if (dOn && ! dlL.empty())
        {
            const auto len = (int) dlL.size();
            const auto beat = 60.0 / std::max (40.0, bpm) * sr;
            const auto dl = std::clamp ((int) (noteBeats ((int) std::round (p[dlTime])) * beat), 16, len - 4);
            const auto dr = std::clamp ((int) (dl * p[dlRight] / 100.0), 16, len - 4);
            const auto fb = p[dlFb] / 100.0, wd = p[dlWidth] / 100.0, mix = p[dlMix] / 100.0;
            const auto lpK = 1.0 - std::exp (-kTwoPi * std::min ((double) p[dlTone], 0.45 * sr) / sr);
            bool echoLoud = false;
            for (int i = 0; i < n; ++i)
            {
                int rl = wpos - dl; if (rl < 0) rl += len;
                int rr = wpos - dr; if (rr < 0) rr += len;
                const double eL = dlL[(size_t) rl], eR = dlR[(size_t) rr];
                lpL += (eL - lpL) * lpK; lpR += (eR - lpR) * lpK;
                const double in = 0.5 * ((double) L[i] + R[i]);
                dlL[(size_t) wpos] = (float) (in + fb * ((1.0 - wd) * lpL + wd * lpR));
                dlR[(size_t) wpos] = (float) (in * (1.0 - wd) + fb * ((1.0 - wd) * lpR + wd * lpL));
                if (++wpos >= len) wpos = 0;
                L[i] += (float) (mix * eL); R[i] += (float) (mix * eR);
                if (std::abs (eL) + std::abs (eR) > 1.0e-5) echoLoud = true;
            }
            loud = loud || echoLoud;
        }

        // réverbération
        if (p[rvOn] >= 0.5f)
        {
            using namespace effects::verb;
            vp[(size_t) size] = p[rvSize]; vp[(size_t) decay] = p[rvDecay]; vp[(size_t) predelay] = p[rvPre];
            vp[(size_t) brightness] = p[rvBright]; vp[(size_t) lowCut] = p[rvLow]; vp[(size_t) highCut] = p[rvHigh];
            vp[(size_t) mix] = p[rvMix]; vp[(size_t) freeze] = 0.0f;
            verb.process (L, R, n, vp.data(), bpm);
            loud = true;
        }
        const auto outG = (float) dbToGain (p[level]);
        for (int i = 0; i < n; ++i) { L[i] *= outG; R[i] *= outG; }
        tail = loud ? (int) (sr * (p[rvOn] >= 0.5f ? std::max (2.5f, p[rvDecay] * 1.5f) : 2.5f) / std::max (1, n)) + 2 : (tail > 0 ? tail - 1 : 0);
    }

private:
    std::array<acid303::Biquad, 2> up, dn;
    acid303::OnePole ratHpL, ratOpL, ratToneL;
    std::vector<float> dlL, dlR;
    double lpL = 0.0, lpR = 0.0;
    int wpos = 0, tail = 0;
    effects::Reverb verb;
    std::array<float, effects::verb::numSlots> vp {};
};

} // namespace grv::instruments
