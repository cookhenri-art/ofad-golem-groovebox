/*
    Groovebox — OFAD — AGPL-3.0-or-later

    Briques de modélisation physique (3 déc. 2026) : résonateur modal, ligne à retard fractionnaire
    (allpass de Thiran du 1er ordre), filtre de dispersion (cordes raides), filtre de pertes d'une corde,
    corde à guide d'onde complète (deux sens de propagation, excitation à une position, pertes et
    raideur réglées par note), bruit. Rien n'est alloué dans le rendu : les lignes ont une taille fixe.

    Sources : J. O. Smith, « Physical Audio Signal Processing » (CCRMA, guides d'onde, Thiran, dispersion) ;
    Bank, Zambon, Fontana, « A Modal-Based Real-Time Piano Synthesizer » (IEEE TASLP 2010) ;
    Välimäki et al., « Physical modeling of plucked string instruments » ; Falaize & Hélie, « Passive
    simulation of the nonlinear port-Hamiltonian modeling of a Rhodes piano » (JSV 2016).
*/

#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>

namespace grv::synth::phys
{

constexpr double twoPi = 6.283185307179586;

/** Résonateur à deux pôles (forme couplée, stable et sans dérive) : un mode de vibration. */
struct Mode
{
    double c = 1.0, s = 0.0, r = 0.0, x = 0.0, y = 0.0;
    /** fréquence (Hz), durée de décroissance à -60 dB (s). */
    void set (double hz, double t60, double sr) noexcept
    {
        const auto w = twoPi * std::min (hz, 0.49 * sr) / sr;
        c = std::cos (w); s = std::sin (w);
        r = t60 > 0.0 ? std::pow (10.0, -3.0 / (t60 * sr)) : 0.0;
    }
    void setDecay (double t60, double sr) noexcept { r = t60 > 0.0 ? std::pow (10.0, -3.0 / (t60 * sr)) : 0.0; }
    /** Coup (déplacement initial et vitesse) : x = amplitude ; y = phase en quadrature. */
    void kick (double a) noexcept { y += a; }
    double tick() noexcept
    {
        const auto nx = r * (c * x - s * y);
        const auto ny = r * (s * x + c * y);
        x = nx; y = ny;
        return x;
    }
    double tick (double in) noexcept { y += in; return tick(); }
    void clear() noexcept { x = y = 0.0; }
    double energy() const noexcept { return x * x + y * y; }
};

/** Biquad passe-bande résonant (corps, table d'harmonie) : sortie normalisée en crête. */
struct Reso
{
    double b0 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0;
    void set (double hz, double q, double sr) noexcept
    {
        const auto w = twoPi * std::min (hz, 0.45 * sr) / sr;
        const auto alpha = std::sin (w) / (2.0 * std::max (0.3, q));
        const auto a0 = 1.0 + alpha;
        b0 = alpha / a0; a1 = -2.0 * std::cos (w) / a0; a2 = (1.0 - alpha) / a0;
    }
    double process (double x) noexcept
    {
        const auto y = b0 * x + z1;   // b1 = 0, b2 = -b0
        z1 = -a1 * y + z2;
        z2 = -b0 * x - a2 * y;
        return y;
    }
    void clear() noexcept { z1 = z2 = 0; }
};

/** Biquad général (égaliseur, plateaux), forme transposée II. */
struct Biquad
{
    double b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0;
    double process (double x) noexcept
    {
        const auto y = b0 * x + z1;
        z1 = b1 * x - a1 * y + z2;
        z2 = b2 * x - a2 * y;
        return y;
    }
    void clear() noexcept { z1 = z2 = 0; }
    void lowShelf (double hz, double db, double sr) noexcept { shelf (hz, db, sr, true); }
    void highShelf (double hz, double db, double sr) noexcept { shelf (hz, db, sr, false); }
    void peak (double hz, double q, double db, double sr) noexcept
    {
        const auto A = std::pow (10.0, db / 40.0), w = twoPi * std::min (hz, 0.45 * sr) / sr;
        const auto al = std::sin (w) / (2.0 * q), cw = std::cos (w);
        const auto a0 = 1 + al / A;
        b0 = (1 + al * A) / a0; b1 = -2 * cw / a0; b2 = (1 - al * A) / a0; a1 = -2 * cw / a0; a2 = (1 - al / A) / a0;
    }
    void lowpass (double hz, double q, double sr) noexcept
    {
        const auto w = twoPi * std::min (hz, 0.45 * sr) / sr, al = std::sin (w) / (2.0 * q), cw = std::cos (w), a0 = 1 + al;
        b0 = (1 - cw) * 0.5 / a0; b1 = (1 - cw) / a0; b2 = b0; a1 = -2 * cw / a0; a2 = (1 - al) / a0;
    }
    void highpass (double hz, double q, double sr) noexcept
    {
        const auto w = twoPi * std::min (hz, 0.45 * sr) / sr, al = std::sin (w) / (2.0 * q), cw = std::cos (w), a0 = 1 + al;
        b0 = (1 + cw) * 0.5 / a0; b1 = -(1 + cw) / a0; b2 = b0; a1 = -2 * cw / a0; a2 = (1 - al) / a0;
    }
private:
    void shelf (double hz, double db, double sr, bool low) noexcept
    {
        const auto A = std::pow (10.0, db / 40.0), w = twoPi * std::min (hz, 0.45 * sr) / sr;
        const auto cw = std::cos (w), sw = std::sin (w), al = sw / 2.0 * std::sqrt (2.0), sa = 2.0 * std::sqrt (A) * al;
        if (low)
        {
            const auto a0 = (A + 1) + (A - 1) * cw + sa;
            b0 = A * ((A + 1) - (A - 1) * cw + sa) / a0; b1 = 2 * A * ((A - 1) - (A + 1) * cw) / a0; b2 = A * ((A + 1) - (A - 1) * cw - sa) / a0;
            a1 = -2 * ((A - 1) + (A + 1) * cw) / a0; a2 = ((A + 1) + (A - 1) * cw - sa) / a0;
        }
        else
        {
            const auto a0 = (A + 1) - (A - 1) * cw + sa;
            b0 = A * ((A + 1) + (A - 1) * cw + sa) / a0; b1 = -2 * A * ((A - 1) + (A + 1) * cw) / a0; b2 = A * ((A + 1) + (A - 1) * cw - sa) / a0;
            a1 = 2 * ((A - 1) - (A + 1) * cw) / a0; a2 = ((A + 1) - (A - 1) * cw - sa) / a0;
        }
    }
};

/** Bruit blanc reproductible (−1..1). */
struct Noise
{
    std::uint32_t s = 0x12345u;
    double next() noexcept { s = s * 1664525u + 1013904223u; return (double) (s >> 8) / 8388608.0 - 1.0; }
};

/** Allpass du 1er ordre : H = (a + z⁻¹) / (1 + a z⁻¹). */
struct Allpass1
{
    double a = 0.0, x1 = 0.0, y1 = 0.0;
    double process (double x) noexcept { const auto y = a * x + x1 - a * y1; x1 = x; y1 = y; return y; }
    void clear() noexcept { x1 = y1 = 0.0; }
    /** retard de phase (échantillons) à la pulsation w (rad/éch.). */
    static double phaseDelay (double a, double w) noexcept
    {
        // arg H = -w + 2 atan( a sin w / (1 + a cos w) ) … écrit sous forme numérique
        const auto re = (a + std::cos (w)) * (1.0 + a * std::cos (w)) + std::sin (w) * a * std::sin (w);
        const auto im = -std::sin (w) * (1.0 + a * std::cos (w)) + (a + std::cos (w)) * a * std::sin (w);
        return -std::atan2 (im, re) / std::max (1.0e-9, w);
    }
};

/** Filtre de pertes d'une corde : gain g par passage, pente b (0 = plat, → 1 = aigus amortis). */
struct LossFilter
{
    double g = 0.999, b = 0.1, y1 = 0.0;
    double process (double x) noexcept { y1 = g * (1.0 - b) * x + b * y1; return y1; }
    void clear() noexcept { y1 = 0.0; }
    static double phaseDelay (double b, double w) noexcept { return std::atan2 (b * std::sin (w), 1.0 - b * std::cos (w)) / std::max (1.0e-9, w); }
    static double magnitude (double g, double b, double w) noexcept { return g * (1.0 - b) / std::sqrt (1.0 - 2.0 * b * std::cos (w) + b * b); }
};

/**
    Corde à guide d'onde (boucle simple équivalente, « Karplus-Strong étendu » réglé comme un guide d'onde) :
    ligne de N échantillons + allpass fractionnaire (Thiran 1er ordre) + D allpass de dispersion + pertes.
    La position d'excitation se fait par l'excitation elle-même (filtre en peigne appliqué au coup).
*/
template <int MaxLen = 4096, int MaxDisp = 6>
struct WaveString
{
    std::array<float, MaxLen> buf {};
    int w = 0, len = 100, nDisp = 0;
    Allpass1 frac;
    std::array<Allpass1, MaxDisp> disp;
    LossFilter loss;
    double hz = 110.0;
    struct DispMemo { double f0 = 1.0, B = -1.0, b = -1.0, a = 0.0; int nd = -1; };
    std::array<DispMemo, 128> memo {};           // 4 déc. 2026 : coefficient de dispersion gardé par note

