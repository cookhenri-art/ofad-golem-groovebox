/*
    Groovebox — OFAD — AGPL-3.0-or-later

    « Piano de concert » (3 déc. 2026) — modélisation physique d'un piano à queue (principe repris,
    ni nom, ni son d'origine, aucun échantillon) :
      - cordes : guides d'onde raides (dispersion par allpass : partiels inharmoniques fₖ = k f₀ √(1 + B k²),
        B réglé note par note du grave au suraigu), pertes qui amortissent plus vite les aigus ;
      - une, deux ou trois cordes par note (grave, ténor, médium-aigu), légèrement désaccordées entre elles
        et couplées au chevalet : battements, double décroissance (son « prompt » puis « aftersound ») ;
      - marteau en feutre NON LINÉAIRE calculé à chaque coup (masse, raideur F = K δᵖ, vitesse du coup
        contre l'impédance de la corde) : plus on frappe fort, plus le contact est court et le son riche ;
        frappé au huitième de la corde (peigne de position) ;
      - table d'harmonie : résonateur dense (réseau de 8 lignes à retard) sur le son des cordes, rayonnement
        du grave et du médium ; bruit de mécanique (choc du marteau, retombée de la touche) ;
      - étouffoirs au relâchement (sauf les deux dernières octaves, sans étouffoir), accord étiré, sourdine
        (una corda), dureté des feutres, couvercle (brillance), largeur stéréo (vue du pianiste).
    Sources : J. O. Smith & S. Van Duyne (ICMC 1995) ; B. Bank, S. Zambon, F. Fontana (IEEE TASLP 2010) ;
    A. Chaigne & A. Askenfelt (JASA 1994, marteau et cordes) ; H. Fletcher (JASA 1964, inharmonicité).
*/

#pragma once

#include "../synth/SynthBase.h"
#include "../synth/Physical.h"

namespace grv::instruments
{

using namespace grv::engine;
using namespace grv::synth;

namespace piano
{
    enum Slot { level = 0, dyn, hardness, lid, body, unison, inharm, sustainT, release, noise, stretch, softPedal, tune, width, numSlots };

