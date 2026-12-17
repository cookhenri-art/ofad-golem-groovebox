/*
    Groovebox — OFAD — AGPL-3.0-or-later

    « Sampler à pads » — principe des petits samplers de table hip-hop / lo-fi :
      - 16 pads, chacun avec son échantillon (ou une tranche d'un même échantillon) : début, fin,
        accord, niveau, panoramique, attaque, relâchement, filtre, mode (coup unique, porte,
        boucle), lecture à l'envers, calage au tempo, groupe « un pad à la fois » ;
      - chaque pad passe par un bus d'effets (bus 1, bus 2 ou direct) ; les deux bus en parallèle
        ou en série (bus 1 puis bus 2) ;
      - deux bus d'effets à trois commandes, avec les effets qui font le son de ces machines :
        vinyle (craquements, usure, pleurage), lo-fi (bits, échantillonnage, filtre), cassette
        (pleurage, saturation, souffle), filtre + saturation (passe-bas / passe-haut sur un seul
        bouton), isolateur (graves, médiums, aigus jusqu'à la coupure), boucle DJ (une tranche
        rejouée, vitesse et sens), écho à bande et réverbération.
    Le séquenceur de motifs est celui de la groovebox ; le rééchantillonnage passe par le
    sampler de performance (Pickup, pistes choisies).
    Architecture propre : ni schéma, ni nom, ni son d'origine repris.
*/

#pragma once

#include "Sampler.h"
#include "../effects/Delay.h"
#include "../effects/Reverb.h"

namespace grv::instruments
{

using namespace grv::engine;
using namespace grv::synth;

namespace sp
{
    constexpr int numPads = 16;
    constexpr int padParams = slicer::zoneParams + 1;          // les réglages d'une zone, puis le bus
    enum PadSlot { pBus = slicer::zoneParams };
    enum BusFx { fxNone = 0, fxVinyl, fxLofi, fxCassette, fxFilterDrive, fxIsolator, fxDjLoop, fxEcho, fxReverb, numFx };
    enum GlobalSlot { gLevel = numPads * padParams, gVelAmp, gFilterType, gChoke,
                      b1Type, b1C1, b1C2, b1C3, b2Type, b2C1, b2C2, b2C3, gRoute, gSlices, numSlots };

    inline std::string padId (int z, const char* name) { return "z" + std::string (z < 9 ? "0" : "") + std::to_string (z + 1) + "_" + name; }

    inline const std::vector<std::string>& fxNames()
    {
        static const std::vector<std::string> v { "Aucun", "Vinyle", "Lo-fi", "Cassette", "Filtre + saturation", "Isolateur", "Boucle DJ", "\xC3\x89" "cho \xC3\xA0 bande", "R\xC3\xA9verb\xC3\xA9ration" };
        return v;
    }

