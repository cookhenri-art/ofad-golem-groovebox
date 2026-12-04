/*
    Groovebox — OFAD — AGPL-3.0-or-later

    « Guitare nylon » et « Guitare électrique » (3 déc. 2026) — modélisation physique (principe repris des
    guitares modélisées de référence ; ni nom, ni façade, ni son d'origine, aucun échantillon) :
      - corde à guide d'onde, DEUX plans de vibration (parallèle et perpendiculaire à la table, accord et
        tenue un peu différents : battements lents et double décroissance), légère raideur (cordes filées),
        pertes qui amortissent plus vite les aigus, lecture interpolée (glissés, tirés, vibrato sans clic) ;
      - pincé : pulpe du doigt, ongle ou médiator (forme et durée de l'impulsion), position du pincé (peigne),
        force selon la vélocité, petit bruit de doigt ; étouffé de la paume ; liés (hammer-on) en jeu mono ;
        grattage des accords (vers le bas, vers le haut, alterné) ;
      - NYLON : caisse de résonance (résonance de l'air vers 100 Hz, modes de la table et du fond, souffle de
        la caisse) ; cordes filées plus brillantes dans le grave, nylon plus doux dans l'aigu ;
      - ÉLECTRIQUE : micros (manche, chevalet, les deux ; simple ou double bobinage) qui lisent la corde à leur
        place (peigne) avec leur résonance et la commande de ton ; ampli (clair, crunch, saturé) avec grave /
        médium / aigu, et baffle ; chorus.
    Sources : Välimäki, Huopaniemi, Karjalainen, Jánosy, « Physical modeling of plucked string instruments »
    (JAES 1996) ; Karjalainen, Välimäki, Tolonen (CMJ 1998) ; Laurson, Erkut, Välimäki (CMJ 2001) ; Bilbao (DAFx 2024).
*/

#pragma once

#include "../synth/SynthBase.h"
#include "../synth/Physical.h"
#include <bit>   // std::popcount (MSVC ne connaît pas __builtin_popcount)

namespace grv::instruments
{

using namespace grv::engine;
using namespace grv::synth;

namespace gtr
{
    // réglages communs aux deux guitares (mêmes positions au début), puis ceux propres à chacune
    enum Common { level = 0, dyn, pluck, position, bright, sustain, mute, release, noise, strum, strumDir, playMode, chords, style, styleRate, tune, width, eqLow, eqLowMid, eqHighMid, eqHigh, commonCount };
    enum Style { stChord = 0, stArp, stTravis, stBassChord, stRhythm, numStyles };
    enum Nylon { body = commonCount, bodySize, strings, mic, micDist, room, nylonCount };
    enum Electric { pickup = commonCount, coil, toneKnob, ampMode, gain, ampBass, ampMid, ampTreble, chorusAmt, electricCount };

    inline void addCommon (ModuleDesc& m, int pluckDef, double sustainDef, double brightDef, double strumDef)
    {
        m.params = {
            P ("level", "Niveau", "dB", -24, 6, -3),
            P ("dyn", "Dynamique", "%", 0, 100, 65),
            C ("pluck", "Attaque", { "Pulpe", "Ongle", "M\xC3\xA9" "diator" }, pluckDef),
            P ("position", "Position du pinc\xC3\xA9", "%", 0, 100, 35),
            P ("bright", "Brillance", "%", 0, 100, (float) brightDef),
            P ("sustain", "Tenue", "%", 0, 100, (float) sustainDef),
            P ("mute", "\xC3\x89touff\xC3\xA9", "%", 0, 100, 0),
            P ("release", "Rel\xC3\xA2" "chement", "ms", 20, 2000, 150, 0.4f),
            P ("noise", "Bruits de doigts", "%", 0, 100, 25),
            P ("strum", "Grattage", "ms", 0, 80, (float) strumDef),   // 3 déc. (Henrico : accords plaqués « piano ») : une main égrène toujours un peu
            C ("strumdir", "Sens du grattage", { "Vers le bas", "Vers le haut", "Altern\xC3\xA9" }, 0),
            C ("playmode", "Jeu", { "Polyphonique", "Mono li\xC3\xA9" }, 0),
            // 3 déc. 2026 (technique des guitares virtuelles du marché) : l'accord du clavier rejoué comme un guitariste
            C ("chords", "Accords", { "Tels quels", "Comme un guitariste" }, 1),
            // 3 déc. 2026 (Henrico : « le picking, c'est le style de jeu ») : l'accord tenu joué en rythme, au tempo
            C ("style", "Style de jeu", { "Plaqu\xC3\xA9", "Arp\xC3\xA8ge aux doigts", "Picking pouce altern\xC3\xA9", "Basse + accord", "Grattage rythmique" }, 0),
            C ("stylerate", "Valeur", { "Croches", "Doubles croches", "Triolets" }, 0),
            P ("tune", "Accord", "dt", -12, 12, 0),
            P ("width", "Largeur", "%", 0, 100, 50),
            // 3 déc. 2026 (Henrico) : égaliseur 4 bandes intégré, pour doser chaque tranche
            P ("eqlow", "\xC3\x89gal. grave", "dB", -12, 12, 0),
            P ("eqlowmid", "\xC3\x89gal. bas-m\xC3\xA9" "dium", "dB", -12, 12, 0),
            P ("eqhighmid", "\xC3\x89gal. haut-m\xC3\xA9" "dium", "dB", -12, 12, 0),
            P ("eqhigh", "\xC3\x89gal. aigu", "dB", -12, 12, 0),
        };
    }

    inline const ModuleDesc& nylonDesc()
    {
        static const ModuleDesc d = []
        {
            ModuleDesc m;
            m.type = "gtrny";
            m.name = "Guitare nylon";
            m.family = "Guitares";
            m.principle = "Mod\xC3\xA9lisation physique : cordes \xC3\xA0 guide d'onde (deux plans de vibration), pinc\xC3\xA9 \xC3\xA0 la pulpe, \xC3\xA0 l'ongle ou au m\xC3\xA9" "diator, caisse de r\xC3\xA9sonance, grattage des accords";
            addCommon (m, 0, 50, 45, 40);
            m.params[(size_t) level].def = 0.0f;    // niveaux mesurés (PresetCheck) ; 4 déc. : +2 dB (joué note à note)
            m.params.push_back (P ("body", "Caisse", "%", 0, 100, 55));
            m.params.push_back (P ("bodysize", "Taille de la caisse", "%", 0, 100, 50));
            // 3 déc. 2026 (Henrico) : la même guitare acoustique en cordes nylon (classique) ou acier (folk)
            m.params.push_back (C ("strings", "Cordes", { "Nylon", "Acier (folk)" }, 0));
            // 4 déc. 2026 (Henrico) : la prise de son — micro devant la rosace, capteur sous le chevalet, ou les deux ; distance
            // du micro (près : plus de grave et de caisse ; loin : plus de pièce) ; pièce autour de la guitare
            m.params.push_back (C ("mic", "Prise de son", { "Micro (rosace)", "Capteur (chevalet)", "Les deux" }, 0));
            m.params.push_back (P ("micdist", "Distance du micro", "%", 0, 100, 40));
            m.params.push_back (P ("room", "Pi\xC3\xA8" "ce", "%", 0, 100, 0));
            m.sections = {
                { "play", "Jeu", "osc", { "pluck", "position", "dyn", "style", "stylerate", "strum", "strumdir", "chords", "playmode", "noise" }, "osc" },
                { "string", "Cordes et caisse", "filter", { "strings", "bright", "sustain", "mute", "release", "body", "bodysize", "tune", "width", "level" }, "filter" },
                { "eq", "\xC3\x89galiseur", "env", { "eqlow", "eqlowmid", "eqhighmid", "eqhigh" }, "global" },
                { "mic", "Prise de son", "fx", { "mic", "micdist", "room" }, "fx" },
            };
            m.presets = {
                { "Nylon classique", { { "level", 0 } }, "Nylon" },
                { "Nylon à l'ongle", { { "pluck", 1 }, { "bright", 60 }, { "position", 25 }, { "level", -2 } }, "Nylon" },
                { "Nylon doux (bossa)", { { "pluck", 0 }, { "position", 50 }, { "bright", 32 }, { "body", 65 }, { "level", 2 } }, "Nylon" },
                { "Nylon grattée", { { "strum", 28 }, { "strumdir", 2 }, { "pluck", 1 }, { "bright", 50 }, { "level", -1 } }, "Nylon" },
                { "Nylon étouffée", { { "mute", 70 }, { "pluck", 0 }, { "bright", 40 }, { "level", 3.5 } }, "Nylon" },
                { "Nylon flamenca", { { "pluck", 1 }, { "bright", 75 }, { "position", 18 }, { "strum", 14 }, { "strumdir", 2 }, { "body", 45 }, { "level", -2 } }, "Nylon" },
                { "Nylon mélodie (liée)", { { "playmode", 1 }, { "pluck", 1 }, { "bright", 55 }, { "level", 6 } }, "Nylon" },
                { "Nylon grande caisse", { { "bodysize", 85 }, { "body", 70 }, { "bright", 42 }, { "level", 0 } }, "Nylon" },
                { "Folk (acier)", { { "strings", 1 }, { "pluck", 1 }, { "bodysize", 70 }, { "level", 1 } }, "Folk" },
                { "Folk grattée (médiator)", { { "strings", 1 }, { "pluck", 2 }, { "bodysize", 75 }, { "strumdir", 2 }, { "level", 5.5 } }, "Folk" },
                { "Folk aux doigts (picking)", { { "strings", 1 }, { "pluck", 0 }, { "style", 2 }, { "bodysize", 70 }, { "level", 6 } }, "Folk" },
                { "Folk rythmique", { { "strings", 1 }, { "pluck", 2 }, { "style", 4 }, { "bodysize", 75 }, { "level", 5 } }, "Folk" },
            };
            HubSpec hub;
            hub.envs = 0; hub.lfos = 0; hub.slots = 4; hub.arp = true;
            addModHub (m, hub);
            resolveHubPresetDests (m);
            orbi::addMelodicAll (m);
            return m;
        }();
        return d;
    }

