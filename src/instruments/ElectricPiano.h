/*
    Groovebox — OFAD — AGPL-3.0-or-later

    « Piano électrique » (3 déc. 2026) — modélisation physique des pianos électriques à tiges et à lames
    (principe repris, ni nom, ni façade, ni son d'origine) :
      - TIGES : chaque note est une petite fourche asymétrique (une tige fine frappée, une barre de
        résonance couplée). La tige vibre en modes (fondamental + modes de poutre encastrée à 6,27 et
        17,55 × la fondamentale, qui font la « cloche » de l'attaque et s'éteignent vite) ; la barre
        tient le son longtemps avec un léger battement. Un micro électromagnétique lit le mouvement de la
        tige : sa réponse NON LINÉAIRE (flux en 1 / ((q − d)² + c)) et la dérivée du flux donnent les
        harmoniques, le « grognement » quand on tape fort et le réglage de la tige devant l'aimant.
      - LAMES : une lame d'acier pincée par un marteau, lue par un micro électrostatique (capacité qui
        varie avec l'écart) : son plus nasal, plus court, qui mord dès qu'on appuie.
      - marteau : une force en demi-sinus dont la durée raccourcit quand on frappe plus fort (spectre plus
        riche), dureté réglable ; étouffoir en feutre au relâchement ; bruits de mécanique.
      - préampli à lampe, grave et aigu, trémolo panoramique (tiges) ou de volume (lames).
    Sources : Falaize & Hélie (JSV 2016) ; Shear (UCSB 2011) ; Sønderbo (AAU 2024) ; brevet US 4 040 321.
*/

#pragma once

#include "../synth/SynthBase.h"
#include "../synth/Physical.h"

namespace grv::instruments
{

using namespace grv::engine;
using namespace grv::synth;

namespace epiano
{
    enum Slot { model = 0, level, dyn, hardness, bell, tonebar, pickDist, voicing, decay, release, hamNoise, relNoise, detune, fm, air, tune,
                bass, treble, drive, trem, tremRate, tremSync, chorus, width, click, numSlots };