    inline const ModuleDesc& desc()
    {
        static const ModuleDesc d = []
        {
            ModuleDesc m;
            m.type = "sp";
            m.name = "Poussi\xC3\xA8re de Vinyle";
            m.family = "Sampler";
            m.principle = "16 pads \xC3\xA0 \xC3\xA9" "chantillons, deux bus d'effets \xC3\xA0 trois commandes : vinyle, lo-fi, cassette, filtre + saturation, isolateur, boucle DJ, \xC3\xA9" "cho, r\xC3\xA9verb\xC3\xA9ration";
            m.drumKit = true;
            for (int z = 0; z < numPads; ++z)
            {
                m.params.push_back (P (padId (z, "start"), "D\xC3\xA9" "but", "%", 0, 100, 0));
                m.params.push_back (P (padId (z, "end"), "Fin", "%", 0, 100, 100));
                m.params.push_back (P (padId (z, "tune"), "Accord", "dt", -24, 24, 0));
                m.params.push_back (P (padId (z, "level"), "Niveau", "dB", -48, 6, 0));
                m.params.push_back (P (padId (z, "pan"), "Panoramique", "pan", -100, 100, 0));
                m.params.push_back (P (padId (z, "attack"), "Attaque", "ms", 0.1f, 2000, 0.5f, 0.3f));
                m.params.push_back (P (padId (z, "release"), "Rel\xC3\xA2" "chement", "ms", 2, 5000, 30, 0.3f));
                m.params.push_back (P (padId (z, "cutoff"), "Coupure", "Hz", 20, 20000, 20000, 0.3f));
                m.params.push_back (P (padId (z, "reso"), "R\xC3\xA9sonance", "%", 0, 100, 0));
                m.params.push_back (C (padId (z, "mode"), "Mode", { "Coup unique", "Porte", "Boucle" }));
                m.params.push_back (C (padId (z, "reverse"), "Invers\xC3\xA9", { "Non", "Oui" }));
                m.params.push_back (C (padId (z, "sync"), "Calage tempo", { "Non", "1/4", "1/2", "1 mes.", "2 mes.", "4 mes." }));
                m.params.push_back (C (padId (z, "bus"), "Bus d'effets", { "Bus 1", "Bus 2", "Direct" }));
                SectionDesc s;
                s.id = "zone" + std::to_string (z + 1);
                s.name = "Pad " + std::to_string (z + 1);
                s.visual = "zone";
                for (auto* id : { "start", "end", "tune", "level", "pan", "attack", "release", "cutoff", "reso", "mode", "reverse", "sync", "bus" })
                    s.params.push_back (padId (z, id));
                s.tab = "osc";
                m.sections.push_back (s);
                m.padNames.push_back ("Pad " + std::to_string (z + 1));
                m.padKinds.push_back ("sample");
            }
            m.params.push_back (P ("level", "Niveau", "dB", -24, 6, 0));
            m.params.push_back (P ("velamp", "V\xC3\xA9l. ampli", "%", 0, 100, 40));
            m.params.push_back (C ("ftype", "Filtre des pads", { "Passe-bas", "Passe-bande", "Passe-haut" }));
            m.params.push_back (C ("choke", "Pads", { "Ind\xC3\xA9pendants", "Un \xC3\xA0 la fois" }));
            for (int b = 1; b <= 2; ++b)
            {
                const auto k = "b" + std::to_string (b);
                m.params.push_back (C (k + "type", "Effet du bus " + std::to_string (b), fxNames(), b == 1 ? fxVinyl : fxNone));
                m.params.push_back (P (k + "c1", "Commande 1", "%", 0, 100, 50));
                m.params.push_back (P (k + "c2", "Commande 2", "%", 0, 100, 50));
                m.params.push_back (P (k + "c3", "Commande 3", "%", 0, 100, b == 1 ? 30 : 50));
            }
            m.params.push_back (C ("busroute", "Bus", { "Parall\xC3\xA8les", "Bus 1 puis bus 2" }));
            // un seul échantillon sur le pad 1 : les pads qui n'en ont pas jouent chacun sa part
            m.params.push_back (C ("slices", "D\xC3\xA9" "coupage", { "\xC3\x89" "chantillon entier", "16 parts \xC3\xA9" "gales", "Sur les attaques" }, 1));
            // 4 déc. 2026 (Henrico) : sortie séparée de chaque pad (la piste ou un bus de groupe), à la fin
            {
                std::vector<std::string> outs { "Piste" };
                for (int g = 1; g <= 7; ++g) outs.push_back ("Groupe " + std::to_string (g));
                for (int z = 0; z < numPads; ++z)
                {
                    m.params.push_back (C (padId (z, "out"), "Sortie", outs, 0));
                    for (auto& sc : m.sections) if (sc.id == "zone" + std::to_string (z + 1)) sc.params.push_back (padId (z, "out"));
                }
            }
            m.sections.insert (m.sections.begin(), SectionDesc { "bus2", "Bus 2", "global", { "b2type", "b2c1", "b2c2", "b2c3", "busroute" }, "global" });
            m.sections.insert (m.sections.begin(), SectionDesc { "bus1", "Bus 1", "global", { "b1type", "b1c1", "b1c2", "b1c3" }, "global" });
            m.sections.insert (m.sections.begin(), SectionDesc { "global", "Global", "global", { "level", "velamp", "ftype", "choke", "slices" }, "global" });
            // 13 déc. 2026 (Henrico : « l'Orbitorium partout ») : l'Orbitorium rythmique, chaque orbite jouant un pad
            // (réglages à la fin : projets plus anciens à l'arrêt, inchangés)
            card::addParams (m, numPads);   // 13 déc. 2026 : carte de chaque découpe (comme Cutsample)
            orbi::addDrumAll (m);
            orbi::addSliceParams (m);   // Orbitorium des découpes (comme Cutsample)
            m.presets = {
                { "Vinyle doux", {} },
                { "Lo-fi hip-hop", { { "b1type", fxVinyl }, { "b1c1", 60 }, { "b1c2", 55 }, { "b1c3", 35 }, { "b2type", fxLofi }, { "b2c1", 40 }, { "b2c2", 30 }, { "b2c3", 55 }, { "busroute", 1 } } },
                { "Cassette us\xC3\xA9" "e", { { "b1type", fxCassette }, { "b1c1", 55 }, { "b1c2", 45 }, { "b1c3", 40 } } },
                { "Filtre DJ", { { "b1type", fxFilterDrive }, { "b1c1", 30 }, { "b1c2", 50 }, { "b1c3", 30 } } },
                { "Isolateur", { { "b1type", fxIsolator }, { "b1c1", 50 }, { "b1c2", 50 }, { "b1c3", 50 } } },
                { "Boucle DJ", { { "b1type", fxDjLoop }, { "b1c1", 40 }, { "b1c2", 75 }, { "b1c3", 0 } } },
                { "\xC3\x89" "cho dub", { { "b1type", fxVinyl }, { "b1c1", 30 }, { "b2type", fxEcho }, { "b2c1", 55 }, { "b2c2", 60 }, { "b2c3", 35 }, { "busroute", 1 } } },
                { "Salle poussi\xC3\xA9reuse", { { "b1type", fxLofi }, { "b1c1", 30 }, { "b1c2", 20 }, { "b1c3", 60 }, { "b2type", fxReverb }, { "b2c1", 60 }, { "b2c2", 40 }, { "b2c3", 30 }, { "busroute", 1 } } },
                { "Sans effet", { { "b1type", fxNone }, { "b2type", fxNone } } },
            };
            return m;
        }();
        return d;
    }
}

/** Un bus d'effets à trois commandes (0..1). Stéréo, sur place, sans allocation au jeu. */
class SpBusFx
{
public:
    void prepare (double s)
    {
        sr = s;
        bufSize = 1;
        while (bufSize < (int) (sr * 2.5)) bufSize <<= 1;
        bufL.assign ((size_t) bufSize, 0.0f); bufR.assign ((size_t) bufSize, 0.0f);
        echo.prepare (s, 512); verb.prepare (s, 512);
        envRelease = std::exp (-1.0 / (0.4 * s));      // 400 ms
        echoP.resize (echo.desc().params.size()); verbP.resize (verb.desc().params.size());
        for (size_t i = 0; i < echoP.size(); ++i) echoP[i] = echo.desc().params[i].def;
        for (size_t i = 0; i < verbP.size(); ++i) verbP[i] = verb.desc().params[i].def;
        reset();
    }
    void reset() noexcept
    {
        std::fill (bufL.begin(), bufL.end(), 0.0f); std::fill (bufR.begin(), bufR.end(), 0.0f);
        w = 0; for (auto& f : svf) f.reset(); wow = 0.0; env = 0.0; crackle = 0.0; holdN = 0; holdL = holdR = 0.0; loopOn = false; loopPos = 0.0;
        echo.reset(); verb.reset(); lastType = -1; satL.reset(); satR.reset();
    }