    inline const ModuleDesc& electricDesc()
    {
        static const ModuleDesc d = []
        {
            ModuleDesc m;
            m.type = "gtrel";
            m.name = "Guitare \xC3\xA9lectrique";
            m.family = "Guitares";
            m.principle = "Mod\xC3\xA9lisation physique : cordes d'acier \xC3\xA0 guide d'onde, micros simple ou double bobinage lus \xC3\xA0 leur place, ampli clair / crunch / satur\xC3\xA9, baffle, chorus, grattage";
            addCommon (m, 2, 52, 55, 30);
            m.params[(size_t) release].def = 80.0f;
            m.params[(size_t) level].def = -1.0f;   // niveaux mesurés (PresetCheck) ; 4 déc. : gardé (crêtes de l attaque au médiator déjà à -1 dB)   // 3 déc. : lâcher plus net (enveloppe ciselée)
            m.params.push_back (C ("pickup", "Micro", { "Manche", "Manche + chevalet", "Chevalet" }, 0));
            m.params.push_back (C ("coil", "Bobinage", { "Simple", "Double" }, 0));
            m.params.push_back (P ("tone", "Ton", "%", 0, 100, 75));
            m.params.push_back (C ("ampmode", "Ampli", { "Clair", "Crunch", "Satur\xC3\xA9" }, 0));
            m.params.push_back (P ("gain", "Gain", "%", 0, 100, 30));
            m.params.push_back (P ("ampbass", "Grave", "dB", -12, 12, 0));
            m.params.push_back (P ("ampmid", "M\xC3\xA9" "dium", "dB", -12, 12, 0));
            m.params.push_back (P ("amptreble", "Aigu", "dB", -12, 12, 0));
            m.params.push_back (P ("chorus", "Chorus", "%", 0, 100, 0));
            m.sections = {
                { "play", "Jeu", "osc", { "pluck", "position", "dyn", "style", "stylerate", "strum", "strumdir", "chords", "playmode", "noise" }, "osc" },
                { "string", "Cordes et micros", "filter", { "bright", "sustain", "mute", "release", "pickup", "coil", "tone", "tune" }, "filter" },
                { "amp", "Ampli", "env", { "ampmode", "gain", "ampbass", "ampmid", "amptreble", "chorus", "width", "level" }, "global" },
                { "eq", "\xC3\x89galiseur", "env", { "eqlow", "eqlowmid", "eqhighmid", "eqhigh" }, "global" },
            };
            m.presets = {
                { "Électrique claire (manche)", { { "level", 2 } }, "Clair" },
                { "Électrique claire (chevalet)", { { "pickup", 2 }, { "tone", 85 }, { "level", -2 } }, "Clair" },
                { "Funk (manche + chevalet)", { { "pickup", 1 }, { "mute", 35 }, { "position", 20 }, { "tone", 90 }, { "level", 1 } }, "Clair" },
                { "Jazz (double, manche)", { { "coil", 1 }, { "pickup", 0 }, { "tone", 35 }, { "pluck", 0 }, { "ampbass", 3 }, { "amptreble", -3 }, { "level", 6 } }, "Clair" },
                { "Clair chorus", { { "chorus", 50 }, { "pickup", 1 }, { "tone", 80 }, { "level", 1.5 } }, "Clair" },
                { "Crunch", { { "ampmode", 1 }, { "gain", 45 }, { "coil", 1 }, { "pickup", 2 }, { "level", 0.5 } }, "Crunch" },
                { "Crunch grattée", { { "ampmode", 1 }, { "gain", 40 }, { "strum", 22 }, { "strumdir", 2 }, { "level", 0.5 } }, "Crunch" },
                { "Saturée (rythmique étouffée)", { { "ampmode", 2 }, { "gain", 60 }, { "coil", 1 }, { "pickup", 2 }, { "mute", 55 }, { "level", -1.5 } }, "Saturé" },
                { "Saturée lead (liée)", { { "ampmode", 2 }, { "gain", 75 }, { "coil", 1 }, { "pickup", 2 }, { "playmode", 1 }, { "sustain", 90 }, { "ampmid", 3 }, { "level", 6 } }, "Saturé" },
            };
            HubSpec hub;
            hub.envs = 0; hub.lfos = 0; hub.slots = 4; hub.arp = true;
            addModHub (m, hub);
            resolveHubPresetDests (m);
            orbi::addMelodicAll (m);
            return m;
        }();
        return d;
    }
}

/** Corde de guitare : boucle de longueur variable lue par interpolation de Lagrange (3e ordre), raideur légère,
    pertes ; retune() change la hauteur sans recalculer les filtres (glissés, vibrato). */
struct GuitarString
{
    static constexpr int maxLen = 4096;
    std::array<float, maxLen> buf {};
    int w = 0, nDisp = 2;
    double delay = 100.0, hz = 110.0, fixed = 0.0;
    std::array<phys::Allpass1, 2> disp {};
    phys::LossFilter loss;

    void clear() noexcept { buf.fill (0.0f); w = 0; for (auto& d : disp) d.clear(); loss.clear(); }

    void tune (double f0, double B, double t60Low, double t60High, double sr) noexcept
    {
        // même calcul que la corde de piano (phys::WaveString), réduit à 2 étages de raideur
        phys::WaveString<8, 2> calc;
        calc.tune (f0, B, t60Low, t60High, sr, B > 1.0e-7 ? 2 : 0);
        for (int i = 0; i < 2; ++i) disp[(size_t) i].a = calc.disp[(size_t) i].a;
        nDisp = calc.nDisp;
        loss.g = calc.loss.g; loss.b = calc.loss.b;
        const auto w0 = phys::twoPi * f0 / sr;
        fixed = nDisp * phys::Allpass1::phaseDelay (disp[0].a, w0) + phys::LossFilter::phaseDelay (loss.b, w0) + 1.0; // +1 : Lagrange centré
        retune (f0, sr);
    }
    void retune (double f0, double sr) noexcept
    {
        hz = f0;
        delay = std::clamp (sr / f0 - fixed, 2.0, (double) maxLen - 4.0);
    }
    double tick (double in) noexcept
    {
        // lecture fractionnaire (Lagrange 3e ordre sur 4 points)
        const auto d = delay;
        const int di = (int) d; const auto fr = d - di;
        auto at = [&] (int k) { int r = w - k; if (r < 0) r += maxLen; return (double) buf[(size_t) r]; };
        const auto ym1 = at (di - 1), y0 = at (di), y1 = at (di + 1), y2 = at (di + 2);
        const auto c0 = -fr * (fr - 1.0) * (fr - 2.0) / 6.0, c1 = (fr + 1.0) * (fr - 1.0) * (fr - 2.0) / 2.0;
        const auto c2 = -(fr + 1.0) * fr * (fr - 2.0) / 2.0, c3 = (fr + 1.0) * fr * (fr - 1.0) / 6.0;
        double y = c0 * ym1 + c1 * y0 + c2 * y1 + c3 * y2;
        for (int i = 0; i < nDisp; ++i) y = disp[(size_t) i].process (y);
        y = loss.process (y);
        buf[(size_t) w] = (float) (y + in);
        if (++w >= maxLen) w = 0;
        return y;
    }
    /** Valeur sortie il y a k échantillons (lecture des micros). */
    double past (int k) const noexcept { int r = w - 1 - k; while (r < 0) r += maxLen; return buf[(size_t) r]; }
};

template <bool Electric>
class GuitarVoice
{
public:
    static constexpr int maxExc = 1024;