    inline const ModuleDesc& desc()
    {
        static const ModuleDesc d = []
        {
            ModuleDesc m;
            m.type = "epiano";
            m.name = "Piano \xC3\xA9lectrique";
            m.family = "Claviers";
            m.principle = "Mod\xC3\xA9lisation physique : tiges frapp\xC3\xA9" "es et barres coupl\xC3\xA9" "es lues par un micro \xC3\xA9lectromagn\xC3\xA9tique non lin\xC3\xA9" "aire, ou lames et micro \xC3\xA9lectrostatique ; marteau, \xC3\xA9touffoir, couleur FM, pr\xC3\xA9" "ampli, tr\xC3\xA9molo, chorus";
            m.params = {
                C ("model", "Mod\xC3\xA8le", { "Tiges", "Lames" }, 0),
                P ("level", "Niveau", "dB", -24, 6, -3.5f),
                P ("dyn", "Plage dynamique", "%", 0, 100, 65),
                P ("hardness", "Marteau", "%", 0, 100, 40),
                P ("bell", "M\xC3\xA9tal", "%", 0, 100, 28),
                P ("tonebar", "Barre", "%", 0, 100, 50),
                P ("pickdist", "Distance du micro", "%", 0, 100, 62),
                P ("voicing", "Alignement du micro", "%", 0, 100, 35),
                P ("decay", "Tenue", "%", 0, 100, 55),
                P ("release", "\xC3\x89touffoir", "ms", 20, 2000, 180, 0.4f),
                P ("hamnoise", "Bruit du marteau", "%", 0, 100, 20),
                P ("relnoise", "Bruit de l'\xC3\xA9touffoir", "%", 0, 100, 20),
                P ("detune", "Battement", "ct", 0, 20, 2.0f),
                P ("fm", "Couleur FM", "%", 0, 100, 0),
                P ("air", "Air", "%", 0, 100, 20),
                P ("tune", "Accord", "dt", -12, 12, 0),
                P ("bass", "Grave", "dB", -12, 12, 0),
                P ("treble", "Aigu", "dB", -12, 12, 0),
                P ("drive", "Pr\xC3\xA9" "ampli", "%", 0, 100, 5),
                P ("trem", "Tr\xC3\xA9molo", "%", 0, 100, 0),
                P ("tremrate", "Vitesse", "Hz", 0.1f, 12, 4.5f, 0.5f),
                C ("tremsync", "Synchro", lfoSyncChoices(), 0),
                P ("chorus", "Chorus", "%", 0, 100, 0),
                P ("width", "Largeur", "%", 0, 100, 50),
                P ("click", "Claquement", "%", 0, 100, 30),   // 3 déc. (Henrico) : le petit clic de l'attaque, réglable
            };
            m.sections = {
                { "gen", "G\xC3\xA9n\xC3\xA9rateur", "osc", { "model", "hardness", "bell", "tonebar", "decay", "detune", "tune" }, "osc" },
                { "pickup", "Micro et touche", "filter", { "pickdist", "voicing", "dyn", "click", "release", "hamnoise", "relnoise" }, "filter" },
                { "color", "Couleur", "filter", { "fm", "air", "bass", "treble", "drive" }, "filter" },
                { "fx", "Tr\xC3\xA9molo et chorus", "env", { "trem", "tremrate", "tremsync", "chorus", "width", "level" }, "global" },
            };
            m.presets = {
                { "Tiges classique", { { "level", -3.5 } }, "Tiges" },
                { "Tiges douces (ballade)", { { "hardness", 22 }, { "bell", 18 }, { "pickdist", 70 }, { "dyn", 55 }, { "treble", -2 }, { "air", 30 }, { "level", -3.5 } }, "Tiges" },
                { "Tiges qui grognent", { { "hardness", 65 }, { "pickdist", 22 }, { "voicing", 55 }, { "drive", 35 }, { "bell", 35 }, { "level", -5 } }, "Tiges" },
                { "Tiges cristallines", { { "hardness", 55 }, { "bell", 60 }, { "pickdist", 65 }, { "treble", 3 }, { "air", 45 }, { "voicing", 20 }, { "level", -3.5 } }, "Tiges" },
                { "Tiges en trémolo (valise)", { { "trem", 50 }, { "tremrate", 4.2f }, { "width", 70 }, { "bass", 2 }, { "level", -4.5 } }, "Tiges" },
                { "Tiges trémolo lent", { { "trem", 40 }, { "tremrate", 1.2f }, { "bell", 22 }, { "width", 80 }, { "air", 35 }, { "level", -4 } }, "Tiges" },
                { "Tiges funk", { { "hardness", 70 }, { "pickdist", 30 }, { "decay", 35 }, { "release", 90 }, { "drive", 20 }, { "treble", 3 }, { "level", -4 } }, "Tiges" },
                { "Tiges sombres", { { "hardness", 18 }, { "bell", 12 }, { "treble", -6 }, { "bass", 3 }, { "air", 5 }, { "level", -4 } }, "Tiges" },
                { "Tiges électro-jazz (chorus)", { { "hardness", 35 }, { "bell", 30 }, { "chorus", 45 }, { "air", 35 }, { "trem", 20 }, { "tremrate", 3 }, { "level", -3 } }, "Tiges" },
                { "Tiges aériennes", { { "hardness", 30 }, { "bell", 25 }, { "air", 75 }, { "chorus", 30 }, { "width", 85 }, { "pickdist", 70 }, { "level", -3 } }, "Tiges" },
                { "Piano FM (années 80)", { { "fm", 80 }, { "bell", 20 }, { "pickdist", 75 }, { "chorus", 35 }, { "air", 40 }, { "level", -4 } }, "FM" },
                { "Tiges et FM", { { "fm", 45 }, { "bell", 25 }, { "chorus", 25 }, { "air", 30 } }, "FM" },
                { "Lames classique", { { "model", 1 }, { "pickdist", 45 }, { "drive", 18 }, { "bell", 30 }, { "level", -7 } }, "Lames" },
                { "Lames qui mordent", { { "model", 1 }, { "hardness", 65 }, { "pickdist", 18 }, { "drive", 40 }, { "level", -7 } }, "Lames" },
                { "Lames trémolo", { { "model", 1 }, { "trem", 50 }, { "tremrate", 5.5f }, { "drive", 18 }, { "level", -5 } }, "Lames" },
                { "Lames douces", { { "model", 1 }, { "hardness", 22 }, { "pickdist", 70 }, { "drive", 5 }, { "treble", -2 }, { "level", -7.5 } }, "Lames" },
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

class EpianoVoice
{
public:
    void prepare (double s) { sr = s; reset(); }
    void reset() noexcept { for (auto& m : modes) m.clear(); active = false; gate = false; pending = false; hammerT = 1.0e9; bellT = 1.0e9; lastFlux = 0.0; fluxInit = true; thump = 0.0; relNoise = 0.0; nz.s = 0x9E3779B9u; }
    void setSpread (int, int) noexcept {}
    void start (int n, float v, bool, int) noexcept
    {
        note = n; if (v >= 0.0f) vel = v;
        if (! active) fluxInit = true;
        pending = true; gate = true; active = true;
    }
    void release() noexcept { gate = false; damp = true; }
    bool isActive() const noexcept { return active; }

    void render (float* L, float* R, int n, const float* p) noexcept
    {
        using namespace epiano;
        const bool reed = (int) p[model] == 1;
        if (pending) { pending = false; strike (p, reed); }
        if (damp) { damp = false; applyDamper (p); }
        const auto near = 1.0 - p[pickDist] / 100.0;                           // micro proche = plus de flux et de grognement
        const auto voice = p[voicing] / 100.0;
        const auto A = 0.05 + std::pow (near, 1.5) * (reed ? 0.55 : 0.60);     // amplitude relative à l'écart du micro
        const auto d = reed ? 0.0 : 0.12 + voice * 0.55;                       // tige décalée devant l'aimant
        const auto c = 0.18;
        const auto k = 0.25 + voice * 0.5;                                     // lames : sensibilité de la capacité
        // gain petit signal du micro (normalise le niveau quel que soit le réglage)
        const auto g0 = reed ? k : 2.0 * d / ((d * d + c) * (d * d + c));
        const auto w0 = hzW;
        const auto norm = 1.0 / (std::max (1.0e-3, g0 * A) * std::pow (std::max (1.0e-4, w0), 0.82));
        const auto hamAmt = p[epiano::hamNoise] / 100.0, relAmt = p[epiano::relNoise] / 100.0;
        const auto fmAmt = p[epiano::fm] / 100.0;
        const auto fmW = phys::twoPi * hz / sr;
        const auto pan = std::clamp ((note - 64.0) / 40.0, -1.0, 1.0) * p[width] / 100.0 * 0.6;
        const auto gl = std::sqrt (0.5 * (1.0 - pan)), gr = std::sqrt (0.5 * (1.0 + pan));
        // 3 déc. 2026 (Henrico : « un tic, comme une boucle mal raccordée, sur les premières notes ») : une voix neuve
        // partait d'un flux nul, alors que l'aimant donne un flux au repos — la première dérivée faisait un clic
        if (fluxInit) { lastFlux = reed ? 0.0 : 1.0 / (d * d + c); fluxInit = false; }
        double e = 0.0;
        for (int i = 0; i < n; ++i)
        {
            // marteau : force en demi-sinus pendant le contact
            double f = 0.0;
            if (hammerT < hammerLen)
            {
                f = std::sin (phys::twoPi * 0.5 * hammerT / hammerLen) * hammerGain;
                hammerT += 1.0;
            }
            double x = 0.0;
            double fb = 0.0;
            if (bellT < bellLen) { fb = std::sin (3.14159265 * bellT / bellLen); bellT += 1.0; }
            for (int m = 0; m < nModes; ++m)
                x += part[(size_t) m] * modes[(size_t) m].tick (f * part[(size_t) m] * modeIn[(size_t) m] + (m == 2 ? fb * bellGain2 : m == 3 ? fb * bellGain3 : 0.0));
            // micro : flux non linéaire, sortie = dérivée du flux
            const auto qmax = reed ? 0.55 : d + 0.22;
            const auto q = qmax * std::tanh (A * x / qmax);              // 3 déc. : écart borné en douceur (grésillement des graves forts)
            const auto flux = reed ? q / (1.0 - std::clamp (k * q, -0.85, 0.85)) : 1.0 / ((q - d) * (q - d) + c);
            auto y = (flux - lastFlux) * norm;
            lastFlux = flux;
            // couleur FM : une voix à deux opérateurs (rapport 1:1, indice qui retombe, « tige » à 14:1 au début),
            // dont l'enveloppe suit la vibration de la tige (étouffée avec elle)
            if (fmAmt > 0.001)
            {
                const auto env = std::sqrt (modes[0].energy() + modes[1].energy()) * envNorm;
                fmIdx *= fmIdxDecay; fmTine *= fmTineDecay;
                fmMod += fmW; fmMod14 += fmW * 14.0; fmCar += fmW;
                if (fmCar > phys::twoPi) fmCar -= phys::twoPi;
                if (fmMod > phys::twoPi) fmMod -= phys::twoPi;
                if (fmMod14 > phys::twoPi) fmMod14 -= phys::twoPi;
                const auto fmSig = std::sin (fmCar + fmIdx * std::sin (fmMod) + fmTine * std::sin (fmMod14)) * env * fmLevel;
                y = y * (1.0 - 0.85 * fmAmt) + fmSig * fmAmt;
            }
            // bruits de mécanique (coup de marteau, retombée de la touche)
            if (thump > 1.0e-5) { thumpLp += (nz.next() - thumpLp) * 0.06; y += thumpLp * thump * hamAmt; thump *= thumpDecay; }
            if (relNoise > 1.0e-5) { relLp += (nz.next() - relLp) * 0.03; y += relLp * relNoise * relAmt; relNoise *= 0.9985; }
            L[i] += (float) (y * gl);
            R[i] += (float) (y * gr);
            e += x * x;
        }
        if (! gate && e / std::max (1, n) < 1.0e-12 && hammerT >= hammerLen && bellT >= bellLen && thump < 1.0e-5 && relNoise < 1.0e-5) active = false;
    }

private:
    static constexpr int nModes = 5;

    void strike (const float* p, bool reed) noexcept
    {
        using namespace epiano;
        hz = 440.0 * std::pow (2.0, (note + p[tune] - 69.0) / 12.0);
        const auto w = phys::twoPi * hz / sr;
        hzW = w;
        const auto hard = p[hardness] / 100.0;
        const auto dynAmt = p[dyn] / 100.0;
        const auto v = std::clamp ((double) vel, 0.0, 1.0);
        // contact du marteau : 2,7 ms (doux, piano) → 0,3 ms (dur, fort) ; plus court dans l'aigu
        const auto pitchK = std::clamp (std::pow (2.0, -(note - 60.0) / 36.0), 0.45, 1.8);
        const auto tc = (0.0027 - 0.0015 * hard) * (1.3 - 0.6 * v) * pitchK;   // 3 déc. (Henrico) : attaque moins claquante   // embout en néoprène : contact court
        hammerLen = std::max (6.0, tc * sr);
        hammerT = 0.0;
        // amplitude : la vélocité suit une courbe dont la pente dépend de la dynamique
        const auto amp = std::pow (std::max (0.02, v), 0.6 + 1.6 * dynAmt);
        hammerGain = amp * (phys::twoPi * 0.25) / hammerLen * 2.2;
        // tenue par note (s) : longue dans le grave, courte dans l'aigu
        const auto dec = 0.35 + 1.3 * p[decay] / 100.0;
        const auto t60 = std::clamp ((reed ? 7.0 : 13.0) * std::pow (2.0, -(note - 40.0) / (reed ? 20.0 : 18.0)), 0.6, reed ? 9.0 : 18.0) * dec;
        const auto bellAmt = p[bell] / 100.0;
        const auto bar = p[tonebar] / 100.0;
        const auto det = p[detune] / 1200.0;
        // modes : 0 tige (fondamental), 1 barre couplée (même hauteur, battement), 2 et 3 modes de poutre, 4 « mordant »
        const double ratios[nModes] { 1.0, std::pow (2.0, det), reed ? 5.9 : 6.267, reed ? 15.4 : 17.55, reed ? 2.0 : 3.0 };
        const double t60s[nModes] { t60 * (0.8 + 0.4 * bar), t60 * (0.9 + 1.0 * bar), std::clamp (0.9 * std::pow (2.0, -(note - 48.0) / 24.0), 0.05, 1.2) * (0.6 + 0.6 * dec),
                                    std::clamp (0.25 * std::pow (2.0, -(note - 48.0) / 24.0), 0.02, 0.4), reed ? t60 * 0.5 : t60 * 0.25 };
        // participation au point lu par le micro ; la cloche ressort surtout dans le médium-aigu
        const auto bellPitch = std::clamp (0.4 + (note - 36.0) / 50.0, 0.3, 1.2);
        const double parts[nModes] { 1.0 - 0.45 * bar, 0.1 + 0.4 * bar, 1.0, 1.0, reed ? 0.06 + 0.10 * v : 0.0 };
        for (int m = 0; m < nModes; ++m)
        {
            const auto fm = hz * ratios[m];
            modes[(size_t) m].set (fm, t60s[m], sr);
            part[(size_t) m] = fm < 0.45 * sr ? parts[m] : 0.0;
            // la force en demi-sinus du marteau filtre déjà les modes aigus (contact long = son rond) ;
            // un mode plus aigu bouge moins pour la même force (raideur)
            modeIn[(size_t) m] = m == 2 || m == 3 ? 0.0 : 1.0 / std::sqrt (ratios[m]);
        }
        // la « cloche » : les modes de poutre de la tige reçoivent directement le choc de l'embout (un mode
        // aigu, à peine déplacé, mais lu par la dérivée du flux : environ −24 dB sous la note à mi-force)
        const auto bellKick = amp * (reed ? 0.018 : 0.034) * (bellAmt / 0.45) * bellPitch * (0.4 + 0.55 * v) * (0.6 + 0.5 * hard);
        // 3 déc. 2026 (Henrico : « un petit clic, un craquement sur les notes douces ») : la cloche n'est plus un choc
        // instantané mais une force brève (0,15 à 1 ms selon le Claquement), plus discrète sur les notes douces
        const auto clk = p[click] / 100.0;
        bellLen = std::max (3.0, (0.0010 - 0.00085 * clk) * sr);
        bellT = 0.0;
        bellGain2 = part[2] > 0.0 ? bellKick * (0.35 + 1.3 * clk) * (0.45 + 0.55 * v) * (3.14159265 * 0.5) / bellLen : 0.0;
        bellGain3 = part[3] > 0.0 ? bellKick * 0.22 * v * (0.35 + 1.3 * clk) * (3.14159265 * 0.5) / bellLen : 0.0;
        // l'énergie d'une note rejouée continue (la tige n'est pas arrêtée)
        thump = 0.018 * amp * (0.5 + hard);
        // couche FM : indice selon la vélocité, normalisation de l'enveloppe sur l'amplitude au départ
        fmCar = fmMod = fmMod14 = 0.0;
        fmIdx = 0.6 + 2.4 * v * (0.5 + hard);
        fmTine = (0.4 + 1.6 * bellAmt) * v;
        fmIdxDecay = std::exp (-1.0 / (std::clamp (1.2 * std::pow (2.0, -(note - 60.0) / 24.0), 0.15, 2.5) * sr));
        fmTineDecay = std::exp (-1.0 / (0.03 * sr));
        envNorm = 1.0 / std::max (1.0e-6, amp * 0.55);
        fmLevel = amp * 0.35;
        thumpDecay = std::exp (-1.0 / (0.012 * sr));
        thumpLp = 0.0;
        // pulsation pour la normalisation du micro (ne dépend que de la hauteur)
    }

    void applyDamper (const float* p) noexcept
    {
        const auto t = std::max (0.02, p[epiano::release] * 0.001) * std::clamp (std::pow (2.0, -(note - 60.0) / 30.0), 0.4, 2.0);
        for (int m = 0; m < nModes; ++m) modes[(size_t) m].setDecay (m >= 2 ? t * 0.5 : t, sr);
        relNoise = 0.006 * std::sqrt (std::max (0.05, (double) vel));
    }

    bool fluxInit = true;
    double bellT = 1.0e9, bellLen = 10.0, bellGain2 = 0.0, bellGain3 = 0.0;
    double sr = 48000.0, hz = 440.0, hzW = 0.05, hammerT = 1.0e9, hammerLen = 100.0, hammerGain = 0.0, lastFlux = 0.0;
    double thump = 0.0, thumpDecay = 0.99, thumpLp = 0.0, relNoise = 0.0, relLp = 0.0;
    double fmCar = 0.0, fmMod = 0.0, fmMod14 = 0.0, fmIdx = 0.0, fmTine = 0.0, fmIdxDecay = 0.99, fmTineDecay = 0.99, envNorm = 1.0, fmLevel = 0.0;
    std::array<phys::Mode, nModes> modes {};
    std::array<double, nModes> part {}, modeIn {};
    phys::Noise nz;
    int note = 60;
    float vel = 0.8f;
    bool active = false, gate = false, pending = false, damp = false;
};

class EpianoSynth final : public SynthBase<EpianoVoice, 16>
{
public:
    const ModuleDesc& desc() const noexcept override { return epiano::desc(); }
    void prepare (double s, int b) override { SynthBase::prepare (s, b); chorusFx.prepare (s); eqReady = false; }
protected:
    void configure (const float*) noexcept override { setMode (false, false, 16); }
    const float* adjust (const float* p) noexcept override { return syncRates (p, epiano::numSlots, { { epiano::tremRate, epiano::tremSync } }); }
    void postProcess (float* L, float* R, int n, const float* p) noexcept override
    {
        using namespace epiano;
        if (p[bass] != lastBass || p[treble] != lastTreble || p[air] != lastAir || ! eqReady)
        {
            for (auto* b : { &bassL, &bassR }) b->lowShelf (140.0, p[bass], sr);
            for (auto* t : { &trebL, &trebR }) t->highShelf (2800.0, p[treble], sr);
            for (auto* a : { &airL, &airR }) a->highShelf (9000.0, p[air] / 100.0 * 7.0, sr);
            hpL.highpass (28.0, 0.7, sr); hpR.highpass (28.0, 0.7, sr);
            lastBass = p[bass]; lastTreble = p[treble]; lastAir = p[air]; eqReady = true;
        }
        const auto drv = p[drive] / 100.0;
        const auto out = dbToGain (p[level]) * 0.9;
        const auto depth = p[trem] / 100.0;
        const bool reed = (int) p[model] == 1;
        const auto rate = (double) p[tremRate];
        for (int i = 0; i < n; ++i)
        {
            double l = L[i], r = R[i];
            l = airL.process (trebL.process (bassL.process (l))); r = airR.process (trebR.process (bassR.process (r)));
            if (drv > 0.001) { l = phys::tubeSat (l, drv * 0.5); r = phys::tubeSat (r, drv * 0.5); } // 3 déc. : moitié moins de saturation
            if (depth > 0.0)
            {
                tremPh += rate / sr; if (tremPh >= 1.0) tremPh -= 1.0;
                const auto s = std::sin (phys::twoPi * tremPh);
                if (reed) { const auto g = 1.0 - depth * 0.5 * (1.0 + s); l *= g; r *= g; }
                else { const auto m = 0.5 * (l + r); l = l * (1.0 - depth) + m * depth * (1.0 + s); r = r * (1.0 - depth) + m * depth * (1.0 - s); } // panoramique : le son passe d'un côté à l'autre
            }
            L[i] = (float) (hpL.process (l) * out);
            R[i] = (float) (hpR.process (r) * out);
        }
        // chorus (et un peu d'air en largeur) : lignes à retard modulées, comme les pédales de chorus des claviers
        const auto ch = std::min (1.0, p[chorus] / 100.0 + p[air] / 100.0 * 0.25);
        if (ch > 0.005) chorusFx.process (L, R, n, 0.6 + 0.5 * p[chorus] / 100.0, 1.8 + 1.5 * p[chorus] / 100.0, 7.0, ch * 0.55, 11000.0);
    }
private:
    phys::Biquad bassL, bassR, trebL, trebR, airL, airR, hpL, hpR;
    BbdChorus chorusFx;
    float lastBass = 1.0e9f, lastTreble = 1.0e9f, lastAir = 1.0e9f;
    bool eqReady = false;
    double tremPh = 0.0;
};

} // namespace grv::instruments