    void process (float* L, float* R, int n, int type, double c1, double c2, double c3, double bpm) noexcept
    {
        using namespace sp;
        if (type != lastType) { lastType = type; for (auto& f : svf) f.reset(); satL.reset(); satR.reset(); loopOn = false; }
        const auto mask = bufSize - 1;
        switch (type)
        {
            case fxVinyl:
            {
                // bande étroite selon l'usure, craquements, pleurage léger
                svf[0].set (SvfEq::highpass, 40.0 + c2 * 260.0, 0.6, 0.0, sr); svf[1].set (SvfEq::highpass, 40.0 + c2 * 260.0, 0.6, 0.0, sr);
                svf[2].set (SvfEq::lowpass, 16000.0 - c2 * 12000.0, 0.7, 0.0, sr); svf[3].set (SvfEq::lowpass, 16000.0 - c2 * 12000.0, 0.7, 0.0, sr);
                for (int i = 0; i < n; ++i)
                {
                    follow (L[i], R[i]);
                    bufL[(size_t) w] = L[i]; bufR[(size_t) w] = R[i];
                    wow += 0.55 / sr; if (wow >= 1.0) wow -= 1.0;
                    const auto d = 0.004 * sr + c3 * 0.0025 * sr * fastSin2Pi (wow);
                    double l = read (bufL, d), r = read (bufR, d);
                    l = fastTanh (svf[2].process (svf[0].process (l)) * (1.0 + c2)) / (1.0 + 0.5 * c2);
                    r = fastTanh (svf[3].process (svf[1].process (r)) * (1.0 + c2)) / (1.0 + 0.5 * c2);
                    rng = rng * 1664525u + 1013904223u;
                    const auto u = (double) (rng >> 8) / 16777216.0;
                    rng = rng * 1664525u + 1013904223u;
                    const auto v = (double) (rng >> 8) / 16777216.0 - 0.5;
                    crackle *= 0.55;                                                    // clics très courts
                    if (u < c1 * c1 * 0.0006) crackle = v * (0.15 + 0.35 * c1);          // impulsions rares, d'amplitude au hasard
                    const auto hiss = (u - 0.5) * 0.003 * c1;
                    crackle *= noiseGate();                                             // le bruit suit le son : pas de souffle à l'arrêt
                    const auto h = hiss * noiseGate();
                    L[i] = (float) (l + crackle + h); R[i] = (float) (r + crackle * 0.8 + h);
                    w = (w + 1) & mask;
                }
                break;
            }
            case fxLofi:
            {
                const auto bits = 16.0 - c1 * 12.0;
                const auto q = std::exp2 (bits - 1.0);
                const auto hold = 1 + (int) (c2 * c2 * 24.0);
                svf[0].set (SvfEq::lowpass, 18000.0 * std::pow (0.08, c3), 0.7, 0.0, sr); svf[1].set (SvfEq::lowpass, 18000.0 * std::pow (0.08, c3), 0.7, 0.0, sr);
                for (int i = 0; i < n; ++i)
                {
                    if (--holdN <= 0) { holdN = hold; holdL = L[i]; holdR = R[i]; }
                    L[i] = (float) svf[0].process (std::round (holdL * q) / q);
                    R[i] = (float) svf[1].process (std::round (holdR * q) / q);
                }
                break;
            }
            case fxCassette:
            {
                svf[0].set (SvfEq::lowpass, 14000.0 - c3 * 9000.0, 0.65, 0.0, sr); svf[1].set (SvfEq::lowpass, 14000.0 - c3 * 9000.0, 0.65, 0.0, sr);
                for (int i = 0; i < n; ++i)
                {
                    follow (L[i], R[i]);
                    bufL[(size_t) w] = L[i]; bufR[(size_t) w] = R[i];
                    wow += 0.8 / sr; if (wow >= 1.0) wow -= 1.0;
                    flutter += 9.0 / sr; if (flutter >= 1.0) flutter -= 1.0;
                    const auto d = 0.006 * sr + c1 * (0.003 * sr * fastSin2Pi (wow) + 0.0004 * sr * fastSin2Pi (flutter));
                    const auto drive = 1.0 + c2 * 5.0;
                    rng = rng * 1664525u + 1013904223u;
                    const auto hiss = ((double) (rng >> 8) / 16777216.0 - 0.5) * 0.006 * c3 * noiseGate();
                    L[i] = (float) (svf[0].process (satL.process (read (bufL, d) * drive) / std::sqrt (drive)) + hiss); // ADAA (v0.22)
                    R[i] = (float) (svf[1].process (satR.process (read (bufR, d) * drive) / std::sqrt (drive)) + hiss);
                    w = (w + 1) & mask;
                }
                break;
            }
            case fxFilterDrive:
            {
                // un seul bouton : à gauche passe-bas, au milieu ouvert, à droite passe-haut
                const auto lp = c1 < 0.48, hp = c1 > 0.52;
                const auto fc = lp ? 20000.0 * std::pow (0.004, (0.48 - c1) / 0.48) : hp ? 20.0 * std::pow (400.0, (c1 - 0.52) / 0.48) : 1000.0;
                const auto qv = 0.7 + c2 * 8.0;
                for (int k = 0; k < 2; ++k) svf[k].set (lp ? SvfEq::lowpass : SvfEq::highpass, fc, qv, 0.0, sr);
                const auto drive = 1.0 + c3 * 8.0;
                for (int i = 0; i < n; ++i)
                {
                    double l = L[i], r = R[i];
                    if (lp || hp) { l = svf[0].process (l); r = svf[1].process (r); }
                    L[i] = (float) (satL.process (l * drive) / std::sqrt (drive)); // ADAA (v0.22)
                    R[i] = (float) (satR.process (r * drive) / std::sqrt (drive));
                }
                break;
            }
            case fxIsolator:
            {
                // trois bandes (250 Hz, 2,5 kHz) : 0 = coupée, 50 % = neutre, 100 % = +6 dB
                auto g = [] (double c) { return c < 0.5 ? c * 2.0 : 1.0 + (c - 0.5) * 2.0; };
                const auto gl = g (c1), gm = g (c2), gh = g (c3);
                for (int k = 0; k < 2; ++k) { svf[k].set (SvfEq::lowpass, 250.0, 0.5, 0.0, sr); svf[2 + k].set (SvfEq::highpass, 2500.0, 0.5, 0.0, sr); }
                for (int i = 0; i < n; ++i)
                {
                    const double l = L[i], r = R[i];
                    const auto lowL = svf[0].process (l), lowR = svf[1].process (r);
                    const auto hiL = svf[2].process (l), hiR = svf[3].process (r);
                    L[i] = (float) (lowL * gl + (l - lowL - hiL) * gm + hiL * gh);
                    R[i] = (float) (lowR * gl + (r - lowR - hiR) * gm + hiR * gh);
                }
                break;
            }
            case fxDjLoop:
            {
                // c3 > 0 : la tranche (c1 : 1/32 à 1 mesure) est saisie et rejouée ; c2 : vitesse et sens
                static constexpr double quarters[] { 0.125, 0.25, 0.5, 1.0, 2.0, 4.0 };
                const auto len = std::max (32.0, quarters[std::clamp ((int) (c1 * 5.99), 0, 5)] * 60.0 / std::max (20.0, bpm) * sr);
                static constexpr double speeds[] { -2.0, -1.0, -0.5, 0.5, 1.0, 2.0 };         // c2 : vitesse et sens (à crans)
                const auto speed = speeds[std::clamp ((int) (c2 * 5.99), 0, 5)];
                const bool on = c3 > 0.02;
                for (int i = 0; i < n; ++i)
                {
                    if (! loopOn) { bufL[(size_t) w] = L[i]; bufR[(size_t) w] = R[i]; w = (w + 1) & mask; }
                    if (on && ! loopOn) { loopOn = true; loopStart = (w - (int) len) & mask; loopPos = 0.0; }
                    if (! on && loopOn) loopOn = false;
                    if (! loopOn) continue;
                    const auto p0 = (double) loopStart + loopPos;
                    const auto l = read2 (bufL, p0), r = read2 (bufR, p0);
                    const auto edge = std::min (1.0, std::min (loopPos, len - loopPos) / 64.0);
                    L[i] = (float) (L[i] * (1.0 - c3) + l * edge * c3); R[i] = (float) (R[i] * (1.0 - c3) + r * edge * c3);
                    loopPos += speed;
                    if (loopPos >= len) loopPos -= len;
                    if (loopPos < 0.0) loopPos += len;
                }
                break;
            }
            case fxEcho:
            {
                using namespace grv::effects::echo;
                echoP[mode] = 3; echoP[sync] = 1;
                echoP[division] = (float) std::clamp (4 + (int) (c1 * 11.99), 4, 15);  // 1/16 à 1 mesure
                echoP[feedback] = (float) (c2 * 95.0); echoP[mix] = (float) (c3 * 100.0);
                echoP[saturation] = 35.0f; echoP[wobble] = 25.0f;
                echo.process (L, R, n, echoP.data(), bpm);
                break;
            }
            case fxReverb:
            {
                using namespace grv::effects::verb;
                verbP[grv::effects::verb::size] = (float) (c1 * 100.0); verbP[decay] = (float) (0.4 + c1 * c1 * 8.0);
                verbP[brightness] = (float) (1500.0 + c2 * 14000.0); verbP[mix] = (float) (c3 * 100.0);
                verb.process (L, R, n, verbP.data(), bpm);
                break;
            }
            default: break;
        }
    }

private:
    // suiveur d'enveloppe : le bruit de surface (vinyle, cassette) n'existe que quand le son passe
    void follow (float l, float r) noexcept
    {
        const auto a = (double) std::max (std::abs (l), std::abs (r));
        env = a > env ? a : env * envRelease;
    }
    double noiseGate() const noexcept { return std::min (1.0, env * 30.0); }