    void prepare (double s) { sr = s; reset(); }
    void reset() noexcept { h.clear(); v.clear(); active = false; gate = false; pending = false; excLen = excPos = 0; relNoise = 0.0; outHist.fill (0.0f); hw = 0; }
    void setSpread (int, int) noexcept {}
    void start (int n, float vel, bool legatoStart, int) noexcept
    {
        legatoNow = legatoStart && active && ! pending;   // pas encore pincée : la nouvelle note est pincée (pas liée)
        note = n; if (vel >= 0.0f) velocity = vel;
        pending = true; gate = true; active = true;
    }
    void release() noexcept { gate = false; damp = true; }
    bool isActive() const noexcept { return active; }
    /** 3 déc. 2026 : la corde qui joue la note (0 = Mi grave … 5 = Mi aigu), sa case, un décalage du point de pincé et
        l'accord propre de la corde (aucune guitare n'est juste comme un piano : chaque corde a son petit écart). */
    void setString (int s, int f, double pickJit, double cents) noexcept { strIdx = s; fret = f; pickOff = pickJit; centsOff = cents; }

    void render (float* L, float* R, int n, const float* p) noexcept
    {
        using namespace gtr;
        if (pending) { pending = false; legatoNow ? hammerOn (p) : pluckString (p); legatoNow = false; }
        if (damp) { damp = false; applyRelease (p); }
        // hauteur suivie en continu (pitch bend et vibrato passent par l'accord)
        const auto f = 440.0 * std::pow (2.0, (note + p[gtr::tune] + centsOff * 0.01 - 69.0) / 12.0);
        if (std::abs (f - curHz) > 1.0e-6 * f) { h.retune (f, sr); v.retune (f * vDetune, sr); curHz = f; }
        if constexpr (Electric) setupAmp (p);
        const auto noiseAmt = p[gtr::noise] / 100.0;
        const auto pan = std::clamp ((note - 60.0) / 30.0, -1.0, 1.0) * p[width] / 100.0 * 0.5;
        const auto gl = std::sqrt (0.5 * (1.0 - pan)), gr = std::sqrt (0.5 * (1.0 + pan));
        double e = 0.0;
        for (int i = 0; i < n; ++i)
        {
            const double x = excPos < excLen ? (double) exc[(size_t) excPos++] : 0.0;
            if (dampLeft > 0)
            {
                --dampLeft;
                const double kd = 1.0 / (0.008 * sr);
                h.loss.g += (gTgtH - h.loss.g) * kd; v.loss.g += (gTgtV - v.loss.g) * kd;
                if (dampLeft == 0) { h.loss.g = gTgtH; v.loss.g = gTgtV; }
            }
            const auto yh = h.tick (x * 0.82), yv = v.tick (x * 0.42);
            double y = yh + (Electric ? 0.25 : 0.55) * yv;
            if constexpr (Electric)
            {
                // micros : chaque micro lit la corde à sa place (somme de la corde et de son reflet retourné)
                outHist[(size_t) hw] = (float) y; hw = (hw + 1) & (histLen - 1);
                auto read = [&] (double frac) {
                    const int k = std::clamp ((int) std::lround (2.0 * frac * sr / curHz), 1, histLen - 1);
                    return y - (double) outHist[(size_t) ((hw - 1 - k) & (histLen - 1))];
                };
                const auto neck = read (pickNeck), bridge = read (pickBridge);
                y = pickupSel == 0 ? neck : pickupSel == 2 ? bridge * 1.35 : 0.65 * (neck + bridge * 1.2);
            }
            if (relNoise > 1.0e-6) { relRise += (1.0 - relRise) * (1.0 / (0.003 * sr)); relLp += (nz.next() - relLp) * 0.15; y += relLp * relNoise * relRise * noiseAmt; relNoise *= 0.996; }
            y *= outGain;
            if constexpr (Electric) y = ampStage (y);
            L[i] += (float) (y * gl);
            R[i] += (float) (y * gr);
            e += y * y;
        }
        if (! gate && excPos >= excLen && e / std::max (1, n) < 1.0e-12 && relNoise < 1.0e-6) active = false;
    }

private:
    static constexpr int histLen = 4096;

    // 3 déc. 2026 (Henrico : « dès que des notes sont ensemble, ça fait bouillie ») : chaque corde passe par sa propre
    // saturation (comme les guitares à micro hexaphonique) — les notes d'un accord ne se mélangent pas dans la lampe,
    // l'accord reste net ; la saturation suit l'enveloppe de la corde (elle s'éteint avec elle)
    void setupAmp (const float* p) noexcept
    {
        using namespace gtr;
        ampMode = std::clamp ((int) p[gtr::ampMode], 0, 2);
        const auto g = p[gain] / 100.0;
        drive = ampMode == 0 ? 0.5 + 1.5 * g : ampMode == 1 ? 1.5 + 4.5 * g : 4.0 + 14.0 * g;
        if (p[toneKnob] != lastTone || p[coil] != lastCoil)
        {
            // résonance du micro (bobine et câble) : simple ≈ 4,6 kHz pointu, double ≈ 2,6 kHz plus large ; le ton la descend
            const bool dbl = p[coil] > 0.5f;
            const auto tk = p[toneKnob] / 100.0;
            vPk.lowpass ((dbl ? 2600.0 : 4600.0) * (0.35 + 0.65 * tk), (dbl ? 1.1 : 2.2) * (0.5 + 0.5 * tk), sr);
            lastTone = p[toneKnob]; lastCoil = p[coil];
        }
    }
    double ampStage (double x) noexcept
    {
        x = vPk.process (x);
        const auto ax = std::abs (x);
        vEnv = ax > vEnv ? ax + (vEnv - ax) * envAtk : ax + (vEnv - ax) * envRel;
        // 3 déc. 2026 (Henrico : « une enveloppe beaucoup plus ciselée ») : l'attaque de chaque corde ressort, le corps
        // de la note se range derrière (rapport d'un suiveur rapide et d'un suiveur lent, comme un « transient designer »)
        vFast = ax > vFast ? ax + (vFast - ax) * fAtk : ax + (vFast - ax) * fRel;
        vSlow = ax > vSlow ? ax + (vSlow - ax) * sAtk : ax + (vSlow - ax) * sRel;
        x *= std::clamp (std::pow ((vFast + 1.0e-6) / (vSlow + 1.0e-6), ampMode == 0 ? 0.3 : 0.35), 0.7, 1.8);
        if (ampMode == 0) return 0.7 * std::tanh (drive * x) / drive;
        const auto xe = vAa.process (x + 0.25 * (vPre.process (x) - x));   // grave à peine serré, aigus durs filtrés avant la lampe
        const auto e = std::max (1.0e-5, vEnv);
        const auto y = (std::tanh (drive * xe + 0.06) - std::tanh (0.06)) / std::tanh (drive * e + 0.06);
        // une vraie lampe comprime : la note tient (comme une guitare saturée), mais s'éteint quand la corde s'arrête
        // (pas de mur de souffle derrière : la compression suit l'enveloppe de la corde, avec une porte en dessous de −66 dB)
        const auto alpha = ampMode == 2 ? 0.5 : 0.7;
        const auto gate = std::clamp ((e - 5.0e-4) / 1.5e-3, 0.0, 1.0);
        return y * std::pow (e, alpha) * std::pow (0.25, 1.0 - alpha) * gate * (ampMode == 2 ? 1.0 : 0.9);
    }

