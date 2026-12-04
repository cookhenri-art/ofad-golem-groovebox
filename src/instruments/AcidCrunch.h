/*
    Groovebox — OFAD — AGPL-3.0-or-later

    « Acid Crunch » (1.5, 4 déc. 2026) — basse acide monophonique très réglable, pour l'acid trance et
    la psytrance. Principe des basses à séquenceur des années 80, enrichi des réglages qu'offrent les
    émulations modernes (fonctions seulement : ni nom, ni façade, ni son d'origine) :
      - oscillateur : forme continue scie ↔ carré, carré « fidèle » (largeur fixe vers 66 %, sommet qui
        s'affaisse par la liaison capacitive), largeur et LFO vers la largeur, sous-oscillateur ;
      - filtre à diodes 4 pôles inégaux, contre-réaction passée dans un passe-haut (le grave fond quand
        la résonance monte), saturation à l'entrée et dans le premier pôle, plage étendue ou d'origine ;
      - enveloppe du filtre : attaque, déclin des notes normales, déclin des notes accentuées, déclin
        minimum ; accent sur le filtre et sur le volume (couplés ou non), forme de l'accent lisse
        (condensateur qui se charge sur les accents rapprochés) ou pointue, liée ou non à la résonance ;
      - glissé à temps constant ou à vitesse constante ; vibrato fait de deux notes qui alternent,
        adouci comme un glissé ;
      - VCA : déclin, adoucissement, clics, souffle ;
      - réglages de calibration (coupure de base, passe-haut d'entrée, gain des accents, constante de
        l'accent, volts par octave, largeur du carré) ;
      - distorsion à 6 modèles maison (pédale à grain, overdrive, fuzz, lampe, silencieux, réduction),
        compression avant ou après, couleur, tonalité ; écho synchronisé au tempo ;
      - jeu en direct : forcer l'accent, le glissé, le vibrato.
    Voix calculée à 2× la fréquence d'échantillonnage (oscillateur, filtre et distorsion), retour par
    un passe-bas IIR (Butterworth 4e ordre) : pas de latence ajoutée.
*/

#pragma once

#include "../synth/SynthBase.h"

#include <vector>

namespace grv::instruments
{

using namespace grv::engine;
using namespace grv::synth;

namespace crunch
{
    enum Slot { wave = 0, sq303, pw, lfopw, lforate, sub, tune, fine, oct,
                cutoff, reso, envmod, decay, range, hp, keytrack, fdrive,
                attack, accent, accvol, acccouple, accdecay, mindecay, sweep, sweepres, accthr,
                glide, glidemode, vibspeed, vibdepth,
                ampdecay, smooth, clicks, noise,
                calcut, calhp, calaccf, calacca, calacct, calvoct, calsq,
                dact, dmodel, dcomp, dorder, ddrive, dcolor, dtone, dhp, dout,
                emix, etime, efb, ewidth,
                facc, fglide, fvib,
                level, numSlots };

    inline const std::vector<std::string>& offOn() { static const std::vector<std::string> v { "Arr\xC3\xAAt", "Marche" }; return v; }