    double read (const std::vector<float>& b, double d) const noexcept
    {
        auto pos = (double) w - d; if (pos < 0.0) pos += bufSize;
        return read2 (b, pos);
    }
    double read2 (const std::vector<float>& b, double pos) const noexcept
    {
        while (pos < 0.0) pos += bufSize;
        const auto i0 = (int) pos; const auto f = pos - (double) i0;
        // Hermite (v0.22) : lecture modulée (pleurage, scintillement) sans perte d'aigus
        auto at = [&] (int k) { return (double) b[(size_t) (k & (bufSize - 1))]; };
        return dsp::hermite4 (at (i0 - 1), at (i0), at (i0 + 1), at (i0 + 2), f);
    }

    double env = 0.0, envRelease = 0.9999;
    double sr = 48000.0, wow = 0.0, flutter = 0.0, crackle = 0.0, holdL = 0.0, holdR = 0.0, loopPos = 0.0;
    int bufSize = 1, w = 0, holdN = 0, loopStart = 0, lastType = -1;
    bool loopOn = false;
    std::uint32_t rng = 0xC0FFEEu;
    std::vector<float> bufL, bufR;
    std::array<SvfEq, 4> svf;
    dsp::AdaaTanh satL, satR;
    grv::effects::Delay echo;
    grv::effects::Reverb verb;
    std::vector<float> echoP, verbP;
};

class SpSampler final : public Instrument
{
public:
    const ModuleDesc& desc() const noexcept override { return sp::desc(); }
    void prepare (double s, int) override
    {
        sr = s; for (auto& z : zones) z.prepare (s); for (auto& b : bus) b.prepare (s); padOutIndex = sp::desc().indexOf ("z01_out");
        orbiHost.bind (sp::desc());
        const auto& d = sp::desc();
        slBase = d.indexOf ("ob1slmode"); slSeed = d.indexOf ("orbislseed"); sl2Base = d.indexOf ("ob1slofs");
        hitsBase = d.indexOf ("ob1hits"); orbiOn = d.indexOf ("orbion"); cardBase = d.indexOf ("z01_speed"); prioIdx = d.indexOf ("slprio");
        orbiStride = d.indexOf ("ob2hits") - hitsBase;
    }
    void setPosition (double ppq, bool playing) noexcept override
    {
        if (playing && ! wasPlaying) { hitCount.fill (0); cardCnt.fill (0); }
        wasPlaying = playing;
        orbiHost.setPosition (ppq, playing);
    }
    // 13 déc. 2026 (Henrico : « savoir laquelle est jouée ») : après l'état de l'Orbitorium, la dernière découpe
    // lancée (case 33) et le nombre de lancements (case 34, pour l'éclair de l'étoile)
    int status (float* out, int max) const noexcept override
    {
        const auto k = orbiHost.status (out, max);
        if (k != 33 || max < 35) return k;
        out[33] = (float) lastSlice.load (std::memory_order_relaxed);
        out[34] = (float) (sliceStarts.load (std::memory_order_relaxed) % 1000);
        return 35;
    }
    bool hasPadOutputs() const noexcept override { return padOutIndex >= 0; }
    void setPadOutputBuses (float* const* L, float* const* R) noexcept override { outBusL = L; outBusR = R; }
    void reset() noexcept override { for (auto& z : zones) z.reset(); for (auto& b : bus) b.reset(); sliced.fill (false); }