    void clear() noexcept { buf.fill (0.0f); frac.clear(); for (auto& d : disp) d.clear(); loss.clear(); w = 0; }

    /**
        Accorde la corde : f0 (Hz), inharmonicité B (fₖ = k f0 √(1 + B k²)), durée de décroissance T60 à f0 et
        à 5 kHz (s). Calcule le coefficient de dispersion qui place au mieux les 24 premiers partiels.
    */
    void tune (double f0, double B, double t60Low, double t60High, double sr, int dispStages) noexcept
    {
        hz = f0;
        nDisp = std::clamp (dispStages, 0, MaxDisp);
        const auto P = sr / f0;                      // période en échantillons
        // pertes : gain par passage à f0 et pente pour T60 aux aigus
        const auto gLow = std::pow (10.0, -3.0 / (t60Low * f0));
        const auto gHigh = std::pow (10.0, -3.0 / (std::max (0.01, t60High) * f0));
        const auto w0 = twoPi * f0 / sr;
        // fréquence de référence des aigus : 5 kHz, ou plus haut pour les notes très aiguës
        const auto wh = twoPi * std::min (std::max (5000.0, 2.5 * f0), 0.45 * sr) / sr;
        // |H(wh)| / |H(w0)| = gHigh / gLow
        const auto r = std::clamp (gHigh / gLow, 0.02, 1.0);
        auto rel = [&] (double m) { return std::sqrt ((1.0 - 2.0 * m * std::cos (w0) + m * m) / (1.0 - 2.0 * m * std::cos (wh) + m * m)); };
        double b = 0.0;
        { double lo = 0.0, hi = 0.97; for (int it = 0; it < 40; ++it) { const auto m = 0.5 * (lo + hi); (rel (m) > r ? lo : hi) = m; } b = 0.5 * (lo + hi); }
        // le gain est réglé pour que le FONDAMENTAL décroisse en t60Low (|H(w0)| = gLow) ; le gain à 0 Hz ne doit pas
        // dépasser 1 (sinon la boucle s'emballe) : dans l'aigu on adoucit la pente des pertes plutôt que de rogner
        auto gFor = [&] (double m) { return gLow * std::sqrt (1.0 - 2.0 * m * std::cos (w0) + m * m) / (1.0 - m); };
        while (b > 1.0e-4 && gFor (b) > 0.99995) b *= 0.8;
        loss.b = b; loss.g = std::min (0.99995, gFor (b));
        // dispersion : coefficient a (même pour tous les étages) qui accorde les partiels sur la courbe de B
        double a = 0.0;
        // 4 déc. 2026 (Henrico : craquements au départ de l'Orbitorium) : la recherche du coefficient de dispersion coûtait
        // ~0,5 ms par corde, toutes calculées dans le même bloc au départ d'un accord (12 à 15 ms pour 8 notes de piano :
        // le bloc audio débordait). Le résultat est gardé par note : une note rejouée (même accord à quelques cents près)
        // le reprend sans recalcul
        auto& mm = memo[(size_t) std::clamp ((int) std::lround (12.0 * std::log2 (f0 / 8.1758)), 0, 127)];
        const bool hit = mm.nd == nDisp && std::abs (f0 / mm.f0 - 1.0) < 0.003 && std::abs (B - mm.B) <= 0.02 * B + 1.0e-12 && std::abs (b - mm.b) < 0.01;
        if (hit) a = mm.a;
        else if (nDisp > 0 && B > 1.0e-7)
        {
            const int K = std::max (2, std::min (14, (int) (0.45 * sr / (f0 * std::sqrt (1.0 + B * 196.0)))));   // 4 déc. : 14 partiels (24 avant), même accord à l'oreille, 3 fois moins de calcul
            auto err = [&] (double aa) {
                // retard total voulu au partiel k : k·P / (fₖ/f0) ; on compare les retards relatifs au fondamental
                const auto d1 = nDisp * Allpass1::phaseDelay (aa, w0);
                double e = 0.0;
                for (int k = 2; k <= K; ++k)
                {
                    const auto ratio = k * std::sqrt (1.0 + B * k * k) / std::sqrt (1.0 + B);
                    const auto wk = w0 * ratio;
                    if (wk > 3.0) break;
                    const auto want = P * k / ratio - P;      // écart de retard voulu par rapport au fondamental (négatif)
                    // le filtre de pertes disperse aussi (retard plus court dans l'aigu) : il compte dans l'accord des partiels
                    const auto got = nDisp * Allpass1::phaseDelay (aa, wk) - d1 + LossFilter::phaseDelay (b, wk) - LossFilter::phaseDelay (b, w0);
                    e += (got - want) * (got - want);
                }
                return e;
            };
            double lo = -0.95, hi = 0.0;
            for (int it = 0; it < 32; ++it) { const auto m1 = lo + (hi - lo) / 3.0, m2 = hi - (hi - lo) / 3.0; const bool left = err (m1) < err (m2); (left ? hi : lo) = (left ? m2 : m1); }   // 4 déc. : 32 pas (précision 1e-5), err calculé une fois par point
            a = 0.5 * (lo + hi);
        }
        if (! hit) { mm.f0 = f0; mm.B = B; mm.b = b; mm.nd = nDisp; mm.a = a; }
        for (int i = 0; i < nDisp; ++i) disp[(size_t) i].a = a;
        // longueur : période au fondamental moins les retards des filtres, partie fractionnaire en Thiran
        const auto fixed = nDisp * Allpass1::phaseDelay (a, w0) + LossFilter::phaseDelay (b, w0);
        auto total = std::max (2.0, P * std::sqrt (1.0) - fixed);
        len = std::clamp ((int) std::floor (total - 0.5), 1, MaxLen - 2);
        const auto d = std::clamp (total - (double) len, 0.5, 1.5);   // Thiran 1er ordre : bon de 0,5 à 1,5
        frac.a = (1.0 - d) / (1.0 + d);
    }