    void setupString (const float* p) noexcept
    {
        using namespace gtr;
        const auto f0 = 440.0 * std::pow (2.0, (note + p[gtr::tune] + centsOff * 0.01 - 69.0) / 12.0);
        curHz = f0;
        // cordes filées dans le grave (plus raides, plus brillantes en nylon), acier ou nylon lisse dans l'aigu
        const bool wound = strIdx >= 0 ? strIdx <= (Electric ? 2 : 2) : note < 55;   // Mi, La, Ré filées
        const bool steel = ! Electric && p[gtr::commonCount + 2] > 0.5f;   // nylon : réglage « Cordes »
        steelStr = steel;
        const auto B = Electric || steel ? (wound ? 1.1e-4 : 5.0e-5) : (wound ? 4.0e-5 : 1.2e-5);
        const auto sus = 0.35 + 1.3 * p[sustain] / 100.0;
        const auto muteAmt = p[mute] / 100.0;
        double t60 = (Electric ? 9.0 : steel ? 7.5 : 4.5) * std::pow (2.0, -(note - 40.0) / (Electric ? 28.0 : steel ? 26.0 : 22.0)) * sus;
        t60 = std::clamp (t60, 0.25, Electric ? 14.0 : steel ? 11.0 : 7.0);
        const auto bri = p[bright] / 100.0;
        double t60h = t60 * (Electric ? 0.10 + 0.35 * bri : steel ? (wound ? 0.12 : 0.22) + (wound ? 0.20 : 0.30) * bri : (wound ? 0.09 : 0.32) + (wound ? 0.20 : 0.50) * bri);   // 3 déc. (Henrico) : basses filées rondes (harmoniques qui tombent vite), aigus brillants qui tiennent   // 3 déc. (son de référence d'Henrico) : les aigus tiennent plus longtemps
        if (fret > 0) t60h *= std::clamp (1.0 - 0.022 * fret, 0.6, 1.0);   // plus haut sur le manche, corde plus courte et plus épaisse pour la note : plus sombre
        // étouffé de la paume : la chair touche la corde près du chevalet (tenue et aigus coupés)
        t60 = t60 * (1.0 - 0.93 * muteAmt); t60h = t60h * (1.0 - 0.97 * muteAmt);
        t60h = std::clamp (t60h, 0.02, t60);
        h.clear(); v.clear(); dampLeft = 0;
        h.tune (f0, B, t60, t60h, sr);
        vDetune = std::pow (2.0, 0.35 / 1200.0);                       // plan perpendiculaire : un peu plus haut
        v.tune (f0 * vDetune, B, t60 * 0.6, t60h * 0.6, sr);
        if constexpr (Electric)
        {
            vPre.highpass (220.0, 0.6, sr); vAa.lowpass (4200.0, 0.7, sr);
            envAtk = std::exp (-1.0 / (0.001 * sr)); envRel = std::exp (-1.0 / (0.12 * sr));
            fAtk = std::exp (-1.0 / (0.0004 * sr)); fRel = std::exp (-1.0 / (0.02 * sr));
            sAtk = std::exp (-1.0 / (0.025 * sr)); sRel = std::exp (-1.0 / (0.25 * sr));
            vFast = vSlow = 0.0; vEnv = 0.0; vPk.clear(); vPre.clear(); vAa.clear();
            pickupSel = std::clamp ((int) p[gtr::pickup], 0, 2);
            pickNeck = 0.26; pickBridge = 0.085;                       // distance au chevalet / longueur vibrante
        }
    }

    void pluckString (const float* p) noexcept
    {
        using namespace gtr;
        setupString (p);
        const auto vel = std::clamp ((double) velocity, 0.0, 1.0);
        const auto dynAmt = p[dyn] / 100.0;
        const auto amp = std::pow (std::max (0.02, vel), 0.5 + 1.4 * dynAmt);
        const int kind = std::clamp ((int) p[gtr::pluck], 0, 2);
        // impulsion du pincé : pulpe (large, ronde), ongle (courte), médiator (très courte, claquante)
        const double baseMs = Electric ? (kind == 0 ? 0.9 : kind == 1 ? 0.45 : 0.3) : (kind == 0 ? 0.9 : kind == 1 ? 0.6 : 0.7);   // acoustique : ongle et médiator moins claquants   // 3 déc. (Henrico) : pulpe un peu plus attaquée
        const bool lowStr = strIdx >= 0 ? strIdx <= 2 : note < 55;
        const auto widthS = std::max (2.0, baseMs * 0.001 * sr * (1.25 - 0.55 * vel) * std::clamp (std::pow (2.0, -(note - 52.0) / 36.0), 0.6, 1.4) * (lowStr && ! Electric ? (steelStr ? 1.25 : 1.5) : 1.0));
        const auto P = sr / curHz;
        // 3 déc. (Henrico : « de la rondeur sur la basse ») : le pouce attaque les cordes graves plus près de la rosace, avec plus de chair
        const auto beta = std::clamp (0.06 + 0.32 * p[position] / 100.0 + pickOff + (lowStr && ! Electric ? (steelStr ? 0.04 : 0.07) : 0.0), 0.04, 0.45);   // près du chevalet → plus brillant ; la main se déplace un peu d'une corde à l'autre
        const int D = std::clamp ((int) std::lround (2.0 * beta * P), 1, maxExc / 2);
        const int Wn = std::min ((int) widthS, maxExc / 2 - 1);
        excLen = std::min (maxExc, Wn + D + 1);
        std::array<double, maxExc> base {};
        for (int k = 0; k < Wn; ++k)
        {
            const auto t = (double) k / Wn;
            double s = kind == 0 ? std::sin (3.14159265 * t) * std::sin (3.14159265 * t) : kind == 1 ? std::sin (3.14159265 * t) : (1.0 - t) * (1.0 - t);
            s += (kind > 0 ? (Electric ? 0.25 : 0.10) : 0.10) * (note < 55 ? 0.35 : 1.0) * nz.next() * (1.0 - t);   // pas de grain sur les cordes graves (rondeur)     // grain de l'ongle / du médiator (et un peu de la pulpe)
            base[(size_t) k] = s;
        }
        double sum = 0.0; for (int k = 0; k < Wn; ++k) sum += base[(size_t) k];
        const auto norm = amp * 0.9 / std::max (1.0e-6, sum) * std::sqrt (P / 100.0) * 6.0 * (! Electric && kind == 2 ? 0.5 : 1.0);   // médiator sur acoustique : même volume que les doigts
        for (int k = 0; k < excLen; ++k)
            exc[(size_t) k] = (float) (((k < Wn ? base[(size_t) k] : 0.0) - (k >= D && k - D < Wn ? base[(size_t) (k - D)] : 0.0)) * norm);
        const bool wound = strIdx >= 0 ? strIdx <= 2 : note < 55;
        // bruit du doigt ou du médiator sur la corde : un frottement bref, plus marqué sur les cordes filées (3 déc. 2026 :
        // « une suite de petites cordes qui se frottent »)
        {
            const int nN = std::min (excLen, (int) ((kind == 2 ? 0.003 : 0.005) * sr));
            const auto nAmt = amp * p[gtr::noise] / 100.0 * (wound ? 0.06 : 0.03) * (kind == 0 ? 0.6 : 1.0);
            double lp = 0.0;
            for (int k = 0; k < nN; ++k) { lp += (nz.next() - lp) * (wound ? 0.35 : 0.6); exc[(size_t) k] += (float) (lp * nAmt * (1.0 - (double) k / nN)); }
        }
        excPos = 0;
        outGain = (Electric ? 0.55 : steelStr ? 1.9 : 2.6) * std::pow (curHz / 196.0, Electric ? 0.15 : 0.32);   // 3 déc. (Henrico) : nylon, aigus plus présents   // calé : accord mf ≈ −18 dB eff.
    }

    void hammerOn (const float* p) noexcept
    {
        // lié : le doigt frappe la touche, la corde continue de vibrer à la nouvelle hauteur (petite impulsion)
        const auto f = 440.0 * std::pow (2.0, (note + p[gtr::tune] - 69.0) / 12.0);
        h.retune (f, sr); v.retune (f * vDetune, sr); curHz = f;
        const auto P = sr / f;
        excLen = std::min (maxExc, (int) std::max (3.0, P * 0.25));
        for (int k = 0; k < excLen; ++k) exc[(size_t) k] = (float) (std::sin (3.14159265 * k / excLen) * 0.04 * velocity);
        excPos = 0;
    }

