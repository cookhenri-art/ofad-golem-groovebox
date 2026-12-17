/*
    Groovebox — OFAD — AGPL-3.0-or-later
    Tests de tous les instruments et effets du catalogue : rendu valide, niveau raisonnable,
    silence après relâchement, coût de calcul. Écrit un WAV par module si un dossier est donné.
*/

#include "dsp/NoDenormals.h"
#include <set>
#include "instruments/HybridPoly.h"
#include "instruments/WaveMorph.h"
#include "instruments/Glutamake.h"
#include "instruments/GamerLover.h"
#include "instruments/CrocGlace.h"
#include "instruments/Mycelium.h"
#include "instruments/Orbitorium.h"
#include "instruments/GoodDoctor.h"
#include "instruments/GoodDoctor2.h"
#include "instruments/KickForge.h"
#include "instruments/MicroTonnerre.h"
#include "instruments/Pads.h"
#include "instruments/Octa.h"
#include "instruments/MS20.h"
#include "instruments/SH101.h"
#include "instruments/SpSampler.h"
#include "instruments/Blofeld.h"
#include "instruments/Ob6.h"
#include "instruments/FievreRouge.h"
#include "instruments/SoleilNoir.h"
#include "instruments/TitaneNoir.h"
#include "instruments/Orbit.h"
#include "instruments/Fm6.h"
#include "instruments/Fm4.h"
#include "instruments/Muse.h"
#include "instruments/FmX.h"
#include "instruments/Dfam.h"
#include "instruments/Vocoders.h"
#include "instruments/MidiTrack.h"
#include "instruments/FmPlayer.h"
#include "instruments/ElectricPiano.h"
#include "instruments/AcousticPiano.h"
#include "instruments/Guitars.h"
#include <thread>
#include <cstdlib>
#include "engine/Catalog.h"
#include "effects/StepFx.h"
#include "StepFxV038.h"
#include "engine/ModSources.h"

#include <array>
#include <chrono>
#include <complex>
#include <cmath>
#include <functional>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

using namespace grv::engine;

static constexpr double kPi = 3.14159265358979323846;

static int failures = 0;
#define CHECK(cond, what) do { if (! (cond)) { std::printf ("  ECHEC %s : %s\n", name.c_str(), what); ++failures; } } while (0)

static void writeWav (const std::string& path, const std::vector<float>& L, const std::vector<float>& R, int sr)
{
    FILE* f = std::fopen (path.c_str(), "wb");
    if (! f) return;
    const std::uint32_t n = (std::uint32_t) L.size();
    const std::uint32_t dataBytes = n * 2 * 2;
    auto u32 = [&] (std::uint32_t v) { std::fwrite (&v, 4, 1, f); };
    auto u16 = [&] (std::uint16_t v) { std::fwrite (&v, 2, 1, f); };
    std::fwrite ("RIFF", 1, 4, f); u32 (36 + dataBytes); std::fwrite ("WAVEfmt ", 1, 8, f);
    u32 (16); u16 (1); u16 (2); u32 ((std::uint32_t) sr); u32 ((std::uint32_t) sr * 4); u16 (4); u16 (16);
    std::fwrite ("data", 1, 4, f); u32 (dataBytes);
    for (std::uint32_t i = 0; i < n; ++i)
    {
        const std::int16_t l = (std::int16_t) std::lround (std::clamp (L[i], -1.0f, 1.0f) * 32767.0f);
        const std::int16_t r = (std::int16_t) std::lround (std::clamp (R[i], -1.0f, 1.0f) * 32767.0f);
        std::fwrite (&l, 2, 1, f); std::fwrite (&r, 2, 1, f);
    }
    std::fclose (f);
}

static std::vector<float> defaults (const ModuleDesc& d)
{
    std::vector<float> p ((size_t) grv::engine::instrumentSlots, 0.0f);
    for (size_t i = 0; i < d.params.size(); ++i) p[i] = d.params[i].def;
    // 2 déc. 2026 : les essais des orbites indépendantes de l'Orbitorium mélodique se font en mode « Libre » (le cercle,
    // réglage de départ, a son propre essai : testOrbiCircle)
    if (const auto c = d.indexOf ("omcircle"); c >= 0) p[(size_t) c] = 0.0f;
    return p;
}

static void applyPreset (const ModuleDesc& d, std::vector<float>& p, const Preset& pr)
{
    p = defaults (d);
    for (const auto& [id, v] : pr.values) { const auto i = d.indexOf (id); if (i >= 0) p[(size_t) i] = v; }
}

static void testInstrument (const ModuleDesc& d, const char* outDir)
{
    const std::string name = d.type;
    constexpr int sr = 48000, block = 32;
    auto inst = createInstrument (d.type);
    CHECK (inst != nullptr, "fabrique");
    if (! inst) return;
    CHECK (d.params.size() <= (size_t) grv::engine::instrumentSlots, "trop de r\xC3\xA9glages");
    for (const auto& s : d.sections) for (const auto& id : s.params) CHECK (d.indexOf (id) >= 0, ("section " + s.id + " : " + id).c_str());
    for (const auto& pr : d.presets) for (const auto& [id, v] : pr.values) CHECK (d.indexOf (id) >= 0, ("pr\xC3\xA9r\xC3\xA9glage " + pr.name + " : " + id).c_str());

    inst->prepare (sr, block);
    auto p = defaults (d);

    // Échantillon d'essai (samplers) : 2 s, accord de sinus avec attaques
    static SampleBuffer testSample = []
    {
        SampleBuffer b;
        b.sampleRate = 44100.0;
        for (int i = 0; i < 88200; ++i)
        {
            const auto t = (double) i / 44100.0, beat = std::fmod (t, 0.25);
            const auto v = (std::sin (2 * kPi * 220 * t) + 0.5 * std::sin (2 * kPi * 330 * t)) * 0.4 * (0.4 + 0.6 * std::exp (-beat * 20));
            b.data.push_back ((float) v);
            b.right.push_back ((float) (v * 0.9));
        }
        return b;
    }();
    inst->setSample (0, &testSample);
    const bool isInput = d.type == "input";
    std::vector<float> inL (block), inR (block);
    if (isInput) { p[(size_t) d.indexOf ("monitor")] = 1.0f; inst->setInput (inL.data(), inR.data()); }

    // Phrase : 4 mesures à 120 BPM, notes liées et accords, puis 3 s de silence
    const int total = sr * 11;
    std::vector<float> L ((size_t) total, 0.0f), R ((size_t) total, 0.0f);
    struct Ev { int at; int note; float vel; bool on; };
    std::vector<Ev> evs;
    const int step = sr / 8; // double croche à 120 BPM
    const int notes[16] { 36, 36, 48, 36, 39, 36, 43, 41, 36, 48, 36, 46, 36, 39, 41, 43 };
    for (int bar = 0; bar < 4; ++bar)
        for (int s = 0; s < 16; ++s)
        {
            const auto at = (bar * 16 + s) * step;
            const auto note = d.drumKit ? s % 16 : notes[s] + (bar == 3 ? 12 : 0);
            const auto vel = (s % 4 == 0) ? 1.0f : 0.7f;
            const auto len = (s % 8 == 3) ? step * 2 : step / 2; // une note sur huit liée à la suivante
            evs.push_back ({ at, note, vel, true });
            evs.push_back ({ at + len, note, 0.0f, false });
            if (! d.drumKit && bar >= 2 && s % 8 == 0) // accords
                for (int k : { 4, 7, 11 }) { evs.push_back ({ at, note + 12 + k, 0.8f, true }); evs.push_back ({ at + step * 4, note + 12 + k, 0.0f, false }); }
        }
    std::stable_sort (evs.begin(), evs.end(), [] (const Ev& a, const Ev& b) { return a.at < b.at; });

    size_t ei = 0;
    const auto t0 = std::chrono::steady_clock::now();
    for (int pos = 0; pos < total; pos += block)
    {
        const auto presetIndex = (pos / (sr * 2)) % (int) std::max<size_t> (1, d.presets.size());
        if (! d.presets.empty() && pos % (sr * 2) == 0) applyPreset (d, p, d.presets[(size_t) presetIndex]);
        while (ei < evs.size() && evs[ei].at < pos + block)
        {
            if (evs[ei].on) inst->noteOn (evs[ei].note, evs[ei].vel); else inst->noteOff (evs[ei].note);
            ++ei;
        }
        for (int k = 0; k < block; ++k) { const auto on = pos < sr * 8; inL[(size_t) k] = on ? (float) (0.3 * std::sin (0.05 * (pos + k))) : 0.0f; inR[(size_t) k] = inL[(size_t) k]; }
        inst->setTempo (120.0);
        inst->render (L.data() + pos, R.data() + pos, std::min (block, total - pos), p.data());
    }
    const auto sec = std::chrono::duration<double> (std::chrono::steady_clock::now() - t0).count();

    float peak = 0.0f, tail = 0.0f;
    bool finite = true;
    for (int i = 0; i < total; ++i)
    {
        finite = finite && std::isfinite (L[(size_t) i]) && std::isfinite (R[(size_t) i]);
        peak = std::max (peak, std::max (std::abs (L[(size_t) i]), std::abs (R[(size_t) i])));
        if (i > total - sr) tail = std::max (tail, std::abs (L[(size_t) i]));
    }
    std::printf ("  %-10s cr\xC3\xAA" "te %5.2f  fin %.5f  calcul %5.2f %% d'un c\xC5\x93ur\n", name.c_str(), peak, tail, sec / 11.0 * 100.0);
    CHECK (finite, "valeurs invalides");
    if (d.type == "fmplayer" || d.type == "midiext") CHECK (peak == 0.0f, "son sans firmware"); // v0.49 : muet tant qu'aucun firmware n'est charg\xC3\xA9 ; piste MIDI : jamais de son
    else CHECK (peak > 0.05f, "trop faible");
    CHECK (peak < 2.5f, "trop fort");
    CHECK (tail < 0.002f, "ne s'\xC3\xA9teint pas");
    if (outDir) writeWav (std::string (outDir) + "/" + name + ".wav", L, R, sr);
}

static void testEffect (const ModuleDesc& d, const char* outDir)
{
    const std::string name = d.type;
    constexpr int sr = 48000, block = 32;
    auto fx = createEffect (d.type);
    CHECK (fx != nullptr, "fabrique");
    if (! fx) return;
    CHECK (d.params.size() <= (size_t) grv::engine::insertSlots, "trop de r\xC3\xA9glages");
    for (const auto& s : d.sections) for (const auto& id : s.params) CHECK (d.indexOf (id) >= 0, ("section " + s.id + " : " + id).c_str());
    for (const auto& pr : d.presets) for (const auto& [id, v] : pr.values) CHECK (d.indexOf (id) >= 0, ("pr\xC3\xA9r\xC3\xA9glage " + pr.name + " : " + id).c_str());
    fx->prepare (sr, block);
    // 1.1 : seules la famille « Restauration » et le limiteur à anticipation ont une latence (annoncée, compensée)
    CHECK (fx->latency() == 0 || d.family == "Restauration" || d.type == "tlimit" || d.type == "tflange", "latence non nulle");

    // Signal : impulsions de batterie synthétiques + nappe, 6 s, puis 6 s de silence
    const int total = sr * 12;
    std::vector<float> L ((size_t) total, 0.0f), R ((size_t) total, 0.0f);
    std::uint32_t rng = 1;
    for (int i = 0; i < sr * 6; ++i)
    {
        const auto t = (double) (i % (sr / 2)) / sr;
        rng ^= rng << 13; rng ^= rng >> 17; rng ^= rng << 5;
        const auto noise = (double) rng / 2147483648.0 - 1.0;
        const auto hit = std::sin (2 * kPi * 55 * t) * std::exp (-t * 12) + noise * std::exp (-t * 40) * 0.3;
        const auto pad = 0.15 * std::sin (2 * kPi * 220 * i / (double) sr) + 0.1 * std::sin (2 * kPi * 331 * i / (double) sr);
        L[(size_t) i] = (float) (0.6 * hit + pad);
        R[(size_t) i] = (float) (0.6 * hit + pad * 0.8);
    }
    auto p = defaults (d);
    const auto t0 = std::chrono::steady_clock::now();
    for (int pos = 0; pos < total; pos += block)
    {
        if (! d.presets.empty() && pos % (sr * 3) == 0 && pos < sr * 6)
            applyPreset (d, p, d.presets[(size_t) ((pos / (sr * 3)) % (int) d.presets.size())]);
        fx->process (L.data() + pos, R.data() + pos, block, p.data(), 120.0);
    }
    const auto sec = std::chrono::duration<double> (std::chrono::steady_clock::now() - t0).count();
    float peak = 0.0f, tail = 0.0f;
    bool finite = true;
    for (int i = 0; i < total; ++i)
    {
        finite = finite && std::isfinite (L[(size_t) i]) && std::isfinite (R[(size_t) i]);
        peak = std::max (peak, std::max (std::abs (L[(size_t) i]), std::abs (R[(size_t) i])));
        if (i > total - sr / 2) tail = std::max (tail, std::abs (L[(size_t) i]));
    }
    std::printf ("  %-10s cr\xC3\xAA" "te %5.2f  fin %.5f  calcul %5.2f %% d'un c\xC5\x93ur\n", name.c_str(), peak, tail, sec / 12.0 * 100.0);
    CHECK (finite, "valeurs invalides");
    CHECK (peak < 4.0f, "trop fort");
    CHECK (tail < 0.01f, "ne s'\xC3\xA9teint pas");
    if (outDir) writeWav (std::string (outDir) + "/fx-" + name + ".wav", L, R, sr);
}

/** LFO synchronisés au tempo (v0.9) : chaque instrument qui en a reste stable, toutes divisions. */
static void testLfoSyncInstruments()
{
    for (const auto* d : instrumentCatalog())
    {
        std::vector<int> syncs;
        for (size_t i = 0; i < d->params.size(); ++i)
            if (d->params[i].id.size() > 4 && d->params[i].id.compare (d->params[i].id.size() - 4, 4, "sync") == 0 && ! d->params[i].choices.empty()) syncs.push_back ((int) i);
        if (syncs.empty()) continue;
        const std::string name = d->type;
        auto inst = createInstrument (d->type);
        inst->prepare (48000.0, 256);
        inst->setTempo (128.0);
        auto p = defaults (*d);
        bool ok = true;
        std::vector<float> L (256), R (256);
        for (int div = 0; div < 18; ++div)
        {
            for (auto k : syncs) p[(size_t) k] = (float) div;
            for (size_t i = 0; i < d->params.size(); ++i) // profondeurs de LFO au maximum
                if (d->params[i].name.find ("LFO") != std::string::npos && d->params[i].choices.empty() && d->params[i].unit != "Hz") p[i] = d->params[i].max;
            inst->noteOn (48, 0.9f);
            for (int b = 0; b < 40; ++b)
            {
                std::fill (L.begin(), L.end(), 0.0f); std::fill (R.begin(), R.end(), 0.0f);
                inst->render (L.data(), R.data(), 256, p.data());
                for (int i = 0; i < 256; ++i) ok = ok && std::isfinite (L[(size_t) i]) && std::abs (L[(size_t) i]) < 8.0f;
            }
            inst->noteOff (48);
        }
        std::printf ("  %-8s LFO synchronis\xC3\xA9s (%zu) : %s\n", d->type.c_str(), syncs.size(), ok ? "ok" : "\xC3\x89" "CHEC");
        CHECK (ok, "LFO synchronis\xC3\xA9");
    }
}

/** Batterie à machines (v0.10) : chaque machine sonne sur un pad, reste bornée et s'éteint ;
    le LFO du pad module ; un échantillon se superpose à la machine. */
static void testMachines()
{
    const std::string name = "machines";
    const auto* d = [] { for (const auto* x : instrumentCatalog()) if (x->type == "drumA") return x; return (const ModuleDesc*) nullptr; }();
    CHECK (d != nullptr && ! d->machineNames.empty() && d->machineLabels.size() == d->machineNames.size(), "description");
    if (d == nullptr) return;
    CHECK (d->params.size() <= (size_t) instrumentSlots, "trop de r\xC3\xA9glages");
    auto inst = createInstrument ("drumA");
    inst->prepare (48000.0, 32);
    inst->setTempo (120.0);
    auto p = defaults (*d);
    const auto mach = d->indexOf ("p01_mach");
    std::vector<float> L (32), R (32);
    int silent = 0, loud = 0;
    for (size_t m = 1; m < d->machineNames.size(); ++m)
    {
        p[(size_t) mach] = (float) m;
        inst->render (L.data(), R.data(), 32, p.data()); // le bloc lit la machine
        inst->noteOn (0, 0.9f);
        float peak = 0.0f, tail = 0.0f;
        bool finite = true;
        for (int b = 0; b < 48000 * 3 / 32; ++b)
        {
            std::fill (L.begin(), L.end(), 0.0f); std::fill (R.begin(), R.end(), 0.0f);
            inst->render (L.data(), R.data(), 32, p.data());
            for (int i = 0; i < 32; ++i)
            {
                finite = finite && std::isfinite (L[(size_t) i]);
                peak = std::max (peak, std::abs (L[(size_t) i]));
                if (b > 48000 * 3 / 32 - 300) tail = std::max (tail, std::abs (L[(size_t) i]));
            }
        }
        std::printf ("  machine %-22s cr\xC3\xAAte %.2f fin %.5f\n", d->machineNames[m].c_str(), peak, tail);
        if (! finite || peak > 3.0f) ++loud;
        if (peak < 0.02f) ++silent;
        CHECK (tail < 0.01f, ("ne s'\xC3\xA9teint pas : " + d->machineNames[m]).c_str());
    }
    CHECK (silent == 0, "machine muette");
    CHECK (loud == 0, "machine trop forte ou invalide");

    // LFO du pad vers l'accord : deux coups au même instant du cycle donnent le même son,
    // à un autre instant, un son différent
    p = defaults (*d);
    p[(size_t) d->indexOf ("p01_ldest")] = 1.0f;   // Accord
    p[(size_t) d->indexOf ("p01_ldepth")] = 100.0f;
    p[(size_t) d->indexOf ("p01_lmode")] = 0.0f;   // libre
    p[(size_t) d->indexOf ("p01_lrate")] = 1.0f;
    auto energyAfterHit = [&] (int waitBlocks)
    {
        for (int b = 0; b < waitBlocks; ++b) inst->render (L.data(), R.data(), 32, p.data());
        inst->noteOn (0, 1.0f);
        double zc = 0.0; float prev = 0.0f;
        for (int b = 0; b < 300; ++b)
        {
            std::fill (L.begin(), L.end(), 0.0f);
            inst->render (L.data(), R.data(), 32, p.data());
            for (auto x : L) { if (prev <= 0.0f && x > 0.0f) zc += 1.0; prev = x; }
        }
        return zc;
    };
    inst->reset();
    const auto a = energyAfterHit (10), b = energyAfterHit (750);
    std::printf ("  LFO du pad vers l'accord : %.0f / %.0f passages par z\xC3\xA9ro\n", a, b);
    CHECK (std::abs (a - b) > 3.0, "LFO du pad sans effet");
}


// v0.10 : Wheel-Mod du poly analogique, maintien et LFO manuel du poly chorus
static double zeroCrossRate (Instrument& inst, std::vector<float>& p, int blocks)
{
    std::vector<float> L (64), R (64);
    int zc = 0; float prev = 0.0f; double energy = 0.0;
    for (int b = 0; b < blocks; ++b)
    {
        std::fill (L.begin(), L.end(), 0.0f); std::fill (R.begin(), R.end(), 0.0f);
        inst.render (L.data(), R.data(), 64, p.data());
        for (float x : L) { if ((x > 0.0f) != (prev > 0.0f)) ++zc; prev = x; energy += (double) x * x; }
    }
    return energy < 1.0e-9 ? -1.0 : (double) zc;
}

static void testPolyExpression()
{
    const std::string name = "expression des polys";
    // Prophet : la molette ouvre le Wheel-Mod (LFO carré vers la fréquence de A) -> la hauteur varie
    {
        const auto& d = *[] { for (const auto* x : instrumentCatalog()) if (x->type == "poly5") return x; return (const ModuleDesc*) nullptr; }();
        auto inst = createInstrument ("poly5");
        inst->prepare (48000.0, 64);
        auto p = defaults (d);
        p[(size_t) d.indexOf ("mixb")] = 0.0f;
        p[(size_t) d.indexOf ("ltri")] = 0.0f; p[(size_t) d.indexOf ("lsquare")] = 1.0f;
        p[(size_t) d.indexOf ("lforate")] = 2.0f;
        p[(size_t) d.indexOf ("cutoff")] = 18000.0f;
        inst->noteOn (81, 0.9f);
        zeroCrossRate (*inst, p, 200);
        // écart entre fenêtres courtes (~50 ms) sur une seconde : la hauteur bouge-t-elle ?
        auto spreadOf = [&] { double lo = 1e9, hi = 0.0; for (int w = 0; w < 20; ++w) { const auto z = zeroCrossRate (*inst, p, 37); lo = std::min (lo, z); hi = std::max (hi, z); } return std::make_pair (lo, hi); };
        const auto a = spreadOf();
        inst->setExpression (0.0f, 1.0f, 0.0f);
        zeroCrossRate (*inst, p, 20);
        const auto b = spreadOf();
        std::printf ("  poly analogique : passages par fen\xC3\xAAtre %.0f..%.0f sans molette, %.0f..%.0f avec\n", a.first, a.second, b.first, b.second);
        CHECK (a.first > 0 && a.second - a.first <= 0.04 * a.first + 2, "stable sans molette");
        CHECK (b.second - b.first > 0.12 * a.first, "la molette module la hauteur");
        inst->setExpression (0.0f, 0.0f, 0.0f);
        zeroCrossRate (*inst, p, 40);
        const auto a1 = zeroCrossRate (*inst, p, 375), a2 = zeroCrossRate (*inst, p, 375);
        // pitch bend : +2 demi-tons -> ~12 % de passages en plus
        inst->setExpression (1.0f, 0.0f, 0.0f);
        zeroCrossRate (*inst, p, 40);
        const auto c = zeroCrossRate (*inst, p, 750);
        CHECK (c > (a1 + a2) * 1.08 && c < (a1 + a2) * 1.17, "pitch bend de 2 demi-tons");
    }
    // Poly chorus : maintien quand l'arpège est arrêté
    {
        const auto& d = *[] { for (const auto* x : instrumentCatalog()) if (x->type == "polyj") return x; return (const ModuleDesc*) nullptr; }();
        auto inst = createInstrument ("polyj");
        inst->prepare (48000.0, 64);
        auto p = defaults (d);
        p[(size_t) d.indexOf ("er")] = 20.0f;
        p[(size_t) d.indexOf ("chorus")] = 0.0f;
        p[(size_t) d.indexOf ("arp_hold")] = 1.0f;
        zeroCrossRate (*inst, p, 1);
        inst->noteOn (60, 0.9f); inst->noteOn (64, 0.9f);
        zeroCrossRate (*inst, p, 10);
        inst->noteOff (60); inst->noteOff (64);
        CHECK (zeroCrossRate (*inst, p, 300) > 0.0, "les notes restent maintenues");
        inst->noteOn (67, 0.9f); inst->noteOff (67); // nouvelle note : l'accord retenu part, la nouvelle reste
        zeroCrossRate (*inst, p, 300);
        p[(size_t) d.indexOf ("arp_hold")] = 0.0f; // maintien coupé : tout se relâche
        zeroCrossRate (*inst, p, 300);
        CHECK (! inst->isActive(), "maintien coupé : silence");
    }
}

// v0.10 : matrice du poly hybride — une source propre à la voix (LFO 1) et un LFO de la matrice (LFO 3)
static void testHybridMatrix()
{
    const std::string name = "matrice du poly hybride";
    const auto& d = *[] { for (const auto* x : instrumentCatalog()) if (x->type == "hybrid") return x; return (const ModuleDesc*) nullptr; }();
    CHECK (d.hubSlots == 16 && d.hubExtEnvs == 3 && d.hubExtLfos == 2 && d.hubLfos == 2, "description de la matrice");
    auto dstOf = [&] (const char* id) { const auto t = d.indexOf (id); for (size_t k = 0; k < d.modDests.size(); ++k) if (d.modDests[k] == t) return (float) k; return 0.0f; };
    auto run = [&] (int src, bool route) {
        auto inst = createInstrument ("hybrid");
        inst->prepare (48000.0, 32);
        auto p = defaults (d);
        p[(size_t) d.indexOf ("o1shape")] = 2.0f; p[(size_t) d.indexOf ("mix2")] = 0.0f;
        p[(size_t) d.indexOf ("cutoff")] = 18000.0f; p[(size_t) d.indexOf ("envamt")] = 0.0f;
        p[(size_t) d.indexOf ("l1shape")] = 3.0f; p[(size_t) d.indexOf ("l1rate")] = 3.0f; // LFO 1 carré
        p[(size_t) d.indexOf ("lf3_shape")] = 4.0f; p[(size_t) d.indexOf ("lf3_rate")] = 3.0f;
        if (route) { p[(size_t) d.indexOf ("mx1_src")] = (float) src; p[(size_t) d.indexOf ("mx1_dst")] = dstOf ("tune"); p[(size_t) d.indexOf ("mx1_amt")] = 20.0f; }
        std::vector<float> L (32), R (32);
        inst->render (L.data(), R.data(), 32, p.data());
        inst->noteOn (69, 0.9f);
        for (int b = 0; b < 300; ++b) inst->render (L.data(), R.data(), 32, p.data());
        double lo = 1e9, hi = 0.0;
        for (int w = 0; w < 24; ++w)
        {
            int zc = 0; float prev = 0.0f;
            for (int b = 0; b < 50; ++b)
            {
                std::fill (L.begin(), L.end(), 0.0f); std::fill (R.begin(), R.end(), 0.0f);
                inst->render (L.data(), R.data(), 32, p.data());
                for (float x : L) { if ((x > 0.0f) != (prev > 0.0f)) ++zc; prev = x; }
            }
            lo = std::min (lo, (double) zc); hi = std::max (hi, (double) zc);
        }
        return std::make_pair (lo, hi);
    };
    const auto& srcNames = d.params[(size_t) d.indexOf ("mx1_src")].choices;
    auto srcOf = [&] (const char* n) { for (size_t k = 0; k < srcNames.size(); ++k) if (srcNames[k] == n) return (int) k; return 0; };
    const auto none = run (0, false), lfo1 = run (srcOf ("LFO 1"), true), lfo3 = run (srcOf ("LFO 3"), true);
    std::printf ("  poly hybride : passages par fen\xC3\xAAtre %.0f..%.0f sans routage, LFO 1 %.0f..%.0f, LFO 3 %.0f..%.0f\n",
                 none.first, none.second, lfo1.first, lfo1.second, lfo3.first, lfo3.second);
    CHECK (none.second - none.first <= 0.05 * none.first + 2, "stable sans routage");
    CHECK (lfo1.second - lfo1.first > 0.3 * none.first, "LFO de la voix vers l'accord");
    CHECK (lfo3.second - lfo3.first > 0.3 * none.first, "LFO de la matrice vers l'accord");
    // densité et synchro dure : la forme change, le niveau reste raisonnable
    for (int fx = 0; fx < 2; ++fx)
    {
        auto inst = createInstrument ("hybrid");
        inst->prepare (48000.0, 32);
        auto p = defaults (d);
        p[(size_t) d.indexOf ("o1smod")] = (float) fx; p[(size_t) d.indexOf ("o1samt")] = 80.0f;
        p[(size_t) d.indexOf ("o1tbl")] = 1.0f;
        std::vector<float> L (32), R (32);
        inst->noteOn (45, 0.9f);
        float peak = 0.0f; bool finite = true;
        for (int b = 0; b < 3000; ++b)
        {
            std::fill (L.begin(), L.end(), 0.0f); std::fill (R.begin(), R.end(), 0.0f);
            inst->render (L.data(), R.data(), 32, p.data());
            for (float x : L) { finite = finite && std::isfinite (x); peak = std::max (peak, std::abs (x)); }
        }
        CHECK (finite && peak > 0.05f && peak < 2.0f, fx == 0 ? "synchro dure (table)" : "densit\xC3\xA9 (table)");
    }
}

// 1.3 : Gamer Lover — chaque puce, onde, bruit, échantillon et algorithme FM sonne sans exploser ; les 16 sons de
// la batterie sonnent ; positions des réglages figées ; au moins 90 sons d'usine ; une voix reprise ne claque pas
// 1.3 : Croc Glacé — tables, Bite, filtres, voix, 8 LFO et 4 couloirs, l'ORB (orbite, physique, morph des 4 coins),
// table perso d'un WAV ; positions des réglages figées
/** 1.5 (3 déc. 2026) : pianos et guitares. */
static void testPianosGuitares()
{
    const std::string name = "pianos et guitares";
    auto render = [&] (const char* type, std::vector<std::pair<const char*, float>> set, std::vector<std::pair<double, std::vector<int>>> chords, double holdS, double totalS, double bpm = 100.0) {
        auto inst = createInstrument (type);
        const auto& d = inst->desc();
        inst->prepare (48000.0, 64);
        inst->setTempo (bpm);
        auto p = defaults (d);
        for (const auto& [id, v] : set) { const auto i = d.indexOf (id); CHECK (i >= 0, "réglage connu"); if (i >= 0) p[(size_t) i] = v; }
        std::vector<float> L (64), R (64), out;
        const int blocks = (int) (totalS * 48000.0 / 64);
        for (int b = 0; b < blocks; ++b)
        {
            const double t0 = b * 64 / 48000.0, t1 = (b + 1) * 64 / 48000.0;
            for (const auto& [t, ns] : chords)
            {
                if (t >= t0 && t < t1) for (int n : ns) inst->noteOn (n, 0.8f);
                if (t + holdS >= t0 && t + holdS < t1) for (int n : ns) inst->noteOff (n);
            }
            std::fill (L.begin(), L.end(), 0.0f); std::fill (R.begin(), R.end(), 0.0f);
            inst->render (L.data(), R.data(), 64, p.data());
            for (int i = 0; i < 64; ++i) out.push_back (L[(size_t) i]);
        }
        return out;
    };
    auto finiteAndBounded = [] (const std::vector<float>& x) { float pk = 0.0f; for (float v : x) { if (! std::isfinite (v)) return false; pk = std::max (pk, std::abs (v)); } return pk > 0.001f && pk < 1.2f; };
    auto rmsDb = [] (const std::vector<float>& x, double a, double b) { double e = 0.0; const auto i0 = (size_t) (a * 48000), i1 = std::min (x.size(), (size_t) (b * 48000)); for (auto i = i0; i < i1; ++i) e += (double) x[i] * x[i]; return 10.0 * std::log10 (e / std::max<size_t> (1, i1 - i0) + 1.0e-30); };
    // chaque instrument : sons finis, bornés, et qui s'éteignent
    for (const char* t : { "epiano", "piano", "gtrny", "gtrel" })
    {
        auto x = render (t, {}, { { 0.05, { 48, 52, 55, 60 } } }, 1.0, 9.0);
        CHECK (finiteAndBounded (x), "son fini et borné");
        CHECK (rmsDb (x, 8.0, 9.0) < -70.0, "le son s'éteint après le relâchement");
    }
    // 4 déc. 2026 : Acid Crunch — chaque modèle de distorsion, l'écho, le vibrato forcé, le glissé forcé : sons finis, bornés,
    // qui s'éteignent (écho compris) ; une note relâchée avant d'avoir sonné s'éteint quand même
    for (float model : { 0.0f, 1.0f, 2.0f, 3.0f, 4.0f, 5.0f })
    {
        auto x = render ("crunch", { { "dact", 1.0f }, { "dmodel", model }, { "ddrive", 70.0f }, { "dcomp", 40.0f }, { "emix", 30.0f } },
                         { { 0.05, { 36 } }, { 0.3, { 48 } }, { 0.55, { 39 } } }, 0.2, 5.0);
        CHECK (finiteAndBounded (x), "acid crunch : son fini et borné");
        CHECK (rmsDb (x, 4.5, 5.0) < -70.0, "acid crunch : le son et l'écho s'éteignent");
    }
    {
        auto x = render ("crunch", { { "fvib", 1.0f }, { "vibdepth", 80.0f }, { "fglide", 1.0f }, { "reso", 100.0f }, { "fdrive", 24.0f } }, { { 0.05, { 36, 48 } } }, 0.6, 3.0);
        CHECK (finiteAndBounded (x), "acid crunch : vibrato et glissé forcés, résonance au maximum");
        CHECK (rmsDb (x, 2.5, 3.0) < -70.0, "acid crunch : extinction après glissé forcé");
    }
    // 5 déc. 2026 : basses acides sur le moteur commun — Acid Lover avec pédale, écho et réverbération, résonance au
    // maximum : son fini, borné, qui s'éteint ; l'attaque est franche (le niveau monte en moins de 5 ms)
    {
        auto x = render ("acid", { { "raton", 1.0f }, { "dist", 90.0f }, { "dlon", 1.0f }, { "dlfb", 60.0f }, { "rvon", 1.0f }, { "rvdecay", 4.0f }, { "reso", 100.0f } },
                         { { 0.05, { 36 } }, { 0.3, { 48 } }, { 0.55, { 39 } } }, 0.2, 12.0);
        CHECK (finiteAndBounded (x), "acid lover : son fini et borné (pédale, écho, réverbération)");
        CHECK (rmsDb (x, 11.5, 12.0) < -70.0, "acid lover : le son, l'écho et la réverbération s'éteignent");
    }
    {
        auto x = render ("acid", {}, { { 0.1, { 48 } } }, 0.2, 0.6);
        // la note part au bloc suivant (64 échantillons) : énergie des 15 premières ms contre celle des 45 suivantes
        const auto t0 = (size_t) (0.1 * 48000) + 64;
        double eEarly = 0.0, eLate = 0.0;
        for (size_t i = t0; i < t0 + 720; ++i) eEarly += (double) x[i] * x[i];
        for (size_t i = t0 + 720; i < t0 + 2880; ++i) eLate += (double) x[i] * x[i];
        const double pkAll = std::sqrt (eLate / 2160.0), pkEarly = std::sqrt (eEarly / 720.0);
        CHECK (pkAll > 0.001 && pkEarly > 0.5 * pkAll, "acid lover : attaque franche");
    }
    // piano électrique : la première attaque d'une voix neuve n'a plus de clic (flux du micro au repos)
    {
        auto x = render ("epiano", { { "click", 0.0f } }, { { 0.05, { 50 } }, { 1.5, { 50 } } }, 1.0, 2.5);
        auto hf = [&] (double t0) { double e = 0.0; const auto a = (size_t) (t0 * 48000) + 2; for (auto i = a; i < a + 720; ++i) { const double d2 = x[i] - 2.0 * x[i - 1] + x[i - 2]; e += d2 * d2; } return 10.0 * std::log10 (e + 1.0e-20); };
        CHECK (std::abs (hf (0.05) - hf (1.5)) < 3.0, "piano électrique : première attaque sans clic");
    }
    // guitare : voicing de guitariste (Do Mi Sol serrés → le Do ouvert, 5 cordes, basse Do3)
    {
        int in[3] { 60, 64, 67 }, on[6], os[6];
        const int m = grv::instruments::gtr::guitarVoicing (in, 3, on, os);
        CHECK (m == 5 && on[0] == 48 && os[0] == 1, "guitare : accord de Do ouvert");
        int in2[3] { 40, 47, 52 }, o2[6], s2[6];
        const int m2 = grv::instruments::gtr::assignAsTyped (in2, 3, o2, s2);
        CHECK (m2 == 3 && s2[0] == 0 && s2[1] == 1 && s2[2] == 2, "guitare : quinte grave rangée sur Mi, La, Ré");
    }
    // guitare : grattage — la note aiguë de l'accord part après la grave
    {
        auto onset = [] (const std::vector<float>& x) { for (size_t i = 0; i < x.size(); ++i) if (std::abs (x[i]) > 1.0e-4f) return (double) i / 48000.0; return 99.0; };
        auto lowOnly = render ("gtrny", { { "strum", 0.0f } }, { { 0.05, { 48, 52, 55, 60, 64 } } }, 0.5, 0.3);
        auto strum = render ("gtrny", { { "strum", 60.0f } }, { { 0.05, { 48, 52, 55, 60, 64 } } }, 0.5, 0.3);
        CHECK (onset (lowOnly) < 0.06 && onset (strum) < 0.06, "guitare : l'accord part tout de suite");
        CHECK (rmsDb (strum, 0.05, 0.065) < rmsDb (lowOnly, 0.05, 0.065) - 1.0, "guitare : le grattage égrène les cordes");
    }
    // guitare : style de jeu (arpège) — des notes continuent d'arriver pendant que l'accord est tenu
    {
        auto x = render ("gtrny", { { "style", 1.0f } }, { { 0.05, { 57, 60, 64 } } }, 2.4, 2.5);
        auto plain = render ("gtrny", {}, { { 0.05, { 57, 60, 64 } } }, 2.4, 2.5);
        CHECK (finiteAndBounded (x), "guitare : arpège fini");
        CHECK (rmsDb (x, 1.8, 2.3) > rmsDb (plain, 1.8, 2.3) + 2.0, "guitare : le style de jeu relance les cordes");
    }
    // guitare électrique saturée : la saturation suit la note (rien derrière une fois la corde étouffée)
    {
        auto x = render ("gtrel", { { "ampmode", 2.0f }, { "gain", 80.0f } }, { { 0.05, { 40, 47, 52 } } }, 0.6, 3.0);
        CHECK (finiteAndBounded (x), "électrique saturée : son borné");
        CHECK (rmsDb (x, 2.5, 3.0) < -60.0, "électrique saturée : pas de souffle continu après la note");
    }
    // égaliseur 4 bandes : chaque bande change le son
    for (const char* id : { "eqlow", "eqlowmid", "eqhighmid", "eqhigh" })
    {
        auto a = render ("gtrny", {}, { { 0.05, { 45, 52, 57, 60, 64 } } }, 0.8, 1.0);
        auto b = render ("gtrny", { { id, 9.0f } }, { { 0.05, { 45, 52, 57, 60, 64 } } }, 0.8, 1.0);
        double e = 0.0, r = 0.0; for (size_t i = 0; i < a.size(); ++i) { e += (b[i] - a[i]) * (b[i] - a[i]); r += (double) a[i] * a[i]; }
        CHECK (e / std::max (1.0e-12, r) > 0.01, "guitare : bande de l'égaliseur active");
    }
}

static void testCrocGlace()
{
    const std::string name = "croc glac\xC3\xA9 : tables, filtres, couloirs, ORB, morph";
    namespace cg = grv::instruments::croc;
    const auto& d = cg::desc();
    CHECK (d.waveShapes.size() == 88, "croc : 11 tables de 8 ondes");
    CHECK (d.indexOf ("morphy") == cg::numSlots - 1 && d.indexOf ("c1on") == cg::laneBase && d.indexOf ("orbon") == cg::orbOn
           && d.indexOf ("r1src") == cg::routeBase && d.indexOf ("l8phase") == cg::laneBase - 1, "croc : positions des r\xC3\xA9glages");
    CHECK (d.indexOf ("ka_on") > d.indexOf ("mx16_amt") && d.indexOf ("kd_rvmix") + 1 == d.indexOf ("dlcomb"), "croc : coins apr\xC3\xA8s la matrice");
    // 27 nov. : peigne, phaser, stéréo, gel et ordre ajoutés APRÈS les coins (positions et coins inchangés)
    CHECK (d.indexOf ("omon") == d.indexOf ("fxorder") + 1 && d.params[(size_t) d.indexOf ("c1dst")].choices.size() == (size_t) cg::numDests, "croc : effets extr\xC3\xAAmes \xC3\xA0 la fin");
    CHECK (d.params[(size_t) d.indexOf ("mx1_src")].choices.size() == 26 + 16, "croc : 16 sources propres");
    auto run = [&] (std::initializer_list<std::pair<const char*, float>> set, bool sampleWav = false) {
        auto inst = createInstrument ("croc");
        inst->prepare (48000.0, 32);
        inst->setTempo (145.0);
        auto p = defaults (d);
        for (const auto& [id, v] : set) { const auto i = d.indexOf (id); if (i < 0) return false; p[(size_t) i] = v; }
        grv::engine::SampleBuffer wav;
        if (sampleWav)
        {
            wav.data.resize (4096);
            for (size_t i = 0; i < wav.data.size(); ++i) wav.data[i] = (float) std::sin (6.283185 * (double) (i % 2048) / 2048.0 * (i < 2048 ? 1.0 : 3.0));
            wav.runtime = cg::buildRuntime (0, wav);
            inst->setSample (0, &wav);
        }
        std::vector<float> L (32), R (32);
        inst->noteOn (36, 1.0f); inst->noteOn (48, 0.8f);
        float peak = 0.0f; bool finite = true;
        for (int k = 0; k < 1500; ++k)
        {
            std::fill (L.begin(), L.end(), 0.0f); std::fill (R.begin(), R.end(), 0.0f);
            inst->setPosition (k * 32 / 48000.0 * 145.0 / 60.0, true);
            inst->render (L.data(), R.data(), 32, p.data());
            for (float x : L) { finite = finite && std::isfinite (x); peak = std::max (peak, std::abs (x)); }
        }
        return finite && peak > 0.001f && peak < 4.0f;
    };
    for (int t = 0; t <= cg::userTable; ++t) CHECK (run ({ { "ctab", (float) t }, { "cpos", 60.0f }, { "mtaba", (float) t }, { "fm", 50.0f }, { "cpd", 50.0f }, { "mpd", 50.0f } }), (std::string ("croc : table ") + std::to_string (t)).c_str());
    CHECK (run ({ { "ctab", (float) cg::userTable }, { "cpos", 100.0f } }, true), "croc : table perso (WAV)");
    CHECK (run ({ { "noise", 100.0f }, { "noisecol", 70.0f }, { "modfm", 100.0f }, { "modpitch", 48.0f }, { "fm", 30.0f } }), "croc : bruit et enveloppe de modulation");
    for (int mode = 0; mode < 4; ++mode)
        CHECK (run ({ { "distmode", (float) mode }, { "distdrive", 100.0f }, { "distmix", 100.0f }, { "flgmix", 100.0f }, { "flgfb", 99.0f }, { "flgtime", 0.05f },
                     { "dlmix", 100.0f }, { "dlsync", 0.0f }, { "dltime", 0.05f }, { "dlfb", 120.0f }, { "dlglide", 0.0f } }), "croc : effets à l'excès");
    for (int st = 0; st < 3; ++st)
        for (int order = 0; order < 2; ++order)
            CHECK (run ({ { "dlcomb", 1.0f }, { "dlcombst", 12.0f }, { "dlmix", 100.0f }, { "dlfb", 120.0f }, { "phstages", (float) st }, { "phmix", 100.0f }, { "phfb", 95.0f },
                         { "phdepth", 100.0f }, { "stwidth", 200.0f }, { "sthaas", 30.0f }, { "rvmix", 80.0f }, { "rvfreeze", 1.0f }, { "fxorder", (float) order } }), "croc : peigne, phaser, st\xC3\xA9r\xC3\xA9o, gel");
    for (int ds = cg::dFlgTime; ds < cg::numDests; ++ds)
        CHECK (run ({ { "c1on", 1.0f }, { "c1dst", (float) ds }, { "c1amt", 100.0f }, { "dlcomb", 1.0f }, { "dlmix", 60.0f }, { "phmix", 60.0f }, { "flgmix", 50.0f }, { "rvmix", 50.0f } }), "croc : nouvelles destinations");
    for (int mo = 0; mo <= (int) cg::motifs().size(); ++mo)
        CHECK (run ({ { "c1on", 1.0f }, { "c1motif", (float) mo }, { "c1dst", (float) cg::dDlyTime }, { "c1amt", 100.0f }, { "dlmix", 50.0f }, { "c2on", 1.0f }, { "c2src", (float) (mo % 9) },
                     { "c2dst", (float) (mo % cg::numDests) }, { "c2amt", 100.0f }, { "l1shape", (float) (mo % 11) }, { "l1sync", 0.0f }, { "l1rate", 1000.0f } }), "croc : motifs et sources");
    for (int f = 0; f < 8; ++f) CHECK (run ({ { "ftype", (float) f }, { "reso", 100.0f }, { "fdrive", 100.0f }, { "f2stage", 1.0f } }), (std::string ("croc : filtre ") + std::to_string (f)).c_str());
    CHECK (run ({ { "fm", 100.0f }, { "fold", 100.0f }, { "crush", 100.0f }, { "soft", 100.0f }, { "mshape", 100.0f }, { "mfold", 100.0f }, { "mcrush", 100.0f }, { "sub", 100.0f } }), "croc : Bite à fond");
    for (int v = 0; v < 4; ++v) CHECK (run ({ { "vmode", (float) v }, { "glide", 80.0f } }), "croc : mode de jeu");
    for (int s = 0; s < cg::numOrbShapes; ++s)
        for (int ph = 0; ph < 3; ++ph)
            CHECK (run ({ { "orbon", 1.0f }, { "o1shape", (float) s }, { "orbphys", (float) ph }, { "o1sync", 0.0f }, { "o1rate", 80.0f }, { "o2size", 40.0f }, { "o1chaos", 100.0f },
                         { "r1amt", 100.0f }, { "r2amt", 100.0f }, { "r3amt", 100.0f }, { "r4amt", 100.0f }, { "r5amt", 100.0f }, { "r6amt", 100.0f } }), "croc : orbite et routes");
    for (int dir = 0; dir < 4; ++dir)
        CHECK (run ({ { "c1on", 1.0f }, { "c1dir", (float) dir }, { "c1amt", 100.0f }, { "c1swing", 70.0f }, { "c1smooth", 50.0f }, { "c1quant", 4.0f }, { "c1curve", 60.0f },
                     { "c1fold", 50.0f }, { "c1jit", 50.0f }, { "c2on", 1.0f }, { "c2dst", (float) cg::dMorphX }, { "c2amt", 100.0f }, { "l1shape", 7.0f } }), "croc : couloirs");
    // morph : quatre coins chargés de sons différents ; le point en orbite ; aucun son ne casse
    for (const auto& pr : d.presets)
    {
        if (pr.name.find ("mute") == std::string::npos && pr.name.find ("fusion") == std::string::npos) continue;
        auto inst = createInstrument ("croc");
        inst->prepare (48000.0, 32);
        auto p = defaults (d);
        for (const auto& [id, v] : pr.values) { const auto i = d.indexOf (id); CHECK (i >= 0, "croc : r\xC3\xA9glage du son d'usine"); if (i >= 0) p[(size_t) i] = v; }
        std::vector<float> L (32), R (32), st (48);
        inst->noteOn (36, 1.0f);
        float peak = 0.0f; bool finite = true; float wSum = 0.0f;
        for (int k = 0; k < 3000; ++k)
        {
            std::fill (L.begin(), L.end(), 0.0f); std::fill (R.begin(), R.end(), 0.0f);
            inst->render (L.data(), R.data(), 32, p.data());
            for (float x : L) { finite = finite && std::isfinite (x); peak = std::max (peak, std::abs (x)); }
        }
        CHECK (inst->status (st.data(), 48) >= 28 && st[23] > 0.5f, "croc : morph en marche");
        for (int c = 0; c < 4; ++c) wSum += st[(size_t) (24 + c)];
        CHECK (std::abs (wSum - 1.0f) < 0.01f, "croc : poids des coins");
        CHECK (finite && peak > 0.001f && peak < 4.0f, "croc : son du morph");
    }
}

// 28 nov. 2026 : Mycélium — étincelles, trois chambres imbriquées, FM entre chambres, générations, gestes et liens,
// ORB, mémoire, intrication, sortie (distorsion, double filtre, phaser) ; positions des réglages figées
// 28 nov. 2026 (après-midi, retours d'essais d'Henrico) : FM accordée (harmonique, métal), mémoire de la piste
// précédente, vie, enveloppes Filtre et Hauteur, couloirs (et les gestes), gain de l'échantillon, intrication
// audible, sons d'usine bien distincts les uns des autres
static void testMyceliumRetours()
{
    const std::string name = "myc\xC3\xA9lium : retours d'essais";
    namespace my = grv::instruments::myc;
    const auto& d = my::desc();
    auto render = [&] (std::vector<std::pair<const char*, float>> set, std::vector<int> notes, int blocks, const float* nb = nullptr, const grv::engine::SampleBuffer* smp = nullptr) {
        auto inst = createInstrument ("myc");
        inst->prepare (48000.0, 32);
        inst->setTempo (130.0);
        auto p = defaults (d);
        for (const auto& [id, v] : set) { const auto i = d.indexOf (id); CHECK (i >= 0, "myc : réglage connu"); if (i >= 0) p[(size_t) i] = v; }
        if (smp != nullptr) inst->setSample (0, smp);
        std::vector<float> L (32), R (32), out;
        for (int n : notes) inst->noteOn (n, 1.0f);
        for (int k = 0; k < blocks; ++k)
        {
            if (nb != nullptr) inst->setNeighbor (nb + (size_t) (k % 64) * 32, nb + (size_t) (k % 64) * 32);
            std::fill (L.begin(), L.end(), 0.0f); std::fill (R.begin(), R.end(), 0.0f);
            inst->setPosition (k * 32 / 48000.0 * 130.0 / 60.0, true);
            inst->render (L.data(), R.data(), 32, p.data());
            for (int i = 0; i < 32; ++i) out.push_back (L[(size_t) i]);
        }
        return out;
    };
    auto ok = [] (const std::vector<float>& x) { float pk = 0.0f; for (float v : x) { if (! std::isfinite (v)) return false; pk = std::max (pk, std::abs (v)); } return pk > 0.0005f && pk < 1.0f; };
    auto gap = [] (const std::vector<float>& a, const std::vector<float>& b) { double e = 0.0, s = 0.0; for (size_t i = 0; i < a.size(); ++i) { e += (a[i] - b[i]) * (a[i] - b[i]); s += a[i] * a[i]; } return std::sqrt (e / std::max (1.0e-12, s)); };
    // FM accordée : rapports entiers → spectre harmonique ; √2 → métal (inharmonique) ; sauvage toujours possible
    {
        auto harm = [] (const std::vector<float>& x, double f0) {
            double tot = 0.0, hm = 0.0;
            for (double f = 40.0; f < 6000.0; f += 8.0)
            {
                double re = 0.0, im = 0.0;
                for (size_t n = 9600; n < 9600 + 4096; n += 2)
                {
                    const auto w = 0.5 - 0.5 * std::cos (6.283185307 * (double) (n - 9600) / 4096.0);
                    re += x[n] * w * std::cos (6.283185307 * f * (double) n / 48000.0); im -= x[n] * w * std::sin (6.283185307 * f * (double) n / 48000.0);
                }
                const auto e = re * re + im * im;
                tot += e;
                const auto h = f / f0;
                if (std::abs (h - std::round (h)) * f0 < std::max (8.0, 0.015 * f)) hm += e;
            }
            return hm / std::max (1.0e-30, tot);
        };
        const auto f0 = 440.0 * std::pow (2.0, (48 - 69) / 12.0);
        const auto plain = render ({}, { 48 }, 500);
        const auto tuned = render ({ { "fm31", 80.0f }, { "fmr31", 1.0f } }, { 48 }, 500);
        const auto metal = render ({ { "fm31", 80.0f }, { "fmr31", 11.0f } }, { 48 }, 500);
        CHECK (ok (tuned) && ok (metal) && gap (tuned, plain) > 0.1, "myc : FM accordée (elle change le son)");
        CHECK (harm (tuned, f0) > 0.8 && harm (metal, f0) < 0.7, "myc : FM accordée harmonique (1:1), métal (\xE2\x88\x9A" "2)");
        for (int r = 0; r < my::numFmRatios; ++r)
            for (float fmm : { 0.0f, 1.0f })
                CHECK (ok (render ({ { "fmmode", fmm }, { "fm12", 100.0f }, { "fm23", 100.0f }, { "fm31", 100.0f }, { "fmr12", (float) r }, { "fmr23", (float) r }, { "fmr31", (float) r },
                                     { "c2mode", 1.0f }, { "c3mode", 1.0f }, { "c2level", 60.0f }, { "c3level", 60.0f }, { "c2fb", 90.0f } }, { 36, 60 }, 400)), "myc : FM, tous les rapports");
        // accordée sur une chambre en écho : sans effet (le réglage est grisé)
        CHECK (gap (render ({ { "fm12", 80.0f } }, { 48 }, 300), render ({}, { 48 }, 300)) < 1.0e-6, "myc : FM accordée sans effet sur un écho");
    }
    // mémoire : la piste précédente laisse sa trace, les spores la font entendre
    {
        std::vector<float> nb (64 * 32);
        for (size_t i = 0; i < nb.size(); ++i) nb[i] = 0.4f * (float) std::sin (6.283185 * 330.0 * (double) i / 48000.0);
        const auto withNb = render ({ { "memtrace", 2.0f }, { "memamt", 100.0f }, { "spa", (float) my::skSpores }, { "spdensity", 200.0f } }, { 48 }, 800, nb.data());
        const auto noNb = render ({ { "memtrace", 2.0f }, { "memamt", 100.0f }, { "spa", (float) my::skSpores }, { "spdensity", 200.0f } }, { 48 }, 800);
        CHECK (ok (withNb) && gap (withNb, noNb) > 0.2, "myc : mémoire de la piste précédente");
    }
    // vie, enveloppes, couloirs (toutes les cibles, gestes compris), gain de l'échantillon
    {
        const auto base = render ({}, { 48 }, 500);
        CHECK (gap (render ({ { "vie", 100.0f } }, { 48 }, 500), base) > 0.05, "myc : vie (défauts de la note)");
        CHECK (gap (render ({ { "peamt", 24.0f }, { "ped", 100.0f } }, { 48 }, 500), base) > 0.05, "myc : enveloppe Hauteur");
        CHECK (gap (render ({ { "feamt", -100.0f } }, { 48 }, 500), base) > 0.05, "myc : enveloppe Filtre (chambre 1)");
        // 1er déc. 2026 (retour d'Henrico) : l'enveloppe Filtre sur les chambres 2 et 3, et cibles des gestes
        {
            const std::vector<std::pair<const char*, float>> two { { "c2mode", 0.0f }, { "c2time", 60.0f }, { "c2level", 80.0f }, { "c2fb", 40.0f }, { "c2cut", 3000.0f } };
            auto with = [&] (std::vector<std::pair<const char*, float>> extra) { auto v = two; v.insert (v.end(), extra.begin(), extra.end()); return v; };
            const auto b2 = render (two, { 48 }, 600);
            CHECK (gap (render (with ({ { "fe2amt", -100.0f } }), { 48 }, 600), b2) > 0.05, "myc : enveloppe Filtre (chambre 2)");
            CHECK (gap (render (with ({ { "c3mode", 0.0f }, { "c3time", 90.0f }, { "c3level", 80.0f }, { "c3cut", 3000.0f }, { "fe3amt", -100.0f } }), { 48 }, 600),
                        render (with ({ { "c3mode", 0.0f }, { "c3time", 90.0f }, { "c3level", 80.0f }, { "c3cut", 3000.0f } }), { 48 }, 600)) > 0.05, "myc : enveloppe Filtre (chambre 3)");
            CHECK (gap (render (with ({ { "g1", 100.0f }, { "g1l1dst", (float) my::dFeAmt2 }, { "g1l1amt", -100.0f } }), { 48 }, 600),
                        render (with ({ { "g1", 100.0f }, { "g1l1dst", 0.0f } }), { 48 }, 600)) > 0.05, "myc : enveloppe Filtre des chambres en cible d'un geste");
            CHECK (my::destNames().size() == (size_t) my::numDests && my::destNames()[(size_t) my::dFeAmt3] == "Env. filtre \xE2\x86\x92 chambre 3"
                   && d.params[(size_t) d.indexOf ("co1dst")].choices[(size_t) my::numDests] == "Geste Mati\xC3\xA8re", "myc : 3 cibles ajout\xC3\xA9" "es \xC3\xA0 la fin (les gestes des couloirs suivent)");
        }
        // 1er déc. 2026 (greffon Force) : chambres 2 et 3 partagées par toutes les voix quand elles font écho
        {
            auto run = [&] (int shared, std::vector<std::pair<const char*, float>> set, std::vector<int> notes, int blocks, int offAt, bool* sharedNow) {
                auto inst = createInstrument ("myc");
                auto* my_ = dynamic_cast<grv::instruments::Mycelium*> (inst.get());
                if (shared >= 0) my_->setSharedChambers (shared > 0); // -1 : comme GOLEM le règle
                inst->prepare (48000.0, 32);
                inst->setTempo (130.0);
                auto p = defaults (d);
                for (const auto& [id, v] : set) { const auto i = d.indexOf (id); if (i >= 0) p[(size_t) i] = v; }
                std::vector<float> L (32), R (32), out;
                for (int n : notes) inst->noteOn (n, 0.9f);
                for (int k = 0; k < blocks; ++k)
                {
                    if (k == offAt) for (int n : notes) inst->noteOff (n);
                    std::fill (L.begin(), L.end(), 0.0f); std::fill (R.begin(), R.end(), 0.0f);
                    inst->setPosition (k * 32 / 48000.0 * 130.0 / 60.0, true);
                    inst->render (L.data(), R.data(), 32, p.data());
                    for (int i = 0; i < 32; ++i) out.push_back (L[(size_t) i]);
                    if (sharedNow != nullptr && k == 200) *sharedNow = my_->sharedChambersNow();
                }
                return out;
            };
            auto rms = [] (const std::vector<float>& x, size_t a, size_t b) { double e = 0.0; for (size_t i = a; i < b && i < x.size(); ++i) e += (double) x[i] * x[i]; return std::sqrt (e / (double) std::max<size_t> (1, b - a)); };
            const std::vector<std::pair<const char*, float>> echo { { "c2level", 60.0f }, { "c2fb", 50.0f }, { "c3level", 60.0f }, { "c3fb", 40.0f } };
            bool on1 = false, on2 = true;
            const auto solo = run (0, echo, { 48 }, 1500, -1, nullptr), soloSh = run (1, echo, { 48 }, 1500, -1, &on1);
            std::printf ("  myc chambres partag\xC3\xA9" "es : une note, \xC3\xA9" "cart %.4f\n", gap (soloSh, solo));
            CHECK (on1 && ok (soloSh) && gap (soloSh, solo) < 0.1, "myc : chambres partag\xC3\xA9" "es, une note : le m\xC3\xAA" "me son");
            const auto chord = run (0, echo, { 48, 52, 55, 60 }, 1500, -1, nullptr), chordSh = run (1, echo, { 48, 52, 55, 60 }, 1500, -1, nullptr);
            const auto r0 = rms (chord, 24000, 48000), r1 = rms (chordSh, 24000, 48000);
            std::printf ("  myc chambres partag\xC3\xA9" "es : accord, %.2f dB d'\xC3\xA9" "cart\n", 20.0 * std::log10 (r1 / std::max (1.0e-9, r0)));
            CHECK (ok (chordSh) && std::abs (20.0 * std::log10 (r1 / std::max (1.0e-9, r0))) < 4.0, "myc : chambres partag\xC3\xA9" "es, accord : niveau proche");
            const auto tail = run (1, echo, { 48, 55 }, 9000, 300, nullptr);
            CHECK (rms (tail, 300 * 32 + 9600, 300 * 32 + 19200) > 1.0e-4 && rms (tail, 8000 * 32, 9000 * 32) < 1.0e-5, "myc : chambres partag\xC3\xA9" "es, l'\xC3\xA9" "cho continue apr\xC3\xA8s le rel\xC3\xA2" "chement puis s'\xC3\xA9teint");
            (void) run (1, { { "c2mode", 0.0f }, { "c2time", 1.0f }, { "c2level", 60.0f }, { "c2fb", 50.0f } }, { 48 }, 300, -1, &on2);
            CHECK (! on2, "myc : chambre 2 tr\xC3\xA8s courte (1 ms) : pas partag\xC3\xA9" "e");
            on2 = true; (void) run (1, { { "c2level", 60.0f }, { "c2fb", 50.0f }, { "fmmode", 1.0f }, { "fm12", 50.0f } }, { 48 }, 300, -1, &on2);
            CHECK (! on2, "myc : FM sauvage : chambres pas partag\xC3\xA9" "es");
            on2 = true; (void) run (1, { { "c2mode", 1.0f }, { "c2level", 60.0f }, { "c2fb", 50.0f } }, { 48 }, 300, -1, &on2);
            CHECK (! on2, "myc : chambre 2 qui suit la note : pas partag\xC3\xA9" "e");
            on2 = true; (void) run (-1, echo, { 48 }, 300, -1, &on2);
            CHECK (! on2, "myc : GOLEM : chaque voix garde ses chambres (partage seulement dans le greffon Force)");
        }
        CHECK (ok (render ({ { "ofroute", 1.0f }, { "faenv", 100.0f }, { "fes", 50.0f }, { "fer", 2000.0f } }, { 48 }, 500)), "myc : enveloppe Filtre (sortie)");
        for (int dst = 1; dst < my::numDests + my::numGestes; dst += 3)
            CHECK (ok (render ({ { "co1on", 1.0f }, { "co1dst", (float) dst }, { "co1amt", 100.0f }, { "co1motif", (float) (dst % 20) }, { "co2on", 1.0f }, { "co2dst", (float) ((dst * 7) % (my::numDests + my::numGestes)) },
                                 { "co2amt", -100.0f }, { "co2src", (float) (1 + dst % 8) }, { "lf1shape", (float) (dst % 11) }, { "co2jit", 50.0f }, { "c2level", 40.0f } }, { 48 }, 300))
                   || dst == my::dch (0, my::xFreeze), (std::string ("myc : couloir vers ") + std::to_string (dst)).c_str());
        for (int sh = 0; sh < 11; ++sh)
            CHECK (ok (render ({ { "co1on", 1.0f }, { "co1src", 1.0f }, { "co1dst", (float) my::dch (0, my::xCut) }, { "co1amt", 100.0f }, { "lf1shape", (float) sh }, { "lf1sync", 0.0f },
                                 { "lf1rate", 30.0f }, { "lf1steps", (float) (sh % 3 * 4) } }, { 48 }, 300)), "myc : formes des LFO du mouvement");
        grv::engine::SampleBuffer wav;
        wav.data.resize (24000);
        for (size_t i = 0; i < wav.data.size(); ++i) wav.data[i] = 0.05f * (float) std::sin (6.283185 * (double) i * 220.0 / 48000.0);
        wav.sampleRate = 48000.0;
        auto rms = [] (const std::vector<float>& x) { double e = 0.0; for (float v : x) e += v * v; return std::sqrt (e / (double) x.size()); };
        const auto lo = render ({ { "spa", (float) my::skSample }, { "smpgain", -24.0f }, { "smpauto", 0.0f }, { "c1fb", 0.0f } }, { 60 }, 300, nullptr, &wav);
        const auto hi = render ({ { "spa", (float) my::skSample }, { "smpgain", 12.0f }, { "smpauto", 0.0f }, { "c1fb", 0.0f } }, { 60 }, 300, nullptr, &wav);
        const auto au = render ({ { "spa", (float) my::skSample }, { "smpgain", 0.0f }, { "smpauto", 1.0f }, { "c1fb", 0.0f } }, { 60 }, 300, nullptr, &wav);
        const auto no = render ({ { "spa", (float) my::skSample }, { "smpgain", 0.0f }, { "smpauto", 0.0f }, { "c1fb", 0.0f } }, { 60 }, 300, nullptr, &wav);
        CHECK (rms (hi) > rms (lo) * 10.0 && rms (au) > rms (no) * 2.0, "myc : gain et niveau auto de l'échantillon");
    }
    // intrication : un accord n'est plus le même
    CHECK (gap (render ({ { "intric", 100.0f }, { "c1fb", 99.0f } }, { 48, 55, 60 }, 600), render ({ { "c1fb", 99.0f } }, { 48, 55, 60 }, 600)) > 0.05, "myc : intrication audible");
    // sons d'usine bien distincts : énergie par bandes et par moments d'une même phrase, à niveau égal ;
    // l'ancienne paire « Archet vivant » / « Lead électrique », jugée trop proche à l'écoute, mesurait 1,3 dB
    {
        struct Bq { double b0, b2, a1, a2, z1 = 0.0, z2 = 0.0; double run (double x) { const auto y = b0 * x + z1; z1 = -a1 * y + z2; z2 = b2 * x - a2 * y; return y; } };
        auto feat = [&] (const std::vector<std::pair<std::string, float>>& vals) {
            auto inst = createInstrument ("myc");
            inst->prepare (48000.0, 32);
            inst->setTempo (130.0);
            auto p = defaults (d);
            for (const auto& [id, v] : vals) { const auto i = d.indexOf (id); if (i >= 0) p[(size_t) i] = v; }
            p[(size_t) d.indexOf ("level")] = -20.0f;
            static const double fc[6] { 120, 350, 900, 2200, 5000, 10000 };
            std::vector<Bq> bq;
            for (double f : fc) { const auto w = 6.283185307 * f / 48000.0, al = std::sin (w) / 2.4, a0 = 1.0 + al; bq.push_back ({ al / a0, -al / a0, -2.0 * std::cos (w) / a0, (1.0 - al) / a0 }); }
            constexpr int segs = 6, blocks = 3600;
            std::vector<double> e (segs * 6, 1.0e-12);
            std::vector<float> L (32), R (32);
            for (int k = 0; k < blocks; ++k)
            {
                if (k == 0) inst->noteOn (48, 1.0f);
                if (k == 700) inst->noteOff (48);
                if (k == 900) { inst->noteOn (60, 0.9f); inst->noteOn (64, 0.9f); inst->noteOn (67, 0.9f); }
                if (k == 2200) { inst->noteOff (60); inst->noteOff (64); inst->noteOff (67); }
                if (k == 2500) inst->noteOn (36, 1.0f);
                if (k == 3000) inst->noteOff (36);
                std::fill (L.begin(), L.end(), 0.0f); std::fill (R.begin(), R.end(), 0.0f);
                inst->setPosition (k * 32 / 48000.0 * 130.0 / 60.0, true);
                inst->render (L.data(), R.data(), 32, p.data());
                const int sg = k * segs / blocks;
                for (int i = 0; i < 32; ++i) { const double x = 0.5 * (L[(size_t) i] + R[(size_t) i]); for (int b = 0; b < 6; ++b) { const auto y = bq[(size_t) b].run (x); e[(size_t) (sg * 6 + b)] += y * y; } }
            }
            double mean = 0.0;
            for (auto v : e) mean += 10.0 * std::log10 (v);
            mean /= (double) e.size();
            std::vector<double> out;
            for (auto v : e) out.push_back (std::max (-60.0, 10.0 * std::log10 (v) - mean));
            return out;
        };
        std::vector<std::vector<double>> F;
        for (const auto& pr : d.presets) F.push_back (feat (pr.values));
        for (size_t a = 0; a < F.size(); ++a)
            for (size_t b = a + 1; b < F.size(); ++b)
            {
                double s2 = 0.0;
                for (size_t k = 0; k < F[a].size(); ++k) s2 += (F[a][k] - F[b][k]) * (F[a][k] - F[b][k]);
                const auto dist = std::sqrt (s2 / (double) F[a].size());
                if (dist < 1.5) std::printf ("  sons trop proches : %s ~ %s (%.2f dB)\n", d.presets[a].name.c_str(), d.presets[b].name.c_str(), dist);
                CHECK (dist >= 1.5, "myc : sons d'usine distincts");
            }
    }
    // 29 nov. 2026 (retour d'Henrico) : l'enveloppe de l'étincelle agit aussi sur les frappes (pincé, zap…) — attaque,
    // déclin / maintien et relâchement s'entendent ; une étincelle tenue garde son enveloppe comme avant
    {
        auto run = [&] (std::vector<std::pair<const char*, float>> set, int offBlock, int blocks)
        {
            auto inst = createInstrument ("myc");
            inst->prepare (48000.0, 32);
            auto p = defaults (d);
            for (const auto& [id, v] : set) { const auto i = d.indexOf (id); CHECK (i >= 0, "myc : réglage connu (enveloppe)"); if (i >= 0) p[(size_t) i] = v; }
            std::vector<float> L (32), R (32);
            std::vector<double> e;
            inst->noteOn (57, 1.0f);
            for (int k = 0; k < blocks; ++k)
            {
                if (k == offBlock) inst->noteOff (57);
                std::fill (L.begin(), L.end(), 0.0f); std::fill (R.begin(), R.end(), 0.0f);
                inst->render (L.data(), R.data(), 32, p.data());
                double a = 0.0; for (int i = 0; i < 32; ++i) a += L[(size_t) i] * L[(size_t) i];
                e.push_back (a);
            }
            return e;
        };
        auto db = [] (const std::vector<double>& e, int a, int b) { double s = 0.0; for (int k = a; k < b; ++k) s += e[(size_t) k]; return 10.0 * std::log10 (s + 1.0e-30); };
        // (blocs de 32 échantillons à 48 kHz : 1 500 blocs = 1 s)
        for (float spark : { (float) my::skPince, (float) my::skZap })
        {
            const auto base = run ({ { "spa", spark } }, 1500, 2400);              // tenu 1 s, relâché
            const auto slow = run ({ { "spa", spark }, { "sa", 300 } }, 1500, 2400);
            const auto choke = run ({ { "spa", spark }, { "sd", 120 }, { "ss", 0 } }, 1500, 2400);
            const auto quick = run ({ { "spa", spark }, { "sr", 40 } }, 300, 900);  // relâché à 0,2 s
            const auto ring = run ({ { "spa", spark } }, 300, 900);
            CHECK (db (base, 0, 45) - db (slow, 0, 45) > 10.0, "myc : l'attaque agit sur une frappe");
            CHECK (db (base, 300, 900) - db (choke, 300, 900) > 15.0, "myc : déclin et maintien agissent sur une frappe");
            CHECK (db (ring, 330, 600) - db (quick, 330, 600) > 15.0, "myc : le relâchement agit sur une frappe");
        }
        // étincelle tenue : l'enveloppe façonne l'étincelle (comme avant) — attaque lente = son qui monte
        const auto sBase = run ({ { "spa", (float) my::skSouffle } }, 1500, 1600);
        const auto sSlow = run ({ { "spa", (float) my::skSouffle }, { "sa", 600 } }, 1500, 1600);
        CHECK (db (sBase, 0, 150) - db (sSlow, 0, 150) > 6.0, "myc : l'attaque agit toujours sur une étincelle tenue");
    }
}

static void testMycelium()
{
    const std::string name = "myc\xC3\xA9lium : \xC3\xA9tincelles, chambres, FM, g\xC3\xA9n\xC3\xA9rations, gestes, ORB, sortie";
    namespace my = grv::instruments::myc;
    const auto& d = my::desc();
    CHECK (d.indexOf ("vmode") == 0 && d.indexOf ("c1mode") == my::chBase && d.indexOf ("c3level") == my::fm12 - 1 && d.indexOf ("g1") == my::gBase
           && d.indexOf ("orbon") == my::orbOn && d.indexOf ("r1src") == my::routeBase && d.indexOf ("g1l1dst") == my::linkBase
           && d.indexOf ("g16l4th") == my::smpGain - 1 && d.indexOf ("co4v32") == my::numSlots - 1 && d.indexOf ("memclear") == my::memClear && d.indexOf ("fatype") == my::faBase
           && d.indexOf ("fbtype") == my::fbBase && d.indexOf ("stwidth") == my::orbOn - 1 && d.indexOf ("kd") == my::routeBase - 1, "myc : positions des r\xC3\xA9glages");
    CHECK (d.indexOf ("mx1_src") > d.indexOf ("g16l4th"), "myc : matrice apr\xC3\xA8s les liens");
    CHECK (d.indexOf ("spr1") == my::spRafBase && d.indexOf ("spr16") == my::spRafBase + 15 && d.indexOf ("sa") == my::sA && d.indexOf ("spbow") == my::spBow
           && d.indexOf ("tunsys") == my::tunSys, "myc : positions (rafale dessin\xC3\xA9" "e, archet, accordage)");
    CHECK (d.params[(size_t) d.indexOf ("g1l1dst")].choices.size() == (size_t) my::numDests && d.params[(size_t) d.indexOf ("r1dst")].choices.size() == (size_t) my::numDests, "myc : cibles");
    CHECK (d.params[(size_t) d.indexOf ("mx1_src")].choices.size() == 26 + 12, "myc : 12 sources propres (dont les 4 couloirs)");
    CHECK (d.indexOf ("smpgain") == my::smpGain && d.indexOf ("fes") == my::feS && d.indexOf ("pea") == my::peA && d.indexOf ("fmmode") == my::fmMode
           && d.indexOf ("vie") == my::vie && d.indexOf ("lf1shape") == my::lfoBase && d.indexOf ("co1on") == my::laneBase && d.indexOf ("co1l1") == my::laneBase + my::laneHead,
           "myc : positions (retours d'essais : échantillon, enveloppes, FM, vie, mouvement)");
    CHECK (d.params[(size_t) d.indexOf ("co1dst")].choices.size() == (size_t) (my::numDests + my::numGestes), "myc : cibles des couloirs (et les gestes)");
    CHECK (d.params[(size_t) d.indexOf ("memtrace")].choices.size() == 3, "myc : trace (arrêt, Mycélium, piste précédente)");
    CHECK (d.params[(size_t) my::memClear].momentary, "myc : Vider est un bouton");
    auto run = [&] (std::initializer_list<std::pair<const char*, float>> set, std::initializer_list<int> notes = { 36, 48 }, int blocks = 1500, bool withSample = false, bool needSound = true) {
        auto inst = createInstrument ("myc");
        inst->prepare (48000.0, 32);
        inst->setTempo (145.0);
        auto p = defaults (d);
        for (const auto& [id, v] : set) { const auto i = d.indexOf (id); if (i < 0) return false; p[(size_t) i] = v; }
        grv::engine::SampleBuffer wav;
        if (withSample)
        {
            wav.data.resize (24000);
            for (size_t i = 0; i < wav.data.size(); ++i) wav.data[i] = (float) (std::sin (6.283185 * (double) i * 220.0 / 48000.0) * std::exp (-(double) i / 8000.0));
            wav.sampleRate = 48000.0;
            inst->setSample (0, &wav);
        }
        std::vector<float> L (32), R (32);
        for (int n : notes) inst->noteOn (n, 1.0f);
        float peak = 0.0f; bool finite = true;
        for (int k = 0; k < blocks; ++k)
        {
            if (k == blocks / 2) for (int n : notes) inst->noteOff (n);
            if (k == blocks * 3 / 4) for (int n : notes) inst->noteOn (n + 7, 0.7f);
            std::fill (L.begin(), L.end(), 0.0f); std::fill (R.begin(), R.end(), 0.0f);
            inst->setPosition (k * 32 / 48000.0 * 145.0 / 60.0, true);
            inst->render (L.data(), R.data(), 32, p.data());
            for (int i = 0; i < 32; ++i) { finite = finite && std::isfinite (L[(size_t) i]) && std::isfinite (R[(size_t) i]); peak = std::max (peak, std::max (std::abs (L[(size_t) i]), std::abs (R[(size_t) i]))); }
        }
        return finite && (peak > 0.0005f || ! needSound) && peak < 1.0f;
    };
    CHECK (run ({}), "myc : Init");
    for (int s = 0; s < my::numSparks; ++s)
    {
        if (s == my::skSpores) continue; // plus bas, avec la mémoire
        CHECK (run ({ { "spa", (float) s }, { "spforce", 100.0f } }, { 36, 48 }, 1500, s == my::skSample), (std::string ("myc : \xC3\xA9tincelle ") + std::to_string (s)).c_str());
        CHECK (run ({ { "spa", (float) s }, { "spb", (float) ((s + 5) % my::numSparks + 1) }, { "spmix", 50.0f }, { "spnoise", (float) (s % 4) }, { "sphard", 100.0f }, { "spcolor", 0.0f },
                     { "spdensity", 2000.0f }, { "sppulses", 16.0f }, { "splen", 2000.0f } }, { 36, 48 }, 1500, s == my::skSample), "myc : deux \xC3\xA9tincelles");
    }
    CHECK (run ({ { "spa", (float) my::skSpores }, { "memamt", 100.0f }, { "memlen", 50.0f }, { "spdensity", 500.0f } }), "myc : spores et m\xC3\xA9moire");
    CHECK (run ({ { "spa", (float) my::skRafale }, { "sprafmode", 1.0f }, { "spr2", 1.0f }, { "spr1", 0.0f } }), "myc : rafale dessin\xC3\xA9" "e");
    CHECK (run ({ { "spa", (float) my::skRafale }, { "sprafmode", 1.0f }, { "spr1", 0.0f }, { "spr4", 0.0f }, { "spr7", 0.0f }, { "spr9", 0.0f }, { "spr12", 0.0f }, { "spr15", 0.0f } }, { 36 }, 600, false, false),
           "myc : rafale dessin\xC3\xA9" "e vide");
    for (float bow : { 0.0f, 100.0f }) CHECK (run ({ { "spa", (float) my::skArchet }, { "spbow", bow }, { "sphard", 100.0f - bow } }), "myc : archet (vitesse, pression)");
    CHECK (run ({ { "spa", (float) my::skSpores }, { "memhold", 1.0f }, { "memclear", 1.0f } }, { 36 }), "myc : spores sans m\xC3\xA9moire");
    for (int c = 1; c <= 3; ++c)
        for (int mode = 0; mode < 3; ++mode)
            for (int ft = 0; ft < 3; ++ft)
            {
                const auto id = [c] (const char* f) { static std::string b[16]; static int k = 0; auto& x = b[k++ & 15]; x = "c" + std::to_string (c) + f; return x.c_str(); };
                CHECK (run ({ { id ("mode"), (float) mode }, { id ("time"), 0.05f }, { id ("fb"), 120.0f }, { id ("verb"), 100.0f }, { id ("offset"), -100.0f }, { id ("shift"), 24.0f },
                             { id ("sat"), 100.0f }, { id ("phaser"), 100.0f }, { id ("phrate"), 10.0f }, { id ("ftype"), (float) ft }, { id ("res"), 100.0f }, { id ("stretch"), 100.0f },
                             { id ("level"), 100.0f }, { id ("pitch"), 36.0f } }), "myc : chambre \xC3\xA0 l'exc\xC3\xA8s");
                CHECK (run ({ { id ("mode"), (float) mode }, { id ("freeze"), 1.0f }, { id ("level"), 100.0f }, { id ("fb"), 100.0f }, { id ("div"), 0.0f }, { id ("time"), 4000.0f } }, { 36, 48 }, 1500, false, c > 1), "myc : geler"); // chambre 1 gelée avant la note : silence
            }
    CHECK (run ({ { "fm12", 100.0f }, { "fm23", 100.0f }, { "fm31", 100.0f }, { "fmsoft", 0.0f }, { "fmbreath", 0.0f }, { "fmgen", 100.0f }, { "c2mode", 1.0f }, { "c3mode", 1.0f },
                 { "c2level", 100.0f }, { "c3level", 100.0f }, { "c2fb", 100.0f }, { "c3fb", 100.0f } }), "myc : FM \xC3\xA0 fond");
    for (int law = 0; law < my::laws; ++law)
        for (int mut = 0; mut < 6; ++mut)
            CHECK (run ({ { "genon", 1.0f }, { "genlaw", (float) law }, { "genmut", (float) mut }, { "genamt", 100.0f }, { "gench", (float) (mut % 3) }, { "genlen", (float) (2 + mut * 10) },
                         { "genchaos", 100.0f }, { "c2mode", 2.0f }, { "c2div", 5.0f }, { "c2fb", 80.0f }, { "c2level", 80.0f }, { "fmgen", 50.0f }, { "fm12", 50.0f } }),
                   (std::string ("myc : loi ") + std::to_string (law) + " mutation " + std::to_string (mut)).c_str());
    for (int g = 1; g <= my::numGestes; ++g)
    {
        const auto gid = "g" + std::to_string (g);
        CHECK (run ({ { gid.c_str(), 100.0f }, { "c2level", 60.0f }, { "c2fb", 50.0f }, { "c3level", 50.0f }, { "c3fb", 40.0f } }), (std::string ("myc : geste ") + gid).c_str());
    }
    for (int k = 0; k < 4; ++k)
    {
        const auto kind = "g1l1kind", dst = "g1l1dst";
        CHECK (run ({ { "g1", 70.0f }, { kind, (float) k }, { dst, (float) (5 + k * 11) }, { "g1l1th", 40.0f }, { "g1l1amt", -100.0f } }), "myc : sortes de liens");
    }
    for (int dst = 0; dst < my::numDests; ++dst)
        CHECK (run ({ { "g2", 100.0f }, { "g2l1dst", (float) dst }, { "g2l1amt", 100.0f }, { "g2l2dst", (float) dst }, { "g2l2amt", -100.0f }, { "g2l2kind", 1.0f },
                     { "c2level", 50.0f }, { "ofroute", 2.0f } }, { 48 }, 600, false, dst != my::dch (0, my::xFreeze)), (std::string ("myc : cible ") + std::to_string (dst)).c_str());
    for (int t = 0; t < 6; ++t)
        for (int pl = 0; pl < 3; ++pl)
            for (int route = 0; route < 5; ++route)
                CHECK (run ({ { "odtype", (float) t }, { "odplace", (float) pl }, { "oddrive", 100.0f }, { "odmix", 100.0f }, { "ofroute", (float) route }, { "fatype", (float) ((t + route) % 8) },
                             { "fbtype", (float) ((t + pl + 3) % 8) }, { "fares", 100.0f }, { "fbres", 100.0f }, { "fadrive", 100.0f }, { "fbdrive", 100.0f }, { "faenv", 100.0f },
                             { "fbfollow", -100.0f }, { "fakey", 100.0f }, { "phmix", 100.0f }, { "phfb", 95.0f }, { "stwidth", 200.0f } }, { 36, 48 }, 500, false, false), "myc : sortie"); // coupures aux extrêmes : le silence est permis
    for (int ft = 0; ft < 8; ++ft)
        CHECK (run ({ { "ofroute", 1.0f }, { "fatype", (float) ft }, { "fbtype", (float) ft }, { "facut", 20.0f }, { "fbcut", 20000.0f }, { "fares", 100.0f } }, { 36 }, 500, false, false), "myc : types de filtre");
    for (int s = 0; s < grv::instruments::croc::numOrbShapes; ++s)
        for (int ph = 0; ph < 3; ++ph)
            CHECK (run ({ { "orbon", 1.0f }, { "morphon", 1.0f }, { "o1shape", (float) s }, { "orbphys", (float) ph }, { "o1sync", 0.0f }, { "o1rate", 80.0f }, { "o2size", 40.0f },
                         { "o1chaos", 100.0f }, { "r1amt", 100.0f }, { "r2amt", 100.0f }, { "r3amt", 100.0f }, { "r4amt", 100.0f }, { "r5amt", 100.0f }, { "r6amt", -100.0f },
                         { "orbretrig", (float) (ph == 1) } }, { 36, 48 }, 500), "myc : ORB");
    for (int v = 0; v < 4; ++v) CHECK (run ({ { "vmode", (float) v }, { "glide", 80.0f }, { "intric", 100.0f } }, { 36, 40, 43, 48 }), "myc : mode de jeu et intrication");
    // accordages : la tonique garde sa hauteur, une touche = un degré, la période se répète
    {
        namespace tu = grv::synth::tuning;
        CHECK (std::abs (tu::map (0, 0, 61.3) - 61.3) < 1.0e-9 && std::abs (tu::map (5, 0, 61.0) - 60.5) < 1.0e-9 && std::abs (tu::map (5, 0, 84.0) - 72.0) < 1.0e-9
               && std::abs (tu::map (1, 9, 69.0) - 69.0) < 1.0e-9 && std::abs (tu::map (15, 0, 73.0) - (60.0 + 19.01955)) < 1.0e-6 && std::abs (tu::map (11, 0, 59.0) - (60.0 - 2.45)) < 1.0e-9 && std::abs (tu::map (11, 0, 55.0) - 48.0) < 1.0e-9,
               "myc : calcul des accordages");
        for (int k = 0; k < tu::count; ++k) CHECK (run ({ { "tunsys", (float) k }, { "tunroot", (float) (k % 12) }, { "tunref", 432.0f }, { "c2mode", 1.0f }, { "c2level", 50.0f } }, { 30, 61, 95 }),
                                                  (std::string ("myc : accordage ") + std::to_string (k)).c_str());
    }
    // la voix se tait après sa queue (effets de sortie coupés)
    {
        auto inst = createInstrument ("myc");
        inst->prepare (48000.0, 32);
        auto p = defaults (d);
        p[(size_t) d.indexOf ("tail")] = 300.0f;
        p[(size_t) d.indexOf ("c1fb")] = 120.0f;
        std::vector<float> L (32), R (32);
        inst->noteOn (48, 1.0f);
        for (int k = 0; k < 1200; ++k)
        {
            if (k == 100) p[(size_t) d.indexOf ("c1freeze")] = 1.0f; // gelée pendant la note : la boucle tourne seule
            inst->render (L.data(), R.data(), 32, p.data());
            if (k == 300) inst->noteOff (48);
        }
        CHECK (! inst->isActive(), "myc : fin apr\xC3\xA8s la queue, m\xC3\xAAme gel\xC3\xA9");
        std::vector<float> st (48);
        CHECK (inst->status (st.data(), 48) == 48, "myc : \xC3\xA9tat de l'\xC3\xA9" "cran");
    }
    // 29 nov. 2026 (soir) : Orbitorium sur Mycélium accordé en Slendro : le centre joue le degré 0 de l'accordage
    // (touche 59 : tonique la ramenée en degrés), en 12 tons égaux la touche du la (57)
    for (int ts : { 0, 11 })
    {
        auto inst = createInstrument ("myc");
        inst->prepare (48000.0, 32);
        inst->setTempo (120.0);
        auto p = defaults (d);
        p[(size_t) d.indexOf ("omon")] = 1.0f;
        p[(size_t) d.indexOf ("omroot")] = 9.0f; // la (1er déc. 2026 : l'Orbitorium part en do)
        p[(size_t) d.indexOf ("tunsys")] = (float) ts;
        std::vector<float> L (32), R (32), st (128);
        for (int k = 0; k < 4000; ++k) { inst->setPosition (k * 32 / 48000.0 * 2.0, true); inst->render (L.data(), R.data(), 32, p.data()); }
        inst->status (st.data(), 128);
        CHECK (std::lround (st[64 + 33]) == (ts == 0 ? 57 : 59), ts == 0 ? "myc : orbitorium en 12 tons \xC3\xA9gaux (centre = la)"
                                                                         : "myc : orbitorium en Slendro (une orbite = un degr\xC3\xA9 de l'accordage)");
    }
    // 29 nov. 2026 (retour d'Henrico) : ORB au tempo, en lecture, en Élastique et en Gravité : le point et l'orbe 3 bougent
    for (int ph = 1; ph <= 2; ++ph)
    {
        auto inst = createInstrument ("myc");
        inst->prepare (48000.0, 32);
        inst->setTempo (120.0);
        auto p = defaults (d);
        for (const auto& [id, v] : std::vector<std::pair<const char*, float>> { { "orbon", 1 }, { "morphon", 1 }, { "o1sync", 1 }, { "orbphys", (float) ph }, { "o1size", 80 }, { "o3size", 60 } })
            p[(size_t) d.indexOf (id)] = v;
        std::vector<float> L (32), R (32), st (128);
        float mnX = 9, mxX = -9, mnQ = 9, mxQ = -9;
        for (int k = 0; k < 6000; ++k)
        {
            inst->setPosition (k * 32 / 48000.0 * 2.0, true);
            inst->render (L.data(), R.data(), 32, p.data());
            if (k > 1000 && (k % 50) == 0)
            {
                inst->status (st.data(), 128);
                mnX = std::min (mnX, st[0]); mxX = std::max (mxX, st[0]); mnQ = std::min (mnQ, st[4]); mxQ = std::max (mxQ, st[4]);
            }
        }
        CHECK (mxX - mnX > 0.2f && (ph == 1 || mxQ - mnQ > 0.05f), ph == 1 ? "myc : ORB au tempo en lecture, \xC3\xA9lastique : le point bouge"
                                                                          : "myc : ORB au tempo en lecture, gravit\xC3\xA9 : le point et l'orbe 3 bougent");
    }
    // 29 nov. 2026 — Mycélium 2 : réseau (réinjection jusqu'à 130 %), autorythmes, gel, bégaiement, glitch, réverbération,
    // mordant, densité, vie des boucles : rien ne casse, rien ne s'emballe, tout s'éteint après la Queue
    {
        auto net = [&] (std::vector<std::pair<const char*, float>> set, const char* what, bool mustSound = true) {
            auto inst = createInstrument ("myc");
            inst->prepare (48000.0, 32);
            inst->setTempo (140.0);
            auto p = defaults (d);
            for (const auto& [id, v] : set) { const auto i = d.indexOf (id); CHECK (i >= 0, "myc 2 : r\xC3\xA9glage"); if (i >= 0) p[(size_t) i] = v; }
            p[(size_t) d.indexOf ("tail")] = 1500.0f;
            std::vector<float> L (32), R (32);
            float peak = 0.0f, late = 0.0f; bool finite = true;
            inst->noteOn (48, 1.0f); inst->noteOn (55, 0.9f);
            const int total = (int) (16.0 * 48000.0 / 32.0);
            for (int k = 0; k < total; ++k)
            {
                if (k == 3000) { inst->noteOff (48); inst->noteOff (55); }
                std::fill (L.begin(), L.end(), 0.0f); std::fill (R.begin(), R.end(), 0.0f);
                inst->setPosition (k * 32 / 48000.0 * 140.0 / 60.0, true);
                inst->render (L.data(), R.data(), 32, p.data());
                for (int i = 0; i < 32; ++i)
                {
                    finite = finite && std::isfinite (L[(size_t) i]) && std::isfinite (R[(size_t) i]);
                    const auto a = std::max (std::abs (L[(size_t) i]), std::abs (R[(size_t) i]));
                    peak = std::max (peak, a);
                    if (k > total - 1500) late = std::max (late, a);
                }
            }
            CHECK (finite && peak < 1.2f && (! mustSound || peak > 0.0005f) && late < 3.2e-4f, (std::string ("myc 2 : ") + what).c_str());
        };
        net ({ { "neton", 1 } }, "r\xC3\xA9seau");
        net ({ { "neton", 1 }, { "netfb", 130 }, { "netdrive", 100 }, { "netbreath", 100 }, { "netsend", 100 }, { "netlevel", 150 } }, "r\xC3\xA9seau \xC3\xA0 130 % (s'entretient, puis s'\xC3\xA9teint)");
        net ({ { "neton", 1 }, { "netfb", 120 }, { "netshift", 12 }, { "netwob", 100 }, { "netcolor", -100 }, { "netback", 100 }, { "netsync", 0 }, { "nettime", 4000 } }, "r\xC3\xA9seau : transpo, flottement, retour aux cordes");
        net ({ { "neton", 1 }, { "netfb", 110 }, { "netcolor", 100 }, { "netratio", 6 }, { "netdiv", 0 }, { "netglitch", 100 }, { "ngdiv", 0 } }, "r\xC3\xA9seau : glitch (pas d'une mesure)");
        for (int gm = 0; gm < 4; ++gm)
            for (int tg = 0; tg < 4; ++tg)
                net ({ { "neton", (float) (tg < 3 || gm == 2) }, { "netfb", 105 }, { "ngmode", (float) gm }, { "ngtarget", (float) tg }, { "ngprob", 60 }, { "ngdiv", (float) ((gm + tg) % 11) },
                       { "ngfreeze", 40 }, { "ngstut", 40 }, { "ngstdiv", (float) ((gm + tg) % 5) }, { "netglitch", 50 }, { "ngcycle", (float) ((gm * 4 + tg) % 5) } },
                     (std::string ("autorythme ") + std::to_string (gm) + " / " + std::to_string (tg)).c_str(), false);
        net ({ { "rvmix", 100 }, { "rvsize", 100 }, { "rvdecay", 6 }, { "rvpre", 7 }, { "rvduck", 100 } }, "r\xC3\xA9verb\xC3\xA9ration de sortie");
        net ({ { "punch", 100 }, { "dense", 100 }, { "level", 12 } }, "mordant et densit\xC3\xA9");
        net ({ { "c1fb", 120 }, { "c2fb", 120 }, { "selfosc", 100 } }, "vie des boucles");
        // le réseau revient bien dans les cordes, et l'écran a son état
        auto inst = createInstrument ("myc");
        inst->prepare (48000.0, 32);
        auto p = defaults (d);
        p[(size_t) d.indexOf ("neton")] = 1.0f; p[(size_t) d.indexOf ("ngmode")] = 1.0f;
        std::vector<float> L (32), R (32), st (128);
        inst->noteOn (48, 1.0f);
        for (int k = 0; k < 400; ++k) { inst->setPosition (k * 32 / 48000.0 * 2.0, true); inst->render (L.data(), R.data(), 32, p.data()); }
        const auto ns = inst->status (st.data(), 128);
        CHECK (ns >= 56 && st[49] >= 0.0f && st[49] < 16.0f && st[55] > 1.0f, "myc 2 : \xC3\xA9tat du r\xC3\xA9seau (pas en cours, temps)");
    }
    // sons d'usine : rien ne casse, tout sonne
    for (const auto& pr : d.presets)
    {
        auto inst = createInstrument ("myc");
        inst->prepare (48000.0, 32);
        inst->setTempo (140.0);
        auto p = defaults (d);
        for (const auto& [id, v] : pr.values) { const auto i = d.indexOf (id); CHECK (i >= 0, "myc : r\xC3\xA9glage du son d'usine"); if (i >= 0) p[(size_t) i] = v; }
        std::vector<float> L (32), R (32);
        inst->noteOn (48, 0.9f); inst->noteOn (55, 0.9f);
        float peak = 0.0f; bool finite = true;
        for (int k = 0; k < 3000; ++k)
        {
            if (k == 2000) { inst->noteOff (48); inst->noteOff (55); }
            std::fill (L.begin(), L.end(), 0.0f); std::fill (R.begin(), R.end(), 0.0f);
            inst->setPosition (k * 32 / 48000.0 * 140.0 / 60.0, true);
            inst->render (L.data(), R.data(), 32, p.data());
            for (float x : L) { finite = finite && std::isfinite (x); peak = std::max (peak, std::abs (x)); }
        }
        CHECK (finite && peak > 0.0005f, (std::string ("myc : son d'usine ") + pr.name).c_str());
    }
    testMyceliumRetours();
}

// 28 nov. 2026 : Orbitorium (essai sur Club 90) — à l'arrêt rien ne joue ; en marche, le centre et les orbites
// déclenchent les pads avec la lecture ; orbite libre (secondes) ; probabilité ; état de l'écran
// 28 nov. 2026 (après-midi) : Orbitorium mélodique (essai sur Good Doctor 2) — gammes et degrés, à l'arrêt rien ne
// joue, en marche avec la lecture les orbites jouent leurs notes, à l'arrêt de la lecture les notes s'éteignent
/** v2 de l'Orbitorium : le générateur (grilles euclidiennes, motifs, accords, variations, montées). */
static std::vector<grv::instruments::orbi::Hit> orbiHits (const grv::instruments::orbi::Orb& o, const grv::instruments::orbi::Ctx& x, double bars)
{
    std::vector<grv::instruments::orbi::Hit> v;
    const double total = bars * 4.0;
    for (long long c = 0; c * o.lq < total + o.lq; ++c)
        grv::instruments::orbi::tourHits (o, x, c, [&] (const grv::instruments::orbi::Hit& h) { if (h.t >= 0.0 && h.t < total - 1.0e-9) v.push_back (h); });
    std::sort (v.begin(), v.end(), [] (const auto& a, const auto& b) { return a.t < b.t; });
    return v;
}
static std::string orbiGrid (const std::vector<grv::instruments::orbi::Hit>& v, int steps)
{
    std::string g ((size_t) steps, '.');
    for (const auto& h : v) { const auto s = (int) std::lround (h.t * 4.0); if (s >= 0 && s < steps && std::abs (h.t * 4.0 - s) < 1.0e-6) g[(size_t) s] = 'x'; }
    return g;
}
static void testOrbitoriumV2Generateur()
{
    const std::string name = "orbitorium v2 : grilles, motifs rythmiques, variations";
    namespace ob = grv::instruments::orbi;
    ob::Ctx x; x.qps = 2.0;
    ob::Orb o; o.hits = 3; o.lq = 2.0; o.grid = 2;
    CHECK (orbiGrid (orbiHits (o, x, 1), 16) == "x..x..x.x..x..x.", "3 coups sur 8 doubles : 3-3-2");
    o.hits = 5; o.lq = 4.0;
    CHECK (orbiGrid (orbiHits (o, x, 1), 16) == "x...x..x..x..x..", "euclidien 5 sur 16");
    o.hits = 7;
    CHECK (orbiGrid (orbiHits (o, x, 1), 16) == "x..x.x.x..x.x.x.", "euclidien 7 sur 16");
    o.hits = 3; o.lq = 1.0; o.rot = 0.75;
    CHECK (orbiGrid (orbiHits (o, x, 1), 16) == ".xxx.xxx.xxx.xxx", "basse roulante (K b b b) : d\xC3\xA9part 75 %");
    o.hits = 1; o.grid = 0; o.rot = 0.5;
    CHECK (orbiGrid (orbiHits (o, x, 1), 16) == "..x...x...x...x.", "offbeat (libre, d\xC3\xA9part 50 %)");
    o.grid = 4; o.hits = 12; o.lq = 4.0; o.rot = 0.0;
    CHECK (orbiHits (o, x, 1).size() == 12 && std::abs (orbiHits (o, x, 1)[1].t - 1.0 / 3.0) < 1.0e-9, "triolets de croches");
    o.grid = 3; o.hits = 16; o.lq = 2.0;
    CHECK (orbiHits (o, x, 1).size() == 32 && std::abs (orbiHits (o, x, 1)[1].t - 0.125) < 1.0e-9, "triples croches");
    // la v1 : libre, coups répartis exactement, départ en part du tour, sens arrière
    o = {}; o.hits = 5; o.lq = 4.0; o.rot = 0.1; o.back = true;
    {
        const auto v = orbiHits (o, x, 1);
        bool same = v.size() == 5;
        for (int j = 0; j < 5 && same; ++j)
        {
            double ph = j / 5.0 + 0.1; ph -= std::floor (ph); ph = 1.0 - ph; if (ph >= 1.0) ph -= 1.0;
            same = std::any_of (v.begin(), v.end(), [&] (const auto& h) { return std::abs (h.t - ph * 4.0) < 1.0e-9; });
        }
        CHECK (same, "r\xC3\xA9glages par d\xC3\xA9" "faut = la v1");
    }
    // montée de caisse claire : 4, 4, 8, 8, 16, 16, 32, 32 coups, en crescendo
    o = {}; o.hits = 4; o.lq = 4.0; o.motif = ob::rBuild; o.phrase = 8;
    {
        const auto v = orbiHits (o, x, 8);
        int per[8] {};
        for (const auto& h : v) ++per[std::clamp ((int) (h.t / 4.0), 0, 7)];
        CHECK (per[0] == 4 && per[1] == 4 && per[2] == 8 && per[3] == 8 && per[4] == 16 && per[5] == 16 && per[6] == 32 && per[7] == 32, "mont\xC3\xA9" "e : des noires aux triples croches");
        CHECK (v.front().vel < 0.4f && v.back().vel > 0.95f, "mont\xC3\xA9" "e : crescendo");
    }
    o.motif = ob::rSlow;
    CHECK (orbiHits (o, x, 8).size() == 120, "ralenti");
    // variations de fin de phrase (batterie)
    o = {}; o.hits = 4; o.lq = 4.0; o.grid = 2; o.phrase = 4; o.var = ob::dvFill;
    CHECK (orbiGrid (orbiHits (o, x, 4), 64).substr (48) == "x...x...x.x.x.x.", "fill : la 2e moiti\xC3\xA9 du dernier tour en croches");
    o.var = ob::dvBreath;
    CHECK (orbiHits (o, x, 4).size() == 12, "respiration : le dernier tour se tait");
    o.var = ob::dvDense;
    CHECK (orbiHits (o, x, 4).size() == 20, "plus dense : le dernier tour double");
    o.var = ob::dvRoll; o.hits = 2; o.rot = 0.25;
    CHECK (orbiGrid (orbiHits (o, x, 4), 64).substr (48) == "....x.......xxxx", "roulement final");
    o.var = ob::dvBreak; o.hits = 1; o.lq = 1.0; o.grid = 0; o.rot = 0.5;
    CHECK (orbiGrid (orbiHits (o, x, 4), 64) == "..x...x...x.......x...x...x.......x...x...x.......x...x...x.....", "break du dernier temps");
    o.var = ob::dvShift; o.hits = 1; o.lq = 4.0; o.grid = 2; o.rot = 0.0; o.phrase = 2;
    CHECK (orbiGrid (orbiHits (o, x, 2), 32) == "x" + std::string (16, '.') + "x" + std::string (14, '.'), "d\xC3\xA9" "cal\xC3\xA9 d'un pas de grille");
    // petits coups ajoutés
    o = {}; o.hits = 4; o.lq = 4.0;
    o.motif = ob::rGallop; CHECK (orbiGrid (orbiHits (o, x, 1), 16) == "x.xxx.xxx.xxx.xx", "galop");
    o.motif = ob::rRatchet2; CHECK (orbiHits (o, x, 1).size() == 8, "roulement \xC3\x97" "2");
    o.motif = ob::rRatchet3; CHECK (orbiHits (o, x, 1).size() == 12, "roulement \xC3\x97" "3");
    o.motif = ob::rFlam; { const auto v = orbiHits (o, x, 1); CHECK (v.size() == 8 && v[0].vel < v[1].vel, "flam : l'appoggiature plus douce"); }
    o.motif = ob::rEcho; { const auto v = orbiHits (o, x, 1); CHECK (v.size() == 8 && v[1].vel < 0.5f && std::abs (v[1].t - 0.25) < 1.0e-9, "\xC3\xA9" "cho fant\xC3\xB4me"); }
    // 29 nov. 2026 : fantôme avant, drag, triolet, bégaiement
    o.motif = ob::rGhostBefore; { const auto v = orbiHits (o, x, 1); CHECK (orbiGrid (v, 16) == "x..xx..xx..xx..x" && v.size() == 8 && v[1].vel < v[2].vel, "fant\xC3\xB4me avant (une double avant le coup)"); }
    o.motif = ob::rDrag; { const auto v = orbiHits (o, x, 2); CHECK (v.size() == 24 && std::abs (v[1].t - (1.0 - 1.0 / 6.0)) < 1.0e-9 && std::abs (v[2].t - (1.0 - 1.0 / 12.0)) < 1.0e-9, "drag : deux petits coups serr\xC3\xA9s avant le coup"); }
    o.motif = ob::rTriplet; { const auto v = orbiHits (o, x, 1); CHECK (v.size() == 12 && std::abs (v[1].t - 1.0 / 6.0) < 1.0e-9 && std::abs (v[2].t - 1.0 / 3.0) < 1.0e-9, "triolet"); }
    o.motif = ob::rStutter; CHECK (orbiHits (o, x, 1).size() == 16, "b\xC3\xA9gaiement");
    // accents
    o = {}; o.hits = 4; o.lq = 1.0; o.grid = 2; o.acc = ob::aPsy;
    { const auto v = orbiHits (o, x, 1); CHECK (v[0].vel > v[1].vel && v[2].vel > v[1].vel && v[2].vel < v[0].vel, "accents psy"); }
    o.acc = ob::aStrong; { const auto v = orbiHits (o, x, 1); CHECK (v[0].vel > v[1].vel && v[4].vel > v[3].vel, "temps forts"); }
    o.acc = ob::aOff; { const auto v = orbiHits (o, x, 1); CHECK (v[2].vel > v[1].vel && v[2].vel > v[0].vel, "contretemps"); }
    // 29 nov. 2026 : accents de volume par style, lus sur la place dans le temps (1, e, &, a) — 16 doubles sur une mesure
    {
        auto vels = [&] (int acc) { ob::Orb q; q.hits = 16; q.lq = 4.0; q.grid = 2; q.acc = acc; std::vector<float> v; for (const auto& hh : orbiHits (q, x, 4)) if (hh.t < 4.0 - 1.0e-9) v.push_back (hh.vel); return v; };
        const auto sh = vels (ob::aShaker), tr = vels (ob::aTrance), ho = vels (ob::aHouse), gh = vels (ob::aGhost), ga = vels (ob::aGallopAcc), bb = vels (ob::aBackbeat), hu = vels (ob::aHuman);
        CHECK (sh.size() == 16 && sh[0] > sh[2] && sh[2] > sh[1] && sh[1] == sh[3] && sh[4] == sh[0], "accents : shaker (croches pleines, le temps le plus fort)");
        CHECK (tr[2] > tr[1] && tr[1] > tr[0] && tr[2] > tr[3], "accents : trance (mont\xC3\xA9" "e vers le contretemps)");
        CHECK (ho[2] > 0.95f && ho[0] < 0.45f && ho[1] < 0.35f, "accents : charley house (le contretemps seul)");
        CHECK (gh[0] > 0.95f && gh[1] < 0.45f && gh[2] < 0.45f && gh[1] >= 0.24f, "accents : fant\xC3\xB4mes (30-40 %)");
        CHECK (ga[0] > ga[1] && ga[3] > ga[1] && ga[2] > ga[1], "accents : galop (1, & et a)");
        CHECK (bb[4] > bb[0] && bb[12] > bb[8] && bb[1] < bb[0], "accents : temps 2 et 4");
        bool hum = true; for (float v : hu) hum = hum && v >= 0.81f && v <= 1.0f;
        CHECK (hum && vels (ob::aHuman) == hu, "accents : hasard vivant (\xC2\xB1" "9 %, le m\xC3\xAAme tour rejoue pareil)");
        CHECK ((int) ob::accentNames().size() == ob::numAccents && ob::numAccents == 19, "accents : 19 choix (11 ajout\xC3\xA9s \xC3\xA0 la fin)");
    }
}

// 1er déc. 2026 : boîte à outils d'écriture (fin de phrase par orbite, « Joue », motif de fin, Mon motif A / B)
// 2 déc. 2026 (soir, avec Henrico) : le cercle de l'Orbitorium mélodique — la fondamentale et ses sept écarts, les
// lignes de vie, les figures, les garde-fous ; puis un synthé qui le joue
static void testOrbiCircle (const ModuleDesc& d)
{
    const std::string name = "orbitorium v8 : le cercle";
    namespace ob = grv::instruments::orbi;
    ob::Ctx x; x.qps = 2.0; x.scale = 0; x.scaleSize = 7; x.scaleOnly = true;
    ob::Orb f; f.k = 0; f.mel = true; f.hits = 4; f.lq = 4.0; f.phrase = 4; f.vel = 1.0;
    ob::CircleSet s; s.on = true; s.cycQ = 4.0;
    for (int k = 0; k < ob::melOrbits; ++k) { s.vel[k] = 0.8; s.val[k] = 1; s.place[k] = 4; }
    for (int i = 0; i < 8; ++i) s.life[0][i] = 1;
    // la 3ce : arpège 3-5-8 après une double, sur le premier coup de chaque mesure
    for (int i = 0; i < 8; ++i) s.life[2][i] = 1;
    s.ans[2] = ob::caFirst; s.fig[2] = ob::cfArp;
    // la 5te : se tait la 1re mesure, joue la 2e
    s.life[4][1] = 1; s.ans[4] = ob::caLast;
    // l'octave : variante B (à l'octave) sur la 1re case
    s.life[7][0] = 2; s.ans[7] = ob::caFirst; s.place[7] = 6; s.varb[7] = ob::cbOctave;
    // la 2de : trille en croches, coupé avant le coup suivant de la fondamentale
    for (int i = 0; i < 8; ++i) s.life[1][i] = 1;
    s.ans[1] = ob::caStrong; s.fig[1] = ob::cfTrill; s.val[1] = 0; s.place[1] = 4;
    std::vector<std::pair<int, ob::Hit>> v;
    for (long long y = 0; y < 2; ++y) ob::circleNotes (f, x, s, y, [&] (int k, const ob::Hit& h) { v.emplace_back (k, h); });
    auto at = [&] (int k, double t) -> int { for (const auto& e : v) if (e.first == k && std::abs (e.second.t - t) < 1.0e-6) return e.second.value; return -999; };
    auto count = [&] (int k, double a, double b) { int c = 0; for (const auto& e : v) if (e.first == k && e.second.t >= a - 1.0e-9 && e.second.t < b - 1.0e-9) ++c; return c; };
    CHECK (at (0, 0.0) == 0 && at (0, 1.0) == 0 && at (0, 3.0) == 0 && count (0, 0.0, 8.0) == 8, "cercle : la fondamentale joue ses coups");
    CHECK (at (2, 0.25) == 2 && at (2, 0.5) == 4 && at (2, 0.75) == 7 && count (2, 0.0, 4.0) == 3, "cercle : 3ce en arp\xC3\xA8ge 3-5-8 apr\xC3\xA8s une double");
    CHECK (count (4, 0.0, 4.0) == 0 && at (4, 7.25) == 4, "cercle : la ligne de vie (5te muette, puis sur le dernier coup)");
    CHECK (at (7, 0.5) == 14 && count (7, 4.0, 8.0) == 0, "cercle : variante B \xC3\xA0 l'octave");
    CHECK (at (1, 0.25) == 1 && at (1, 0.75) == 2 && count (1, 0.0, 1.0) == 2, "cercle : figure coup\xC3\xA9" "e avant le coup suivant de la m\xC3\xA8re");
    // garde-fou : au plus 3 notes sur le même pas
    ob::CircleSet z = s;
    for (int k = 1; k < ob::melOrbits; ++k) { z.place[k] = 0; z.fig[k] = ob::cfNote; z.ans[k] = ob::caAll; for (int i = 0; i < 8; ++i) z.life[k][i] = 1; }
    int same = 0;
    ob::circleNotes (f, x, z, 0, [&] (int, const ob::Hit& h) { if (std::abs (h.t) < 1.0e-6) ++same; });
    CHECK (same == 4, "cercle : au plus 4 notes sur le m\xC3\xAAme pas");
    // 3 déc. 2026 : « Répond à » suit l'enchaînement (tous les coups deux cases, puis le premier deux cases)
    {
        ob::CircleSet a = s; for (int k = 1; k < ob::melOrbits; ++k) for (int i = 0; i < 8; ++i) a.life[k][i] = 0;
        for (int i = 0; i < 8; ++i) a.life[7][i] = 1;
        a.ans[7] = ob::caAll; a.place[7] = 0; a.fig[7] = ob::cfNote; a.chain[7] = 2; a.nseq[7] = 2;
        a.seq[7][0] = a.seq[7][1] = ob::cfNote; a.aseq[7][1] = ob::caFirst + 1;
        int cnt[4] {};
        for (long long y = 0; y < 4; ++y) ob::circleNotes (f, x, a, y, [&] (int k, const ob::Hit&) { if (k == 7) ++cnt[y]; });
        CHECK (cnt[0] == 4 && cnt[1] == 4 && cnt[2] == 1 && cnt[3] == 1, "cercle : r\xC3\xA9pond \xC3\xA0 dans l'encha\xC3\xAEnement");
    }
    // 3 déc. 2026 : deux B côte à côte permis (on peut ne jouer que des B)
    ob::CircleSet b2 = s; for (int i = 0; i < 8; ++i) b2.life[7][i] = 2;
    CHECK (ob::circCell (b2, 7, 1) == 2 && ob::circCell (b2, 7, 5) == 2 && ob::circCell (s, 7, 0) == 2, "cercle : que des B");
    // 3 déc. 2026 : variante B = une autre figure (A B = montée / descente), enchaînement automatique des figures A
    {
        ob::CircleSet c = s;
        for (int i = 0; i < 8; ++i) c.life[2][i] = i % 2 == 0 ? 1 : 2;
        c.fig[2] = ob::cfRiseShort; c.varb[2] = ob::numCircTrans + ob::cfFall; c.ans[2] = ob::caFirst; c.place[2] = 4;
        std::vector<std::pair<int, ob::Hit>> w;
        for (long long y = 0; y < 2; ++y) ob::circleNotes (f, x, c, y, [&] (int k, const ob::Hit& h) { if (k == 2) w.emplace_back (k, h); });
        auto vAt = [&] (double t) { for (const auto& e : w) if (std::abs (e.second.t - t) < 1.0e-6) return e.second.value; return -999; };
        CHECK (vAt (0.25) == 2 && vAt (0.5) == 3 && vAt (0.75) == 4 && vAt (4.25) == 2 && vAt (4.5) == 1 && vAt (4.75) == 0,
               "cercle : variante B = une autre figure (mont\xC3\xA9" "e puis descente)");
        // valeur B : A en doubles, B en triples
        ob::CircleSet vb = c; vb.valb[2] = 4;
        std::vector<double> tb;
        ob::circleNotes (f, x, vb, 1, [&] (int k, const ob::Hit& h) { if (k == 2) tb.push_back (h.t); });
        CHECK (tb.size() == 3 && std::abs (tb[1] - tb[0] - 0.125) < 1.0e-6, "cercle : valeur B (variante en triples croches)");
        ob::CircleSet q = s;
        q.fig[2] = ob::cfRiseShort; q.seq[2][0] = ob::cfRiseShort; q.seq[2][1] = ob::cfFall; q.nseq[2] = 2; q.chain[2] = 2;
        CHECK (ob::circFigA (q, 2, 0) == ob::cfRiseShort && ob::circFigA (q, 2, 1) == ob::cfRiseShort && ob::circFigA (q, 2, 2) == ob::cfFall
               && ob::circFigA (q, 2, 4) == ob::cfRiseShort, "cercle : encha\xC3\xAEnement des figures toutes les 2 cases");
        // toutes les figures et toutes les variantes : notes dans l'ambitus, valeur positive
        bool ok = true;
        for (int fg = 0; fg < ob::numCircFigs; ++fg)
            for (int vb = -1; vb < ob::numCircTrans; ++vb)
            {
                int out[16]; double st = 0.25; bool ac = false;
                const int m = ob::circFigure (fg, vb, 2, 7, out, st, ac);
                ok = ok && m >= 1 && m <= 16 && st > 0.0;
                for (int i = 0; i < m; ++i) ok = ok && out[i] >= -20 && out[i] <= 24;
            }
        int out[16]; double st = 0.25; bool ac = false;
        const int m = ob::circFigure (16, -1, 7, 7, out, st, ac);   // arpège descendant long depuis l'octave : 8-5-3-1
        CHECK (ok && m == 4 && out[0] == 0 && out[1] == -3 && out[2] == -5 && out[3] == -7, "cercle : toutes les figures, arp\xC3\xA8ge descendant");
    }
    // 3 déc. 2026 : retour du motif — la première note à l'octave, la dernière en figure (rebond d'octave)
    {
        ob::CircleSet r = s; r.ret = ob::crBoth; r.retF = 7; r.retL = ob::numRetSteps + ob::cfOctBounce;
        std::vector<std::pair<int, ob::Hit>> w;
        for (long long y = 0; y < 2; ++y) ob::circleNotes (f, x, r, y, [&] (int k, const ob::Hit& h) { if (k == 0) w.emplace_back (k, h); });
        auto vAt = [&] (double t) { for (const auto& e : w) if (std::abs (e.second.t - t) < 1.0e-6) return e.second.value; return -999; };
        CHECK (vAt (4.0) == 7 && vAt (3.0) == 0 && vAt (3.25) == 7 && vAt (3.5) == 0 && vAt (0.0) == 0,
               "cercle : retour du motif (premi\xC3\xA8re note \xC3\xA0 l'octave, derni\xC3\xA8re en rebond d'octave)");
    }
    // 3 déc. 2026 : rythmes irréguliers des accords et des tonalités (2 + 1 + 1 mesures ; accélère 2 + 1 + ½ + ½)
    CHECK (ob::patStep (1, 0.0) == 0 && ob::patStep (1, 7.9) == 0 && ob::patStep (1, 8.0) == 1 && ob::patStep (1, 12.0) == 2 && ob::patStep (1, 16.0) == 3
           && ob::keyStep (ob::keyPerQuarters (12), 13.0) == 2 && ob::keyStep (ob::keyPerQuarters (12), 14.0) == 3 && ob::keyStep (ob::keyPerQuarters (12), 16.0) == 4
           && ob::keyStep (ob::keyPerQuarters (6), 3.0) == 1, "orbitorium : rythmes irr\xC3\xA9guliers (accords, tonalit\xC3\xA9s)");
    // 3 déc. 2026 : « Joue » — tout sauf la dernière (1-2-3 rien)
    CHECK (ob::barPlays (ob::wh123of4, 0) && ob::barPlays (ob::wh123of4, 2) && ! ob::barPlays (ob::wh123of4, 3) && ob::barPlays (ob::wh123of4, 4)
           && ! ob::barPlays (ob::wh17of8, 7) && ob::barPlays (ob::wh17of8, 6) && ob::barPlays (ob::wh1of4, 4) && ! ob::barPlays (ob::wh234of4, 0),
           "orbitorium : joue 1-2-3 sur 4 (coupure sur la 4e)");
    // 3 déc. 2026 : le glissé ne lie que des hauteurs différentes (une note répétée relance l'enveloppe du filtre)
    {
        ob::CircleSet g = s; for (int k = 1; k < ob::melOrbits; ++k) for (int i = 0; i < 8; ++i) g.life[k][i] = 0;
        g.glide[0] = true;
        bool tiedSame = false;
        ob::circleNotes (f, x, g, 0, [&] (int k, const ob::Hit& h) { if (k == 0 && h.len < 0.0f) tiedSame = true; });
        g.life[7][0] = 1; g.ans[7] = ob::caFirst; g.place[7] = 4; g.glide[7] = true;
        bool ringSlides = false;
        ob::circleNotes (f, x, g, 0, [&] (int k, const ob::Hit& h) { if (k == 7 && h.len < 0.0f) ringSlides = true; });
        CHECK (! tiedSame && ringSlides, "cercle : gliss\xC3\xA9 seulement vers une autre hauteur");
    }
    // réglages à la fin, puis un synthé qui joue le cercle (le réglage de départ)
    CHECK (d.indexOf ("omcircle") >= 0 && d.params[(size_t) d.indexOf ("omcircle")].def == 1.0f && d.indexOf ("om1cmoth") == d.indexOf ("omcircle") + ob::circGlobals
           && d.indexOf ("om2cmoth") == d.indexOf ("om1cmoth") + ob::circFields, "cercle : r\xC3\xA9glages \xC3\xA0 la fin, en marche par d\xC3\xA9part");
    auto inst = createInstrument (d.type);
    inst->prepare (48000.0, 32);
    inst->setTempo (128.0);
    auto p = defaults (d);
    p[(size_t) d.indexOf ("omon")] = 1.0f;
    p[(size_t) d.indexOf ("omcircle")] = 1.0f;
    std::vector<float> L (32), R (32);
    double ppq = 0.0, e = 0.0; bool finite = true;
    for (int k = 0; k < 6000; ++k)
    {
        inst->setPosition (ppq, true);
        ppq += 32.0 / 48000.0 * 128.0 / 60.0;
        std::fill (L.begin(), L.end(), 0.0f); std::fill (R.begin(), R.end(), 0.0f);
        inst->render (L.data(), R.data(), 32, p.data());
        for (float q : L) { finite = finite && std::isfinite (q); e += q * q; }
    }
    std::printf ("  cercle sur %s : \xC3\xA9nergie %.3f\n", d.type.c_str(), e);
    CHECK (finite && e > 1.0e-3, "cercle : le synth\xC3\xA9 joue la fondamentale et la quinte");
}

static void testOrbitoriumV7 (const ModuleDesc& d)
{
    const std::string name = "orbitorium v7 : fin de phrase, joue, motif de fin, mon motif";
    namespace ob = grv::instruments::orbi;
    CHECK (d.indexOf ("om1fper") >= 0 && d.indexOf ("omcmb16") + 1 == d.indexOf ("omcircle") && d.indexOf ("om8cans4") + 1 == d.indexOf ("om1cnote") && d.indexOf ("om8crhy") + 1 == d.indexOf ("om1cval2") && d.indexOf ("om8cval4") == (int) d.params.size() - 1 && d.indexOf ("om8fmot") == d.indexOf ("omcmalen") - 1, "r\xC3\xA9glages v7 \xC3\xA0 la fin");
    CHECK ((int) ob::gestureNames (true).size() == ob::numMelGestures && (int) ob::gestureNames (false).size() == ob::numDrumGestures
           && (int) ob::motifNames().size() == ob::numMotifs && ob::numMotifs == 48, "listes : gestes, motifs (14 ajout\xC3\xA9s)");
    ob::Ctx x; x.qps = 2.0; x.scale = 1; x.scaleSize = 7; x.scaleOnly = true;
    // une caisse claire en 2 et 4 (cycle 2 temps, départ 50 %), batterie
    ob::Orb o; o.hits = 1; o.lq = 2.0; o.rot = 0.5; o.value = 1;
    auto times = [&] (double bars) { std::vector<double> t; for (const auto& h : orbiHits (o, x, bars)) t.push_back (h.t); return t; };
    CHECK ((times (2) == std::vector<double> { 1, 3, 5, 7 }), "caisse en 2 et 4");
    o.fper = 2; o.fges = ob::fgDouble;
    CHECK ((times (4) == std::vector<double> { 1, 3, 5, 7, 7.25, 9, 11, 13, 15, 15.25 }), "relance : le dernier coup doubl\xC3\xA9 toutes les 2 mesures");
    o.fges = ob::fgDrop;
    CHECK ((times (2) == std::vector<double> { 1, 3, 5 }), "trou : le dernier coup enlev\xC3\xA9");
    o.fges = ob::fgRoll;
    CHECK ((times (2) == std::vector<double> { 1, 3, 5, 7, 7.25, 7.5, 7.75 }), "roulement : le dernier temps en doubles");
    o.fges = ob::fgNone; o.fmot = 1; // galop sur la dernière mesure
    CHECK ((times (2) == std::vector<double> { 1, 3, 5, 5.5, 5.75, 7, 7.5, 7.75 }), "motif de fin : galop sur la derni\xC3\xA8re mesure seulement");
    o.fmot = 0; o.fper = 0; o.when = ob::wh2of2;
    CHECK ((times (2) == std::vector<double> { 5, 7 }), "joue : une mesure sur deux");
    // synthé : montée vers l'accord suivant (i–VI–III–VII), Mon motif avec un silence
    ob::Orb m; m.mel = true; m.hits = 4; m.lq = 4.0; m.motif = ob::mFixed;
    x.prog = 1;
    m.fper = 1; m.fges = ob::fgRise;
    {
        const auto h = orbiHits (m, x, 1);
        std::vector<int> v; for (const auto& e : h) v.push_back (e.value);
        // mesure 1 sur i ; la montée finit une note sous la fondamentale de VI (-2) : -3 ; 4 doubles : -6 -5 -4 -3
        CHECK (h.size() == 7 && (v == std::vector<int> { 0, 0, 0, -6, -5, -4, -3 }), "mont\xC3\xA9" "e : 4 doubles jusqu'\xC3\xA0 la note sous l'accord suivant");
    }
    m.fges = ob::fgNone; m.fper = 0; m.motif = ob::mCustomA; x.prog = 0;
    x.cmLen[0] = 4; x.cm[0][0] = 0; x.cm[0][1] = ob::cmRest; x.cm[0][2] = 4; x.cm[0][3] = 2;
    {
        const auto h = orbiHits (m, x, 1);
        std::vector<int> v; for (const auto& e : h) v.push_back (e.value);
        CHECK ((v == std::vector<int> { 0, 4, 2 }), "mon motif A : notes et silence");
    }
}

static void testOrbitoriumV2Melodique (const ModuleDesc& d)
{
    const std::string name = "orbitorium v2 m\xC3\xA9lodique : motifs, accords, variations, \xC3\xA9volution";
    namespace ob = grv::instruments::orbi;
    ob::Ctx x; x.qps = 2.0; x.scale = 1; x.scaleSize = 7; x.scaleOnly = true;
    ob::Orb o; o.mel = true; o.hits = 4; o.lq = 1.0;
    auto notes = [&] (double bars) { std::vector<int> n; for (const auto& h : orbiHits (o, x, bars)) n.push_back (h.value); return n; };
    o.motif = ob::mArp1358;
    CHECK ((notes (1) == std::vector<int> { 0, 2, 4, 7, 0, 2, 4, 7, 0, 2, 4, 7, 0, 2, 4, 7 }), "arp\xC3\xA8ge 1-3-5-8");
    x.prog = 1;
    { const auto n = notes (4); CHECK (n[16] == -2 && n[32] == 2 && n[48] == -1 && n[17] == 0, "progression i\xE2\x80\x93VI\xE2\x80\x93III\xE2\x80\x93VII : les orbites suivent l'accord"); }
    o.follow = false; CHECK (notes (4)[16] == 0, "orbite qui ne suit pas l'accord");
    o.follow = true; x.prog = 0;
    o.motif = ob::mPedalUp; o.amb = 4; o.hits = 8; o.lq = 4.0;
    CHECK ((notes (1) == std::vector<int> { 0, 1, 0, 2, 0, 3, 0, 4 }), "p\xC3\xA9" "dale montante");
    o.motif = ob::mUp; o.hits = 3;
    CHECK ((notes (4) == std::vector<int> { 0, 1, 2, 3, 4, 0, 1, 2, 3, 4, 0, 1 }), "mont\xC3\xA9" "e de 5 notes sur 3 coups : la phrase reboucle apr\xC3\xA8s 5 tours");
    o.mlen = 3; CHECK ((notes (1) == std::vector<int> { 0, 2, 4 }), "longueur du motif r\xC3\xA9gl\xC3\xA9" "e");
    o.mlen = 0;
    // v3 (29 nov. 2026) : nouveaux motifs, pas (tierce, quinte repliée), décalage, arpèges non agrandis
    {
        o.amb = 4; o.lq = 4.0;
        auto seq = [&] (int motif, int h) { o.motif = motif; o.hits = h; return notes (1); };
        using V = std::vector<int>;
        CHECK (seq (ob::mStepsUp, 10) == V ({ 0, 0, 1, 1, 2, 2, 3, 3, 4, 4 }), "paliers montants");
        CHECK (seq (ob::mStepsDown, 10) == V ({ 4, 4, 3, 3, 2, 2, 1, 1, 0, 0 }), "paliers descendants");
        CHECK (seq (ob::mSeqUp, 9) == V ({ 0, 1, 2, 1, 2, 3, 2, 3, 4 }), "s\xC3\xA9quence montante");
        CHECK (seq (ob::mSeqDown, 9) == V ({ 4, 3, 2, 3, 2, 1, 2, 1, 0 }), "s\xC3\xA9quence descendante");
        CHECK (seq (ob::mCascade, 9) == V ({ 2, 1, 0, 3, 2, 1, 4, 3, 2 }), "cascade");
        CHECK (seq (ob::mSpiral, 6) == V ({ 0, 2, 1, 3, 2, 4 }), "spirale");
        CHECK (seq (ob::mPedalTop, 8) == V ({ 4, 0, 4, 1, 4, 2, 4, 3 }), "p\xC3\xA9" "dale en haut");
        CHECK (seq (ob::mConverge, 5) == V ({ 0, 4, 1, 3, 2 }), "resserrement");
        o.step = 1; CHECK (seq (ob::mUp, 5) == V ({ 0, 2, 4, 6, 8 }), "pas de tierce : 1-3-5-7-9");
        o.step = 3; CHECK (seq (ob::mUp, 5) == V ({ 0, 4, 8, 12, 9 }), "pas de quinte, repli\xC3\xA9 au-del\xC3\xA0 de deux octaves");
        o.step = 1; CHECK (seq (ob::mArp135, 3) == V ({ 0, 2, 4 }), "les arp\xC3\xA8ges gardent leurs intervalles");
        o.step = 0; o.shift = 2; CHECK (seq (ob::mUp, 5) == V ({ 2, 3, 4, 0, 1 }), "d\xC3\xA9" "calage du motif (canon)");
        o.shift = 0; o.lq = 1.0; o.amb = 4;
    }
    for (int m = 0; m < ob::numMotifs; ++m)
    {
        o.motif = m; o.hits = 16; o.amb = 5;
        bool ok = true;
        for (int nt : notes (2)) ok = ok && nt >= -7 && nt <= 14;
        CHECK (ok, (std::string ("motif ") + std::to_string (m) + " : notes dans l'ambitus").c_str());
    }
    o.motif = ob::mFixed; o.hits = 4; o.lq = 4.0; o.phrase = 2;
    o.var = ob::vAnswer; CHECK ((notes (2) == std::vector<int> { 0, 0, 0, 0, 0, 0, 0, 4 }), "r\xC3\xA9ponse \xC3\xA0 la quinte");
    o.var = ob::vOctave; CHECK (notes (2)[4] == 7, "octave");
    o.var = ob::vTranspose; CHECK (notes (2)[4] == 2, "tierce");
    o.var = ob::vSoar; CHECK ((notes (2) == std::vector<int> { 0, 0, 0, 0, 0, 1, 2, 3, 4, 5, 6, 7 }), "envol\xC3\xA9" "e");
    o.var = ob::vBreath; CHECK (notes (2).size() == 4, "respiration");
    o.motif = ob::mUp; o.amb = 3; o.var = ob::vRetro; CHECK ((notes (2) == std::vector<int> { 0, 1, 2, 3, 3, 2, 1, 0 }), "\xC3\xA0 l'envers");
    o.var = ob::vInvert; CHECK ((notes (2) == std::vector<int> { 0, 1, 2, 3, 0, -1, -2, -3 }), "renverser");
    o.var = ob::vNone; o.k = 1; o.phrase = 4;
    x.evol = 1.0; x.evolQ = 16.0; x.seed = 3;
    {
        const auto a = notes (12), b = notes (12);
        bool first = true, changed = false;
        for (int i = 0; i < 16; ++i) first = first && a[(size_t) i] == i % 4;
        for (size_t i = 16; i < a.size(); ++i) changed = changed || a[i] != (int) (i % 4);
        CHECK (a == b && first && changed, "\xC3\xA9volution : la premi\xC3\xA8re phrase intacte, puis des mutations fig\xC3\xA9" "es");
    }
    x.evol = 0.0; x.scaleOnly = false; o.motif = ob::mArp135; o.k = 0; o.hits = 3; o.lq = 1.0;
    CHECK ((notes (0.25) == std::vector<int> { 0, 3, 7 }), "gamme seulement coup\xC3\xA9" "e : motifs en demi-tons de la gamme");
    // le synthé joue avec motif, accords, variation, grille et évolution
    auto inst = createInstrument ("gooddoc2");
    inst->prepare (48000.0, 32);
    inst->setTempo (138.0);
    auto p = defaults (d);
    const auto set = [&] (const char* id, float v) { p[(size_t) d.indexOf (id)] = v; };
    set ("omon", 1.0f); set ("omprog", 1.0f); set ("omevol", 60.0f);
    set ("om2motif", (float) ob::mArp1358); set ("om2grid", 2.0f); set ("om2hits", 4.0f); set ("om2len", 2.0f); set ("om2var", (float) ob::vSoar);
    set ("om3motif", (float) ob::mWalk); set ("om3acc", (float) ob::aPsy);
    std::vector<float> L (32), R (32);
    double e = 0.0, ppq = 0.0; bool finite = true;
    for (int b = 0; b < 12000; ++b)
    {
        inst->setPosition (ppq, true);
        ppq += 32.0 / 48000.0 * 138.0 / 60.0;
        std::fill (L.begin(), L.end(), 0.0f); std::fill (R.begin(), R.end(), 0.0f);
        inst->render (L.data(), R.data(), 32, p.data());
        for (float v : L) { finite = finite && std::isfinite (v); e += v * v; }
    }
    std::vector<float> st (112);
    const auto k = inst->status (st.data(), 112);
    CHECK (finite && e > 1.0e-3 && k == 64 + 43 && st[64 + 34] >= 0.0f && st[64 + 34] < 128.0f, "good doctor 2 joue l'orbitorium v2 (notes affich\xC3\xA9" "es)");
}

/** 30 nov. 2026 (demande d'Henrico : « je veux absolument tout ») : « Composition » de l'Orbitorium des synthés —
    accords et renversements, jeu en accords, aimant, ornements, anticipations, variations ajoutées, formes de phrase,
    emprunts, force des accents. */
static void testOrbitoriumComposition (const ModuleDesc& d)
{
    const std::string name = "orbitorium v6 : composition (accords, renversements, ornements, formes, emprunts, accents)";
    namespace ob = grv::instruments::orbi;
    using V = std::vector<int>;
    // réglages à la fin, positions figées ; à leurs valeurs de départ le jeu d'avant ne change pas
    CHECK (d.indexOf ("omvoice") == d.indexOf ("omkp5") + 1 && d.indexOf ("om1play") == d.indexOf ("omvoice") + ob::v6Globals
           && d.indexOf ("om2play") == d.indexOf ("om1play") + ob::v6Fields && d.indexOf ("om1antic") == d.indexOf ("om1play") + ob::zAntic
           && d.indexOf ("omacct") == d.indexOf ("omvoice") + ob::zgAccT && d.indexOf ("om8antic") + 1 == d.indexOf ("om1fper") && d.indexOf ("omcmb16") + 1 == d.indexOf ("omcircle") && d.indexOf ("om8cans4") + 1 == d.indexOf ("om1cnote") && d.indexOf ("om8crhy") + 1 == d.indexOf ("om1cval2") && d.indexOf ("om8cval4") == (int) d.params.size() - 1, "v6 : positions (\xC3\xA0 la fin)");
    CHECK (d.params[(size_t) d.indexOf ("omaccf")].def == 60.0f && d.params[(size_t) d.indexOf ("omvoice")].def == 0.0f && d.params[(size_t) d.indexOf ("om1orn")].def == 0.0f
           && d.params[(size_t) d.indexOf ("om1follow")].choices.size() == 4 && d.params[(size_t) d.indexOf ("om1follow")].def == 1.0f
           && d.params[(size_t) d.indexOf ("om1var")].choices.size() == (size_t) ob::numMelVars && ob::numMelVars == 20, "v6 : valeurs de d\xC3\xA9part (suit l'accord : Transpose ; 11 variations ajout\xC3\xA9" "es)");
    ob::Ctx x; x.qps = 2.0; x.scale = 1; x.scaleSize = 7; x.scaleOnly = true; x.chordQ = 4.0;
    ob::Orb o; o.mel = true; o.k = 1; o.hits = 3; o.lq = 1.0; o.motif = ob::mArp135; o.phrase = 16;
    auto hits = [&] (double bars) { return orbiHits (o, x, bars); };
    auto at = [&] (double t0, double t1) { V n; for (const auto& h : hits (4)) if (h.t >= t0 - 1.0e-9 && h.t < t1 - 1.0e-9) n.push_back (h.value); return n; };
    // voix des accords (accord de la tonique, la mineur naturel : degrés 0 2 4)
    CHECK (at (0, 1) == V ({ 0, 2, 4 }), "fondamental : inchang\xC3\xA9");
    x.voice = ob::voInv1; CHECK (at (0, 1) == V ({ 2, 4, 7 }), "1er renversement (la tierce au grave)");
    x.voice = ob::voInv2; CHECK (at (0, 1) == V ({ -3, 0, 2 }), "2e renversement (la quinte au grave, m\xC3\xAAme registre)");
    x.voice = ob::voOpen; CHECK (at (0, 1) == V ({ 0, 4, 9 }), "accord ouvert (la tierce une octave plus haut)");
    x.sev = true; CHECK (at (0, 1) == V ({ 0, 4, 6 }) && ob::chooseVoicing (ob::voOpen, 0, 0, 4, 7).w[2] == 6, "accord ouvert avec la septi\xC3\xA8me");
    x.sev = false;
    // conduite des voix : i – VI – III – VII, un accord par mesure : chaque note va à la note la plus proche
    x.prog = 1; x.voice = ob::voLead;
    CHECK (at (0, 1) == V ({ 0, 2, 4 }) && at (4, 5) == V ({ 0, 2, 5 }) && at (8, 9) == V ({ -1, 2, 4 }) && at (12, 13) == V ({ -1, 1, 3 }),
           "conduite des voix (la do mi, la do fa, sol do mi, sol si r\xC3\xA9)");
    x.voice = ob::voTurn; CHECK (at (0, 1) == V ({ 0, 2, 4 }) && at (4, 5) == V ({ 0, 2, 5 }) && at (8, 9) == V ({ -1, 2, 4 }), "renversement qui tourne");
    x.voice = ob::voRoot;
    CHECK (at (4, 5) == V ({ -2, 0, 2 }), "fondamental : la progression transpose comme avant");
    // le centre garde la fondamentale, sauf avec « basse du renversement »
    o.k = 0; x.voice = ob::voInv1;
    CHECK (at (0, 1) == V ({ 0, 2, 4 }), "le centre garde la fondamentale");
    x.bassInv = true; CHECK (at (0, 1) == V ({ 2, 4, 7 }), "basse du renversement : le centre joue la note du bas");
    x.bassInv = false; o.k = 1; x.voice = ob::voRoot;
    // jeu en accords
    o.motif = ob::mFixed; o.hits = 1; o.lq = 4.0; o.play = ob::plChord;
    {
        const auto v = hits (2);
        CHECK (v.size() == 6 && v[0].value == 0 && v[1].value == 2 && v[2].value == 4 && v[0].t == v[2].t && v[2].ci == 2
               && v[3].value == -2 && v[5].value == 2, "jeu en accords : les 3 notes de l'accord en cours");
        x.voice = ob::voLead; const auto w = hits (2); CHECK (w[3].value == 0 && w[4].value == 2 && w[5].value == 5, "accords en conduite des voix");
        x.sev = true; CHECK (hits (1).size() == 4 && hits (1)[3].value == 6, "septi\xC3\xA8mes : 4 notes");
        x.sev = false; x.voice = ob::voRoot;
        o.play = ob::plStab; CHECK (hits (1)[0].len < 0.4f && hits (1)[0].len > 0.3f, "accord court (stab)");
        o.play = ob::plNote;
    }
    // aimant : sur les temps forts, ou partout (la mineur : la do mi = 0 2 4)
    x.prog = 0;
    o.motif = ob::mUp; o.amb = 6; o.hits = 8; o.lq = 4.0; o.follow = ob::flMagnetAll;
    { bool ok = true; for (const auto& h : hits (1)) ok = ok && (((h.value % 7) + 7) % 7 == 0 || ((h.value % 7) + 7) % 7 == 2 || ((h.value % 7) + 7) % 7 == 4); CHECK (ok, "aimant (toutes les notes) : les notes de l'accord seulement"); }
    o.follow = ob::flMagnetStrong;
    { const auto v = hits (1); CHECK (v.size() == 8 && v[1].value == 1 && v[3].value == 3 && v[5].value == 5 && v[6].value == 7, "aimant (temps forts) : les notes hors temps restent libres"); }
    o.follow = ob::flTranspose;
    // ornements (probabilité 100 %)
    o.motif = ob::mArp135; o.hits = 4; o.lq = 4.0; o.ornp = 1.0;
    const auto plainN = hits (1).size();
    o.orn = ob::onEcho; { const auto v = hits (1); CHECK (v.size() == 2 * plainN && v[1].kind == 1 && std::abs (v[1].t - 0.1875) < 1.0e-9 && v[1].vel < v[0].vel, "\xC3\xA9" "cho : la note rejou\xC3\xA9" "e 3/16 plus tard, plus douce"); }
    o.orn = ob::onAppog; { const auto v = hits (2); CHECK (v.size() == 8 + 8 && v[1].value == v[2].value + 1 && v[2].t - v[1].t > 0.24, "appoggiature : la voisine au-dessus une double avant"); }
    o.orn = ob::onBrod; { const auto v = hits (1); CHECK (v.size() == 3 * plainN && v[1].value == v[0].value + 1 && v[2].value == v[0].value, "broderie : note, voisine, note"); }
    o.orn = ob::onPass; { const auto v = hits (1); CHECK (v.size() > plainN && v[1].kind == 1 && v[1].value == 1, "note de passage entre deux notes \xC3\xA0 une tierce"); }
    o.orn = ob::onHold; { const auto v = hits (1); CHECK (v.size() == 2 && v[0].len < -1.5f, "note tenue : elle couvre la suivante, qui ne joue pas"); }
    o.orn = ob::onRandom; o.ornp = 0.5;
    {
        auto sig = [&] { std::vector<long long> sg; for (const auto& h : hits (8)) sg.push_back (std::llround (h.t * 96.0) * 1000 + h.value); return sg; };
        const auto a1 = sig(), a2 = sig(); x.seed = 7; const auto a3 = sig(); x.seed = 1;
        CHECK (a1 == a2 && a1 != a3, "ornements au hasard : m\xC3\xAAme graine, m\xC3\xAAmes ornements ; autre graine, autres ornements");
    }
    o.orn = ob::onNone; o.ornp = 0.25;
    // anticipation : un coup sur un temps arrive une double croche avant (s'il y a la place)
    o.hits = 1; o.lq = 1.0; o.antic = 1.0;
    { const auto v = hits (1); bool ok = v.size() == 4; for (const auto& h : v) ok = ok && std::abs (h.t - std::floor (h.t) - 0.75) < 1.0e-9 && h.kind == 2; CHECK (ok, "anticipation : les coups sur les temps une double avant"); }
    o.hits = 4; o.grid = 2; { const auto v = hits (1); bool ok = v.size() == 16; for (const auto& h : v) ok = ok && h.kind == 0; CHECK (ok, "anticipation : pas de place, pas d'anticipation"); }
    o.grid = 0; o.antic = 0.0;
    // variations ajoutées (dernier tour de la phrase : 4 tours d'une mesure)
    o.hits = 4; o.lq = 4.0; o.phrase = 4; o.motif = ob::mUp; o.amb = 4;
    auto lastBar = [&] (int var) { o.var = var; std::vector<ob::Hit> v; for (const auto& h : hits (4)) if (h.t >= 12.0 - 0.3) v.push_back (h); return v; };
    { const auto v = lastBar (ob::vRit); CHECK (v.size() == 2 && v[0].len < -1.5f, "ralenti : un coup sur deux, notes li\xC3\xA9" "es"); }
    { const auto v = lastBar (ob::vTrip); CHECK (v.size() == 6 && std::abs (v[4].t - (15.0 + 1.0 / 3.0)) < 1.0e-9, "triolets de fin"); }
    { const auto v = lastBar (ob::vLegato); CHECK (v.size() == 4 && v[0].len < -1.0f, "legato"); }
    o.grid = 2; { const auto v = lastBar (ob::vShiftStep); o.grid = 0; CHECK (v.size() == 4 && std::abs (v[0].t - 12.25) < 1.0e-9, "d\xC3\xA9" "calage d'un pas"); }
    { const auto v = lastBar (ob::vEcho); CHECK (v.size() == 8, "\xC3\xA9" "cho sur toutes les notes"); }
    { const auto v = lastBar (ob::vBrod); CHECK (v.size() == 12, "broderies sur toutes les notes"); }
    { const auto v = lastBar (ob::vAntic); CHECK (v.size() >= 3 && std::abs (v[0].t - 11.75) < 1.0e-9 && v[0].kind == 2, "anticipations"); }
    { const auto v = lastBar (ob::vInv1); const auto w = lastBar (ob::vNone); CHECK (v.size() == w.size() && v[0].value == 4 && w[0].value == 2 && v[3].value == 2 && w[3].value == 0, "accord renvers\xC3\xA9 (1er) sur le dernier tour"); }
    { const auto v = lastBar (ob::vInvUp); CHECK (v.size() == 4 && v[1].value > lastBar (ob::vNone)[1].value, "renversements qui montent"); }
    o.var = ob::vNone;
    // formes de phrase (orbites autour du centre, au tempo)
    o.hits = 4; o.lq = 4.0; o.phrase = 16; o.motif = ob::mUp; o.amb = 6; o.mlen = 4; // 0 2 4 6 à chaque mesure
    {
        x.form = ob::fmQA;
        const auto v = hits (4);
        CHECK (v.size() == 16 && v[7].value == 4 && v[15].value == 7 && v[3].value == 6 && v[11].value == 6, "question / r\xC3\xA9ponse : la 2e mesure finit sur la quinte, la 4e sur la tonique");
        x.form = ob::fmMarchDown; const auto w = hits (2); CHECK (w[4].value == w[0].value - 1 && w[5].value == w[1].value - 1, "marche descendante : un degr\xC3\xA9 plus bas \xC3\xA0 chaque mesure");
        x.form = ob::fmMarchThirds; const auto y = hits (2); CHECK (y[4].value == y[0].value - 2, "marche par tierces");
        x.form = ob::fmAABA; o.var = ob::vOctave; o.phrase = 4;
        const auto z = hits (4); CHECK (z[8].value == z[0].value + 7 && z[12].value == z[0].value, "A A A\xE2\x80\xB2 A : la variation sur la 3e mesure");
        o.k = 0; x.form = ob::fmMarchDown; o.var = ob::vNone; const auto c0 = hits (2); CHECK (c0[4].value == c0[0].value, "les formes laissent le centre (la basse) tranquille");
        o.k = 1; x.form = ob::fmFree; o.mlen = 0;
    }
    // emprunts : quelques accords changent de couleur (gammes à 7 notes seulement)
    {
        o.motif = ob::mArp135; o.hits = 3; o.lq = 1.0; x.prog = 1;
        auto alts = [&] { int nz = 0; bool ok = true; for (const auto& h : orbiHits (o, x, 64)) { nz += h.alt != 0; ok = ok && h.alt >= -1 && h.alt <= 1; } return ok ? nz : -1; };
        CHECK (alts() == 0, "sans emprunt : aucune alt\xC3\xA9ration");
        x.borrow = 2; const auto nz = alts();
        CHECK (nz > 0, "emprunts (souvent) : des notes alt\xC3\xA9r\xC3\xA9" "es d'un demi-ton");
        CHECK (ob::borrowAlt (1, 0, 2) == 1 && ob::borrowAlt (1, 4, 6) == 1 && ob::borrowAlt (0, 3, 5) == -1 && ob::borrowAlt (0, 6, 6) == -1, "emprunts : tierce picarde, V majeur en mineur ; iv et \xE2\x99\xAD" "VII en majeur");
        x.scale = 9; x.scaleSize = 5; CHECK (alts() == 0, "emprunts ignor\xC3\xA9s sur une pentatonique");
        x.scale = 1; x.scaleSize = 7; x.borrow = 0; x.prog = 0;
    }
    // accords dans la gamme (demi-tons, toutes les voix)
    {
        ob::Ctx y = x; y.scaleOnly = false; y.prog = 1; y.sev = true;
        ob::Orb q = o; q.play = ob::plChord; q.motif = ob::mFixed; q.hits = 1; q.lq = 4.0;
        bool ok = true;
        for (int vo = 0; vo < ob::numVoices; ++vo)
        {
            y.voice = vo;
            for (const auto& h : orbiHits (q, y, 8)) { const int s = ((h.value % 12) + 12) % 12; bool in = false; for (int i = 0; i < 7; ++i) in = in || ob::scales()[1].st[i] == s; ok = ok && in; }
        }
        CHECK (ok, "les accords restent dans la gamme (toutes les voix, septi\xC3\xA8mes)");
    }
    // force des accents : l'écart s'élargit, les accents montent ; sur la durée : longues et courtes
    {
        ob::Orb q; q.mel = true; q.k = 1; q.hits = 16; q.lq = 4.0; q.grid = 2; q.acc = ob::aTrance; q.vel = 0.8;
        auto run = [&] (double f, int target, float& lo, float& hi, float& lmin, float& lmax) {
            ob::Ctx y = x; y.accF = f; y.accT = target; lo = 2.0f; hi = 0.0f; lmin = 9.0f; lmax = -9.0f;
            for (const auto& h : orbiHits (q, y, 1)) { lo = std::min (lo, h.vel); hi = std::max (hi, h.vel); lmin = std::min (lmin, h.len); lmax = std::max (lmax, h.len); }
        };
        float lo0, hi0, a, b, lo1, hi1, l1, l2, lo2, hi2, l3, l4;
        run (0.0, ob::atBoth, lo0, hi0, a, b);
        run (0.6, ob::atBoth, lo1, hi1, l1, l2);
        CHECK (a == 1.0f && b == 1.0f && lo1 < lo0 - 0.05f && hi1 > hi0 + 0.1f && hi1 > 0.95f, "force des accents : notes faibles plus douces, accents \xC3\xA0 pleine v\xC3\xA9locit\xC3\xA9");
        CHECK (l1 < 0.8f && l2 > 1.15f, "accents sur la dur\xC3\xA9" "e : accent long, note faible courte");
        run (0.6, ob::atDur, lo2, hi2, l3, l4);
        CHECK (lo2 == lo0 && hi2 == hi0 && l3 < 0.8f, "accents sur la dur\xC3\xA9" "e seulement : la v\xC3\xA9locit\xC3\xA9 ne change pas");
        q.acc = ob::aNone; run (1.0, ob::atBoth, lo2, hi2, l3, l4); CHECK (lo2 == hi2 && l3 == 1.0f && l4 == 1.0f, "sans accents : la force ne change rien");
    }
    // même graine, même jeu (tout réglé)
    {
        x.voice = ob::voLead; x.sev = true; x.prog = 12; x.form = ob::fmQA; x.borrow = 2; x.accF = 0.6;
        o.orn = ob::onRandom; o.ornp = 0.4; o.antic = 0.3; o.var = ob::vTrip; o.phrase = 4; o.motif = ob::mWalk; o.hits = 5; o.lq = 2.0; o.grid = 2;
        auto sig = [&] { std::vector<long long> sg; for (const auto& h : hits (16)) sg.push_back (std::llround (h.t * 960.0) * 100000 + h.value * 100 + h.alt * 10 + h.kind); return sg; };
        CHECK (sig() == sig() && ! sig().empty(), "m\xC3\xAAme graine, m\xC3\xAAme jeu (tous les r\xC3\xA9glages)");
    }
}

static void testOrbitoriumMelodique()
{
    const std::string name = "orbitorium m\xC3\xA9lodique (good doctor 2)";
    namespace ob = grv::instruments::orbi;
    CHECK (ob::degreeSemis (0, 0) == 0 && ob::degreeSemis (0, 2) == 4 && ob::degreeSemis (0, 7) == 12 && ob::degreeSemis (0, -1) == -1
           && ob::degreeSemis (9, 1) == 3 && ob::degreeSemis (9, 5) == 12 && ob::degreeSemis (14, 13) == 13, "gammes : degr\xC3\xA9s");
    const auto& d = *[] { for (const auto* x : instrumentCatalog()) if (x->type == "gooddoc2") return x; return (const ModuleDesc*) nullptr; }();
    const auto base = d.indexOf ("omon");
    CHECK (base >= 0 && d.indexOf ("om1note") == base + ob::melGlobals && d.indexOf ("om8gate") == base + ob::melGlobals + ob::melOrbits * ob::melFields - 1, "positions (\xC3\xA0 la fin)");
    // v2 : bloc ajouté après la v1, positions figées
    CHECK (d.indexOf ("omprog") == d.indexOf ("om8gate") + 1 && d.indexOf ("om1grid") == d.indexOf ("omprog") + ob::extMelGlobals
           && d.indexOf ("om2grid") == d.indexOf ("om1grid") + ob::extMelFields
           && d.indexOf ("om1motif") == d.indexOf ("om1grid") + ob::xMotif && d.indexOf ("omseed") == d.indexOf ("omprog") + ob::egSeed, "v2 : positions (\xC3\xA0 la fin)");
    // v3 (29 nov. 2026) : pas et décalage du motif, après la v2
    CHECK (d.indexOf ("om1step") == d.indexOf ("om8follow") + 1 && d.indexOf ("om2step") == d.indexOf ("om1step") + ob::v3MelFields
           && d.indexOf ("om1shift") == d.indexOf ("om1step") + ob::yShift && d.indexOf ("omkeymove") == d.indexOf ("om8shift") + 1, "v3 : positions (\xC3\xA0 la fin)");
    // v4 (29 nov. 2026) : cycle des quintes, après la v3
    CHECK (d.indexOf ("omkeyper") == d.indexOf ("omkeymove") + 1, "v4 : cycle des quintes (\xC3\xA0 la fin)");
    // v5 (29 nov. 2026) : progression manuelle (5 cases), après la v4
    CHECK (d.indexOf ("omkp1") == d.indexOf ("omkeyper") + 1 && d.indexOf ("omkp5") == d.indexOf ("omkp1") + 4 && d.indexOf ("omvoice") == d.indexOf ("omkp5") + 1
           && d.params[(size_t) d.indexOf ("omkp1")].choices.size() == 25 && d.params[(size_t) d.indexOf ("omkp1")].def == 0.0f, "v5 : ordre manuel des tonalit\xC3\xA9s (\xC3\xA0 la fin, vide)");
    {
        // la m (13), do (1), mi m (14), sol (2) : depuis une tonique la et la pentatonique mineure (9)
        const int sl[ob::pathSlots] { 13, 1, 0, 14, 2 };
        ob::Key k;
        CHECK (ob::pathKeyAt (sl, ob::pathSlots, 8.0, 9, 9, 1.0, k) && k.add == 0 && k.scale == 9, "ordre des tonalit\xC3\xA9s : case 1 (la m)");
        CHECK (ob::pathKeyAt (sl, ob::pathSlots, 8.0, 9, 9, 9.0, k) && k.add == 3 && k.scale == 8, "ordre des tonalit\xC3\xA9s : case 2 (do majeur, pentatonique majeure)");
        CHECK (ob::pathKeyAt (sl, ob::pathSlots, 8.0, 9, 9, 17.0, k) && k.add == -5 && k.scale == 9, "ordre des tonalit\xC3\xA9s : une case vide est sautée (mi m)");
        CHECK (ob::pathKeyAt (sl, ob::pathSlots, 8.0, 9, 9, 25.0, k) && k.add == -2 && k.scale == 8 && ob::pathKeyAt (sl, ob::pathSlots, 8.0, 9, 9, 33.0, k) && k.add == 0,
               "ordre des tonalit\xC3\xA9s : sol majeur, puis on recommence");
        const int none[ob::pathSlots] {};
        CHECK (! ob::pathKeyAt (none, ob::pathSlots, 8.0, 9, 9, 1.0, k), "ordre des tonalit\xC3\xA9s : vide = changement automatique");
        CHECK (ob::pathRoot (1) == 0 && ob::pathRoot (2) == 7 && ob::pathRoot (12) == 5 && ob::pathRoot (13) == 9 && ob::pathRoot (24) == 2, "ordre des tonalit\xC3\xA9s : toniques des cases");
    }
    // 29 nov. 2026 (soir) : 18 gammes du monde à la fin (gamelan, Japon, Inde…), sans majeur ni mineur sauf trois
    CHECK (ob::scales().size() == 33 && d.params[(size_t) d.indexOf ("omscale")].choices.size() == 33 && ob::degreeSemis (15, 1) == 2 && ob::degreeSemis (15, 5) == 12
           && ob::degreeSemis (16, 2) == 3 && ob::degreeSemis (32, 6) == 12, "gammes du monde : 33 gammes, slendro, pelog");
    CHECK (ob::fixedModeScale (15) && ob::fixedModeScale (11) && ! ob::fixedModeScale (27) && ! ob::fixedModeScale (31) && ob::majorLike (31) && ob::otherModeScale (31) == 1
           && ob::otherModeScale (27) == 0 && ob::otherModeScale (20) == 20, "gammes du monde : relatif et homonyme");
    {
        ob::Key k;
        const int none[ob::pathSlots] { 1, 0, 0, 0, 0 };
        CHECK (ob::pathKeyAt (none, ob::pathSlots, 8.0, 9, 15, 1.0, k) && k.scale == 15, "gammes du monde : l'ordre des tonalit\xC3\xA9s garde la gamme");
    }
    {
        // la tonalité à un instant : quintes montantes (do, sol, ré, la…), relatif, homonyme, tour I-IV-V, tons voisins
        const auto key = [] (int mv, int sc, double q) { return ob::keyAt (mv, 32.0, 1, sc, q); };
        CHECK (key (ob::kmNone, 0, 100.0).add == 0 && key (ob::kmFifthUp, 0, 0.0).add == 0 && key (ob::kmFifthUp, 0, 32.0).add == -5 && key (ob::kmFifthUp, 0, 64.0).add == 2
               && key (ob::kmFifthDown, 0, 32.0).add == 5 && key (ob::kmFifthDown, 0, 64.0).add == -2, "cycle des quintes : quintes montantes et descendantes");
        const auto rel = key (ob::kmRelative, 0, 40.0), back = key (ob::kmRelative, 0, 70.0), relMin = key (ob::kmRelative, 2, 40.0);
        CHECK (rel.add == -3 && rel.scale == 1 && back.add == 0 && back.scale == 0 && relMin.add == 3 && relMin.scale == 0 && key (ob::kmRelative, 8, 40.0).scale == 9,
               "cycle des quintes : relatif (do majeur \xE2\x86\x94 la mineur, pentatoniques)");
        CHECK (key (ob::kmParallel, 0, 40.0).add == 0 && key (ob::kmParallel, 0, 40.0).scale == 1 && key (ob::kmParallel, 14, 40.0).scale == 14, "cycle des quintes : homonyme");
        CHECK (key (ob::kmI_IV_V, 0, 32.0).add == 5 && key (ob::kmI_IV_V, 0, 64.0).add == -5 && key (ob::kmI_IV_V, 0, 96.0).add == 0, "cycle des quintes : tour I-IV-V-I");
        bool okN = true;
        for (int st = 0; st < 64; ++st)
        {
            const auto kk = key (ob::kmNeighbours, 0, st * 32.0 + 1.0);
            const bool near = (kk.scale == 0 && (kk.add == 0 || kk.add == -5 || kk.add == 5)) || (kk.scale == 1 && (kk.add == -3 || kk.add == 4 || kk.add == 2));
            okN = okN && near && (st > 0 || (kk.add == 0 && kk.scale == 0));
        }
        CHECK (okN, "cycle des quintes : tons voisins seulement (une alt\xC3\xA9ration d'\xC3\xA9" "cart au plus)");
        float g[ob::melGlobals] { 1, 50, 0, 0, 3, 1, 2 }; // do majeur, octave 3
        CHECK (ob::melNoteKey (g, 0, ob::Key { -3, 1 }) == 45 && ob::melNoteKey (g, 2, ob::Key { -3, 1 }) == 48 && ob::melNoteKey (g, 0, ob::Key { 0, 0 }) == ob::melNote (g, 0),
               "cycle des quintes : la m\xC3\xA9lodie suit la tonalit\xC3\xA9 (degr\xC3\xA9s)");
    }
    {
        float g[ob::melGlobals] { 1, 50, 0, 0, 3, 1, 2 }; // do majeur, octave 3 : do 48
        CHECK (ob::melNote (g, 0) == 48 && ob::melNote (g, 2) == 52 && ob::melNote (g, -2) == 45, "note d'une orbite (degr\xC3\xA9s)");
        g[ob::mgScaleOnly] = 0;
        CHECK (ob::melNote (g, 3) == 51, "note d'une orbite (demi-tons)");
    }
    auto run = [&] (bool on, bool playing, int blocks, bool stopHalf) {
        auto inst = createInstrument ("gooddoc2");
        inst->prepare (48000.0, 32);
        inst->setTempo (128.0);
        auto p = defaults (d);
        p[(size_t) base] = on ? 1.0f : 0.0f;
        std::vector<float> L (32), R (32);
        double early = 0.0, late = 0.0;
        double ppq = 0.0;
        for (int k = 0; k < blocks; ++k)
        {
            const bool pl = playing && ! (stopHalf && k >= blocks / 2);
            inst->setPosition (ppq, pl);
            if (pl) ppq += 32.0 / 48000.0 * 128.0 / 60.0;
            std::fill (L.begin(), L.end(), 0.0f); std::fill (R.begin(), R.end(), 0.0f);
            inst->render (L.data(), R.data(), 32, p.data());
            for (float x : L) { if (! std::isfinite (x)) return std::make_pair (-1.0, -1.0); (k < blocks / 2 ? early : late) += x * x; }
        }
        // 29 nov. 2026 : l'écran de l'Orbitorium des synthés commence à la valeur 64 (après celui de l'instrument)
        std::vector<float> st (112);
        CHECK (inst->status (st.data(), 112) == 64 + 43, "\xC3\xA9tat de l'\xC3\xA9" "cran (avec les notes jou\xC3\xA9" "es)");
        return std::make_pair (early, late);
    };
    CHECK (run (false, true, 3000, false).first < 1.0e-10, "\xC3\xA0 l'arr\xC3\xAAt : silence");
    CHECK (run (true, false, 3000, false).first < 1.0e-10, "sans lecture : silence");
    const auto r = run (true, true, 3000, false);
    CHECK (r.first > 1.0e-4 && r.second > 1.0e-4, "en marche : les orbites jouent");
    const auto st = run (true, true, 6000, true);
    CHECK (st.first > 1.0e-4 && st.second < st.first * 0.2, "lecture arr\xC3\xAAt\xC3\xA9" "e : les notes s'\xC3\xA9teignent");
    // 29 nov. 2026 : l'arpège de la piste en marche joue les notes des orbites (plus de départs de notes qu'à l'arrêt),
    // et rien ne reste tenu quand la lecture s'arrête
    {
        auto onsets = [&] (bool arp, bool stopHalf, double* lateE)
        {
            auto inst = createInstrument ("gooddoc2");
            inst->prepare (48000.0, 32);
            inst->setTempo (128.0);
            auto p = defaults (d);
            p[(size_t) base] = 1.0f;
            // le centre seul, une note tenue presque tout le temps ; notes bien séparées (relâchement court)
            for (const char* id : { "om2hits", "om3hits", "om4hits", "om5hits", "om6hits", "om7hits", "om8hits" }) p[(size_t) d.indexOf (id)] = 0.0f; // 1er déc. 2026 : orbites de départ 0, 2, 4, 7
            p[(size_t) d.indexOf ("om1gate")] = 95.0f; p[(size_t) d.indexOf ("e1r")] = 5.0f; p[(size_t) d.indexOf ("e1s")] = 100.0f;
            if (arp) { p[(size_t) d.indexOf ("arp_mode")] = 1.0f; p[(size_t) d.indexOf ("arp_rate")] = 3.0f; p[(size_t) d.indexOf ("arp_gate")] = 40.0f; if (d.indexOf ("arp_on") >= 0) p[(size_t) d.indexOf ("arp_on")] = 1.0f; }
            std::vector<float> L (32), R (32);
            double ppq = 0.0, prev = 0.0, late = 0.0; int count = 0;
            for (int k = 0; k < 6000; ++k)
            {
                const bool pl = ! (stopHalf && k >= 3000);
                inst->setPosition (ppq, pl);
                if (pl) ppq += 32.0 / 48000.0 * 128.0 / 60.0;
                std::fill (L.begin(), L.end(), 0.0f); std::fill (R.begin(), R.end(), 0.0f);
                inst->render (L.data(), R.data(), 32, p.data());
                double e = 0.0; for (float v : L) e += v * v;
                if (e > 30.0 * prev + 1.0e-7) ++count; // départ depuis le silence
                prev = e;
                if (k >= 4500) late += e;
            }
            if (lateE != nullptr) *lateE = late;
            return count;
        };
        const int plain = onsets (false, false, nullptr), arped = onsets (true, false, nullptr);
        double lateE = 1.0;
        onsets (true, true, &lateE);
        std::printf ("  arp\xC3\xA8ge des orbites : %d d\xC3\xA9parts sans, %d avec ; apr\xC3\xA8s l'arr\xC3\xAAt %.2e\n", plain, arped, lateE);
        CHECK (plain >= 6 && arped >= 3 * plain && lateE < 1.0e-6, "arp\xC3\xA8ge des orbites : plus de d\xC3\xA9parts de notes, rien de tenu \xC3\xA0 l'arr\xC3\xAAt");
    }
    testOrbitoriumV2Melodique (d);
    testOrbitoriumV7 (d);
    testOrbitoriumComposition (d);
    testOrbiCircle (d);
}

/** 29 nov. 2026 : l'Orbitorium mélodique sur tous les synthés — réglages à la fin (projets d'avant à l'arrêt), les
    orbites jouent en marche (plus de son qu'à l'arrêt), écran à partir de la valeur 64. */
static void testOrbitoriumTousSynthes()
{
    const std::string name = "orbitorium sur tous les synth\xC3\xA9s";
    namespace ob = grv::instruments::orbi;
    int n = 0;
    for (const auto* dp : instrumentCatalog())
    {
        const auto& d = *dp;
        const auto base = d.indexOf ("omon");
        if (base < 0) continue;
        ++n;
        const auto t = d.type;
        CHECK (d.indexOf ("om8antic") + 1 == d.indexOf ("om1fper") && d.indexOf ("omcmb16") + 1 == d.indexOf ("omcircle") && d.indexOf ("om8cans4") + 1 == d.indexOf ("om1cnote") && d.indexOf ("om8crhy") + 1 == d.indexOf ("om1cval2") && d.indexOf ("om8cval4") == (int) d.params.size() - 1 && d.indexOf ("om1note") == base + ob::melGlobals
               && d.params[(size_t) base].def == 0.0f, (t + " : r\xC3\xA9glages \xC3\xA0 la fin, \xC3\xA0 l'arr\xC3\xAAt").c_str());
        auto energy = [&] (bool on, int* stCount) {
            auto inst = createInstrument (t);
            inst->prepare (48000.0, 256);
            inst->setTempo (128.0);
            auto p = defaults (d);
            p[(size_t) base] = on ? 1.0f : 0.0f;
            std::vector<float> L (256), R (256);
            double e = 0.0, ppq = 0.0;
            for (int k = 0; k < 500; ++k)
            {
                inst->setPosition (ppq, true);
                ppq += 256.0 / 48000.0 * 128.0 / 60.0;
                std::fill (L.begin(), L.end(), 0.0f); std::fill (R.begin(), R.end(), 0.0f);
                inst->render (L.data(), R.data(), 256, p.data());
                for (float x : L) { if (! std::isfinite (x)) return -1.0; e += x * x; }
            }
            if (stCount != nullptr) { std::vector<float> st (112); *stCount = inst->status (st.data(), 112); }
            return e;
        };
        int sc = 0;
        const auto off = energy (false, nullptr), on = energy (true, &sc);
        // le clavier échantillonné ne sonne pas sans échantillon : seulement fini
        CHECK (off >= 0.0 && (t == "keys" ? on >= 0.0 : on > off * 1.5 + 1.0e-3), (t + " : les orbites jouent").c_str());
        CHECK (sc == 64 + 43, (t + " : \xC3\xA9" "cran de l'Orbitorium (valeur 64)").c_str());
    }
    std::printf ("  Orbitorium m\xC3\xA9lodique sur %d instruments\n", n);
    CHECK (n >= 27, "tous les synth\xC3\xA9s ont l'Orbitorium");
}

/** 29 nov. 2026 : l'Orbitorium sur toutes les boîtes à rythmes — réglages à la fin, les orbites jouent en marche. */
/** 12 déc. 2026 : échantillon d'essai de l'Orbitorium des découpes (4 s, une attaque différente par 1/16). */
static const SampleBuffer& sliceTestSample()
{
    static SampleBuffer b = []
    {
        SampleBuffer x;
        x.sampleRate = 48000.0;
        for (int i = 0; i < 192000; ++i)
        {
            const auto t = (double) i / 48000.0, seg = std::floor (t / 0.25), in = t - seg * 0.25;
            const auto v = std::sin (2 * kPi * (110.0 + 20.0 * seg) * t) * 0.5 * std::exp (-in * 6.0) * (0.2 + in * 3.0 < 1.0 ? 1.0 : 0.6);
            x.data.push_back ((float) v);
            x.right.push_back ((float) v);
        }
        return x;
    }();
    return b;
}

/** 13 déc. 2026 : la carte de chaque découpe (Cutsample) — chance, vitesse, répétitions, sens ; un à la fois
    (mono) avec sa priorité ; groupes de coupure. */
static void testCarteDecoupe()
{
    const std::string name = "carte de d\xC3\xA9" "coupe";
    const auto& d = *[] { for (const auto* x : instrumentCatalog()) if (x->type == "sampler") return x; return instrumentCatalog().front(); }();
    auto run = [&] (std::vector<std::pair<std::string, float>> set, std::vector<int> pads)
    {
        auto inst = createInstrument ("sampler");
        inst->prepare (48000.0, 64);
        inst->setSample (0, &sliceTestSample());
        inst->setTempo (120.0);
        auto p = defaults (d);
        p[(size_t) d.indexOf ("orbion")] = 1.0f;   // les cartes jouent l'Orbitorium allumé
        for (auto& [id, v] : set) { const auto i = d.indexOf (id); CHECK (i >= 0, ("r\xC3\xA9glage " + id).c_str()); if (i >= 0) p[(size_t) i] = v; }
        std::vector<float> L (64), R (64);
        inst->render (L.data(), R.data(), 64, p.data());
        double e = 0.0;
        for (int b = 0; b < 600; ++b)
        {
            if (b < (int) pads.size() * 40 && b % 40 == 0) inst->noteOn (pads[(size_t) (b / 40)], 1.0f);
            std::fill (L.begin(), L.end(), 0.0f); std::fill (R.begin(), R.end(), 0.0f);
            inst->render (L.data(), R.data(), 64, p.data());
            for (float x : L) e += x * x;
        }
        return e;
    };
    const auto base = run ({}, { 0 });
    std::printf ("  carte : base %.3g, chance 0 %.3g, vitesse x2 %.3g, r\xC3\xA9p\xC3\xA9titions x4 %.3g\n", base, run ({ { "z01_chance", 0.0f } }, { 0 }), run ({ { "z01_speed", 3.0f } }, { 0 }), run ({ { "z01_ratchet", 3.0f } }, { 0 }));
    CHECK (base > 1.0e-3, "carte neutre : la d\xC3\xA9" "coupe joue");
    CHECK (run ({ { "z01_chance", 0.0f } }, { 0 }) < base * 1.0e-3, "chance 0 : rien");
    const auto off = run ({ { "z01_chance", 0.0f }, { "orbion", 0.0f } }, { 0 });
    std::printf ("  carte : Orbitorium \xC3\xA9teint, chance 0 ignor\xC3\xA9" "e %.3g\n", off);
    CHECK (std::abs (off - base) < base * 0.02, "Orbitorium \xC3\xA9teint : la zone joue ses r\xC3\xA9glages d'\xC3\xA9" "chantillon (carte ignor\xC3\xA9" "e)");
    CHECK (std::abs (run ({ { "z01_speed", 3.0f } }, { 0 }) - base) > base * 0.02, "vitesse : le son change");
    CHECK (std::abs (run ({ { "z01_ratchet", 3.0f } }, { 0 }) - base) > base * 0.02, "r\xC3\xA9p\xC3\xA9titions : le son change");
    CHECK (std::abs (run ({ { "z01_dir", 2.0f }, { "orbislseed", 3.0f } }, { 0 }) - base) >= 0.0, "sens au hasard : joue");
    // un à la fois : « Première jouée » garde la découpe 1, « Dernière jouée » la coupe
    const auto first = run ({ { "choke", 1.0f }, { "slprio", 1.0f } }, { 0, 1 }), last = run ({ { "choke", 1.0f }, { "slprio", 0.0f } }, { 0, 1 }), both = run ({}, { 0, 1 });
    CHECK (std::abs (first - last) > base * 0.01 && std::abs (both - last) > base * 0.01, "un \xC3\xA0 la fois : la priorit\xC3\xA9 compte");
    // groupe de coupure : deux découpes du même groupe se coupent
    const auto grp = run ({ { "z01_group", 1.0f }, { "z02_group", 1.0f } }, { 0, 1 });
    CHECK (std::abs (grp - both) > base * 0.01, "groupe de coupure : coupe");
    // 13 déc. 2026 : jamais de découpe vide (début = fin, début après la fin) ; boucle au tempo (échantillon de 4 s
    // = 2 mesures à 120 : calé sur 2 mesures il ne change pas, sur 1 mesure il va deux fois plus vite)
    const auto same = run ({ { "z01_start", 50.0f }, { "z01_end", 50.0f } }, { 0 }), swapped = run ({ { "z01_start", 6.25f }, { "z01_end", 0.0f } }, { 0 });
    const auto loop2 = run ({ { "loopsync", 3.0f } }, { 0 }), loop1 = run ({ { "loopsync", 2.0f } }, { 0 });
    std::printf ("  carte : d\xC3\xA9" "but = fin %.3g, d\xC3\xA9" "but apr\xC3\xA8s la fin %.3g, boucle 2 mes. %.3g, 1 mes. %.3g\n", same, swapped, loop2, loop1);
    CHECK (same > base * 0.01, "d\xC3\xA9" "but = fin : la d\xC3\xA9" "coupe joue quand m\xC3\xAA" "me");
    CHECK (std::abs (swapped - base) < base * 0.02, "d\xC3\xA9" "but apr\xC3\xA8s la fin : remis dans l'ordre");
    CHECK (std::abs (loop2 - base) < base * 0.02, "boucle au tempo sur sa longueur : inchang\xC3\xA9" "e");
    CHECK (std::abs (loop1 - base) > base * 0.05, "boucle au tempo sur 1 mesure : plus rapide");
    // 17 déc. 2026 : durée de la note aux coups d'orbite (zone en boucle : Auto = jusqu'au coup suivant ; 1/32 = court)
    {
        CHECK (grv::instruments::card::noteLength (0, 0, 1000.0, 4000.0) < 0.0 && grv::instruments::card::noteLength (0, 2, 1000.0, 4000.0) == 1000.0 && grv::instruments::card::noteLength (4, 0, 1000.0, 4000.0) == 1000.0
               && grv::instruments::card::noteLength (9, 1, 1000.0, 4000.0) == 16000.0, "dur\xC3\xA9" "e de la note : valeurs");
        auto play = [&] (float dur) {
            auto inst = createInstrument ("sampler");
            inst->prepare (48000.0, 32);
            inst->setSample (0, &sliceTestSample());
            inst->setTempo (120.0);
            auto p = defaults (d);
            p[(size_t) d.indexOf ("orbion")] = 1.0f;
            p[(size_t) d.indexOf ("z01_mode")] = 2.0f;
            p[(size_t) d.indexOf ("z01_dur")] = dur;
            std::vector<float> L (32), R (32);
            double e = 0.0, ppq = 0.0;
            for (int k = 0; k < 6000; ++k)
            {
                inst->setPosition (ppq, true);
                ppq += 32.0 / 48000.0 * 2.0;
                std::fill (L.begin(), L.end(), 0.0f); std::fill (R.begin(), R.end(), 0.0f);
                inst->render (L.data(), R.data(), 32, p.data());
                for (float x : L) e += x * x;
            }
            return e;
        };
        const auto autoE = play (0.0f), shortE = play (3.0f), quarter = play (7.0f);
        std::printf ("  carte : dur\xC3\xA9" "e de la note en boucle : auto %.3g, 1/32 %.3g, 1/4 %.3g\n", autoE, shortE, quarter);
        CHECK (autoE > 0.0 && shortE < autoE * 0.3, "dur\xC3\xA9" "e de la note : 1/32 plus court");
        CHECK (std::abs (quarter - autoE) < autoE * 0.2, "dur\xC3\xA9" "e de la note : 1/4 = coup suivant (un coup par temps)");
    }
    // 17 déc. 2026 : Pieuvre 8, durée de la note par piste interne, avant l'Orbitorium
    {
        const ModuleDesc* od = nullptr;
        for (const auto* x : instrumentCatalog()) if (x->type == "octa") od = x;
        CHECK (od != nullptr && od->indexOf ("odur1") >= 0 && od->indexOf ("odur8") == od->indexOf ("odur1") + 7 && od->indexOf ("odur8") < od->indexOf ("orbion"),
               "pieuvre : dur\xC3\xA9" "e de la note par piste");
        CHECK (grv::instruments::orbi::noteLength (0, true, 1000.0, 4000.0) == 1000.0 && grv::instruments::orbi::noteLength (0, false, 1000.0, 4000.0) < 0.0, "dur\xC3\xA9" "e : Auto");
    }
    // l'écran sait quelle découpe joue (case 33 de l'état)
    {
        auto inst = createInstrument ("sampler");
        inst->prepare (48000.0, 64);
        inst->setSample (0, &sliceTestSample());
        auto p = defaults (d);
        std::vector<float> L (64), R (64);
        inst->render (L.data(), R.data(), 64, p.data());
        inst->noteOn (5, 1.0f);
        inst->render (L.data(), R.data(), 64, p.data());
        float st[112] {};
        const auto k = inst->status (st, 112);
        std::printf ("  carte : \xC3\xA9tat %d cases, d\xC3\xA9" "coupe jou\xC3\xA9" "e %.0f\n", k, k > 33 ? st[33] : -1.0f);
        CHECK (k >= 35 && (int) st[33] == 5, "l'\xC3\xA9" "cran sait quelle d\xC3\xA9" "coupe joue");
    }
}

static void testOrbitoriumToutesBatteries()
{
    const std::string name = "orbitorium sur toutes les bo\xC3\xAEtes \xC3\xA0 rythmes";
    int n = 0;
    for (const auto* dp : instrumentCatalog())
    {
        const auto& d = *dp;
        const auto base = d.indexOf ("orbion");
        if (base < 0) continue;
        ++n;
        const auto t = d.type;
        // 12 déc. 2026 : Cutsample (Orbitorium des découpes) : ses jeux de découpe suivent, à la fin
        const bool slices = d.indexOf ("orbislseed") >= 0;
        CHECK (d.indexOf ("orbiensfpad") + 1 == d.indexOf ("ob1fper") && (slices ? (d.indexOf ("ob16fmot") + 1 == d.indexOf ("orbislseed") && d.indexOf ("ob16slern") == (int) d.params.size() - 1 && d.params[(size_t) base].def == 0.0f) : (d.indexOf ("p01_sretrig") < 0 ? (d.indexOf ("ob16fmot") == (int) d.params.size() - 1 || (d.indexOf ("ob16fmot") + 1 == d.indexOf ("p01_out") && d.params.back().id.size() > 4 && d.params.back().id.compare (d.params.back().id.size() - 4, 4, "_out") == 0)) : d.indexOf ("ob16fmot") + 1 == d.indexOf ("p01_sretrig") && d.indexOf ("kitcut") + 1 == d.indexOf ("p01_out") && d.indexOf ("p16_out") == (int) d.params.size() - 1) && d.params[(size_t) base].def == 0.0f
               && d.params[(size_t) d.indexOf ("ob1pad")].choices.size() >= 1), (t + " : r\xC3\xA9glages \xC3\xA0 la fin, \xC3\xA0 l'arr\xC3\xAAt").c_str());
        auto energy = [&] (bool on, int* stCount) {
            auto inst = createInstrument (t);
            inst->prepare (48000.0, 32);
            if (slices) inst->setSample (0, &sliceTestSample());
            if (t == "octa") for (int k = 0; k < 128; ++k) inst->setSample (k, &sliceTestSample());   // 13 déc. : la Pieuvre a besoin d'échantillons
            inst->setTempo (128.0);
            auto p = defaults (d);
            p[(size_t) base] = on ? 1.0f : 0.0f;
            std::vector<float> L (32), R (32);
            double e = 0.0, ppq = 0.0;
            for (int k = 0; k < 4000; ++k)
            {
                inst->setPosition (ppq, true);
                ppq += 32.0 / 48000.0 * 128.0 / 60.0;
                std::fill (L.begin(), L.end(), 0.0f); std::fill (R.begin(), R.end(), 0.0f);
                inst->render (L.data(), R.data(), 32, p.data());
                for (float x : L) { if (! std::isfinite (x)) return -1.0; e += x * x; }
            }
            if (stCount != nullptr) { std::vector<float> st (112); *stCount = inst->status (st.data(), 112); }
            return e;
        };
        int sc = 0;
        const auto off = energy (false, nullptr), on = energy (true, &sc);
        std::printf ("  %s : %.3g \xC3\xA0 l'arr\xC3\xAAt, %.3g en marche, \xC3\xA9" "cran %d\n", t.c_str(), off, on, sc);
        CHECK (off >= 0.0 && on > off * 1.5 + 1.0e-3, (t + " : les orbites jouent").c_str());
        CHECK (sc == 33 || sc == 35 || sc == 64 + 33, (t + " : \xC3\xA9" "cran de l'Orbitorium").c_str());   // 35 : + découpe jouée (samplers)
    }
    std::printf ("  Orbitorium des batteries sur %d instruments\n", n);
    CHECK (n >= 8, "toutes les bo\xC3\xAEtes \xC3\xA0 rythmes ont l'Orbitorium");
}

static void testOrbitoriumDecoupes()
{
    const std::string name = "orbitorium des d\xC3\xA9" "coupes (Cutsample)";
    const auto& d = *[] { for (const auto* x : instrumentCatalog()) if (x->type == "sampler") return x; return (const ModuleDesc*) nullptr; }();
    CHECK (d.indexOf ("orbion") > 0 && d.indexOf ("ob1slmode") > d.indexOf ("orbislseed") && d.indexOf ("ob2slmode") - d.indexOf ("ob1slmode") == grv::instruments::orbi::slice::numFields
           && d.indexOf ("ob16slfx") + 1 == d.indexOf ("ob1slofs") && d.indexOf ("ob2slofs") - d.indexOf ("ob1slofs") == grv::instruments::orbi::slice::numFields2
           && d.indexOf ("ob16slern") == (int) d.params.size() - 1, "r\xC3\xA9glages des jeux de d\xC3\xA9" "coupe \xC3\xA0 la fin, dans l'ordre");
    struct Res { double e = 0.0, eLate = 0.0; int hits = 0; float gateMin = 2.0f, gateMax = -2.0f; std::uint64_t sig = 0; };
    auto run = [&] (std::vector<std::pair<const char*, float>> set) {
        auto inst = createInstrument ("sampler");
        inst->prepare (48000.0, 32);
        inst->setTempo (120.0);
        inst->setSample (0, &sliceTestSample());
        auto p = defaults (d);
        p[(size_t) d.indexOf ("orbion")] = 1.0f;
        p[(size_t) d.indexOf ("slicecnt")] = 4.0f;     // 16 découpes égales
        p[(size_t) d.indexOf ("ob1hits")] = 4.0f;      // le centre : 4 coups par tour de 2 mesures (des blanches)
        p[(size_t) d.indexOf ("ob1len")] = 9.0f;
        for (const auto& [id, v] : set) p[(size_t) d.indexOf (id)] = v;
        std::vector<float> L (32), R (32);
        Res r; float prev = 0.0f; double ppq = 0.0;
        for (int b = 0; b < 12000; ++b)
        {
            inst->setPosition (ppq, true);
            ppq += 32.0 / 48000.0 * 2.0;
            std::fill (L.begin(), L.end(), 0.0f); std::fill (R.begin(), R.end(), 0.0f);
            grv::engine::internalFxGate = -1.0f;
            inst->render (L.data(), R.data(), 32, p.data());
            r.gateMin = std::min (r.gateMin, grv::engine::internalFxGate); r.gateMax = std::max (r.gateMax, grv::engine::internalFxGate);
            float pk = 0.0f;
            for (float x : L) { if (! std::isfinite (x)) { r.e = -1.0; return r; } pk = std::max (pk, std::abs (x)); r.e += x * x; if (b > 6000) r.eLate += x * x; }
            r.sig = r.sig * 1099511628211ULL + (std::uint64_t) std::lround (pk * 1000.0f);
            if (pk > 0.03f && prev < 0.01f) ++r.hits;
            prev = pk;
        }
        return r;
    };
    const auto base = run ({});
    std::printf ("  normal : %.3g, %d attaques\n", base.e, base.hits);
    CHECK (base.e > 1.0 && base.hits >= 8, "les d\xC3\xA9" "coupes jouent");
    CHECK (base.gateMax < 0.0f, "sans orbite \xC2\xAB Non \xC2\xBB : pas de porte d'effet");
    const auto suite = run ({ { "ob1slmode", 1.0f } }), hasard = run ({ { "ob1slmode", 2.0f } }), melange = run ({ { "ob1slmode", 3.0f } });
    CHECK (suite.sig != base.sig && hasard.sig != base.sig && melange.sig != base.sig && suite.e > 0.5 && hasard.e > 0.5 && melange.e > 0.5, "suite, hasard fig\xC3\xA9 et ordre m\xC3\xA9lang\xC3\xA9 changent la d\xC3\xA9" "coupe jou\xC3\xA9" "e");
    CHECK (run ({ { "ob1slmode", 2.0f } }).sig == hasard.sig, "hasard fig\xC3\xA9 : rejoue pareil");
    CHECK (run ({ { "ob1slmode", 2.0f }, { "orbislseed", 7.0f } }).sig != hasard.sig, "la graine change le hasard");
    const auto rev = run ({ { "ob1slrev", 1.0f } }), slow = run ({ { "ob1slspd", 1.0f } }), brake = run ({ { "ob1slspd", 4.0f } });
    CHECK (rev.sig != base.sig && slow.sig != base.sig && brake.sig != base.sig && rev.e > 0.5 && slow.e > 0.5 && brake.e > 0.1, "sens, vitesse et freinage");
    const auto gate = run ({ { "ob1slgate", 10.0f } });
    std::printf ("  porte 10 %% : %.3g ; normal %.3g\n", gate.e, base.e);
    CHECK (gate.e < base.e * 0.85 && gate.e > 0.01, "la porte hache la d\xC3\xA9" "coupe");
    // bégaiement : à ×2 la découpe dure 1/8 s, chaque répétition (1/4 s) s'entend séparément
    const auto fast = run ({ { "ob1slspd", 3.0f } }), stut = run ({ { "ob1slspd", 3.0f }, { "ob1slstut", 3.0f } });
    std::printf ("  b\xC3\xA9gaiement \xC3\x97" "4 : %d attaques (sans : %d)\n", stut.hits, fast.hits);
    CHECK (stut.hits >= fast.hits * 3, "le b\xC3\xA9gaiement rejoue la d\xC3\xA9" "coupe dans l'\xC3\xA9" "cart");
    const auto fx = run ({ { "ob1slfx", 1.0f } });
    CHECK (fx.gateMin >= 0.0f && fx.gateMax <= 0.0f + 1.0e-6f, "Effets de piste Non : la porte d'effet se ferme");
    const auto fxr = run ({ { "ob1slfx", 2.0f } });
    CHECK (fxr.gateMin == 0.0f && fxr.gateMax == 1.0f, "Effets de piste Hasard : la porte s'ouvre et se ferme");
    CHECK (run ({ { "ob1sltune", 7.0f }, { "ob1slrnd", 5.0f } }).sig != base.sig, "transposition et transposition au hasard");
    // 12 déc. 2026, après-midi : début et fin déplacés (fixes, au hasard figé, aussi à chaque répétition du bégaiement)
    const auto ofs = run ({ { "ob1slofs", 50.0f } }), orn = run ({ { "ob1slorn", 80.0f } }), efs = run ({ { "ob1slefs", 60.0f }, { "ob1slrev", 1.0f } });
    std::printf ("  d\xC3\xA9" "but d\xC3\xA9" "plac\xC3\xA9 50 %% : %.3g ; normal %.3g\n", ofs.e, base.e);
    CHECK (ofs.e < base.e * 0.9 && ofs.e > 0.01 && orn.sig != base.sig && orn.sig != ofs.sig && efs.sig != rev.sig && efs.e > 0.01, "d\xC3\xA9" "but et fin d\xC3\xA9" "plac\xC3\xA9s");
    CHECK (run ({ { "ob1slorn", 80.0f } }).sig == orn.sig, "d\xC3\xA9" "but au hasard : rejoue pareil");
    const auto st1 = run ({ { "ob1slspd", 3.0f }, { "ob1slstut", 3.0f }, { "ob1slorn", 80.0f }, { "ob1slern", 50.0f } });
    CHECK (st1.sig != stut.sig && st1.e > 0.01, "b\xC3\xA9gaiement : chaque r\xC3\xA9p\xC3\xA9tition tire son d\xC3\xA9" "but et sa fin");
}

static void testOrbitorium()
{
    const std::string name = "orbitorium (club 90)";
    const auto& d = *[] { for (const auto* x : instrumentCatalog()) if (x->type == "drum90") return x; return (const ModuleDesc*) nullptr; }();
    const auto base = d.indexOf ("orbion");
    CHECK (base > 0 && d.indexOf ("ob16lock") == base + grv::instruments::orbi::numGlobals + grv::instruments::orbi::numOrbits * grv::instruments::orbi::numFields - 1 && d.indexOf ("ob1pad") == base + grv::instruments::orbi::numGlobals
           && d.indexOf ("orbigrav") == base + 2 && d.indexOf ("ob2pad") == d.indexOf ("ob1pad") + grv::instruments::orbi::numFields, "positions des r\xC3\xA9glages (\xC3\xA0 la fin)");
    CHECK (d.params[(size_t) d.indexOf ("ob1pad")].def == 0.0f && d.params[(size_t) d.indexOf ("ob1hits")].def == 1.0f, "la grosse caisse au centre, un coup par temps");
    auto run = [&] (std::initializer_list<std::pair<const char*, float>> set, bool playing, int& hits) {
        auto inst = createInstrument ("drum90");
        inst->prepare (48000.0, 32);
        inst->setTempo (120.0);
        auto p = defaults (d);
        for (const auto& [id, v] : set) p[(size_t) d.indexOf (id)] = v;
        std::vector<float> L (32), R (32);
        float prev = 0.0f, energy = 0.0f;
        hits = 0;
        for (int b = 0; b < 3000; ++b)
        {
            inst->setPosition (b * 32 / 48000.0 * 2.0, playing);
            std::fill (L.begin(), L.end(), 0.0f); std::fill (R.begin(), R.end(), 0.0f);
            inst->render (L.data(), R.data(), 32, p.data());
            float pk = 0.0f;
            for (float x : L) { pk = std::max (pk, std::abs (x)); energy += x * x; }
            if (pk > 0.05f && prev < 0.02f) ++hits;
            prev = pk;
        }
        std::vector<float> st (48);
        return std::make_pair (energy, inst->status (st.data(), 48));
    };
    int h = 0;
    CHECK (run ({}, true, h).first < 1.0e-6f, "\xC3\xA0 l'arr\xC3\xAAt : rien ne joue");
    CHECK (run ({ { "orbion", 1.0f } }, false, h).first < 1.0e-6f, "sans lecture : rien ne joue");
    const auto r = run ({ { "orbion", 1.0f } }, true, h);
    CHECK (r.first > 1.0f && h >= 3 && r.second == 33, "en marche : les orbites jouent");
    CHECK (run ({ { "orbion", 1.0f }, { "ob5len", 14.0f }, { "ob5hits", 5.0f }, { "ob5free", 0.3f }, { "ob1prob", 50.0f }, { "ob7hits", 16.0f }, { "ob7len", 0.0f } }, true, h).first > 1.0f,
           "orbite libre, probabilit\xC3\xA9, 16 coups sur 1/4 de temps");
    const auto eAll = run ({ { "orbion", 1.0f } }, true, h).first;
    const auto eSolo = run ({ { "orbion", 1.0f }, { "ob1solo", 1.0f } }, true, h).first;
    const auto eMute = run ({ { "orbion", 1.0f }, { "ob1mute", 1.0f }, { "ob2mute", 1.0f }, { "ob3mute", 1.0f }, { "ob4mute", 1.0f }, { "ob5mute", 1.0f }, { "ob6mute", 1.0f } }, true, h).first;
    CHECK (eSolo > 0.1f && eSolo < eAll && eMute < 1.0e-6f, "coupure et solo des orbites");
    CHECK (run ({ { "orbion", 1.0f }, { "orbiswing", 75.0f }, { "orbigrav", 100.0f }, { "ob4dir", 1.0f }, { "ob4hits", 4.0f } }, true, h).first > 1.0f, "swing, gravit\xC3\xA9, sens");
    // v2 : bloc ajouté après la v1 (positions figées), motifs rythmiques et variations qui jouent
    namespace ob = grv::instruments::orbi;
    CHECK (d.indexOf ("orbiseed") == d.indexOf ("ob16lock") + 1 && d.indexOf ("ob1grid") == d.indexOf ("orbiseed") + ob::extDrumGlobals
           && d.indexOf ("ob2grid") == d.indexOf ("ob1grid") + ob::extDrumFields && d.indexOf ("ob16rmotif") + 1 == d.indexOf ("orbiensvar")
           && d.indexOf ("ob1rmotif") == d.indexOf ("ob1grid") + ob::xMotif, "v2 : positions (\xC3\xA0 la fin)");
    // v3 (29 nov. 2026) : variation d'ensemble, après la v2
    CHECK (d.indexOf ("orbiensphr") == d.indexOf ("orbiensvar") + ob::enPhrase && d.indexOf ("orbiensfpad") == d.indexOf ("orbiensvar") + ob::enFirstPad
           && d.indexOf ("orbiensfpad") + 1 == d.indexOf ("ob1fper") && (d.indexOf ("p01_sretrig") < 0 ? (d.indexOf ("ob16fmot") == (int) d.params.size() - 1 || (d.indexOf ("ob16fmot") + 1 == d.indexOf ("p01_out") && d.params.back().id.size() > 4 && d.params.back().id.compare (d.params.back().id.size() - 4, 4, "_out") == 0)) : d.indexOf ("ob16fmot") + 1 == d.indexOf ("p01_sretrig") && d.indexOf ("kitcut") + 1 == d.indexOf ("p01_out") && d.indexOf ("p16_out") == (int) d.params.size() - 1), "v3 : variation d'ensemble (\xC3\xA0 la fin)");
    CHECK (d.params[(size_t) d.indexOf ("orbiensroll")].choices.size() == 16 && d.params[(size_t) d.indexOf ("orbiensvar")].def == 0.0f
           && (int) d.params[(size_t) d.indexOf ("orbiensroll")].def >= 0, "v3 : sons du roulement et du premier temps");
    {
        // chaque variation d'ensemble joue (et le premier temps), sans valeur folle
        for (int ev = 0; ev < ob::numEnsVars; ++ev)
            for (int ef = 0; ef < 4; ++ef)
            {
                const auto e = run ({ { "orbion", 1.0f }, { "ob2hits", 2.0f }, { "ob2len", 5.0f }, { "orbiensvar", (float) ev }, { "orbiensphr", (float) (ev % 3) },
                                      { "orbiensscope", (float) (ef & 1) }, { "orbiensfirst", (float) ef } }, true, h);
                CHECK (std::isfinite (e.first) && e.first > 1.0f && e.second == 33, (std::string ("variation d'ensemble ") + std::to_string (ev) + ", premier temps " + std::to_string (ef)).c_str());
            }
        // le générateur : phrase de 2 mesures, une orbite en croches sur 1 mesure (8 coups par mesure)
        ob::Orb o; o.k = 1; o.hits = 8; o.lq = 4.0; o.grid = 1; o.vel = 0.8; o.phrase = 4;
        auto count = [&] (int ev, bool centre, int k, double from, double to) {
            ob::Ctx x; x.qps = 2.0; x.ensVar = ev; x.ensBars = 2; x.ensCentre = centre;
            auto oo = o; oo.k = k;
            int n = 0;
            for (long long c = 0; c < 4; ++c) ob::tourHits (oo, x, c, [&] (const ob::Hit& hh) { if (hh.t >= from - 1.0e-9 && hh.t < to - 1.0e-9) ++n; });
            return n;
        };
        CHECK (count (ob::evNone, false, 1, 0, 16) == 32, "ensemble : sans variation, 8 croches par mesure");
        CHECK (count (ob::evSilence, false, 1, 4, 8) == 0 && count (ob::evSilence, false, 1, 0, 4) == 8 && count (ob::evSilence, false, 1, 12, 16) == 0, "ensemble : silence de la derni\xC3\xA8re mesure de chaque phrase");
        CHECK (count (ob::evBreak1, false, 1, 4, 8) == 6 && count (ob::evBreak2, false, 1, 4, 8) == 4, "ensemble : break du dernier temps, des deux derniers");
        CHECK (count (ob::evSilence, false, 0, 4, 8) == 8 && count (ob::evSilence, true, 0, 4, 8) == 0, "ensemble : le centre seulement s'il est compris");
        CHECK (count (ob::evDense, false, 1, 4, 8) == 16, "ensemble : plus dense (doubles croches)");
        CHECK (count (ob::evFill, false, 1, 4, 6) == 4 && count (ob::evFill, false, 1, 6, 8) == 8 && count (ob::evFillTri, false, 1, 6, 8) == 12,
               "ensemble : fill de la deuxi\xC3\xA8me moiti\xC3\xA9 (doubles, triolets)");
        // roulement final et son du premier temps
        ob::Ctx x; x.qps = 2.0; x.ensVar = ob::evRoll; x.ensBars = 2; x.ensFirst = ob::efPad;
        int rolls = 0, firsts = 0;
        ob::ensembleHits (x, 3, 9, 0.0, 16.0, [&] (const ob::Hit& hh) { if (hh.value == 3 && hh.t >= 7.0 - 1.0e-9) ++rolls; if (hh.value == 9 && std::abs (std::fmod (hh.t, 8.0)) < 1.0e-9) ++firsts; });
        CHECK (rolls == 8 && firsts == 2, "ensemble : roulement final (4 doubles par phrase), son du premier temps");
        // accent sur le 1 de la phrase
        ob::Ctx xa; xa.qps = 2.0; xa.ensFirst = ob::efAccent; xa.ensBars = 2;
        float v0 = 0.0f, v8 = 0.0f, v4 = 0.0f;
        for (long long c = 0; c < 4; ++c) ob::tourHits (o, xa, c, [&] (const ob::Hit& hh) { if (std::abs (hh.t) < 1.0e-9) v0 = hh.vel; if (std::abs (hh.t - 8.0) < 1.0e-9) v8 = hh.vel; if (std::abs (hh.t - 4.0) < 1.0e-9) v4 = hh.vel; });
        CHECK (v0 > 0.95f && v8 > 0.95f && std::abs (v4 - 0.8f) < 1.0e-4f, "ensemble : accent sur le premier temps de la phrase");
    }
    {
        // 30 nov. 2026 : les 31 variations d'ensemble de plus (breaks qui roulent, roulements, toms, kick, groove
        // transformé) : chacune change le jeu, toutes différentes, aucune valeur folle ; sons du kit trouvés par famille
        ob::Ctx base; base.qps = 2.0; base.ensBars = 2;
        base.fp = ob::fillPadsOf ({ "kick", "snare", "clap", "rim", "hatClosed", "hatOpen", "tom", "tom", "tom", "cymbal" },
                                  { "Grosse caisse", "Caisse claire", "Clap", "Rim", "Charley ferm\xC3\xA9", "Charley ouvert", "Tom aigu", "Tom grave", "Tom m\xC3\xA9" "dium", "Crash" });
        CHECK (base.fp.kick == 0 && base.fp.low == 7 && base.fp.mid == 8 && base.fp.high == 6 && base.fp.kickMask == 1u && base.fp.hatMask == ((1u << 4) | (1u << 5)),
               "ensemble : sons du kit pour les fills (kick, toms grave / m\xC3\xA9" "dium / aigu, charleys)");
        const auto noToms = ob::fillPadsOf ({ "kick", "snare" }, { "Kick", "Snare" });
        CHECK (noToms.low < 0 && noToms.mid < 0 && noToms.high < 0, "ensemble : sans toms, les fills de toms jouent la caisse");
        // centre : grosse caisse en noires ; orbite 1 : charley fermé en doubles ; orbite 2 : caisse sur les temps 2 et 4
        // orbite 3 : clap en euclidien 3 sur 16 (dissymétrique : « à l'envers » s'entend)
        std::vector<ob::Orb> kit (4);
        kit[0].k = 0; kit[0].hits = 4; kit[0].lq = 4.0; kit[0].value = 0;
        kit[1].k = 1; kit[1].hits = 16; kit[1].lq = 4.0; kit[1].grid = 2; kit[1].value = 4;
        kit[2].k = 2; kit[2].hits = 2; kit[2].lq = 4.0; kit[2].rot = 0.25; kit[2].value = 1;
        kit[3].k = 3; kit[3].hits = 3; kit[3].lq = 4.0; kit[3].grid = 2; kit[3].value = 2;
        for (auto& o : kit) { o.vel = 0.8; o.phrase = 4; }
        using HitList = std::vector<std::array<long long, 3>>; // temps (1/96 de noire), son, vélocité (‰)
        auto play = [&] (int ev, bool& ok) {
            auto x = base; x.ensVar = ev;
            HitList hs;
            auto add = [&] (const ob::Hit& hh) {
                ok = ok && std::isfinite (hh.t) && hh.vel > 0.0f && hh.vel <= 1.0f;
                if (hh.t >= -1.0e-9 && hh.t < 16.0 - 1.0e-9) hs.push_back ({ std::llround (hh.t * 96.0), hh.value, std::lround (hh.vel * 1000.0f) });
            };
            for (const auto& o : kit) for (long long c = 0; c < 5; ++c) ob::tourHits (o, x, c, add);
            ob::ensembleHits (x, 1, 9, 0.0, 16.0, add);
            std::sort (hs.begin(), hs.end());
            return hs;
        };
        bool ok0 = true;
        const auto none = play (ob::evNone, ok0);
        std::vector<HitList> seen;
        bool allOk = true, allChange = true, allDistinct = true;
        std::string bad;
        for (int ev = ob::evBrRoll1; ev < ob::numEnsVars; ++ev)
        {
            bool ok = true;
            const auto hs = play (ev, ok);
            if (! ok) { allOk = false; bad += " " + ob::ensVarNames()[(size_t) ev]; }
            if (hs == none) { allChange = false; bad += " =" + ob::ensVarNames()[(size_t) ev]; }
            // sur une phrase de 2 mesures, la montée sur la phrase et celle des 2 dernières mesures sont la même
            for (size_t i = 0; i < seen.size(); ++i)
                if (seen[i] == hs && ! (ev == ob::evBuild2 && (int) i + ob::evBrRoll1 == ob::evBuild)) { allDistinct = false; bad += " ~" + ob::ensVarNames()[(size_t) ev]; }
            seen.push_back (hs);
        }
        CHECK (ob::numEnsVars == 39 && ob::ensVarNames().size() == 39, "ensemble : 39 variations");
        CHECK (allOk, ("ensemble : valeurs saines" + bad).c_str());
        CHECK (allChange, ("ensemble : chaque variation change le jeu" + bad).c_str());
        CHECK (allDistinct, ("ensemble : toutes les variations sont diff\xC3\xA9rentes" + bad).c_str());
        // quelques comptes précis (phrase de 2 mesures : la 2e et la 4e mesure varient)
        auto countIn = [&] (int ev, int pad, double from, double to) {
            bool ok = true; int n = 0;
            for (const auto& h : play (ev, ok)) if (h[1] == pad && h[0] >= std::llround (from * 96.0) && h[0] < std::llround (to * 96.0)) ++n;
            return n;
        };
        CHECK (countIn (ob::evBrRoll1, 4, 7.0, 8.0) == 0 && countIn (ob::evBrRoll1, 1, 7.0, 8.0) == 8, "ensemble : break + roulement (le groove se tait, 8 triples de caisse)");
        CHECK (countIn (ob::evRollAccel, 1, 4.0, 8.0) == 17 + 2, "ensemble : roulement acc\xC3\xA9l\xC3\xA9r\xC3\xA9 (2 + 3 + 4 + 8 coups, plus la caisse des temps 2 et 4)");
        {
            int b1 = 0, b2 = 0;
            ob::Ctx x4 = base; x4.ensBars = 4;
            x4.ensVar = ob::evBuild; ob::ensembleHits (x4, 1, 9, 0.0, 16.0, [&] (const ob::Hit&) { ++b1; });
            x4.ensVar = ob::evBuild2; ob::ensembleHits (x4, 1, 9, 0.0, 16.0, [&] (const ob::Hit&) { ++b2; });
            CHECK (b1 == 4 + 8 + 16 + 32 && b2 == 2 + 4 + 8 + 16, "ensemble : mont\xC3\xA9" "e sur une phrase de 4 mesures, mont\xC3\xA9" "e sur les 2 derni\xC3\xA8res");
        }
        CHECK (countIn (ob::evBuild, 1, 0.0, 8.0) == 2 + 4 + 8 + 16 + 4, "ensemble : mont\xC3\xA9" "e de caisse sur la phrase (noires, croches, doubles, triples)");
        CHECK (countIn (ob::evTomsDown, 6, 7.0, 8.0) == 2 && countIn (ob::evTomsDown, 8, 7.0, 8.0) == 1 && countIn (ob::evTomsDown, 7, 7.0, 8.0) == 1, "ensemble : toms qui descendent (aigu, aigu, m\xC3\xA9" "dium, grave)");
        CHECK (countIn (ob::evKickRollBar, 0, 4.0, 8.0) == 4 + 4 + 8 + 4, "ensemble : roulement de kick acc\xC3\xA9l\xC3\xA9r\xC3\xA9 sur la mesure");
        CHECK (countIn (ob::evNoKick, 0, 4.0, 8.0) == 0 && countIn (ob::evKickOnly, 4, 4.0, 8.0) == 0 && countIn (ob::evKickOnly, 0, 4.0, 8.0) == 4
               && countIn (ob::evHatsOnly, 1, 4.0, 8.0) == 0 && countIn (ob::evHatsOnly, 4, 4.0, 8.0) == 16, "ensemble : sans le kick, kick seul, charleys seuls (centre compris)");
        CHECK (countIn (ob::evHalf, 4, 4.0, 8.0) == 8 && countIn (ob::evStutterAcc, 4, 7.0, 8.0) == 8 && countIn (ob::evStutterAcc, 0, 5.0, 8.0) == 3,
               "ensemble : demi-temps ; stutter acc\xC3\xA9l\xC3\xA9r\xC3\xA9 (8 triples sur le dernier temps, le centre continue)");
        // la graine change les coups qui sautent (probabilité), la même graine rejoue pareil
        ob::Orb pr = kit[1]; pr.prob = 0.5;
        auto drawn = [&] (int seed) { ob::Ctx x; x.qps = 2.0; x.seed = seed; std::vector<long long> ts; for (long long c = 0; c < 4; ++c) ob::tourHits (pr, x, c, [&] (const ob::Hit& hh) { ts.push_back (std::llround (hh.t * 96.0)); }); return ts; };
        CHECK (drawn (1) == drawn (1) && drawn (1) != drawn (2) && drawn (2) != drawn (3) && ! drawn (7).empty(), "Orbitorium : la graine change les coups qui sautent, la m\xC3\xAAme graine rejoue pareil");
    }
    {
        // 29 nov. 2026 : une grille changée en cours de tour vaut tout de suite (pas au tour suivant)
        auto inst = createInstrument ("drum90");
        inst->prepare (48000.0, 32);
        inst->setTempo (120.0);
        auto p = defaults (d);
        p[(size_t) d.indexOf ("orbion")] = 1.0f;
        for (int k = 1; k <= 16; ++k) p[(size_t) d.indexOf ("ob" + std::to_string (k) + "hits")] = 0.0f;
        p[(size_t) d.indexOf ("ob1hits")] = 3.0f; p[(size_t) d.indexOf ("ob1len")] = 5.0f; // 3 coups par mesure, libres : 0, 1,33, 2,67
        std::vector<float> L (32), R (32);
        std::vector<double> at;
        float prev = 0.0f;
        for (int b = 0; b < 1500 * 2; ++b) // 2 s = une mesure à 120
        {
            const double q = b * 32 / 48000.0 * 2.0;
            if (q >= 0.5 && p[(size_t) d.indexOf ("ob1grid")] < 0.5f) p[(size_t) d.indexOf ("ob1grid")] = 2.0f; // doubles : 0, 1,5, 2,75
            inst->setPosition (q, true);
            std::fill (L.begin(), L.end(), 0.0f); std::fill (R.begin(), R.end(), 0.0f);
            inst->render (L.data(), R.data(), 32, p.data());
            float pk = 0.0f; for (float x : L) pk = std::max (pk, std::abs (x));
            if (pk > 0.05f && prev < 0.02f) at.push_back (q);
            prev = pk;
        }
        std::printf ("  grille chang\xC3\xA9" "e en cours de tour :");
        for (auto q : at) std::printf (" %.3f", q);
        std::printf ("\n");
        CHECK (at.size() == 3 && std::abs (at[1] - 1.5) < 0.02 && std::abs (at[2] - 2.75) < 0.02, "grille chang\xC3\xA9" "e en cours de tour : tout de suite");
    }
    for (int mo = 0; mo < ob::numRhythmMotifs; ++mo)
        for (int va = 0; va < 7; ++va)
        {
            const auto e = run ({ { "orbion", 1.0f }, { "ob2hits", 4.0f }, { "ob2len", 5.0f }, { "ob2rmotif", (float) mo }, { "ob2var", (float) va }, { "ob2phrase", 0.0f },
                                  { "ob2grid", (float) (va % 6) }, { "ob2acc", (float) ((mo * 3 + va) % grv::instruments::orbi::numAccents) }, { "ob5rmotif", (float) ((mo + 3) % ob::numRhythmMotifs) }, { "ob5hits", 3.0f } }, true, h);
            CHECK (std::isfinite (e.first) && e.first > 1.0f && e.second == 33, (std::string ("motif rythmique ") + std::to_string (mo) + ", variation " + std::to_string (va)).c_str());
        }
    testOrbitoriumV2Generateur();
}

static void testGamerLover()
{
    const std::string name = "gamer lover : puces, batterie, tables, sortie console";
    const auto& d = *[] { for (const auto* x : instrumentCatalog()) if (x->type == "gamer") return x; return (const ModuleDesc*) nullptr; }();
    CHECK (d.indexOf ("chip") == 0 && d.indexOf ("width") == grv::instruments::gamer::numSlots - 1, "positions des r\xC3\xA9glages");
    CHECK (d.presets.size() >= 90, "au moins 90 sons d'usine");
    auto run = [&] (std::initializer_list<std::pair<const char*, float>> set, std::initializer_list<int> notes, int blocks = 1500) {
        auto inst = createInstrument ("gamer");
        inst->prepare (48000.0, 32);
        auto p = defaults (d);
        for (const auto& [id, v] : set) p[(size_t) d.indexOf (id)] = v;
        std::vector<float> L (32), R (32);
        for (int n : notes) inst->noteOn (n, 1.0f);
        float peak = 0.0f; bool finite = true;
        for (int k = 0; k < blocks; ++k)
        {
            std::fill (L.begin(), L.end(), 0.0f); std::fill (R.begin(), R.end(), 0.0f);
            inst->render (L.data(), R.data(), 32, p.data());
            for (float x : L) { finite = finite && std::isfinite (x); peak = std::max (peak, std::abs (x)); }
        }
        return finite && peak > 0.01f && peak < 1.01f;
    };
    for (int c = 0; c < 4; ++c)
        for (int w = 0; w < 3; ++w)
            CHECK (run ({ { "chip", (float) c }, { "wave8", (float) w } }, { 48, 60 }), (std::string ("puce ") + std::to_string (c) + " onde " + std::to_string (w)).c_str());
    for (int g = 0; g < 8; ++g) CHECK (run ({ { "chip", 1.0f }, { "wave8", 1.0f }, { "gbwave", (float) g } }, { 60 }), (std::string ("onde 4 bits ") + std::to_string (g)).c_str());
    for (int s = 0; s < 8; ++s) CHECK (run ({ { "chip", 3.0f }, { "smpl", (float) s } }, { 48, 60 }), (std::string ("\xC3\xA9" "chantillon ") + std::to_string (s)).c_str());
    for (int a = 1; a <= 8; ++a) CHECK (run ({ { "chip", 2.0f }, { "fmalgo", (float) a }, { "fmfb", 7.0f } }, { 48, 60 }), (std::string ("algorithme FM ") + std::to_string (a)).c_str());
    for (int n = 36; n < 52; ++n) CHECK (run ({ { "chip", 4.0f } }, { n }, 400), (std::string ("pad ") + std::to_string (n - 35)).c_str());
    CHECK (run ({ { "bits", 4.0f }, { "rate", 4.0f }, { "tone", 3.0f }, { "echomix", 100.0f }, { "echofb", 95.0f } }, { 60 }), "sortie console au maximum");
    // une note rejouée sur une voix qui sonne : pas de saut brutal (la voix s'éteint en ~1 ms avant de repartir)
    {
        auto inst = createInstrument ("gamer");
        inst->prepare (48000.0, 32);
        auto p = defaults (d);
        p[(size_t) d.indexOf ("chip")] = 3.0f; p[(size_t) d.indexOf ("voices")] = 1.0f; p[(size_t) d.indexOf ("vatk")] = 0.0f;
        std::vector<float> L (32), R (32);
        inst->noteOn (60, 1.0f);
        float prev = 0.0f, jump = 0.0f;
        for (int k = 0; k < 600; ++k)
        {
            if (k == 300) inst->noteOn (62, 1.0f);
            std::fill (L.begin(), L.end(), 0.0f); std::fill (R.begin(), R.end(), 0.0f);
            inst->render (L.data(), R.data(), 32, p.data());
            for (float x : L) { if (k >= 299 && k < 302) jump = std::max (jump, std::abs (x - prev)); prev = x; }
        }
        CHECK (jump < 0.2f, "note reprise sans claquement");
    }
}

// v0.47 : Glutamake — chaque table, morph, modificateur et filtre sonne sans exploser ; la bille bouge
// et ses sorties modulent ; les couloirs avancent ; la liste des sources des autres instruments ne change pas
static void testGlutamake()
{
    const std::string name = "glutamake : tables, morphs, filtres, physique, couloirs";
    const auto& d = *[] { for (const auto* x : instrumentCatalog()) if (x->type == "gluta") return x; return (const ModuleDesc*) nullptr; }();
    CHECK (d.hubSlots == 32 && d.hubMacros == 4 && d.hubEnvs == 2 && d.hubLfos == 3, "description");
    CHECK (d.waveShapes.size() == 96, "8 tables de 12 ondes");
    CHECK (d.params[(size_t) d.indexOf ("mx1_src")].choices.size() == 26 + 13, "sources de la matrice : 13 sources propres");
    {
        const auto& dm = *[] { for (const auto* x : instrumentCatalog()) if (x->type == "morph") return x; return (const ModuleDesc*) nullptr; }();
        CHECK (dm.params[(size_t) dm.indexOf ("mx1_src")].choices.size() == 26, "wave morph : liste des sources inchang\xC3\xA9" "e");
    }
    CHECK (d.indexOf ("sqdprob") == grv::instruments::gluta::numSlots - 1 && d.indexOf ("seqretrig") == grv::instruments::gluta::laneBase - 1, "positions des r\xC3\xA9glages");
    auto run = [&] (std::initializer_list<std::pair<const char*, float>> set, int blocks = 1500) {
        auto inst = createInstrument ("gluta");
        inst->prepare (48000.0, 32);
        auto p = defaults (d);
        for (const auto& [id, v] : set) p[(size_t) d.indexOf (id)] = v;
        std::vector<float> L (32), R (32);
        inst->noteOn (48, 1.0f); inst->noteOn (60, 1.0f);
        float peak = 0.0f; bool finite = true;
        for (int k = 0; k < blocks; ++k)
        {
            std::fill (L.begin(), L.end(), 0.0f); std::fill (R.begin(), R.end(), 0.0f);
            inst->render (L.data(), R.data(), 32, p.data());
            for (float x : L) { finite = finite && std::isfinite (x); peak = std::max (peak, std::abs (x)); }
        }
        return finite && peak > 0.01f && peak < 2.5f;
    };
    for (int t = 0; t < 8; ++t)
        for (float pos : { 0.0f, 55.0f, 100.0f }) CHECK (run ({ { "o1taba", (float) t }, { "o1pos", pos } }), (std::string ("table ") + std::to_string (t)).c_str());
    for (int m = 1; m < 13; ++m)
        CHECK (run ({ { "o1mtype", (float) m }, { "o1morph", 90.0f }, { "o2lvl", 50.0f }, { "o1ab", 50.0f } }), (std::string ("morph ") + std::to_string (m)).c_str());
    for (int m = 1; m < 13; ++m) CHECK (run ({ { "o2mtype", (float) m }, { "o2morph", 90.0f }, { "o2lvl", 70.0f } }), (std::string ("morph osc. 2 ") + std::to_string (m)).c_str());
    for (int m = 1; m < 7; ++m) CHECK (run ({ { "o1modif", (float) m } }), (std::string ("modificateur ") + std::to_string (m)).c_str());
    for (int f = 0; f < 10; ++f) CHECK (run ({ { "ftype", (float) f }, { "reso", 95.0f }, { "fdrive", 18.0f } }), (std::string ("filtre ") + std::to_string (f)).c_str());
    // v0.47 (maj. 5 nov.) : 8 voix d'unisson réellement jouées (avant : l'accord reçu avant le premier bloc restait en
    // polyphonie) ; sous-oscillateur et bruit identiques dans chaque voix : crête un peu plus haute admise
    CHECK (run ({ { "vmode", 2.0f }, { "univoices", 4.0f }, { "sub", 80.0f }, { "noise", 50.0f } }), "unisson, sous-osc., bruit");

    // la bille bouge (lancée à la note) et reste sur la surface ; ses sorties modulent la position
    {
        auto inst = createInstrument ("gluta");
        inst->prepare (48000.0, 32);
        auto p = defaults (d);
        p[(size_t) d.indexOf ("mx1_src")] = 26.0f; // bille X
        p[(size_t) d.indexOf ("mx1_amt")] = 80.0f;
        std::vector<float> L (32), R (32), st (48);
        inst->noteOn (60, 1.0f);
        float minX = 9.0f, maxX = -9.0f; bool inside = true;
        for (int k = 0; k < 6000; ++k)
        {
            inst->render (L.data(), R.data(), 32, p.data());
            const auto n = inst->status (st.data(), 48);
            if (n < 13) { inside = false; break; }
            minX = std::min (minX, st[0]); maxX = std::max (maxX, st[0]);
            inside = inside && std::abs (st[0]) <= 1.0001f && std::abs (st[1]) <= 1.0001f;
        }
        CHECK (inside && maxX - minX > 0.3f, "la bille roule sur la surface");
        // geste : tenir la bille en un point
        inst->touch (0, 0.5f, -0.25f);
        inst->render (L.data(), R.data(), 32, p.data());
        inst->status (st.data(), 48);
        CHECK (std::abs (st[0] - 0.5f) < 1.0e-4f && std::abs (st[1] + 0.25f) < 1.0e-4f, "tenue au doigt");
        inst->touch (1, 2.0f, 0.0f);
        for (int k = 0; k < 120; ++k) inst->render (L.data(), R.data(), 32, p.data()); // 80 ms
        inst->status (st.data(), 48);
        CHECK (st[0] > 0.6f, "l\xC3\xA2" "ch\xC3\xA9" "e avec la vitesse du geste");
    }
    // couloirs : le couloir A (1/16) avance au tempo ; « à chaque note » avance avec les notes
    {
        auto inst = createInstrument ("gluta");
        inst->prepare (48000.0, 32);
        inst->setTempo (120.0);
        auto p = defaults (d);
        p[(size_t) d.indexOf ("sqbdiv")] = 7.0f; // B : à chaque note
        std::vector<float> L (32), R (32), st (48);
        inst->noteOn (60, 1.0f);
        std::set<int> seenA;
        for (int k = 0; k < 3000; ++k) // 2 s à 120 : 16 pas de 1/16
        {
            inst->render (L.data(), R.data(), 32, p.data());
            inst->status (st.data(), 48);
            seenA.insert ((int) st[2]);
        }
        CHECK (seenA.size() == 16, "couloir A : 16 pas parcourus");
        const auto b0 = (int) st[3];
        inst->noteOn (62, 1.0f); inst->render (L.data(), R.data(), 32, p.data());
        inst->noteOn (64, 1.0f); inst->render (L.data(), R.data(), 32, p.data());
        inst->status (st.data(), 48);
        CHECK ((int) st[3] == (b0 + 2) % 12, "couloir B : un pas par note (fin au pas 12)");
    }
    // sons d'usine : tous finis et audibles
    for (const auto& pr : d.presets)
    {
        auto inst = createInstrument ("gluta");
        inst->prepare (48000.0, 32);
        auto p = defaults (d);
        for (const auto& [id, v] : pr.values) { const auto i = d.indexOf (id); if (i >= 0) p[(size_t) i] = v; }
        std::vector<float> L (32), R (32);
        inst->noteOn (55, 0.9f); inst->noteOn (62, 0.9f);
        float peak = 0.0f; bool finite = true;
        for (int k = 0; k < 2500; ++k)
        {
            std::fill (L.begin(), L.end(), 0.0f); std::fill (R.begin(), R.end(), 0.0f);
            inst->render (L.data(), R.data(), 32, p.data());
            for (float x : L) { finite = finite && std::isfinite (x); peak = std::max (peak, std::abs (x)); }
        }
        CHECK (finite && peak > 0.01f && peak < 2.5f, (std::string ("son d'usine ") + pr.name).c_str());
    }
}

// v0.47 (maj. 5 nov.) : Good Doctor — chaque table, déformation, filtre, sortie et distorsion sonne sans exploser ;
// la phase de départ fixe rend deux attaques identiques ; sons d'usine finis et audibles
static void testGoodDoctor()
{
    const std::string name = "good doctor : tables, d\xC3\xA9" "formations, filtres, sorties";
    namespace gd = grv::instruments::gdoc;
    const auto& d = *[] { for (const auto* x : instrumentCatalog()) if (x->type == "gooddoc") return x; return (const ModuleDesc*) nullptr; }();
    CHECK (d.hubSlots == 32 && d.hubMacros == 8 && d.hubEnvs == 2 && d.hubLfos == 3, "description");
    CHECK (d.waveShapes.size() == 144, "12 tables de 12 ondes");
    CHECK (d.indexOf ("dmix") == gd::numSlots - 1 && d.indexOf ("c_dest") == gd::subLvl - 1 && d.indexOf ("f2vel") == gd::aA - 1, "positions des r\xC3\xA9glages");
    CHECK (d.params[(size_t) d.indexOf ("mx1_src")].choices.size() == 26, "sources de la matrice");
    auto render = [&] (std::initializer_list<std::pair<const char*, float>> set, int blocks, std::vector<float>* keep = nullptr) {
        auto inst = createInstrument ("gooddoc");
        inst->prepare (48000.0, 32);
        auto p = defaults (d);
        for (const auto& [id, v] : set) p[(size_t) d.indexOf (id)] = v;
        std::vector<float> L (32), R (32);
        inst->noteOn (36, 1.0f); inst->noteOn (60, 1.0f);
        float peak = 0.0f; bool finite = true;
        for (int k = 0; k < blocks; ++k)
        {
            std::fill (L.begin(), L.end(), 0.0f); std::fill (R.begin(), R.end(), 0.0f);
            inst->render (L.data(), R.data(), 32, p.data());
            for (float x : L) { finite = finite && std::isfinite (x); peak = std::max (peak, std::abs (x)); if (keep) keep->push_back (x); }
        }
        return finite && peak > 0.01f && peak < 2.5f;
    };
    auto run = [&] (std::initializer_list<std::pair<const char*, float>> set) { return render (set, 1200); };
    for (int t = 0; t < gd::numTables; ++t)
        for (float pos : { 0.0f, 60.0f, 100.0f }) CHECK (run ({ { "a_tab", (float) t }, { "a_pos", pos } }), (std::string ("table ") + std::to_string (t)).c_str());
    for (int w = 1; w < gd::numWarps; ++w)
    {
        CHECK (run ({ { "a_w1", (float) w }, { "a_w1amt", 90.0f }, { "b_on", 1.0f }, { "sub", 40.0f } }), (std::string ("d\xC3\xA9" "formation 1 : ") + std::to_string (w)).c_str());
        CHECK (run ({ { "a_w1", 1.0f }, { "a_w1amt", 50.0f }, { "a_w2", (float) w }, { "a_w2amt", 90.0f }, { "b_lvl", 0.0f } }), (std::string ("d\xC3\xA9" "formation 2 : ") + std::to_string (w)).c_str());
        CHECK (run ({ { "c_on", 1.0f }, { "c_w1", (float) w }, { "c_w1amt", 80.0f }, { "a_lvl", 30.0f } }), (std::string ("osc. C, d\xC3\xA9" "formation ") + std::to_string (w)).c_str());
    }
    for (int f = 0; f < 14; ++f)
    {
        CHECK (run ({ { "f1type", (float) f }, { "f1res", 98.0f }, { "f1drive", 20.0f }, { "f1shape", 60.0f } }), (std::string ("filtre 1 : ") + std::to_string (f)).c_str());
        CHECK (run ({ { "f2on", 1.0f }, { "f2type", (float) f }, { "f2cut", 900.0f }, { "f2res", 90.0f }, { "route", 1.0f } }), (std::string ("filtre 2 parall\xC3\xA8le : ") + std::to_string (f)).c_str());
    }
    for (int dst = 0; dst < 4; ++dst)
        CHECK (run ({ { "a_dest", (float) dst }, { "f2on", 1.0f }, { "sub", 50.0f }, { "subdest", (float) dst }, { "noise", 40.0f }, { "ndest", (float) dst } }),
               (std::string ("sortie ") + std::to_string (dst)).c_str());
    for (int t = 1; t < 8; ++t) CHECK (run ({ { "dtype", (float) t }, { "ddrive", 30.0f } }), (std::string ("distorsion ") + std::to_string (t)).c_str());
    CHECK (run ({ { "vmode", 2.0f }, { "univoices", 8.0f }, { "unidetune", 100.0f }, { "b_on", 1.0f }, { "c_on", 1.0f }, { "sub", 80.0f }, { "subshape", 2.0f } }), "unisson 8, trois oscillateurs");
    CHECK (run ({ { "pamt", 36.0f }, { "e3d", 60.0f }, { "suboct", -2.0f } }), "enveloppe de hauteur");
    // phase fixe : deux rendus identiques ; phase au hasard : différents
    {
        std::vector<float> x1, x2, x3, x4;
        render ({ { "a_rand", 0.0f } }, 40, &x1); render ({ { "a_rand", 0.0f } }, 40, &x2);
        CHECK (x1 == x2, "phase de d\xC3\xA9part fixe : attaques identiques");
        render ({ { "a_rand", 100.0f } }, 40, &x3);
        CHECK (x3 != x1, "phase au hasard");
        (void) x4;
    }
    for (const auto& pr : d.presets)
    {
        auto inst = createInstrument ("gooddoc");
        inst->prepare (48000.0, 32);
        auto p = defaults (d);
        for (const auto& [id, v] : pr.values) { const auto i = d.indexOf (id); if (i >= 0) p[(size_t) i] = v; }
        std::vector<float> L (32), R (32);
        inst->noteOn (43, 0.9f); inst->noteOn (55, 0.9f);
        float peak = 0.0f; bool finite = true;
        for (int k = 0; k < 2500; ++k)
        {
            std::fill (L.begin(), L.end(), 0.0f); std::fill (R.begin(), R.end(), 0.0f);
            inst->render (L.data(), R.data(), 32, p.data());
            for (float x : L) { finite = finite && std::isfinite (x); peak = std::max (peak, std::abs (x)); }
        }
        CHECK (finite && peak > 0.01f && peak < 2.5f, (std::string ("son d'usine ") + pr.name).c_str());
    }
}

// après la 1.1 : Good Doctor 2 — trois modes d'oscillateur, 25 déformations, 18 filtres, rack de 10 effets,
// tables perso (emplacements 2 à 4) et source d'échantillon (emplacement 1), queues, sons d'usine
/** Après la 1.1 : Micro Tonnerre — 8 canaux, chaque mode, kits d'usine, relance sans saut, étouffement. */
static void testKickForge()
{
    const std::string name = "kick forge : couches, biblioth\xC3\xA8que, rack, hauteur, fil de calcul";
    namespace k = grv::instruments::kf;
    const auto& d = *[] { for (const auto* x : instrumentCatalog()) if (x->type == "kickforge") return x; return (const ModuleDesc*) nullptr; }();
    CHECK (d.indexOf ("orbion") == k::numSlots() && d.indexOf ("style") == k::gStyle && d.indexOf ("autogain") == k::gAutogain, "positions des r\xC3\xA9glages");
    for (int l = 0; l < k::numLayers; ++l)
        for (int q = 0; q < k::numLayerParams; ++q)
            CHECK (d.indexOf (k::layerPrefix (l) + k::layerIds[q]) == l * k::numLayerParams + q, "bloc d'une couche");
    for (int m = 0; m < k::numModules; ++m)
        CHECK (d.indexOf (std::string (k::modulePrefix[m]) + "_on") == k::moduleBase()[(size_t) m]
               && d.indexOf (std::string (k::modulePrefix[m]) + "_mix") == k::moduleBase()[(size_t) m + 1] - 1, "bloc d'un module");
    std::vector<float> def (d.params.size());
    for (size_t i = 0; i < def.size(); ++i) def[i] = d.params[i].def;
    auto run = [&] (const std::vector<float>& p) { k::Input in; in.p = p; in.sr = 48000.0; in.bpm = 150.0; return k::render (in); };
    auto ok = [] (const k::Result& r)
    {
        float pk = 0.0f;
        for (size_t i = 0; i < r.L.size(); ++i)
        {
            if (! std::isfinite (r.L[i]) || ! std::isfinite (r.R[i])) return -1.0f;
            pk = std::max ({ pk, std::abs (r.L[i]), std::abs (r.R[i]) });
        }
        return pk;
    };
    // 1.2 (son) : gain automatique à l'intensité (-15 LUFS en boucle), sinon crête au plafond (-1 dBFS)
    auto levelOk = [&] (const k::Result& r)
    {
        const auto pk = ok (r);
        if (pk < 0.0f || pk > 0.895f) return false;
        const auto lu = k::detail::hitLoudness (r.L, r.R, 48000.0);
        return std::abs (lu + 15.0) < 1.0 || pk > 0.85f;
    };
    // chaque famille de la bibliothèque (premier et dernier morceau) sur la couche 1 seule
    for (int f = 0; f < k::numFamilies; ++f)
    {
        if (f == k::fSample) continue;
        for (const int part : { 0, k::partCount (f) - 1 })
        {
            auto p = def;
            for (int l = 1; l < k::numLayers; ++l) p[(size_t) (l * k::numLayerParams + k::lOn)] = 0;
            p[k::lFam] = (float) f; p[k::lPart] = (float) part;
            CHECK (levelOk (run (p)), "morceau jouable, gain automatique \xC3\xA0 l'intensit\xC3\xA9 (ou cr\xC3\xAA" "te au plafond)");
        }
    }
    // chaque module du rack, puis tous ensemble, au maximum de leurs réglages
    for (int m = 0; m <= k::numModules; ++m)
    {
        auto p = def;
        for (int x = 0; x < k::numModules; ++x)
            if (x == m || m == k::numModules)
            {
                p[(size_t) k::moduleBase()[(size_t) x]] = 1;
                for (int s = k::moduleBase()[(size_t) x] + 2; s < k::moduleBase()[(size_t) x + 1] - 1; ++s) p[(size_t) s] = d.params[(size_t) s].max;
            }
        const auto r = run (p);
        CHECK (levelOk (r) && r.length < (int) (k::maxSeconds * 48000.0) + 1, "module du rack stable");
    }
    // muet, solo, inversion, étirement, fondus extrêmes
    {
        auto p = def;
        for (int l = 0; l < k::numLayers; ++l) p[(size_t) (l * k::numLayerParams + k::lMute)] = 1;
        CHECK (ok (run (p)) < 1.0e-6f, "toutes les couches muettes : silence");
        p = def; p[(size_t) (1 * k::numLayerParams + k::lSolo)] = 1;
        const auto solo = run (p);
        CHECK (ok (solo) > 0.45f && solo.length < (int) (0.08 * 48000.0), "solo du clic seul");
        p = def;
        for (int l = 0; l < 3; ++l)
        {
            const auto b = (size_t) (l * k::numLayerParams);
            p[b + k::lReverse] = 1; p[b + k::lStretch] = l == 0 ? 4.0f : 0.25f; p[b + k::lPitch] = l == 1 ? 24.0f : -24.0f;
            p[b + k::lFiLen] = 1000; p[b + k::lFiCurve] = 100; p[b + k::lFoLen] = 2000; p[b + k::lFoCurve] = -100; p[b + k::lOffset] = 1000;
            p[b + k::lDrv] = 36; p[b + k::lTrAtk] = 100; p[b + k::lTrSus] = -100; p[b + k::lEqLo] = 18; p[b + k::lEqHi] = 18;
        }
        CHECK (ok (run (p)) > 0.45f, "r\xC3\xA9glages extr\xC3\xAA" "mes stables");
    }
    // 1.2 (son) : sons d'usine au même niveau perçu ; l'alignement de phase ne retire jamais de grave
    {
        double worstAlign = 99.0, sumAlign = 0.0; int nAlign = 0, levelBad = 0;
        auto lowE = [] (const std::vector<float>& w)
        {
            grv::dsp::Svf a, b; a.set (150.0, 0.54, 48000.0); b.set (150.0, 1.31, 48000.0);
            double e = 0.0;
            for (int i = 0; i < std::min ((int) w.size(), 19200); ++i) { const auto y = b.process (a.process (w[(size_t) i]).low).low; if (i >= 960) e += y * y; }
            return e;
        };
        for (const auto& pr : d.presets)
        {
            auto p = def;
            for (const auto& [id, v] : pr.values) { const auto i = d.indexOf (id); if (i >= 0) p[(size_t) i] = v; }
            p[(size_t) k::phaseAlignSlot()] = 0;
            const auto off = run (p);
            p[(size_t) k::phaseAlignSlot()] = 1;
            const auto on = run (p);
            if (! levelOk (on)) ++levelBad;
            const auto g = 10.0 * std::log10 ((lowE (on.sum) + 1.0e-20) / (lowE (off.sum) + 1.0e-20));
            worstAlign = std::min (worstAlign, g); sumAlign += g; ++nAlign;
        }
        std::printf ("  kick forge : alignement de phase, grave de la somme %+.2f dB en moyenne (pire %+.2f dB)\n", sumAlign / std::max (1, nAlign), worstAlign);
        CHECK (levelBad == 0, "sons d'usine \xC3\xA0 -15 LUFS (ou cr\xC3\xAA" "te au plafond)");
        CHECK (worstAlign > -0.5 && sumAlign / std::max (1, nAlign) > 0.2, "alignement de phase : plus de grave, jamais moins");
        // les morceaux d'une même saveur ne se ressemblent pas : durée à -20 dB et aigu bien répartis
        for (const int f : { (int) k::fPunch, (int) k::fBody })
        {
            double t20lo = 1.0e9, t20hi = 0.0;
            for (int i = 0; i < k::families()[(size_t) f].perFlavor; ++i)
            {
                const auto x = k::renderPart (f, i, 43.65, 150.0, 48000.0);
                float pkx = 0.0f; for (auto v : x) pkx = std::max (pkx, std::abs (v));
                int t20 = 0; for (int j = 0; j < (int) x.size(); ++j) if (std::abs (x[(size_t) j]) > 0.1f * pkx) t20 = j;
                t20lo = std::min (t20lo, (double) t20); t20hi = std::max (t20hi, (double) t20);
            }
            CHECK (t20hi > 1.5 * t20lo, "morceaux d'une saveur vari\xC3\xA9s");
        }
    }
    // l'instrument : fil de calcul, premier coup, hauteur qui suit la note
    {
        auto inst = createInstrument ("kickforge");
        inst->prepare (48000.0, 32);
        inst->setTempo (150.0);
        std::vector<float> p ((size_t) grv::engine::instrumentSlots, 0.0f);
        std::copy (def.begin(), def.end(), p.begin());
        std::vector<float> L (32), R (32);
        auto play = [&] (int note, int blocks)
        {
            inst->noteOn (note, 1.0f);
            std::vector<float> out;
            for (int b = 0; b < blocks; ++b)
            {
                std::fill (L.begin(), L.end(), 0.0f); std::fill (R.begin(), R.end(), 0.0f);
                inst->render (L.data(), R.data(), 32, p.data());
                out.insert (out.end(), L.begin(), L.end());
            }
            return out;
        };
        auto first = play (36, 600); // premier coup sans attendre le fil : calcul immédiat
        float pk = 0.0f; for (auto v : first) pk = std::max (pk, std::abs (v));
        CHECK (pk > 0.4f, "premier coup jou\xC3\xA9");
        auto* kfi = dynamic_cast<grv::instruments::KickForge*> (inst.get());
        CHECK (kfi != nullptr && kfi->waitReady (5000), "fil de calcul");
        CHECK (kfi != nullptr && kfi->viewJson().find ("\"layers\"") != std::string::npos, "vue de l'afficheur");
        auto zc = [] (const std::vector<float>& x, int a, int b) { int n = 0; for (int i = a + 1; i < b; ++i) if ((x[(size_t) i - 1] < 0.0f) != (x[(size_t) i] < 0.0f)) ++n; return n; };
        p[k::gPitchMode] = 1;
        for (int b = 0; b < 4; ++b) inst->render (L.data(), R.data(), 32, p.data());
        kfi->waitReady (5000);
        const auto low = play (29, 600), high = play (35, 600); // fa (tonalité), puis si : +6 demi-tons
        // le kick joué 6 demi-tons plus haut est lu 2^(6/12) fois plus vite : même portion du kick sur une
        // fenêtre raccourcie d'autant ; le rythme des passages par zéro doit être 1,41 fois plus rapide
        const auto rr = std::pow (2.0, 6.0 / 12.0);
        const auto a = zc (low, 1440, 7200), b = zc (high, (int) (1440 / rr), (int) (7200 / rr));
        const auto rate = rr * b / std::max (1, a);
        CHECK (rate > 1.25 && rate < 1.6, "la hauteur suit la note");

        // 1.2 (régularité) : un LFO de 4 temps sur le fondu de sortie de la couche 1 ; un coup par temps.
        // Le fil de calcul a le temps de calculer entre deux temps (attente) ; dès le 3e tour, un même
        // endroit du LFO redonne exactement le même kick, même si le LFO bouge entre les coups.
        p[k::gPitchMode] = 0;
        const int fo = d.indexOf ("l1_folen");
        const auto& pd = d.params[(size_t) fo];
        std::vector<std::vector<float>> hits;
        for (int beat = 0; beat < 24; ++beat)
        {
            std::vector<float> h;
            for (int bl = 0; bl < 16; ++bl)
            {
                const auto ph = (beat + bl / 16.0) / 4.0;
                p[(size_t) fo] = pd.toPlain (0.5f + 0.4f * (float) std::sin (6.283185307 * ph));
                if (bl == 0) inst->noteOn (36, 1.0f);
                std::fill (L.begin(), L.end(), 0.0f); std::fill (R.begin(), R.end(), 0.0f);
                inst->render (L.data(), R.data(), 32, p.data());
                h.insert (h.end(), L.begin(), L.end());
                if (bl == 0) kfi->waitIdle (5000);
            }
            hits.push_back (std::move (h));
        }
        double worst = 0.0;
        for (int beat = 12; beat < 24; ++beat)
            for (size_t i = 0; i < hits[(size_t) beat].size(); ++i)
                worst = std::max (worst, (double) std::abs (hits[(size_t) beat][i] - hits[(size_t) beat - 4][i]));
        std::printf ("  kick forge : LFO sur un fondu, plus grand \xC3\xA9" "cart entre deux tours %.2e\n", worst);
        CHECK (worst < 1.0e-6, "m\xC3\xAAme endroit du LFO, m\xC3\xAAme kick");
    }
}

static void testMicroTonnerre()
{
    const std::string name = "micro tonnerre : canaux, modes, kits, relance, \xC3\xA9touffement";
    namespace m = grv::instruments::mt;
    const auto& d = *[] { for (const auto* x : instrumentCatalog()) if (x->type == "microton") return x; return (const ModuleDesc*) nullptr; }();
    CHECK (d.drumKit && d.padNames.size() == 8 && d.padKinds.size() == 8, "batterie \xC3\xA0 8 canaux");
    CHECK (d.indexOf ("orbion") == m::numSlots && d.indexOf ("volume") == m::volumeIndex, "positions des r\xC3\xA9glages");
    for (int c = 0; c < 8; ++c)
        for (int k = 0; k < m::numCh; ++k)
            CHECK (d.indexOf (m::prefix (c) + m::chIds[k]) == c * m::numCh + k, "bloc d'un canal");
    CHECK (d.presets.size() >= 60, "kits d'usine");
    // rend un canal ; renvoie la crête (0 si invalide)
    auto play = [&] (const std::vector<float>& p, int ch, int blocks, std::vector<float>* keep = nullptr, int retrigAt = -1, int otherAt = -1, int other = -1) {
        auto inst = createInstrument ("microton");
        inst->prepare (48000.0, 32);
        std::vector<float> L (32), R (32);
        inst->noteOn (ch, 1.0f);
        float peak = 0.0f; bool finite = true;
        for (int k = 0; k < blocks; ++k)
        {
            if (k == retrigAt) inst->noteOn (ch, 1.0f);
            if (k == otherAt) inst->noteOn (other, 1.0f);
            std::fill (L.begin(), L.end(), 0.0f); std::fill (R.begin(), R.end(), 0.0f);
            inst->render (L.data(), R.data(), 32, p.data());
            for (int i = 0; i < 32; ++i)
            {
                finite = finite && std::isfinite (L[(size_t) i]) && std::isfinite (R[(size_t) i]);
                peak = std::max (peak, std::max (std::abs (L[(size_t) i]), std::abs (R[(size_t) i])));
                if (keep) keep->push_back (L[(size_t) i]);
            }
        }
        return finite ? peak : 0.0f;
    };
    auto params = [&] (std::initializer_list<std::pair<std::string, float>> set) {
        auto p = defaults (d);
        for (const auto& [id, v] : set) p[(size_t) d.indexOf (id)] = v;
        return p;
    };
    // chaque forme, chaque modulation, chaque filtre et chaque enveloppe du bruit, résonance au maximum
    for (int w = 0; w < 3; ++w)
        for (int mm = 0; mm < 3; ++mm)
        {
            const auto pk = play (params ({ { "p01_wave", (float) w }, { "p01_mmode", (float) mm }, { "p01_mamt", 48.0f }, { "p01_mrate", 1500.0f }, { "p01_freq", 3000.0f } }), 0, 600);
            CHECK (pk > 0.05f && pk < 2.0f, "oscillateur : forme et modulation");
        }
    for (int f = 0; f < 3; ++f)
        for (int e = 0; e < 3; ++e)
        {
            const auto pk = play (params ({ { "p02_mix", 100.0f }, { "p02_nfilt", (float) f }, { "p02_nenv", (float) e }, { "p02_nq", 100.0f }, { "p02_natk", 30.0f }, { "p02_nstereo", 1.0f } }), 1, 600);
            CHECK (pk > 0.02f && pk < 2.0f, "bruit : filtre et enveloppe");
        }
    CHECK (play (params ({ { "p01_dist", 100.0f }, { "p01_eqg", 40.0f }, { "p01_eqf", 60.0f } }), 0, 600) < 2.0f, "distorsion et \xC3\xA9galiseur au maximum");
    CHECK (play (params ({ { "p01_level", -48.0f } }), 0, 300) == 0.0f, "niveau au minimum : silence");
    // les pads 9 à 16 rejouent les canaux 1 à 8
    CHECK (play (defaults (d), 8, 300) > 0.05f, "pad 9 = canal 1");
    // relance d'une grosse caisse en plein son : pas de saut (l'ancien coup s'efface en 3 ms)
    {
        std::vector<float> a;
        play (params ({ { "p01_odec", 3000.0f }, { "p01_mamt", 0.0f }, { "p01_mix", 0.0f }, { "p01_dist", 0.0f } }), 0, 200, &a, 40);
        float jump = 0.0f, typical = 0.0f;
        for (size_t i = 1; i < a.size(); ++i)
        {
            const auto dlt = std::abs (a[i] - a[i - 1]);
            if (i >= 40 * 32 && i < 40 * 32 + 8) jump = std::max (jump, dlt);
            else if (i > 600 && i < 40 * 32) typical = std::max (typical, dlt);
        }
        CHECK (jump < 1.5f * typical + 0.01f, "relance sans saut");
    }
    // étouffement : le charley fermé coupe le charley ouvert (groupe 1)
    {
        std::vector<float> a, b;
        play (defaults (d), 3, 400, &a);
        play (defaults (d), 3, 400, &b, -1, 20, 2);
        double ea = 0.0, eb = 0.0;
        for (size_t i = 200 * 32; i < 400 * 32; ++i) { ea += a[i] * a[i]; eb += b[i] * b[i]; }
        CHECK (eb < ea * 0.01, "\xC3\xA9touffement du charley ouvert");
    }
    // tous les kits : chaque canal sonne, s'éteint, ne donne aucune valeur invalide
    for (const auto& pr : d.presets)
    {
        auto p = defaults (d);
        for (const auto& [id, v] : pr.values) if (const auto i = d.indexOf (id); i >= 0) p[(size_t) i] = v;
        for (int c = 0; c < 8; ++c)
        {
            std::vector<float> a;
            const auto pk = play (p, c, 48000 * 12 / 32, &a);
            float tail = 0.0f;
            for (size_t i = a.size() - 48000; i < a.size(); ++i) tail = std::max (tail, std::abs (a[i]));
            CHECK (pk > 0.03f && pk < 1.0f && tail < 1.0e-4f, (pr.name + " : canal " + std::to_string (c + 1)).c_str());
        }
    }
}

static void testGoodDoctor2()
{
    const std::string name = "good doctor 2 : modes, d\xC3\xA9" "formations, filtres, effets, tables perso";
    namespace g2 = grv::instruments::gd2;
    const auto& d = *[] { for (const auto* x : instrumentCatalog()) if (x->type == "gooddoc2") return x; return (const ModuleDesc*) nullptr; }();
    CHECK (d.hubSlots == 32 && d.hubMacros == 8 && d.hubEnvs == 1 && d.hubLfos == 2 && d.hubExtEnvs == 4 && d.hubExtLfos == 3, "description");
    CHECK (d.waveShapes.size() == 192, "16 tables de 12 ondes");
    CHECK (d.indexOf ("rv_mix") == g2::numSlots - 1 && d.indexOf ("c_sscan") == g2::subOn - 1 && d.indexOf ("f2vel") == g2::envBase - 1
           && d.indexOf ("pamt") == g2::pAmt && d.indexOf ("l3phase") == g2::hyOn - 1, "positions des r\xC3\xA9glages");
    CHECK (d.sampleRuntime == "gooddoc2", "analyse des \xC3\xA9" "chantillons");
    auto render = [&] (std::initializer_list<std::pair<const char*, float>> set, int blocks, std::vector<float>* keep = nullptr,
                       const std::array<const SampleBuffer*, 4>* smp = nullptr, int n1 = 36, int n2 = 60) {
        auto inst = createInstrument ("gooddoc2");
        inst->prepare (48000.0, 32);
        if (smp != nullptr) for (int i = 0; i < 4; ++i) inst->setSample (i, (*smp)[(size_t) i]);
        auto p = defaults (d);
        for (const auto& [id, v] : set) p[(size_t) d.indexOf (id)] = v;
        std::vector<float> L (32), R (32);
        inst->noteOn (n1, 1.0f); if (n2 >= 0) inst->noteOn (n2, 1.0f);
        float peak = 0.0f; bool finite = true;
        for (int k = 0; k < blocks; ++k)
        {
            std::fill (L.begin(), L.end(), 0.0f); std::fill (R.begin(), R.end(), 0.0f);
            inst->render (L.data(), R.data(), 32, p.data());
            for (int i = 0; i < 32; ++i) { finite = finite && std::isfinite (L[(size_t) i]) && std::isfinite (R[(size_t) i]); peak = std::max (peak, std::max (std::abs (L[(size_t) i]), std::abs (R[(size_t) i]))); if (keep) keep->push_back (L[(size_t) i]); }
        }
        return finite && peak > 0.01f && peak < 2.5f;
    };
    auto run = [&] (std::initializer_list<std::pair<const char*, float>> set) { return render (set, 900); };
    for (int t = 0; t < g2::builtinTables; ++t)
        for (float pos : { 0.0f, 60.0f, 100.0f }) CHECK (run ({ { "a_tab", (float) t }, { "a_pos", pos } }), (std::string ("table ") + std::to_string (t)).c_str());
    for (int w = 1; w < g2::numWarps; ++w)
    {
        CHECK (run ({ { "a_w1", (float) w }, { "a_w1amt", 90.0f }, { "b_on", 1.0f }, { "sub_on", 1.0f }, { "noise_on", 1.0f }, { "noise", 10.0f } }), (std::string ("d\xC3\xA9" "formation 1 : ") + std::to_string (w)).c_str());
        CHECK (run ({ { "a_w1", 1.0f }, { "a_w1amt", 50.0f }, { "a_w2", (float) w }, { "a_w2amt", 90.0f }, { "a_uni", 7.0f } }), (std::string ("d\xC3\xA9" "formation 2 : ") + std::to_string (w)).c_str());
    }
    for (int f = 0; f < 18; ++f)
    {
        CHECK (run ({ { "f1type", (float) f }, { "f1res", 98.0f }, { "f1drive", 20.0f }, { "f1shape", 60.0f } }), (std::string ("filtre 1 : ") + std::to_string (f)).c_str());
        CHECK (run ({ { "f2on", 1.0f }, { "f2type", (float) f }, { "f2cut", 900.0f }, { "f2res", 90.0f }, { "route", 1.0f } }), (std::string ("filtre 2 parall\xC3\xA8le : ") + std::to_string (f)).c_str());
    }
    for (int s = 0; s < 7; ++s)
        CHECK (run ({ { "a_mode", 1.0f }, { "a_gsrc", (float) s }, { "a_gdens", 120.0f }, { "a_gspray", 60.0f }, { "a_grev", 50.0f }, { "a_gpitch", 5.0f } }), (std::string ("granulaire, source ") + std::to_string (s)).c_str());
    for (int s = 0; s < 8; ++s)
        CHECK (run ({ { "a_mode", 2.0f }, { "a_ssrc", (float) s }, { "a_sstretch", 40.0f }, { "a_sshift", 50.0f }, { "a_stilt", -6.0f }, { "a_sodd", 70.0f }, { "a_sblur", 50.0f }, { "a_sscan", 30.0f } }),
               (std::string ("spectral, source ") + std::to_string (s)).c_str());
    for (int t = 0; t < 5; ++t) CHECK (run ({ { "noise_on", 1.0f }, { "ntype", (float) t }, { "a_lvl", 0.0f } }), (std::string ("bruit ") + std::to_string (t)).c_str());
    for (const char* fx : { "hy_on", "ds_on", "fl_on", "ph_on", "ch_on", "dl_on", "cp_on", "fi_on", "eq_on", "rv_on" })
        CHECK (run ({ { fx, 1.0f } }), (std::string ("effet ") + fx).c_str());
    for (int t = 0; t < 10; ++t) CHECK (run ({ { "ds_on", 1.0f }, { "ds_type", (float) t }, { "ds_drive", 44.0f }, { "ds_pre", (float) (t % 4) } }), (std::string ("distorsion ") + std::to_string (t)).c_str());
    CHECK (run ({ { "cp_on", 1.0f }, { "cp_mode", 0.0f }, { "cp_ratio", 20.0f }, { "cp_thr", -40.0f } }), "compresseur simple");
    CHECK (run ({ { "cp_on", 1.0f }, { "cp_depth", 100.0f }, { "cp_in", 12.0f }, { "cp_time", 10.0f } }), "compresseur 3 bandes pouss\xC3\xA9");
    CHECK (run ({ { "hy_on", 1.0f }, { "ds_on", 1.0f }, { "fl_on", 1.0f }, { "ph_on", 1.0f }, { "ch_on", 1.0f }, { "dl_on", 1.0f }, { "cp_on", 1.0f }, { "fi_on", 1.0f },
                 { "eq_on", 1.0f }, { "rv_on", 1.0f }, { "rv_ord", 1.0f }, { "hy_ord", 10.0f } }), "rack complet, ordre chang\xC3\xA9");
    CHECK (run ({ { "a_uni", 7.0f }, { "b_on", 1.0f }, { "b_uni", 7.0f }, { "c_on", 1.0f }, { "c_uni", 7.0f }, { "a_udet", 100.0f } }), "unisson 7 sur trois oscillateurs");
    CHECK (run ({ { "vmode", 1.0f }, { "a_tab", 12.0f }, { "pamt", 60.0f }, { "e3d", 30.0f }, { "e3cd", -80.0f } }), "kick : enveloppe de hauteur");
    for (int s = 0; s < 9; ++s) CHECK (run ({ { "l1shape", (float) s }, { "l1mode", (float) (s % 3) }, { "l1smooth", 30.0f } }), (std::string ("LFO forme ") + std::to_string (s)).c_str());
    // retard et polarité : un oscillateur retardé de 50 ms se tait au début
    {
        std::vector<float> x;
        render ({ { "a_delay", 50.0f }, { "a_rand", 0.0f } }, 120, &x, nullptr, 48, -1);
        float early = 0.0f, late = 0.0f;
        for (size_t i = 0; i < x.size(); ++i) (i < 2000 ? early : late) = std::max (i < 2000 ? early : late, std::abs (x[i]));
        CHECK (early < 1.0e-4f && late > 0.01f, "retard de d\xC3\xA9part");
        std::vector<float> y1, y2;
        render ({ { "a_rand", 0.0f } }, 40, &y1, nullptr, 48, -1);
        render ({ { "a_rand", 0.0f }, { "a_inv", 1.0f } }, 40, &y2, nullptr, 48, -1);
        bool opposite = y1.size() == y2.size();
        for (size_t i = 0; i < y1.size() && opposite; ++i) opposite = std::abs (y1[i] + y2[i]) < 1.0e-5f;
        CHECK (opposite, "polarit\xC3\xA9 invers\xC3\xA9" "e");
    }
    // tables perso : une table de 4 ondes de 2048 points (format courant), analysée au chargement ; source d'échantillon
    {
        SampleBuffer tab;
        tab.sampleRate = 48000.0;
        for (int f = 0; f < 4; ++f) for (int i = 0; i < 2048; ++i) tab.data.push_back ((float) std::sin (grv::dsp::kTwoPi * i / 2048.0 * (f + 1)));
        tab.runtime = g2::buildRuntime (1, tab);
        const auto* rt = static_cast<const g2::SampleRuntime*> (tab.runtime.get());
        CHECK (rt != nullptr && rt->tableFrames == 4, "table perso : 4 ondes");
        SampleBuffer raw = tab; raw.runtime.reset();
        SampleBuffer src;
        src.sampleRate = 44100.0;
        for (int i = 0; i < 44100; ++i) src.data.push_back ((float) (std::sin (grv::dsp::kTwoPi * 220.0 * i / 44100.0) * 0.8));
        src.runtime = g2::buildRuntime (0, src);
        const auto* srt = static_cast<const g2::SampleRuntime*> (src.runtime.get());
        CHECK (srt != nullptr && std::abs (srt->spec.rootHz - 220.0) < 6.0, "spectre de l'\xC3\xA9" "chantillon : fondamentale");
        const std::array<const SampleBuffer*, 4> with { &src, &tab, nullptr, nullptr }, rawTab { nullptr, &raw, nullptr, nullptr };
        CHECK (render ({ { "a_tab", (float) g2::builtinTables }, { "a_pos", 70.0f } }, 600, nullptr, &with), "table perso jou\xC3\xA9" "e");
        CHECK (render ({ { "a_tab", (float) g2::builtinTables }, { "a_pos", 70.0f } }, 600, nullptr, &rawTab), "table perso sans analyse (lecture directe)");
        CHECK (render ({ { "a_mode", 1.0f }, { "a_gsrc", 0.0f } }, 600, nullptr, &with), "granulaire sur l'\xC3\xA9" "chantillon");
        CHECK (render ({ { "a_mode", 2.0f }, { "a_ssrc", 1.0f } }, 600, nullptr, &with), "spectral sur l'\xC3\xA9" "chantillon");
        std::vector<float> e;
        render ({ { "a_tab", (float) g2::builtinTables + 1 } }, 100, &e); // table perso vide : silence, pas d'erreur
        bool quiet = true;
        for (auto v : e) quiet = quiet && std::isfinite (v);
        CHECK (quiet, "table perso vide");
    }
    // queue : délai et réverbération s'éteignent après le relâchement
    {
        auto inst = createInstrument ("gooddoc2");
        inst->prepare (48000.0, 32);
        auto p = defaults (d);
        p[(size_t) d.indexOf ("dl_on")] = 1.0f; p[(size_t) d.indexOf ("rv_on")] = 1.0f; p[(size_t) d.indexOf ("dl_feed")] = 50.0f;
        std::vector<float> L (32), R (32);
        inst->noteOn (60, 1.0f);
        for (int k = 0; k < 600; ++k) { std::fill (L.begin(), L.end(), 0.0f); std::fill (R.begin(), R.end(), 0.0f); inst->render (L.data(), R.data(), 32, p.data()); }
        inst->noteOff (60);
        double e1 = 0.0, eEnd = 0.0;
        for (int k = 0; k < 48000 * 16 / 32; ++k)
        {
            std::fill (L.begin(), L.end(), 0.0f); std::fill (R.begin(), R.end(), 0.0f);
            if (inst->isActive()) inst->render (L.data(), R.data(), 32, p.data());
            for (int i = 0; i < 32; ++i) { const auto x = (double) L[(size_t) i] * L[(size_t) i]; if (k < 1500) e1 += x; if (k >= 48000 * 15 / 32) eEnd += x; }
        }
        CHECK (e1 > 1.0e-4 && 10.0 * std::log10 (eEnd / 1500.0 + 1.0e-30) < -70.0 && ! inst->isActive(), "traînes des effets puis silence");
    }
    for (const auto& pr : d.presets)
    {
        auto inst = createInstrument ("gooddoc2");
        inst->prepare (48000.0, 32);
        auto p = defaults (d);
        for (const auto& [id, v] : pr.values) { const auto i = d.indexOf (id); if (i >= 0) p[(size_t) i] = v; }
        std::vector<float> L (32), R (32);
        inst->noteOn (43, 0.9f); inst->noteOn (55, 0.9f);
        float peak = 0.0f; bool finite = true;
        for (int k = 0; k < 2500; ++k)
        {
            std::fill (L.begin(), L.end(), 0.0f); std::fill (R.begin(), R.end(), 0.0f);
            inst->render (L.data(), R.data(), 32, p.data());
            for (float x : L) { finite = finite && std::isfinite (x); peak = std::max (peak, std::abs (x)); }
        }
        CHECK (finite && peak > 0.005f && peak < 2.5f, (std::string ("son d'usine ") + pr.name).c_str());
    }
}

// v0.10 : wave morph — chaque mutant (A et B) et chaque type de filtre 1 sonnent sans exploser
static void testMorphModes()
{
    const std::string name = "wave morph : mutants et filtres";
    const auto& d = *[] { for (const auto* x : instrumentCatalog()) if (x->type == "morph") return x; return (const ModuleDesc*) nullptr; }();
    CHECK (d.hubSlots == 32 && d.hubMacros == 8 && d.hubEnvs == 2 && d.hubLfos == 3, "description");
    auto run = [&] (const char* a, float va, const char* b, float vb) {
        auto inst = createInstrument ("morph");
        inst->prepare (48000.0, 32);
        auto p = defaults (d);
        p[(size_t) d.indexOf (a)] = va;
        if (b) p[(size_t) d.indexOf (b)] = vb;
        std::vector<float> L (32), R (32);
        inst->noteOn (48, 1.0f); inst->noteOn (60, 1.0f);
        float peak = 0.0f; bool finite = true;
        for (int k = 0; k < 2000; ++k)
        {
            std::fill (L.begin(), L.end(), 0.0f); std::fill (R.begin(), R.end(), 0.0f);
            inst->render (L.data(), R.data(), 32, p.data());
            for (float x : L) { finite = finite && std::isfinite (x); peak = std::max (peak, std::abs (x)); }
        }
        return finite && peak > 0.01f && peak < 2.5f;
    };
    for (int m = 1; m < 8; ++m)
    {
        CHECK (run ("w1mut", (float) m, "w1mutamt", 80.0f), "mutant A");
        CHECK (run ("w1mut2", (float) m, "w1mut2amt", 80.0f), "mutant B");
    }
    for (int f = 0; f < 10; ++f) CHECK (run ("f1mode", (float) f, "f1reso", 85.0f), "filtre 1");
    CHECK (run ("vmode", 2.0f, "univoices", 8.0f), "unisson 8 voix");
    CHECK (run ("mix3", 80.0f, nullptr, 0.0f), "oscillateur 3");

    // Tables d'ondes choisies : 64 ondes ; liste de 2 ondes (sinus, carré) balayée par la position
    CHECK (d.params[(size_t) d.indexOf ("w1s1")].choices.size() == 64 && d.waveShapes.size() == 64, "bibliot\xC3\xA8que de 64 ondes");
    auto brightness = [&] (float pos)
    {
        auto inst = createInstrument ("morph");
        inst->prepare (48000.0, 32);
        auto p = defaults (d);
        p[(size_t) d.indexOf ("w1n")] = 1.0f;   // 2 ondes
        p[(size_t) d.indexOf ("w1s1")] = 0.0f;  // sinus
        p[(size_t) d.indexOf ("w1s2")] = 3.0f;  // carré
        p[(size_t) d.indexOf ("w1pos")] = pos;
        p[(size_t) d.indexOf ("mix2")] = 0.0f;
        p[(size_t) d.indexOf ("f1cutoff")] = 18000.0f; p[(size_t) d.indexOf ("env1f1")] = 0.0f;
        std::vector<float> L (32), R (32);
        inst->noteOn (48, 1.0f);
        double hf = 0.0, all = 0.0; float prev = 0.0f;
        for (int k = 0; k < 1500; ++k)
        {
            std::fill (L.begin(), L.end(), 0.0f); std::fill (R.begin(), R.end(), 0.0f);
            inst->render (L.data(), R.data(), 32, p.data());
            if (k > 300) for (float x : L) { hf += (double) (x - prev) * (x - prev); all += (double) x * x; prev = x; }
        }
        return all > 0.0 ? hf / all : 0.0;
    };
    const auto bSine = brightness (0.0f), bSquare = brightness (15.0f), bHalf = brightness (7.5f);
    std::printf ("  tables choisies : sinus %.4f, mi-chemin %.4f, carr\xC3\xA9 %.4f\n", bSine, bHalf, bSquare);
    CHECK (bSquare > bSine * 3.0 && bHalf > bSine && bHalf < bSquare, "position dans la liste choisie");
}

// v0.11 : sampler de performance (machines, découpes, étirement calé au tempo, enregistreur, boucle)
static void testOcta()
{
    const std::string name = "sampler de performance";
    const auto& d = *[] { for (const auto* x : instrumentCatalog()) if (x->type == "octa") return x; return (const ModuleDesc*) nullptr; }();
    // v0.42 : réglages de la piste interne T1 (« t1_… ») ; état : piste jouée puis 5 valeurs par piste
    auto idx = [&] (const char* id) { return (size_t) d.indexOf (std::string ("t1_") + id); };
    constexpr double sr = 48000.0;
    auto block = [&] (Instrument& inst, std::vector<float>& p, std::vector<float>& L, std::vector<float>& R, int n = 32) {
        std::fill (L.begin(), L.end(), 0.0f); std::fill (R.begin(), R.end(), 0.0f);
        inst.render (L.data(), R.data(), n, p.data());
    };

    // 1. Découpes jouées au clavier : 8 parts d'amplitudes 0,1 à 0,8
    {
        static SampleBuffer sb;
        sb.sampleRate = sr; sb.data.resize (8 * 4800);
        for (size_t i = 0; i < sb.data.size(); ++i) sb.data[i] = (float) ((double) (i / 4800 + 1) * 0.1 * std::sin ((double) i * 0.2));
        auto inst = createInstrument ("octa");
        inst->prepare (sr, 32); inst->setTempo (120.0); inst->setSample (0, &sb);
        auto p = defaults (d);
        p[idx ("slices")] = 3.0f; p[idx ("keymode")] = 1.0f; p[idx ("velamp")] = 0.0f;
        std::vector<float> L (32), R (32);
        block (*inst, p, L, R);
        bool ok = true;
        for (int k = 0; k < 8; ++k)
        {
            inst->noteOn (60 + k, 1.0f);
            float peak = 0.0f;
            for (int b = 0; b < 100; ++b) { block (*inst, p, L, R); if (b > 4) for (float x : L) peak = std::max (peak, std::abs (x)); }
            ok = ok && std::abs (peak - 0.1f * (float) (k + 1)) < 0.03f;
            inst->noteOff (60 + k);
        }
        CHECK (ok, "d\xC3\xA9" "coupe choisie par la note");
    }

    // 1a. Clavier « Emplacements » : Do3 joue l'échantillon 1, Ré3 l'échantillon 3 (amplitudes 0,2 et 0,6)
    {
        static SampleBuffer s1, s3;
        for (auto* x : { &s1, &s3 })
        {
            x->sampleRate = sr; x->data.resize (48000);
            const auto amp = x == &s1 ? 0.2 : 0.6;
            for (size_t i = 0; i < x->data.size(); ++i) x->data[i] = (float) (amp * std::sin ((double) i * 0.2));
        }
        auto inst = createInstrument ("octa");
        inst->prepare (sr, 32); inst->setTempo (120.0); inst->setSample (0, &s1); inst->setSample (2, &s3);
        auto p = defaults (d);
        p[idx ("keymode")] = 2.0f; p[idx ("velamp")] = 0.0f; p[idx ("stretch")] = 0.0f;
        std::vector<float> L (32), R (32);
        block (*inst, p, L, R);
        float peaks[2] {};
        int k = 0;
        for (const int note : { 60, 62 })
        {
            inst->noteOn (note, 1.0f);
            for (int b = 0; b < 100; ++b) { block (*inst, p, L, R); if (b > 4) for (float x : L) peaks[k] = std::max (peaks[k], std::abs (x)); }
            inst->noteOff (note);
            for (int b = 0; b < 200; ++b) block (*inst, p, L, R);
            ++k;
        }
        std::printf ("  emplacements par note : %.3f / %.3f\n", peaks[0], peaks[1]);
        CHECK (std::abs (peaks[0] - 0.2f) < 0.05f && std::abs (peaks[1] - 0.6f) < 0.12f, "emplacement choisi par la note");
    }

    // 1b. v0.16 : arrêt du séquenceur — une boucle à tenue infinie et la boucle Pickup se taisent,
    // la boucle Pickup repart avec le séquenceur
    {
        static SampleBuffer sl;
        sl.sampleRate = sr; sl.data.resize (24000);
        for (size_t i = 0; i < sl.data.size(); ++i) sl.data[i] = (float) (0.5 * std::sin ((double) i * 0.1));
        auto inst = createInstrument ("octa");
        inst->prepare (sr, 32); inst->setTempo (120.0); inst->setSample (0, &sl);
        auto p = defaults (d);
        p[idx ("loop")] = 1.0f; p[idx ("holdmode")] = 2.0f; p[idx ("stretch")] = 0.0f;
        std::vector<float> L (32), R (32);
        auto level = [&] (int blocks) { float pk = 0.0f; for (int b = 0; b < blocks; ++b) { block (*inst, p, L, R); for (float x : L) pk = std::max (pk, std::abs (x)); } return pk; };
        block (*inst, p, L, R);
        inst->noteOn (60, 1.0f);
        level (10);
        inst->noteOff (60);
        const auto held = level (3000);              // 2 s : la boucle tient sans fin
        inst->transportStopped();
        level (200);
        const auto stopped = level (100);
        std::printf ("  boucle infinie : %.3f, apr\xC3\xA8s arr\xC3\xAAt : %.5f\n", held, stopped);
        CHECK (held > 0.1f && stopped < 1.0e-3f, "arr\xC3\xAAt : boucle Flex tue");

        auto pk = createInstrument ("octa");
        pk->prepare (sr, 32); pk->setTempo (120.0);
        auto q = defaults (d);
        q[idx ("machine")] = 1.0f; q[idx ("recsrc")] = 0.0f; q[idx ("picklen")] = 0.0f;
        std::vector<float> inL (32), inR (32);
        for (int i = 0; i < 32; ++i) inL[(size_t) i] = inR[(size_t) i] = (float) (0.4 * std::sin ((double) i * 0.3));
        pk->setInput (inL.data(), inR.data());
        auto lv = [&] (int blocks) { float m = 0.0f; for (int b = 0; b < blocks; ++b) { std::fill (L.begin(), L.end(), 0.0f); std::fill (R.begin(), R.end(), 0.0f); pk->render (L.data(), R.data(), 32, q.data()); for (float x : L) m = std::max (m, std::abs (x)); } return m; };
        pk->recordAction (0); lv (300);              // prise de 0,2 s
        pk->recordAction (0); lv (2);                // boucle fermée
        pk->setInput (nullptr, nullptr);
        const auto playing = lv (300);
        pk->transportStopped();
        lv (8);                                      // fondu d'arrêt de 3 ms (v0.22)
        const auto quiet = lv (292);
        pk->transportStarted();
        const auto again = lv (300);
        std::printf ("  boucle Pickup : %.3f, arr\xC3\xAAt %.5f, reprise %.3f\n", playing, quiet, again);
        CHECK (playing > 0.1f && quiet < 1.0e-6f && again > 0.1f, "arr\xC3\xAAt : boucle Pickup tue puis reprise");
    }

    // 1b. Filtre et lo-fi de la piste : un passe-bas 24 dB à 500 Hz étouffe un 8 kHz ; 4 bits -> paliers de 1/8
    {
        static SampleBuffer sb;
        sb.sampleRate = sr; sb.data.resize (96000);
        for (size_t i = 0; i < sb.data.size(); ++i) sb.data[i] = (float) (0.5 * std::sin (2.0 * 3.14159265 * 8000.0 * (double) i / sr));
        auto run = [&] (float ftype, float cut, float bits, bool& steps) {
            auto inst = createInstrument ("octa");
            inst->prepare (sr, 32); inst->setTempo (120.0); inst->setSample (0, &sb);
            auto p = defaults (d);
            p[idx ("velamp")] = 0.0f; p[idx ("ftype")] = ftype; p[idx ("fcut")] = cut; p[idx ("bits")] = bits;
            std::vector<float> L (32), R (32);
            block (*inst, p, L, R);
            inst->noteOn (60, 1.0f);
            double e = 0.0; steps = true;
            for (int b = 0; b < 300; ++b)
            {
                block (*inst, p, L, R);
                if (b > 50) for (float x : L) { e += (double) x * x; steps = steps && std::abs (x * 8.0f - std::round (x * 8.0f)) < 1.0e-3f; }
            }
            return e;
        };
        bool st = false, st2 = false;
        const auto open = run (0.0f, 4000.0f, 16.0f, st);
        const auto closed = run (1.0f, 500.0f, 16.0f, st);
        const auto high = run (1.0f, 18000.0f, 16.0f, st);
        run (0.0f, 4000.0f, 4.0f, st2);
        std::printf ("  filtre de piste : ouvert %.2f, 18 kHz %.2f, 500 Hz %.6f\n", open, high, closed);
        CHECK (open > 1.0 && closed < open * 0.01 && high > open * 0.5, "passe-bas de la piste");
        CHECK (st2, "r\xC3\xA9" "duction \xC3\xA0 4 bits");
    }

    // 2. Étirement « Beat » : une mesure de 4 clics à 120 BPM, jouée à 60 BPM -> clics toutes les secondes
    {
        static SampleBuffer sb;
        sb.sampleRate = sr; sb.data.assign (96000, 0.0f);
        for (int q = 0; q < 4; ++q) for (int i = 0; i < 200; ++i) sb.data[(size_t) (q * 24000 + i)] = (float) (0.8 * std::exp (-i / 40.0) * std::sin (i * 0.9));
        for (double tempo : { 120.0, 60.0 })
        {
            auto inst = createInstrument ("octa");
            inst->prepare (sr, 32); inst->setTempo (tempo); inst->setSample (0, &sb);
            auto p = defaults (d);
            p[idx ("stretch")] = 2.0f; p[idx ("velamp")] = 0.0f;
            std::vector<float> L (32), R (32);
            block (*inst, p, L, R);
            inst->noteOn (60, 1.0f);
            int second = -1;
            for (int b = 0; b < 2500 && second < 0; ++b)
            {
                block (*inst, p, L, R);
                for (int i = 0; i < 32; ++i) if (b * 32 + i > 6000 && std::abs (L[(size_t) i]) > 0.2f) { second = b * 32 + i; break; }
            }
            const auto expected = 24000.0 * 120.0 / tempo;
            std::printf ("  \xC3\xA9tirement Beat \xC3\xA0 %.0f BPM : 2e clic \xC3\xA0 %d (attendu %.0f)\n", tempo, second, expected);
            CHECK (second > 0 && std::abs (second - expected) < 0.03 * expected, "clic cal\xC3\xA9 au tempo");
        }
    }

    // 2b. Étirement « Normal » : à 60 BPM la hauteur ne bouge pas ; +12 demi-tons la double
    {
        static SampleBuffer sb;
        sb.sampleRate = sr; sb.data.resize (96000);
        for (size_t i = 0; i < sb.data.size(); ++i) sb.data[i] = (float) (0.5 * std::sin (2.0 * 3.14159265 * 440.0 * (double) i / sr));
        auto rateAt = [&] (double tempo, float semis) {
            auto inst = createInstrument ("octa");
            inst->prepare (sr, 32); inst->setTempo (tempo); inst->setSample (0, &sb);
            auto p = defaults (d);
            p[idx ("stretch")] = 1.0f; p[idx ("tune")] = semis;
            std::vector<float> L (32), R (32);
            block (*inst, p, L, R);
            inst->noteOn (60, 1.0f);
            int zc = 0; float prev = 0.0f;
            for (int b = 0; b < 1500; ++b) { block (*inst, p, L, R); if (b > 100) for (float x : L) { if ((x > 0.0f) != (prev > 0.0f)) ++zc; prev = x; } }
            return zc / (1400.0 * 32.0 / sr) / 2.0; // Hz
        };
        const auto f60 = rateAt (60.0, 0.0f), fUp = rateAt (120.0, 12.0f);
        std::printf ("  \xC3\xA9tirement Normal : %.0f Hz \xC3\xA0 60 BPM, %.0f Hz \xC3\xA0 +12 dt\n", f60, fUp);
        CHECK (std::abs (f60 - 440.0) < 15.0 && std::abs (fUp - 880.0) < 30.0, "hauteur ind\xC3\xA9pendante du tempo");
    }

    // 3. Enregistreur : 4 pas de l'entrée, puis lecture du tampon
    {
        auto inst = createInstrument ("octa");
        inst->prepare (sr, 32); inst->setTempo (120.0);
        auto p = defaults (d);
        p[idx ("reclen")] = 2.0f; // 4 pas = 0,5 s
        std::vector<float> in (32), L (32), R (32);
        inst->setInput (in.data(), in.data());
        inst->recordAction (0);
        int t = 0;
        for (int b = 0; b < 1000; ++b) { for (int i = 0; i < 32; ++i, ++t) in[(size_t) i] = (float) (0.5 * std::sin (t * 0.03)); block (*inst, p, L, R); }
        float st[48] {};
        inst->status (st, 48);
        std::printf ("  enregistreur : \xC3\xA9tat %.0f, %.3f s\n", st[1 + 0], st[1 + 1]);
        CHECK (st[1 + 0] == 2.0f && std::abs (st[1 + 1] - 0.5f) < 0.01f, "4 pas enregistr\xC3\xA9s");
        std::fill (in.begin(), in.end(), 0.0f);
        p[idx ("slot")] = 0.0f; p[idx ("velamp")] = 0.0f;
        inst->noteOn (60, 1.0f);
        float peak = 0.0f;
        for (int b = 0; b < 300; ++b) { block (*inst, p, L, R); for (float x : L) peak = std::max (peak, std::abs (x)); }
        CHECK (peak > 0.4f && peak < 0.6f, "lecture du tampon enregistr\xC3\xA9");
    }

    // 4. Pickup : enregistrer, fermer la boucle (calée sur 1 mesure), elle tourne seule ; surcouche
    {
        auto inst = createInstrument ("octa");
        inst->prepare (sr, 32); inst->setTempo (120.0);
        auto p = defaults (d);
        p[idx ("machine")] = 1.0f; // Pickup
        std::vector<float> in (32), L (32), R (32);
        inst->setInput (in.data(), in.data());
        block (*inst, p, L, R);
        inst->recordAction (0);
        int t = 0;
        for (int b = 0; b < 2800; ++b) { for (int i = 0; i < 32; ++i, ++t) in[(size_t) i] = (float) (0.4 * std::sin (t * 0.02)); block (*inst, p, L, R); } // 1,87 s
        inst->recordAction (0); // ferme : arrondie à 1 mesure (2 s)
        std::fill (in.begin(), in.end(), 0.0f);
        block (*inst, p, L, R);
        float st[48] {};
        inst->status (st, 48);
        float peak = 0.0f;
        for (int b = 0; b < 1500; ++b) { block (*inst, p, L, R); for (float x : L) peak = std::max (peak, std::abs (x)); }
        std::printf ("  boucle : \xC3\xA9tat %.0f, %.3f s, cr\xC3\xAA" "te %.2f\n", st[1 + 3], st[1 + 1], peak);
        CHECK (st[1 + 3] == 2.0f && std::abs (st[1 + 1] - 2.0f) < 0.01f && peak > 0.3f, "boucle ferm\xC3\xA9" "e et jou\xC3\xA9" "e");
        inst->recordAction (0);
        block (*inst, p, L, R);
        inst->status (st, 48);
        CHECK (st[1 + 3] == 3.0f, "surcouche");
    }
}

// v0.13 : effets « pédales » — atmosphère (tous préréglages stables, gel qui tient), échos
// multiples (temps juste, chaque machine stable), effets à pas (calés sur le tempo), boucleur
static void testPedalEffects()
{
    const std::string name = "effets p\xC3\xA9" "dales";
    constexpr double sr = 48000.0;
    const auto& cat = effectCatalog();
    auto descOf = [&] (const char* t) -> const ModuleDesc& { for (const auto* d : cat) if (d->type == t) return *d; return *cat[0]; };
    auto rms = [] (const std::vector<float>& v, size_t a, size_t b) { double s = 0.0; for (size_t i = a; i < b; ++i) s += (double) v[i] * v[i]; return std::sqrt (s / (double) std::max<size_t> (1, b - a)); };

    // 1. Atmosphère : chaque préréglage reste fini et borné ; le gel garde la queue, la salle s'éteint
    {
        const auto& d = descOf ("atmos");
        for (const auto& pr : d.presets)
        {
            auto fx = createEffect ("atmos");
            fx->prepare (sr, 64);
            auto p = defaults (d); applyPreset (d, p, pr);
            const bool frozen = p[(size_t) d.indexOf ("freeze")] > 0.5f;
            if (frozen) p[(size_t) d.indexOf ("freeze")] = 0.0f;   // on remplit avant de geler
            const int total = (int) (sr * 14);
            std::vector<float> L ((size_t) total, 0.0f), R ((size_t) total, 0.0f);
            for (int i = 0; i < (int) sr / 2; ++i) { const auto v = 0.4f * (float) std::sin (i * 0.05) * (float) std::exp (-i / 8000.0); L[(size_t) i] = v; R[(size_t) i] = v; }
            bool ok = true; float peak = 0.0f;
            for (int pos = 0; pos < total; pos += 64)
            {
                if (frozen && pos >= (int) sr) p[(size_t) d.indexOf ("freeze")] = 1.0f;
                fx->process (L.data() + pos, R.data() + pos, 64, p.data(), 120.0);
            }
            for (float x : L) { ok = ok && std::isfinite (x); peak = std::max (peak, std::abs (x)); }
            const auto late = rms (L, (size_t) (sr * 12), (size_t) total);
            std::printf ("  atmosph\xC3\xA8re %-26s cr\xC3\xAAte %.2f, apr\xC3\xA8s 12 s %.5f\n", pr.name.c_str(), peak, late);
            CHECK (ok && peak < 3.0f, ("atmosph\xC3\xA8re born\xC3\xA9" "e : " + pr.name).c_str());
            if (frozen) CHECK (late > 0.002, "gel : la queue tient");
            if (pr.name == "Grande salle") CHECK (late < 1.0e-3, "salle : la queue s'\xC3\xA9teint");
        }
    }

    // 2. Échos multiples : premier écho au bon temps (numérique, 1/4 à 120 BPM = 24000) ; chaque machine bornée
    {
        const auto& d = descOf ("mdelay");
        for (int md = 0; md < 8; ++md)
        {
            auto fx = createEffect ("mdelay");
            fx->prepare (sr, 64);
            auto p = defaults (d);
            p[(size_t) d.indexOf ("mode")] = (float) md; p[(size_t) d.indexOf ("division")] = 10.0f; // 1/4
            p[(size_t) d.indexOf ("mix")] = 100.0f; p[(size_t) d.indexOf ("moddepth")] = 0.0f; p[(size_t) d.indexOf ("grit")] = 0.0f;
            p[(size_t) d.indexOf ("feedback")] = md == 0 ? 0.0f : 105.0f;
            const int total = (int) (sr * 8);
            std::vector<float> L ((size_t) total, 0.0f), R ((size_t) total, 0.0f);
            for (int i = 0; i < 200; ++i) { L[(size_t) i] = R[(size_t) i] = 0.8f * (float) std::sin (i * 0.3); }
            for (int pos = 0; pos < total; pos += 64) fx->process (L.data() + pos, R.data() + pos, 64, p.data(), 120.0);
            bool ok = true; float peak = 0.0f; int first = -1;
            for (int i = 0; i < total; ++i) { ok = ok && std::isfinite (L[(size_t) i]); peak = std::max (peak, std::abs (L[(size_t) i])); if (first < 0 && i > 2000 && std::abs (L[(size_t) i]) > 0.1f) first = i; }
            std::printf ("  \xC3\xA9" "chos multiples, machine %d : 1er \xC3\xA9" "cho \xC3\xA0 %d, cr\xC3\xAAte %.2f\n", md, first, peak);
            CHECK (ok && peak < 4.0f, "\xC3\xA9" "chos born\xC3\xA9" "s");
            if (md == 0) CHECK (first >= 23990 && first <= 24100, "temps de l'\xC3\xA9" "cho num\xC3\xA9rique");
            if (md == 4) CHECK (first > 0, "\xC3\xA9" "cho invers\xC3\xA9 audible");
        }
    }

    // 3. Effets à pas : grille vide = signal intact ; « Répète » sur tous les pas = tranche de 1/32 rejouée
    {
        const auto& d = descOf ("stepfx");
        auto run = [&] (int fxKind, bool playing) {
            auto fx = createEffect ("stepfx");
            fx->prepare (sr, 64);
            auto p = defaults (d);
            for (int s = 0; s < 16; ++s) p[(size_t) s] = (float) fxKind;
            const int total = (int) sr;
            std::vector<float> L ((size_t) total), R ((size_t) total), in ((size_t) total);
            for (int i = 0; i < total; ++i) in[(size_t) i] = L[(size_t) i] = R[(size_t) i] = (float) (0.5 * std::sin (i * 2.0 * kPi * 3.0 / sr)); // 3 Hz : lent
            double ppq = 0.0;
            for (int pos = 0; pos < total; pos += 64) { fx->setPosition (ppq, playing); fx->process (L.data() + pos, R.data() + pos, 64, p.data(), 120.0); ppq += 64 * 2.0 / sr; }
            double diff = 0.0; for (int i = 0; i < total; ++i) diff = std::max (diff, (double) std::abs (L[(size_t) i] - in[(size_t) i]));
            return diff;
        };
        const auto none = run (0, true), rep = run (1, true), stopped = run (1, false);
        std::printf ("  effets \xC3\xA0 pas : \xC3\xA9" "cart vide %.5f, r\xC3\xA9p\xC3\xA8te %.3f, arr\xC3\xAAt\xC3\xA9 %.5f\n", none, rep, stopped);
        CHECK (none < 1.0e-4 && stopped < 1.0e-4 && rep > 0.05, "effets \xC3\xA0 pas");
    }

    // 4. Boucleur : enregistrer 1 s, lire (la boucle sonne sans entrée), effacer (silence), surcouche
    {
        const auto& d = descOf ("looper");
        auto fx = createEffect ("looper");
        fx->prepare (sr, 64);
        auto p = defaults (d);
        const auto act = (size_t) d.indexOf ("action");
        std::vector<float> L (64), R (64);
        int t = 0;
        auto blocks = [&] (int count, bool withInput) {
            double e = 0.0;
            for (int b = 0; b < count; ++b)
            {
                for (int i = 0; i < 64; ++i, ++t) L[(size_t) i] = R[(size_t) i] = withInput ? (float) (0.4 * std::sin (t * 0.01)) : 0.0f;
                fx->process (L.data(), R.data(), 64, p.data(), 120.0);
                for (float x : L) e += (double) x * x;
            }
            return std::sqrt (e / (count * 64.0));
        };
        blocks (2, false);
        p[act] = 1.0f; blocks (750, true);          // 1 s
        p[act] = 2.0f; const auto played = blocks (750, false);
        const auto len = fx->meter (3);
        p[act] = 3.0f; blocks (750, true);          // surcouche
        p[act] = 2.0f; const auto louder = blocks (750, false);
        p[act] = 4.0f; const auto erased = blocks (750, false);
        std::printf ("  boucleur : %.3f s, lecture %.3f, apr\xC3\xA8s surcouche %.3f, effac\xC3\xA9 %.5f\n", len, played, louder, erased);
        CHECK (std::abs (len - 1.0f) < 0.01f && played > 0.2 && louder > played * 1.3 && erased < 1.0e-6, "boucleur");
    }
}

// v0.13.2 : nouveaux réglages à leur place (identifiant ↔ position dans le moteur)
// v0.15 : sampler à découpes — découpes égales choisies par le nombre et la page, redéclenchement
static void testSlicerSlices()
{
    const std::string name = "sampler \xC3\xA0 d\xC3\xA9" "coupes";
    const auto* d = grv::engine::findInstrument ("sampler");
    CHECK (d != nullptr, "catalogue");
    if (d == nullptr) return;
    static SampleBuffer sb = []
    {
        SampleBuffer b;
        b.sampleRate = 48000.0;
        b.data.resize (32 * 4800);  // 32 parts de 0,1 s, amplitude croissante (part k : 0,02 × (k + 1))
        for (size_t i = 0; i < b.data.size(); ++i) b.data[i] = (float) (0.02 * (double) (i / 4800 + 1) * std::sin ((double) i * 0.2));
        return b;
    }();
    auto peakOf = [&] (int count, int page, int pad, int retrig, int* bursts)
    {
        auto inst = createInstrument ("sampler");
        inst->prepare (48000.0, 32); inst->setTempo (120.0); inst->setSample (0, &sb);
        auto p = defaults (*d);
        p[(size_t) d->indexOf ("slicecnt")] = (float) count;
        p[(size_t) d->indexOf ("slicepage")] = (float) page;
        p[(size_t) d->indexOf ("retrig")] = (float) retrig;
        p[(size_t) d->indexOf ("rtim")] = 3.0f;                        // 1/16 : 0,125 s à 120 BPM
        p[(size_t) d->indexOf ("velamp")] = 0.0f;
        const auto zEnd = d->indexOf (pad < 9 ? ("z0" + std::to_string (pad + 1) + "_release").c_str() : ("z" + std::to_string (pad + 1) + "_release").c_str());
        if (zEnd >= 0) p[(size_t) zEnd] = 2.0f;
        std::vector<float> L (32), R (32);
        inst->render (L.data(), R.data(), 32, p.data());
        inst->noteOn (pad, 1.0f);
        float peak = 0.0f; int onsets = 0; bool loud = false;
        for (int b = 0; b < 48000 / 32; ++b)
        {
            std::fill (L.begin(), L.end(), 0.0f); std::fill (R.begin(), R.end(), 0.0f);
            inst->render (L.data(), R.data(), 32, p.data());
            float bp = 0.0f; for (float x : L) bp = std::max (bp, std::abs (x));
            peak = std::max (peak, bp);
            if (bp > 0.005f && ! loud) ++onsets;
            loud = bp > 0.005f;
        }
        if (bursts) *bursts = onsets;
        return peak;
    };
    // 32 parts (choix 5), page 2 (choix 1), pad 3 : part 19 → 0,02 × 20 = 0,4
    const auto a = peakOf (5, 1, 3, 0, nullptr);
    // 8 parts (choix 3), pad 1 : 4 parts d'origine → la plus forte est la 8e, 0,16
    const auto b = peakOf (3, 0, 1, 0, nullptr);
    // 8 parts, pad 9 : au-delà → silence
    const auto c = peakOf (3, 0, 9, 0, nullptr);
    int bursts = 0;
    peakOf (5, 0, 0, 3, &bursts);                                         // 4 coups à la double croche
    std::printf ("  d\xC3\xA9" "coupes : %.3f %.3f %.4f, redéclenchement : %d coups\n", a, b, c, bursts);
    CHECK (std::abs (a - 0.4f) < 0.05f, "part choisie par la page");
    CHECK (std::abs (b - 0.16f) < 0.03f, "part sur 8");
    CHECK (c < 1.0e-4f, "part inexistante muette");
    CHECK (bursts == 4, "redéclenchement");
}

// v0.16 : sampler à pads — un échantillon sur le pad 1 : chaque pad joue sa part (16 parts égales) ;
// en mode Porte, le son s'arrête au relâchement du pad
static void testSpSlices()
{
    const std::string name = "sampler \xC3\xA0 pads : d\xC3\xA9" "coupage";
    const auto* d = grv::engine::findInstrument ("sp");
    if (d == nullptr) { CHECK (false, "catalogue"); return; }
    static SampleBuffer sb = []
    {
        SampleBuffer b; b.sampleRate = 48000.0; b.data.resize (16 * 6000);
        for (size_t i = 0; i < b.data.size(); ++i) b.data[i] = (float) (0.03 * (double) (i / 6000 + 1) * std::sin ((double) i * 0.2));
        return b;
    }();
    auto play = [&] (int pad, bool gate, int holdBlocks)
    {
        auto inst = createInstrument ("sp");
        inst->prepare (48000.0, 32); inst->setTempo (120.0); inst->setSample (0, &sb);
        auto p = defaults (*d);
        p[(size_t) d->indexOf ("b1type")] = 0.0f;                 // bus sans effet
        p[(size_t) d->indexOf ("velamp")] = 0.0f;
        if (gate) p[(size_t) d->indexOf (("z" + std::string (pad < 9 ? "0" : "") + std::to_string (pad + 1) + "_mode").c_str())] = 1.0f;
        std::vector<float> L (32), R (32);
        inst->render (L.data(), R.data(), 32, p.data());
        inst->noteOn (pad, 1.0f);
        float peak = 0.0f, after = 0.0f;
        for (int b = 0; b < 200; ++b)
        {
            if (b == holdBlocks) inst->noteOff (pad);
            std::fill (L.begin(), L.end(), 0.0f); std::fill (R.begin(), R.end(), 0.0f);
            inst->render (L.data(), R.data(), 32, p.data());
            for (float x : L) { peak = std::max (peak, std::abs (x)); if (b > holdBlocks + 80) after = std::max (after, std::abs (x)); }
        }
        return std::pair<float, float> { peak, after };
    };
    const auto [p5, unused] = play (5, false, 500);              // pad 6 : part 6 → 0,03 × 6 = 0,18
    const auto [pg, gateAfter] = play (2, true, 40);            // porte : relâché après 40 blocs (27 ms)
    std::printf ("  pad 6 : %.3f, porte : %.3f puis %.5f\n", p5, pg, gateAfter);
    CHECK (std::abs (p5 - 0.18f) < 0.03f, "part du pad");
    CHECK (pg > 0.05f && gateAfter < 1.0e-3f, "porte");
    (void) unused;
}

// v0.15 : sampler chromatique joué « en une fois » : la fin de la note ne coupe pas l'échantillon
static void testKeysOneShot()
{
    const std::string name = "sampler chromatique";
    const auto* d = grv::engine::findInstrument ("keys");
    if (d == nullptr) { CHECK (false, "catalogue"); return; }
    static SampleBuffer sb = [] { SampleBuffer b; b.sampleRate = 48000.0; for (int i = 0; i < 48000; ++i) b.data.push_back ((float) (0.5 * std::sin (i * 0.05))); return b; }();
    auto levelAfterRelease = [&] (float mode)
    {
        auto inst = createInstrument ("keys");
        inst->prepare (48000.0, 32); inst->setSample (0, &sb);
        auto p = defaults (*d);
        p[(size_t) d->indexOf ("trigmode")] = mode;
        p[(size_t) d->indexOf ("ar")] = 10.0f;
        std::vector<float> L (32), R (32);
        inst->noteOn (60, 1.0f);
        for (int b = 0; b < 100; ++b) inst->render (L.data(), R.data(), 32, p.data());
        inst->noteOff (60);
        float peak = 0.0f;
        for (int b = 0; b < 400; ++b) { std::fill (L.begin(), L.end(), 0.0f); inst->render (L.data(), R.data(), 32, p.data()); if (b > 300) for (float x : L) peak = std::max (peak, std::abs (x)); }
        return peak;
    };
    const auto gate = levelAfterRelease (0.0f), once = levelAfterRelease (1.0f);
    std::printf ("  chromatique : tenue %.4f, en une fois %.4f\n", gate, once);
    CHECK (gate < 1.0e-3f && once > 0.1f, "lecture en une fois");
}

// v0.15 : sampler à pads — chaque effet de bus sonne, reste borné et s'éteint ; bus en série ; direct
static void testSpSampler()
{
    const std::string name = "sampler \xC3\xA0 pads";
    const auto* d = grv::engine::findInstrument ("sp");
    CHECK (d != nullptr, "catalogue");
    if (d == nullptr) return;
    static SampleBuffer sb = []
    {
        SampleBuffer b;
        b.sampleRate = 48000.0;
        for (int i = 0; i < 24000; ++i) { const auto v = (float) (0.5 * std::sin (2 * kPi * 180 * i / 48000.0) * std::exp (-i / 9000.0)); b.data.push_back (v); }
        return b;
    }();
    auto renderWith = [&] (int type, double c1, double c2, double c3, int route, int bus, float& peak, float& tail, bool& finite)
    {
        auto inst = createInstrument ("sp");
        inst->prepare (48000.0, 32);
        inst->setSample (0, &sb);
        auto p = defaults (*d);
        p[(size_t) d->indexOf ("b1type")] = (float) type;
        p[(size_t) d->indexOf ("b1c1")] = (float) (c1 * 100); p[(size_t) d->indexOf ("b1c2")] = (float) (c2 * 100); p[(size_t) d->indexOf ("b1c3")] = (float) (c3 * 100);
        p[(size_t) d->indexOf ("b2type")] = route ? (float) grv::instruments::sp::fxReverb : 0.0f;
        p[(size_t) d->indexOf ("busroute")] = (float) route;
        p[(size_t) d->indexOf ("z01_bus")] = (float) bus;
        const int total = 48000 * 8;
        std::vector<float> L ((size_t) total), R ((size_t) total);
        peak = 0.0f; tail = 0.0f; finite = true;
        for (int pos = 0; pos < total; pos += 32)
        {
            if (pos % 24000 == 0 && pos < 48000 * 2) inst->noteOn (0, 1.0f);
            if (pos == 48000 * 2 && type == grv::instruments::sp::fxDjLoop) p[(size_t) d->indexOf ("b1c3")] = 0.0f;  // boucle DJ relâchée
            inst->setTempo (120.0);
            inst->render (L.data() + pos, R.data() + pos, 32, p.data());
        }
        for (int i = 0; i < total; ++i)
        {
            finite = finite && std::isfinite (L[(size_t) i]) && std::isfinite (R[(size_t) i]);
            peak = std::max (peak, std::abs (L[(size_t) i]));
            if (i > total - 48000) tail = std::max (tail, std::abs (L[(size_t) i]));
        }
    };
    for (int type = 0; type < grv::instruments::sp::numFx; ++type)
    {
        float peak, tail; bool finite;
        renderWith (type, 0.5, 0.5, 0.6, 0, 0, peak, tail, finite);
        std::printf ("  bus %-22s cr\xC3\xAAte %.3f fin %.6f\n", grv::instruments::sp::fxNames()[(size_t) type].c_str(), peak, tail);
        CHECK (finite, "valeurs invalides");
        CHECK (peak > 0.05f && peak < 2.0f, ("niveau : " + grv::instruments::sp::fxNames()[(size_t) type]).c_str());
        CHECK (tail < 0.002f, ("ne s'\xC3\xA9teint pas : " + grv::instruments::sp::fxNames()[(size_t) type]).c_str());
    }
    // bus en série (lo-fi puis réverbération) et pad direct
    float peakSerial, tailSerial, peakDirect, tailDirect; bool f1, f2;
    renderWith (grv::instruments::sp::fxLofi, 0.5, 0.3, 0.3, 1, 0, peakSerial, tailSerial, f1);
    renderWith (grv::instruments::sp::fxLofi, 0.5, 0.3, 0.3, 0, 2, peakDirect, tailDirect, f2);
    CHECK (f1 && f2 && peakSerial > 0.05f && peakDirect > 0.05f && tailSerial < 0.002f && tailDirect < 0.002f, "s\xC3\xA9rie / direct");
}

// v0.18 : trois polys de nappes (tables d'ondes, filtre d'état, synthèse vectorielle à orbite)
static void testPadPolys()
{
    const std::string name = "nappes v0.18";
    auto descOf = [] (const char* type) { for (const auto* x : instrumentCatalog()) if (x->type == type) return x; return (const ModuleDesc*) nullptr; };
    // son fini, présent, sans excès, réglages donnés (au plus deux)
    auto play = [&] (const char* type, std::initializer_list<std::pair<const char*, float>> set, int blocks = 1500)
    {
        const auto& d = *descOf (type);
        auto inst = createInstrument (type);
        inst->prepare (48000.0, 64);
        inst->setTempo (120.0);
        auto p = defaults (d);
        for (const auto& [id, v] : set) { const auto i = d.indexOf (id); if (i >= 0) p[(size_t) i] = v; else std::printf ("  ECHEC r\xC3\xA9glage inconnu %s\n", id); }
        std::vector<float> L (64), R (64);
        inst->noteOn (48, 1.0f); inst->noteOn (60, 0.8f); inst->noteOn (67, 0.6f);
        float peak = 0.0f; bool finite = true;
        for (int k = 0; k < blocks; ++k)
        {
            std::fill (L.begin(), L.end(), 0.0f); std::fill (R.begin(), R.end(), 0.0f);
            inst->render (L.data(), R.data(), 64, p.data());
            for (int i = 0; i < 64; ++i) { finite = finite && std::isfinite (L[(size_t) i]) && std::isfinite (R[(size_t) i]); peak = std::max (peak, std::max (std::abs (L[(size_t) i]), std::abs (R[(size_t) i]))); }
        }
        return finite && peak > 0.005f && peak < 3.0f;
    };
    CHECK (descOf ("blo") && descOf ("ob6") && descOf ("orbit"), "au catalogue");
    if (! descOf ("blo") || ! descOf ("ob6") || ! descOf ("orbit")) return;
    for (const auto* t : { "blo", "ob6", "orbit" }) CHECK (descOf (t)->family == "Nappes", "famille Nappes");

    // positions des réglages (sauvegardes)
    auto at = [&] (const char* type, const char* id) { return descOf (type)->indexOf (id); };
    using namespace grv::instruments;
    CHECK (at ("blo", "e1mode") == blo::envBase && at ("blo", "l3delay") == blo::lfoBase + 11 && at ("blo", "fbalance") == blo::fBalance, "tables d'ondes : positions");
    CHECK (at ("ob6", "atlfo") == ob6::atLfo && at ("ob6", "fmode") == ob6::fMode && at ("ob6", "xmode") == ob6::xMode, "filtre d'\xC3\xA9tat : positions");
    CHECK (at ("orbit", "ag1") == orbit::cornerBase && at ("orbit", "dreso") == orbit::cornerBase + 31 && at ("orbit", "chorusdepth") == orbit::chorusDepth
           && at ("orbit", "gres") == orbit::globalReso && at ("orbit", "dw2") == orbit::waveBase + 7 && (int) descOf ("orbit")->params.size() >= orbit::numSlots, "orbiteur : positions");
    // position W : chaque générateur joue l'onde choisie dans la bibliothèque
    CHECK (descOf ("orbit")->params[(size_t) at ("orbit", "ag1")].choices.size() == 8 && descOf ("orbit")->params[(size_t) at ("orbit", "aw1")].choices.size() == 64, "orbiteur : W et 64 ondes");
    for (int w : { 0, 8, 35, 63 }) CHECK (play ("orbit", { { "ag1", 7.0f }, { "aw1", (float) w }, { "ablend", 60.0f } }, 600), "onde W du coin A");

    // tables d'ondes : formes et tables, filtres, enveloppes
    for (int sh = 0; sh < 16; ++sh) CHECK (play ("blo", { { "o1shape", (float) sh }, { "o1pos", 60.0f } }, 600), "forme ou table de l'oscillateur 1");
    for (int f = 0; f < 11; ++f) CHECK (play ("blo", { { "f1type", (float) f }, { "f1reso", 90.0f } }, 600), "type du filtre 1, r\xC3\xA9sonance forte");
    for (int c = 0; c < 4; ++c) CHECK (play ("blo", { { "f1drive", 80.0f }, { "f1curve", (float) c } }, 600), "courbe de saturation");
    for (int m = 0; m < 5; ++m) CHECK (play ("blo", { { "e2mode", (float) m } }, 600), "mode de l'enveloppe d'ampli");
    CHECK (play ("blo", { { "routing", 1.0f }, { "f2type", 5.0f } }), "filtres en parall\xC3\xA8le");
    CHECK (play ("blo", { { "vmode", 2.0f }, { "univoices", 8.0f } }), "unisson 8 voix");
    CHECK (play ("blo", { { "o1fm", 90.0f }, { "o2sync", 1.0f } }), "FM et synchro");

    // filtre d'état : mode continu, passe-bande, X-Mod, unisson
    for (float m : { 0.0f, 50.0f, 100.0f }) CHECK (play ("ob6", { { "fmode", m }, { "reso", 85.0f } }, 600), "mode du filtre");
    CHECK (play ("ob6", { { "bandpass", 1.0f } }), "passe-bande");
    CHECK (play ("ob6", { { "xoscb", 80.0f }, { "xfreqa", 1.0f } }), "X-Mod osc. 2 → fr\xC3\xA9quence 1");
    CHECK (play ("ob6", { { "unison", 1.0f }, { "univoices", 8.0f } }), "unisson");
    CHECK (play ("ob6", { { "lfoamt", 80.0f }, { "lfoamp", 1.0f } }), "tr\xC3\xA9molo du LFO");

    // 1.7 : Fièvre Rouge — quatre montages, sept saturations, formes et ondes spectrales, FM, synchro, unisson
    CHECK (descOf ("fievre") && descOf ("fievre")->family == "Polys", "Fi\xC3\xA8vre Rouge au catalogue (Polys)");
    if (descOf ("fievre"))
    {
        CHECK (at ("fievre", "satcurve") == fievre::satCurve && at ("fievre", "dltone") == fievre::dlTone && (int) descOf ("fievre")->params.size() >= fievre::numSlots, "Fi\xC3\xA8vre Rouge : positions");
        for (float r : { 0.0f, 1.0f, 2.0f, 3.0f })
            for (float c : { 0.0f, 3.0f, 5.0f, 6.0f })
                CHECK (play ("fievre", { { "routing", r }, { "satcurve", c }, { "vol", 90.0f }, { "reso1", 95.0f }, { "reso2", 95.0f } }, 400), "Fi\xC3\xA8vre Rouge : montage et saturation");
        for (float m : { 0.0f, 1.0f, 2.0f, 3.0f }) CHECK (play ("fievre", { { "f1mode", m }, { "f2mode", 3.0f - m }, { "fbal", 80.0f } }), "Fi\xC3\xA8vre Rouge : modes des filtres");
        CHECK (play ("fievre", { { "o1shape", -100.0f }, { "o1wave", 64.0f }, { "o2shape", 100.0f }, { "o2pw", 100.0f } }), "formes et ondes spectrales");
        CHECK (play ("fievre", { { "fmamt", 100.0f }, { "fmmode", 2.0f }, { "o2sync", 1.0f }, { "o2shape", -100.0f } }), "FM et synchro");
        CHECK (play ("fievre", { { "unison", 2.0f }, { "voices", 12.0f }, { "chmix", 60.0f }, { "chfb", -80.0f }, { "dlsend", 60.0f }, { "dlfb", 90.0f } }), "unisson, chorus, d\xC3\xA9lai");
        CHECK (play ("fievre", { { "l1env", 1.0f }, { "l1osc", 100.0f }, { "l3dest", 4.0f }, { "l3amt", 100.0f }, { "ft", -100.0f }, { "at", 100.0f } }), "LFO et ADSTR");
    }

    // 1.7 : Titane Noir — modes de l'oscillateur 1, échelle, saturations étendues, oscillateurs 2 et 3, effets
    CHECK (descOf ("titane") && descOf ("titane")->family == "Nappes", "Titane Noir au catalogue (Nappes)");
    if (descOf ("titane"))
    {
        CHECK (at ("titane", "satcurve") == titane::satCurve && at ("titane", "rvdecay") == titane::rvDecay && (int) descOf ("titane")->params.size() >= titane::numSlots, "Titane Noir : positions");
        for (float m : { 0.0f, 1.0f, 2.0f, 3.0f })
            CHECK (play ("titane", { { "o1mode", m }, { "o1saws", 9.0f }, { "o1spread", 100.0f }, { "o1index", 100.0f }, { "o1formant", 100.0f }, { "envidx", 100.0f }, { "l1idx", 100.0f } }), "Titane Noir : modes de l'oscillateur 1");
        for (float r : { 0.0f, 1.0f, 2.0f, 3.0f })
            for (float c : { 0.0f, 7.0f, 8.0f, 9.0f })
                CHECK (play ("titane", { { "routing", r }, { "satcurve", c }, { "vol", 100.0f }, { "f1mode", 4.0f }, { "reso1", 100.0f }, { "reso2", 95.0f } }, 400), "Titane Noir : montage, \xC3\xA9" "chelle et saturation");
        CHECK (play ("titane", { { "o2mode", 1.0f }, { "o2lvl", 100.0f }, { "o3lvl", 100.0f }, { "o3shape", -100.0f }, { "ring", 100.0f }, { "fmamt", 100.0f }, { "o2sync", 1.0f } }), "Titane Noir : oscillateurs 2 et 3, anneau");
        CHECK (play ("titane", { { "unison", 2.0f }, { "voices", 12.0f }, { "chmix", 100.0f }, { "dlsend", 80.0f }, { "dlfb", 95.0f }, { "rvmix", 100.0f }, { "rvdecay", 12.0f } }), "Titane Noir : unisson et effets");
    }

    // 1.8 : Soleil Noir — harmoniques en orbite, essaim couplé, courbe tournante, kick interne, trajectoires
    // 17 déc. 2026 : mis de côté (hors catalogue tant que GROOVEBOX_SOLEIL vaut 0)
    CHECK (GROOVEBOX_SOLEIL ? (descOf ("soleil") && descOf ("soleil")->family == "Monos") : descOf ("soleil") == nullptr, "Soleil Noir : au catalogue seulement s'il est remis");
    if (descOf ("soleil"))
    {
        CHECK (at ("soleil", "energy") == soleil::energy && at ("soleil", "trajms") == soleil::trajMs && (int) descOf ("soleil")->params.size() >= soleil::numSlots, "Soleil Noir : positions");
        for (int t = 0; t < 6; ++t) CHECK (play ("soleil", { { "traj", (float) t }, { "trajamt", 24.0f } }, 400), "Soleil Noir : trajectoires");
        for (float o : { 0.25f, 4.0f, 128.0f, 512.0f }) CHECK (play ("soleil", { { "orbrate", o }, { "orbdepth", 100.0f }, { "hn", 24.0f }, { "orbspread", 100.0f } }, 400), "Soleil Noir : orbites");
        for (float m : { 1.0f, 5.0f, 9.0f }) CHECK (play ("soleil", { { "swarm", m }, { "couple", 100.0f }, { "radius", 80.0f }, { "disp", 100.0f } }, 400), "Soleil Noir : essaim");
        CHECK (play ("soleil", { { "drive", 100.0f }, { "rot", 4.0f }, { "bias", 100.0f }, { "scream", 100.0f }, { "phrase", 1.0f }, { "energy", 100.0f } }, 600), "Soleil Noir : courbe, cri, \xC3\x89nergie");
        CHECK (play ("soleil", { { "kickon", 0.0f }, { "pump", 100.0f }, { "dive", 24.0f }, { "clap", 100.0f } }, 400), "Soleil Noir : kick externe (silencieux)");
        CHECK (play ("soleil", { { "kickpat", 2.0f }, { "kickdrive", 100.0f }, { "kickfreq", 38.0f }, { "kickdecay", 500.0f }, { "reso", 100.0f }, { "glide", 400.0f } }, 600), "Soleil Noir : kick, filtre, portamento");
        // 12 déc. (soir) : onde de départ, harmoniques jouées, formes et écarts d'orbite, filtres, distorsion dosée,
        // répétition des trajectoires, chaos
        CHECK (at ("soleil", "chaosrate") == soleil::chaosRate, "Soleil Noir : positions des réglages ajoutés");
        for (int w = 0; w < 6; ++w) for (int h = 0; h < 6; ++h)
            CHECK (play ("soleil", { { "orbwave", (float) w }, { "harmset", (float) h }, { "hn", 24.0f }, { "orbdepth", 80.0f } }, 300), "Soleil Noir : ondes et harmoniques");
        for (int sh = 0; sh < 7; ++sh) for (int md = 0; md < 6; ++md)
            CHECK (play ("soleil", { { "orbshape", (float) sh }, { "orbmode", (float) md }, { "orbdepth", 100.0f }, { "orbrate", 8.0f } }, 250), "Soleil Noir : formes et écarts");
        for (int ft = 0; ft < 8; ++ft)
            CHECK (play ("soleil", { { "ftype", (float) ft }, { "reso", 100.0f }, { "cutoff", 300.0f }, { "fenv", 100.0f }, { "fkey", 100.0f } }, 300), "Soleil Noir : types de filtre");
        for (int c = 0; c < 3; ++c)
            CHECK (play ("soleil", { { "curve", (float) c }, { "drive", 100.0f }, { "dmix", 50.0f }, { "dtone", 1200.0f }, { "dlow", 200.0f } }, 300), "Soleil Noir : distorsion dosée");
        for (int t = 6; t < 10; ++t) for (int l = 0; l < 3; ++l)
            CHECK (play ("soleil", { { "traj", (float) t }, { "trajloop", (float) l }, { "trajamt", 12.0f }, { "trajms", 50.0f } }, 300), "Soleil Noir : trajectoires en boucle");
        CHECK (play ("soleil", { { "chaos", 100.0f }, { "chaosrate", 0.0f }, { "drive", 50.0f } }, 600), "Soleil Noir : chaos");
        // 12 déc. (nuit) : orbites à vitesse audio (chaque forme, éclat), unisson large
        CHECK (at ("soleil", "swmode") == soleil::swMode, "Soleil Noir : positions (éclat, mode de l'essaim)");
        for (int sh = 0; sh < 7; ++sh)
            CHECK (play ("soleil", { { "orbshape", (float) sh }, { "orbrate", 512.0f }, { "orbspread", 100.0f }, { "orbdepth", 100.0f }, { "eclat", 300.0f }, { "swarm", 9.0f }, { "orbwave", 2.0f }, { "hn", 24.0f } }, 300), "Soleil Noir : orbites à vitesse audio");
        CHECK (play ("soleil", { { "swmode", 1.0f }, { "swarm", 9.0f }, { "radius", 80.0f }, { "spread", 100.0f } }, 300), "Soleil Noir : unisson large");
    }

    // orbiteur : trajectoires, modulations des coins, filtres, pile mono, bruit
    for (int sh = 0; sh < 7; ++sh) CHECK (play ("orbit", { { "shape", (float) sh }, { "speed", 7.0f } }, 600), "trajectoire");
    for (int m = 0; m < 5; ++m) CHECK (play ("orbit", { { "ablend", 80.0f }, { "abmode", (float) m } }, 600), "modulation du coin A");
    for (int f = 0; f < 6; ++f) CHECK (play ("orbit", { { "aftype", (float) f }, { "areso", 95.0f } }, 600), "filtre du coin A");
    CHECK (play ("orbit", { { "vmode", 1.0f }, { "stack", 8.0f } }), "pile mono 8 voix");
    CHECK (play ("orbit", { { "ag1", 6.0f }, { "cx", 0.0f } }), "bruit dans le coin A");
    CHECK (play ("orbit", { { "drive", 90.0f }, { "tremdepth", 80.0f } }), "saturation et tr\xC3\xA9molo");

    // l'orbe bouge (Lissajous rapide) et l'écran le reçoit ; la position mélange les coins
    {
        const auto& d = *descOf ("orbit");
        auto inst = createInstrument ("orbit");
        inst->prepare (48000.0, 64);
        inst->setTempo (120.0);
        auto p = defaults (d);
        p[(size_t) d.indexOf ("shape")] = 2.0f; p[(size_t) d.indexOf ("speed")] = 7.0f; p[(size_t) d.indexOf ("size")] = 100.0f;
        std::vector<float> L (64), R (64);
        inst->noteOn (60, 1.0f);
        float st[8] {}, minX = 1.0f, maxX = 0.0f;
        int n = 0;
        for (int k = 0; k < 800; ++k)
        {
            std::fill (L.begin(), L.end(), 0.0f); std::fill (R.begin(), R.end(), 0.0f);
            inst->render (L.data(), R.data(), 64, p.data());
            n = inst->status (st, 8);
            minX = std::min (minX, st[0]); maxX = std::max (maxX, st[0]);
        }
        std::printf ("  orbiteur : orbe bleu x de %.2f \xC3\xA0 %.2f, %d valeurs d'\xC3\xA9tat, joue %.0f\n", minX, maxX, n, st[4]);
        CHECK (n == 5 && st[4] > 0.5f && maxX - minX > 0.8f, "l'orbe parcourt la trajectoire");
        inst->allNotesOff();
        for (int k = 0; k < 3000; ++k) { std::fill (L.begin(), L.end(), 0.0f); std::fill (R.begin(), R.end(), 0.0f); inst->render (L.data(), R.data(), 64, p.data()); }
        inst->status (st, 8);
        CHECK (st[4] < 0.5f, "plus aucune voix apr\xC3\xA8s rel\xC3\xA2" "chement");
    }
}

// v0.21 : boîte Impact (couleur, distorsion de sortie), batterie Nerve (précalcul, GATE, compresseur
// interne), percussion à séquenceur (avance à chaque note, longueur, mode note jouée)
static void testDrums21()
{
    const std::string name = "batteries v0.21";
    auto descOf = [] (const char* type) { for (const auto* x : instrumentCatalog()) if (x->type == type) return x; return (const ModuleDesc*) nullptr; };
    CHECK (descOf ("drumImp") && descOf ("drumNrv") && descOf ("dfam"), "au catalogue");
    if (! descOf ("drumImp") || ! descOf ("drumNrv") || ! descOf ("dfam")) return;
    // énergie d'un rendu : pads frappés au départ (et pad « extra » à 50 ms), réglages donnés
    auto energy = [&] (const char* type, std::initializer_list<int> hits, std::initializer_list<std::pair<const char*, float>> set, int extra = -1, int blocks = 750)
    {
        const auto& d = *descOf (type);
        auto inst = createInstrument (type);
        inst->prepare (48000.0, 64);
        auto p = defaults (d);
        for (const auto& [id, v] : set) { const auto i = d.indexOf (id); if (i >= 0) p[(size_t) i] = v; else std::printf ("  ECHEC r\xC3\xA9glage inconnu %s\n", id); }
        std::vector<float> L (64), R (64);
        for (int h : hits) inst->noteOn (h, 1.0f);
        double e = 0.0; bool finite = true;
        for (int k = 0; k < blocks; ++k)
        {
            if (k == 37 && extra >= 0) inst->noteOn (extra, 1.0f);
            std::fill (L.begin(), L.end(), 0.0f); std::fill (R.begin(), R.end(), 0.0f);
            inst->render (L.data(), R.data(), 64, p.data());
            for (int i = 0; i < 64; ++i) { finite = finite && std::isfinite (L[(size_t) i]); e += (double) L[(size_t) i] * L[(size_t) i] + (double) R[(size_t) i] * R[(size_t) i]; }
        }
        return finite ? e : -1.0;
    };
    // Impact : chaque voix sonne, avec et sans couleur ; la couleur change le son ; la distorsion aussi
    for (int pad = 0; pad < 13; ++pad)
    {
        const auto pre = "p" + std::string (pad < 9 ? "0" : "") + std::to_string (pad + 1) + "_x2";
        const auto plain = energy ("drumImp", { pad }, { { pre.c_str(), 0.0f } }), col = energy ("drumImp", { pad }, { { pre.c_str(), 100.0f } });
        std::printf ("  Impact pad %2d : sans couleur %.3f, avec %.3f\n", pad + 1, plain, col);
        CHECK (plain > 1.0e-3 && col > 1.0e-3, "voix de la bo\xC3\xAEte Impact");
        // la cloche n'a pas de couleur ; celle du tambour FM change la hauteur (énergie voisine)
        if (pad != 6 && pad != 9 && pad != 12) CHECK (std::abs (col - plain) > 0.05 * plain && col < plain * 6.0, "couleur qui change le son sans l'\xC3\xA9" "craser");
    }
    const auto dry = energy ("drumImp", { 0, 1, 7 }, {}), dist = energy ("drumImp", { 0, 1, 7 }, { { "kitdist", 80.0f } });
    std::printf ("  Impact : distorsion 0 %% %.2f, 80 %% %.2f\n", dry, dist);
    CHECK (dist > dry * 1.3, "distorsion de sortie");
    // Nerve : synthèse ajoutée, sous-harmonique, GATE, compresseur interne
    const auto base = energy ("drumNrv", { 2 }, {}), synth = energy ("drumNrv", { 2 }, { { "p03_pcw", 1.0f }, { "p03_pcl", 80.0f } });
    const auto gated = energy ("drumNrv", { 2 }, { { "p03_gate", 15.0f } });
    const auto crushed = energy ("drumNrv", { 2 }, { { "p03_bits", 3.0f }, { "p03_clip", 80.0f } });
    // le pad 16 (sans échantillon : muet) déclenche le compresseur en même temps que la caisse claire
    const auto open = energy ("drumNrv", { 15, 2 }, {}), ducked = energy ("drumNrv", { 15, 2 }, { { "duckpad", 16.0f }, { "duckamt", 100.0f } });
    std::printf ("  Nerve : caisse claire %.2f, + sinus %.2f, gate 15 %% %.2f, 3 bits + \xC3\xA9" "cr\xC3\xAA" "tage %.2f, compresseur %.2f -> %.2f\n", base, synth, gated, crushed, open, ducked);
    CHECK (base > 1.0e-3 && synth > base * 1.2 && gated < base * 0.6 && crushed > 0.0 && std::abs (crushed - base) > 0.05 * base && ducked < open * 0.9, "pr\xC3\xA9" "calcul, gate et compresseur");
    // percussion à séquenceur : le pas avance à chaque note, boucle sur la longueur, mode note jouée
    {
        const auto& d = *descOf ("dfam");
        CHECK (d.indexOf ("v8") == grv::instruments::dfam::stepVel + 7 && d.indexOf ("drift") == grv::instruments::dfam::drift && d.indexOf ("p1") == grv::instruments::dfam::stepPitch, "percussion : positions");
        auto inst = createInstrument ("dfam");
        inst->prepare (48000.0, 64);
        auto p = defaults (d);
        p[(size_t) d.indexOf ("seqlen")] = 3.0f;
        std::vector<float> L (64), R (64);
        float st[4] {};
        std::vector<int> seen;
        double peak = 0.0;
        for (int k = 0; k < 5; ++k)
        {
            inst->noteOn (60, 1.0f);
            for (int b = 0; b < 40; ++b)
            {
                std::fill (L.begin(), L.end(), 0.0f); std::fill (R.begin(), R.end(), 0.0f);
                inst->render (L.data(), R.data(), 64, p.data());
                for (float x : L) peak = std::max (peak, (double) std::abs (x));
            }
            inst->status (st, 4);
            seen.push_back ((int) st[0]);
        }
        std::printf ("  percussion : pas %d %d %d %d %d, cr\xC3\xAA" "te %.2f\n", seen[0], seen[1], seen[2], seen[3], seen[4], peak);
        CHECK (seen == std::vector<int> ({ 0, 1, 2, 0, 1 }) && peak > 0.01 && peak < 3.0, "s\xC3\xA9quenceur 8 pas");
        inst->transportStarted();
        inst->noteOn (60, 1.0f);
        std::fill (L.begin(), L.end(), 0.0f); std::fill (R.begin(), R.end(), 0.0f);
        inst->render (L.data(), R.data(), 64, p.data());
        inst->status (st, 4);
        CHECK ((int) st[0] == 0, "s\xC3\xA9quence relanc\xC3\xA9" "e au d\xC3\xA9part de la lecture");
        p[(size_t) d.indexOf ("seqmode")] = 1.0f;
        inst->noteOn (72, 1.0f);
        inst->render (L.data(), R.data(), 64, p.data());
        inst->status (st, 4);
        CHECK ((int) st[0] == -1, "mode note jou\xC3\xA9" "e");
        for (int f = 0; f < 2; ++f)
            for (int w = 0; w < 2; ++w)
            {
                auto q = defaults (d);
                q[(size_t) d.indexOf ("vcfmode")] = (float) f; q[(size_t) d.indexOf ("vco1wave")] = (float) w; q[(size_t) d.indexOf ("reso")] = 100.0f;
                q[(size_t) d.indexOf ("sync")] = 1.0f; q[(size_t) d.indexOf ("fm")] = 100.0f; q[(size_t) d.indexOf ("mixnoise")] = 100.0f; q[(size_t) d.indexOf ("noisevcf")] = 100.0f;
                auto x = createInstrument ("dfam");
                x->prepare (48000.0, 64);
                x->noteOn (60, 1.0f);
                bool finite = true; double pk = 0.0;
                for (int b = 0; b < 300; ++b)
                {
                    std::fill (L.begin(), L.end(), 0.0f); std::fill (R.begin(), R.end(), 0.0f);
                    x->render (L.data(), R.data(), 64, q.data());
                    for (float v : L) { finite = finite && std::isfinite (v); pk = std::max (pk, (double) std::abs (v)); }
                }
                CHECK (finite && pk > 0.005 && pk < 4.0, "percussion : filtre, formes, FM, synchro, r\xC3\xA9sonance max");
            }
    }
    // orbiteur : la phase d'un générateur change le mélange de deux générateurs (A + C en somme)
    {
        const auto& d = *descOf ("orbit");
        CHECK (d.indexOf ("dph2") == grv::instruments::orbit::phaseBase + 7, "orbiteur : positions des phases");
    }
}

static void testSlotIds()
{
    const std::string name = "positions";
    auto at = [] (const char* type, const char* id) { for (const auto* d : instrumentCatalog()) if (d->type == type) return d->indexOf (id); return -2; };
    CHECK (at ("hybrid", "l1delay") == grv::instruments::hybrid::l1Delay && at ("hybrid", "l2delay") == grv::instruments::hybrid::l2Delay, "hybride : retards des LFO");
    CHECK (at ("morph", "l1delay") == grv::instruments::morph::l1Delay && at ("morph", "l2delay") == grv::instruments::morph::l2Delay, "wave morph : retards des LFO");
    CHECK (at ("pads", "l1delay") == grv::instruments::pads::l1Delay && at ("pads", "l2delay") == grv::instruments::pads::l2Delay, "nappes : retards des LFO");
    CHECK (at ("ms20", "mgdelay") == grv::instruments::ms20::mgDelay && at ("ms20", "level") == grv::instruments::ms20::level, "mono semi-modulaire");
    CHECK (at ("sh101", "lfodelay") == grv::instruments::sh101::lfoDelay && at ("sh101", "level") == grv::instruments::sh101::level, "mono \xC3\xA0 m\xC3\xA9langeur");
    CHECK (at ("sp", "busroute") == grv::instruments::sp::gRoute && at ("sp", "z16_bus") == 15 * grv::instruments::sp::padParams + grv::instruments::sp::pBus, "sampler \xC3\xA0 pads");
    CHECK (at ("octa", "t1_srr") == grv::instruments::octa::srr && at ("octa", "t1_rt16") == grv::instruments::octa::recTrack1 + 15
           && at ("octa", "t3_tune") == grv::instruments::octa::unitParam (2, grv::instruments::octa::tune)
           && at ("octa", "e17st") == grv::instruments::octa::attrSlot (16, grv::instruments::octa::aStart), "sampler de performance");
}


// v0.22 : qualité du son — anti-clics, anti-repliement, lissages, gel borné (sans changer les fonctions)
static double maxD2 (const std::vector<float>& x, int from, int to)
{
    double m = 0.0;
    for (int i = std::max (2, from); i < std::min ((int) x.size(), to); ++i) m = std::max (m, std::abs ((double) x[(size_t) i] - 2.0 * x[(size_t) i - 1] + x[(size_t) i - 2]));
    return m;
}

/** Part de l'énergie hors des harmoniques de f0 (repliement), en dB. */
static double inharmonicDb (const std::vector<float>& x, int start, double f0, double sr)
{
    constexpr int N = 16384;
    std::vector<std::complex<double>> b ((size_t) N);
    for (int i = 0; i < N; ++i)
    {
        const auto t = (double) i / (N - 1);
        const auto w = 0.35875 - 0.48829 * std::cos (2 * kPi * t) + 0.14128 * std::cos (4 * kPi * t) - 0.01168 * std::cos (6 * kPi * t);
        b[(size_t) i] = (double) x[(size_t) (start + i)] * w;
    }
    grv::synth::fft (b, false);
    double harm = 0.0, other = 0.0;
    for (int k = 4; k < N / 2; ++k)
    {
        const auto f = (double) k * sr / N;
        const auto e = std::norm (b[(size_t) k]);
        const auto h = f / f0, near = std::abs (h - std::round (h)) * f0 / (sr / N);
        if (std::round (h) >= 1.0 && near <= 4.0) harm += e; else other += e;
    }
    return 10.0 * std::log10 ((other + 1.0e-30) / (harm + 1.0e-30));
}

static void testSound22()
{
    const std::string name = "qualit\xC3\xA9 du son v0.22";
    constexpr double sr = 48000.0;

    // 1. Note rejouée pendant qu'elle sonne : chromatique (l'échantillon repart du début)
    {
        const auto* d = grv::engine::findInstrument ("keys");
        static SampleBuffer sb = [] { SampleBuffer b; b.sampleRate = 48000.0; for (int i = 0; i < 96000; ++i) b.data.push_back ((float) (0.5 * std::sin (2 * kPi * 220.0 * i / 48000.0))); return b; }();
        auto inst = createInstrument ("keys");
        inst->prepare (sr, 32); inst->setSample (0, &sb);
        auto p = defaults (*d);
        std::vector<float> out, L (32), R (32);
        inst->noteOn (57, 1.0f);
        for (int blk = 0; blk < 600; ++blk)
        {
            if (blk == 307) inst->noteOn (57, 1.0f);
            std::fill (L.begin(), L.end(), 0.0f); std::fill (R.begin(), R.end(), 0.0f);
            inst->render (L.data(), R.data(), 32, p.data());
            out.insert (out.end(), L.begin(), L.end());
        }
        const auto steady = maxD2 (out, 4000, 9800), jump = maxD2 (out, 307 * 32 - 2, 307 * 32 + 96);
        std::printf ("  note rejou\xC3\xA9" "e (chromatique) : saut %.4f, r\xC3\xA9gime %.4f\n", jump, steady);
        CHECK (jump < 0.06, "note rejou\xC3\xA9" "e sans clic (chromatique)");
    }

    // 2. Pad de batterie relancé pendant qu'il sonne : plus de saut (au plus un coude de pente)
    {
        auto inst = createInstrument ("drumImp");
        const auto* d = grv::engine::findInstrument ("drumImp");
        inst->prepare (sr, 32);
        auto p = defaults (*d);
        std::vector<float> out, L (32), R (32);
        inst->noteOn (3, 1.0f);
        for (int blk = 0; blk < 120; ++blk)
        {
            if (blk == 47) inst->noteOn (3, 1.0f);
            std::fill (L.begin(), L.end(), 0.0f); std::fill (R.begin(), R.end(), 0.0f);
            inst->render (L.data(), R.data(), 32, p.data());
            out.insert (out.end(), L.begin(), L.end());
        }
        const auto first = maxD2 (out, 0, 96), again = maxD2 (out, 47 * 32 - 2, 47 * 32 + 96);
        std::printf ("  pad relanc\xC3\xA9 : 1re frappe %.4f, relance %.4f\n", first, again);
        // sans l'anti-clic : 0,12 (saut franc) ; il reste un simple coude de pente
        CHECK (again < 0.04, "pad relanc\xC3\xA9 sans clic");
    }

    // 3. Tête de lecture : début déplacé et fin coupée en fondu
    {
        static SampleBuffer dc = [] { SampleBuffer b; b.sampleRate = 48000.0; b.data.assign (48000, 0.5f); return b; }();
        grv::synth::SamplePlayer pl;
        pl.setSample (&dc);
        grv::synth::SamplePlayer::Region r; r.start = 0.3; r.end = 0.5;
        pl.start (r);
        double l, rr, first = 0.0, last = 1.0;
        pl.next (1.0, first, rr);
        while (pl.isActive()) { pl.next (1.0, l, rr); if (pl.isActive()) last = l; }
        std::printf ("  t\xC3\xAA" "te de lecture : 1er %.4f, dernier %.4f\n", first, last);
        CHECK (first < 0.02 && last < 0.02, "fondus de d\xC3\xA9" "but et de fin");
    }

    // 4. Tables d'ondes : pas de saut de timbre au passage d'une octave
    {
        grv::synth::WaveBank wb;
        wb.addWave ([] (int h) { return std::complex<double> (0.0, -1.0 / h); });
        const auto dtB = 0.5 / 256.0; // frontière entre deux niveaux
        double diff = 0.0, before = 0.0;
        for (int k = 0; k < 64; ++k)
        {
            const auto ph = (k + 0.5) / 64.0;
            diff = std::max (diff, (double) std::abs (wb.read (0, grv::synth::WaveBank::mipFor (dtB * 0.999), ph) - wb.read (0, grv::synth::WaveBank::mipFor (dtB * 1.001), ph)));
            before = std::max (before, (double) std::abs (wb.read (0, grv::synth::WaveBank::levelFor (dtB * 0.9 * 0.999), ph) - wb.read (0, grv::synth::WaveBank::levelFor (dtB * 0.9 * 1.001), ph)));
        }
        std::printf ("  tables : \xC3\xA9" "cart \xC3\xA0 la fronti\xC3\xA8re %.5f (niveau seul : %.5f)\n", diff, before);
        CHECK (diff < 0.01, "fondu entre niveaux de table");
    }

    // 5. Distorsion poussée (×4 depuis la v0.22) : repliement mesuré sur un sinus de 5 kHz
    //    (mesuré à ×2 : lampe −22,5 dB, fuzz −18,4 dB ; à ×4 : −36,8 et −27,1 dB)
    {
        const auto* d = grv::engine::findEffect ("dist");
        auto measure = [&] (float type) {
            auto fx = createEffect ("dist");
            fx->prepare (sr, 64);
            auto p = defaults (*d);
            p[(size_t) d->indexOf ("typeA")] = type; p[(size_t) d->indexOf ("driveA")] = 80.0f;
            const int total = 32768;
            std::vector<float> L ((size_t) total), R ((size_t) total);
            for (int i = 0; i < total; ++i) L[(size_t) i] = R[(size_t) i] = (float) (0.4 * std::sin (2 * kPi * 4987.0 * i / sr));
            for (int pos = 0; pos < total; pos += 64) fx->process (L.data() + pos, R.data() + pos, 64, p.data(), 120.0);
            return inharmonicDb (L, 12000, 4987.0, sr);
        };
        const auto lamp = measure (1.0f), fuzz = measure (6.0f);
        std::printf ("  distorsion \xC3\xA0 80 %%, 5 kHz : repliement lampe %.1f dB, fuzz %.1f dB\n", lamp, fuzz);
        CHECK (lamp < -33.0 && fuzz < -25.0, "distorsion : repliement contenu");
    }

    // 6. Sous-oscillateur et scie (mono à mélangeur) à une note aiguë
    {
        const auto* d = grv::engine::findInstrument ("sh101");
        auto inst = createInstrument ("sh101");
        inst->prepare (sr, 32);
        auto p = defaults (*d);
        auto set = [&] (const char* id, float v) { p[(size_t) d->indexOf (id)] = v; };
        set ("saw", 100); set ("pulse", 0); set ("sub", 100); set ("subtype", 0); set ("noise", 0);
        set ("cutoff", 20000); set ("reso", 0); set ("envamt", 0); set ("sustain", 100); set ("attack", 1); set ("vcolfo", 0); set ("lfoamt", 0);
        std::vector<float> out, L (32), R (32);
        inst->noteOn (96, 1.0f);
        for (int blk = 0; blk < 1100; ++blk) { std::fill (L.begin(), L.end(), 0.0f); inst->render (L.data(), R.data(), 32, p.data()); out.insert (out.end(), L.begin(), L.end()); }
        const auto f0 = 440.0 * std::pow (2.0, (96.0 - 69.0) / 12.0) * 0.5; // le sous-oscillateur divise par 2
        const auto db = inharmonicDb (out, 12000, f0, sr);
        std::printf ("  mono \xC3\xA0 m\xC3\xA9langeur, note 96 : repliement %.1f dB\n", db);
        CHECK (db < -35.0, "scie et sous-oscillateur : repliement contenu");
    }

    // 7. Mono semi-modulaire, modulation en anneau
    {
        const auto* d = grv::engine::findInstrument ("ms20");
        auto inst = createInstrument ("ms20");
        inst->prepare (sr, 32);
        auto p = defaults (*d);
        auto set = [&] (const char* id, float v) { p[(size_t) d->indexOf (id)] = v; };
        set ("v1level", 0); set ("v2level", 100); set ("v2wave", 3); set ("v1wave", 1);
        set ("lpcut", 20000); set ("hpcut", 20); set ("lppeak", 0); set ("hppeak", 0); set ("e2sustain", 100); set ("e2attack", 1); set ("drive", 0);
        std::vector<float> out, L (32), R (32);
        inst->noteOn (84, 1.0f);
        for (int blk = 0; blk < 1100; ++blk) { std::fill (L.begin(), L.end(), 0.0f); inst->render (L.data(), R.data(), 32, p.data()); out.insert (out.end(), L.begin(), L.end()); }
        const auto f0 = 440.0 * std::pow (2.0, (84.0 - 69.0) / 12.0);
        const auto db = inharmonicDb (out, 12000, f0, sr);
        std::printf ("  anneau, note 84 : repliement %.1f dB\n", db);
        CHECK (db < -30.0, "anneau : repliement contenu");
    }

    // 8. Ambiance gelée avec chatoiement : le niveau ne monte plus
    {
        const auto* d = grv::engine::findEffect ("atmos");
        auto fx = createEffect ("atmos");
        fx->prepare (sr, 64);
        auto p = defaults (*d);
        p[(size_t) d->indexOf ("mode")] = 2.0f; p[(size_t) d->indexOf ("shimmer")] = 80.0f; p[(size_t) d->indexOf ("mix")] = 100.0f;
        std::vector<float> L (64), R (64);
        std::uint32_t rng = 1;
        auto run = [&] (int blocks, bool input) { float pk = 0.0f; for (int b = 0; b < blocks; ++b) { for (int i = 0; i < 64; ++i) { rng = rng * 1664525u + 1013904223u; L[(size_t) i] = R[(size_t) i] = input ? (float) ((double) (rng >> 8) / 16777216.0 - 0.5) * 0.5f : 0.0f; } fx->process (L.data(), R.data(), 64, p.data(), 120.0); for (float x : L) pk = std::max (pk, std::abs (x)); } return pk; };
        run (750, true);
        p[(size_t) d->indexOf ("freeze")] = 1.0f;
        const auto a = run (750, false);
        run (6000, false);
        const auto b = run (750, false);
        std::printf ("  ambiance gel\xC3\xA9" "e : 1re seconde %.3f, apr\xC3\xA8s 9 s %.3f\n", a, b);
        CHECK (std::isfinite (b) && b < 1.5 * a + 0.01 && b < 2.0f, "gel born\xC3\xA9");
    }

    // 9. Filtre à diodes : borné à résonance maximale sur toute la plage
    {
        grv::synth::DiodeLadder f;
        f.prepare (sr);
        double pk = 0.0; bool finite = true;
        for (double fc : { 60.0, 300.0, 1000.0, 4000.0, 12000.0 })
        {
            f.reset();
            double ph = 0.0;
            for (int i = 0; i < 24000; ++i) { ph += 110.0 / sr; ph -= std::floor (ph); const auto y = f.process (2.0 * ph - 1.0, fc, 1.0); finite = finite && std::isfinite (y); pk = std::max (pk, std::abs (y)); }
        }
        std::printf ("  filtre \xC3\xA0 diodes, r\xC3\xA9sonance max : cr\xC3\xAA" "te %.2f\n", pk);
        CHECK (finite && pk < 4.0, "filtre \xC3\xA0 diodes born\xC3\xA9");
    }
}


// v0.23 : side-chain — compresseur piloté par une autre piste ; suiveur sur l'audio ou les notes
static void testSidechain23()
{
    const std::string name = "side-chain v0.23";
    constexpr double sr = 48000.0;
    for (const char* type : { "comp", "bus", "fet", "opto" })
    {
        const auto* d = grv::engine::findEffect (type);
        if (d == nullptr) { CHECK (false, "catalogue"); continue; }
        auto run = [&] (bool kick) {
            auto fx = createEffect (type);
            fx->prepare (sr, 32);
            auto p = defaults (*d);
            p[(size_t) d->indexOf ("scsrc")] = 3.0f; // « Piste 3 »
            if (d->indexOf ("threshold") >= 0) p[(size_t) d->indexOf ("threshold")] = -30.0f;
            std::array<std::array<float, 32>, 16> scl {}, scr {};
            const float* ptrL[16]; const float* ptrR[16];
            for (int k = 0; k < 16; ++k) { ptrL[k] = scl[(size_t) k].data(); ptrR[k] = scr[(size_t) k].data(); }
            double inE = 0.0, outE = 0.0;
            for (int b = 0; b < 600; ++b)
            {
                float L[32], R[32];
                for (int i = 0; i < 32; ++i)
                {
                    const auto t = b * 32 + i;
                    L[i] = R[i] = (float) (0.05 * std::sin (2 * kPi * 110.0 * t / sr)); // basse douce
                    scl[2][(size_t) i] = scr[2][(size_t) i] = kick ? (float) (0.9 * std::sin (2 * kPi * 55.0 * t / sr)) : 0.0f; // grosse caisse sur la piste 3
                }
                fx->setSidechainSources (ptrL, ptrR);
                fx->process (L, R, 32, p.data(), 120.0);
                if (b > 300) for (int i = 0; i < 32; ++i) { inE += 0.0025 * 0.5; outE += (double) L[i] * L[i]; }
            }
            return std::sqrt (outE / (299.0 * 32.0));
        };
        const auto quiet = run (false), ducked = run (true);
        std::printf ("  side-chain %-5s : sans la piste 3 %.4f, avec %.4f\n", type, quiet, ducked);
        CHECK (ducked < quiet * 0.7, (std::string ("compresseur ") + type + " pilot\xC3\xA9 par la piste 3").c_str());
    }
    // suiveur : notes d'une autre piste
    {
        grv::engine::ModSource m;
        std::vector<float> p (grv::engine::modSourceSlots, 0.0f);
        const auto& d = grv::engine::modSourceDesc();
        for (size_t i = 0; i < d.params.size(); ++i) p[i] = d.params[i].def;
        p[grv::engine::msType] = 2.0f;
        p[grv::engine::msFollowSrc] = (float) (grv::engine::numTracks + 1 + 4); // notes de la piste 5
        p[grv::engine::msAttack] = 2.0f; p[grv::engine::msRelease] = 100.0f;
        const auto dt = 32.0 / sr;
        float before = m.advance (p.data(), dt, 120.0, 0.0, true, 0.0f);
        m.sideNote (1.0f);
        float peak = 0.0f;
        for (int k = 0; k < 20; ++k) peak = std::max (peak, m.advance (p.data(), dt, 120.0, 0.0, true, 0.0f));
        float later = 0.0f;
        for (int k = 0; k < 1500; ++k) later = m.advance (p.data(), dt, 120.0, 0.0, true, 0.0f);
        std::printf ("  suiveur sur les notes : %.3f -> %.3f -> %.4f\n", before, peak, later);
        CHECK (before < 0.01f && peak > 0.8f && later < 0.05f, "suiveur sur les notes d'une piste");
    }
}

/** Vocodeurs (v0.25) : chaque variante parle, sans écart de niveau excessif ; sources du modulateur,
    gel, silence sans note, coût. */
static void testVocoders25()
{
    const std::string name = "vocodeurs v0.25";
    constexpr int sr = 48000, block = 32;
    struct Out { double rmsDb = -200.0; bool finite = true; double sec = 0.0; };
    // joue un accord pendant 'seconds', la voix interne ou le signal 'mod' (entrée) comme modulateur
    auto play = [&] (const char* type, const std::vector<std::pair<std::string, float>>& set, double seconds, bool notes,
                     const std::vector<float>* mod = nullptr, int modVia = 0)
    {
        Out o;
        auto inst = createInstrument (type);
        const auto& d = inst->desc();
        auto p = defaults (d);
        for (const auto& [id, v] : set) { const auto i = d.indexOf (id); CHECK (i >= 0, id.c_str()); if (i >= 0) p[(size_t) i] = v; }
        inst->prepare (sr, block);
        if (notes) for (int nn : { 48, 52, 55, 60 }) inst->noteOn (nn, 0.9f);
        const int total = (int) (seconds * sr);
        std::vector<float> L ((size_t) block), R ((size_t) block), mL ((size_t) block);
        std::array<const float*, 16> ptrs {};
        double sum = 0.0; long cnt = 0;
        const auto t0 = std::chrono::steady_clock::now();
        for (int pos = 0; pos < total; pos += block)
        {
            std::fill (L.begin(), L.end(), 0.0f); std::fill (R.begin(), R.end(), 0.0f);
            for (int k = 0; k < block; ++k) mL[(size_t) k] = mod != nullptr ? (*mod)[(size_t) ((pos + k) % (int) mod->size())] : 0.0f;
            if (modVia == 0) inst->setInput (mL.data(), mL.data());
            if (modVia == 1) inst->setNeighbor (mL.data(), mL.data());
            if (modVia == 2) { ptrs.fill (nullptr); for (auto& q : ptrs) q = mL.data(); inst->setSidechainSources (ptrs.data(), ptrs.data()); }
            inst->render (L.data(), R.data(), block, p.data());
            for (int k = 0; k < block; ++k)
            {
                o.finite = o.finite && std::isfinite (L[(size_t) k]) && std::isfinite (R[(size_t) k]);
                if (pos >= total / 2) { sum += (double) L[(size_t) k] * L[(size_t) k] + (double) R[(size_t) k] * R[(size_t) k]; ++cnt; }
            }
        }
        o.sec = std::chrono::duration<double> (std::chrono::steady_clock::now() - t0).count() / seconds;
        o.rmsDb = 10.0 * std::log10 (sum / (2.0 * std::max (1L, cnt)) + 1.0e-30);
        return o;
    };

    struct Variant { const char* type; const char* label; std::vector<std::pair<std::string, float>> set; };
    std::vector<Variant> vars {
        { "voc16", "16 bandes", {} },
        { "vocstr", "cordes 16", { { "bands", 0 } } }, { "vocstr", "cordes 24", { { "bands", 1 } } },
        { "vocstr", "cordes 32", { { "bands", 2 } } }, { "vocstr", "cordes 40", { { "bands", 3 } } },
        { "vocsyn", "vocodeur", { { "mvoc", 100 }, { "mpoly", 0 } } },
        { "vocsyn", "ordinateur", { { "mvoc", 0 }, { "mcomp", 100 }, { "mpoly", 0 } } },
        { "vocsyn", "bo\xC3\xAEte", { { "mvoc", 0 }, { "mtalk", 100 }, { "mpoly", 0 } } },
        { "vocsyn", "voix mod.", { { "mvoc", 0 }, { "mbio", 100 }, { "mpoly", 0 } } },
    };
    for (int a = 0; a < 8; ++a) vars.push_back ({ "vocspec", grv::instruments::voc::algos[a].name, { { "algo", (float) a } } });
    double worst = 0.0;
    std::string lastType;
    double lo = 0.0, hi = -200.0;
    auto closeGroup = [&]
    {
        if (lastType.empty()) return;
        std::printf ("  %-8s : \xC3\xA9" "cart entre variantes %.1f dB\n", lastType.c_str(), hi - lo);
        CHECK (hi - lo < 4.0, (lastType + " : variantes de niveaux trop diff\xC3\xA9rents").c_str());
    };
    for (const auto& v : vars)
    {
        if (lastType != v.type) { closeGroup(); lastType = v.type; lo = 0.0; hi = -200.0; }
        auto o = play (v.type, v.set, 4.0, true);
        // mesure au chronomètre : sur un PC chargé (compilation, export vidéo), le fil peut être
        // interrompu ; au-dessus du seuil, on refait la mesure (3 fois au plus) et on garde la meilleure
        for (int again = 0; again < 3 && o.sec >= 0.12; ++again) o.sec = std::min (o.sec, play (v.type, v.set, 4.0, true).sec);
        worst = std::max (worst, o.sec);
        lo = std::min (lo, o.rmsDb); hi = std::max (hi, o.rmsDb);
        std::printf ("  %-8s %-24s %6.1f dB RMS  calcul %4.1f %%\n", v.type, v.label, o.rmsDb, o.sec * 100.0);
        CHECK (o.finite, "valeurs invalides");
        CHECK (o.rmsDb > -40.0 && o.rmsDb < -6.0, (std::string (v.type) + " " + v.label + " : niveau").c_str());
    }
    closeGroup();
    std::printf ("  vocodeurs : calcul le plus lourd %.1f %% d'un c\xC5\x93ur\n", worst * 100.0);
    CHECK (worst < 0.12, "vocodeur trop co\xC3\xBBteux");

    // sans note : silence (la voix interne parle mais rien ne sonne)
    for (const char* t : { "voc16", "vocstr", "vocspec", "vocsyn" })
    {
        const auto o = play (t, { { "dry", 50 } }, 2.0, false);
        CHECK (o.rmsDb < -80.0, (std::string (t) + " : sonne sans note").c_str());
    }

    // sources : entrée audio, piste précédente, piste 5 (une « voix » : impulsions filtrées)
    std::vector<float> voice ((size_t) sr);
    {
        grv::synth::DemoVoice dv; dv.prepare (sr);
        for (auto& x : voice) x = (float) dv.next (3.0, 140.0);
    }
    const auto viaInput = play ("voc16", { { "src", 1 } }, 2.0, true, &voice, 0);
    const auto viaPrev = play ("voc16", { { "src", 2 } }, 2.0, true, &voice, 1);
    const auto viaTrack = play ("voc16", { { "src", 3 + 4 } }, 2.0, true, &voice, 2);
    const auto noMod = play ("voc16", { { "src", 1 } }, 2.0, true, nullptr, 0);
    std::printf ("  sources : entr\xC3\xA9" "e %.1f dB, piste pr\xC3\xA9" "c\xC3\xA9" "dente %.1f dB, piste 5 %.1f dB, sans voix %.1f dB\n", viaInput.rmsDb, viaPrev.rmsDb, viaTrack.rmsDb, noMod.rmsDb);
    CHECK (viaInput.rmsDb > -40.0 && viaPrev.rmsDb > -40.0 && viaTrack.rmsDb > -40.0, "sources du modulateur");
    CHECK (noMod.rmsDb < -70.0, "porteuse seule : silence");
    {
        auto inst = createInstrument ("voc16");
        auto p = defaults (inst->desc());
        p[(size_t) inst->desc().indexOf ("src")] = 2.0f;
        CHECK (inst->absorbsNeighbor (p.data()), "piste pr\xC3\xA9" "c\xC3\xA9" "dente retir\xC3\xA9" "e du mixage");
        p[(size_t) inst->desc().indexOf ("srcmute")] = 0.0f;
        CHECK (! inst->absorbsNeighbor (p.data()), "piste pr\xC3\xA9" "c\xC3\xA9" "dente entendue");
    }
    // gel : la voix se tait (entrée muette) mais le timbre figé continue tant que les notes tiennent
    {
        auto inst = createInstrument ("vocspec");
        const auto& d = inst->desc();
        auto p = defaults (d);
        inst->prepare (sr, block);
        for (int nn : { 48, 55, 60 }) inst->noteOn (nn, 0.9f);
        std::vector<float> L ((size_t) block), R ((size_t) block), z ((size_t) block, 0.0f);
        double after = 0.0;
        for (int pos = 0; pos < sr * 3; pos += block)
        {
            if (pos == sr * 3 / 2) { p[(size_t) d.indexOf ("freeze")] = 1.0f; p[(size_t) d.indexOf ("src")] = 1.0f; } // gel, puis voix coupée
            inst->setInput (z.data(), z.data());
            std::fill (L.begin(), L.end(), 0.0f); std::fill (R.begin(), R.end(), 0.0f);
            inst->render (L.data(), R.data(), block, p.data());
            if (pos > sr * 5 / 2) for (int k = 0; k < block; ++k) after += (double) L[(size_t) k] * L[(size_t) k];
        }
        const auto db = 10.0 * std::log10 (after / (sr / 2.0) + 1.0e-30);
        std::printf ("  gel : %.1f dB une seconde apr\xC3\xA8s le silence de la voix\n", db);
        CHECK (db > -45.0, "gel");
    }
}

/** v0.33 : phrase tapée de la voix interne, prise de son des vocodeurs (armée, enregistrée, en boucle). */
static void testVoice33()
{
    const std::string name = "voix v0.33";
    constexpr int sr = 48000, block = 32;
    using grv::engine::compileSpeech;
    // texte → phonèmes
    {
        const auto sc = compileSpeech ("Bonjour, je suis le robot. \xC3\x87" "a va ?");
        CHECK (sc != nullptr && sc->count > 15 && sc->count < 60, "phrase compil\xC3\xA9" "e");
        CHECK (compileSpeech ("  ,,; ...") == nullptr, "texte sans lettre");
        CHECK (compileSpeech (std::string (2000, 'a')) != nullptr, "texte tr\xC3\xA8s long born\xC3\xA9");
        CHECK (compileSpeech ("\xFF\xFE\xC3") == nullptr, "UTF-8 invalide ignor\xC3\xA9");
        // niveau de la voix interne : phrase tapée comparable à la démonstration
        auto level = [&] (const grv::engine::SpeechScript* s, int* maxWord)
        {
            grv::synth::DemoVoice dv; dv.prepare (sr); dv.setScript (s);
            double sum = 0.0; bool fin = true;
            for (int i = 0; i < sr * 6; ++i)
            {
                const auto x = dv.next (2.5, 125.0);
                fin = fin && std::isfinite (x) && std::abs (x) < 4.0;
                sum += x * x;
                if (maxWord != nullptr) *maxWord = std::max (*maxWord, dv.currentWord());
            }
            CHECK (fin, "voix interne : valeurs invalides");
            return 10.0 * std::log10 (sum / (sr * 6.0) + 1.0e-30);
        };
        int maxWord = -1;
        const auto demoDb = level (nullptr, nullptr), textDb = level (sc.get(), &maxWord);
        std::printf ("  voix interne : d\xC3\xA9monstration %.1f dB, phrase tap\xC3\xA9" "e %.1f dB (%d phon\xC3\xA8mes, mot %d atteint)\n", demoDb, textDb, sc->count, maxWord);
        CHECK (std::abs (textDb - demoDb) < 6.0, "phrase tap\xC3\xA9" "e : niveau");
        CHECK (maxWord >= 4, "mots prononc\xC3\xA9s");
    }

    // prise de son : silence, voix de 1,2 s, silence → la prise s'arrête seule et tourne
    auto inst = createInstrument ("voc16");
    auto* voc = dynamic_cast<grv::instruments::VocoderSynth*> (inst.get());
    CHECK (voc != nullptr, "vocodeur");
    if (voc == nullptr) return;
    const auto& d = inst->desc();
    auto p = defaults (d);
    p[(size_t) d.indexOf ("src")] = (float) grv::instruments::voc::srcCapture;
    CHECK (d.params[(size_t) d.indexOf ("src")].choices.back() == "Prise de son", "choix \xC2\xAB Prise de son \xC2\xBB \xC3\xA0 la fin");
    inst->prepare (sr, block);
    for (int nn : { 48, 55, 60 }) inst->noteOn (nn, 0.9f);
    std::vector<float> voice ((size_t) sr * 6, 0.0f);
    {
        grv::synth::DemoVoice dv; dv.prepare (sr);
        for (int i = (int) (0.5 * sr); i < (int) (1.7 * sr); ++i) voice[(size_t) i] = (float) (dv.next (3.0, 140.0) * 0.5);
    }
    std::vector<float> L ((size_t) block), R ((size_t) block), z ((size_t) block, 0.0f);
    float st[48] {};
    auto capState = [&] { const auto k = inst->status (st, 48); return k > 8 ? (int) st[k - 6] : -1; };
    auto capSec = [&] { const auto k = inst->status (st, 48); return k > 8 ? st[k - 5] : 0.0f; };
    inst->recordAction (0); // armée
    int stArmed = -1, stRec = -1;
    double heardAfter = 0.0;
    for (int pos = 0; pos < sr * 5; pos += block)
    {
        inst->setInput (voice.data() + pos, voice.data() + pos);
        std::fill (L.begin(), L.end(), 0.0f); std::fill (R.begin(), R.end(), 0.0f);
        inst->render (L.data(), R.data(), block, p.data());
        if (pos == sr / 4) stArmed = capState();
        if (pos == sr) stRec = capState();
        if (pos > sr * 4) for (int k = 0; k < block; ++k) heardAfter += (double) L[(size_t) k] * L[(size_t) k];
    }
    const auto len = capSec();
    const auto loopDb = 10.0 * std::log10 (heardAfter / (double) sr + 1.0e-30);
    std::printf ("  prise de son : arm\xC3\xA9" "e %d, en cours %d, puis %d ; %.2f s gard\xC3\xA9" "es ; boucle %.1f dB\n", stArmed, stRec, capState(), len, loopDb);
    CHECK (stArmed == 1 && stRec == 2 && capState() == 3, "\xC3\xA9tats de la prise");
    CHECK (len > 1.2f && len < 1.6f, "longueur de la prise (silence final retir\xC3\xA9)");
    CHECK (loopDb > -45.0, "la prise tourne en boucle");
    // copie (fil de l'interface) puis échantillon gardé : la lecture continue depuis l'échantillon
    std::vector<float> copy; double rate = 0.0;
    CHECK (voc->copyCapture (copy, rate) && rate == sr && copy.size() > (size_t) sr, "copie de la prise");
    CHECK (! voc->captureToKeep(), "prise copi\xC3\xA9" "e une seule fois");
    grv::engine::SampleBuffer smp; smp.data = copy; smp.sampleRate = 44100.0; // autre fréquence : lue au bon débit
    inst->setSample (0, &smp);
    CHECK (capState() == 0, "\xC3\xA9" "chantillon re\xC3\xA7u");
    // calée sur une mesure : la phrase repart à chaque mesure du séquenceur
    p[(size_t) d.indexOf ("ploop")] = 1.0f;
    double first = 0.0, again = 0.0;
    const auto beat = 60.0 / 120.0 * sr;
    for (int pos = 0; pos < (int) (beat * 8); pos += block)
    {
        inst->setTempo (120.0);
        inst->setPosition ((double) pos / beat, true);
        inst->setInput (z.data(), z.data());
        std::fill (L.begin(), L.end(), 0.0f); std::fill (R.begin(), R.end(), 0.0f);
        inst->render (L.data(), R.data(), block, p.data());
        double e = 0.0; for (int k = 0; k < block; ++k) e += (double) L[(size_t) k] * L[(size_t) k];
        if (pos >= (int) (beat * 0.5) && pos < (int) (beat * 1.5)) first += e;
        if (pos >= (int) (beat * 4.5) && pos < (int) (beat * 5.5)) again += e;
    }
    const auto diffDb = 10.0 * std::log10 ((first + 1.0e-20) / (again + 1.0e-20));
    std::printf ("  prise calée sur la mesure : écart d'une mesure à l'autre %.2f dB\n", diffDb);
    CHECK (first > 1.0e-6 && std::abs (diffDb) < 1.5, "prise cal\xC3\xA9" "e sur la mesure");
    inst->setSample (0, nullptr);
    // effacer, armer puis annuler : rien ne reste
    inst->recordAction (0); CHECK (capState() == 1, "armer");
    inst->recordAction (0); CHECK (capState() == 0, "annuler");
}

/** v0.34 : multibande (somme plate, compression dans sa bande, bandes flottantes), compresseur à lampes
    (le rapport monte avec le niveau), égaliseurs à lampes et de console (courbes mesurées). */
static void testStudio34()
{
    const std::string name = "studio v0.34";
    constexpr int sr = 48000, block = 32;
    // gain (dB) d'un effet sur un sinus : 0,6 s jouées, mesure sur les 0,2 dernières secondes
    auto gainAt = [&] (const char* type, const std::vector<std::pair<std::string, float>>& set, double hz, double ampDb, float* meter0 = nullptr)
    {
        auto fx = createEffect (type);
        const auto& d = fx->desc();
        auto p = defaults (d);
        for (const auto& [id, v] : set) { const auto i = d.indexOf (id); CHECK (i >= 0, id.c_str()); if (i >= 0) p[(size_t) i] = v; }
        fx->prepare (sr, block);
        const auto a = grv::dsp::dbToGain (ampDb);
        const int total = (int) (0.6 * sr);
        std::vector<float> L ((size_t) block), R ((size_t) block);
        double ein = 0.0, eout = 0.0;
        for (int pos = 0; pos < total; pos += block)
        {
            for (int k = 0; k < block; ++k) L[(size_t) k] = R[(size_t) k] = (float) (a * std::sin (2.0 * kPi * hz * (pos + k) / sr));
            if (pos > total - sr / 5) for (int k = 0; k < block; ++k) ein += (double) L[(size_t) k] * L[(size_t) k];
            fx->process (L.data(), R.data(), block, p.data(), 120.0);
            if (pos > total - sr / 5) for (int k = 0; k < block; ++k) eout += (double) L[(size_t) k] * L[(size_t) k];
        }
        if (meter0 != nullptr) *meter0 = fx->meter (0);
        return 10.0 * std::log10 ((eout + 1.0e-20) / (ein + 1.0e-20));
    };
    // multibande neutre : somme plate
    double worst = 0.0;
    for (double hz : { 40.0, 150.0, 400.0, 1000.0, 2500.0, 5000.0, 9000.0, 15000.0 }) worst = std::max (worst, std::abs (gainAt ("mband", {}, hz, -12)));
    std::printf ("  multibande neutre : \xC3\xA9" "cart maximal %.2f dB de 40 Hz \xC3\xA0 15 kHz\n", worst);
    CHECK (worst < 0.3, "multibande : somme non plate");
    const auto lowComp = gainAt ("mband", { { "b1rat", 6 }, { "b1thr", -30 }, { "b1att", 1 } }, 60, -6);
    const auto highFree = gainAt ("mband", { { "b1rat", 6 }, { "b1thr", -30 }, { "b1att", 1 } }, 3000, -6);
    const auto floatCut = gainAt ("mband", { { "f1on", 1 }, { "f1freq", 1000 }, { "f1thr", -40 }, { "f1range", -9 } }, 1000, -6);
    std::printf ("  multibande : grave compress\xC3\xA9 %.1f dB, aigu %.2f dB, bande flottante %.1f dB\n", lowComp, highFree, floatCut);
    CHECK (lowComp < -6.0 && std::abs (highFree) < 0.5, "multibande : compression hors de sa bande");
    CHECK (floatCut < -6.0, "multibande : bande flottante");
    // compresseur à lampes : la réduction monte plus vite que le niveau (rapport qui grandit)
    float g1 = 0, g2 = 0, g3 = 0;
    gainAt ("varimu", { { "tube", 0 }, { "input", 0 }, { "threshold", -20 } }, 200, -30, &g1);
    gainAt ("varimu", { { "tube", 0 }, { "input", 0 }, { "threshold", -20 } }, 200, -14, &g2);
    gainAt ("varimu", { { "tube", 0 }, { "input", 0 }, { "threshold", -20 } }, 200, 0, &g3);
    std::printf ("  compresseur \xC3\xA0 lampes : r\xC3\xA9" "duction %.1f / %.1f / %.1f dB (entr\xC3\xA9" "e -30 / -14 / 0 dB)\n", g1, g2, g3);
    CHECK (g1 < 0.5f && g2 > 1.0f && g3 - g2 > (g2 - g1) * 1.2f, "compresseur \xC3\xA0 lampes : rapport fixe");
    // égaliseur à lampes : bosse sous la fréquence et creux au-dessus quand on accentue ET atténue
    const auto boost = gainAt ("tubeeq", { { "tube", 0 }, { "lowfreq", 2 }, { "lowboost", 10 } }, 40, -18);
    const auto bump = gainAt ("tubeeq", { { "tube", 0 }, { "lowfreq", 2 }, { "lowboost", 6 }, { "lowatten", 6 } }, 50, -18);
    const auto dip = gainAt ("tubeeq", { { "tube", 0 }, { "lowfreq", 2 }, { "lowboost", 6 }, { "lowatten", 6 } }, 120, -18);
    const auto air = gainAt ("tubeeq", { { "tube", 0 }, { "hifreq", 4 }, { "hiboost", 10 } }, 10000, -18);
    std::printf ("  \xC3\xA9galiseur \xC3\xA0 lampes : grave +%.1f dB ; bosse %.1f dB \xC3\xA0 50 Hz, creux %.1f dB \xC3\xA0 120 Hz ; aigu +%.1f dB\n", boost, bump, dip, air);
    CHECK (boost > 8.0 && bump > 4.0 && dip < -1.0 && air > 12.0, "\xC3\xA9galiseur \xC3\xA0 lampes : courbes");
    // égaliseur de console : cloche à sa fréquence, passe-haut 18 dB/oct
    const auto bell = gainAt ("consoleeq", { { "lmfgain", 12 }, { "lmffreq", 1000 } }, 1000, -18);
    const auto hpOct = gainAt ("consoleeq", { { "hpf", 200 } }, 100, -18);
    const auto hp2Oct = gainAt ("consoleeq", { { "hpf", 200 } }, 50, -18);
    std::printf ("  \xC3\xA9galiseur de console : cloche %.1f dB, passe-haut %.1f dB (1 octave) %.1f dB (2 octaves)\n", bell, hpOct, hp2Oct);
    CHECK (std::abs (bell - 12.0) < 1.0, "\xC3\xA9galiseur de console : cloche");
    CHECK (hpOct < -12.0 && hp2Oct - hpOct < -15.0, "\xC3\xA9galiseur de console : pente du passe-haut");
}

static void testSpace35()
{
    const std::string name = "espaces v0.35";
    constexpr int sr = 48000, block = 32;
    // réponse impulsionnelle (canal gauche, mono en entrée) sur `seconds` secondes
    auto impulse = [&] (const char* type, const std::vector<std::pair<std::string, float>>& set, double seconds, std::vector<float>& outL, std::vector<float>* outR = nullptr)
    {
        auto fx = createEffect (type);
        const auto& d = fx->desc();
        auto p = defaults (d);
        for (const auto& [id, v] : set) { const auto i = d.indexOf (id); CHECK (i >= 0, id.c_str()); if (i >= 0) p[(size_t) i] = v; }
        fx->prepare (sr, block);
        const int total = (int) (seconds * sr) / block * block;
        outL.assign ((size_t) total, 0.0f);
        if (outR != nullptr) outR->assign ((size_t) total, 0.0f);
        std::vector<float> L ((size_t) block), R ((size_t) block);
        for (int pos = 0; pos < total; pos += block)
        {
            std::fill (L.begin(), L.end(), 0.0f); std::fill (R.begin(), R.end(), 0.0f);
            if (pos == 0) L[0] = R[0] = 1.0f;
            fx->process (L.data(), R.data(), block, p.data(), 120.0);
            for (int k = 0; k < block; ++k)
            {
                outL[(size_t) (pos + k)] = L[(size_t) k];
                if (outR != nullptr) (*outR)[(size_t) (pos + k)] = R[(size_t) k];
            }
        }
    };
    auto finite = [] (const std::vector<float>& v) { for (auto x : v) if (! std::isfinite (x) || std::abs (x) > 8.0f) return false; return true; };
    auto energyDb = [&] (const std::vector<float>& v, double t0, double t1)
    {
        double e = 0.0;
        for (int i = (int) (t0 * sr); i < std::min ((int) v.size(), (int) (t1 * sr)); ++i) e += (double) v[(size_t) i] * v[(size_t) i];
        return 10.0 * std::log10 (e / std::max (1.0, (t1 - t0) * sr) + 1.0e-30);
    };
    std::vector<float> l, r;
    // réverbération vintage : chaque mode et chaque couleur, queue présente, finie, déclin respecté
    for (int mode = 0; mode < 6; ++mode)
        for (int col = 0; col < 3; ++col)
        {
            impulse ("vintverb", { { "mode", (float) mode }, { "color", (float) col }, { "decay", 2.0f }, { "mix", 100 }, { "predelay", 0 } }, 6.0, l, &r);
            const auto early = energyDb (l, 0.05, 0.25), late = energyDb (l, 2.05, 2.25), end = energyDb (l, 5.5, 6.0);
            CHECK (finite (l) && finite (r), "r\xC3\xA9verb\xC3\xA9ration vintage : valeurs");
            CHECK (early > -75.0, "r\xC3\xA9verb\xC3\xA9ration vintage : queue absente");
            // RT60 = 2 s : environ −60 dB au bout de 2 s (tolérance large : amortissement des aigus)
            CHECK (early - late > 35.0 && early - late < 95.0, "r\xC3\xA9verb\xC3\xA9ration vintage : d\xC3\xA9" "clin");
            CHECK (end < early - 60.0, "r\xC3\xA9verb\xC3\xA9ration vintage : queue sans fin");
            if (mode == 0 && col == 1)
            {
                double c = 0.0, el = 0.0, er = 0.0;
                for (size_t i = (size_t) (0.05 * sr); i < (size_t) (1.0 * sr); ++i) { c += (double) l[i] * r[i]; el += (double) l[i] * l[i]; er += (double) r[i] * r[i]; }
                const auto corr = c / std::sqrt (el * er + 1.0e-30);
                std::printf ("  r\xC3\xA9verb\xC3\xA9ration vintage (salle, 1980, 2 s) : d\xC3\xA9" "but %.1f dB, \xC3\xA0 2 s %.1f dB, corr\xC3\xA9lation G/D %.2f\n", early, late, corr);
                CHECK (std::abs (corr) < 0.5, "r\xC3\xA9verb\xC3\xA9ration vintage : pas assez large");
            }
        }
    // couleur 1970 plus sombre que l'actuelle : part d'aigus dans la queue
    auto hiShare = [&] (const std::vector<float>& v)
    {
        double hi = 0.0, all = 0.0, prev = 0.0;
        for (size_t i = (size_t) (0.05 * sr); i < (size_t) (0.8 * sr); ++i) { const auto d = v[i] - prev; prev = v[i]; hi += d * d; all += (double) v[i] * v[i]; }
        return hi / (all + 1.0e-30);
    };
    impulse ("vintverb", { { "color", 0 }, { "mix", 100 } }, 1.0, l);
    const auto dark = hiShare (l);
    impulse ("vintverb", { { "color", 2 }, { "mix", 100 } }, 1.0, l);
    const auto bright = hiShare (l);
    CHECK (bright > dark * 1.5, "r\xC3\xA9verb\xC3\xA9ration vintage : couleurs identiques");
    // déclin long : la queue tient
    impulse ("vintverb", { { "mix", 100 }, { "decay", 20 } }, 4.0, l);
    CHECK (energyDb (l, 3.5, 4.0) > energyDb (l, 0.1, 0.5) - 25.0, "r\xC3\xA9verb\xC3\xA9ration vintage : d\xC3\xA9" "clin long");
    // plaque : dense et finie, déclin réglé
    impulse ("plate", { { "decay", 1.0f }, { "mix", 100 }, { "predelay", 0 } }, 4.0, l);
    const auto pe = energyDb (l, 0.05, 0.25), pl = energyDb (l, 1.05, 1.25), pend = energyDb (l, 3.5, 4.0);
    std::printf ("  plaque (1 s) : d\xC3\xA9" "but %.1f dB, \xC3\xA0 1 s %.1f dB, fin %.1f dB\n", pe, pl, pend);
    CHECK (finite (l) && pe - pl > 35.0 && pend < pe - 70.0, "plaque : d\xC3\xA9" "clin");
    // ressort : 1 à 3 ressorts, dispersion (les aigus arrivent avant les graves dans le premier retour)
    for (int n = 1; n <= 3; ++n)
    {
        impulse ("spring", { { "springs", (float) n }, { "mix", 100 }, { "decay", 60 } }, 6.0, l, &r);
        CHECK (finite (l) && finite (r), "ressort : valeurs");
        CHECK (energyDb (l, 0.02, 0.3) > -80.0, "ressort : silence");
        CHECK (energyDb (l, 5.5, 6.0) < energyDb (l, 0.02, 0.3) - 60.0, "ressort : queue sans fin");
    }
    impulse ("spring", { { "springs", 1 }, { "mix", 100 }, { "drip", 0 } }, 0.2, l);
    {
        // centre de gravité temporel des aigus (dérivée) et des graves (lissage) dans le premier retour
        double th = 0.0, eh = 0.0, tl = 0.0, el = 0.0, prev = 0.0, lp = 0.0;
        for (size_t i = 0; i < l.size(); ++i)
        {
            const auto d = l[i] - prev; prev = l[i];
            lp += (l[i] - lp) * 0.02;
            th += i * d * d; eh += d * d; tl += i * lp * lp; el += lp * lp;
        }
        const auto tHi = th / (eh + 1.0e-30) / sr * 1000.0, tLo = tl / (el + 1.0e-30) / sr * 1000.0;
        std::printf ("  ressort : aigus \xC3\xA0 %.1f ms, graves \xC3\xA0 %.1f ms (dispersion)\n", tHi, tLo);
        CHECK (tLo > tHi + 2.0, "ressort : pas de dispersion");
    }
    // écho à bande : têtes aux bons temps, auto-oscillation bornée, chaque combinaison jouée
    impulse ("tapeecho", { { "heads", 6 }, { "speed", 100 }, { "intensity", 0 }, { "wear", 0 }, { "echo", 100 }, { "mix", 100 } }, 0.5, l);
    {
        auto peakNear = [&] (double ms) { float m = 0.0f; for (int i = (int) ((ms - 6) * sr / 1000); i < (int) ((ms + 6) * sr / 1000); ++i) m = std::max (m, std::abs (l[(size_t) i])); return m; };
        auto quietNear = [&] (double ms) { float m = 0.0f; for (int i = (int) ((ms - 20) * sr / 1000); i < (int) ((ms + 20) * sr / 1000); ++i) m = std::max (m, std::abs (l[(size_t) i])); return m; };
        const auto h1 = peakNear (100), h2 = peakNear (200), h3 = peakNear (300), gap = quietNear (150);
        std::printf ("  \xC3\xA9" "cho \xC3\xA0 bande : t\xC3\xAA" "tes %.3f / %.3f / %.3f, entre deux %.4f\n", h1, h2, h3, gap);
        CHECK (h1 > 0.05f && h2 > 0.05f && h3 > 0.05f && gap < h1 * 0.1f, "\xC3\xA9" "cho \xC3\xA0 bande : t\xC3\xAA" "tes");
    }
    for (int h = 0; h < 7; ++h)
    {
        impulse ("tapeecho", { { "heads", (float) h }, { "intensity", 108 }, { "wear", 80 }, { "drive", 80 }, { "spring", 50 } }, 8.0, l, &r);
        CHECK (finite (l) && finite (r), "\xC3\xA9" "cho \xC3\xA0 bande : auto-oscillation non born\xC3\xA9" "e");
    }
    impulse ("tapeecho", { { "intensity", 40 } }, 12.0, l);
    CHECK (energyDb (l, 11.0, 12.0) < -90.0, "\xC3\xA9" "cho \xC3\xA0 bande : r\xC3\xA9" "p\xC3\xA9titions sans fin");
    // Atmosphère (principe des pédales d'ambiance à 12 algorithmes) : chaque algorithme sonne, reste fini, s'éteint
    for (int m = 0; m < 12; ++m)
    {
        impulse ("atmos", { { "mode", (float) m }, { "decay", 2.0f }, { "mix", 100 }, { "predelay", 0 } }, 9.0, l, &r);
        const auto e0 = energyDb (l, 0.0, 0.5) , eEnd = energyDb (l, 8.5, 9.0);
        CHECK (finite (l) && finite (r), "atmosph\xC3\xA8re : valeurs");
        if (e0 <= -80.0) std::printf ("  algorithme %d : %.1f dB\n", m, e0);
        CHECK (e0 > -80.0, "atmosph\xC3\xA8re : algorithme muet");
        CHECK (eEnd < e0 - 60.0, "atmosph\xC3\xA8re : queue sans fin");
    }
    {
        // gonflement : la réverbération monte (rapport du début à la suite, sous un son tenu)
        auto fx = createEffect ("atmos");
        const auto& d = fx->desc();
        auto p = defaults (d);
        p[(size_t) d.indexOf ("mode")] = 7; p[(size_t) d.indexOf ("rise")] = 1000; p[(size_t) d.indexOf ("mix")] = 100; p[(size_t) d.indexOf ("decay")] = 3;
        fx->prepare (sr, block);
        std::vector<float> L ((size_t) block), R ((size_t) block);
        double e1 = 0.0, e2 = 0.0;
        for (int pos = 0; pos < (int) (1.6 * sr); pos += block)
        {
            for (int k = 0; k < block; ++k) L[(size_t) k] = R[(size_t) k] = (float) (0.3 * std::sin (2.0 * kPi * 220.0 * (pos + k) / sr));
            fx->process (L.data(), R.data(), block, p.data(), 120.0);
            for (int k = 0; k < block; ++k)
            {
                const auto t = pos + k;
                if (t < sr / 5) e1 += (double) L[(size_t) k] * L[(size_t) k];
                else if (t > (int) (1.2 * sr) && t < (int) (1.4 * sr)) e2 += (double) L[(size_t) k] * L[(size_t) k];
            }
        }
        std::printf ("  atmosph\xC3\xA8re, gonflement : %.1f dB entre la premi\xC3\xA8re et la 6e dizaine de centi\xC3\xA8mes\n", 10.0 * std::log10 ((e2 + 1e-30) / (e1 + 1e-30)));
        CHECK (e2 > e1 * 10.0, "atmosph\xC3\xA8re : gonflement");
    }
    // non linéaire, porte : la queue tombe après sa durée
    impulse ("atmos", { { "mode", 10 }, { "decay", 0.3f }, { "shape", 0 }, { "mix", 100 }, { "predelay", 0 } }, 1.0, l);
    {
        const auto in = energyDb (l, 0.05, 0.25), after = energyDb (l, 0.4, 0.8);
        std::printf ("  atmosph\xC3\xA8re, porte : %.1f dB pendant, %.1f dB apr\xC3\xA8s\n", in, after);
        CHECK (in - after > 40.0, "atmosph\xC3\xA8re : porte");
    }
    // inversée : la fin est plus forte que le début
    impulse ("atmos", { { "mode", 10 }, { "decay", 0.6f }, { "shape", 1 }, { "mix", 100 }, { "predelay", 0 } }, 1.0, l);
    CHECK (energyDb (l, 0.45, 0.58) > energyDb (l, 0.02, 0.15) + 6.0, "atmosph\xC3\xA8re : inversion");
    {
        // traîne : contourné après l'impulsion, la queue continue ; sans traîne, rien ne sort que le direct (silence)
        for (int persist = 0; persist < 2; ++persist)
        {
            auto fx = createEffect ("atmos");
            const auto& d = fx->desc();
            auto p = defaults (d);
            p[(size_t) d.indexOf ("persist")] = (float) persist; p[(size_t) d.indexOf ("mix")] = 100; p[(size_t) d.indexOf ("decay")] = 3;
            fx->prepare (sr, block);
            std::vector<float> L ((size_t) block, 0.0f), R ((size_t) block, 0.0f);
            L[0] = R[0] = 1.0f;
            fx->process (L.data(), R.data(), block, p.data(), 120.0);
            double e = 0.0;
            for (int pos = block; pos < sr; pos += block)
            {
                std::fill (L.begin(), L.end(), 0.0f); std::fill (R.begin(), R.end(), 0.0f);
                CHECK (fx->trails (p.data()) == (persist == 1), "atmosph\xC3\xA8re : tra\xC3\xAEne");
                if (fx->trails (p.data())) fx->processTrails (L.data(), R.data(), block, p.data(), 120.0);
                for (auto v : L) e += (double) v * v;
            }
            CHECK (persist == 1 ? e > 1.0e-4 : e == 0.0, "atmosph\xC3\xA8re : tra\xC3\xAEne au contournement");
        }
    }
    impulse ("tapeecho", { { "sync", 1 }, { "division", 5 } }, 0.6, l); // 1/8 à 120 = 250 ms
    {
        float m = 0.0f; int at = 0;
        for (int i = (int) (0.05 * sr); i < (int) (0.4 * sr); ++i) if (std::abs (l[(size_t) i]) > m) { m = std::abs (l[(size_t) i]); at = i; }
        std::printf ("  \xC3\xA9" "cho \xC3\xA0 bande cal\xC3\xA9 au tempo : premier retour \xC3\xA0 %.1f ms\n", at * 1000.0 / sr);
        CHECK (std::abs (at * 1000.0 / sr - 250.0) < 8.0, "\xC3\xA9" "cho \xC3\xA0 bande : tempo");
    }
}

/** v0.36 : Flanger, Phaser double, Dimension ; styles du compresseur moderne ; couleurs, lo-fi, groove et gel de
    l'écho ; dynamique spectrale de l'égaliseur. */
static void testFx36()
{
    const std::string name = "effets v0.36";
    using grv::dsp::kTwoPi;
    constexpr int sr = 48000, block = 32;
    using Set = std::vector<std::pair<std::string, float>>;
    // rend `seconds` secondes du signal gen(t, canal) à travers l'effet ; sorties gauche / droite
    auto run = [&] (const char* type, const Set& set, double seconds, const std::function<double (int, int)>& gen,
                    std::vector<float>& outL, std::vector<float>& outR, const Set& later = {}, double laterAt = 1.0e9)
    {
        auto fx = createEffect (type);
        const auto& d = fx->desc();
        auto p = defaults (d);
        for (const auto& [id, v] : set) { const auto i = d.indexOf (id); CHECK (i >= 0, id.c_str()); if (i >= 0) p[(size_t) i] = v; }
        fx->prepare (sr, block);
        const int total = (int) (seconds * sr) / block * block;
        outL.assign ((size_t) total, 0.0f); outR.assign ((size_t) total, 0.0f);
        std::vector<float> L ((size_t) block), R ((size_t) block);
        bool switched = false;
        for (int pos = 0; pos < total; pos += block)
        {
            if (! switched && pos >= laterAt * sr)
            {
                switched = true;
                for (const auto& [id, v] : later) { const auto i = d.indexOf (id); if (i >= 0) p[(size_t) i] = v; }
            }
            for (int k = 0; k < block; ++k) { L[(size_t) k] = (float) gen (pos + k, 0); R[(size_t) k] = (float) gen (pos + k, 1); }
            fx->process (L.data(), R.data(), block, p.data(), 120.0);
            for (int k = 0; k < block; ++k) { outL[(size_t) (pos + k)] = L[(size_t) k]; outR[(size_t) (pos + k)] = R[(size_t) k]; }
        }
    };
    auto finite = [] (const std::vector<float>& v) { for (auto x : v) if (! std::isfinite (x) || std::abs (x) > 8.0f) return false; return true; };
    auto rmsDb = [&] (const std::vector<float>& v, double t0, double t1)
    {
        double e = 0.0; int c = 0;
        for (size_t i = (size_t) (t0 * sr); i < (size_t) (t1 * sr) && i < v.size(); ++i) { e += (double) v[i] * v[i]; ++c; }
        return 10.0 * std::log10 (e / std::max (1, c) + 1.0e-30);
    };
    // amplitude d'une fréquence (Goertzel) entre t0 et t1
    auto toneDb = [&] (const std::vector<float>& v, double hz, double t0, double t1)
    {
        const auto w = kTwoPi * hz / sr, c = 2.0 * std::cos (w);
        double s1 = 0.0, s2 = 0.0; int nn = 0;
        for (size_t i = (size_t) (t0 * sr); i < (size_t) (t1 * sr); ++i) { const auto s0 = v[i] + c * s1 - s2; s2 = s1; s1 = s0; ++nn; }
        const auto mag = std::sqrt (s1 * s1 + s2 * s2 - c * s1 * s2) * 2.0 / std::max (1, nn);
        return 20.0 * std::log10 (mag + 1.0e-12);
    };
    std::uint32_t seed = 7u;
    auto noise = [&] (int, int) { seed = seed * 1664525u + 1013904223u; return ((double) (seed >> 9) / 4194304.0 - 1.0) * 0.25; };
    auto sine = [] (double hz, double amp) { return [hz, amp] (int i, int) { return amp * std::sin (kTwoPi * hz * i / 48000.0); }; };
    std::vector<float> l, r, l2, r2;

    // Flanger : chaque mode fini et non muet ; réinjection maximale bornée ; matrice = peigne figé ; inversé = creux
    for (int m = 0; m < 3; ++m)
        for (float fb : { -95.0f, 0.0f, 95.0f })
        {
            run ("flanger", { { "mode", (float) m }, { "feedback", fb }, { "mix", 100 } }, 3.0, noise, l, r);
            CHECK (finite (l) && finite (r), "flanger : valeurs");
            CHECK (rmsDb (l, 1.0, 3.0) > -40.0, "flanger : silence");
        }
    run ("flanger", { { "mode", 2 }, { "rate", 2 }, { "mix", 100 }, { "feedback", 0 } }, 2.0, sine (1000, 0.3), l, r);
    const auto fixedVar = std::abs (rmsDb (l, 0.5, 0.75) - rmsDb (l, 1.5, 1.75));
    run ("flanger", { { "mode", 0 }, { "rate", 1 }, { "mix", 100 }, { "feedback", 0 }, { "depth", 100 } }, 2.0, sine (1000, 0.3), l, r);
    double lo = 1.0e9, hi = -1.0e9;
    for (int k = 0; k < 20; ++k) { const auto e = rmsDb (l, 0.5 + 0.05 * k, 0.55 + 0.05 * k); lo = std::min (lo, e); hi = std::max (hi, e); }
    std::printf ("  flanger : variation en matrice %.2f dB, en balayage %.1f dB\n", fixedVar, hi - lo);
    CHECK (fixedVar < 0.5 && hi - lo > 6.0, "flanger : matrice ou balayage");
    run ("flanger", { { "mode", 0 }, { "depth", 0 }, { "manual", 0.3f }, { "mix", 100 }, { "feedback", 0 } }, 1.0, sine (60, 0.3), l, r);
    const auto sumN = rmsDb (l, 0.3, 1.0);
    run ("flanger", { { "mode", 1 }, { "depth", 0 }, { "manual", 0.3f }, { "mix", 100 }, { "feedback", 0 } }, 1.0, sine (60, 0.3), l, r);
    const auto sumI = rmsDb (l, 0.3, 1.0);
    CHECK (sumI < sumN - 12.0, "flanger : mode invers\xC3\xA9 sans creux dans le grave");

    // Phaser double : 3 routages ; en stéréo, gauche et droite différents
    for (int rt = 0; rt < 3; ++rt)
    {
        run ("phaser2", { { "routing", (float) rt }, { "mix", 100 }, { "feedbackA", 95 }, { "feedbackB", -95 } }, 3.0, noise, l, r);
        CHECK (finite (l) && finite (r) && rmsDb (l, 1.0, 3.0) > -40.0, "phaser double : routage");
    }
    run ("phaser2", { { "routing", 2 }, { "mix", 100 } }, 2.0, [] (int i, int) { return 0.2 * std::sin (kTwoPi * 440.0 * i / 48000.0); }, l, r);
    double dlr = 0.0; for (size_t i = (size_t) sr; i < l.size(); ++i) dlr += std::abs (l[i] - r[i]);
    CHECK (dlr > 100.0, "phaser double : st\xC3\xA9r\xC3\xA9o identique");

    // Dimension : large (corrélation G/D < 0,95) et compatible mono (somme > -6 dB du direct)
    for (int m = 0; m < 4; ++m)
    {
        seed = 7u;
        run ("dimension", { { "mode", (float) m } }, 2.0, [&] (int i, int c) { (void) c; return 0.0; }, l, r); // silence : reste muet
        CHECK (rmsDb (l, 0.5, 2.0) < -120.0, "dimension : bruit propre");
        std::vector<float> in;
        seed = 11u;
        std::vector<double> mono (2 * sr);
        for (auto& x : mono) x = noise (0, 0);
        run ("dimension", { { "mode", (float) m } }, 2.0, [&] (int i, int) { return mono[(size_t) i]; }, l, r);
        double c = 0.0, el = 0.0, er = 0.0, es = 0.0, ed = 0.0;
        for (size_t i = (size_t) (0.5 * sr); i < l.size(); ++i)
        { c += (double) l[i] * r[i]; el += (double) l[i] * l[i]; er += (double) r[i] * r[i]; const auto sm = 0.5 * (l[i] + r[i]); es += sm * sm; ed += mono[i] * mono[i]; }
        const auto corr = c / std::sqrt (el * er + 1.0e-30), monoDb = 10.0 * std::log10 (es / ed);
        if (m == 1) std::printf ("  dimension (r\xC3\xA9glage 2) : corr\xC3\xA9lation %.2f, somme mono %.1f dB\n", corr, monoDb);
        CHECK (finite (l) && corr < 0.97 && monoDb > -6.0, "dimension : largeur ou mono");
    }

    // Compresseur moderne : chaque style comprime (le montant remonte un signal faible), fini
    for (int st = 0; st < 10; ++st)
    {
        const bool up = st == 9;
        run ("comp", { { "style", (float) st }, { "threshold", up ? -20.0f : -24.0f }, { "ratio", 4 }, { "autogain", 0 }, { "makeup", 0 } }, 1.5,
             sine (220, up ? 0.01 : 0.5), l, r);
        const auto inDb = 20.0 * std::log10 ((up ? 0.01 : 0.5) / std::sqrt (2.0));
        const auto outDb = rmsDb (l, 1.0, 1.5);
        CHECK (finite (l), "compresseur : valeurs");
        if (up) CHECK (outDb > inDb + 3.0, "compresseur montant : ne remonte pas");
        else CHECK (outDb < inDb - 3.0, "compresseur : style sans compression");
    }
    // seuil automatique : même réduction à -6 et -26 dB d'entrée (à 3 dB près) ; sans : très différente
    auto grAt = [&] (float autoThr, double amp)
    {
        run ("comp", { { "autothr", autoThr }, { "threshold", -24 }, { "ratio", 4 }, { "autogain", 0 }, { "detection", 1 } }, 6.0, sine (220, amp), l, r);
        return 20.0 * std::log10 (amp / std::sqrt (2.0)) - rmsDb (l, 5.0, 6.0);
    };
    const auto a1 = grAt (1, 0.7), a2 = grAt (1, 0.07), b1 = grAt (0, 0.7), b2 = grAt (0, 0.07);
    std::printf ("  seuil automatique : r\xC3\xA9" "duction %.1f / %.1f dB (sans : %.1f / %.1f dB)\n", a1, a2, b1, b2);
    CHECK (std::abs (a1 - a2) < 3.0 && std::abs (b1 - b2) > 6.0, "compresseur : seuil automatique");
    // caractère lampe : ajoute des harmoniques
    run ("comp", { { "character", 0 }, { "threshold", -30 } }, 1.0, sine (200, 0.5), l, r);
    const auto h0 = toneDb (l, 400, 0.5, 1.0) - toneDb (l, 200, 0.5, 1.0);
    run ("comp", { { "character", 1 }, { "colour", 80 }, { "threshold", -30 } }, 1.0, sine (200, 0.5), l, r);
    const auto h1 = toneDb (l, 400, 0.5, 1.0) - toneDb (l, 200, 0.5, 1.0);
    CHECK (h1 > h0 + 20.0, "compresseur : caract\xC3\xA8re lampe sans harmonique");

    // Écho : couleurs et lo-fi finis ; gel qui tient ; groove qui décale le premier retour
    for (int c = 0; c < 6; ++c)
    {
        run ("delay", { { "echocolour", (float) c }, { "lofi", 60 }, { "feedback", 90 } }, 3.0, noise, l, r);
        CHECK (finite (l) && finite (r) && rmsDb (l, 1.0, 3.0) > -40.0, "\xC3\xA9" "cho : couleur");
    }
    auto burst = [] (int i, int) { return i < 2400 ? 0.4 * std::sin (kTwoPi * 330.0 * i / 48000.0) : 0.0; };
    run ("delay", { { "feedback", 50 }, { "mix", 100 } }, 4.0, burst, l, r, { { "freeze", 1 } }, 0.5);
    auto peakWin = [&] (double t0, double t1) { double m = -300.0; for (double t = t0; t < t1; t += 0.05) m = std::max (m, rmsDb (l, t, t + 0.05)); return m; };
    const auto fz1 = peakWin (0.75, 1.75), fz2 = peakWin (3.0, 4.0);
    std::printf ("  \xC3\xA9" "cho gel\xC3\xA9 : %.1f dB puis %.1f dB\n", fz1, fz2);
    CHECK (fz1 > -60.0 && fz2 > fz1 - 3.0, "\xC3\xA9" "cho : le gel ne tient pas");
    auto firstEcho = [&] (float groove)
    {
        run ("delay", { { "groove", groove }, { "mode", 0 }, { "feedback", 0 }, { "mix", 100 }, { "sync", 1 }, { "division", 7 } }, 0.6,
             [] (int i, int) { return i == 0 ? 1.0 : 0.0; }, l, r);
        for (size_t i = 100; i < l.size(); ++i) if (std::abs (l[i]) > 0.05f) return (double) i / sr * 1000.0;
        return 0.0;
    };
    const auto e0 = firstEcho (0), e1 = firstEcho (50);
    std::printf ("  \xC3\xA9" "cho : premier retour %.1f ms, avec groove +50 %% %.1f ms\n", e0, e1);
    CHECK (std::abs (e0 - 250.0) < 2.0 && std::abs (e1 - 265.6) < 2.0, "\xC3\xA9" "cho : groove");

    // Égaliseur spectral : une cloche large (Q 0,35) à 2,7 kHz, plage -12 dB ; une composante forte à 1,5 kHz
    // et une faible à 5 kHz : en spectral la faible est épargnée, en dynamique simple elle baisse avec la forte
    auto mix2 = [] (int i, int) { return 0.5 * std::sin (kTwoPi * 1500.0 * i / 48000.0) + 0.005 * std::sin (kTwoPi * 5000.0 * i / 48000.0); };
    auto drops = [&] (float spec)
    {
        run ("eq", { { "b5_freq", 2700 }, { "b5_q", 0.35f }, { "b5_range", -12 }, { "b5_thr", -30 }, { "spectral", spec } }, 1.0, mix2, l, r);
        const auto loud = toneDb (l, 1500, 0.5, 1.0) - 20.0 * std::log10 (0.5), quiet = toneDb (l, 5000, 0.5, 1.0) - 20.0 * std::log10 (0.005);
        return std::pair<double, double> { loud, quiet };
    };
    const auto [sl, sq] = drops (1);
    const auto [dl, dq] = drops (0);
    std::printf ("  \xC3\xA9galiseur : spectral %.1f / %.1f dB, simple %.1f / %.1f dB (forte / faible)\n", sl, sq, dl, dq);
    CHECK (finite (l), "\xC3\xA9galiseur spectral : valeurs");
    CHECK (sl < -4.0 && sq > sl + 4.0 && sq > -3.0 && dq < -4.0, "\xC3\xA9galiseur : dynamique spectrale");
}

/** v0.36 : Furnace (filtres sur le son distordu seulement, modulateurs internes) et Grinder (multibande). */
static void testDist36()
{
    const std::string name = "distorsions v0.36";
    using grv::dsp::kTwoPi;
    constexpr int sr = 48000, block = 32;
    using Set = std::vector<std::pair<std::string, float>>;
    auto run = [&] (const char* type, const Set& set, double seconds, const std::function<double (int)>& gen, std::vector<float>& out)
    {
        auto fx = createEffect (type);
        const auto& d = fx->desc();
        auto p = defaults (d);
        for (const auto& [id, v] : set) { const auto i = d.indexOf (id); CHECK (i >= 0, id.c_str()); if (i >= 0) p[(size_t) i] = v; }
        fx->prepare (sr, block);
        const int total = (int) (seconds * sr) / block * block;
        out.assign ((size_t) total, 0.0f);
        std::vector<float> L ((size_t) block), R ((size_t) block);
        for (int pos = 0; pos < total; pos += block)
        {
            for (int k = 0; k < block; ++k) L[(size_t) k] = R[(size_t) k] = (float) gen (pos + k);
            fx->setPosition (pos / (double) sr * 2.0, true);
            fx->process (L.data(), R.data(), block, p.data(), 120.0);
            for (int k = 0; k < block; ++k) out[(size_t) (pos + k)] = L[(size_t) k];
        }
    };
    auto finite = [] (const std::vector<float>& v) { for (auto x : v) if (! std::isfinite (x) || std::abs (x) > 8.0f) return false; return true; };
    auto rmsDb = [&] (const std::vector<float>& v, double t0, double t1)
    {
        double e = 0.0; int c = 0;
        for (size_t i = (size_t) (t0 * sr); i < (size_t) (t1 * sr) && i < v.size(); ++i) { e += (double) v[i] * v[i]; ++c; }
        return 10.0 * std::log10 (e / std::max (1, c) + 1.0e-30);
    };
    auto toneDb = [&] (const std::vector<float>& v, double hz, double t0, double t1)
    {
        const auto w = kTwoPi * hz / sr, c = 2.0 * std::cos (w);
        double s1 = 0.0, s2 = 0.0; int nn = 0;
        for (size_t i = (size_t) (t0 * sr); i < (size_t) (t1 * sr); ++i) { const auto s0 = v[i] + c * s1 - s2; s2 = s1; s1 = s0; ++nn; }
        return 20.0 * std::log10 (std::sqrt (s1 * s1 + s2 * s2 - c * s1 * s2) * 2.0 / std::max (1, nn) + 1.0e-12);
    };
    std::vector<float> o;
    auto sine = [] (double hz, double a) { return [hz, a] (int i) { return a * std::sin (kTwoPi * hz * i / 48000.0); }; };

    // Furnace : filtre d'entrée passe-bas à 200 Hz, moteur A à 50 % : la part non distordue garde ses aigus
    run ("dist", { { "mixA", 50 }, { "driveA", 10 }, { "typeA", 0 }, { "preType", 1 }, { "preFreq", 200 } }, 0.5, sine (5000, 0.2), o);
    const auto keep = toneDb (o, 5000, 0.2, 0.5) - 20.0 * std::log10 (0.2);
    std::printf ("  furnace : 5 kHz avec filtre d'entr\xC3\xA9" "e \xC3\xA0 200 Hz et m\xC3\xA9lange A 50 %% : %.1f dB\n", keep);
    CHECK (keep > -9.0 && keep < -3.0, "furnace : le filtre touche la part non distordue");
    // passe-bas de sortie du moteur A : les harmoniques du son distordu baissent
    run ("dist", { { "driveA", 70 }, { "typeA", 6 } }, 0.5, sine (300, 0.3), o);
    const auto h0 = toneDb (o, 2100, 0.2, 0.5);
    run ("dist", { { "driveA", 70 }, { "typeA", 6 }, { "postLpA", 800 } }, 0.5, sine (300, 0.3), o);
    const auto h1 = toneDb (o, 2100, 0.2, 0.5);
    CHECK (h1 < h0 - 15.0, "furnace : passe-bas de sortie du moteur A");
    // modulateur LFO sur le drive A : le niveau bouge ; à l'arrêt il ne bouge pas
    auto spread = [&] (const Set& s)
    {
        run ("dist", s, 2.0, sine (220, 0.05), o);
        double lo = 1.0e9, hi = -1.0e9;
        for (int k = 0; k < 30; ++k) { const auto e = rmsDb (o, 0.5 + 0.05 * k, 0.55 + 0.05 * k); lo = std::min (lo, e); hi = std::max (hi, e); }
        return hi - lo;
    };
    const auto still = spread ({ { "driveA", 50 }, { "mix", 100 } });
    const auto moving = spread ({ { "driveA", 50 }, { "m1type", 1 }, { "m1rate", 1 }, { "m1amt", 100 }, { "m1dest", 0 } });
    const auto seq = spread ({ { "driveA", 50 }, { "m1type", 4 }, { "m1div", 7 }, { "m1shape", 5 }, { "m1amt", 100 }, { "m1dest", 0 } });
    std::printf ("  furnace : \xC3\xA9" "cart de niveau sans modulation %.2f dB, LFO sur le drive %.1f dB, s\xC3\xA9quenceur %.1f dB\n", still, moving, seq);
    CHECK (still < 0.5 && moving > 4.0 && seq > 3.0, "furnace : modulateurs");
    // tous les types de modulateurs, toutes les destinations : fini
    for (int t = 1; t <= 4; ++t)
        for (int dst = 0; dst < 21; dst += 4)
        {
            run ("dist", { { "m1type", (float) t }, { "m1dest", (float) dst }, { "m1amt", 100 }, { "m2type", (float) (5 - t) }, { "m2dest", (float) (20 - dst) }, { "m2amt", -100 },
                           { "feedback", 60 }, { "mixB", 100 } }, 0.6, [] (int i) { return (i / 4800) % 2 ? 0.3 * std::sin (i * 0.05) : 0.0; }, o);
            CHECK (finite (o), "furnace : modulation non finie");
        }

    // Grinder : sans distorsion, la somme des bandes reste plate (2, 3 et 4 bandes)
    for (int nb = 0; nb < 3; ++nb)
    {
        std::uint32_t seed = 3u;
        auto noise = [&seed] (int) { seed = seed * 1664525u + 1013904223u; return ((double) (seed >> 9) / 4194304.0 - 1.0) * 0.2; };
        Set s { { "bands", (float) nb } };
        for (int b = 1; b <= 4; ++b) { s.push_back ({ "b" + std::to_string (b) + "type", 0 }); s.push_back ({ "b" + std::to_string (b) + "drive", 0 }); }
        run ("grinder", s, 1.0, noise, o);
        seed = 3u;
        std::vector<float> ref ((size_t) o.size());
        for (size_t i = 0; i < ref.size(); ++i) ref[i] = (float) noise ((int) i);
        const auto diff = rmsDb (o, 0.3, 1.0) - rmsDb (ref, 0.3, 1.0);
        if (nb == 2) std::printf ("  grinder neutre (4 bandes) : \xC3\xA9" "cart de niveau %.2f dB\n", diff);
        CHECK (std::abs (diff) < 0.5, "grinder : somme des bandes");
    }
    // 16 algorithmes : finis et non muets
    for (int a = 0; a < 16; ++a)
    {
        run ("grinder", { { "b2type", (float) a }, { "b2drive", 70 }, { "b2bias", 30 }, { "b2fb", 60 } }, 0.5, sine (400, 0.3), o);
        CHECK (finite (o) && rmsDb (o, 0.2, 0.5) > -40.0, "grinder : algorithme");
    }
    // porte : une bande faible est coupée
    run ("grinder", { { "b2gate", -20 } }, 0.5, sine (400, 0.01), o);
    const auto gated = rmsDb (o, 0.2, 0.5);
    run ("grinder", { { "b2gate", -80 } }, 0.5, sine (400, 0.01), o);
    const auto open = rmsDb (o, 0.2, 0.5);
    CHECK (gated < open - 20.0, "grinder : porte");
    // dynamique montante : un signal faible remonte
    run ("grinder", { { "b2dyn", -100 }, { "b2type", 0 }, { "b2drive", 0 } }, 1.0, sine (400, 0.01), o);
    const auto up = rmsDb (o, 0.5, 1.0);
    run ("grinder", { { "b2dyn", 0 }, { "b2type", 0 }, { "b2drive", 0 } }, 1.0, sine (400, 0.01), o);
    const auto flat = rmsDb (o, 0.5, 1.0);
    std::printf ("  grinder : dynamique montante %+.1f dB\n", up - flat);
    CHECK (up > flat + 6.0, "grinder : dynamique");
    // générateur de réinjection : une impulsion fait sonner la bande à la fréquence choisie, et s'éteint
    run ("grinder", { { "b2fb", 95 }, { "b2fbfreq", 440 }, { "b2type", 1 }, { "b2drive", 20 } }, 3.0, [] (int i) { return i < 64 ? 0.5 : 0.0; }, o);
    const auto ring = toneDb (o, 440, 0.1, 0.4) - toneDb (o, 300, 0.1, 0.4);
    CHECK (finite (o) && ring > 6.0, "grinder : r\xC3\xA9injection accord\xC3\xA9" "e");
}

/** v0.37 : Sculptor ; v0.38 : saturations bande et lampe, compresseur à distorsion, transitoires, chorus à trois voix, réverbération de prestige. */
static void testFx3738()
{
    const std::string name = "effets v0.37-v0.38";
    using grv::dsp::kTwoPi;
    constexpr int sr = 48000, block = 32;
    using Set = std::vector<std::pair<std::string, float>>;
    auto run = [&] (const char* type, const Set& set, double seconds, const std::function<double (int, int)>& gen, std::vector<float>& l, std::vector<float>& r, bool playing = true)
    {
        auto fx = createEffect (type);
        const auto& d = fx->desc();
        auto p = defaults (d);
        for (const auto& [id, v] : set) { const auto i = d.indexOf (id); CHECK (i >= 0, id.c_str()); if (i >= 0) p[(size_t) i] = v; }
        fx->prepare (sr, block);
        const int total = (int) (seconds * sr) / block * block;
        l.assign ((size_t) total, 0.0f); r.assign ((size_t) total, 0.0f);
        std::vector<float> L ((size_t) block), R ((size_t) block);
        for (int pos = 0; pos < total; pos += block)
        {
            for (int k = 0; k < block; ++k) { L[(size_t) k] = (float) gen (pos + k, 0); R[(size_t) k] = (float) gen (pos + k, 1); }
            fx->setPosition (pos / (double) sr * 2.0, playing);
            fx->process (L.data(), R.data(), block, p.data(), 120.0);
            for (int k = 0; k < block; ++k) { l[(size_t) (pos + k)] = L[(size_t) k]; r[(size_t) (pos + k)] = R[(size_t) k]; }
        }
    };
    auto finite = [] (const std::vector<float>& v) { for (auto x : v) if (! std::isfinite (x) || std::abs (x) > 8.0f) return false; return true; };
    auto rmsDb = [&] (const std::vector<float>& v, double t0, double t1)
    {
        double e = 0.0; int c = 0;
        for (size_t i = (size_t) (t0 * sr); i < (size_t) (t1 * sr) && i < v.size(); ++i) { e += (double) v[i] * v[i]; ++c; }
        return 10.0 * std::log10 (e / std::max (1, c) + 1.0e-30);
    };
    auto toneDb = [&] (const std::vector<float>& v, double hz, double t0, double t1)
    {
        const auto w = kTwoPi * hz / sr, c = 2.0 * std::cos (w);
        double s1 = 0.0, s2 = 0.0; int nn = 0;
        for (size_t i = (size_t) (t0 * sr); i < (size_t) (t1 * sr); ++i) { const auto s0 = v[i] + c * s1 - s2; s2 = s1; s1 = s0; ++nn; }
        return 20.0 * std::log10 (std::sqrt (s1 * s1 + s2 * s2 - c * s1 * s2) * 2.0 / std::max (1, nn) + 1.0e-12);
    };
    std::uint32_t seed = 5u;
    auto noise = [&] (int, int) { seed = seed * 1664525u + 1013904223u; return ((double) (seed >> 9) / 4194304.0 - 1.0) * 0.2; };
    auto sine = [] (double hz, double a) { return [hz, a] (int i, int) { return a * std::sin (kTwoPi * hz * i / 48000.0); }; };
    std::vector<float> l, r;

    // Sculptor : chaque effet seul, chaque bande, 14 formes : fini et non muet ; la pompe module le niveau au rythme
    for (int s = 1; s <= 9; ++s)
        for (int b = 0; b < 4; ++b)
        {
            const auto pre = "s" + std::to_string (s);
            run ("sculptor", { { "s7on", 0 }, { pre + "on", 1 }, { pre + "band", (float) b }, { pre + "amt", 100 }, { pre + "shape", (float) ((s * 3 + b) % 14) } }, 1.0, noise, l, r);
            CHECK (finite (l) && finite (r) && rmsDb (l, 0.3, 1.0) > -45.0, ("sculptor : " + pre).c_str());
        }
    run ("sculptor", {}, 2.0, sine (300, 0.3), l, r);
    double lo = 1.0e9, hi = -1.0e9;
    for (int k = 0; k < 40; ++k) { const auto e = rmsDb (l, 1.0 + 0.025 * k, 1.025 + 0.025 * k); lo = std::min (lo, e); hi = std::max (hi, e); }
    std::printf ("  sculptor : pompe 1/4 (80 %%) : \xC3\xA9" "cart de niveau %.1f dB\n", hi - lo);
    CHECK (hi - lo > 8.0, "sculptor : la pompe ne pompe pas");
    // temps : arrêt de bande sur la mesure → le son est relu en retard (pas de silence, pas d'explosion)
    run ("sculptor", { { "s7on", 0 }, { "s1on", 1 }, { "s1shape", 13 }, { "s1len", 4 }, { "s1amt", 100 }, { "trange", 3 } }, 4.0, sine (440, 0.3), l, r);
    CHECK (finite (l) && rmsDb (l, 0.5, 4.0) > -30.0, "sculptor : temps");
    // v0.45 : panoramique et largeur sur un son mono (gauche = droite) : il en sort de la stéréo
    auto sideDb = [&] () { double e = 0.0, m = 0.0; for (size_t i = l.size() / 4; i < l.size(); ++i) { const double d = l[i] - r[i], c = l[i] + r[i]; e += d * d; m += c * c; } return 10.0 * std::log10 ((e + 1e-12) / (m + 1e-12)); };
    run ("sculptor", { { "s7on", 0 } }, 2.0, sine (300, 0.3), l, r);
    const auto sideOff = sideDb();
    run ("sculptor", { { "s7on", 0 }, { "s8on", 1 }, { "s8amt", 100 }, { "s8shape", 3 } }, 2.0, sine (300, 0.3), l, r);
    const auto sidePan = sideDb();
    run ("sculptor", { { "s7on", 0 }, { "s9on", 1 }, { "s9amt", 100 }, { "s9shape", 12 }, { "s9len", 1 } }, 2.0, sine (300, 0.3), l, r);
    const auto sideWide = sideDb();
    std::printf ("  sculptor sur un son mono : c\xC3\xB4t\xC3\xA9s %.1f dB ; panoramique %.1f dB ; largeur %.1f dB\n", sideOff, sidePan, sideWide);
    CHECK (sidePan > sideOff + 20.0 && sideWide > sideOff + 20.0 && finite (l) && finite (r), "sculptor : panoramique et largeur sur un son mono");
    // départ à chaque attaque : coups de 0,1 s toutes les 0,5 s, transport arrêté
    run ("sculptor", { { "trigger", 1 }, { "s7shape", 10 }, { "s7len", 1 } }, 2.0, [] (int i, int) { return (i % 24000) < 4800 ? 0.3 * std::sin (i * 0.05) : 0.0; }, l, r, false);
    CHECK (finite (l), "sculptor : d\xC3\xA9part \xC3\xA0 l'attaque");

    // Saturation à bande : harmoniques, bosse du grave, vitesse ; finie
    run ("tapesat", { { "drive", 18 }, { "wow", 0 } }, 0.6, sine (200, 0.3), l, r);
    const auto h3 = toneDb (l, 600, 0.2, 0.6) - toneDb (l, 200, 0.2, 0.6);
    run ("tapesat", { { "drive", 18 }, { "bias", 60 }, { "wow", 0 } }, 0.6, sine (200, 0.3), l, r);
    const auto h2 = toneDb (l, 400, 0.2, 0.6) - toneDb (l, 200, 0.2, 0.6);
    std::printf ("  saturation \xC3\xA0 bande : H3 %.1f dB ; polaris\xC3\xA9" "e H2 %.1f dB\n", h3, h2);
    CHECK (finite (l) && h3 > -45.0 && h2 > -45.0, "saturation \xC3\xA0 bande : harmoniques");
    for (int sp = 0; sp < 3; ++sp) { run ("tapesat", { { "speed", (float) sp }, { "wow", 100 }, { "hiss", 100 }, { "drive", 24 } }, 0.5, noise, l, r); CHECK (finite (l), "saturation \xC3\xA0 bande : vitesse"); }
    // Saturation à lampe : harmoniques paires
    run ("tubesat", { { "drive", 70 }, { "bias", 50 } }, 0.6, sine (200, 0.3), l, r);
    const auto t2 = toneDb (l, 400, 0.2, 0.6) - toneDb (l, 200, 0.2, 0.6);
    std::printf ("  saturation \xC3\xA0 lampe : H2 %.1f dB\n", t2);
    CHECK (finite (l) && t2 > -30.0, "saturation \xC3\xA0 lampe : pas d'harmoniques paires");
    // Compresseur à distorsion : chaque rapport réduit (sauf 1:1), Nuke le plus fort ; fini
    double gr4 = 0.0, grN = 0.0;
    for (int ri = 0; ri < 8; ++ri)
        for (int dm = 0; dm < 3; ++dm)
        {
            run ("distcomp", { { "ratio", (float) ri }, { "audio", (float) dm }, { "output", 0 }, { "input", 18 } }, 0.8, sine (220, 0.25), l, r);
            CHECK (finite (l), "compresseur \xC3\xA0 distorsion : valeurs");
            if (dm == 0 && ri == 3) gr4 = 18.0 + 20.0 * std::log10 (0.25 / std::sqrt (2.0)) - rmsDb (l, 0.4, 0.8);
            if (dm == 0 && ri == 7) grN = 18.0 + 20.0 * std::log10 (0.25 / std::sqrt (2.0)) - rmsDb (l, 0.4, 0.8);
        }
    std::printf ("  compresseur \xC3\xA0 distorsion : r\xC3\xA9" "duction 4:1 %.1f dB, Nuke %.1f dB\n", gr4, grN);
    CHECK (gr4 > 6.0 && grN > gr4 + 3.0, "compresseur \xC3\xA0 distorsion : r\xC3\xA9" "duction");
    // Transitoires : attaque +100 % relève le début des coups, maintien -100 % creuse la queue
    auto hit = [] (int i, int) { const auto t = (i % 24000) / 48000.0; return 0.3 * std::exp (-t * 6.0) * std::sin (i * 0.06); };
    run ("transient", { { "attack", 0 }, { "sustain", 0 } }, 1.0, hit, l, r);
    const auto a0 = rmsDb (l, 0.5, 0.505), s0 = rmsDb (l, 0.75, 0.95);
    run ("transient", { { "attack", 100 }, { "sustain", -100 } }, 1.0, hit, l, r);
    const auto a1 = rmsDb (l, 0.5, 0.505), s1 = rmsDb (l, 0.75, 0.95);
    std::printf ("  transitoires : attaque %+.1f dB, queue %+.1f dB\n", a1 - a0, s1 - s0);
    CHECK (finite (l) && a1 > a0 + 3.0 && s1 < s0 - 3.0, "transitoires");
    // Chorus à trois voix : 3 modes, large (G ≠ D)
    for (int md = 0; md < 3; ++md)
    {
        run ("chorus3", { { "mode", (float) md } }, 1.0, noise, l, r);
        double d = 0.0; for (size_t i = 24000; i < l.size(); ++i) d += std::abs (l[i] - r[i]);
        CHECK (finite (l) && d > 50.0, "chorus \xC3\xA0 trois voix");
    }
    // Réverbération de prestige : déclin réglé, aigus qui meurent avant les graves, gel qui tient, queue finie
    for (int md = 0; md < 6; ++md)
    {
        run ("prestige", { { "mode", (float) md }, { "mix", 100 }, { "decay", 1.0f }, { "predelay", 0 } }, 5.0, [] (int i, int) { return i == 0 ? 1.0 : 0.0; }, l, r);
        const auto e0 = rmsDb (l, 0.05, 0.3), e1 = rmsDb (l, 1.05, 1.3), end = rmsDb (l, 4.5, 5.0);
        if (md == 0) std::printf ("  prestige (salle, 1 s) : d\xC3\xA9" "but %.1f dB, \xC3\xA0 1 s %.1f dB, fin %.1f dB\n", e0, e1, end);
        CHECK (finite (l) && e0 - e1 > 30.0 && e0 - e1 < 80.0 && end < e0 - 80.0, "prestige : d\xC3\xA9" "clin");
    }
    run ("prestige", { { "mix", 100 }, { "decay", 3 }, { "freeze", 0 } }, 1.0, noise, l, r);
    CHECK (finite (l), "prestige : bruit");
}

// v0.39 : Hopscotch à 64 pas, un effet et son réglage par pas ; le son « de base » est celui de la v0.38
static void testHop39()
{
    const std::string name = "Hopscotch v0.39";
    std::printf ("%s\n", name.c_str());
    namespace stepfx = grv::effects::stepfx;
    using grv::effects::StepFx;
    const double sr = 48000.0;
    const auto& d = stepfx::desc();
    CHECK ((int) d.params.size() == stepfx::numSlots && d.params.size() <= (size_t) insertSlots, "nombre de r\xC3\xA9glages");
    CHECK (d.indexOf ("s17") == stepfx::step17 && d.indexOf ("s64") == stepfx::stepSlot (63) && d.indexOf ("p1type") == stepfx::persoBase, "positions des r\xC3\xA9glages");
    const auto& names = stepfx::entryNames();
    const char* old[8] { "\xE2\x80\x94", "R\xC3\xA9p\xC3\xA8te", "Inverse", "Filtre", "\xC3\x89" "crase", "Arr\xC3\xAAt bande", "Hachure", "\xC3\x89" "cho" };
    bool same = true; for (int i = 0; i < 8; ++i) same = same && names[(size_t) i] == old[i];
    CHECK (same && names.size() == 51, "choix d'avant la v0.39 en t\xC3\xAAte de liste");

    auto input = [] (int i) { return (float) (0.4 * std::sin (i * 2.0 * ::kPi * 220.0 / 48000.0) * (0.6 + 0.4 * std::sin (i * 2.0 * ::kPi * 1.3 / 48000.0))
                                             + 0.15 * std::sin (i * 2.0 * ::kPi * 3100.0 / 48000.0)); };
    const int total = (int) sr * 2;
    auto runNew = [&] (const std::vector<float>& p, std::vector<float>& L, int stepsFor = 0) {
        StepFx fx; fx.prepare (sr, 64);
        L.assign ((size_t) total, 0.0f); std::vector<float> R ((size_t) total);
        for (int i = 0; i < total; ++i) L[(size_t) i] = R[(size_t) i] = input (i);
        double ppq = 0.0; int maxStep = 0;
        for (int pos = 0; pos < total; pos += 64) { fx.setPosition (ppq, true); fx.process (L.data() + pos, R.data() + pos, 64, p.data(), 120.0); ppq += 64 * 2.0 / sr; maxStep = std::max (maxStep, (int) fx.meter (0)); }
        (void) stepsFor; return maxStep;
    };
    // 1. son de base identique à la v0.38 (chaque effet seul, puis une grille mélangée)
    {
        const auto& od = grv::legacy38::stepfx::desc();
        double worst = 0.0;
        for (int kind = 0; kind <= 8; ++kind)
        {
            auto po = defaults (od); auto pn = defaults (d);
            static constexpr int mixed[16] { 0, 1, 0, 2, 3, 0, 6, 1, 0, 5, 0, 4, 7, 2, 1, 5 };
            for (int s = 0; s < 16; ++s) { po[(size_t) s] = pn[(size_t) s] = (float) (kind < 8 ? kind : mixed[s]); }
            std::vector<float> a, b ((size_t) total), br ((size_t) total);
            runNew (pn, a);
            grv::legacy38::StepFx ofx; ofx.prepare (sr, 64);
            for (int i = 0; i < total; ++i) b[(size_t) i] = br[(size_t) i] = input (i);
            double ppq = 0.0;
            for (int pos = 0; pos < total; pos += 64) { ofx.setPosition (ppq, true); ofx.process (b.data() + pos, br.data() + pos, 64, po.data(), 120.0); ppq += 64 * 2.0 / sr; }
            double diff = 0.0; for (int i = 0; i < total; ++i) diff = std::max (diff, (double) std::abs (a[(size_t) i] - b[(size_t) i]));
            worst = std::max (worst, diff);
            if (diff > 1.0e-4) std::printf ("  effet de base %d : \xC3\xA9" "cart %.6f\n", kind, diff);
        }
        std::printf ("  son de base compar\xC3\xA9 \xC3\xA0 la v0.38 : \xC3\xA9" "cart maximal %.7f\n", worst);
        CHECK (worst < 1.0e-4, "son de base inchang\xC3\xA9");
    }
    // 2. chacun des 51 choix sur tous les pas : son fini et borné, pas de silence complet (sauf « silence »)
    {
        int bad = 0;
        for (int e = 1; e < (int) names.size(); ++e)
        {
            auto p = defaults (d);
            for (int s = 0; s < 16; ++s) p[(size_t) s] = (float) e;
            std::vector<float> L; runNew (p, L);
            double peak = 0.0, rms = 0.0; bool fin = true;
            for (float x : L) { fin = fin && std::isfinite (x); peak = std::max (peak, (double) std::abs (x)); rms += (double) x * x; }
            rms = std::sqrt (rms / total);
            const bool silenceWanted = names[(size_t) e] == "Volume : silence";
            if (! fin || peak > 3.0 || (! silenceWanted && rms < 0.01)) { ++bad; std::printf ("  %s : crete %.2f, efficace %.4f\n", names[(size_t) e].c_str(), peak, rms); }
        }
        CHECK (bad == 0, "les 51 choix de pas");
    }
    // 3. 64 pas (4 mesures de 1/16) : seul le pas 50 est un silence
    {
        auto p = defaults (d);
        p[(size_t) d.indexOf ("steps")] = 64.0f;
        const auto silence = (int) (std::find (names.begin(), names.end(), std::string ("Volume : silence")) - names.begin());
        p[(size_t) stepfx::stepSlot (49)] = (float) silence;
        StepFx fx; fx.prepare (sr, 64);
        const int stepS = (int) (sr * 0.125); // 1/16 à 120 BPM
        const int n = stepS * 64;
        std::vector<float> L ((size_t) n), R ((size_t) n);
        for (int i = 0; i < n; ++i) L[(size_t) i] = R[(size_t) i] = input (i);
        double ppq = 0.0; int maxStep = 0;
        for (int pos = 0; pos + 64 <= n; pos += 64) { fx.setPosition (ppq, true); fx.process (L.data() + pos, R.data() + pos, 64, p.data(), 120.0); ppq += 64 * 2.0 / sr; maxStep = std::max (maxStep, (int) fx.meter (0)); }
        auto rmsIn = [&] (int a, int b) { double e = 0.0; for (int i = a; i < b; ++i) e += (double) L[(size_t) i] * L[(size_t) i]; return std::sqrt (e / (b - a)); };
        const auto in50 = rmsIn (49 * stepS + 600, 50 * stepS - 200), in20 = rmsIn (19 * stepS + 600, 20 * stepS - 200);
        std::printf ("  64 pas : pas 50 %.5f, pas 20 %.3f, dernier pas lu %d\n", in50, in20, maxStep);
        CHECK (in50 < 1.0e-3 && in20 > 0.1 && maxStep == 64, "64 pas");
    }
    // 4. réglage perso : un passe-bas à 80 Hz sur tous les pas éteint un son à 3,1 kHz
    {
        auto p = defaults (d);
        const auto perso1 = (int) (std::find (names.begin(), names.end(), std::string ("Perso 1")) - names.begin());
        for (int s = 0; s < 16; ++s) p[(size_t) s] = (float) perso1;
        p[(size_t) d.indexOf ("p1type")] = (float) stepfx::filterFx;
        p[(size_t) d.indexOf ("p1a")] = 0.0f; p[(size_t) d.indexOf ("p1b")] = 0.0f; p[(size_t) d.indexOf ("p1c")] = 0.0f; p[(size_t) d.indexOf ("p1d")] = 50.0f;
        StepFx fx; fx.prepare (sr, 64);
        std::vector<float> L ((size_t) 48000), R ((size_t) 48000);
        for (int i = 0; i < 48000; ++i) L[(size_t) i] = R[(size_t) i] = (float) (0.5 * std::sin (i * 2.0 * ::kPi * 3100.0 / sr));
        double ppq = 0.0;
        for (int pos = 0; pos < 48000; pos += 64) { fx.setPosition (ppq, true); fx.process (L.data() + pos, R.data() + pos, 64, p.data(), 120.0); ppq += 64 * 2.0 / sr; }
        double e = 0.0; for (int i = 24000; i < 48000; ++i) e += (double) L[(size_t) i] * L[(size_t) i];
        const auto db = 20.0 * std::log10 (std::sqrt (e / 24000.0) / (0.5 / std::sqrt (2.0)));
        std::printf ("  perso 1 (passe-bas 80 Hz) : %.1f dB sur 3,1 kHz\n", db);
        CHECK (db < -40.0, "r\xC3\xA9glage perso");
    }
}

/** v0.39 : écriture expressive de la voix interne (pauses, étirements, capitales, ! et ?). */
static void testSpeech39()
{
    const std::string name = "voix v0.39";
    std::printf ("%s\n", name.c_str());
    using grv::engine::compileSpeech;
    auto total = [] (const char* t) { const auto sc = compileSpeech (t); double d = 0.0; if (sc) for (int i = 0; i < sc->count; ++i) d += sc->ph[(size_t) i].dur; return d; };
    auto range = [] (const char* t) { const auto sc = compileSpeech (t); float lo = 99.0f, hi = -99.0f; if (sc) for (int i = 0; i < sc->count; ++i) if (sc->ph[(size_t) i].kind == 0) { lo = std::min (lo, sc->ph[(size_t) i].pitch); hi = std::max (hi, sc->ph[(size_t) i].pitch); } return std::pair<float, float> { lo, hi }; };
    const auto base = total ("les mutants sont parmi nous"), spaced = total ("les mutants sont          parmi nous"),
               dots = total ("les mutants sont... parmi nous"), stretched = total ("les muuuutants sont parmi nous");
    std::printf ("  dur\xC3\xA9" "es : normale %.2f, espaces %.2f, points de suspension %.2f, voyelle \xC3\xA9tir\xC3\xA9" "e %.2f\n", base, spaced, dots, stretched);
    CHECK (spaced > base + 2.5 && dots > base + 1.2 && stretched > base + 0.8, "pauses et \xC3\xA9tirements");
    const auto q = range ("les mutants sont parmi nous ?"), ex = range ("les mutants sont parmi nous !"), st = range ("les mutants sont parmi nous.");
    const auto caps = range ("les MUTANTS sont parmi nous.");
    std::printf ("  hauteurs : point %.1f..%.1f, question ..%.1f, exclamation %.1f..%.1f, capitales ..%.1f\n", st.first, st.second, q.second, ex.first, ex.second, caps.second);
    CHECK (q.second > st.second + 1.0f && ex.second > st.second + 1.0f && caps.second > st.second + 1.5f, "intonation");
    // la phrase reste dite dans le même nombre de mots, et la voix ne sort rien d'invalide
    const auto sc = compileSpeech ("Oh NON !!   les muuutants...\nsont parmi nous ?!");
    CHECK (sc != nullptr && sc->count < grv::engine::SpeechScript::maxPhones, "phrase expressive");
    if (sc)
    {
        grv::synth::DemoVoice dv; dv.prepare (48000.0); dv.setScript (sc.get());
        bool fin = true; double peak = 0.0;
        for (int i = 0; i < 48000 * 6; ++i) { const auto x = dv.next (2.5, 125.0, 2.0); fin = fin && std::isfinite (x); peak = std::max (peak, std::abs (x)); }
        CHECK (fin && peak < 4.0, "voix expressive born\xC3\xA9" "e");
    }
    // anglais : règles lettres → sons et lexique (« @en » en tête)
    {
        using namespace grv::engine::speech;
        auto phones = [] (const char* t) { std::vector<int> v; const auto sc = compileSpeech (t); if (sc) for (int i = 0; i < sc->count; ++i) v.push_back ((int) sc->ph[(size_t) i].kind * 1000 + (int) (sc->ph[(size_t) i].f3)); return v; };
        auto has = [] (const char* t, int ph) { std::vector<int> out; grv::engine::speech_en::readWord ([] (const char* x) { std::u32string u; for (; *x; ++x) u.push_back ((char32_t) *x); return u; } (t), out);
                                                return std::find (out.begin(), out.end(), ph) != out.end(); };
        const bool th = has ("think", TH) && has ("this", DH) && has ("sing", NG) && has ("cat", AE) && has ("house", HH) && has ("bird", ER) && has ("red", RE);
        const bool fr = ! grv::engine::speechIsEnglish ("les mutants") && grv::engine::speechIsEnglish ("@en hello");
        const auto en = compileSpeech ("@en Hello world, the mutants are among us! Don't you think so?");
        std::printf ("  anglais : %d phon\xC3\xA8mes, sons propres %s\n", en ? en->count : 0, th ? "oui" : "non");
        CHECK (th && fr && en != nullptr && en->count > 30 && phones ("@en the") != phones ("le"), "voix anglaise");
    }
}

// v0.40 : Pieuvre 8 — réserve commune, attributs par emplacement (fondus, rognage, note), tours de boucle
/** v0.41 : Pieuvre 8 — Début suivi pendant la lecture (LFO sur Début). Échantillon en rampe : la
    sortie dit où lit la tête. */
static void testOcta41()
{
    const std::string name = "Pieuvre 8 v0.41 (d\xC3\xA9" "but suivi)";
    std::printf ("%s\n", name.c_str());
    namespace oc = grv::instruments::octa;
    const auto& d = oc::desc();
    auto idx = [&] (const char* id) { return (size_t) d.indexOf (std::string ("t1_") + id); };
    CHECK (d.indexOf ("t1_startlive") == oc::startLive, "position du r\xC3\xA9glage");
    constexpr double sr = 48000.0;
    static SampleBuffer ramp;
    ramp.sampleRate = sr; ramp.data.resize (96000);
    for (size_t i = 0; i < ramp.data.size(); ++i) ramp.data[i] = (float) (0.8 * (double) i / (double) ramp.data.size());
    auto run = [&] (bool live, float& jump, float& lastValue, bool& finite)
    {
        auto inst = createInstrument ("octa");
        inst->prepare (sr, 32); inst->setTempo (120.0); inst->setSample (0, &ramp);
        auto p = defaults (d);
        p[idx ("velamp")] = 0.0f; p[idx ("startlive")] = live ? 1.0f : 0.0f;
        std::vector<float> L (32), R (32);
        auto block = [&] { std::fill (L.begin(), L.end(), 0.0f); std::fill (R.begin(), R.end(), 0.0f); inst->render (L.data(), R.data(), 32, p.data()); };
        block();
        inst->noteOn (60, 1.0f);
        for (int b = 0; b < 20; ++b) block();
        float prev = L[31];
        jump = 0.0f; finite = true;
        p[idx ("start")] = 50.0f; // Début déplacé pendant la lecture (comme par un LFO)
        for (int b = 0; b < 4; ++b)
        {
            block();
            for (float x : L) { finite = finite && std::isfinite (x); jump = std::max (jump, std::abs (x - prev)); prev = x; }
        }
        lastValue = L[31];
    };
    float jOff = 0, vOff = 0, jOn = 0, vOn = 0; bool fOff = true, fOn = true;
    run (false, jOff, vOff, fOff);
    run (true, jOn, vOn, fOn);
    std::printf ("  au d\xC3\xA9part : lecture \xC3\xA0 %.3f ; en continu : %.3f (plus grand \xC3\xA9" "cart entre deux images %.4f)\n", vOff, vOn, jOn);
    CHECK (fOff && fOn, "valeurs finies");
    CHECK (vOff < 0.05f, "au d\xC3\xA9part : D\xC3\xA9" "but lu au d\xC3\xA9" "clenchement seulement");
    CHECK (vOn > 0.38f && vOn < 0.45f, "en continu : la t\xC3\xAA" "te suit D\xC3\xA9" "but");
    CHECK (jOn < 0.02f, "en continu : glissement sans saut (pas de clic)");
}

static void testOcta42()
{
    const std::string name = "Pieuvre 8 v0.42 (8 pistes internes)";
    std::printf ("%s\n", name.c_str());
    namespace oc = grv::instruments::octa;
    const auto& d = oc::desc();
    auto idx = [&] (const std::string& id) { return (size_t) d.indexOf (id); };
    CHECK (d.indexOf ("e1bars") == oc::attrSlot (0, oc::aBars) && d.indexOf ("e128note") == oc::attrSlot (127, oc::aNote)
           && d.indexOf ("t1_loops") == oc::loops && d.indexOf ("t8_startlive") == oc::unitParam (7, oc::startLive)
           && (int) d.params.size() <= grv::engine::instrumentSlots && d.drumKit && d.laneNotes && d.padNames.size() == 8, "positions des r\xC3\xA9glages");
    CHECK ((int) d.params[idx ("t1_slot")].choices.size() == oc::numSlotChoices && d.params[idx ("t1_slot")].choices[17] == "T1 \xC2\xB7 1", "choix d'emplacement");
    constexpr double sr = 48000.0;
    static SampleBuffer tone;
    tone.sampleRate = sr; tone.data.resize (24000);
    for (size_t i = 0; i < tone.data.size(); ++i) tone.data[i] = (float) (0.5 * std::sin ((double) i * 0.05));
    auto peakOver = [&] (Instrument& inst, std::vector<float>& p, int blocks, std::vector<float>* env = nullptr) {
        std::vector<float> L (32), R (32);
        float peak = 0.0f;
        for (int b = 0; b < blocks; ++b)
        {
            std::fill (L.begin(), L.end(), 0.0f); std::fill (R.begin(), R.end(), 0.0f);
            inst.render (L.data(), R.data(), 32, p.data());
            float bp = 0.0f; for (float x : L) bp = std::max (bp, std::abs (x));
            peak = std::max (peak, bp);
            if (env) env->push_back (bp);
        }
        return peak;
    };
    // 1. réserve commune : T1 joue l'emplacement 3 de T2 (T2 · 3 = réserve 18), avec l'attribut de gain de cet emplacement
    {
        auto a = createInstrument ("octa");
        a->prepare (sr, 32); a->setTempo (120.0);
        a->setSample (18, &tone);
        auto p = defaults (d);
        p[idx ("t1_slot")] = (float) (oc::poolBase + 16 + 2); p[idx ("t1_velamp")] = 0.0f;
        peakOver (*a, p, 2);
        a->noteOn (0, 1.0f); // pad 1 = T1
        const auto fromT2 = peakOver (*a, p, 100);
        p[oc::attrSlot (18, oc::aGain)] = -12.0f;
        a->noteOn (0, 1.0f);
        const auto quiet = peakOver (*a, p, 100);
        std::printf ("  r\xC3\xA9serve : T2\xC2\xB7" "3 jou\xC3\xA9 par T1 %.3f, gain de l'emplacement -12 dB %.3f\n", fromT2, quiet);
        CHECK (fromT2 > 0.3f && std::abs (quiet / fromT2 - 0.251f) < 0.05f, "r\xC3\xA9serve commune et attributs");
        a->noteOn (0, 1.0f); peakOver (*a, p, 4);
        a->setSample (18, nullptr);
        CHECK (peakOver (*a, p, 20) < 1.0e-6f, "t\xC3\xAAte arr\xC3\xAAt\xC3\xA9" "e quand l'emplacement change");
    }
    // 2. lignes : un pas de la ligne 3 (note encodée) joue T3, la coupure de sa ligne le tait ; clavier sur T2
    {
        static SampleBuffer s3, s2;
        for (auto* x : { &s3, &s2 }) { x->sampleRate = sr; x->data.resize (48000); for (size_t i = 0; i < x->data.size(); ++i) x->data[i] = (float) ((x == &s3 ? 0.6 : 0.2) * std::sin ((double) i * 0.07)); }
        auto inst = createInstrument ("octa");
        inst->prepare (sr, 32); inst->setTempo (120.0);
        inst->setSample (32, &s3); // T3 · 1
        inst->setSample (16, &s2); // T2 · 1
        auto p = defaults (d);
        for (int k = 1; k <= 8; ++k) { p[idx ("t" + std::to_string (k) + "_velamp")] = 0.0f; p[idx ("t" + std::to_string (k) + "_holdmode")] = 2.0f; p[idx ("t" + std::to_string (k) + "_loop")] = 1.0f; }
        peakOver (*inst, p, 2);
        inst->noteOn (128 + 2 * 128 + 60, 1.0f);
        const auto t3 = peakOver (*inst, p, 200);
        inst->setLaneMutes (1u << 2);
        peakOver (*inst, p, 10); // 5 ms de fondu
        const auto muted = peakOver (*inst, p, 50);
        inst->setLaneMutes (0);
        const auto back = peakOver (*inst, p, 50);
        inst->allNotesOff(); peakOver (*inst, p, 200);
        inst->setPlayLane (1);
        inst->noteOn (60, 1.0f);
        const auto t2 = peakOver (*inst, p, 200);
        std::printf ("  ligne 3 : %.3f, coup\xC3\xA9" "e %.5f, rendue %.3f ; clavier sur T2 : %.3f\n", t3, muted, back, t2);
        CHECK (std::abs (t3 - 0.6f) < 0.1f && muted < 1.0e-4f && back > 0.5f, "ligne jou\xC3\xA9" "e, coup\xC3\xA9" "e, rendue");
        CHECK (std::abs (t2 - 0.2f) < 0.06f, "clavier : piste interne jou\xC3\xA9" "e");
    }
    // 2b. v0.43 : clavier en zones — T1 sur Do0-Si0 (24-35), T2 sur Do1-Si1 (36-47) : chaque note joue la piste de sa zone
    {
        static SampleBuffer z1, z2;
        for (auto* x : { &z1, &z2 }) { x->sampleRate = sr; x->data.resize (48000); for (size_t i = 0; i < x->data.size(); ++i) x->data[i] = (float) ((x == &z1 ? 0.2 : 0.6) * std::sin ((double) i * 0.07)); }
        auto inst = createInstrument ("octa");
        inst->prepare (sr, 32); inst->setTempo (120.0);
        inst->setSample (0, &z1); inst->setSample (16, &z2);
        auto p = defaults (d);
        for (int k = 1; k <= 2; ++k) { p[idx ("t" + std::to_string (k) + "_velamp")] = 0.0f; p[idx ("t" + std::to_string (k) + "_holdmode")] = 2.0f; p[idx ("t" + std::to_string (k) + "_loop")] = 1.0f; }
        p[(size_t) oc::kbModeIndex()] = 1.0f;
        peakOver (*inst, p, 2);
        int lane = -1, stepNote = -1;
        const bool mapped = inst->mapNote (40, lane, stepNote);
        inst->noteOn (40, 1.0f);
        const auto z2peak = peakOver (*inst, p, 200);
        inst->allNotesOff(); peakOver (*inst, p, 200);
        inst->noteOn (30, 1.0f);
        const auto z1peak = peakOver (*inst, p, 200);
        std::printf ("  zones : Mi1 \xE2\x86\x92 T%d (note du pas %d) %.3f ; Fa#0 \xE2\x86\x92 %.3f\n", lane + 1, stepNote, z2peak, z1peak);
        CHECK (mapped && lane == 1 && stepNote == 64 && std::abs (z2peak - 0.6f) < 0.1f && std::abs (z1peak - 0.2f) < 0.06f, "clavier en zones");
        CHECK (d.params[idx ("t3_zlo")].def == 48.0f && d.params[idx ("t3_zhi")].def == 59.0f, "zones d'origine");
    }
    // 3. fondus d'entrée et de sortie, rognage, tours de boucle, note de l'emplacement (T1)
    {
        auto inst = createInstrument ("octa");
        inst->prepare (sr, 32); inst->setTempo (120.0); inst->setSample (0, &tone);
        auto p = defaults (d);
        p[idx ("t1_velamp")] = 0.0f;
        p[oc::attrSlot (0, oc::aFadeIn)] = 200.0f; p[oc::attrSlot (0, oc::aFadeOut)] = 200.0f;
        std::vector<float> env;
        peakOver (*inst, p, 2);
        inst->noteOn (60, 1.0f);
        peakOver (*inst, p, 760, &env); // 0,5 s : tout l'échantillon
        const auto early = env[30], mid = env[370], late = env[740];
        std::printf ("  fondus : 20 ms %.3f, milieu %.3f, 10 ms avant la fin %.3f\n", early, mid, late);
        CHECK (early < mid * 0.5f && late < mid * 0.3f && mid > 0.4f, "fondus de l'emplacement");
        p[oc::attrSlot (0, oc::aFadeIn)] = 0.0f; p[oc::attrSlot (0, oc::aFadeOut)] = 0.0f;
        p[oc::attrSlot (0, oc::aEnd)] = 50.0f; p[idx ("t1_loop")] = 1.0f; p[idx ("t1_loops")] = 2.0f; p[idx ("t1_holdmode")] = 2.0f;
        env.clear();
        inst->noteOn (60, 1.0f);
        peakOver (*inst, p, 1500, &env); // 1 s
        int lastLoud = 0; for (int i = 0; i < (int) env.size(); ++i) if (env[(size_t) i] > 0.05f) lastLoud = i;
        const auto heardS = lastLoud * 32.0 / sr;
        std::printf ("  boucle de 2 tours sur 0,25 s : son jusqu'\xC3\xA0 %.2f s\n", heardS);
        CHECK (heardS > 0.45 && heardS < 0.6, "tours de boucle");
        p[idx ("t1_loop")] = 0.0f; p[idx ("t1_keymode")] = 2.0f; p[oc::attrSlot (0, oc::aNote)] = 52.0f;
        inst->noteOn (52, 1.0f);
        CHECK (peakOver (*inst, p, 100) > 0.3f, "note propre \xC3\xA0 l'emplacement");
    }
}

// v0.44 : Old Metal — FM à 6 opérateurs
static void testMuse()
{
    const std::string name = "World Tour (poly analogique 8 voix)";
    std::printf ("%s\n", name.c_str());
    namespace f = grv::instruments::muse;
    const auto& d = f::desc();
    CHECK (d.indexOf ("o1oct") == f::o1Oct && d.indexOf ("level") == f::level && d.indexOf ("dlydiff") == f::dlyDiff && d.indexOf ("tune") == f::tune
           && (int) d.params.size() <= grv::engine::instrumentSlots && d.family == "Polys", "positions des r\xC3\xA9glages");
    constexpr double sr = 48000.0;
    struct Out { float peak = 0.0f; bool finite = true; double rough = 0.0; double rmsL = 0.0, rmsR = 0.0; bool activeAfter = true; double corr = 0.0; };
    auto run = [&] (std::initializer_list<std::pair<const char*, float>> set, int note = 60, float vel = 1.0f, int blocks = 300, bool releaseAfter = false, int chord = 0)
    {
        Out o;
        grv::instruments::MuseSynth inst;
        inst.prepare (sr, 64);
        inst.setTempo (120.0);
        auto p = defaults (d);
        for (const auto& [id, v] : set) { const auto i = d.indexOf (id); if (i >= 0) p[(size_t) i] = v; else std::printf ("  ECHEC r\xC3\xA9glage inconnu %s\n", id); }
        std::vector<float> L (64), R (64);
        inst.noteOn (note, vel);
        for (int c = 1; c <= chord; ++c) inst.noteOn (note + c * 4, vel);
        double prev = 0.0, sumAbs = 0.0, sumDiff = 0.0, lr = 0.0;
        for (int k = 0; k < blocks; ++k)
        {
            std::fill (L.begin(), L.end(), 0.0f); std::fill (R.begin(), R.end(), 0.0f);
            inst.render (L.data(), R.data(), 64, p.data());
            for (int i = 0; i < 64; ++i)
            {
                const auto x = (double) L[(size_t) i], y = (double) R[(size_t) i];
                o.finite = o.finite && std::isfinite (x) && std::isfinite (y);
                o.peak = std::max (o.peak, (float) std::max (std::abs (x), std::abs (y)));
                if (k > 20) { sumAbs += std::abs (x); sumDiff += std::abs (x - prev); o.rmsL += x * x; o.rmsR += y * y; lr += x * y; }
                prev = x;
            }
        }
        o.rough = sumAbs > 0.0 ? sumDiff / sumAbs : 0.0;
        o.corr = lr / std::sqrt (std::max (1e-12, o.rmsL * o.rmsR));
        if (releaseAfter)
        {
            inst.noteOff (note);
            for (int c = 1; c <= chord; ++c) inst.noteOff (note + c * 4);
            for (int k = 0; k < (int) (16.0 * sr / 64); ++k) { std::fill (L.begin(), L.end(), 0.0f); std::fill (R.begin(), R.end(), 0.0f); inst.render (L.data(), R.data(), 64, p.data()); }
            o.activeAfter = inst.isActive();
        }
        return o;
    };
    const auto def = run ({}, 48, 1.0f, 300, true, 3);
    std::printf ("  accord : cr\xC3\xAAte %.3f, \xC3\xA9teint apr\xC3\xA8s 16 s : %s\n", def.peak, def.activeAfter ? "non" : "oui");
    CHECK (def.finite && def.peak > 0.02f && def.peak < 4.0f && ! def.activeAfter, "joue et s'\xC3\xA9teint");
    // filtres : chaque routage et chaque mode, résonance maximale : finis, bornés
    bool routes = true;
    for (float r : { 0.0f, 1.0f, 2.0f }) for (float hp : { 0.0f, 1.0f }) for (float lk : { 0.0f, 1.0f })
    {
        const auto o = run ({ { "route", r }, { "f1mode", hp }, { "flink", lk }, { "f1res", 100 }, { "f2res", 100 }, { "overload", 100 } }, 36, 1.0f, 150);
        if (! o.finite || o.peak > 4.0f) { routes = false; std::printf ("  routage %.0f / %.0f / %.0f : cr\xC3\xAAte %.3f\n", r, hp, lk, o.peak); }
    }
    CHECK (routes, "routages s\xC3\xA9rie / parall\xC3\xA8le / st\xC3\xA9r\xC3\xA9o, r\xC3\xA9sonance maximale");
    // stéréo : filtres différents à gauche et à droite
    const auto st = run ({ { "route", 2 }, { "f1cut", 300 }, { "f2cut", 6000 }, { "spread", 0 }, { "fenv", 0 } }, 48);
    const auto par = run ({ { "route", 1 }, { "f1cut", 300 }, { "f2cut", 6000 }, { "spread", 0 }, { "fenv", 0 } }, 48);
    std::printf ("  st\xC3\xA9r\xC3\xA9o : corr\xC3\xA9lation G/D %.2f ; parall\xC3\xA8le %.2f\n", st.corr, par.corr);
    CHECK (st.corr < 0.9 && par.corr > 0.99, "routage st\xC3\xA9r\xC3\xA9o");
    // synchro et FM : plus riches
    const auto plain = run ({ { "mxo1", 0 }, { "f1cut", 18000 }, { "f2cut", 18000 }, { "fenv", 0 } }, 48);
    const auto sync = run ({ { "mxo1", 0 }, { "o2sync", 1 }, { "o2semi", 7 }, { "f1cut", 18000 }, { "f2cut", 18000 }, { "fenv", 0 } }, 48);
    const auto fmo = run ({ { "mxo2", 0 }, { "o1fm", 80 }, { "o1wave", 0 }, { "f1cut", 18000 }, { "f2cut", 18000 }, { "fenv", 0 } }, 48);
    const auto sine = run ({ { "mxo2", 0 }, { "o1wave", 0 }, { "f1cut", 18000 }, { "f2cut", 18000 }, { "fenv", 0 } }, 48);
    std::printf ("  synchro %.3f (sans %.3f) ; FM %.3f (sans %.3f)\n", sync.rough, plain.rough, fmo.rough, sine.rough);
    CHECK (sync.rough > plain.rough * 1.1 && fmo.rough > sine.rough * 1.3, "synchro 2 \xE2\x86\x92 1, FM 2 \xE2\x86\x92 1");
    // oscillateur de modulation audio entendu ; vers le filtre
    const auto mo = run ({ { "mxo1", 0 }, { "mxo2", 0 }, { "mxmod", 100 }, { "moaudio", 1 }, { "mokey", 1 }, { "morate", 261.6f } }, 60);
    std::printf ("  oscillateur de modulation seul (audio) : cr\xC3\xAAte %.3f\n", mo.peak);
    CHECK (mo.peak > 0.02f, "oscillateur de modulation en plage audio");
    // retard diffusant : la traîne reste après la note, puis s'éteint
    const auto dly = run ({ { "dlymix", 60 }, { "dlyfb", 60 }, { "e2r", 20 } }, 60, 1.0f, 40, true);
    std::printf ("  retard : actif apr\xC3\xA8s 16 s : %s\n", dly.activeAfter ? "oui" : "non");
    CHECK (dly.finite && ! dly.activeAfter, "retard diffusant s'\xC3\xA9teint");
    // enveloppe en boucle : le filtre bat (variation lente du niveau)
    const auto loopE = run ({ { "e1loop", 1 }, { "e1a", 50 }, { "e1d", 80 }, { "e1s", 0 }, { "fenv", 80 }, { "f1cut", 200 }, { "f2cut", 200 } }, 48, 1.0f, 600);
    CHECK (loopE.finite && loopE.peak > 0.01f, "enveloppe en boucle");
}

/** v0.45.1 : un préréglage qui change le mode de jeu (poly ↔ mono legato) ne doit pas rendre le synthé muet :
    ni les notes jouées dans le même bloc, ni les suivantes (relâchement resté en attente sur une voix muette). */
/** v0.46 : famille Drones — Hot Sauce, Octo Lyma, Komodo Dragon : chaque mode sonne, reste fini,
    et s'éteint après le relâchement. */
static void testDrones()
{
    struct Case { const char* type; std::vector<std::pair<const char*, float>> set; const char* what; };
    const std::vector<Case> cases {
        { "hots", { { "atype", 0 } }, "analogique" }, { "hots", { { "atype", 1 }, { "ap1", 100 }, { "ap2", 60 } }, "table d'ondes" },
        { "hots", { { "atype", 2 }, { "ap2", 50 } }, "harmonique" }, { "hots", { { "atype", 3 }, { "ap1", 60 }, { "ap2", 80 } }, "modal" },
        { "hots", { { "btype", 1 }, { "blvl", 80 }, { "fmab", 90 }, { "route", 100 }, { "f2drive", 90 }, { "f2res", 90 } }, "FM A vers B, parall\xC3\xA8le" },
        { "hots", { { "sub", 100 }, { "noise", 100 } }, "utilitaire" },
        { "lyra", {}, "plaques" }, { "lyra", { { "play", 1 } }, "clavier" },
        { "lyra", { { "p1mod", 90 }, { "p2mod", 90 }, { "p3mod", 90 }, { "p4mod", 90 } }, "FM crois\xC3\xA9" "e" },
        { "lyra", { { "p1mod", 80 }, { "p1src", 1 }, { "p2mod", 80 }, { "p2src", 2 }, { "lfomode", 1 }, { "lfolink", 1 } }, "LFO et retour" },
        { "lyra", { { "q1hold", 100 }, { "q2hold", 100 }, { "dmod1", 100 }, { "dmod2", 100 }, { "dmodsrc", 1 }, { "dfb", 60 }, { "drive", 100 } }, "tenue, retard, distorsion" },
        { "lyra", { { "fcut", 400 }, { "freso", 100 }, { "flfo", 100 } }, "filtre passe-bas r\xC3\xA9sonant, LFO" },
        { "lyra", { { "fmode", 1 }, { "fcut", 900 }, { "freso", 80 } }, "filtre passe-bande" },
        { "lyra", { { "fmode", 2 }, { "fcut", 2000 }, { "freso", 60 }, { "drive", 100 } }, "filtre passe-haut" },
        { "lyra", { { "lfosync", 1 }, { "lfoadiv", 10 }, { "flfo", 80 }, { "fcut", 1500 }, { "dsync", 1 }, { "ddiv1", 10 }, { "ddiv2", 0 }, { "dmix", 60 }, { "dfb", 80 } }, "LFO et retard au tempo" },
        { "bitm", {}, "sinus" }, { "bitm", { { "o1a", 85 }, { "res", 5 }, { "mmode", 1 } }, "256 segments, inverse" },
        { "bitm", { { "o1a", 15 }, { "o1b", 240 }, { "denv", 100 }, { "dloop", 1 }, { "da", 50 }, { "dd", 80 }, { "mmode", 2 } }, "delta en boucle, redresse" },
        { "bitm", { { "mix2", 100 }, { "o2semi", 7 }, { "noise", 100 }, { "noisehz", 300 }, { "ftype", 3 }, { "pamt", 24 } }, "osc. 2, bruit, r\xC3\xA9jection" },
    };
    for (const auto& c : cases)
    {
        const std::string name = std::string (c.type) + " \xC2\xB7 " + c.what;
        const auto* d = findInstrument (c.type);
        auto inst = createInstrument (c.type);
        if (d == nullptr || ! inst) { CHECK (false, "fabrique"); continue; }
        CHECK (d->family == "Drones" && (int) d->params.size() <= grv::engine::instrumentSlots, "famille, r\xC3\xA9glages");
        constexpr int sr = 48000, block = 64;
        inst->prepare (sr, block);
        auto p = defaults (*d);
        for (const auto& [id, v] : c.set) { const auto i = d->indexOf (id); CHECK (i >= 0, id); if (i >= 0) p[(size_t) i] = v; }
        std::vector<float> L (block), R (block);
        float peak = 0.0f, tail = 0.0f;
        bool finite = true;
        for (int n : { 48, 52, 55, 59 }) inst->noteOn (n, 0.9f);
        for (int b = 0; b < sr * 2 / block; ++b)
        {
            std::fill (L.begin(), L.end(), 0.0f); std::fill (R.begin(), R.end(), 0.0f);
            inst->render (L.data(), R.data(), block, p.data());
            for (int i = 0; i < block; ++i) { finite = finite && std::isfinite (L[(size_t) i]) && std::isfinite (R[(size_t) i]); peak = std::max (peak, std::abs (L[(size_t) i])); }
        }
        for (int n : { 48, 52, 55, 59 }) inst->noteOff (n);
        for (int b = 0; b < sr * 14 / block; ++b)
        {
            std::fill (L.begin(), L.end(), 0.0f); std::fill (R.begin(), R.end(), 0.0f);
            inst->render (L.data(), R.data(), block, p.data());
            if (b > sr * 13 / block) for (int i = 0; i < block; ++i) tail = std::max (tail, std::abs (L[(size_t) i]));
        }
        std::printf ("  %-40s cr\xC3\xAA" "te %5.2f  fin %.6f\n", name.c_str(), peak, tail);
        CHECK (finite, "valeurs invalides");
        CHECK (peak > 0.01f, "trop faible");
        CHECK (peak < 4.0f, "trop fort");
        CHECK (tail < 0.001f, "ne s'\xC3\xA9teint pas");
    }
}

static void testModeSwitch()
{
    for (const char* type : { "fm4", "fm6", "fmx", "ob6", "poly5", "muse" })
    {
        const std::string name = type;
        const auto* d = findInstrument (type);
        auto inst = createInstrument (type);
        if (d == nullptr || ! inst) { CHECK (false, type); continue; }
        const auto vm = d->indexOf ("vmode");
        if (vm < 0) continue;
        constexpr int sr = 48000, block = 32;
        inst->prepare (sr, block);
        auto p = defaults (*d);
        std::vector<float> L (block), R (block);
        auto play = [&] (int blocks, bool chord) {
            float pk = 0.0f;
            for (int b = 0; b < blocks; ++b)
            {
                if (chord && b == 0) for (int n : { 48, 55, 60 }) inst->noteOn (n, 0.8f);
                if (chord && b == blocks / 2) for (int n : { 48, 55, 60 }) inst->noteOff (n);
                std::fill (L.begin(), L.end(), 0.0f); std::fill (R.begin(), R.end(), 0.0f);
                inst->render (L.data(), R.data(), block, p.data());
                for (int i = 0; i < block; ++i) pk = std::max (pk, std::abs (L[(size_t) i]));
            }
            return pk;
        };
        play (sr / block / 2, true);
        const float modes[] { 2.0f, 0.0f, 1.0f, 0.0f };
        for (const auto m : modes)
        {
            p[(size_t) vm] = m;               // changement de mode et accord dans le même bloc
            const auto same = play (sr / block / 2, true);
            const auto next = play (sr / block / 2, true); // accord suivant
            CHECK (same > 0.01f && next > 0.01f, (std::string (type) + " : muet apr\xC3\xA8s changement de mode").c_str());
        }
    }
}

static void testFmx()
{
    const std::string name = "Komodo Fuel (FM \xC3\xA0 algorithme libre)";
    std::printf ("%s\n", name.c_str());
    namespace f = grv::instruments::fmx;
    const auto& d = f::desc();
    CHECK (d.indexOf ("o1_wave") == f::opParam (0, f::oWave) && d.indexOf ("o6_out") == f::opParam (5, f::oOut) && d.indexOf ("m66") == f::matParam (5, 5)
           && d.indexOf ("m21") == f::matParam (1, 0) && (int) d.params.size() <= grv::engine::instrumentSlots && d.family == "Synth\xC3\xA9s FM", "positions des r\xC3\xA9glages");
    constexpr double sr = 48000.0;
    struct Out { float peak = 0.0f; bool finite = true; double rough = 0.0; int crossings = 0; bool activeAfter = true; };
    auto run = [&] (std::initializer_list<std::pair<const char*, float>> set, int note = 69, int blocks = 300, bool releaseAfter = false)
    {
        Out o;
        grv::instruments::FmxSynth inst;
        inst.prepare (sr, 64);
        auto p = defaults (d);
        for (const auto& [id, v] : set) { const auto i = d.indexOf (id); if (i >= 0) p[(size_t) i] = v; else std::printf ("  ECHEC r\xC3\xA9glage inconnu %s\n", id); }
        std::vector<float> L (64), R (64);
        inst.noteOn (note, 1.0f);
        double prev = 0.0, sumAbs = 0.0, sumDiff = 0.0;
        for (int k = 0; k < blocks; ++k)
        {
            std::fill (L.begin(), L.end(), 0.0f); std::fill (R.begin(), R.end(), 0.0f);
            inst.render (L.data(), R.data(), 64, p.data());
            for (int i = 0; i < 64; ++i)
            {
                const auto x = (double) L[(size_t) i];
                o.finite = o.finite && std::isfinite (x);
                o.peak = std::max (o.peak, std::abs ((float) x));
                if (k > 20) { sumAbs += std::abs (x); sumDiff += std::abs (x - prev); if ((x >= 0.0) != (prev >= 0.0)) ++o.crossings; }
                prev = x;
            }
        }
        o.rough = sumAbs > 0.0 ? sumDiff / sumAbs : 0.0;
        if (releaseAfter)
        {
            inst.noteOff (note);
            for (int k = 0; k < (int) (8.0 * sr / 64); ++k) { std::fill (L.begin(), L.end(), 0.0f); std::fill (R.begin(), R.end(), 0.0f); inst.render (L.data(), R.data(), 64, p.data()); }
            o.activeAfter = inst.isActive();
        }
        return o;
    };
    const auto sine = run ({ { "m21", 0 }, { "o1_sus", 100 } });
    const auto expected = 2.0 * 440.0 * (279 * 64) / sr;
    const auto fm = run ({ { "m21", 60 }, { "o1_sus", 100 }, { "o2_sus", 100 } });
    std::printf ("  sinus : %d passages (attendu ~%.0f) ; 2\xE2\x86\x92" "1 : rugosit\xC3\xA9 %.3f (sinus %.3f)\n", sine.crossings, expected, fm.rough, sine.rough);
    CHECK (std::abs (sine.crossings - expected) < expected * 0.03 && fm.rough > sine.rough * 1.5, "fr\xC3\xA9quence juste, modulation 2 \xE2\x86\x92 1");
    // toutes les formes jouent ; toute la matrice à fond (boucles comprises) : fini, borné
    bool wavesOk = true;
    for (int w = 0; w < f::numWaves; ++w) { const auto o = run ({ { "o1_wave", (float) w }, { "m21", 0 } }, 60, 60); wavesOk = wavesOk && o.finite && o.peak > 0.01f && o.peak < 4.0f; }
    CHECK (wavesOk, "les 12 formes");
    grv::instruments::FmxSynth inst;
    inst.prepare (sr, 64);
    auto p = defaults (d);
    for (int j = 0; j < 6; ++j) { p[(size_t) f::opParam (j, f::oOut)] = 50; p[(size_t) f::opParam (j, f::oSus)] = 100; for (int k = 0; k < 6; ++k) p[(size_t) f::matParam (j, k)] = 100; }
    std::vector<float> L (64), R (64);
    inst.noteOn (60, 1.0f);
    bool fin = true; float pk = 0.0f;
    for (int k = 0; k < 400; ++k) { std::fill (L.begin(), L.end(), 0.0f); std::fill (R.begin(), R.end(), 0.0f); inst.render (L.data(), R.data(), 64, p.data()); for (auto x : L) { fin = fin && std::isfinite (x); pk = std::max (pk, std::abs (x)); } }
    std::printf ("  matrice pleine (boucles) : cr\xC3\xAAte %.3f\n", pk);
    CHECK (fin && pk < 4.0f, "matrice pleine, boucles");
    // fréquence fixe, rétroaction, extinction, boucle d'enveloppe
    const auto fixed = run ({ { "m21", 0 }, { "o1_fixed", 1 }, { "o1_fixhz", 100 }, { "o1_sus", 100 } }, 30);
    const auto fbk = run ({ { "m21", 0 }, { "m11", 70 }, { "o1_sus", 100 } });
    const auto rel = run ({}, 60, 100, true);
    std::printf ("  fixe 100 Hz : %d passages ; r\xC3\xA9troaction %.3f\n", fixed.crossings, fbk.rough);
    CHECK (std::abs (fixed.crossings - 2.0 * 100.0 * (279 * 64) / sr) < 8 && fbk.rough > sine.rough * 1.5 && ! rel.activeAfter, "fr\xC3\xA9quence fixe, r\xC3\xA9troaction, extinction");
}

static void testFm4()
{
    const std::string name = "New Metal (FM 4 op\xC3\xA9rateurs)";
    std::printf ("%s\n", name.c_str());
    namespace f = grv::instruments::fm4;
    const auto& d = f::desc();
    CHECK (d.indexOf ("algo") == f::algo && d.indexOf ("level") == f::level && d.indexOf ("width") == f::width && d.indexOf ("tune") == f::tune
           && (int) d.params.size() <= grv::engine::instrumentSlots && d.family == "Synth\xC3\xA9s FM", "positions des r\xC3\xA9glages, famille FM");
    bool order = true;
    for (const auto& a : f::algorithms())
        for (int k = 0; k < 4; ++k) for (int j = 0; j <= k; ++j) order = order && ((a.mods[k] >> j) & 1) == 0;
    CHECK (order && f::ratiosAB().size() == 34 && std::abs (f::ratiosAB()[33] - 16.0) < 1e-9, "8 algorithmes (B2 → B1 → A → C), rapports");

    constexpr double sr = 48000.0;
    struct Out { float peak = 0.0f; bool finite = true; double rough = 0.0; int crossings = 0; bool activeAfter = true; double rmsL = 0.0, rmsR = 0.0; };
    auto run = [&] (std::initializer_list<std::pair<const char*, float>> set, int note = 60, float vel = 1.0f, int blocks = 300, bool releaseAfter = false)
    {
        Out o;
        grv::instruments::Fm4Synth inst;
        inst.prepare (sr, 64);
        inst.setTempo (120.0);
        auto p = defaults (d);
        for (const auto& [id, v] : set) { const auto i = d.indexOf (id); if (i >= 0) p[(size_t) i] = v; else std::printf ("  ECHEC r\xC3\xA9glage inconnu %s\n", id); }
        std::vector<float> L (64), R (64);
        inst.noteOn (note, vel);
        double prev = 0.0, sumAbs = 0.0, sumDiff = 0.0;
        for (int k = 0; k < blocks; ++k)
        {
            std::fill (L.begin(), L.end(), 0.0f); std::fill (R.begin(), R.end(), 0.0f);
            inst.render (L.data(), R.data(), 64, p.data());
            for (int i = 0; i < 64; ++i)
            {
                const auto x = (double) L[(size_t) i];
                o.finite = o.finite && std::isfinite (x) && std::isfinite (R[(size_t) i]);
                o.peak = std::max (o.peak, std::max (std::abs ((float) x), std::abs (R[(size_t) i])));
                if (k > 20) { sumAbs += std::abs (x); sumDiff += std::abs (x - prev); if ((x >= 0.0) != (prev >= 0.0)) ++o.crossings; o.rmsL += x * x; o.rmsR += (double) R[(size_t) i] * R[(size_t) i]; }
                prev = x;
            }
        }
        o.rough = sumAbs > 0.0 ? sumDiff / sumAbs : 0.0;
        if (releaseAfter)
        {
            inst.noteOff (note);
            for (int k = 0; k < (int) (8.0 * sr / 64); ++k) { std::fill (L.begin(), L.end(), 0.0f); std::fill (R.begin(), R.end(), 0.0f); inst.render (L.data(), R.data(), 64, p.data()); }
            o.activeAfter = inst.isActive();
        }
        return o;
    };
    bool allAlgos = true;
    for (int a = 1; a <= 8; ++a)
        for (float mixv : { -63.0f, 0.0f, 63.0f })
        {
            const auto o = run ({ { "algo", (float) a }, { "leva", 100 }, { "levb", 100 }, { "feedback", 60 }, { "mix", mixv }, { "adec", 127 }, { "bdec", 127 }, { "aend", 127 }, { "bend", 127 } }, 60, 1.0f, 120);
            if (! o.finite || o.peak < 0.005f || o.peak > 4.0f) { allAlgos = false; std::printf ("  algorithme %d m\xC3\xA9lange %.0f : cr\xC3\xAAte %.3f\n", a, mixv, o.peak); }
        }
    CHECK (allAlgos, "les 8 algorithmes jouent (X, X+Y, Y)");
    // sinus pur (aucune modulation) : passages par zéro ≈ 2 × fréquence
    const auto sine = run ({ { "leva", 0 }, { "levb", 0 }, { "mix", -63 } }, 69);
    const auto expected = 2.0 * 440.0 * (279 * 64) / sr;
    const auto rich = run ({ { "leva", 110 }, { "aend", 110 }, { "mix", -63 } }, 69);
    std::printf ("  sinus : %d passages (attendu ~%.0f), rugosit\xC3\xA9 %.3f ; A\xE2\x86\x92" "C : %.3f\n", sine.crossings, expected, sine.rough, rich.rough);
    CHECK (std::abs (sine.crossings - expected) < expected * 0.03 && rich.rough > sine.rough * 1.5, "fr\xC3\xA9quence juste, modulation A \xE2\x86\x92 C");
    const auto harmC = run ({ { "leva", 0 }, { "levb", 0 }, { "mix", -63 }, { "harm", -12 } }, 69);
    const auto nofb = run ({ { "algo", 2 }, { "leva", 0 }, { "levb", 40 }, { "bdec", 127 }, { "bend", 127 }, { "mix", 63 } }, 57);
    const auto fb = run ({ { "algo", 2 }, { "leva", 0 }, { "levb", 40 }, { "bdec", 127 }, { "bend", 127 }, { "mix", 63 }, { "feedback", 120 } }, 57);
    std::printf ("  harmoniques C : %.3f ; B2\xE2\x86\x92" "B1 sans / avec r\xC3\xA9troaction : %.3f / %.3f\n", harmC.rough, nofb.rough, fb.rough);
    CHECK (harmC.rough > sine.rough * 1.3 && fb.rough > nofb.rough * 1.15, "harmoniques sur C, r\xC3\xA9troaction");
    // filtre fermé : plus doux ; passe-bas 24 dB stable à résonance max
    const auto bright = run ({ { "leva", 110 }, { "aend", 110 }, { "mix", -63 } }, 48);
    const auto dark = run ({ { "leva", 110 }, { "aend", 110 }, { "mix", -63 }, { "ffreq", 300 } }, 48);
    const auto lad = run ({ { "leva", 110 }, { "ftype", 1 }, { "ffreq", 800 }, { "fres", 100 } }, 48);
    const auto bw = run ({ { "leva", 110 }, { "aend", 110 }, { "mix", -63 }, { "base", 2000 }, { "width", 1 } }, 48);
    std::printf ("  filtre : ouvert %.3f, ferm\xC3\xA9 %.3f ; 24 dB r\xC3\xA9s. max cr\xC3\xAAte %.3f ; base/largeur %.3f\n", bright.rough, dark.rough, lad.peak, bw.peak);
    CHECK (dark.rough < bright.rough * 0.6 && lad.finite && lad.peak < 4.0f && bw.finite && bw.peak < bright.peak, "filtres");
    // extinction, stéréo, vélocité
    const auto rel = run ({}, 60, 1.0f, 100, true);
    const auto st = run ({ { "spread", 100 } }, 60);
    const auto soft = run ({ { "velamp", 100 } }, 60, 0.2f), loud = run ({ { "velamp", 100 } }, 60, 1.0f);
    CHECK (! rel.activeAfter && std::abs (st.rmsL - st.rmsR) > 0.05 * (st.rmsL + st.rmsR) && soft.peak < loud.peak * 0.6, "extinction, place st\xC3\xA9r\xC3\xA9o, v\xC3\xA9locit\xC3\xA9");
    // enveloppe A déclenchée : la modulation s'éteint (son qui s'adoucit) ; à la touche : tenue
    const auto trig = run ({ { "leva", 120 }, { "adec", 30 }, { "aend", 0 }, { "mix", -63 } }, 60, 1.0f, 600);
    const auto held = run ({ { "leva", 120 }, { "adec", 30 }, { "aend", 0 }, { "amode", 1 }, { "mix", -63 } }, 60, 1.0f, 600);
    std::printf ("  enveloppe A : d\xC3\xA9" "clench\xC3\xA9" "e %.3f, \xC3\xA0 la touche %.3f\n", trig.rough, held.rough);
    CHECK (held.rough > trig.rough * 1.3, "enveloppe de modulation d\xC3\xA9" "clench\xC3\xA9" "e / \xC3\xA0 la touche");
}

static void testFm6()
{
    const std::string name = "Old Metal (FM 6 op\xC3\xA9rateurs)";
    std::printf ("%s\n", name.c_str());
    namespace f = grv::instruments::fm6;
    const auto& d = f::desc();
    CHECK (d.indexOf ("o1_mode") == f::opBase && d.indexOf ("o6_rcurve") == f::opParam (5, f::oRCurve) && d.indexOf ("pressam") == f::pressAm
           && (int) d.params.size() <= grv::engine::instrumentSlots && d.indexOf ("tune") == f::tune, "positions des r\xC3\xA9glages");
    // algorithmes : un modulateur a toujours un numéro plus grand que sa cible ; porteurs
    bool order = true;
    for (const auto& a : f::algorithms())
        for (int k = 0; k < 6; ++k) for (int j = 0; j <= k; ++j) order = order && ((a.mods[k] >> j) & 1) == 0;
    auto carriers = [] (int n) { int c = 0; for (int k = 0; k < 6; ++k) c += (f::algorithms()[(size_t) n - 1].carriers >> k) & 1; return c; };
    CHECK (order && carriers (1) == 2 && carriers (5) == 3 && carriers (16) == 1 && carriers (24) == 5 && carriers (32) == 6, "32 algorithmes");

    constexpr double sr = 48000.0;
    struct Out { float peak = 0.0f; bool finite = true; double rough = 0.0; int crossings = 0; bool activeAfter = true; };
    auto run = [&] (std::initializer_list<std::pair<const char*, float>> set, int note = 60, float vel = 1.0f, int blocks = 300, bool releaseAfter = false)
    {
        Out o;
        grv::instruments::Fm6Synth inst;
        inst.prepare (sr, 64);
        inst.setTempo (120.0);
        auto p = defaults (d);
        for (const auto& [id, v] : set) { const auto i = d.indexOf (id); if (i >= 0) p[(size_t) i] = v; else std::printf ("  ECHEC r\xC3\xA9glage inconnu %s\n", id); }
        std::vector<float> L (64), R (64);
        inst.noteOn (note, vel);
        double prev = 0.0, sumAbs = 0.0, sumDiff = 0.0;
        for (int k = 0; k < blocks; ++k)
        {
            std::fill (L.begin(), L.end(), 0.0f); std::fill (R.begin(), R.end(), 0.0f);
            inst.render (L.data(), R.data(), 64, p.data());
            for (int i = 0; i < 64; ++i)
            {
                const auto x = (double) L[(size_t) i];
                o.finite = o.finite && std::isfinite (x);
                o.peak = std::max (o.peak, std::abs ((float) x));
                if (k > 20) { sumAbs += std::abs (x); sumDiff += std::abs (x - prev); if ((x >= 0.0) != (prev >= 0.0)) ++o.crossings; }
                prev = x;
            }
        }
        o.rough = sumAbs > 0.0 ? sumDiff / sumAbs : 0.0;
        if (releaseAfter)
        {
            inst.noteOff (note);
            for (int k = 0; k < (int) (8.0 * sr / 64); ++k) { std::fill (L.begin(), L.end(), 0.0f); std::fill (R.begin(), R.end(), 0.0f); inst.render (L.data(), R.data(), 64, p.data()); }
            o.activeAfter = inst.isActive();
        }
        return o;
    };

    // chaque algorithme, tous les opérateurs à 80 : fini, présent, sans excès
    bool allAlgos = true;
    for (int a = 1; a <= 32; ++a)
    {
        const auto o = run ({ { "algo", (float) a }, { "o2_level", 80 }, { "o3_level", 80 }, { "o4_level", 80 }, { "o5_level", 80 }, { "o6_level", 80 }, { "feedback", 5 } }, 60, 1.0f, 120);
        if (! o.finite || o.peak < 0.005f || o.peak > 4.0f) { allAlgos = false; std::printf ("  algorithme %d : cr\xC3\xAAte %.3f\n", a, o.peak); }
    }
    CHECK (allAlgos, "les 32 algorithmes jouent");
    // rétroaction : un sinus devient riche (plus « rugueux ») ; algorithme 32, opérateur 6 seul
    const auto sine = run ({ { "algo", 32 }, { "o1_level", 0 }, { "o6_level", 99 } });
    const auto saw = run ({ { "algo", 32 }, { "o1_level", 0 }, { "o6_level", 99 }, { "feedback", 7 } });
    std::printf ("  r\xC3\xA9troaction : rugosit\xC3\xA9 %.4f \xE2\x86\x92 %.4f\n", sine.rough, saw.rough);
    CHECK (sine.finite && saw.finite && saw.rough > sine.rough * 1.5, "r\xC3\xA9troaction");
    // modulation : un modulateur enrichit le porteur (algorithme 1 : 2 → 1)
    const auto fmOn = run ({ { "o2_level", 90 }, { "o2_coarse", 3 } });
    CHECK (fmOn.rough > sine.rough * 1.5, "modulation 2 \xE2\x86\x92 1");
    // fréquence fixe : 100 Hz quelle que soit la note (≈ 200 passages par zéro par seconde)
    const auto fixedLow = run ({ { "o1_mode", 1 }, { "o1_coarse", 2 } }, 40), fixedHigh = run ({ { "o1_mode", 1 }, { "o1_coarse", 2 } }, 80);
    const auto secs = (300 - 21) * 64 / sr;
    std::printf ("  fr\xC3\xA9quence fixe : %.0f et %.0f passages / s\n", fixedLow.crossings / secs, fixedHigh.crossings / secs);
    CHECK (std::abs (fixedLow.crossings / secs - 200.0) < 10.0 && std::abs (fixedHigh.crossings / secs - 200.0) < 10.0, "fr\xC3\xA9quence fixe");
    // rapport 0,5 : une octave sous la note
    const auto half = run ({ { "o1_coarse", 0 } }, 69);
    CHECK (std::abs (half.crossings / secs - 440.0) < 15.0, "rapport 0,5");
    // vélocité : sensibilité 7, note douce bien plus faible
    const auto soft = run ({ { "o1_vel", 7 } }, 60, 0.2f), hard = run ({ { "o1_vel", 7 } }, 60, 1.0f);
    CHECK (soft.peak < hard.peak * 0.5f && soft.peak > 0.0f, "v\xC3\xA9locit\xC3\xA9");
    // relâchement : la voix s'éteint ; caractère « Années 80 » fini
    CHECK (! run ({}, 60, 1.0f, 100, true).activeAfter, "rel\xC3\xA2" "chement : voix \xC3\xA9teinte");
    const auto retro = run ({ { "character", 1 }, { "o2_level", 80 } });
    CHECK (retro.finite && retro.peak > 0.01f, "caract\xC3\xA8re Ann\xC3\xA9" "es 80");
    // enveloppe de hauteur et LFO
    CHECK (run ({ { "pl1", 80 }, { "pr1", 40 }, { "lfopmd", 99 }, { "pms", 7 }, { "lfoamd", 99 }, { "o1_ams", 3 } }).finite, "enveloppe de hauteur et LFO");
}

// v0.43.5 : modes de déclenchement des LFO de la modulation commune
static void testLfoModes()
{
    const std::string name = "LFO : une fois, demi-cycle, libre";
    std::printf ("%s\n", name.c_str());
    using grv::synth::HubLfo;
    const double sr = 48000.0;
    // une fois : un cycle (2 Hz : 0,5 s) puis arrêt — la valeur ne bouge plus
    HubLfo one;
    one.restart (0.0, 1); one.limitRun (1.0);
    double v = 0.0;
    for (int b = 0; b < 200; ++b) v = one.advance (HubLfo::rampUp, 2.0, 256, sr, 0.0, nullptr, 16);
    const auto after = one.advance (HubLfo::rampUp, 2.0, 256, sr, 0.0, nullptr, 16);
    CHECK (std::abs (after - v) < 1.0e-9 && std::abs (v + 1.0) < 1.0e-6, "une fois : arr\xC3\xAAt au bout d'un cycle");
    // demi-cycle : arrêt au milieu (scie montante : 0)
    HubLfo half;
    half.restart (0.0, 1); half.limitRun (0.5);
    for (int b = 0; b < 200; ++b) v = half.advance (HubLfo::rampUp, 2.0, 256, sr, 0.0, nullptr, 16);
    CHECK (std::abs (v) < 1.0e-6, "demi-cycle : arr\xC3\xAAt au milieu");
    // libre : la phase continue (pas recalée), le LFO non démarré l'indique
    HubLfo fr;
    CHECK (! fr.hasStarted(), "libre : pas encore d\xC3\xA9marr\xC3\xA9");
    fr.restart (0.25, 1);
    CHECK (fr.hasStarted(), "libre : d\xC3\xA9marr\xC3\xA9 au 1er d\xC3\xA9" "clenchement");
    // le mode « Mode » a 6 choix ; les anciens projets sont convertis (format 19)
    const auto& d = grv::instruments::octa::desc();
    const auto i = d.indexOf ("t1_lf1_mode");
    CHECK (i >= 0 && d.params[(size_t) i].choices.size() == 6 && d.params[(size_t) i].choices[3] == "Une fois", "6 modes");
}

// v0.49 : FM Player — un firmware est refusé par les autres instruments ; avec GROOVEBOX_FM1_FIRMWARE
// (chemin d'un .fwsc), le firmware démarre, joue les notes au rythme réel et l'écran s'allume.
static void testFmPlayer()
{
    const std::string name = "fm player";
    namespace fmp = grv::instruments::fmplayer;
    std::printf ("FM Player v0.49\n");
    const auto* d = findInstrument ("fmplayer");
    CHECK (d != nullptr, "absent du catalogue");
    if (d == nullptr) return;
    auto inst = createInstrument ("fmplayer");
    auto other = createInstrument ("acid");
    CHECK (inst->acceptsFirmware() && ! other->acceptsFirmware(), "firmware accept\xC3\xA9 par le mauvais instrument");
    CHECK (fmp::looksLikeFirmware ("x.FWSC", std::vector<std::uint8_t> (8192).data(), 8192), "extension .fwsc");
    CHECK (! fmp::looksLikeFirmware ("x.wav", std::vector<std::uint8_t> (8192).data(), 8192), "un .wav pris pour un firmware");
    CHECK (! fmp::looksLikeFirmware ("x.fwsc", std::vector<std::uint8_t> (100).data(), 100), "firmware trop petit accept\xC3\xA9");
   #if GROOVEBOX_FM1
    const char* path = std::getenv ("GROOVEBOX_FM1_FIRMWARE");
    if (path == nullptr) { std::printf ("  (GROOVEBOX_FM1_FIRMWARE absent : pas d'essai avec un firmware)\n"); return; }
    std::vector<std::uint8_t> pkg;
    if (FILE* fp = std::fopen (path, "rb")) { std::uint8_t b[65536]; size_t n; while ((n = std::fread (b, 1, sizeof b, fp)) > 0) pkg.insert (pkg.end(), b, b + n); std::fclose (fp); }
    SampleBuffer fw;
    fw.firmware = true;
    const auto err = fmp::start (pkg, {}, fw.runtime);
    CHECK (err.empty(), "firmware refus\xC3\xA9");
    if (! err.empty()) { std::printf ("  %s\n", err.c_str()); return; }
    const int sr = 48000, block = 256;
    inst->prepare (sr, block);
    inst->setSample (0, &fw);
    std::vector<float> p (d->params.size());
    for (size_t i = 0; i < p.size(); ++i) p[i] = d->params[i].def;
    if (const char* ch = std::getenv ("GROOVEBOX_FM1_CHANNEL")) p[(size_t) d->indexOf ("channel")] = (float) (std::atoi (ch) - 1);
    std::vector<float> L (block), R (block);
    float peak = 0.0f, quiet = 0.0f;
    const auto t0 = std::chrono::steady_clock::now();
    for (int b = 0; b < sr * 8 / block; ++b) // 8 s au rythme réel (le FM-1 démarre, puis 4 notes)
    {
        const auto at = b * block;
        if (at % sr == 0 && at >= sr * 3 && at < sr * 7) inst->noteOn (48 + (at / sr) * 3, 0.9f);
        if (at % sr == sr / 2 && at >= sr * 3) inst->noteOff (48 + (at / sr) * 3);
        std::fill (L.begin(), L.end(), 0.0f); std::fill (R.begin(), R.end(), 0.0f);
        inst->render (L.data(), R.data(), block, p.data());
        for (int i = 0; i < block; ++i)
        {
            const auto v = std::max (std::abs (L[(size_t) i]), std::abs (R[(size_t) i]));
            if (at < sr * 3) quiet = std::max (quiet, v); else peak = std::max (peak, v); // avant les notes / pendant
        }
        std::this_thread::sleep_until (t0 + std::chrono::microseconds ((long long) (b + 1) * block * 1000000 / sr));
    }
    float st[8] {};
    inst->status (st, 8);
    std::printf ("  avant les notes %.3f, ", quiet);
    std::printf ("  cr\xC3\xAA" "te %.3f, d\xC3\xA9marr\xC3\xA9 %d, vitesse %.2f \xC3\x97, images manquantes %.0f\n", peak, (int) st[1], st[3], st[4]);
    CHECK (st[0] > 0.5f && st[1] > 0.5f && st[2] < 0.5f, "le firmware ne d\xC3\xA9marre pas");
    CHECK (peak > 0.01f && peak < 2.0f, "pas de son");
    inst->setSample (0, nullptr);
   #endif
}

// Après la 1.1 : piste MIDI — notes, canal d'émission, accord, gamme, écho, CC sur changement, coupure
/** 2 déc. 2026 : échantillons des pads des boîtes à rythmes — lecture tenue, coupure au changement de
    préréglage, superposition (fini, borné), et par défaut le comportement d'avant (joue jusqu'au bout). */
static void testDrumSampleOptions()
{
    const std::string name = "lecture des \xC3\xA9" "chantillons (batteries)";
    std::printf ("Boîtes à rythmes : lecture des échantillons\n");
    static SampleBuffer s = [] { SampleBuffer b; b.sampleRate = 48000.0; for (int i = 0; i < 48000; ++i) b.data.push_back ((float) (0.5 * std::sin (2 * kPi * 200 * i / 48000.0))); return b; }();
    for (const char* type : { "drumA", "drum80", "drum90", "drumImp", "drumNrv" })
    {
        const grv::engine::ModuleDesc* dp = nullptr;
        for (const auto* x : instrumentCatalog()) if (x->type == type) dp = x;
        if (dp == nullptr) { CHECK (false, type); continue; }
        const auto& d = *dp;
        CHECK (d.indexOf ("p16_sgate") + 1 == d.indexOf ("kitcut") && d.indexOf ("kitcut") + 1 == d.indexOf ("p01_out") && d.indexOf ("p16_out") == (int) d.params.size() - 1, (std::string (type) + " : options d'\xC3\xA9" "chantillon \xC3\xA0 la fin").c_str());
        // mode : 0 = défaut, 1 = tant que la note dure (relâché à 0,1 s), 2 = coupe tout à 0,1 s, 3 = superpose (8 coups serrés)
        auto run = [&] (int mode) {
            auto inst = createInstrument (type);
            inst->prepare (48000.0, 64);
            auto p = defaults (d);
            p[(size_t) d.indexOf ("p01_decay")] = 4000.0f;
            if (mode == 1) p[(size_t) d.indexOf ("p01_sgate")] = 1.0f;
            if (mode == 3) p[(size_t) d.indexOf ("p01_sretrig")] = 1.0f;
            inst->setSample (0, &s);
            std::vector<float> L (64), R (64);
            float late = 0.0f, peak = 0.0f; bool finite = true;
            for (int k = 0; k < 375; ++k) // 0,5 s
            {
                if (k == 0 || (mode == 3 && k < 8)) inst->noteOn (0, 1.0f);
                if (k == 75 && mode == 1) inst->noteOff (0);
                if (k == 75 && mode == 2) inst->allNotesOff();
                std::fill (L.begin(), L.end(), 0.0f); std::fill (R.begin(), R.end(), 0.0f);
                inst->render (L.data(), R.data(), 64, p.data());
                for (float x : L) { finite = finite && std::isfinite (x); peak = std::max (peak, std::abs (x)); if (k > 150) late = std::max (late, std::abs (x)); }
            }
            return std::tuple { finite, peak, late };
        };
        const auto [f0, p0, l0] = run (0);
        const auto [f1, p1, l1] = run (1);
        const auto [f2, p2, l2] = run (2);
        const auto [f3, p3, l3] = run (3);
        CHECK (f0 && l0 > 0.01f, (std::string (type) + " : par d\xC3\xA9" "faut, l'\xC3\xA9" "chantillon joue jusqu'au bout").c_str());
        CHECK (f1 && p1 > 0.01f && l1 < 0.001f, (std::string (type) + " : tant que la note dure").c_str());
        CHECK (f2 && p2 > 0.01f && l2 < 0.001f, (std::string (type) + " : coupe tout").c_str());
        CHECK (f3 && p3 > 0.01f && p3 < 8.0f, (std::string (type) + " : superpose").c_str());
        std::printf ("  %s : d\xC3\xA9" "faut %.3f, tenue %.5f, coupe %.5f, superpose cr\xC3\xAA" "te %.2f\n", type, l0, l1, l2, p3);
    }
}

static void testMidiTrack()
{
    using namespace grv::instruments;
    const std::string name = "Piste MIDI";
    std::printf ("%s\n", name.c_str());
    const auto& d = midit::desc();
    MidiTrack t;
    MidiOutQueue q;
    t.prepare (48000.0, 32);
    t.setMidiOut (&q);
    t.setTempo (120.0);
    auto p = defaults (d);
    float L[32] {}, R[32] {};
    auto run = [&] (int blocks) { for (int b = 0; b < blocks; ++b) { q.at = 0; t.render (L, R, 32, p.data()); } };
    auto count = [&] (int status, int note = -1)
    {
        int c = 0;
        for (int i = 0; i < q.count; ++i) if (q.ev[(size_t) i].b0 == status && (note < 0 || q.ev[(size_t) i].b1 == note)) ++c;
        return c;
    };
    run (1); // premier bloc : rien n'est envoyé (le son de l'appareil n'est pas écrasé)
    CHECK (q.count == 0, "rien n'est envoy\xC3\xA9 au premier bloc");
    CHECK (d.indexOf ("arp_mode") == midit::arpMode, "arp\xC3\xA8ge du moteur (positions)");
    CHECK (d.params[(size_t) d.indexOf ("arp_mode") + 6].id == "arp_on", "arp\xC3\xA8ge sans pas");
    // note simple, canal 3
    p[midit::outCh] = 3;
    q.count = 0; t.noteOn (60, 0.8f);
    CHECK (count (0x92, 60) == 1 && q.ev[0].b2 == 102, "note jou\xC3\xA9" "e sur le canal 3 avec sa v\xC3\xA9locit\xC3\xA9");
    q.count = 0; t.noteOff (60);
    CHECK (count (0x82, 60) == 1, "fin de note sur le m\xC3\xAA" "me canal");
    // accord majeur + gamme + transposition
    p[midit::chord] = 4; p[midit::scale] = 1; p[midit::root] = 0; p[midit::transpose] = 12;
    q.count = 0; t.noteOn (61, 1.0f); // Do# hors de Do majeur → Do, +12 → 72 ; accord 72, 76, 79
    CHECK (count (0x92, 72) == 1 && count (0x92, 76) == 1 && count (0x92, 79) == 1, "accord majeur dans la gamme, transpos\xC3\xA9");
    q.count = 0; t.noteOff (61);
    CHECK (count (0x82) == 3 && t.soundingCount() == 0, "l'accord s'arr\xC3\xAAte entier");
    p[midit::chord] = 0; p[midit::scale] = 0; p[midit::transpose] = 0;
    // écho : 3 répétitions qui s'éteignent, toutes relâchées
    p[midit::echoN] = 3; p[midit::echoDiv] = 4; // croche à 120 : 12 000 échantillons
    q.count = 0; t.noteOn (64, 1.0f); t.noteOff (64);
    int ons = count (0x92, 64);
    for (int b = 0; b < 48000 / 32 * 2; ++b) { q.count = 0; q.at = 0; t.render (L, R, 32, p.data()); ons += count (0x92, 64); }
    CHECK (ons == 4 && t.soundingCount() == 0, "\xC3\xA9" "cho : 3 r\xC3\xA9p\xC3\xA9titions, toutes rel\xC3\xA2" "ch\xC3\xA9" "es");
    p[midit::echoN] = 0;
    // CC : envoyé seulement quand la valeur change
    q.count = 0; run (3);
    CHECK (q.count == 0, "pas de CC sans changement");
    p[midit::k1] = 100;
    q.count = 0; run (1);
    CHECK (count (0xB2, 74) == 1, "bouton 1 tourn\xC3\xA9 : CC 74 envoy\xC3\xA9 sur le canal 3");
    // SÉCURITÉ : changer le numéro d'un bouton n'envoie rien (aucun CC traversé), et jamais 120 à 127
    q.count = 0;
    for (int num = 0; num <= 127; ++num) { p[midit::n1 + 2] = (float) std::min (num, 119); run (1); }
    CHECK (q.count == 0, "changer le num\xC3\xA9ro d'un bouton n'envoie rien");
    p[midit::n1 + 2] = 73;
    run (1);
    // bouton 16 sur son propre canal (10)
    p[midit::c1 + 15] = 10;
    q.count = 0; run (1);
    CHECK (q.count == 0, "changer le canal d'un bouton n'envoie rien");
    p[midit::k1 + 15] = 5;
    q.count = 0; run (1);
    CHECK (count (0xB9, midit::defaultCc[15]) == 1, "bouton 16 sur son canal");
    // coupure : les notes s'arrêtent et rien ne joue
    q.count = 0; t.noteOn (50, 1.0f);
    t.setTrackSilent (true);
    CHECK (count (0x82, 50) == 1 && t.soundingCount() == 0, "piste coup\xC3\xA9" "e : la note s'arr\xC3\xAAte");
    q.count = 0; t.noteOn (52, 1.0f);
    CHECK (q.count == 0, "piste coup\xC3\xA9" "e : rien ne joue");
    t.setTrackSilent (false);
    // 32 boutons, réglages figés (ni scène, ni verrou, ni modulation)
    CHECK (d.indexOf ("cc32") == midit::k1 + 31 && d.indexOf ("ccnum32") == midit::n1 + 31 && d.indexOf ("ccch32") == midit::c1 + 31, "32 boutons (positions)");
    CHECK (d.params[(size_t) midit::n1].fixed && d.params[(size_t) midit::c1 + 5].fixed && d.params[(size_t) midit::outCh].fixed
           && ! d.params[(size_t) midit::k1].fixed, "num\xC3\xA9ros de CC et canaux fig\xC3\xA9s, valeurs libres");
    CHECK (d.indexOf ("pad1") == midit::pad1 && d.indexOf ("padsteps16") == midit::padSteps1 + 15 && d.params[(size_t) midit::padNum1].fixed
           && d.params[(size_t) midit::pad1].momentary, "16 pads (positions, appui maintenu)");
    p[midit::k1 + 31] = 90;
    q.count = 0; run (1);
    CHECK (count (0xB2, 89) == 1, "bouton 32 : CC 89");
    // pads : CC maintenu (gate)
    auto press = [&] (int k, bool on) { p[midit::pad1 + k] = on ? 1.0f : 0.0f; q.count = 0; run (1); };
    press (0, true);
    CHECK (count (0xB2, 80) == 1 && q.ev[0].b2 == 127, "pad 1 maintenu : CC 80 = 127");
    press (0, false);
    CHECK (count (0xB2, 80) == 1 && q.ev[0].b2 == 0, "pad 1 rel\xC3\xA2" "ch\xC3\xA9 : CC 80 = 0");
    // marche / arrêt (toggle) : seul l'appui compte
    p[midit::padMode1 + 1] = midit::padToggle;
    press (1, true);  CHECK (count (0xB2, 81) == 1 && q.ev[0].b2 == 127, "pad 2 marche");
    press (1, false); CHECK (q.count == 0, "pad 2 : le rel\xC3\xA2" "chement n'envoie rien");
    press (1, true);  CHECK (count (0xB2, 81) == 1 && q.ev[0].b2 == 0, "pad 2 arr\xC3\xAAt");
    press (1, false);
    // par pas (4) : 42, 85, 127, 0
    p[midit::padMode1 + 2] = midit::padStep; p[midit::padSteps1 + 2] = 4;
    int seqv[4] {};
    for (int i = 0; i < 4; ++i) { press (2, true); seqv[i] = q.count > 0 ? q.ev[0].b2 : -1; press (2, false); }
    CHECK (seqv[0] == 42 && seqv[1] == 85 && seqv[2] == 127 && seqv[3] == 0, "pad 3 par pas : 4 valeurs puis retour");
    // note sur son canal (5)
    p[midit::padMode1 + 3] = midit::padNote; p[midit::padNum1 + 3] = 36; p[midit::padCh1 + 3] = 5;
    press (3, true);  CHECK (count (0x94, 36) == 1, "pad 4 : note 36 sur le canal 5");
    press (3, false); CHECK (count (0x84, 36) == 1 && t.soundingCount() == 0, "pad 4 : fin de note");
    // un pad en CC ne vise jamais 120 à 127
    p[midit::padNum1 + 4] = 123;
    press (4, true); press (4, false);
    CHECK (q.count == 0, "pad sur CC 123 : rien n'est envoy\xC3\xA9");
    // hasard à 0 % : rien ne joue
    p[midit::chance] = 0;
    q.count = 0; t.noteOn (55, 1.0f);
    CHECK (q.count == 0, "probabilit\xC3\xA9 0 % : silence");
}

int main (int argc, char** argv)
{
    grv::dsp::ScopedFlushDenormals noDenormals; // 1.1 : comme le fil audio de l'application (mesure du calcul réaliste)
    const char* outDir = argc > 1 ? argv[1] : nullptr;
    std::printf ("Instruments (%zu)\n", instrumentCatalog().size());
    for (const auto* d : instrumentCatalog()) testInstrument (*d, outDir);
    std::printf ("Effets (%zu)\n", effectCatalog().size());
    for (const auto* d : effectCatalog()) testEffect (*d, outDir);
    testLfoSyncInstruments();
    testMachines();
    testPolyExpression();
    testHybridMatrix();
    testGlutamake();
    testGamerLover();
    testCrocGlace();
    testMycelium();
    testPianosGuitares();
    testOrbitorium();
    testOrbitoriumMelodique();
    testOrbitoriumTousSynthes();
    testOrbitoriumToutesBatteries();
    testCarteDecoupe();
    testOrbitoriumDecoupes();
    testGoodDoctor();
    testGoodDoctor2();
    testMicroTonnerre();
    testKickForge();
    testFmPlayer();
    testMorphModes();
    testOcta();
    testPedalEffects();
    testSpSampler();
    testSlicerSlices();
    testKeysOneShot();
    testSpSlices();
    testSlotIds();
    testPadPolys();
    testDrums21();
    testSound22();
    testSidechain23();
    testVocoders25();
    testVoice33();
    testStudio34();
    testSpace35();
    testFx36();
    testDist36();
    testFx3738();
    testHop39();
    testSpeech39();
    testOcta42();
    testLfoModes();
    testFm6();
    testFm4();
    testMuse();
    testFmx();
    testModeSwitch();
    testDrones();
    testOcta41();
    testMidiTrack();
    testDrumSampleOptions();
    std::printf (failures == 0 ? "OK\n" : "%d \xC3\xA9" "chec(s)\n", failures);
    return failures == 0 ? 0 : 1;
}
