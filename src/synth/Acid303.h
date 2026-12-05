/*
    Groovebox — OFAD — AGPL-3.0-or-later

    Cœur de basse acide (5 déc. 2026) : le moteur commun de l'Acid Lover et de l'Acid Crunch.

    Adapté d'Open303 de Robin Schmidt (www.rs-met.com), émulation libre de la basse à séquenceur de
    1981, sous licence MIT :

        Copyright (c) 2009 Robin Schmidt (www.rs-met.com)
        Permission is hereby granted, free of charge, to any person obtaining a copy of this software
        and associated documentation files (the "Software"), to deal in the Software without
        restriction, including without limitation the rights to use, copy, modify, merge, publish,
        distribute, sublicense, and/or sell copies of the Software, and to permit persons to whom the
        Software is furnished to do so, subject to the following conditions:
        The above copyright notice and this permission notice shall be included in all copies or
        substantial portions of the Software.
        THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR IMPLIED, INCLUDING
        BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND
        NONINFRINGEMENT. IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM,
        DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
        OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.

    Ce qui vient d'Open303 (mesures sur la vraie machine) :
      - scie et carré « fidèle » : le carré est une scie poussée dans une tangente hyperbolique avec un
        décalage (36,9 dB, 4,37, déphasé de 180° par rapport à la scie), d'où ses fronts arrondis ;
      - passe-haut d'entrée (44,5 Hz), filtre à diodes en échelle à 4 pôles avec un passe-haut de
        150 Hz dans sa contre-réaction (le grave se creuse quand la résonance monte), calculé 4 fois
        plus vite que l'échantillonnage puis ramené par un filtre elliptique d'ordre 12 ;
      - enveloppe de filtre à déclin seul, attaque adoucie (3 ms), plage de modulation mesurée selon
        la coupure (échelle et décalage), décalage vers le bas de la coupure quand la modulation monte ;
      - accent : déclin forcé (200 ms), enveloppe d'accent lissée par un circuit RC (15 ms) qui
        s'accumule sur les accents rapprochés, et qui pousse aussi le VCA ;
      - VCA : déclin de 1,23 s, relâchement très court, lissé par un passe-bas de 200 Hz (le petit
        clic des notes), passe-tout, passe-haut et réjection très grave en sortie.
    Ajouts GOLEM : glissé dans le domaine des hauteurs (exponentiel comme la tension de commande),
    vibrato à deux notes, largeur du carré, LFO sur la largeur, sous-oscillateur, calibrages, souffle
    du VCA, temps d'attaque et de lissage de l'accent réglables, suivi du clavier.
*/

#pragma once

#include "Wavetable.h"
#include <array>
#include <cmath>
#include <algorithm>

