/*
    Groovebox — OFAD — AGPL-3.0-or-later

    1.6 : synchro par horloge MIDI.

    MidiClockIn  — GOLEM suit un séquenceur externe : horloge (24 impulsions par noire), Start, Continue, Stop,
                   position de morceau (SPP). Sortie : tempo et position au début de chaque bloc, au même format
                   que la tête de lecture d'un logiciel hôte (le séquenceur de GOLEM la suit déjà).
                   1.7 : tempo d'une droite ajustée sur 24, 48 ou 96 impulsions (lissage Rapide / Normal / Stable),
                   départ exact sur l'impulsion du Start (le pas 1 joue), décalage de -50 à +50 ms.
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
    /** 1.7 (retour de gabosogal, horloge USB d'un microcontrôleur) : lissage de l'horloge reçue.
        0 Rapide (24 impulsions), 1 Normal (48, défaut), 2 Stable (96). Plus c'est lisse, plus un changement de
        tempo du séquenceur externe met de temps à être suivi (environ 0,5 s, 1 à 2 s, 3 à 4 s). */
    enum Smoothing { fast = 0, normal = 1, stable = 2 };
    void setSmoothing (int mode) noexcept { smooth = std::clamp (mode, 0, 2); }
    /** 1.7 : décalage du son de GOLEM, en millisecondes (-50 à +50) : positif = plus tard, négatif = plus tôt
        (compense la latence de sortie quand deux machines jouent ensemble). Plus tôt ne peut pas précéder le
        Start : le départ se fait sur l'impulsion, l'avance se met en place en douceur dans les secondes qui suivent. */
    void setOffsetMs (double ms) noexcept { offsetMs = std::clamp (ms, -50.0, 50.0); }

    void prepare (double sampleRate) noexcept { sr = std::max (1000.0, sampleRate); reset(); }
    void reset() noexcept
    {
        now = 0; lastTick = -1; ticks = 0; running = false; waitFirst = false; times.fill (0); nT = 0; tHead = 0;
        slope = 0.0; fitLast = 0.0; smBpm = 0.0; outPpq = 0.0; outPlaying = false; outBpm = 120.0; pendingJump = true; jumpBase = 0;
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
                if (len >= 3) { ticks = (std::int64_t) (((int) d[2] << 7) | (int) d[1]) * 6; jumpBase = ticks; pendingJump = true; }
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
        const bool have = slope > 0.0;
        if (have)
        {
            // tempo de la droite ajustée, lissé (constante de temps selon le lissage) ; un vrai changement de tempo
            // (plus de 3 % d'écart) est repris tout de suite
            const double est = 60.0 * sr / (24.0 * slope);
            if (smBpm <= 0.0 || std::abs (est - smBpm) > 0.03 * smBpm) smBpm = est;
            else smBpm += (1.0 - std::exp (-(double) n / sr / tau())) * (est - smBpm);
        }
        const double bpmEst = have ? smBpm : outBpm;
        const bool eligible = running && ! waitFirst && alive && have;
        bool play = false;
        if (eligible)
        {
            // position de l'horloge : la dernière impulsion de la droite ajustée (moins sensible à la gigue qu'une
            // impulsion seule), plus le temps écoulé depuis ; puis le décalage choisi (en noires, au tempo)
            const auto frac = std::clamp (((double) now - fitLast) / slope, 0.0, 1.5);
            const auto adv = -offsetMs / 1000.0 * bpmEst / 60.0;
            const auto target = ((double) ticks + frac) / 24.0 + adv;
            if (! pendingJump && ! outPlaying) { outPpq = target; outBpm = bpmEst; play = true; }   // reprise après une coupure
            else if (pendingJump)
            {
                // 1.7 : départ (Start, Continue, SPP) EXACTEMENT sur la position de l'impulsion : le séquenceur joue
                // ce qui tombe dessus (le pas 1 n'est plus sauté) ; avec un décalage positif, on attend qu'il soit écoulé
                const double base = (double) jumpBase / 24.0;
                if (target >= base - 1.0e-9) { outPpq = base; outBpm = bpmEst; pendingJump = false; play = true; }
            }
            else
            {
                play = true;
                const auto err = target - outPpq;
                if (std::abs (err) > 0.25) { outPpq = target; outBpm = bpmEst; }   // vrai saut : on suit
                else
                {
                    // rattrape l'écart en douceur (en fixT secondes), sans s'écarter de plus de lim du tempo reçu
                    const auto fix = std::clamp (err * 60.0 / fixT(), -lim() * bpmEst, lim() * bpmEst);
                    outBpm = bpmEst + fix;
                }
            }
        }
        else if (alive && have) outBpm = bpmEst;
        outPlaying = play;
        tempo = alive && have ? bpmEst : 0.0;
        blockPpq = outPpq;
        if (play) outPpq += (double) n * outBpm / 60.0 / sr;
    }
    void endBlock (int n) noexcept { now += n; }

    bool playing() const noexcept { return outPlaying; }   ///< séquenceur à faire jouer pendant ce bloc
    double ppq() const noexcept { return blockPpq; }         ///< position (en noires) au début du bloc
    double bpm() const noexcept { return outBpm; }           ///< tempo à appliquer à ce bloc (corrigé)
    double receivedBpm() const noexcept { return tempo; }    ///< tempo reçu, lissé (0 : aucune horloge)
    bool transportRunning() const noexcept { return running; }