    void applyRelease (const float* p) noexcept
    {
        // la main lâche la note : la corde est étouffée (pulpe), petit bruit
        const auto t = std::max (0.02, p[gtr::release] * 0.001);
        // 4 déc. 2026 (Henrico : « petit craquement ») : le doigt se pose en 8 ms (le saut de perte d'un coup claquait),
        // et le petit bruit du doigt monte en 3 ms au lieu de partir d'un coup
        gTgtH = std::min (h.loss.g, std::pow (10.0, -3.0 / (t * h.hz)));
        gTgtV = std::min (v.loss.g, std::pow (10.0, -3.0 / (t * 0.8 * v.hz)));
        dampLeft = (int) (0.04 * sr);
        relNoise = 0.004 * (0.4 + velocity); relRise = 0.0;
    }

    double gTgtH = 0.999, gTgtV = 0.999, relRise = 0.0;
    int dampLeft = 0;                          // 4 déc. 2026 : doigt en train de se poser (échantillons)
    double sr = 48000.0, curHz = 110.0, vDetune = 1.0, outGain = 0.6, relNoise = 0.0, relLp = 0.0, pickNeck = 0.26, pickBridge = 0.085;
    GuitarString h, v;
    phys::Biquad vPk, vPre, vAa;
    double vEnv = 0.0, envAtk = 0.9, envRel = 0.999, drive = 1.0, vFast = 0.0, vSlow = 0.0, fAtk = 0.9, fRel = 0.99, sAtk = 0.99, sRel = 0.999;
    float lastTone = -1.0f, lastCoil = -1.0f;
    int ampMode = 0;
    std::array<float, maxExc> exc {};
    std::array<float, histLen> outHist {};
    phys::Noise nz;
    int note = 52, excLen = 0, excPos = 0, hw = 0, pickupSel = 0, strIdx = -1, fret = 0;
    double pickOff = 0.0, centsOff = 0.0;
    bool steelStr = false;
    float velocity = 0.7f;
    bool active = false, gate = false, pending = false, damp = false, legatoNow = false;
};

namespace gtr
{
inline constexpr int openStr[6] { 40, 45, 50, 55, 59, 64 };   // Mi La Ré Sol Si Mi (accordage standard)

/** Range un accord tel quel sur les cordes (la note la plus grave sur la corde la plus grave possible). */
inline int assignAsTyped (const int* notes, int n, int* outN, int* outS) noexcept
{
    int sorted[8]; std::copy (notes, notes + n, sorted); std::sort (sorted, sorted + n);
    if (n == 1)
    {
        // note seule : la corde la plus aiguë qui peut la jouer (case la plus basse), comme un guitariste
        int st = -1; for (int k = 0; k < 6; ++k) if (openStr[k] <= notes[0]) st = k;
        outN[0] = notes[0]; outS[0] = st; return 1;
    }
    int m = 0, s = 0;
    for (int k = 0; k < n; ++k)
    {
        const int nt = sorted[k];
        while (s < 6 && ! (openStr[s] <= nt && nt - openStr[s] <= 19 && (s == 5 || nt - openStr[s] < 15 || nt < openStr[s + 1]))) ++s;
        if (s >= 6) { outN[m] = nt; outS[m] = -1; ++m; continue; }   // plus de corde : jouée sans corde attitrée
        outN[m] = nt; outS[m] = s; ++m; ++s;
    }
    return m;
}

/** Voicing de guitare : pour chaque corde de basse possible (Mi, La, Ré), une position de main ; chaque corde au-dessus
    prend la case de la fenêtre (4 cases, plus les cordes à vide en position ouverte) qui ajoute une note manquante
    de l'accord, sinon une note de l'accord, sinon elle se tait. Le meilleur voicing : toutes les notes, beaucoup de
    cordes, la basse jouée près du registre du clavier, une position basse. */
inline int guitarVoicing (const int* notes, int n, int* outN, int* outS) noexcept
{
    int lo = 127; unsigned pcs = 0;
    for (int k = 0; k < n; ++k) { lo = std::min (lo, notes[k]); pcs |= 1u << (notes[k] % 12); }
    const int bassPc = lo % 12, nPc = std::popcount (pcs);
    double best = -1.0e9; int bestN = 0, bn[6] {}, bs[6] {};
    for (int s0 = 0; s0 < 3; ++s0)
        for (int fb = (bassPc - openStr[s0] % 12 + 12) % 12; fb <= 14; fb += 12)
        {
            const bool openPos = fb <= 4;
            const int w0 = openPos ? 0 : fb - 1, w1 = openPos ? 4 : fb + 3;
            int cn[6], cs[6], m = 0; unsigned have = 0;
            cn[m] = openStr[s0] + fb; cs[m] = s0; ++m; have |= 1u << bassPc;
            int prev = cn[0];
            for (int s = s0 + 1; s < 6; ++s)
            {
                int pick = -1, pickScore = -1;
                for (int f = openPos ? 0 : w0; f <= w1; ++f)
                {
                    if (! openPos && f < w0) continue;
                    const int nt = openStr[s] + f, pc = nt % 12;
                    if (! (pcs & (1u << pc)) || nt <= prev) continue;
                    const int sc = ((have & (1u << pc)) ? 1 : 3) * 10 - (f > 0 ? 1 : 0) + (openPos && f == 0 ? 1 : 0);
                    if (sc > pickScore) { pickScore = sc; pick = nt; }
                }
                if (pick < 0) continue;   // corde étouffée
                cn[m] = pick; cs[m] = s; ++m; have |= 1u << (pick % 12); prev = pick;
            }
            const int covered = std::popcount (have & pcs);
            const double sc = covered * 100.0 - (nPc - covered) * 60.0 + m * 8.0 - std::abs (cn[0] - lo) * 1.5 - fb * 3.0;   // les guitaristes préfèrent les positions basses (cordes à vide)
            if (sc > best) { best = sc; bestN = m; std::copy (cn, cn + m, bn); std::copy (cs, cs + m, bs); }
        }
    std::copy (bn, bn + bestN, outN); std::copy (bs, bs + bestN, outS);
    return bestN;
}

} // namespace gtr

template <bool Electric>
class GuitarSynth final : public SynthBase<GuitarVoice<Electric>, 12>
{
    using Base = SynthBase<GuitarVoice<Electric>, 12>;
    // file des notes, accords en cours, note de chaque corde (3 déc. 2026 : voicing de guitariste)
    struct Pending { int note = -1; float vel = 0.0f; double wait = 0.0; int str = -1; int group = -1; };
    struct Incoming { int note = -1; float vel = 0.0f; };
    struct Group { bool used = false; int nIn = 0, nOut = 0; unsigned relMask = 0; int in[8] {}, out[8] {}, str[8] {}; float vel = 0.7f; };
    std::array<Pending, 16> queue {};
    std::array<Incoming, 16> inbox {};
    std::array<Group, 12> groups {};
    std::array<int, 6> strNote { -1, -1, -1, -1, -1, -1 };
    bool monoMode = false, asGuitarist = true, hostPlaying = false;
    int playStyle = 0, patGroup = -1, patStep = 0;
    double styleStepQ = 0.5, patNextQ = -1.0, hostPpq = 0.0, freePpq = 0.0;
public:
    const ModuleDesc& desc() const noexcept override { return Electric ? gtr::electricDesc() : gtr::nylonDesc(); }
    void prepare (double s, int b) override
    {
        Base::prepare (s, b);
        chorusFx.prepare (s);
        sb.prepare (s); roomFx.prepare (s); lastDist = -1.0f;
        ready = false;
        limAtk = 1.0 - std::exp (-1.0 / (0.0003 * s)); limRel = 1.0 - std::exp (-1.0 / (0.08 * s)); limG = 1.0;
        for (auto& q : queue) q = {};
        for (auto& in : inbox) in = {};
        for (auto& g : groups) g = {};
        strNote.fill (-1);
    }

