/*
    Groovebox — OFAD — AGPL-3.0-or-later

    1.6 : synchro par horloge MIDI.

    MidiClockIn  — GOLEM suit un séquenceur externe : horloge (24 impulsions par noire), Start, Continue, Stop,
                   position de morceau (SPP). Sortie : tempo et position au début de chaque bloc, au même format
                   que la tête de lecture d'un logiciel hôte (le séquenceur de GOLEM la suit déjà).
                   La position donnée est CONTINUE d'un bloc à l'autre : le tempo est corrigé en douceur (boucle à
                   verrouillage de phase) pour rattraper l'horloge, et la position ne saute que sur Start, Continue,
                   SPP ou un écart de plus d'un quart de temps. Ainsi le séquenceur ne croit pas à un saut à chaque
                   impulsion un peu en avance ou en retard (gigue des câbles et des pilotes).
    MidiClockOut — GOLEM envoie son horloge : 24 impulsions par noire calées sur la position du séquenceur en
                   lecture (libres à l'arrêt), Start (ou SPP + Continue si la lecture ne part pas du début), Stop.

    Aucune allocation, aucun verrou : tout est appelé par le fil audio.
*/

#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>

namespace grv::engine
{

class MidiClockIn
{
public:
    void prepare (double sampleRate) noexcept { sr = std::max (1000.0, sampleRate); reset(); }
    void reset() noexcept
    {
        now = 0; lastTick = -1; ticks = 0; running = false; waitFirst = false; intervals.fill (0.0); nInt = 0; iHead = 0;
        avgInterval = 0.0; outPpq = 0.0; outPlaying = false; outBpm = 120.0; pendingJump = true;
    }

    /** Un message reçu (1 à 3 octets) à `offset` échantillons du début du bloc en cours. Renvoie vrai si c'est un
        message de synchro (horloge, Start, Continue, Stop, SPP), qu'il ne faut alors pas traiter autrement. */
    bool message (const std::uint8_t* d, int len, int offset) noexcept
    {
        if (len < 1) return false;
        const auto t = now + std::max (0, offset);
        switch (d[0])
        {
            case 0xF8: tick (t); return true;
            case 0xFA: running = true; waitFirst = true; ticks = 0; pendingJump = true; return true;
            case 0xFB: running = true; waitFirst = true; pendingJump = true; return true;
            case 0xFC: running = false; waitFirst = false; return true;
            case 0xF2:
                if (len >= 3) { ticks = (std::int64_t) (((int) d[2] << 7) | (int) d[1]) * 6; pendingJump = true; }
                return true;
            default: return false;
        }
    }

    /** Début d'un bloc de `n` échantillons : calcule la position et le tempo à donner au séquenceur pour ce bloc,
        avec les messages reçus jusqu'au bloc précédent (ceux du bloc en cours passent ensuite par message(), puis
        endBlock()). Au plus un bloc de retard sur l'horloge reçue. */
    void beginBlock (int n) noexcept
    {
        const bool alive = lastTick >= 0 && (double) (now - lastTick) < 0.6 * sr; // plus d'impulsion : arrêt
        const double bpmEst = avgInterval > 0.0 ? 60.0 * sr / (24.0 * avgInterval) : outBpm;
        const bool play = running && ! waitFirst && alive && avgInterval > 0.0;
        if (play)
        {
            const auto frac = std::clamp ((double) (now - lastTick) / avgInterval, 0.0, 0.999);
            const auto target = ((double) ticks + frac) / 24.0;
            const auto err = target - outPpq;
            if (! outPlaying || pendingJump || std::abs (err) > 0.25) { outPpq = target; outBpm = bpmEst; }
            else
            {
                // rattrape l'écart en une demi-seconde environ, sans s'écarter de plus de 5 % du tempo reçu
                const auto fix = std::clamp (err * 60.0 / 0.5, -0.05 * bpmEst, 0.05 * bpmEst);
                outBpm = bpmEst + fix;
            }
            pendingJump = false;
        }
        else if (alive && avgInterval > 0.0) outBpm = bpmEst;
        outPlaying = play;
        tempo = alive && avgInterval > 0.0 ? bpmEst : 0.0;
        blockPpq = outPpq;
        if (play) outPpq += (double) n * outBpm / 60.0 / sr;
    }
    void endBlock (int n) noexcept { now += n; }