    /** Ajoute une excitation (force ou vitesse) à l'entrée de la boucle. */
    double tick (double in) noexcept
    {
        int rd = w - len; if (rd < 0) rd += MaxLen;
        double y = buf[(size_t) rd];
        y = frac.process (y);
        for (int i = 0; i < nDisp; ++i) y = disp[(size_t) i].process (y);
        y = loss.process (y);
        buf[(size_t) w] = (float) (y + in);
        if (++w >= MaxLen) w = 0;
        return y;
    }
    /** Lecture du contenu de la boucle sans avancer (sortie au chevalet). */
};

/** Saturation douce asymétrique (préampli à lampe) : y = tanh(x + biais) − tanh(biais). */
inline double tubeSat (double x, double drive, double bias = 0.15) noexcept
{
    const auto g = 1.0 + drive * 9.0;
    return (std::tanh (g * x + bias) - std::tanh (bias)) / std::tanh (g * 0.5 + bias) * 0.5;
}

/** Résonateur dense (table d'harmonie, caisse) : réseau de 8 lignes à retard (matrice de Householder), pertes plus fortes dans l'aigu. */
class Soundboard
{
public:
    void prepare (double s)
    {
        sr = s;
        static constexpr double ms[8] { 7.9, 10.3, 12.7, 14.9, 17.3, 19.9, 22.1, 25.3 };
        for (int i = 0; i < 8; ++i) len[i] = std::clamp ((int) (ms[i] * 0.001 * sr), 8, maxLen - 1);
        clear();
    }
    void clear() { for (auto& b : buf) b.fill (0.0f); w = 0; for (auto& l : lp) l = 0.0; }
    void setDecay (double t60Low, double t60High)
    {
        for (int i = 0; i < 8; ++i)
        {
            const auto gLo = std::pow (10.0, -3.0 * len[i] / (t60Low * sr));
            const auto gHi = std::pow (10.0, -3.0 * len[i] / (t60High * sr));
            g[i] = gLo; damp[i] = std::clamp (1.0 - gHi / gLo, 0.0, 0.95);
        }
    }
    void process (double inL, double inR, double& outL, double& outR) noexcept
    {
        double x[8];
        for (int i = 0; i < 8; ++i) { int r = w - len[i]; if (r < 0) r += maxLen; x[i] = buf[(size_t) i][(size_t) r]; }
        double s = 0.0; for (double v : x) s += v; s *= 0.25;
        outL = (x[0] + x[2] + x[4] + x[6]) * 0.5; outR = (x[1] + x[3] + x[5] + x[7]) * 0.5;
        for (int i = 0; i < 8; ++i)
        {
            auto y = (x[i] - s) * g[i];
            lp[i] += (y - lp[i]) * (1.0 - damp[i]);
            buf[(size_t) i][(size_t) w] = (float) (lp[i] + ((i & 1) ? inR : inL) * 0.35);
        }
        if (++w >= maxLen) w = 0;
    }
private:
    static constexpr int maxLen = 2048;
    std::array<std::array<float, maxLen>, 8> buf {};
    int len[8] {}, w = 0;
    double g[8] {}, damp[8] {}, lp[8] {}, sr = 48000.0;
};

} // namespace grv::synth::phys