    // 3 déc. 2026 (Henrico : « on dirait un piano qui plaque un accord ») — technique des guitares virtuelles du marché :
    // (1) un accord joué au clavier est réécrit comme un guitariste le jouerait (une note par corde, accordage standard,
    // position ouverte de préférence, sinon barrée près du registre joué) ; (2) chaque note est rangée sur une corde et
    // une nouvelle note sur la même corde étouffe l'ancienne ; (3) le grattage traverse les cordes dans l'ordre.
    void noteOn (int note, float velocity) noexcept override
    {
        if (velocity <= 0.0f) { noteOff (note); return; }
        if (monoMode) { Base::noteOn (note, velocity); this->voices[(size_t) this->lastVoice].setString (-1, 0, 0.0, 0.0); return; }
        for (auto& in : inbox) if (in.note < 0) { in.note = note; in.vel = velocity; return; }
        Base::noteOn (note, velocity);   // file pleine (ne devrait pas arriver)
    }
    void noteOff (int note) noexcept override
    {
        if (monoMode) { Base::noteOff (note); return; }
        for (auto& in : inbox) if (in.note == note) { in.note = -1; return; }   // relâchée avant d'être jouée
        for (auto& g : groups)
        {
            if (! g.used) continue;
            bool found = false;
            for (int k = 0; k < g.nIn; ++k) if (g.in[k] == note && ! (g.relMask & (1u << k))) { g.relMask |= 1u << k; found = true; break; }
            if (! found) continue;
            if (g.relMask == (1u << g.nIn) - 1u) releaseGroup (g);   // toutes les touches de l'accord lâchées
            return;
        }
        Base::noteOff (note);
    }
    void allNotesOff() noexcept override
    {
        for (auto& in : inbox) in.note = -1;
        for (auto& q : queue) q.note = -1;
        for (auto& g : groups) g = {};
        strNote.fill (-1);
        Base::allNotesOff();
    }

protected:
    void positionChanged (double ppq, bool playing) noexcept override { hostPpq = ppq; if (playing != hostPlaying) patNextQ = -1.0; hostPlaying = playing; }
    double tempo() const noexcept { return std::max (20.0, this->bpm); }
    void configure (const float* p) noexcept override
    {
        const bool mono = (int) p[gtr::playMode] == 1;
        if (mono != monoMode)
        {
            // changement de jeu : les notes en cours s'arrêtent ; celles qui attendent (boîte de réception) sont gardées
            for (auto& q : queue) q.note = -1;
            for (auto& g : groups) g = {};
            strNote.fill (-1); patGroup = -1;
            Base::allNotesOff();
            monoMode = mono;
        }
        this->setMode (mono, true, mono ? 1 : 12);
        asGuitarist = (int) p[gtr::chords] == 1;
        playStyle = mono ? 0 : std::clamp ((int) p[gtr::style], 0, (int) gtr::numStyles - 1);
        styleStepQ = (int) p[gtr::styleRate] == 1 ? 0.25 : (int) p[gtr::styleRate] == 2 ? 1.0 / 3.0 : 0.5;
        strumMs = p[gtr::strum];
        strumDir = (int) p[gtr::strumDir];
    }

    void blockStart (const float*, int n) noexcept override
    {
        if (monoMode) { for (auto& in : inbox) if (in.note >= 0) { Base::noteOn (in.note, in.vel); this->voices[(size_t) this->lastVoice].setString (-1, 0, 0.0, 0.0); in.note = -1; } return; }
        // les touches arrivées dans le même bloc forment un accord
        int ins[16], nIn = 0; float vsum = 0.0f;
        for (auto& in : inbox) if (in.note >= 0 && nIn < 8) { ins[nIn++] = in.note; vsum += in.vel; in.note = -1; }
        if (nIn > 0) startGroup (ins, nIn, vsum / nIn);
        runPattern (n);
        for (auto& q : queue)
        {
            if (q.note < 0) continue;
            q.wait -= n;
            if (q.wait > 0.0) continue;
            fire (q);
            q.note = -1;
        }
    }

    void startGroup (const int* ins, int nIn, float vel) noexcept
    {
        Group* g = nullptr;
        for (auto& x : groups) if (! x.used) { g = &x; break; }
        if (g == nullptr) { g = &groups[0]; releaseGroup (*g); }   // trop d'accords tenus : le plus ancien lâché
        *g = {};
        g->used = true; g->nIn = nIn; g->vel = vel; std::copy (ins, ins + nIn, g->in);
        unsigned pcs = 0; for (int k = 0; k < nIn; ++k) pcs |= 1u << (ins[k] % 12);
        // deux notes (quinte, octave : power chord) : le guitariste les joue telles quelles
        g->nOut = asGuitarist && nIn >= 2 && std::popcount (pcs) >= 3 ? gtr::guitarVoicing (ins, nIn, g->out, g->str) : gtr::assignAsTyped (ins, nIn, g->out, g->str);
        if (playStyle != gtr::stChord && g->nOut >= 2)
        {
            // style de jeu : l'accord est tenu, le motif le joue au tempo (premier pas tout de suite)
            patGroup = (int) (g - groups.data());
            patStep = 0; patNextQ = -1.0;
            return;
        }
        enqueueStrings (*g, -1, 0, vel, false, 0.0);
    }

    /** Met en file des cordes du voicing : toutes (first < 0), ou les cordes de rang [first, first + count) dans l'ordre
        grave → aigu ; grattées (up : vers le haut) avec la main humaine, à partir de « delay » échantillons. */
    void enqueueStrings (Group& gr, int first, int count, float vel, bool up0, double delay) noexcept
    {
        Group* g = &gr;
        // ordre des cordes (grave → aigu), sens du grattage, main humaine
        int ord[8];
        int nAll = g->nOut;
        for (int k = 0; k < nAll; ++k) ord[k] = k;
        std::sort (ord, ord + nAll, [&] (int a, int b) { return g->out[a] < g->out[b]; });
        if (first >= 0)
        {
            first = std::clamp (first, 0, nAll - 1); count = std::clamp (count, 1, nAll - first);
            for (int k = 0; k < count; ++k) ord[k] = ord[first + k];
            nAll = count;
        }
        const int nf = nAll;
        const bool up = nf > 1 && (first >= 0 ? up0 : (strumDir == 1 || (strumDir == 2 && (alt++ & 1))));
        const auto step = nf > 1 ? strumMs * 0.001 * this->sr / 4.0 : 0.0;   // « Grattage » : le temps de la main sur l'accord (3 déc. : plus délié)
        for (int k = 0; k < nf; ++k)
        {
            const int idx = ord[k], pos = up ? nf - 1 - k : k;
            rnd = rnd * 1664525u + 1013904223u; const auto j1 = ((rnd >> 8) & 0xFFFF) / 65535.0 - 0.5;
            rnd = rnd * 1664525u + 1013904223u; const auto j2 = ((rnd >> 8) & 0xFFFF) / 65535.0 - 0.5;
            float v = vel * (float) ((1.0 - 0.06 * pos / std::max (1, nf - 1)) * (1.0 + (nf > 1 ? 0.16 * j2 : 0.0)));
            if (up && nf > 3 && k < nf - 3) v *= 0.55f;   // vers le haut : les cordes graves à peine frôlées
            for (auto& q : queue) if (q.note < 0)
            {
                q.note = g->out[idx]; q.str = g->str[idx]; q.vel = std::clamp (v, 0.02f, 1.0f);
                q.wait = delay + std::max (0.0, (pos + (pos > 0 ? 0.45 * j1 : 0.0)) * step);
                q.group = (int) (g - groups.data());
                break;
            }
        }
    }