    inline const ModuleDesc& desc()
    {
        static const ModuleDesc d = []
        {
            ModuleDesc m;
            m.type = "piano";
            m.name = "Piano de concert";
            m.family = "Claviers";
            m.principle = "Mod\xC3\xA9lisation physique d'un piano \xC3\xA0 queue : cordes raides \xC3\xA0 guide d'onde (1 \xC3\xA0 3 par note, coupl\xC3\xA9" "es), marteau en feutre non lin\xC3\xA9" "aire, table d'harmonie, \xC3\xA9touffoirs";
            m.params = {
                P ("level", "Niveau", "dB", -24, 6, 2.5f),    // 4 déc. : +2 dB (joué note à note ; crête sous 0 dB)
                P ("dyn", "Dynamique", "%", 0, 100, 65),
                P ("hardness", "Feutres", "%", 0, 100, 50),
                P ("lid", "Couvercle", "%", 0, 100, 60),
                P ("body", "Table d'harmonie", "%", 0, 100, 45),
                P ("unison", "Unisson", "ct", 0, 6, 1.2f),
                P ("inharm", "Raideur des cordes", "%", 0, 200, 100),
                P ("sustain", "R\xC3\xA9sonance", "%", 0, 100, 55),
                P ("release", "\xC3\x89touffoirs", "ms", 40, 2000, 260, 0.4f),
                P ("noise", "M\xC3\xA9" "canique", "%", 0, 100, 30),
                P ("stretch", "Accord \xC3\xA9tir\xC3\xA9", "%", 0, 100, 50),
                C ("soft", "Sourdine", { "Non", "Oui" }, 0),
                P ("tune", "Accord", "dt", -12, 12, 0),
                P ("width", "Largeur", "%", 0, 100, 60),
            };
            m.sections = {
                { "strings", "Cordes et marteaux", "osc", { "hardness", "dyn", "unison", "inharm", "sustain", "stretch", "tune" }, "osc" },
                { "body", "Table et m\xC3\xA9" "canique", "filter", { "body", "lid", "noise", "release", "soft", "width", "level" }, "global" },
            };
            m.presets = {
                { "Piano de concert", { { "level", 3.5 } }, "Piano" },
                { "Piano brillant (pop)", { { "hardness", 72 }, { "lid", 85 }, { "body", 35 }, { "level", 3.5 } }, "Piano" },
                { "Piano doux (ballade)", { { "hardness", 28 }, { "lid", 40 }, { "dyn", 55 }, { "body", 55 }, { "level", 3 } }, "Piano" },
                { "Piano intime (sourdine)", { { "soft", 1 }, { "hardness", 30 }, { "lid", 30 }, { "noise", 45 }, { "level", 5.5 } }, "Piano" },
                { "Piano de jazz", { { "hardness", 55 }, { "lid", 65 }, { "body", 40 }, { "unison", 1.6f }, { "level", 3.5 } }, "Piano" },
                { "Piano de bastringue", { { "unison", 5.5f }, { "hardness", 75 }, { "lid", 80 }, { "stretch", 80 }, { "level", 4 } }, "Piano" },
                { "Piano sombre (film)", { { "hardness", 22 }, { "lid", 25 }, { "body", 60 }, { "sustain", 80 }, { "level", 2.5 } }, "Piano" },
                { "Piano percussif (house)", { { "hardness", 85 }, { "lid", 90 }, { "release", 120 }, { "sustain", 35 }, { "level", 3.5 } }, "Piano" },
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

class PianoVoice
{
public:
    static constexpr int maxStrings = 3, maxPulse = 2048;

    void prepare (double s) { sr = s; reset(); }
    void reset() noexcept { for (auto& st : strings) st.clear(); active = false; gate = false; pending = false; pulseLen = 0; pulsePos = 0; knock = 0.0; relNoise = 0.0; }
    void setSpread (int, int) noexcept {}
    void start (int n, float v, bool, int) noexcept { restrike = active && n == note && ! pending; note = n; if (v >= 0.0f) vel = v; pending = true; gate = true; active = true; }
    void release() noexcept { gate = false; damp = true; }
    bool isActive() const noexcept { return active; }

    void render (float* L, float* R, int n, const float* p) noexcept
    {
        using namespace piano;
        if (pending) { pending = false; strike (p); }
        if (damp) { damp = false; applyDamper (p); }
        const auto noiseAmt = p[piano::noise] / 100.0;
        const auto pan = std::clamp ((note - 64.0) / 44.0, -1.0, 1.0) * p[width] / 100.0 * 0.85;
        const auto gl = std::sqrt (0.5 * (1.0 - pan)), gr = std::sqrt (0.5 * (1.0 + pan));
        double e = 0.0;
        for (int i = 0; i < n; ++i)
        {
            const double in = pulsePos < pulseLen ? (double) pulse[(size_t) pulsePos++] : 0.0;
            if (dampLeft > 0)
            {
                --dampLeft;
                const double kd = 1.0 / (0.012 * sr);
                for (int s = 0; s < nStr; ++s) { auto& g = strings[(size_t) s].loss.g; g += (gTgt[(size_t) s] - g) * kd; if (dampLeft == 0) g = gTgt[(size_t) s]; }
            }
            // couplage au chevalet : chaque corde reçoit un peu du mouvement des autres (échange d'énergie)
            double sum = 0.0;
            for (int s = 0; s < nStr; ++s) sum += last[(size_t) s];
            double out = 0.0;
            for (int s = 0; s < nStr; ++s)
            {
                const auto y = strings[(size_t) s].tick (in * strGain[(size_t) s] - couple * (sum - last[(size_t) s]));
                last[(size_t) s] = y;
                out += y;
            }
            out *= voiceGain;
            if (knock > 1.0e-6) { knockLp += (nz.next() - knockLp) * knockCoef; out += knockLp * knock * noiseAmt; knock *= knockDecay; }
            if (relNoise > 1.0e-6) { relLp += (nz.next() - relLp) * 0.02; out += relLp * relNoise * noiseAmt; relNoise *= 0.997; }
            L[i] += (float) (out * gl);
            R[i] += (float) (out * gr);
            e += out * out;
        }
        if (! gate && pulsePos >= pulseLen && e / std::max (1, n) < 1.0e-13 && knock < 1.0e-6 && relNoise < 1.0e-6) active = false;
    }

private:
    /** Courbes du piano (interpolation logarithmique de A0 = 21 à C8 = 108). */
    static double lerpNote (int nn, double a, double b) noexcept { return a + (b - a) * std::clamp ((nn - 21) / 87.0, 0.0, 1.0); }

    void strike (const float* p) noexcept
    {
        using namespace piano;
        dampLeft = 0;
        const auto v = std::clamp ((double) vel, 0.0, 1.0);
        nStr = note < 31 ? 1 : note < 46 ? 2 : 3;
        const bool soft = p[softPedal] > 0.5f;
        // accord étiré (courbe de Railsback, environ ±20 cents aux extrémités)
        const auto st = (note - 64.0) / 44.0;
        const auto stretchCt = p[stretch] / 50.0 * (st >= 0.0 ? 22.0 * st * st * st : 18.0 * st * st * st);
        const auto f0 = 440.0 * std::pow (2.0, (note + p[tune] - 69.0) / 12.0 + stretchCt / 1200.0);
        // inharmonicité : minimum vers le ténor, forte dans le suraigu
        const auto logB = note <= 45 ? -3.45 - 0.5 * (note - 21) / 24.0 : -3.95 + 2.05 * (note - 45) / 63.0;
        const auto B = std::pow (10.0, logB) * p[inharm] / 100.0;
        // tenue au fondamental et aux aigus
        const auto res = 0.45 + 1.1 * p[sustainT] / 100.0;
        const auto t60 = std::clamp (26.0 * std::pow (2.0, -(note - 21) / 21.0), 0.7, 30.0) * res;
        const auto t60h = std::clamp (t60 * 0.10, 0.08, 2.4);
        const int stages = note > 96 ? 1 : note > 84 ? 2 : 4;
        const auto uni = p[unison];
        const double detCt[maxStrings] { 0.0, nStr == 2 ? uni * 0.6 : uni, -uni * 0.85 };
        const double decK[maxStrings] { 1.0, 0.86, 1.12 };
        // 4 déc. 2026 (Henrico : craquement en jeu) : une note rejouée pendant qu'elle sonne frappe des cordes qui vibrent
        // encore (comme un vrai piano) — elles ne sont plus vidées d'un coup (le son tombait à zéro : clic)
        if (restrike)
            for (int s = 0; s < nStr; ++s) { strings[(size_t) s].loss.g = loss0[(size_t) s]; gTgt[(size_t) s] = loss0[(size_t) s]; }
        else
        for (int s = 0; s < nStr; ++s)
        {
            strings[(size_t) s].clear();
            const auto fs = f0 * std::pow (2.0, (detCt[s] + jitter (s) * 0.25 * uni) / 1200.0);
            strings[(size_t) s].tune (fs, B, t60 * decK[s], t60h * decK[s], sr, stages);
            last[(size_t) s] = 0.0;
            loss0[(size_t) s] = strings[(size_t) s].loss.g;
            gTgt[(size_t) s] = loss0[(size_t) s];
            strGain[(size_t) s] = soft && s == nStr - 1 && nStr > 1 ? 0.25 : 1.0; // sourdine : une corde frappée moins
        }
        couple = nStr > 1 ? 0.0006 : 0.0;
        // marteau : masse, raideur et exposant selon la note ; vitesse selon la vélocité
        const auto hard = p[hardness] / 100.0;
        const auto mass = 0.0110 * std::pow (0.0026 / 0.0110, std::pow (std::clamp ((note - 21) / 87.0, 0.0, 1.0), 1.3));
        const auto K = std::pow (10.0, lerpNote (note, 8.4, 9.0) + 4.2 * std::pow (std::clamp ((note - 21) / 87.0, 0.0, 1.0), 2.2)) * std::pow (3.2, (hard - 0.5) * 2.0) * (soft ? 0.45 : 1.0);
        const auto pexp = lerpNote (note, 2.3, 2.8);
        const auto Z = std::pow (10.0, lerpNote (note, 1.2, 0.25));            // impédance d'une corde (kg/s) : √(T μ)
        const auto dynAmt = p[dyn] / 100.0;
        const auto v0 = 0.25 + 4.75 * std::pow (std::max (0.01, v), 0.8 + 0.9 * dynAmt);
        // contact simulé contre une corde complète (×4) : deux tronçons à guide d'onde de part et d'autre du point
        // de frappe, réflexions retournées au sillet et au chevalet ; le marteau reçoit les ondes qui reviennent
        // (rejeté plus vite dans l'aigu, force « ondulée » au rythme de la corde, qui excite bien le fondamental)
        const auto P = sr / f0;
        const auto beta = 1.0 / 8.3;
        const int os = 4;
        const auto M = P * 0.5 * os;                                          // aller simple en sous-échantillons
        const int n1 = std::clamp ((int) std::lround (beta * M), 1, scratchLen - 1);
        const int n2 = std::clamp ((int) std::lround ((1.0 - beta) * M), 1, scratchLen - 1);
        std::fill (rA.begin(), rA.begin() + n1, 0.0f); std::fill (lA.begin(), lA.begin() + n1, 0.0f);
        std::fill (rB.begin(), rB.begin() + n2, 0.0f); std::fill (lB.begin(), lB.begin() + n2, 0.0f);
        int iA = 0, iB = 0;
        const auto dt = 1.0 / (sr * os);
        const auto halfY = 1.0 / (2.0 * Z * (double) nStr);                  // vitesse émise de chaque côté par la force
        double xh = 0.0, vh = v0, ys = 0.0, F = 0.0, acc = 0.0;
        int len = 0;
        bool started = false;
        for (int k = 0; k < maxPulse * os && len < maxPulse - 1; ++k)
        {
            // ondes qui arrivent au point de frappe (sorties des lignes)
            const double fromNut = rA[(size_t) iA], fromBridge = lB[(size_t) iB];
            const double vs = fromNut + fromBridge + 2.0 * F * halfY;          // vitesse de la corde au contact
            ys += vs * dt;
            const auto delta = xh - ys;
            F = delta > 0.0 ? K * std::pow (delta, pexp) : 0.0;
            if (F > 0.0) started = true; else if (started && delta < -1.0e-9) break;
            vh -= F / mass * dt;
            xh += vh * dt;
            // ondes qui repartent : vers le chevalet, vers le sillet ; réflexions retournées aux deux bouts
            const double toBridge = fromNut + F * halfY, toNut = fromBridge + F * halfY;
            const double reflNut = -lA[(size_t) iA], reflBridge = -rB[(size_t) iB];
            lA[(size_t) iA] = (float) toNut;  rA[(size_t) iA] = (float) reflNut;   // (lecture faite, on réécrit les cases)
            rB[(size_t) iB] = (float) toBridge; lB[(size_t) iB] = (float) reflBridge;
            iA = (iA + 1) % n1; iB = (iB + 1) % n2;
            acc += F * halfY;
            if (k % os == os - 1) { force[(size_t) len++] = acc / os; acc = 0.0; } // vitesse injectée dans la corde
        }
        // aigu : la corde courte rejette le marteau en moins d'une milliseconde (≈ 0,35 ms au contre-ut) ; le calcul
        // ci-dessus, qui ne voit qu'une corde idéale, le garde trop longtemps : on resserre l'impulsion dans le temps
        // (même quantité de mouvement) pour retrouver la bonne brillance et la tenue du fondamental
        {
            const auto tMax = sr * 0.001 * 2.2 * std::pow (0.12 / 2.2, std::clamp ((note - 64) / 44.0, 0.0, 1.0)) * (1.15 - 0.3 * v);
            if (len > tMax && len > 4)
            {
                const auto nl = std::max (3, (int) tMax);
                std::array<double, maxPulse> tmp {};
                for (int k = 0; k < nl; ++k)
                {
                    const auto pos = (double) k * (len - 1) / (nl - 1);
                    const int i0 = (int) pos; const auto fr = pos - i0;
                    tmp[(size_t) k] = (force[(size_t) i0] + (i0 + 1 < len ? (force[(size_t) (i0 + 1)] - force[(size_t) i0]) * fr : 0.0)) * (double) len / nl;
                }
                for (int k = 0; k < nl; ++k) force[(size_t) k] = tmp[(size_t) k];
                len = nl;
            }
        }
        // frappé au huitième : peigne de position (l'onde réfléchie près du sillet revient retournée)
        const auto D = std::clamp ((int) std::lround (P * 2.0 / 8.3), 1, maxPulse / 2);
        pulseLen = std::min (maxPulse, len + D);
        for (int k = 0; k < pulseLen; ++k)
            pulse[(size_t) k] = (float) ((k < len ? force[(size_t) k] : 0.0) - (k >= D && k - D < len ? force[(size_t) (k - D)] : 0.0));
        pulsePos = 0;
        // niveau : le grave a plus d'énergie ; on égalise l'ensemble (oreille et table d'harmonie)
        // la force au chevalet vaut 2 Z × vitesse : le grave (corde lourde) pousse plus la table
        voiceGain = 0.16 * 0.10 * Z / 1.4 * std::pow (f0 / 261.6, -0.05) * levelFix (note);   // calé : une note mf ≈ −24 dB eff.
        // choc du marteau et de la touche (bruit court, grave)
        knock = 0.004 * v0 * v0 / 25.0 * 6.0;
        knockCoef = 1.0 - std::exp (-phys::twoPi * 900.0 / sr);
        knockDecay = std::exp (-1.0 / (0.006 * sr));
        knockLp = 0.0;
    }

    void applyDamper (const float* p) noexcept
    {
        if (note >= 89) return; // pas d'étouffoir dans le suraigu
        const auto t = std::max (0.03, p[piano::release] * 0.001) * std::clamp (std::pow (2.0, -(note - 50.0) / 24.0), 0.5, 2.5);
        // 4 déc. 2026 (Henrico : « un tout petit craquement en jouant ») : l'étouffoir se pose en 12 ms au lieu d'un
        // échantillon (le saut de perte dans la boucle faisait un petit clic au relâchement)
        for (int s = 0; s < nStr; ++s)
            gTgt[(size_t) s] = std::min (loss0[(size_t) s], std::pow (10.0, -3.0 / (t * strings[(size_t) s].hz)));
        dampLeft = (int) (0.06 * sr);
        relNoise = 0.0015 * (0.5 + vel);
    }

    /** Égalisation fine du clavier (mesurée sur des rendus à vélocité 0,7). */
    static double levelFix (int nn) noexcept
    {
        static constexpr double pts[][2] { { 21, 1.0 }, { 45, 1.0 }, { 64, 1.0 }, { 88, 1.0 }, { 108, 1.0 } };
        for (int i = 0; i < 4; ++i)
            if (nn <= pts[i + 1][0]) { const auto t = (nn - pts[i][0]) / (pts[i + 1][0] - pts[i][0]); return pts[i][1] + (pts[i + 1][1] - pts[i][1]) * std::clamp (t, 0.0, 1.0); }
        return 1.0;
    }

    double jitter (int s) const noexcept
    {
        std::uint32_t h = (std::uint32_t) (note * 2654435761u) ^ (std::uint32_t) (s * 40503u);
        h ^= h >> 13; h *= 0x5bd1e995u; h ^= h >> 15;
        return (double) (h & 0xffff) / 32768.0 - 1.0;
    }

    double sr = 48000.0, couple = 0.0, voiceGain = 0.5, knock = 0.0, knockLp = 0.0, knockCoef = 0.1, knockDecay = 0.99, relNoise = 0.0, relLp = 0.0;
    std::array<phys::WaveString<4096, 4>, maxStrings> strings {};
    std::array<double, maxStrings> last {}, loss0 {}, strGain {};
    std::array<float, maxPulse> pulse {};
    static constexpr int scratchLen = 4096;
    std::array<float, scratchLen> rA {}, lA {}, rB {}, lB {};   // corde du calcul du contact (×4)
    std::array<double, maxPulse> force {};
    phys::Noise nz;
    int note = 60, nStr = 3, pulseLen = 0, pulsePos = 0;
    float vel = 0.7f;
    bool active = false, gate = false, pending = false, damp = false;
    bool restrike = false;
    int dampLeft = 0;                          // 4 déc. 2026 : étouffoir en cours de pose (échantillons)
    std::array<double, 3> gTgt {};
};

class PianoSynth final : public SynthBase<PianoVoice, 24>
{
public:
    const ModuleDesc& desc() const noexcept override { return piano::desc(); }
    void prepare (double s, int b) override { SynthBase::prepare (s, b); board.prepare (s); board.setDecay (1.1, 0.18); ready = false; }
protected:
    void configure (const float*) noexcept override { setMode (false, false, 24); }
    void postProcess (float* L, float* R, int n, const float* p) noexcept override
    {
        using namespace piano;
        // 4 déc. 2026 (Henrico : « ça craque quand on touche le couvercle en jouant ») : couvercle, table et volume
        // glissent vers leur nouvelle valeur (couvercle recalculé tous les 16 échantillons) au lieu de sauter par bloc
        if (! ready)
        {
            for (auto* f : { &hpL, &hpR }) f->highpass (32.0, 0.7, sr);
            for (auto* f : { &presL, &presR }) f->peak (180.0, 0.8, 2.0, sr); // rondeur de la caisse
            curLid = p[lid]; curWet = p[body] / 100.0 * 0.9; curOut = dbToGain (p[level]);
            for (auto* f : { &lidL, &lidR }) f->highShelf (3500.0, (curLid - 60.0) / 40.0 * 6.0, sr);
            ready = true;
        }
        const double tLid = p[lid], tWet = p[body] / 100.0 * 0.9, tOut = dbToGain (p[level]);
        const double k = 1.0 - std::exp (-1.0 / (0.02 * sr)); // environ 20 ms
        for (int i = 0; i < n; ++i)
        {
            if ((i & 15) == 0 && std::abs (tLid - curLid) > 1.0e-3)
            {
                curLid += (tLid - curLid) * std::min (1.0, 16.0 * k);
                if (std::abs (tLid - curLid) < 0.01) curLid = tLid;
                for (auto* f : { &lidL, &lidR }) f->highShelf (3500.0, (curLid - 60.0) / 40.0 * 6.0, sr);
            }
            curWet += (tWet - curWet) * k; curOut += (tOut - curOut) * k;
            double bl, br;
            board.process (L[i], R[i], bl, br);
            double l = L[i] + curWet * bl, r = R[i] + curWet * br;
            l = lidL.process (presL.process (hpL.process (l))); r = lidR.process (presR.process (hpR.process (r)));
            L[i] = (float) (l * curOut);
            R[i] = (float) (r * curOut);
        }
    }
private:
    phys::Soundboard board;
    phys::Biquad hpL, hpR, lidL, lidR, presL, presR;
    double curLid = 60.0, curWet = 0.0, curOut = 1.0;
    bool ready = false;
};

} // namespace grv::instruments