    inline const ModuleDesc& desc()
    {
        static const ModuleDesc d = []
        {
            ModuleDesc m;
            m.type = "crunch";
            m.name = "Acid Crunch";
            m.family = "Basses";
            m.principle = "Basse acide \xC3\xA0 filtre \xC3\xA0 diodes, accent, gliss\xC3\xA9, vibrato et distorsion, tr\xC3\xA8s r\xC3\xA9glable";
            m.params = {
                P ("wave", "Forme", "%", 0, 100, 0),                                  // 0 = scie, 100 = carré
                C ("sq303", "Carr\xC3\xA9 fid\xC3\xA8le", offOn(), 0),
                P ("pw", "Largeur", "%", 5, 95, 50),
                P ("lfopw", "LFO \xE2\x86\x92 largeur", "%", 0, 100, 0),
                P ("lforate", "Vitesse LFO", "Hz", 0.05f, 20, 0.8f, 0.4f),
                P ("sub", "Sous-oscillateur", "%", 0, 100, 0),
                P ("tune", "Accord", "dt", -12, 12, 0),
                P ("fine", "Fin", "ct", -50, 50, 0),
                C ("oct", "Octave", { "-2", "-1", "0", "+1", "+2" }, 2),
                P ("cutoff", "Coupure", "Hz", 30, 10000, 420, 0.3f),
                P ("reso", "R\xC3\xA9sonance", "%", 0, 100, 70),
                P ("envmod", "Modulation", "%", 0, 100, 55),
                P ("decay", "D\xC3\xA9" "clin", "ms", 30, 2500, 450, 0.5f),
                C ("range", "Plage de coupure", { "\xC3\x89tendue", "D'origine" }, 0),
                P ("hp", "Passe-haut", "Hz", 10, 400, 35, 0.5f),
                P ("keytrack", "Suivi clavier", "%", -100, 100, 15),
                P ("fdrive", "Saturation du filtre", "dB", 0, 24, 4),
                P ("attack", "Attaque", "ms", 0, 60, 2, 0.5f),
                P ("accent", "Accent", "%", 0, 100, 65),
                P ("accvol", "Accent volume", "%", 0, 100, 60),
                C ("acccouple", "Accent coupl\xC3\xA9", offOn(), 1),
                P ("accdecay", "D\xC3\xA9" "clin accent", "ms", 30, 1500, 200, 0.5f),
                P ("mindecay", "D\xC3\xA9" "clin minimum", "ms", 30, 1000, 30, 0.5f),
                P ("sweep", "Forme accent", "%", 0, 100, 50),                         // 0 = pointue, 100 = lisse
                C ("sweepres", "Forme li\xC3\xA9" "e \xC3\xA0 la r\xC3\xA9sonance", offOn(), 0),
                P ("accthr", "Seuil accent", "%", 50, 100, 80),
                P ("glide", "Gliss\xC3\xA9", "ms", 5, 500, 70, 0.5f),
                C ("glidemode", "Courbe du gliss\xC3\xA9", { "Temps constant", "Vitesse constante" }, 0),
                P ("vibspeed", "Vibrato vitesse", "%", 0, 100, 45),
                P ("vibdepth", "Vibrato profondeur", "%", 0, 100, 0),
                P ("ampdecay", "D\xC3\xA9" "clin ampli", "ms", 100, 8000, 2500, 0.4f),
                P ("smooth", "Adoucissement", "%", 0, 100, 25),
                C ("clicks", "Clics du VCA", offOn(), 0),
                P ("noise", "Souffle", "%", 0, 100, 0),
                P ("calcut", "Calibrage coupure", "%", -100, 100, 0),
                P ("calhp", "Calibrage passe-haut", "Hz", 5, 200, 15, 0.5f),
                P ("calaccf", "Calibrage accent filtre", "%", 50, 150, 100),
                P ("calacca", "Calibrage accent volume", "%", 50, 150, 100),
                P ("calacct", "Calibrage temps de l'accent", "ms", 30, 400, 120, 0.5f),
                P ("calvoct", "Calibrage volts par octave", "%", 95, 105, 100),
                P ("calsq", "Calibrage largeur du carr\xC3\xA9", "%", -20, 20, 0),
                C ("dact", "Distorsion", offOn(), 0),
                C ("dmodel", "Mod\xC3\xA8le", { "P\xC3\xA9" "dale \xC3\xA0 grain", "Overdrive", "Fuzz", "Lampe", "Silencieux", "R\xC3\xA9" "duction" }, 0),
                P ("dcomp", "Compression", "%", 0, 100, 0),
                C ("dorder", "Compression plac\xC3\xA9" "e", { "Avant", "Apr\xC3\xA8s" }, 0),
                P ("ddrive", "Drive", "%", 0, 100, 40),
                P ("dcolor", "Couleur", "%", -100, 100, 0),
                P ("dtone", "Tonalit\xC3\xA9", "Hz", 500, 16000, 6000, 0.4f),
                P ("dhp", "Passe-haut avant", "Hz", 20, 1000, 40, 0.4f),
                P ("dout", "Sortie distorsion", "dB", -24, 6, 0),
                P ("emix", "\xC3\x89" "cho", "%", 0, 100, 0),
                C ("etime", "Temps de l'\xC3\xA9" "cho", { "1/16", "1/8", "3/16", "1/4", "3/8", "1/2" }, 2),
                P ("efb", "Retour de l'\xC3\xA9" "cho", "%", 0, 95, 40),
                P ("ewidth", "Largeur de l'\xC3\xA9" "cho", "%", 0, 100, 70),
                C ("facc", "Forcer l'accent", offOn(), 0),
                C ("fglide", "Forcer le gliss\xC3\xA9", offOn(), 0),
                C ("fvib", "Forcer le vibrato", offOn(), 0),
                P ("level", "Niveau", "dB", -24, 6, -0.5f),   // mesuré (PresetCheck, -16 LUFS)
            };
            m.sections = {
                { "osc", "Oscillateur", "osc", { "wave", "sq303", "pw", "lfopw", "lforate", "sub", "tune", "fine", "oct" }, "osc" },
                { "filter", "Filtre", "filter", { "cutoff", "reso", "envmod", "decay", "range", "hp", "keytrack", "fdrive" }, "filter" },
                { "env", "Accent", "env", { "attack", "accent", "accvol", "acccouple", "accdecay", "mindecay", "sweep", "sweepres", "accthr" }, "env" },
                { "glide", "Gliss\xC3\xA9 et vibrato", "global", { "glide", "glidemode", "vibspeed", "vibdepth", "facc", "fglide", "fvib" }, "global" },
                { "amp", "Ampli", "amp", { "ampdecay", "smooth", "clicks", "noise", "level" }, "amp" },
                { "cal", "Calibrage", "global", { "calcut", "calhp", "calaccf", "calacca", "calacct", "calvoct", "calsq" }, "global" },
                { "dist", "Distorsion", "fx", { "dact", "dmodel", "dcomp", "dorder", "ddrive", "dcolor", "dtone", "dhp", "dout" }, "fx" },
                { "echo", "\xC3\x89" "cho", "fx", { "emix", "etime", "efb", "ewidth" }, "fx" },
            };
            using V = std::vector<std::pair<std::string, float>>;
            const auto pr = [&m] (const char* name, const char* cat, V v) { m.presets.push_back ({ name, std::move (v), cat }); };
            pr ("Init", "Init", {});
            // acid trance
            pr ("Hurleur de trance", "Acid trance", { { "cutoff", 520 }, { "reso", 86 }, { "envmod", 70 }, { "decay", 520 }, { "accent", 80 }, { "sweep", 70 }, { "fdrive", 8 }, { "dact", 1 }, { "dmodel", 0 }, { "ddrive", 45 }, { "dtone", 7000 }, { "emix", 22 }, { "etime", 2 }, { "efb", 45 }, { "level", -5.5 } });
            pr ("Lead acide aigu", "Acid trance", { { "oct", 3 }, { "cutoff", 900 }, { "reso", 82 }, { "envmod", 60 }, { "decay", 600 }, { "accent", 70 }, { "keytrack", 60 }, { "glide", 90 }, { "dact", 1 }, { "dmodel", 1 }, { "ddrive", 35 }, { "emix", 30 }, { "etime", 2 }, { "efb", 50 } , { "level", -4 } });
            pr ("Arp\xC3\xA8ge acide", "Acid trance", { { "cutoff", 700 }, { "reso", 75 }, { "envmod", 50 }, { "decay", 220 }, { "accent", 60 }, { "ampdecay", 600 }, { "keytrack", 40 }, { "emix", 25 }, { "etime", 1 }, { "efb", 35 }, { "level", 1.5 } });
            pr ("Acide en vibrato", "Acid trance", { { "cutoff", 600 }, { "reso", 84 }, { "envmod", 55 }, { "decay", 900 }, { "vibdepth", 45 }, { "vibspeed", 55 }, { "glide", 110 }, { "dact", 1 }, { "dmodel", 3 }, { "ddrive", 35 }, { "emix", 20 }, { "level", -2 } });
            pr ("Piou piou", "Acid trance", { { "cutoff", 380 }, { "reso", 90 }, { "envmod", 85 }, { "decay", 380 }, { "accent", 85 }, { "glide", 140 }, { "fglide", 0 }, { "sweep", 30 }, { "dact", 1 }, { "dmodel", 0 }, { "ddrive", 30 }, { "level", -2 } });
            pr ("Carr\xC3\xA9 qui chante", "Acid trance", { { "wave", 100 }, { "sq303", 1 }, { "cutoff", 480 }, { "reso", 80 }, { "envmod", 60 }, { "decay", 500 }, { "accent", 70 }, { "dact", 1 }, { "dmodel", 1 }, { "ddrive", 40 }, { "emix", 18 } , { "level", -4 } });
            // psytrance
            pr ("Basse psy roulante", "Psytrance", { { "oct", 1 }, { "cutoff", 260 }, { "reso", 40 }, { "envmod", 45 }, { "decay", 120 }, { "accent", 50 }, { "ampdecay", 220 }, { "sub", 35 }, { "hp", 25 }, { "fdrive", 6 }, { "smooth", 10 }, { "level", -2 } });
            pr ("Squelch psy", "Psytrance", { { "cutoff", 200 }, { "reso", 93 }, { "envmod", 92 }, { "decay", 240 }, { "accent", 95 }, { "sweep", 20 }, { "fdrive", 12 }, { "dact", 1 }, { "dmodel", 0 }, { "ddrive", 55 }, { "dcomp", 40 }, { "emix", 15 }, { "etime", 0 }, { "level", -6 } });
            pr ("Acide full-on", "Psytrance", { { "cutoff", 320 }, { "reso", 88 }, { "envmod", 80 }, { "decay", 300 }, { "accent", 85 }, { "accdecay", 140 }, { "dact", 1 }, { "dmodel", 2 }, { "ddrive", 35 }, { "dtone", 5000 }, { "emix", 20 }, { "etime", 2 }, { "level", 1 } });
            pr ("Acide sombre", "Psytrance", { { "wave", 30 }, { "cutoff", 160 }, { "reso", 85 }, { "envmod", 75 }, { "decay", 450 }, { "range", 1 }, { "fdrive", 14 }, { "dact", 1 }, { "dmodel", 4 }, { "ddrive", 60 }, { "dcolor", -40 }, { "level", -1.5 } });
            pr ("Bulle en triolets", "Psytrance", { { "cutoff", 240 }, { "reso", 91 }, { "envmod", 88 }, { "decay", 180 }, { "accent", 75 }, { "ampdecay", 400 }, { "emix", 28 }, { "etime", 2 }, { "efb", 55 }, { "level", 1 } });
            pr ("Psy en largeur", "Psytrance", { { "wave", 100 }, { "pw", 30 }, { "lfopw", 55 }, { "lforate", 0.4f }, { "cutoff", 300 }, { "reso", 80 }, { "envmod", 70 }, { "decay", 350 }, { "dact", 1 }, { "dmodel", 1 }, { "ddrive", 30 }, { "emix", 22 }, { "ewidth", 100 }, { "level", 0 } });
            // goa
            pr ("Goa qui rebondit", "Goa", { { "cutoff", 450 }, { "reso", 85 }, { "envmod", 65 }, { "decay", 330 }, { "accent", 75 }, { "glide", 60 }, { "keytrack", 30 }, { "emix", 30 }, { "etime", 2 }, { "efb", 55 }, { "level", -2 } });
            pr ("Goa vitreux", "Goa", { { "cutoff", 1100 }, { "reso", 78 }, { "envmod", 40 }, { "decay", 260 }, { "keytrack", 70 }, { "dact", 1 }, { "dmodel", 3 }, { "ddrive", 25 }, { "emix", 35 }, { "etime", 1 }, { "efb", 60 }, { "level", -0.5 } });
            pr ("Spirale goa", "Goa", { { "cutoff", 340 }, { "reso", 88 }, { "envmod", 75 }, { "decay", 800 }, { "vibdepth", 25 }, { "vibspeed", 70 }, { "glide", 150 }, { "emix", 28 }, { "level", -1 } });
            // acid techno
            pr ("Techno acide grasse", "Acid techno", { { "cutoff", 300 }, { "reso", 82 }, { "envmod", 72 }, { "decay", 480 }, { "accent", 80 }, { "fdrive", 10 }, { "dact", 1 }, { "dmodel", 0 }, { "ddrive", 65 }, { "dtone", 4500 }, { "level", -6.5 } });
            pr ("Pierre \xC3\xA0 l'acide", "Acid techno", { { "cutoff", 220 }, { "reso", 92 }, { "envmod", 90 }, { "decay", 350 }, { "accent", 90 }, { "sweep", 85 }, { "dact", 1 }, { "dmodel", 0 }, { "ddrive", 50 }, { "dcomp", 50 }, { "level", -6 } });
            pr ("Acide sec", "Acid techno", { { "cutoff", 480 }, { "reso", 70 }, { "envmod", 55 }, { "decay", 170 }, { "ampdecay", 350 }, { "accent", 65 }, { "clicks", 1 }, { "level", 4 } });
            pr ("Acide fuzz", "Acid techno", { { "wave", 100 }, { "cutoff", 260 }, { "reso", 80 }, { "envmod", 70 }, { "decay", 420 }, { "dact", 1 }, { "dmodel", 2 }, { "ddrive", 70 }, { "dtone", 3500 }, { "level", -5 } });
            // free party
            pr ("Hardtek acide", "Free party", { { "cutoff", 340 }, { "reso", 86 }, { "envmod", 78 }, { "decay", 380 }, { "accent", 85 }, { "dact", 1 }, { "dmodel", 0 }, { "ddrive", 70 }, { "dcomp", 45 }, { "dorder", 1 }, { "level", -5 } });
            pr ("Tribe hurlante", "Free party", { { "cutoff", 280 }, { "reso", 94 }, { "envmod", 88 }, { "decay", 300 }, { "accent", 95 }, { "sweep", 25 }, { "fdrive", 16 }, { "dact", 1 }, { "dmodel", 2 }, { "ddrive", 55 }, { "emix", 18 }, { "etime", 2 } , { "level", -4 } });
            pr ("Acidcore", "Free party", { { "cutoff", 400 }, { "reso", 90 }, { "envmod", 85 }, { "decay", 250 }, { "accdecay", 110 }, { "dact", 1 }, { "dmodel", 5 }, { "ddrive", 40 }, { "level", 0.5 } });
            // acid house
            pr ("Acid house douce", "Acid house", { { "cutoff", 520 }, { "reso", 72 }, { "envmod", 50 }, { "decay", 500 }, { "accent", 55 }, { "range", 1 }, { "smooth", 40 }, { "level", 0 } });
            pr ("Chicago carr\xC3\xA9", "Acid house", { { "wave", 100 }, { "sq303", 1 }, { "cutoff", 420 }, { "reso", 68 }, { "envmod", 55 }, { "decay", 600 }, { "range", 1 }, { "level", -3 } });
            pr ("Acide mouill\xC3\xA9", "Acid house", { { "cutoff", 300 }, { "reso", 88 }, { "envmod", 70 }, { "decay", 420 }, { "sweep", 90 }, { "sweepres", 1 }, { "emix", 20 }, { "level", -0.5 } });
            // basses
            pr ("Sous-basse acide", "Basses", { { "oct", 1 }, { "cutoff", 220 }, { "reso", 45 }, { "envmod", 40 }, { "decay", 300 }, { "sub", 60 }, { "hp", 15 }, { "level", -1.5 } });
            pr ("Basse ronde", "Basses", { { "wave", 100 }, { "cutoff", 260 }, { "reso", 30 }, { "envmod", 30 }, { "decay", 900 }, { "accent", 30 }, { "sub", 30 }, { "level", -5 } });
            pr ("Basse offbeat", "Basses", { { "oct", 1 }, { "cutoff", 380 }, { "reso", 55 }, { "envmod", 50 }, { "decay", 200 }, { "ampdecay", 300 }, { "fdrive", 8 }, { "level", -0.5 } });
            // effets
            pr ("Sir\xC3\xA8ne acide", "Effets", { { "cutoff", 600 }, { "reso", 95 }, { "envmod", 30 }, { "decay", 2000 }, { "vibdepth", 100 }, { "vibspeed", 20 }, { "glide", 400 }, { "fvib", 1 }, { "emix", 40 }, { "efb", 70 }, { "level", -2.5 } });
            pr ("Laser", "Effets", { { "oct", 4 }, { "cutoff", 2000 }, { "reso", 90 }, { "envmod", 100 }, { "decay", 120 }, { "glide", 300 }, { "fglide", 1 }, { "emix", 35 }, { "etime", 1 }, { "efb", 60 }, { "level", -10 } });
            pr ("Machine cass\xC3\xA9" "e", "Effets", { { "cutoff", 500 }, { "reso", 85 }, { "envmod", 70 }, { "decay", 300 }, { "dact", 1 }, { "dmodel", 5 }, { "ddrive", 85 }, { "noise", 40 }, { "clicks", 1 }, { "level", -2.5 } });
            orbi::addMelodicAll (m); // Orbitorium mélodique (réglages à la fin)
            return m;
        }();
        return d;
    }