    void setSample (int index, const SampleBuffer* s) noexcept override
    {
        if (index < 0 || index >= sp::numPads) return;
        samples[(size_t) index] = s;
        // un pad sans échantillon joue celui du pad 1 (tranches d'une même boucle)
        for (int z = 0; z < sp::numPads; ++z) zones[(size_t) z].setSample (samples[(size_t) z] != nullptr ? samples[(size_t) z] : samples[0]);
    }

    void noteOn (int pad, float velocity) noexcept override
    {
        if (pad < 0 || pad >= sp::numPads || params == nullptr) return;
        if (! regionFor (pad, params)) return;            // part au-delà des attaques trouvées : rien
        if (! voiceGate (pad, params)) return;            // 13 déc. 2026 : un à la fois (priorité) ou groupes de coupure
        // 13 déc. 2026 : la carte de la découpe, sur une double croche
        SliceOv ov; int rat = 0; float fxo = -1.0f;
        const double sixteenth = sr * 15.0 / std::max (40.0, bpm);
        const auto cnt = cardCnt[(size_t) pad]++;
        const auto seed = (std::uint64_t) (slSeed >= 0 ? (int) params[slSeed] : 0);
        const auto rnd = [&] (int salt) { return orbi::hash01 ((seed * 1000003ULL + (std::uint64_t) pad * 104729ULL + (std::uint64_t) salt) * 2654435761ULL + cnt * 977ULL); };
        if (! card::apply (cardOf (pad, params), ov, sixteenth, sixteenth * 4.0, (int) zoneP[(size_t) pad][slicer::zMode], false, cnt, rnd, rat, fxo)) return;
        if (fxo >= 0.0f) fxGate = fxo;
        { lastSlice.store ((int) pad, std::memory_order_relaxed); sliceStarts.fetch_add (1, std::memory_order_relaxed); zones[(size_t) pad].trigger (velocity, zoneP[(size_t) pad].data(), params[sp::gVelAmp] / 100.0, ov); }
        stLeft[(size_t) pad] = rat; stVel[(size_t) pad] = velocity; stOv[(size_t) pad] = ov;
        stGap[(size_t) pad] = rat > 0 ? std::max (16.0, sixteenth / (rat + 1)) : 0.0;
        stWait[(size_t) pad] = stGap[(size_t) pad];
    }
    void noteOff (int pad) noexcept override
    {
        if (pad < 0 || pad >= sp::numPads || params == nullptr) return;
        zones[(size_t) pad].release (zoneP[(size_t) pad].data()); // porte et boucle : le son s'arrête au relâchement
    }
    void allNotesOff() noexcept override { for (auto& z : zones) z.choke(); }
    void setTempo (double b) noexcept override { bpm = b; }