namespace grv::synth::acid303
{

constexpr double kPi = 3.14159265358979323846;

/** Les deux formes d'Open303, limitées en bande par octave (calculées une fois). */
inline const WaveBank& tables()
{
    static const WaveBank bank = []
    {
        WaveBank b;
        // scie d'Open303 : 0 → 1 sur la première moitié, -1 → 0 sur la seconde (front au milieu)
        b.addWaveTime ([] (double x) { return std::complex<double> (x < 0.5 ? 2.0 * x : -1.0 + 2.0 * (x - 0.5), 0.0); });
        return b;
    }();
    return bank;
}

struct OnePole
{
    double b0 = 1, b1 = 0, a1 = 0, x1 = 0, y1 = 0;
    void highpass (double fc, double sr) noexcept { const auto x = std::exp (-2.0 * kPi * fc / sr); b0 = 0.5 * (1 + x); b1 = -0.5 * (1 + x); a1 = x; }
    void lowpass (double fc, double sr) noexcept { const auto x = std::exp (-2.0 * kPi * fc / sr); b0 = 1 - x; b1 = 0; a1 = x; }
    void allpass (double fc, double sr) noexcept { const auto t = std::tan (kPi * fc / sr); const auto x = (t - 1.0) / (t + 1.0); b0 = x; b1 = 1.0; a1 = -x; }
    double process (double in) noexcept { y1 = b0 * in + b1 * x1 + a1 * y1 + 1.0e-20; x1 = in; return y1; }
    void reset() noexcept { x1 = y1 = 0.0; }
};

struct Biquad
{
    double b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0;
    void lowpass (double fc, double sr, double q, double gain = 1.0) noexcept
    {
        const auto w = 2.0 * kPi * fc / sr, c = std::cos (w), al = std::sin (w) / (2.0 * q), a0 = 1.0 + al;
        b0 = gain * (1.0 - c) * 0.5 / a0; b1 = gain * (1.0 - c) / a0; b2 = b0; a1 = -2.0 * c / a0; a2 = (1.0 - al) / a0;
    }
    void notch (double fc, double sr, double bwOct) noexcept
    {
        const auto w = 2.0 * kPi * fc / sr, s = std::sin (w), c = std::cos (w);
        const auto al = s * std::sinh (std::log (2.0) / 2.0 * bwOct * w / s), a0 = 1.0 + al;
        b0 = 1.0 / a0; b1 = -2.0 * c / a0; b2 = b0; a1 = -2.0 * c / a0; a2 = (1.0 - al) / a0;
    }
    double process (double x) noexcept { const auto y = b0 * x + z1; z1 = b1 * x - a1 * y + z2; z2 = b2 * x - a2 * y; return y; }
    void reset() noexcept { z1 = z2 = 0.0; }
};

/** Filtre elliptique d'ordre 12 au quart de la bande (Open303) : retour de 4× à 1×. */
struct QuarterBand
{
    std::array<double, 12> w {};
    void reset() noexcept { w.fill (0.0); }
    double process (double in) noexcept
    {
        static constexpr double a[12] = { -9.1891604652189471, 40.177553696870497, -110.11636661771178, 210.18506612078195,
                                          -293.84744771903240, 308.16345558359234, -244.06786780384243, 144.81877911392738,
                                          -62.770692151724198, 18.867762095902137, -3.5327094230551848, 0.31183189275203149 };
        static constexpr double b[13] = { 0.00013671732099945628, -0.00055538501265606384, 0.0013681887636296387, -0.0022158566490711852,
                                          0.0028320091007278322, -0.0029776933151090413, 0.0030283628243514991, -0.0029776933151090413,
                                          0.0028320091007278331, -0.0022158566490711861, 0.0013681887636296393, -0.00055538501265606384,
                                          0.00013671732099945636 };
        double t = in + 1.0e-20;
        for (int i = 0; i < 12; ++i) t -= a[i] * w[(size_t) i];
        double y = b[0] * t;
        for (int i = 0; i < 12; ++i) y += b[i + 1] * w[(size_t) i];
        for (int i = 11; i > 0; --i) w[(size_t) i] = w[(size_t) i - 1];
        w[0] = t;
        return y;
    }
};

/** Filtre à diodes d'Open303 (mode « TB_303 », d'après mystran et kunn). */
struct DiodeLadder303
{
    double y1 = 0, y2 = 0, y3 = 0, y4 = 0, b0 = 0, k = 0, g = 1;
    OnePole fbHp;
    double sr = 192000.0;
    void prepare (double s, double fbHpHz) noexcept { sr = s; fbHp.highpass (fbHpHz, sr); reset(); }
    void setFeedbackHp (double hz) noexcept { fbHp.highpass (hz, sr); }
    void reset() noexcept { y1 = y2 = y3 = y4 = 0.0; fbHp.reset(); }
    /** cutoff en Hz, r = résonance déformée 0..1 */
    void set (double cutoff, double r) noexcept
    {
        const auto wc = 2.0 * kPi * cutoff / sr;
        const auto fx = wc * 0.70710678118654752 / (2.0 * kPi);
        b0 = (0.00045522346 + 6.1922189 * fx) / (1.0 + 12.358354 * fx + 4.4156345 * (fx * fx));
        k = fx * (fx * (fx * (fx * (fx * (fx + 7198.6997) - 5837.7917) - 476.47308) + 614.95611) + 213.87126) + 16.998792;
        g = k * (1.0 / 17.0);
        g = (g - 1.0) * r + 1.0;
        g = g * (1.0 + r);
        k = k * r;
    }
    double process (double in) noexcept
    {
        const auto y0 = in - fbHp.process (k * y4);
        y1 += 2.0 * b0 * (y0 - y1 + y2);
        y2 += b0 * (y1 - 2.0 * y2 + y3);
        y3 += b0 * (y2 - 2.0 * y3 + y4);
        y4 += b0 * (y3 - 2.0 * y4);
        return 2.0 * g * y4;
    }
};

/** Réglages du cœur (valeurs physiques), relus à chaque bloc. */
struct Params
{
    double blend = 0.0;          // 0 = scie, 1 = carré
    bool   sq303 = true;         // carré fidèle (tangente) ; sinon impulsion de largeur pw
    double pw = 0.5;             // largeur de l'impulsion libre (0,05..0,95)
    double pwLfo = 0.0;          // profondeur du LFO sur la largeur (0..1)
    double lfoHz = 0.8;
    double sub = 0.0;            // sous-oscillateur carré une octave dessous (0..1)
    double squareShift = 0.0;    // calibrage de la largeur du carré fidèle (-1..1)
    double tuneSemis = 0.0;      // accord total (demi-tons, octave comprise)
    double voct = 1.0;           // calibrage volts par octave (1 = juste)
    double cutoff = 1000.0;      // coupure nominale (Hz)
    double cutoffCal = 1.0;      // calibrage de la coupure (facteur)
    double reso = 0.5;           // 0..1
    double envMod = 0.25;        // 0..1
    double decayMs = 1000.0;     // déclin de l'enveloppe de filtre, notes sans accent
    double accDecayMs = 200.0;   // déclin des notes accentuées
    double attackMs = 3.0;       // attaque de l'enveloppe de filtre
    double accent = 0.5;         // 0..1
    double accFilterGain = 1.0;  // calibrage de l'accent sur le filtre
    double accAmpGain = 4.0;     // poussée de l'accent sur le VCA (Open303 : 4)
    double accSmoothMs = 15.0;   // lissage RC de l'accent (forme : pointue ↔ lisse ; s'accumule)
    double keytrack = 0.0;       // suivi du clavier sur la coupure (-1..1, octave par octave)
    double slideMs = 60.0;       // temps du glissé
    bool   slideRate = false;    // glissé à vitesse constante (sinon à temps constant)
    double vibDepth = 0.0;       // vibrato à deux notes : écart (demi-tons)
    double vibHz = 6.0;          // vitesse du vibrato
    double ampDecayMs = 1230.0;  // déclin du VCA
    double ampSustain = 0.0;     // 0..1 (0 = machine d'origine)
    double ampRelMs = 1.0;       // relâchement des notes sans accent
    double accRelMs = 50.0;      // relâchement des notes accentuées
    double declickHz = 200.0;    // lissage du VCA (200 Hz : machine d'origine ; plus bas = plus doux)
    bool   clicks = true;        // garder le petit clic d'origine (sinon lissage plus fort)
    double noise = 0.0;          // souffle du VCA (0..1)
    double preHpHz = 44.486;     // passe-haut avant le filtre
    double fbHpHz = 150.0;       // passe-haut dans la contre-réaction
    double postHpHz = 24.167;    // passe-haut de sortie
    double drive = 1.0;          // gain avant le filtre ; au-dessus de 1, l'entrée du filtre sature doucement (grain)
    double level = 1.0;          // gain de sortie
};

class Core
{
public:
    static constexpr int os = 4;