private:
    int window() const noexcept { static constexpr int w[] { 24, 48, 96 }; return w[smooth]; }
    double tau() const noexcept { static constexpr double v[] { 0.3, 1.0, 2.0 }; return v[smooth]; }
    double fixT() const noexcept { static constexpr double v[] { 1.0, 2.0, 4.0 }; return v[smooth]; }
    double lim() const noexcept { static constexpr double v[] { 0.03, 0.02, 0.01 }; return v[smooth]; }

    void tick (std::int64_t t) noexcept
    {
        if (lastTick >= 0)
        {
            const auto iv = (double) (t - lastTick);
            // impulsions entre 20 et 400 BPM : sinon (reprise après un silence) on repart de zéro
            if (! (iv >= 60.0 * sr / (24.0 * 400.0) && iv <= 60.0 * sr / (24.0 * 20.0))) { nT = 0; tHead = 0; }
        }
        lastTick = t;
        times[(size_t) tHead] = t; tHead = (tHead + 1) % maxWin; nT = std::min (nT + 1, maxWin);
        fit();
        if (running)
        {
            if (waitFirst) { waitFirst = false; jumpBase = ticks; }   // la première impulsion après Start / Continue est la position
            else ++ticks;
        }
    }
    /** Droite des moindres carrés sur les dernières impulsions (heure en fonction du rang) : la pente donne
        l'écart moyen entre impulsions, la droite à la dernière impulsion donne sa position lissée. Une moyenne des
        écarts ne dépend que de la première et de la dernière impulsion (toute leur gigue passe dans le tempo). */
    void fit() noexcept
    {
        const int m = std::min (nT, window());
        if (m < 3) { if (m == 2) { const auto a = times[(size_t) ((tHead - 1 + maxWin) % maxWin)], b = times[(size_t) ((tHead - 2 + maxWin) % maxWin)]; slope = (double) (a - b); fitLast = (double) a; } return; }
        const auto ref = times[(size_t) ((tHead - 1 + maxWin) % maxWin)];
        double sy = 0.0, sxy = 0.0;
        const double mx = (m - 1) / 2.0;
        for (int i = 0; i < m; ++i)   // i = 0 : la plus ancienne
        {
            const auto y = (double) (times[(size_t) ((tHead - m + i + 2 * maxWin) % maxWin)] - ref);
            sy += y; sxy += ((double) i - mx) * y;
        }
        const double sxx = (double) m * ((double) m * (double) m - 1.0) / 12.0;
        const double my = sy / m;
        const double sl = sxy / sxx;
        if (sl > 0.0) { slope = sl; fitLast = (double) ref + my + sl * ((double) (m - 1) - mx); }
    }

    static constexpr int maxWin = 96;
    double sr = 48000.0;
    std::int64_t now = 0, lastTick = -1, ticks = 0, jumpBase = 0;
    bool running = false, waitFirst = false, outPlaying = false, pendingJump = true;
    std::array<std::int64_t, maxWin> times {};
    int nT = 0, tHead = 0, smooth = normal;
    double slope = 0.0, fitLast = 0.0, smBpm = 0.0, offsetMs = 0.0;
    double outPpq = 0.0, blockPpq = 0.0, outBpm = 120.0, tempo = 0.0;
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