    void render (float* L, float* R, int n, const float* p) noexcept override
    {
        params = p;
        // 13 déc. 2026 : Orbitorium. Un coup d'orbite tient une double croche (pads en « Porte » ou « Boucle »)
        for (int z = 0; z < sp::numPads; ++z)
            if (orbiOff[(size_t) z] > 0 && (orbiOff[(size_t) z] -= n) <= 0) { orbiOff[(size_t) z] = 0; noteOff (z); }
        orbiHost.runK (p, n, sr, bpm, [this, p] (int k, int pad, float v, double gap) { orbiHit (p, k, pad, v, gap); });
        bool gating = false;   // porte d'effets de piste : seulement si une orbite qui joue (ou une carte) la demande
        if (cardsOn (p))
            for (int z = 0; z < sp::numPads && ! gating; ++z) gating = p[cardBase + z * card::numFields + card::trackFx] > 0.5f;
        if (orbiOn >= 0 && p[orbiOn] > 0.5f && slBase >= 0 && hitsBase >= 0)
            for (int k = 0; k < orbi::numOrbits && ! gating; ++k)
                gating = p[hitsBase + k * orbiStride] > 0.5f && p[slBase + k * orbi::slice::numFields + orbi::slice::fx] > 0.5f;
        internalFxGate = gating ? fxGate : -1.0f;
        // bégaiement (×2, ×3, ×4) : la même part rejouée dans l'écart
        for (int z = 0; z < sp::numPads; ++z)
        {
            if (stLeft[(size_t) z] <= 0) continue;
            stWait[(size_t) z] -= n;
            if (stWait[(size_t) z] > 0.0) continue;
            --stLeft[(size_t) z]; stWait[(size_t) z] += stGap[(size_t) z];
            if (regionFor (z, p)) { lastSlice.store ((int) z, std::memory_order_relaxed); sliceStarts.fetch_add (1, std::memory_order_relaxed); zones[(size_t) z].trigger (stVel[(size_t) z], zoneP[(size_t) z].data(), p[sp::gVelAmp] / 100.0, stOv[(size_t) z]); }
        }
        for (int done = 0; done < n; done += maxChunk)
        {
            chunkOff = done;
            renderChunk (L + done, R + done, std::min (maxChunk, n - done), p);
        }
    }

    bool isActive() const noexcept override
    {
        for (const auto& z : zones) if (z.isActive()) return true;
        if (params == nullptr) return false;
        // les bus à traîne (écho, réverbération, boucle DJ) continuent après la dernière note
        for (auto t : { (int) params[sp::b1Type], (int) params[sp::b2Type] })
            if (t == sp::fxEcho || t == sp::fxReverb || t == sp::fxDjLoop) return true;
        return false;
    }

private:
    static constexpr int maxChunk = 64;
    std::array<SlicerZone, sp::numPads> zones;
    std::array<const SampleBuffer*, sp::numPads> samples {};
    std::array<SpBusFx, 2> bus;
    std::array<float, maxChunk> b1L {}, b1R {}, b2L {}, b2R {};
    float* const* outBusL = nullptr; float* const* outBusR = nullptr;   // sorties séparées (bus de groupe)
    int padOutIndex = -1, chunkOff = 0;
    std::array<std::array<float, sp::padParams>, sp::numPads> zoneP {};
    std::array<bool, sp::numPads> sliced {};
    std::array<float, sp::numPads> partA {}, partB {};

    /** Réglages joués par un pad. Découpage : un pad sans échantillon à lui (et le pad 1) joue sa part
        de l'échantillon du pad 1 ; Début et Fin du pad se règlent dans cette part. */
    bool regionFor (int pad, const float* p) noexcept
    {
        auto& zp = zoneP[(size_t) pad];
        std::copy (p + pad * sp::padParams, p + (pad + 1) * sp::padParams, zp.begin());
        sliced[(size_t) pad] = false;
        const auto mode = std::clamp ((int) p[sp::gSlices], 0, 2);
        const auto* src = samples[0];
        if (mode == 0 || src == nullptr || (samples[(size_t) pad] != nullptr && samples[(size_t) pad] != src)) return true;
        float a = (float) pad / 16.0f, b = (float) (pad + 1) / 16.0f;
        if (mode == 2 && src->onsets.size() >= 2)
        {
            const auto count = (int) std::min<size_t> (16, src->onsets.size());
            if (pad >= count) return false;
            a = src->onsets[(size_t) pad];
            b = pad + 1 < count ? src->onsets[(size_t) pad + 1] : 1.0f;
        }
        partA[(size_t) pad] = a * 100.0f; partB[(size_t) pad] = b * 100.0f;
        sliced[(size_t) pad] = true;
        applyPart (pad);
        return true;
    }
    void applyPart (int pad) noexcept
    {
        auto& zp = zoneP[(size_t) pad];
        const auto a = partA[(size_t) pad], w = partB[(size_t) pad] - partA[(size_t) pad];
        const auto s0 = zp[slicer::zStart], e0 = zp[slicer::zEnd];
        zp[slicer::zStart] = a + w * s0 / 100.0f;
        zp[slicer::zEnd] = a + w * e0 / 100.0f;
    }