    /** Passe-bas biquad (Butterworth), pour le retour de 2× à 1×. */
    struct Biquad
    {
        double b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0;
        void lowpass (double fc, double sr, double q) noexcept
        {
            const auto w = kTwoPi * fc / sr, c = std::cos (w), al = std::sin (w) / (2.0 * q);
            const auto a0 = 1.0 + al;
            b0 = (1.0 - c) * 0.5 / a0; b1 = (1.0 - c) / a0; b2 = b0; a1 = -2.0 * c / a0; a2 = (1.0 - al) / a0;
        }
        double process (double x) noexcept { const auto y = b0 * x + z1; z1 = b1 * x - a1 * y + z2; z2 = b2 * x - a2 * y; return y; }
        void reset() noexcept { z1 = z2 = 0.0; }
    };

    /** Filtre à diodes : 4 pôles inégaux, contre-réaction passée dans un passe-haut, saturation à
        l'entrée et dans le premier pôle (le « grain » des accents forts). */
    class DiodeFilter
    {
    public:
        void prepare (double s) noexcept { sr = s; hpCoef = std::exp (-kTwoPi * 110.0 / sr); reset(); }
        void reset() noexcept { s.fill (0.0); fb = hpX = hpY = 0.0; }
        double process (double x, double fc, double res) noexcept
        {
            static constexpr double spread[4] { 1.0, 0.88, 0.62, 0.46 };
            const auto g = prewarp (fc / sr);
            const auto k = 16.5 * std::clamp (res, 0.0, 1.0);
            const auto hpv = fb - hpX + hpCoef * hpY;
            hpX = fb; hpY = hpv;
            auto in = fastTanh (x - k * hpv * 0.25);
            for (int i = 0; i < 4; ++i)
            {
                const auto gi = g * spread[i] * 1.6;
                const auto G = gi / (1.0 + gi);
                const auto v = (in - s[(size_t) i]) * G;
                auto y = v + s[(size_t) i];
                s[(size_t) i] = y + v;
                if (i == 0) y = fastTanh (y * 1.15) * (1.0 / 1.15);
                in = y;
            }
            fb = in;
            return in * (1.0 + 0.05 * k);
        }
    private:
        double sr = 96000.0, hpCoef = 0.99, fb = 0.0, hpX = 0.0, hpY = 0.0;
        std::array<double, 4> s {};
    };
}

class CrunchVoice
{
public:
    void prepare (double s) noexcept
    {
        sr = s; os = 2.0 * s;
        filter.prepare (os);
        dc.prepare (s);
        limAtk = 1.0; limRel = 1.0 - std::exp (-1.0 / (0.06 * s)); limG = 1.0;
        down[0].lowpass (0.42 * sr, os, 0.5412); down[1].lowpass (0.42 * sr, os, 1.3066);
        reset();
    }
    void reset() noexcept
    {
        oSaw.reset(); oSq.reset(); oSub.reset(); filter.reset();
        for (auto& b : down) b.reset();
        sqDroop.reset(); coupHp.reset(); outHp.reset(); preHp.reset(); colLp.reset(); toneLp.reset(); gritLp.reset(); mufLp.reset(); adaa.reset();
        dc.reset();
        amp = 0.0; ampDec = 1.0; fenv = 0.0; accCap = 0.0; vibCur = 0.0; vibPh = 0.0; vibAge = 0.0; compEnv = 0.0; holdN = 0; holdV = 0.0;
        gate = active = attacking = pending = pendingOff = false;
    }
    void setSpread (int, int) noexcept {}
    void start (int n, float velocity, bool legatoStart, int) noexcept
    {
        if (velocity >= 0.0f) vel = velocity;
        startNote = n; startLegato = legatoStart; pending = true; pendingOff = false;
    }
    void release() noexcept { gate = false; if (pending) pendingOff = true; } // relâchée avant d'avoir sonné : la note part quand même, puis se relâche
    bool isActive() const noexcept { return active || pending; }