    bool playing() const noexcept { return outPlaying; }   ///< séquenceur à faire jouer pendant ce bloc
    double ppq() const noexcept { return blockPpq; }         ///< position (en noires) au début du bloc
    double bpm() const noexcept { return outBpm; }           ///< tempo à appliquer à ce bloc (corrigé)
    double receivedBpm() const noexcept { return tempo; }    ///< tempo reçu (0 : aucune horloge)
    bool transportRunning() const noexcept { return running; }

private:
    void tick (std::int64_t t) noexcept
    {
        if (lastTick >= 0)
        {
            const auto iv = (double) (t - lastTick);
            // impulsions entre 20 et 400 BPM : sinon (reprise après un silence) on repart de zéro
            if (iv >= 60.0 * sr / (24.0 * 400.0) && iv <= 60.0 * sr / (24.0 * 20.0))
            {
                intervals[(size_t) iHead] = iv; iHead = (iHead + 1) % (int) intervals.size();
                nInt = std::min (nInt + 1, (int) intervals.size());
                double s = 0.0; for (int i = 0; i < nInt; ++i) s += intervals[(size_t) i];
                avgInterval = s / nInt;
            }
            else { nInt = 0; iHead = 0; }
        }
        lastTick = t;
        if (running)
        {
            if (waitFirst) waitFirst = false;   // la première impulsion après Start / Continue est la position
            else ++ticks;
        }
    }

    double sr = 48000.0;
    std::int64_t now = 0, lastTick = -1, ticks = 0;
    bool running = false, waitFirst = false, outPlaying = false, pendingJump = true;
    std::array<double, 24> intervals {};
    int nInt = 0, iHead = 0;
    double avgInterval = 0.0, outPpq = 0.0, blockPpq = 0.0, outBpm = 120.0, tempo = 0.0;
};

class MidiClockOut
{
public:
    void prepare (double sampleRate) noexcept { sr = std::max (1000.0, sampleRate); reset(); }
    void reset() noexcept { wasRunning = false; lastRunning = false; freePpq = 0.0; lastK = -1.0e18; }

    /** Messages de synchro d'un bloc de `n` échantillons ; `emit (octets, longueur, décalage)` pour chacun.
        `running` / `ppq` : lecture du séquenceur et position au début du bloc ; `bpm` : tempo du bloc. */
    template <typename Emit>
    void block (bool isRunning, double ppq, double bpm, int n, Emit&& emit) noexcept
    {
        const double perSample = std::max (1.0, bpm) / 60.0 / sr; // noires par échantillon
        if (isRunning && ! wasRunning)
        {
            if (ppq <= 1.0e-3) { const std::uint8_t m[1] { 0xFA }; emit (m, 1, 0); }
            else
            {
                const auto spp = (int) std::min (16383.0, std::floor (ppq * 4.0)); // en doubles croches
                const std::uint8_t p[3] { 0xF2, (std::uint8_t) (spp & 0x7F), (std::uint8_t) ((spp >> 7) & 0x7F) };
                emit (p, 3, 0);
                const std::uint8_t c[1] { 0xFB }; emit (c, 1, 0);
            }
        }
        else if (! isRunning && wasRunning) { const std::uint8_t m[1] { 0xFC }; emit (m, 1, 0); }
        wasRunning = isRunning;

        // impulsions sur les 24es de noire : de la position du séquenceur en lecture, d'une position libre à
        // l'arrêt (les appareils gardent le tempo affiché)
        const std::uint8_t clk[1] { 0xF8 };
        const auto p = isRunning ? ppq : freePpq;
        if (isRunning != lastRunning) { lastK = -1.0e18; lastRunning = isRunning; }
        for (auto k = std::max (std::ceil (p * 24.0 - 1.0e-6), lastK + 1.0);; k += 1.0)
        {
            const auto off = std::max (0, (int) std::floor ((k / 24.0 - p) / perSample + 1.0e-6)); // dans [p + i·pas, p + (i+1)·pas[
            if (off >= n) break;
            emit (clk, 1, off);
            lastK = k; // jamais deux fois la même impulsion (arrondis à la frontière de deux blocs)
        }
        freePpq = isRunning ? 0.0 : freePpq + (double) n * perSample;
        if (freePpq > 4096.0) { freePpq -= 4096.0; lastK -= 4096.0 * 24.0; }
    }

private:
    double sr = 48000.0, freePpq = 0.0, lastK = -1.0e18;
    bool wasRunning = false, lastRunning = false;
};

} // namespace grv::engine