    void renderChunk (float* L, float* R, int n, const float* p) noexcept
    {
        const auto gain = dbToGain (p[sp::gLevel]);
        const auto ft = std::clamp ((int) p[sp::gFilterType], 0, 2);
        std::fill (b1L.begin(), b1L.begin() + n, 0.0f); std::fill (b1R.begin(), b1R.begin() + n, 0.0f);
        std::fill (b2L.begin(), b2L.begin() + n, 0.0f); std::fill (b2R.begin(), b2R.begin() + n, 0.0f);
        for (int z = 0; z < sp::numPads; ++z)
        {
            // réglages du bloc (la part choisie au déclenchement reste celle du pad)
            std::copy (p + z * sp::padParams, p + (z + 1) * sp::padParams, zoneP[(size_t) z].begin());
            if (sliced[(size_t) z]) applyPart (z);
            const auto* zp = zoneP[(size_t) z].data();
            // sortie séparée : le pad va droit dans un bus de groupe (sans les bus d'effets du sampler)
            if (const int og = padOutIndex >= 0 && outBusL != nullptr ? std::clamp ((int) p[padOutIndex + z], 0, 7) : 0; og > 0 && outBusL[og - 1] != nullptr)
            {
                zones[(size_t) z].render (outBusL[og - 1] + chunkOff, outBusR[og - 1] + chunkOff, n, zp, ft, gain, bpm);
                continue;
            }
            switch (std::clamp ((int) zp[sp::pBus], 0, 2))
            {
                case 0:  zones[(size_t) z].render (b1L.data(), b1R.data(), n, zp, ft, gain, bpm); break;
                case 1:  zones[(size_t) z].render (b2L.data(), b2R.data(), n, zp, ft, gain, bpm); break;
                default: zones[(size_t) z].render (L, R, n, zp, ft, gain, bpm); break;
            }
        }
        const bool serial = p[sp::gRoute] > 0.5f;
        bus[0].process (b1L.data(), b1R.data(), n, (int) p[sp::b1Type], p[sp::b1C1] / 100.0, p[sp::b1C2] / 100.0, p[sp::b1C3] / 100.0, bpm);
        if (serial) for (int i = 0; i < n; ++i) { b2L[(size_t) i] += b1L[(size_t) i]; b2R[(size_t) i] += b1R[(size_t) i]; }
        bus[1].process (b2L.data(), b2R.data(), n, (int) p[sp::b2Type], p[sp::b2C1] / 100.0, p[sp::b2C2] / 100.0, p[sp::b2C3] / 100.0, bpm);
        for (int i = 0; i < n; ++i)
        {
            L[i] += b2L[(size_t) i] + (serial ? 0.0f : b1L[(size_t) i]);
            R[i] += b2R[(size_t) i] + (serial ? 0.0f : b1R[(size_t) i]);
        }
    }
    const float* params = nullptr;
    double sr = 48000.0, bpm = 120.0;
    orbi::DrumHost orbiHost; // 13 déc. 2026
    int slBase = -1, slSeed = -1, sl2Base = -1, hitsBase = -1, orbiOn = -1, orbiStride = 0, cardBase = -1;
    std::array<std::uint64_t, sp::numPads> cardCnt {};
    // 13 déc. 2026 (Henrico) : la carte de jeu (vitesse, répétitions, chance, hasard, porte, groupe, priorité) ne
    // s'applique que l'Orbitorium allumé ; éteint, les zones jouent leurs réglages d'échantillon, tels quels
    bool cardsOn (const float* p) const noexcept { return cardBase >= 0 && p != nullptr && orbiOn >= 0 && p[orbiOn] > 0.5f; }
    const float* cardOf (int z, const float* p) const noexcept { return cardsOn (p) ? p + cardBase + z * card::numFields : nullptr; }
    int prioIdx = -1;
    bool voiceGate (int s, const float* p) noexcept
    {
        return card::voice (s, sp::numPads, p[sp::gChoke] > 0.5f, prioIdx >= 0 && cardsOn (p) ? (int) p[prioIdx] : 0,
                            [this] (int z) { return zones[(size_t) z].isActive(); },
                            [this, p] (int z) { const float* c = cardOf (z, p); return c != nullptr ? (int) c[card::group] : 0; },
                            [this] (int z) { zones[(size_t) z].choke(); stLeft[(size_t) z] = 0; });
    }
    bool wasPlaying = false;
    float fxGate = 1.0f;
    std::array<std::uint64_t, orbi::numOrbits> hitCount {};
    std::atomic<int> lastSlice { -1 }, sliceStarts { 0 };   // 13 déc. 2026 : découpe jouée (pour l'écran)
    std::array<int, sp::numPads> stLeft {};
    std::array<double, sp::numPads> stWait {}, stGap {};
    std::array<float, sp::numPads> stVel {};
    std::array<SliceOv, sp::numPads> stOv {};