    void prepare (double sampleRate) noexcept
    {
        sr = sampleRate;
        tables();
        filter.prepare (os * sr, 150.0);
        preHp.highpass (44.486, os * sr);
        postHp.highpass (24.167, sr);
        allp.allpass (14.008, sr);
        notch.notch (7.5164, sr, 4.7);
        declick.lowpass (200.0, sr, 0.7071, std::sqrt (0.5));
        lastDeclick = 200.0; lastPreHp = 44.486; lastFbHp = 150.0; lastPostHp = 24.167;
        reset();
    }

    void reset() noexcept
    {
        filter.reset(); preHp.reset(); postHp.reset(); allp.reset(); notch.reset(); aa.reset(); declick.reset();
        phase = subPhase = 0.0; lfoPhase = vibPhase = 0.0;
        amp = 0.0; mainEnv = 0.0; rc1 = rc2 = 0.0; accentGain = 0.0;
        noteOn = false; idle = true; heldCount = 0;
    }

    bool isIdle() const noexcept { return idle; }
    bool isGateOn() const noexcept { return noteOn; }

    /** Nouvelle note : slide = la précédente est encore tenue (glissé sans redéclencher). */
    void play (int note, bool accented, bool slide, const Params& p) noexcept
    {
        targetPitch = (double) note;
        accentNow = accented;
        accentGain = accented ? p.accent : 0.0;
        currentDecayMs = accented ? p.accDecayMs : p.decayMs;
        relMs = accented ? p.accRelMs : p.ampRelMs;
        if (! slide || idle)
        {
            if (idle)
            {
                phase = 0.0; subPhase = 0.0;
                filter.reset(); preHp.reset(); postHp.reset(); allp.reset(); notch.reset(); aa.reset(); declick.reset();
                pitch = targetPitch;
            }
            else if (! slide) pitch = targetPitch; // note redéclenchée : saut immédiat
            mainEnv = 1.0;                         // l'enveloppe de filtre repart (Open303 : y = 1/c avant le premier pas)
            ampAttack = true;
            noteOn = true;
        }
        else noteOn = true;                        // glissé : seule la hauteur bouge (enveloppes non redéclenchées)
        sliding = slide;
        idle = false;
    }