    void render (float* L, float* R, int n, const float* p) noexcept
    {
        using namespace crunch;
        if (pending)
        {
            const bool slide = startLegato || (p[fglide] >= 0.5f && active && gate);
            target = (double) startNote;
            if (! slide)
            {
                if (! active) cur = target;
                attacking = p[attack] > 0.2f;
                if (! attacking) fenv = 1.0;
                ampDec = 1.0;
                accentOn = p[facc] >= 0.5f || vel * 100.0f >= p[accthr];
                vibAge = 0.0; vibPh = 0.0;
                if (! active) { oSaw.reset(); oSq.reset(); oSub.reset(); }
            }
            gate = ! pendingOff; active = true; pending = false; pendingOff = false;
        }

        // réglages du bloc
        const auto w = p[wave] / 100.0;
        const bool fidele = p[sq303] >= 0.5f;
        const auto pwBase = p[pw] / 100.0, lfoDepth = p[lfopw] / 100.0 * 0.42, lfoInc = p[lforate] / os;
        const auto subLvl = p[sub] / 100.0;
        const auto baseOff = (double) p[tune] + p[fine] / 100.0 + 12.0 * (std::round (p[oct]) - 2.0);
        const auto voct = p[calvoct] / 100.0;
        const bool orig = p[range] >= 0.5f;
        auto fc0 = (double) p[cutoff] * fastExp2 (p[calcut] / 100.0);
        if (orig) fc0 = std::clamp (fc0, 180.0, 4500.0);
        const auto fcMax = std::min (orig ? 9000.0 : 20000.0, 0.45 * os);
        const auto envOct = (orig ? 4.2 : 5.0) * p[envmod] / 100.0;
        const auto res = p[reso] / 100.0;
        const auto kt = p[keytrack] / 100.0;
        const auto inGain = 0.5 * dbToGain (p[fdrive]);
        const auto dN = std::max (p[decay], p[mindecay]), dA = std::max (p[accdecay], p[mindecay]);
        const auto decCoef = std::exp (std::log (0.01) / std::max (1.0, (accentOn ? dA : dN) * 0.001 * os));
        const auto attInc = 1.0 / std::max (1.0, p[attack] * 0.001 * os);
        const auto accF = p[accent] / 100.0 * p[calaccf] / 100.0;
        const auto accV = (p[acccouple] >= 0.5f ? p[accent] : p[accvol]) / 100.0 * p[calacca] / 100.0;
        const auto shape = p[sweepres] >= 0.5f ? res : p[sweep] / 100.0;
        const auto tau = p[calacct] * 0.001 * os;
        const auto kCh = 1.0 - std::exp (-1.0 / std::max (1.0, tau * 0.35)), kDis = 1.0 - std::exp (-1.0 / std::max (1.0, tau));
        const bool speedMode = p[glidemode] >= 0.5f;
        const auto glideMs = (double) p[glide];
        const auto glideCoef = std::exp (-1.0 / std::max (1.0, glideMs * 0.001 * os / 3.0));
        const auto glideStep = 12.0 / std::max (1.0, glideMs * 0.001 * os);
        const auto vibHz = 1.0 + p[vibspeed] / 100.0 * 13.0, vibD = p[vibdepth] / 100.0 * 2.0;
        const bool vibForced = p[fvib] >= 0.5f;
        const auto vibSm = std::exp (-1.0 / std::max (1.0, std::max (3.0, glideMs * 0.4) * 0.001 * os));
        const bool clk = p[clicks] >= 0.5f;
        const auto attMs = clk ? 0.05 : 0.3 + p[smooth] / 100.0 * 9.7, relMs = clk ? 0.3 : 1.0 + p[smooth] / 100.0 * 29.0;
        const auto attK = 1.0 - std::exp (-1.0 / (attMs * 0.001 * os)), relK = std::exp (-1.0 / (relMs * 0.001 * os));
        const auto ampCoef = std::exp (std::log (0.05) / std::max (1.0, p[ampdecay] * 0.001 * os));
        const auto nz = p[noise] / 100.0 * 0.02;
        const auto gain = dbToGain (p[crunch::level]) / (1.0 + 0.3 * res * res);
        // distorsion
        const bool dOn = p[dact] >= 0.5f;
        const int model = (int) std::round (p[dmodel]);
        const auto drv = p[ddrive] / 100.0;
        const auto col = p[dcolor] / 100.0;
        const auto ratio = 1.0 + p[dcomp] / 100.0 * 7.0;
        const bool compOn = p[dcomp] > 0.5f;
        const auto compMk = 1.0 + p[dcomp] / 100.0 * 1.2;
        const bool compPre = p[dorder] < 0.5f;
        const auto dOut = dbToGain (p[dout]);
        const auto compRel = std::exp (-1.0 / (0.08 * os)), compAtt = 1.0 - std::exp (-1.0 / (0.002 * os));
        static constexpr double maxDb[6] { 42.0, 30.0, 36.0, 28.0, 30.0, 0.0 };
        static constexpr double mk[6] { 0.45, 0.5, 0.45, 0.55, 0.9, 1.0 };
        const auto dg = dbToGain (drv * maxDb[model]);
        const auto gritFc = std::clamp (22000.0 / (1.0 + dg / 40.0), 1500.0, 0.4 * os);
        const auto bits = std::exp2 (15.0 - drv * 12.0);
        const int holdLen = 1 + (int) (drv * 2.0 * 15.0);

        double buf[2 * 64];
        for (int i = 0; i < 2 * n; ++i)
        {
            // hauteur : glissé, vibrato
            if (speedMode) { const auto d = target - cur; cur += std::clamp (d, -glideStep, glideStep); }
            else cur = target + (cur - target) * glideCoef;
            vibAge += 1.0 / os;
            double vt = 0.0;
            if (vibD > 0.0 && (vibForced || vibAge > 0.25) && gate)
            {
                vibPh += vibHz / os; if (vibPh >= 1.0) vibPh -= 1.0;
                vt = vibPh < 0.5 ? -0.5 * vibD : 0.5 * vibD;
            }
            vibCur = vt + (vibCur - vt) * vibSm;
            const auto note = 48.0 + (cur + baseOff + vibCur - 48.0) * voct;
            const auto dt = noteHz (note) / os;

            // oscillateurs
            lfoPh += lfoInc; if (lfoPh >= 1.0) lfoPh -= 1.0;
            const auto lfo = lfoPh < 0.5 ? 4.0 * lfoPh - 1.0 : 3.0 - 4.0 * lfoPh;
            const auto saw = oSaw.next (Osc::saw, dt, 0.5);
            double sq;
            if (fidele) sq = sqDroop.highpass (oSq.next (Osc::pulse, dt, 0.66 + p[calsq] / 100.0 * 0.5), 70.0, os) * 0.9;
            else sq = oSq.next (Osc::pulse, dt, std::clamp (pwBase + lfoDepth * lfo, 0.04, 0.96));
            auto x = (1.0 - w) * saw + w * sq;
            if (subLvl > 0.0) x += subLvl * 0.8 * oSub.next (Osc::pulse, dt * 0.5, 0.5);
            x = coupHp.highpass (x, p[calhp], os);

            // enveloppes du filtre et accent
            if (attacking) { fenv += attInc; if (fenv >= 1.0) { fenv = 1.0; attacking = false; } }
            else fenv *= decCoef;
            const auto accRaw = accentOn ? fenv : 0.0;
            accCap += (accRaw - accCap) * (accRaw > accCap ? kCh : kDis);
            const auto accSh = (1.0 - shape) * accRaw + shape * std::min (1.0, accCap * 1.35);
            const auto octs = envOct * fenv + accF * 3.0 * accSh + kt * (note - 48.0) / 12.0;
            const auto fc = std::clamp (fc0 * fastExp2 (octs), 20.0, fcMax);
            auto y = filter.process (x * inGain, fc, std::min (1.0, res + 0.06 * accSh * accF));

            // VCA
            if (gate) { amp += (1.0 - amp) * attK; ampDec *= ampCoef; }
            else amp *= relK;
            const auto a = amp * (0.06 + 0.94 * ampDec) * (1.0 + accV * 1.4 * accSh);
            if (nz > 0.0) { rnd = rnd * 1664525u + 1013904223u; y += nz * ((double) (rnd >> 8) / 8388608.0 - 1.0); }
            y = outHp.highpass (y * a, p[hp], os);

            // distorsion
            if (dOn)
            {
                auto d = preHp.highpass (y, p[dhp], os);
                d = d + col * (d - colLp.lowpass (d, 800.0, os));
                if (compOn && compPre) d = comp (d, ratio, compAtt, compRel) * compMk;
                const auto u = d * dg;
                switch (model)
                {
                    case 0: d = fastTanh (gritLp.lowpass (u, gritFc, os)); break;                       // pédale à grain
                    case 1: d = fastTanh (u + 0.25) - 0.2449; break;                                     // overdrive asymétrique
                    case 2: d = u > 0.0 ? 1.0 - std::exp (-u) : -0.8 * (1.0 - std::exp (0.6 * u)); break; // fuzz
                    case 3: d = adaa.process (u + 0.18 * u * u) ; break;                                 // lampe : harmoniques paires
                    case 4: { const auto lo = mufLp.lowpass (d, 130.0, os); d = 0.9 * lo + softClip ((d - lo) * dg) * 0.6; break; } // silencieux
                    default:                                                                             // réduction
                        if (holdN <= 0) { holdV = std::round (d * bits) / bits; holdN = holdLen; }
                        --holdN; d = holdV; break;
                }
                d = toneLp.lowpass (d * mk[model], p[dtone], os);
                if (compOn && ! compPre) d = comp (d, ratio, compAtt, compRel) * compMk;
                y = d * dOut;
            }
            buf[i] = down[1].process (down[0].process (y));
        }
        for (int k = 0; k < n; ++k)
        {
            auto o = dc.process (buf[2 * k + 1]) * gain;
            // limiteur doux (attaque immédiate, retour 60 ms) : les accents très forts ne dépassent pas -2 dB
            const double want = std::abs (o) > 0.8 ? 0.8 / std::abs (o) : 1.0;
            limG = want < limG ? limG + (want - limG) * limAtk : limG + (want - limG) * limRel;
            o *= limG;
            L[k] += (float) o; R[k] += (float) o;
        }
        if (! gate && amp < 1.0e-4) { active = false; amp = 0.0; }
    }

private:
    double comp (double x, double ratio, double att, double rel) noexcept
    {
        const auto ax = std::abs (x);
        compEnv = ax > compEnv ? compEnv + (ax - compEnv) * att : compEnv * rel;
        constexpr double thr = 0.2;
        return compEnv > thr ? x * std::pow (thr / compEnv, 1.0 - 1.0 / ratio) : x;
    }