    /** Un coup de l'Orbitorium des découpes (même principe que Cutsample) : la part jouée (le pad, la suite,
        le hasard figé, le mélangeur), le sens, la vitesse, l'accord, le freinage, la porte, le début et la fin
        déplacés, le bégaiement et la porte d'effets. */
    void orbiHit (const float* p, int k, int pad, float vel, double gapSec) noexcept
    {
        const auto hold = [this, pad] { if (pad >= 0 && pad < sp::numPads) orbiOff[(size_t) pad] = std::max (1, (int) (sr * 15.0 / std::max (40.0, bpm))); };
        if (k < 0 || k >= orbi::numOrbits || slBase < 0) { noteOn (pad, vel); hold(); return; }
        namespace S = orbi::slice;
        const float* o = p + slBase + k * S::numFields;
        const auto cnt = hitCount[(size_t) k]++;
        const auto seed = (std::uint64_t) (slSeed >= 0 ? (int) p[slSeed] : 0);
        const auto rnd = [&] (int salt) { return orbi::hash01 ((seed * 1000003ULL + (std::uint64_t) k * 7919ULL + (std::uint64_t) salt) * 2654435761ULL + (std::uint64_t) cnt); };
        const int N = sp::numPads;
        int s = pad;
        switch ((int) o[S::mode])
        {
            case 1: s = (pad + (int) (cnt % (std::uint64_t) N)) % N; break;
            case 2: s = std::min (N - 1, (int) (rnd (11) * N)); break;
            case 3:
            {
                std::array<int, 16> perm {};
                for (int i = 0; i < N; ++i) perm[(size_t) i] = i;
                for (int i = N - 1; i > 0; --i)
                {
                    const auto j = std::min (i, (int) (orbi::hash01 (seed * 977ULL + (std::uint64_t) k * 131ULL + (std::uint64_t) i) * (i + 1)));
                    std::swap (perm[(size_t) i], perm[(size_t) j]);
                }
                s = perm[(size_t) ((pad + (int) (cnt % (std::uint64_t) N)) % N)];
                break;
            }
            default: break;
        }
        SliceOv ov;
        switch ((int) o[S::rev]) { case 1: ov.flip = true; break; case 2: ov.flip = (cnt % 2) == 1; break; case 3: ov.flip = rnd (23) < 0.5; break; default: break; }
        const auto spd = (int) o[S::speed];
        auto semis = (double) std::lround (o[S::tune]);
        if (o[S::tuneRnd] > 0.5f) semis += (double) std::lround ((rnd (37) * 2.0 - 1.0) * o[S::tuneRnd]);
        ov.rateMul = S::speedMul (spd) * std::exp2 (semis / 12.0);
        const auto gapS = std::max (0.01, gapSec) * sr;
        if (spd == 4) ov.brake = std::exp (std::log (0.05) / gapS);
        if (o[S::gate] < 99.5f) ov.gateSamples = gapS * o[S::gate] / 100.0;
        if (sl2Base >= 0)
        {
            const float* o2 = p + sl2Base + k * S::numFields2;
            ov.startShift = std::min (0.9, o2[S::startOfs] / 100.0 + o2[S::startRnd] / 100.0 * rnd (67));
            ov.endShift = std::min (0.9, o2[S::endOfs] / 100.0 + o2[S::endRnd] / 100.0 * rnd (74));
        }
        const auto fxm = (int) o[S::fx];
        fxGate = fxm == 0 ? 1.0f : fxm == 1 ? 0.0f : (rnd (51) < 0.5 ? 1.0f : 0.0f);
        if (! regionFor (s, p)) return;
        if (! voiceGate (s, p)) return;
        int rat = 0; float fxo = -1.0f;
        {
            const auto cc = cardCnt[(size_t) s]++;
            const auto rc = [&] (int salt) { return orbi::hash01 ((seed * 1000003ULL + (std::uint64_t) s * 104729ULL + (std::uint64_t) salt) * 2654435761ULL + cc * 977ULL); };
            if (! card::apply (cardOf (s, p), ov, gapS, sr * 60.0 / std::max (40.0, bpm), (int) zoneP[(size_t) s][slicer::zMode], true, cc, rc, rat, fxo)) return;
            if (fxo >= 0.0f) fxGate = fxo;
        }
        { lastSlice.store ((int) s, std::memory_order_relaxed); sliceStarts.fetch_add (1, std::memory_order_relaxed); zones[(size_t) s].trigger (vel, zoneP[(size_t) s].data(), p[sp::gVelAmp] / 100.0, ov); }
        // 17 déc. 2026 : la durée de la note (carte) arrête la découpe ; plus de double croche fixe
        const auto st = std::max (std::clamp ((int) o[S::stutter], 0, 3), rat);
        stLeft[(size_t) s] = st; stVel[(size_t) s] = vel; stOv[(size_t) s] = ov;
        stGap[(size_t) s] = st > 0 ? std::max (16.0, gapS / (st + 1)) : 0.0;
        stWait[(size_t) s] = stGap[(size_t) s];
    }
    std::array<int, sp::numPads> orbiOff {};
};

} // namespace grv::instruments