    /** 3 déc. 2026 : style de jeu. Les pas tombent sur la grille du morceau (croches, doubles, triolets) quand il joue,
        sinon sur une horloge interne partie avec l'accord. Rôles des cordes du voicing (grave → aigu) : basse, basse
        alternée (la corde suivante), et les trois cordes aiguës pour l'index, le majeur et l'annulaire. */
    void runPattern (int n) noexcept
    {
        const auto qPerSample = tempo() / 60.0 / this->sr;
        const auto q0 = hostPlaying ? hostPpq : freePpq;
        const auto q1 = q0 + n * qPerSample;
        freePpq = q1;
        if (patGroup < 0) return;
        auto& g = groups[(size_t) patGroup];
        if (! g.used || playStyle == gtr::stChord) { patGroup = -1; return; }
        if (patNextQ < 0.0) patNextQ = hostPlaying ? std::ceil (q0 / styleStepQ - 1.0e-6) * styleStepQ : q0;
        while (patNextQ < q1)
        {
            playStep (g, patStep, std::max (0.0, (patNextQ - q0) / qPerSample));
            ++patStep;
            patNextQ += styleStepQ;
        }
    }
    void playStep (Group& g, int k, double delay) noexcept
    {
        const int m = g.nOut;
        const float v = g.vel;
        const int top = std::max (0, m - 1), mid = std::max (0, m - 2), low = std::max (0, m - 3), alt2 = std::min (1, m - 1);
        const int st = k % 8;
        switch (playStyle)
        {
            case gtr::stArp:   // basse, puis les cordes aiguës en montant et en redescendant
            {
                static constexpr int roleA[8] { 0, 3, 4, 5, 4, 3, 4, 5 };
                const int r = roleA[st];
                enqueueStrings (g, r == 0 ? 0 : r == 3 ? low : r == 4 ? mid : top, 1, v * (r == 0 ? 1.0f : 0.78f), false, delay);
                break;
            }
            case gtr::stTravis: // pouce sur chaque temps (basse, basse alternée), doigts sur les contretemps
            {
                if (st % 2 == 0) enqueueStrings (g, (st / 2) % 2 == 0 ? 0 : alt2, 1, v, false, delay);
                if (st == 0) enqueueStrings (g, top, 1, v * 0.8f, false, delay);
                if (st % 2 == 1) enqueueStrings (g, st == 1 || st == 5 ? mid : st == 3 ? low : top, 1, v * 0.75f, false, delay);
                break;
            }
            case gtr::stBassChord: // basse sur 1 et 3, accord (cordes aiguës) sur 2 et 4
            {
                if (st == 0 || st == 4) enqueueStrings (g, st == 0 ? 0 : alt2, 1, v, false, delay);
                if (st == 2 || st == 6) enqueueStrings (g, std::min (2, m - 1), std::max (1, m - 2), v * 0.8f, false, delay);
                break;
            }
            case gtr::stRhythm: // bas · bas haut · haut bas haut
            {
                static constexpr int pat[8] { 1, 0, 1, 2, 0, 2, 1, 2 };   // 1 : vers le bas (tout l'accord), 2 : vers le haut (cordes aiguës)
                if (pat[st] == 1) enqueueStrings (g, 0, m, v * (st == 0 ? 1.0f : 0.85f), false, delay);
                else if (pat[st] == 2) enqueueStrings (g, std::max (0, m - 4), std::min (4, m), v * 0.62f, true, delay);
                break;
            }
            default: break;
        }
    }

    void fire (const Pending& q) noexcept
    {
        if (q.str >= 0)
        {
            // une corde ne joue qu'une note : la précédente est étouffée par la nouvelle attaque
            const int old = strNote[(size_t) q.str];
            if (old >= 0 && old != q.note) Base::noteOff (old);
            for (int s = 0; s < 6; ++s) if (s != q.str && strNote[(size_t) s] == q.note) strNote[(size_t) s] = -1;
            strNote[(size_t) q.str] = q.note;
        }
        Base::noteOn (q.note, q.vel);
        if (q.str >= 0)
        {
            static constexpr double strCents[6] { 1.5, -2.0, 2.5, -1.0, 3.0, -1.5 };   // accord propre de chaque corde
            const int fr = q.note - gtr::openStr[q.str];
            rnd = rnd * 1664525u + 1013904223u; const auto j = ((rnd >> 8) & 0xFFFF) / 65535.0 - 0.5;
            this->voices[(size_t) this->lastVoice].setString (q.str, fr, (q.str - 2.5) * 0.008 + 0.02 * j, strCents[q.str] + 0.15 * fr + 1.2 * j);
        }
        else this->voices[(size_t) this->lastVoice].setString (-1, 0, 0.0, 0.0);
    }

    void releaseGroup (Group& g) noexcept
    {
        const int gi = (int) (&g - groups.data());
        if (patGroup == gi) patGroup = -1;
        for (auto& q : queue) if (q.note >= 0 && q.group == gi) q.note = -1;   // pas encore grattée : annulée
        for (int k = 0; k < g.nOut; ++k)
        {
            const int nt = g.out[k], s = g.str[k];
            if (s >= 0) { if (strNote[(size_t) s] != nt) continue; strNote[(size_t) s] = -1; }   // déjà étouffée par une autre note
            // la note peut aussi appartenir à un autre accord encore tenu
            bool held = false;
            for (auto& o : groups) if (&o != &g && o.used) for (int i = 0; i < o.nOut; ++i) if (o.out[i] == nt) held = true;
            if (! held) Base::noteOff (nt);
        }
        g = {};
    }