    double sr = 48000.0, os = 96000.0, limG = 1.0, limAtk = 0.04, limRel = 0.0003;
    double cur = 48.0, target = 48.0, amp = 0.0, ampDec = 1.0, fenv = 0.0, accCap = 0.0, vibCur = 0.0, vibPh = 0.0, vibAge = 0.0, lfoPh = 0.0, compEnv = 0.0, holdV = 0.0;
    int startNote = 48, holdN = 0;
    float vel = 1.0f;
    unsigned rnd = 22222u;
    bool gate = false, active = false, attacking = false, pending = false, pendingOff = false, startLegato = false, accentOn = false;
    Osc oSaw, oSq, oSub;
    crunch::DiodeFilter filter;
    std::array<crunch::Biquad, 2> down;
    OnePole sqDroop, coupHp, outHp, preHp, colLp, toneLp, gritLp, mufLp;
    AdaaSoftClip adaa;
    DcBlocker dc;
};

class AcidCrunch final : public SynthBase<CrunchVoice, 1>
{
public:
    const ModuleDesc& desc() const noexcept override { return crunch::desc(); }

    void prepare (double sampleRate, int blockSize) override
    {
        SynthBase<CrunchVoice, 1>::prepare (sampleRate, blockSize);
        const auto len = (size_t) (sampleRate * 2.6) + 8;
        bufL.assign (len, 0.0f); bufR.assign (len, 0.0f);
        wpos = 0; lpL = lpR = 0.0;
    }
    void reset() noexcept override
    {
        SynthBase<CrunchVoice, 1>::reset();
        std::fill (bufL.begin(), bufL.end(), 0.0f); std::fill (bufR.begin(), bufR.end(), 0.0f);
        lpL = lpR = 0.0;
    }
    bool isActive() const noexcept override { return SynthBase<CrunchVoice, 1>::isActive() || echoTail > 0; }

protected:
    void configure (const float*) noexcept override { setMode (true, true, 1); }