    void release() noexcept { noteOn = false; ampAttack = false; }

    void render (float* outL, float* outR, int n, const Params& p) noexcept
    {
        if (idle) return;
        // coefficients du bloc
        const auto osr = os * sr;
        if (std::abs (p.declickHz - lastDeclick) > 0.5) { lastDeclick = p.declickHz; declick.lowpass (std::clamp (p.declickHz, 20.0, 0.45 * sr), sr, 0.7071, std::sqrt (0.5)); }
        if (std::abs (p.preHpHz - lastPreHp) > 0.05) { lastPreHp = p.preHpHz; preHp.highpass (std::clamp (p.preHpHz, 1.0, 2000.0), osr); }
        if (std::abs (p.fbHpHz - lastFbHp) > 0.05) { lastFbHp = p.fbHpHz; filter.setFeedbackHp (std::clamp (p.fbHpHz, 1.0, 2000.0)); }
        if (std::abs (p.postHpHz - lastPostHp) > 0.05) { lastPostHp = p.postHpHz; postHp.highpass (std::clamp (p.postHpHz, 1.0, 2000.0), sr); }
        const bool sat = p.drive > 1.01;
        const auto satNorm = sat ? 1.0 / fastTanh (p.drive) : 1.0;
        const auto envC = std::exp (-1.0 / (0.001 * std::max (1.0, currentDecayMs) * sr));
        const auto rc1C = p.attackMs > 0.0 ? std::exp (-1.0 / (0.001 * p.attackMs * sr)) : 0.0;
        const auto rc2C = p.accSmoothMs > 0.0 ? std::exp (-1.0 / (0.001 * p.accSmoothMs * sr)) : 0.0;
        const auto ampDecC = 1.0 - std::exp (-1.0 / (0.001 * std::max (1.0, p.ampDecayMs) * sr));
        const auto ampRelC = 1.0 - std::exp (-1.0 / (0.001 * std::max (0.05, relMs) * sr));
        const auto rSkew = (1.0 - std::exp (-3.0 * std::clamp (p.reso, 0.0, 1.0))) / (1.0 - std::exp (-3.0));
        // échelle et décalage de la modulation, mesurés sur la machine (Open303)
        double envScaler, envOffset;
        {
            const double c0 = 3.138152786059267e+002, c1 = 2.394411986817546e+003;
            const double oF = 0.048292930943553, oC = 0.294391201442418;
            const double sLoF = 3.773996325111173, sLoC = 0.736965594166206, sHiF = 4.194548788411135, sHiC = 0.864344900642434;
            const auto e = std::clamp (p.envMod, 0.0, 1.0);
            const auto c = std::clamp (std::log (std::max (1.0, p.cutoff) / c0) / std::log (c1 / c0), -0.5, 1.5);
            const auto sLo = sLoF * e + sLoC, sHi = sHiF * e + sHiC;
            envScaler = (1.0 - c) * sLo + c * sHi;
            envOffset = oF * c + oC;
        }
        // glissé : temps constant (le 303 : environ 60 ms) ou vitesse constante (demi-tons par seconde)
        const auto slideC = std::exp (-1.0 / (0.001 * std::max (1.0, p.slideMs / 3.0) * sr));
        const auto slideStep = 12.0 / (0.001 * std::max (1.0, p.slideMs) * sr); // vitesse : une octave en slideMs
        const auto lfoInc = p.lfoHz / sr, vibInc = p.vibHz / sr;
        const auto kt = p.keytrack;
        const auto& bank = tables();

        for (int i = 0; i < n; ++i)
        {
            // hauteur (glissé dans le domaine des hauteurs, comme la tension de commande)
            const auto target = targetPitch + (p.vibDepth > 0.0 ? (vibPhase < 0.5 ? 0.5 : -0.5) * p.vibDepth : 0.0);
            if (p.slideRate) { const auto d = target - pitch; pitch += std::clamp (d, -slideStep, slideStep); }
            else pitch = target + (pitch - target) * slideC;
            vibPhase += vibInc; if (vibPhase >= 1.0) vibPhase -= 1.0;
            const auto semis = (pitch - 69.0) * p.voct + 69.0 + p.tuneSemis;
            const auto hz = 440.0 * std::exp2 ((semis - 69.0) / 12.0);
            const auto dt = std::clamp (hz / osr, 0.0, 0.45);
            const auto mip = WaveBank::mipFor (hz / sr);

            // enveloppes
            mainEnv *= envC;
            rc1 = mainEnv + rc1C * (rc1 - mainEnv);
            const auto accIn = accentGain > 0.0 ? mainEnv : 0.0;
            rc2 = accIn + rc2C * (rc2 - accIn);
            const auto oct = envScaler * (rc1 - envOffset) + accentGain * p.accFilterGain * rc2
                           + kt * (pitch - 48.0) / 12.0;
            const auto fc = std::clamp (p.cutoff * p.cutoffCal * std::exp2 (oct), 30.0, 0.45 * osr * 0.5);
            filter.set (fc, rSkew);

            double a;
            if (noteOn) a = amp + ampDecC * (p.ampSustain - amp);
            else a = amp + ampRelC * (0.0 - amp);
            if (ampAttack) { a = 1.0; ampAttack = false; } // attaque immédiate (Open303 : 0 ms), lissée par le passe-bas qui suit
            amp = a;
            auto ampOut = amp;
            if (noteOn) ampOut += 0.45 * mainEnv + accentGain * p.accAmpGain * mainEnv;
            ampOut = declick.process (ampOut);
            if (! p.clicks) ampOut = ampSmooth = ampOut + 0.35 * (ampSmooth - ampOut); // moins de clic qu'à l'origine

            // largeur de l'impulsion (LFO)
            lfoPhase += lfoInc; if (lfoPhase >= 1.0) lfoPhase -= 1.0;
            const auto lfo = 4.0 * std::abs (lfoPhase - 0.5) - 1.0; // triangle -1..1
            const auto pw = std::clamp (p.pw + 0.45 * p.pwLfo * lfo, 0.05, 0.95);

            double y = 0.0;
            for (int k = 0; k < os; ++k)
            {
                const auto saw = (double) bank.read (0, mip, phase);
                double sq;
                if (p.sq303)
                {
                    // carré d'Open303 : tanh(36,9 dB × scie + 4,37), scie déphasée de 180°
                    auto ph2 = phase + 0.5; if (ph2 >= 1.0) ph2 -= 1.0;
                    const auto s2 = (double) bank.read (0, mip, ph2);
                    sq = -fastTanh (70.0 * s2 + 4.37 + 6.0 * p.squareShift);
                }
                else
                {
                    auto ph2 = phase + 0.5; if (ph2 >= 1.0) ph2 -= 1.0;
                    const auto s2 = (double) bank.read (0, mip, ph2);
                    sq = -fastTanh (70.0 * (s2 + (2.0 * pw - 1.0)));
                }
                double x = (1.0 - p.blend) * saw + p.blend * 0.5 * sq;
                if (p.sub > 0.0) x += p.sub * 0.5 * (subPhase < 0.5 ? 1.0 : -1.0);
                x = -x;
                x = preHp.process (x);
                if (sat) x = fastTanh (x * p.drive) * satNorm; // grain à l'entrée du filtre
                x = filter.process (x);
                y = aa.process (x);
                phase += dt; if (phase >= 1.0) phase -= 1.0;
                subPhase += 0.5 * dt; if (subPhase >= 1.0) subPhase -= 1.0;
            }
            y = allp.process (y);
            y = postHp.process (y);
            y = notch.process (y);
            if (p.noise > 0.0) { noiseSeed = noiseSeed * 1664525u + 1013904223u; y += p.noise * 0.02 * ((double) (noiseSeed >> 9) / 4194304.0 - 1.0) * (0.2 + amp); }
            const auto out = (float) (y * ampOut * p.level);
            outL[i] += out;
            outR[i] += out;
        }
        if (! noteOn && amp < 1.0e-5 && std::abs (ampSmooth) < 1.0e-5) { idle = true; amp = 0.0; }
    }

private:
    static double fastTanh (double x) noexcept
    {
        if (x > 4.97) return 1.0;
        if (x < -4.97) return -1.0;
        const auto x2 = x * x;
        return x * (135135.0 + x2 * (17325.0 + x2 * (378.0 + x2))) / (135135.0 + x2 * (62370.0 + x2 * (3150.0 + x2 * 28.0)));
    }

    double sr = 48000.0;
    DiodeLadder303 filter;
    OnePole preHp, postHp, allp;
    Biquad notch, declick;
    QuarterBand aa;
    double lastDeclick = 200.0, lastPreHp = 44.486, lastFbHp = 150.0, lastPostHp = 24.167;
    double phase = 0.0, subPhase = 0.0, lfoPhase = 0.0, vibPhase = 0.0;
    double pitch = 48.0, targetPitch = 48.0;
    double amp = 0.0, ampSmooth = 0.0, mainEnv = 0.0, rc1 = 0.0, rc2 = 0.0, accentGain = 0.0;
    double currentDecayMs = 1000.0, relMs = 1.0;
    bool noteOn = false, idle = true, ampAttack = false, sliding = false, accentNow = false;
    int heldCount = 0;
    unsigned noiseSeed = 22222u;
};

} // namespace grv::synth::acid303