    static double safePeak (double x) noexcept
    {
        const auto a = std::abs (x);
        return a < 0.95 ? x : std::copysign (0.95 + 0.05 * std::tanh ((a - 0.95) / 0.05), x);
    }
    double limG = 1.0, limAtk = 0.07, limRel = 0.0003;
    static double softPeak (double x) noexcept
    {
        const auto a = std::abs (x);
        return a < 0.7 ? x : std::copysign (0.7 + 0.3 * std::tanh ((a - 0.7) / 0.3), x);
    }
    void applyEq (float* L, float* R, int n, const float* p) noexcept
    {
        using namespace gtr;
        if (p[eqLow] == 0.0f && p[eqLowMid] == 0.0f && p[eqHighMid] == 0.0f && p[eqHigh] == 0.0f) return;
        if (p[eqLow] != eqLast[0] || p[eqLowMid] != eqLast[1] || p[eqHighMid] != eqLast[2] || p[eqHigh] != eqLast[3])
        {
            for (int c = 0; c < 2; ++c)
            {
                eqB[(size_t) c][0].lowShelf (110.0, p[eqLow], this->sr);
                eqB[(size_t) c][1].peak (450.0, 0.9, p[eqLowMid], this->sr);
                eqB[(size_t) c][2].peak (2000.0, 0.9, p[eqHighMid], this->sr);
                eqB[(size_t) c][3].highShelf (6000.0, p[eqHigh], this->sr);
            }
            eqLast = { p[eqLow], p[eqLowMid], p[eqHighMid], p[eqHigh] };
        }
        for (int i = 0; i < n; ++i)
        {
            double l = L[i], r = R[i];
            for (auto& b : eqB[0]) l = b.process (l);
            for (auto& b : eqB[1]) r = b.process (r);
            L[i] = (float) l; R[i] = (float) r;
        }
    }
    void postProcess (float* L, float* R, int n, const float* p) noexcept override
    {
        postProcessBody (L, R, n, p);
        applyEq (L, R, n, p);
    }
    void postProcessBody (float* L, float* R, int n, const float* p) noexcept
    {
        const auto out = dbToGain (p[gtr::level]);
        if constexpr (! Electric)
        {
            using namespace gtr;
            if (! ready || p[bodySize] != lastSize || p[strings] != lastStrings)
            {
                // modes de la caisse d'une guitare classique (air, table, fond), décalés par la taille
                static constexpr double fq[8] { 98.0, 195.0, 240.0, 390.0, 520.0, 740.0, 1050.0, 1650.0 };
                static constexpr double qs[8] { 6.0, 12.0, 10.0, 9.0, 8.0, 7.0, 6.0, 5.0 };   // 3 déc. : résonance de l'air moins pointue (le Sol grave ne boume plus)
                static constexpr double gs[8] { 0.6, 0.6, 0.4, 0.4, 0.35, 0.3, 0.22, 0.15 };
                const auto k = std::pow (2.0, -(p[bodySize] - 50.0) / 100.0 * 0.6);
                for (int i = 0; i < 8; ++i) { bodyL[(size_t) i].set (fq[i] * k, qs[i], this->sr); bodyR[(size_t) i].set (fq[i] * k * 1.015, qs[i], this->sr); bodyG[(size_t) i] = gs[i]; }
                hpL.highpass (58.0, 0.7, this->sr); hpR.highpass (58.0, 0.7, this->sr);
                // 3 déc. 2026 : courbe calée sur le son de référence d'Henrico (guitare classique et folk enregistrée) :
                // moins de grave sous 120 Hz, un médium moins « boîte », des aigus de cordes bien présents
                lsL.lowShelf (75.0, -3.0, this->sr); lsR.lowShelf (75.0, -3.0, this->sr);   // seulement le sous-grave : la fondamentale des basses reste (rondeur)
                const bool st = p[strings] > 0.5f;   // acier : déjà brillant, moins d'égalisation
                lastStrings = p[strings];
                mdL.peak (1000.0, 0.7, st ? -6.0 : -9.0, this->sr); mdR.peak (1000.0, 0.7, st ? -6.0 : -9.0, this->sr);
                p3L.peak (3500.0, 0.9, st ? 2.0 : 5.0, this->sr); p3R.peak (3500.0, 0.9, st ? 2.0 : 5.0, this->sr);   // + 2e référence (« Road Trippin' ») : brillance des cordes vers 3-5 kHz
                prL.highShelf (2400.0, st ? 5.0 : 10.5, this->sr); prR.highShelf (2400.0, st ? 5.0 : 10.5, this->sr);
                sb.setDecay (0.35, 0.08);
                // capteur sous le chevalet : la corde presque sans la caisse, médium nasillard, aigus coupés
                pzHpL.highpass (90.0, 0.7, this->sr); pzHpR.highpass (90.0, 0.7, this->sr);
                pzPkL.peak (1200.0, 1.0, 4.0, this->sr); pzPkR.peak (1200.0, 1.0, 4.0, this->sr);
                pzLpL.lowpass (7000.0, 0.7, this->sr); pzLpR.lowpass (7000.0, 0.7, this->sr);
                roomFx.setDecay (0.7, 0.25);
                lastSize = p[bodySize]; ready = true;
            }
            const auto wet = p[body] / 100.0;
            const int micSel = std::clamp ((int) std::lround (p[mic]), 0, 2);
            const double micW = micSel == 1 ? 0.0 : micSel == 2 ? 0.55 : 1.0, pzW = 1.0 - micW;
            if (p[micDist] != lastDist) { const double prox = (40.0 - p[micDist]) / 40.0 * 3.0; pxL.lowShelf (160.0, prox, this->sr); pxR.lowShelf (160.0, prox, this->sr); lastDist = p[micDist]; }
            const double roomW = std::min (1.0, p[room] / 100.0 * 0.6 + std::max (0.0, (p[micDist] - 40.0) / 60.0) * 0.15);
            for (int i = 0; i < n; ++i)
            {
                double l = L[i], r = R[i], bl = 0.0, br = 0.0;
                for (int k = 0; k < 8; ++k) { bl += bodyL[(size_t) k].process (l) * bodyG[(size_t) k]; br += bodyR[(size_t) k].process (r) * bodyG[(size_t) k]; }
                double al, ar; sb.process (l * 0.5, r * 0.5, al, ar);
                const double dl = l, dr = r;
                l = p3L.process (prL.process (mdL.process (lsL.process (hpL.process (l * (1.0 - 0.35 * wet) + wet * (bl * 1.6 + al * 0.35))))));
                r = p3R.process (prR.process (mdR.process (lsR.process (hpR.process (r * (1.0 - 0.35 * wet) + wet * (br * 1.6 + ar * 0.35))))));
                l = pxL.process (l); r = pxR.process (r);
                if (pzW > 0.0)
                {
                    const double ql = pzLpL.process (pzPkL.process (pzHpL.process (dl * 1.8 + wet * bl * 0.3)));
                    const double qr = pzLpR.process (pzPkR.process (pzHpR.process (dr * 1.8 + wet * br * 0.3)));
                    l = micW * l + pzW * ql; r = micW * r + pzW * qr;
                }
                if (roomW > 0.001) { double rl, rr; roomFx.process (l * 0.4, r * 0.4, rl, rr); l += roomW * rl; r += roomW * rr; }
                // 4 déc. 2026 (Henrico : « petit craquement » du nylon) : l'arrondi des crêtes se faisait échantillon par échantillon,
                // sur un son aux aigus poussés (+15 dB) : il déformait les attaques (craquement). Un limiteur à enveloppe
                // (attaque 0,3 ms, retour 80 ms) baisse le gain en douceur ; l'arrondi ne reste qu'en sécurité au-dessus de 0,95
                l *= out; r *= out;
                const double pk = std::max (std::abs (l), std::abs (r));
                const double want = pk > 0.75 ? 0.75 / pk : 1.0;
                limG = want < limG ? limG + (want - limG) * limAtk : limG + (want - limG) * limRel;
                L[i] = (float) safePeak (l * limG); R[i] = (float) safePeak (r * limG);
            }
        }
        else
        {
            using namespace gtr;
            const int mode = std::clamp ((int) p[ampMode], 0, 2);
            if (! ready || p[toneKnob] != lastTone || p[coil] != lastCoil || p[ampBass] != lastB || p[ampMid] != lastM || p[ampTreble] != lastT)
            {
                for (auto* f : { &bL, &bR }) f->lowShelf (180.0, p[ampBass] + (p[coil] > 0.5f ? 3.0f : 1.5f), this->sr);   // double bobinage : plus gras
                for (auto* f : { &mL, &mR }) f->peak (750.0, 0.9, p[ampMid], this->sr);
                for (auto* f : { &tL, &tR }) f->highShelf (2600.0, p[ampTreble], this->sr);
                // baffle 1 × 12 : résonance grave, coupure vers 5 kHz, petit creux
                for (auto* f : { &cab1L, &cab1R }) f->peak (100.0, 1.1, 5.0, this->sr);   // 3 déc. (Henrico : « pas de basse ») : le baffle pousse le grave
                for (auto* f : { &bodyShL, &bodyShR }) f->lowShelf (170.0, 6.0, this->sr);   // 3 déc. : du corps et du grave en saturé
                for (auto* f : { &cab2L, &cab2R }) f->lowpass (5200.0, 0.8, this->sr);
                for (auto* f : { &cab3L, &cab3R }) f->peak (2400.0, 2.0, -3.0, this->sr);
                for (auto* f : { &hpL, &hpR }) f->highpass (55.0, 0.6, this->sr);
                lastTone = p[toneKnob]; lastCoil = p[coil]; lastB = p[ampBass]; lastM = p[ampMid]; lastT = p[ampTreble]; ready = true;
            }
            // la saturation se fait corde par corde dans les voix ; ici : égalisation, corps (modes saturés) et baffle
            const bool body = mode > 0;
            for (int i = 0; i < n; ++i)
            {
                double l = L[i], r = R[i];
                if (body) { l = bodyShL.process (l); r = bodyShR.process (r); }
                l = tL.process (mL.process (bL.process (l))); r = tR.process (mR.process (bR.process (r)));
                l = cab3L.process (cab2L.process (cab1L.process (hpL.process (l)))); r = cab3R.process (cab2R.process (cab1R.process (hpR.process (r))));
                L[i] = (float) (l * out); R[i] = (float) (r * out);
            }
            const auto ch = p[chorusAmt] / 100.0;
            if (ch > 0.005) chorusFx.process (L, R, n, 0.8, 2.2, 8.0, ch * 0.6, 9000.0);
        }
    }

private:
    double strumMs = 0.0;
    int strumDir = 0, alt = 0;
    std::uint32_t rnd = 0x2545F491u;
    BbdChorus chorusFx;
    std::array<phys::Reso, 8> bodyL {}, bodyR {};
    std::array<double, 8> bodyG {};
    phys::Soundboard sb, roomFx;
    phys::Biquad pzHpL, pzHpR, pzPkL, pzPkR, pzLpL, pzLpR, pxL, pxR;
    float lastDist = -1.0f;
    phys::Biquad hpL, hpR, bL, bR, mL, mR, tL, tR, cab1L, cab1R, cab2L, cab2R, cab3L, cab3R, bodyShL, bodyShR, lsL, lsR, prL, prR, mdL, mdR, p3L, p3R;
    std::array<std::array<phys::Biquad, 4>, 2> eqB {};
    std::array<float, 4> eqLast { 99.0f, 99.0f, 99.0f, 99.0f };
    float lastStrings = -1.0f, lastSize = -1.0f, lastTone = -1.0f, lastCoil = -1.0f, lastB = -99.0f, lastM = -99.0f, lastT = -99.0f;
    bool ready = false;
};

using NylonGuitar = GuitarSynth<false>;
using ElectricGuitar = GuitarSynth<true>;

} // namespace grv::instruments