    /** Écho stéréo synchronisé (entre les deux canaux selon la largeur), passe-bas dans le retour. */
    void postProcess (float* L, float* R, int n, const float* p) noexcept override
    {
        using namespace crunch;
        const auto mix = p[emix] / 100.0;
        if (bufL.empty() || (mix <= 0.0 && echoTail <= 0)) { if (mix <= 0.0) echoTail = 0; return; }
        static constexpr double beats[6] { 0.25, 0.5, 0.75, 1.0, 1.5, 2.0 };
        const auto len = (int) bufL.size();
        const auto dly = std::clamp ((int) (beats[std::clamp ((int) std::round (p[etime]), 0, 5)] * 60.0 / std::max (40.0, bpm) * sr), 16, len - 4);
        const auto fbk = p[efb] / 100.0, wd = p[ewidth] / 100.0;
        const auto lpK = 1.0 - std::exp (-kTwoPi * 3500.0 / sr);
        bool loud = false;
        for (int i = 0; i < n; ++i)
        {
            int rp = wpos - dly; if (rp < 0) rp += len;
            const double eL = bufL[(size_t) rp], eR = bufR[(size_t) rp];
            lpL += (eL - lpL) * lpK; lpR += (eR - lpR) * lpK;
            const double in = 0.5 * (L[i] + R[i]);
            // ping-pong : largeur 0 = deux échos égaux, 1 = l'écho passe d'un côté à l'autre
            const double inL = in, inR = in * (1.0 - wd);
            bufL[(size_t) wpos] = (float) (inL + fbk * ((1.0 - wd) * lpL + wd * lpR));
            bufR[(size_t) wpos] = (float) (inR + fbk * ((1.0 - wd) * lpR + wd * lpL));
            if (++wpos >= len) wpos = 0;
            L[i] += (float) (mix * eL); R[i] += (float) (mix * eR);
            if (std::abs (eL) + std::abs (eR) > 1.0e-5) loud = true;
        }
        echoTail = loud ? 1 : (echoTail > 0 ? echoTail - 1 : 0);
        if (loud) echoTail = (int) (sr * 2.6 / 64.0) + 2; // la queue de l'écho garde la piste active
    }

private:
    std::vector<float> bufL, bufR;
    int wpos = 0, echoTail = 0;
    double lpL = 0.0, lpR = 0.0;
};

} // namespace grv::instruments
