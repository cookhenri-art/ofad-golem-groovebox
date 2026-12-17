/*
    Groovebox — OFAD — AGPL-3.0-or-later

    Échantillonneurs, repris du moteur de StemSampler Pro (même auteur) et adaptés au groovebox :
      - « Sampler à découpes » : 16 zones sur les 16 pads. Chaque zone lit une partie d'un
        échantillon (ou son propre échantillon) avec accord, niveau, panoramique, enveloppe,
        filtre, mode (coup unique, porte, boucle), lecture inversée et calage au tempo (la zone
        dure exactement 1/4, 1/2, 1, 2 ou 4 mesures). Découpage automatique égal ou sur les transitoires.
      - « Sampler chromatique » : un échantillon joué sur tout le clavier, 8 voix, boucle avant
        ou aller-retour, enveloppes d'ampli et de filtre.
    La séparation de pistes par IA de StemSampler Pro n'est pas reprise ici (modèle externe lourd).
*/

#pragma once

#include "../synth/SynthBase.h"
#include "../synth/SamplePlayer.h"
#include "DrumKit.h"   // PadFx : effet de pad (13 déc. 2026)

namespace grv::instruments
{

using namespace grv::engine;
using namespace grv::synth;

//==============================================================================
struct SliceOv
{
    bool flip = false;          // sens inversé par rapport à la zone
    double rateMul = 1.0;       // vitesse (et hauteur) : ×0,5, ×2… et demi-tons
    double brake = 1.0;         // freinage : vitesse multipliée à chaque échantillon (< 1 : la lecture ralentit)
    double gateSamples = -1.0;  // porte : la découpe s'éteint après ce nombre d'échantillons (< 0 : entière)
    double startShift = 0.0;    // début déplacé dans la découpe (part de sa longueur, 0 à 0,9)
    double endShift = 0.0;      // fin avancée (part de la longueur) ; il reste toujours au moins 10 % de la découpe
};

/** 13 déc. 2026 (Henrico) : la CARTE DE DÉCOUPE — chaque découpe a ses jeux (vitesse, sens, répétitions,
    chance, hauteur et début au hasard, porte, effets de piste) en plus des réglages de sa zone. Elle s'applique
    chaque fois que la découpe joue (orbite, pad, pas). Réglages neutres par défaut : projets anciens inchangés.
    Partagée par Cutsample et Poussière de Vinyle (même lecteur). */
namespace card
{
    enum Field { speed, dir, ratchet, chance, tuneRnd, startRnd, dur, trackFx, group, lock, numFields };
    inline std::string zid (int z, const char* name) { return "z" + std::string (z < 9 ? "0" : "") + std::to_string (z + 1) + "_" + name; }
    inline void addParams (ModuleDesc& m, int numZones)
    {
        // jeu « un à la fois » (mono, échantillons rythmiques) : quelle découpe garde la main
        m.params.push_back (C ("slprio", "Priorit\xC3\xA9 (un \xC3\xA0 la fois)", { "Derni\xC3\xA8re jou\xC3\xA9" "e", "Premi\xC3\xA8re jou\xC3\xA9" "e", "D\xC3\xA9" "coupe la plus basse", "D\xC3\xA9" "coupe la plus haute" }));
        for (int z = 0; z < numZones; ++z)
        {
            m.params.push_back (C (zid (z, "speed"), "Vitesse", { "\xC3\x97" "1", "\xC3\x97" "0,5", "\xC3\x97" "0,75", "\xC3\x97" "2", "Freinage" }));
            m.params.push_back (C (zid (z, "dir"), "Sens", { "Comme la zone", "Altern\xC3\xA9", "Hasard fig\xC3\xA9" }));
            m.params.push_back (C (zid (z, "ratchet"), "R\xC3\xA9" "p\xC3\xA9titions", { "Aucune", "\xC3\x97" "2", "\xC3\x97" "3", "\xC3\x97" "4" }));
            m.params.push_back (P (zid (z, "chance"), "Chance", "%", 0, 100, 100));
            m.params.push_back (P (zid (z, "tuneRnd"), "Hauteur au hasard", "dt", 0, 12, 0));
            m.params.push_back (P (zid (z, "startRnd"), "D\xC3\xA9" "but au hasard", "%", 0, 50, 0));
            // 17 déc. 2026 (Henrico : « la durée de la note… en porte ou en boucle on ne décide pas quand ça s'arrête ») :
            // durée de chaque coup d'orbite, en valeurs de notes (remplace la porte en %)
            m.params.push_back (C (zid (z, "dur"), "Dur\xC3\xA9" "e de la note", { "Auto", "Jusqu'au coup suivant", "Moiti\xC3\xA9 de l'\xC3\xA9" "cart",
                "1/32", "1/16", "1/8", "1/8 point\xC3\xA9" "e", "1/4", "1/2", "1 mesure" }));
            m.params.push_back (C (zid (z, "trackFx"), "Effets de piste", { "Oui", "Non", "Hasard fig\xC3\xA9" }));
            m.params.push_back (C (zid (z, "group"), "Groupe de coupure", { "Aucun", "1", "2", "3", "4", "5", "6", "7", "8" }));
            m.params.push_back (C (zid (z, "lock"), "Cadenas", { "Non", "Oui" }));
            SectionDesc sd;
            sd.id = "card" + std::to_string (z + 1);
            sd.name = "Carte " + std::to_string (z + 1);
            sd.visual = "slicecard"; sd.tab = "slicecard";
            for (auto* id : { "speed", "dir", "ratchet", "chance", "tuneRnd", "startRnd", "dur", "trackFx", "group", "lock" }) sd.params.push_back (zid (z, id));
            m.sections.push_back (sd);
        }
    }
    /** Voix : « un à la fois » (mono) avec sa priorité, ou indépendantes (poly) avec des groupes de coupure
        (comme charleys ouvert et fermé). Renvoie false si la découpe s ne doit pas jouer ; coupe les autres. */
    template <typename Active, typename Group, typename Choke>
    inline bool voice (int s, int n, bool mono, int prio, Active&& active, Group&& groupOf, Choke&& choke) noexcept
    {
        if (mono)
        {
            for (int z = 0; z < n; ++z)
            {
                if (z == s || ! active (z)) continue;
                if (prio == 1 || (prio == 2 && z < s) || (prio == 3 && z > s)) return false;
            }
            for (int z = 0; z < n; ++z) if (z != s) choke (z);
            return true;
        }
        const int g = groupOf (s);
        if (g > 0) for (int z = 0; z < n; ++z) if (z != s && groupOf (z) == g) choke (z);
        return true;
    }
    inline double speedMul (int v) noexcept { static constexpr double m[5] { 1.0, 0.5, 0.75, 2.0, 1.0 }; return m[std::clamp (v, 0, 4)]; }
    /** Durée d'un coup d'orbite (échantillons ; < 0 : la découpe joue jusqu'au bout). mode : 0 coup unique, 1 porte,
        2 boucle. Auto : coup unique jusqu'au bout, porte et boucle jusqu'au coup suivant (jamais de boucle sans fin). */
    inline double noteLength (int v, int mode, double gapS, double beatS) noexcept
    {
        switch (v)
        {
            case 0: return mode != 0 ? gapS : -1.0;
            case 1: return gapS;
            case 2: return gapS * 0.5;
            case 3: return beatS / 8.0;
            case 4: return beatS / 4.0;
            case 5: return beatS / 2.0;
            case 6: return beatS * 0.75;
            case 7: return beatS;
            case 8: return beatS * 2.0;
            case 9: return beatS * 4.0;
            default: return -1.0;
        }
    }
    /** Applique la carte c au coup : renvoie false si la chance dit « ne joue pas ».
        gapS : écart jusqu'au coup suivant (échantillons) ; beatS : un temps ; mode : mode de la zone ;
        hit : coup d'orbite (la durée ne s'applique qu'à eux : au pad, c'est le doigt ou le pas qui décide) ;
        r(salt) : hasard figé de ce coup ; alt : n° du coup. */
    template <typename R>
    inline bool apply (const float* c, SliceOv& ov, double gapS, double beatS, int mode, bool hit, std::uint64_t alt, R&& r, int& ratchetOut, float& fxOut) noexcept
    {
        if (hit)
        {
            const auto len = noteLength (c != nullptr ? (int) c[dur] : 0, mode, gapS, beatS);
            if (len > 0.0) ov.gateSamples = ov.gateSamples > 0.0 ? std::min (ov.gateSamples, std::max (16.0, len)) : std::max (16.0, len);
        }
        if (c == nullptr) { ratchetOut = 0; fxOut = -1.0f; return true; }
        if (c[chance] < 99.5f && r (3) * 100.0 >= c[chance]) return false;
        const int sp = std::clamp ((int) c[speed], 0, 4);
        double semis = 0.0;
        if (c[tuneRnd] > 0.5f) semis = (double) std::lround ((r (5) * 2.0 - 1.0) * c[tuneRnd]);
        ov.rateMul *= speedMul (sp) * std::exp2 (semis / 12.0);
        if (sp == 4) ov.brake = std::min (ov.brake, std::exp (std::log (0.05) / std::max (64.0, gapS)));
        switch ((int) c[dir]) { case 1: if (alt & 1) ov.flip = ! ov.flip; break; case 2: if (r (7) < 0.5) ov.flip = ! ov.flip; break; default: break; }
        if (c[startRnd] > 0.5f) ov.startShift = std::min (0.9, ov.startShift + c[startRnd] / 100.0 * r (9));
        ratchetOut = std::clamp ((int) c[ratchet], 0, 3);
        const int tf = (int) c[trackFx];
        fxOut = tf == 0 ? -1.0f : tf == 1 ? 0.0f : (r (13) < 0.5 ? 1.0f : 0.0f);
        return true;
    }
}

namespace slicer
{
    constexpr int numZones = 16;
    constexpr int zoneParams = 12;
    enum ZoneSlot { zStart = 0, zEnd, zTune, zLevel, zPan, zAttack, zRelease, zCutoff, zReso, zMode, zReverse, zSync };
    enum GlobalSlot { gLevel = numZones * zoneParams, gVelAmp, gFilterType, gChoke,
                      gSliceCount, gSlicePage, gRetrig, gRetrigTime, numSlots };

    /** Découpes égales (v0.15) : 0 = zones libres (Début / Fin de chaque zone), sinon 2 à 128 parts. */
    inline int sliceCountOf (float v) noexcept { static constexpr int c[8] { 0, 2, 4, 8, 16, 32, 64, 128 }; return c[std::clamp ((int) v, 0, 7)]; }
    /** Redéclenchement : nombre de coups et écart (en noires). */
    inline int retrigCountOf (float v) noexcept { static constexpr int c[8] { 1, 2, 3, 4, 6, 8, 12, 16 }; return c[std::clamp ((int) v, 0, 7)]; }
    inline double retrigQuarters (float v) noexcept { static constexpr double q[6] { 1.0 / 16, 1.0 / 8, 1.0 / 6, 1.0 / 4, 1.0 / 2, 1.0 }; return q[std::clamp ((int) v, 0, 5)]; }

    inline std::string zoneId (int z, const char* name) { return "z" + std::string (z < 9 ? "0" : "") + std::to_string (z + 1) + "_" + name; }

    inline const ModuleDesc& desc()
    {
        static const ModuleDesc d = []
        {
            ModuleDesc m;
            m.type = "sampler";
            m.name = "Cutsample";
            m.family = "Sampler";
            m.principle = "16 zones sur les pads, d\xC3\xA9" "coupage automatique, calage au tempo (moteur StemSampler Pro)";
            m.drumKit = true;
            for (int z = 0; z < numZones; ++z)
            {
                const auto a = (float) z / numZones * 100.0f, b = (float) (z + 1) / numZones * 100.0f;
                m.params.push_back (P (zoneId (z, "start"), "D\xC3\xA9" "but", "%", 0, 100, a));
                m.params.push_back (P (zoneId (z, "end"), "Fin", "%", 0, 100, b));
                m.params.push_back (P (zoneId (z, "tune"), "Accord", "dt", -24, 24, 0));
                m.params.push_back (P (zoneId (z, "level"), "Niveau", "dB", -48, 6, 0));
                m.params.push_back (P (zoneId (z, "pan"), "Panoramique", "pan", -100, 100, 0));
                m.params.push_back (P (zoneId (z, "attack"), "Attaque", "ms", 0.1f, 2000, 0.5f, 0.3f));
                m.params.push_back (P (zoneId (z, "release"), "Rel\xC3\xA2" "chement", "ms", 2, 5000, 30, 0.3f));
                m.params.push_back (P (zoneId (z, "cutoff"), "Coupure", "Hz", 20, 20000, 20000, 0.3f));
                m.params.push_back (P (zoneId (z, "reso"), "R\xC3\xA9sonance", "%", 0, 100, 0));
                m.params.push_back (C (zoneId (z, "mode"), "Mode", { "Coup unique", "Porte", "Boucle" }));
                m.params.push_back (C (zoneId (z, "reverse"), "Invers\xC3\xA9", { "Non", "Oui" }));
                m.params.push_back (C (zoneId (z, "sync"), "Calage tempo", { "Non", "1/4", "1/2", "1 mes.", "2 mes.", "4 mes." }));
                SectionDesc s;
                s.id = "zone" + std::to_string (z + 1);
                s.name = "Zone " + std::to_string (z + 1);
                s.visual = "zone";
                for (auto* id : { "start", "end", "tune", "level", "pan", "attack", "release", "cutoff", "reso", "mode", "reverse", "sync" })
                    s.params.push_back (zoneId (z, id));
                s.tab = "osc";
                m.sections.push_back (s);
                m.padNames.push_back ("Zone " + std::to_string (z + 1));
                m.padKinds.push_back ("sample");
            }
            m.params.push_back (P ("level", "Niveau", "dB", -24, 6, 0));
            m.params.push_back (P ("velamp", "V\xC3\xA9l. ampli", "%", 0, 100, 60));
            m.params.push_back (C ("ftype", "Filtre", { "Passe-bas", "Passe-bande", "Passe-haut" }));
            m.params.push_back (C ("choke", "Pads", { "Ind\xC3\xA9pendants", "Un \xC3\xA0 la fois" }));
            // découpes égales : les 16 pads jouent les parts 1 à 16, 17 à 32… selon la page (verrouillable par pas)
            m.params.push_back (C ("slicecnt", "D\xC3\xA9" "coupes", { "Zones libres", "2", "4", "8", "16", "32", "64", "128" }));
            m.params.push_back (C ("slicepage", "Page", { "1-16", "17-32", "33-48", "49-64", "65-80", "81-96", "97-112", "113-128" }));
            m.params.push_back (C ("retrig", "Red\xC3\xA9" "cl.", { "Non", "2", "3", "4", "6", "8", "12", "16" }));
            m.params.push_back (C ("rtim", "\xC3\x89" "cart red\xC3\xA9" "cl.", { "1/64", "1/32", "1/16T", "1/16", "1/8", "1/4" }, 1));
            m.sections.insert (m.sections.begin(), SectionDesc { "slices", "D\xC3\xA9" "coupes et red\xC3\xA9" "clenchement", "global", { "slicecnt", "slicepage", "retrig", "rtim" }, "global" });
            m.sections.insert (m.sections.begin(), SectionDesc { "global", "Global", "global", { "level", "velamp", "ftype", "choke" }, "global" });
            // 13 déc. 2026 (Henrico) : comme les batteries — un effet par zone et ses envois A et B vers les effets
            // de la piste (placés avant l'Orbitorium, qui reste à la fin ; projets 1.7 inchangés, sans effet ni envoi)
            for (int z = 0; z < numZones; ++z)
            {
                m.params.push_back (C (zoneId (z, "fx"), "Effet de la zone", { "Aucun", "Saturation", "Passe-bas", "Passe-haut", "Compression", "R\xC3\xA9" "duction de bits" }));
                m.params.push_back (P (zoneId (z, "fxAmt"), "Quantit\xC3\xA9", "%", 0, 100, 50));
                m.params.push_back (P (zoneId (z, "fxTone"), "Tonalit\xC3\xA9", "%", 0, 100, 50));
                m.params.push_back (P (zoneId (z, "sendA"), "Envoi A", "%", 0, 100, 0));
                m.params.push_back (P (zoneId (z, "sendB"), "Envoi B", "%", 0, 100, 0));
                SectionDesc s;
                s.id = "zonefx" + std::to_string (z + 1);
                s.name = "Zone " + std::to_string (z + 1);
                s.visual = "padfx";
                s.tab = "padfx";
                for (auto* id : { "fx", "fxAmt", "fxTone", "sendA", "sendB" }) s.params.push_back (zoneId (z, id));
                m.sections.push_back (s);
            }
            card::addParams (m, numZones);
            // 13 déc. 2026 (Henrico : « qu'elle soit au tempo ») : tout l'échantillon calé sur 1/2 à 8 mesures
            m.params.push_back (C ("loopsync", "Boucle au tempo", { "Non", "1/2 mes.", "1 mes.", "2 mes.", "4 mes.", "8 mes." }));
            // 12 déc. 2026 (Henrico) : Orbitorium des découpes — l'Orbitorium rythmique, chaque orbite jouant une
            // découpe, et ses jeux de découpe (réglages à la fin : projets plus anciens à l'arrêt, inchangés)
            orbi::addDrumAll (m);
            orbi::addSliceParams (m);
            return m;
        }();
        return d;
    }
}

/** 12 déc. 2026 : façon de jouer un coup (Orbitorium des découpes) ; par défaut, la zone telle qu'elle est réglée. */
class SlicerZone
{
public:
    void prepare (double s) noexcept { sr = s; reset(); }
    void reset() noexcept { for (auto& h : heads) { h.player.stop(); h.env = 0.0; } fl.reset(); fr.reset(); }
    void setSample (const SampleBuffer* s) noexcept { for (auto& h : heads) h.player.setSample (s); }
    bool hasSample() const noexcept { return heads[0].player.hasSample(); }
    bool isActive() const noexcept { return heads[0].player.isActive() || heads[1].player.isActive(); }

    void trigger (float velocity, const float* z, double velSens, const SliceOv& ov = {}) noexcept
    {
        if (! hasSample()) return;
        // la tête en cours s'efface en 3 ms : pas de clic au redéclenchement
        heads[1] = heads[0];
        heads[1].releasing = true;
        heads[1].fast = true;
        auto& h = heads[0];
        SamplePlayer::Region r;
        r.start = z[slicer::zStart] / 100.0;
        r.end = z[slicer::zEnd] / 100.0;
        // 13 déc. 2026 (Henrico : « pas de découpes vides ») : début après la fin → remis dans l'ordre ; une découpe
        // garde au moins 30 ms d'échantillon (début et fin trop proches → la fin est repoussée)
        if (r.end < r.start) std::swap (r.start, r.end);
        const auto minFrac = h.player.length() > 1 ? std::min (1.0, 0.03 * h.player.fileRate() / (double) h.player.length()) : 0.0;
        if (r.end - r.start < minFrac) { r.end = std::min (1.0, r.start + minFrac); r.start = std::max (0.0, r.end - minFrac); }
        if (ov.startShift > 0.0 || ov.endShift > 0.0)   // début et fin déplacés (à l'envers, la fin devient l'attaque)
        {
            const auto len = r.end - r.start;
            auto a = std::clamp (ov.startShift, 0.0, 0.9), b = std::clamp (ov.endShift, 0.0, 0.9);
            if (a + b > 0.9) { const auto k = 0.9 / (a + b); a *= k; b *= k; }
            r.start += len * a; r.end -= len * b;
        }
        r.loopStart = r.start; r.loopEnd = r.end;
        r.loop = (int) z[slicer::zMode] == 2 ? SamplePlayer::loopForward : SamplePlayer::noLoop;
        r.reverse = (z[slicer::zReverse] > 0.5f) != ov.flip;
        h.player.start (r);
        h.env = 0.0;
        h.releasing = false;
        h.fast = false;
        h.rateMul = ov.rateMul; h.brake = ov.brake; h.gateLeft = ov.gateSamples;
        h.gain = velocityGain (velocity, velSens);
    }

    void release (const float* z) noexcept
    {
        if ((int) z[slicer::zMode] != 0) heads[0].releasing = true; // porte et boucle : relâchement à la fin de la note
    }

    void choke() noexcept { for (auto& h : heads) { h.releasing = true; h.fast = true; } }

    void render (float* L, float* R, int n, const float* z, int filterType, double gain, double bpm) noexcept
    {
        if (! isActive()) return;
        const auto lenFrac = std::max (1.0e-4, std::abs (z[slicer::zEnd] - z[slicer::zStart]) / 100.0);
        auto rate = heads[0].player.fileRate() / sr * fastExp2 (z[slicer::zTune] / 12.0);
        static constexpr double beats[6] { 0.0, 1.0, 2.0, 4.0, 8.0, 16.0 };
        const auto sync = std::clamp ((int) z[slicer::zSync], 0, 5);
        if (sync == 0 && loopBeats > 0.0 && bpm > 0.0 && heads[0].player.length() > 1)
        {
            // 13 déc. 2026 : boucle au tempo — tout l'échantillon dure le nombre de mesures choisi (rééchantillonnage) ;
            // 16 découpes égales d'une boucle d'une mesure = 16 doubles croches justes. L'accord de la zone s'ajoute.
            rate = (double) heads[0].player.length() / std::max (1.0, loopBeats * 60.0 / bpm * sr) * fastExp2 (z[slicer::zTune] / 12.0);
        }
        if (sync > 0 && bpm > 0.0)
        {
            // la zone dure exactement le nombre de temps choisi (rééchantillonnage)
            const auto zoneSamples = lenFrac * (double) heads[0].player.length();
            const auto targetSamples = beats[sync] * 60.0 / bpm * sr;
            rate = zoneSamples / std::max (1.0, targetSamples);
        }
        const auto atk = 1.0 - std::exp (-1.0 / std::max (1.0, z[slicer::zAttack] * 0.001 * sr));
        const auto rel = std::exp (std::log (0.001) / std::max (1.0, z[slicer::zRelease] * 0.001 * sr));
        const auto fastRel = std::exp (std::log (0.001) / (0.003 * sr));
        const auto lvl = gain * (z[slicer::zLevel] <= -47.9f ? 0.0 : dbToGain (z[slicer::zLevel]));
        const auto pan = z[slicer::zPan] / 100.0;
        const auto gl = lvl * std::min (1.0, 1.0 - pan), gr = lvl * std::min (1.0, 1.0 + pan);
        const bool filtered = z[slicer::zCutoff] < 19900.0f || z[slicer::zReso] > 0.5f || filterType != 0;
        SvfCoefs c;
        if (filtered) c.set (z[slicer::zCutoff], z[slicer::zReso] / 100.0, sr);

        for (int i = 0; i < n; ++i)
        {
            double sl = 0.0, sr2 = 0.0;
            for (auto& h : heads)
            {
                if (! h.player.isActive()) continue;
                double l, r;
                h.player.next (rate * h.rateMul, l, r);
                if (h.brake < 1.0) h.rateMul = std::max (0.03, h.rateMul * h.brake);   // freinage (platine qu'on arrête)
                if (h.gateLeft >= 0.0 && ! h.releasing && (h.gateLeft -= 1.0) < 0.0) h.releasing = true; // durée de la note : fin par le fondu de sortie de la zone
                if (h.releasing) h.env *= h.fast ? fastRel : rel;
                else h.env += (1.0 - h.env) * atk;
                sl += l * h.env * h.gain;
                sr2 += r * h.env * h.gain;
                if (h.releasing && h.env < 1.0e-4) h.player.stop();
            }
            if (filtered)
            {
                const auto ol = fl.process (sl, c), orr = fr.process (sr2, c);
                sl = filterType == 0 ? ol.low : (filterType == 1 ? ol.band : ol.high);
                sr2 = filterType == 0 ? orr.low : (filterType == 1 ? orr.band : orr.high);
            }
            L[i] += (float) (sl * gl);
            R[i] += (float) (sr2 * gr);
        }
    }

private:
public:
    double loopBeats = 0.0;   // 13 déc. 2026 : boucle au tempo (0 = non), en temps, réglée par le sampler
private:
    struct Head { SamplePlayer player; double env = 0.0, gain = 1.0, rateMul = 1.0, brake = 1.0, gateLeft = -1.0; bool releasing = false, fast = false; };
    std::array<Head, 2> heads;
    StateFilter fl, fr;
    double sr = 48000.0;
};

class SlicerSampler final : public Instrument
{
public:
    const ModuleDesc& desc() const noexcept override { return slicer::desc(); }
    void prepare (double s, int) override
    {
        sr = s; for (auto& z : zones) z.prepare (s);
        orbiHost.bind (slicer::desc());
        slBase = slicer::desc().indexOf ("ob1slmode");
        slSeed = slicer::desc().indexOf ("orbislseed");
        cardBase = slicer::desc().indexOf ("z01_speed"); prioIdx = slicer::desc().indexOf ("slprio");
        sl2Base = slicer::desc().indexOf ("ob1slofs");
        hitsBase = slicer::desc().indexOf ("ob1hits");
        orbiOn = slicer::desc().indexOf ("orbion");
        zfxBase = slicer::desc().indexOf ("z01_fx");
        loopIdx = slicer::desc().indexOf ("loopsync");
        for (auto& f : zfxL) f.prepare (s);
        for (auto& f : zfxR) f.prepare (s);
    }
    void reset() noexcept override
    {
        for (auto& z : zones) z.reset();
        retrigLeft.fill (0); sliced.fill (false); hitCount.fill (0); fxGate = 1.0f; cardCnt.fill (0);
        for (auto& f : zfxL) f.reset();
        for (auto& f : zfxR) f.reset();
    }
    bool hasPadSends() const noexcept override { return true; }
    void setPadSendBuses (float* aL, float* aR, float* bL, float* bR) noexcept override { busAL = aL; busAR = aR; busBL = bL; busBR = bR; }
    void setPosition (double ppq, bool playing) noexcept override
    {
        if (playing && ! wasPlaying) { hitCount.fill (0); cardCnt.fill (0); }   // le hasard figé et la « Suite » repartent du début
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

    void setSample (int index, const SampleBuffer* s) noexcept override
    {
        if (index < 0 || index >= slicer::numZones) return;
        samples[(size_t) index] = s;
        for (int z = 0; z < slicer::numZones; ++z)
        {
            const auto* src = samples[(size_t) z] != nullptr ? samples[(size_t) z] : samples[0];
            zones[(size_t) z].setSample (src);
        }
    }

    void noteOn (int pad, float velocity) noexcept override
    {
        if (pad < 0 || pad >= slicer::numZones || params == nullptr) return;
        if (! regionFor (pad, params)) return;              // part au-delà du nombre de découpes : rien
        if (! voiceGate (pad, params)) return;              // 13 déc. 2026 : un à la fois (priorité) ou groupes de coupure
        // 13 déc. 2026 : la carte de la découpe (chance, vitesse, sens, hauteur et début au hasard, porte,
        // répétitions, effets de piste), sur une double croche
        SliceOv ov;
        int rat = 0; float fxo = -1.0f;
        const double sixteenth = sr * 15.0 / std::max (40.0, bpm);
        const auto cnt = cardCnt[(size_t) pad]++;
        const auto seed = (std::uint64_t) (slSeed >= 0 ? (int) params[slSeed] : 0);
        const auto rnd = [&] (int salt) { return orbi::hash01 ((seed * 1000003ULL + (std::uint64_t) pad * 104729ULL + (std::uint64_t) salt) * 2654435761ULL + cnt * 977ULL); };
        if (! card::apply (cardOf (pad, params), ov, sixteenth, sixteenth * 4.0, (int) zoneP[(size_t) pad][slicer::zMode], false, cnt, rnd, rat, fxo)) return;
        if (fxo >= 0.0f) fxGate = fxo;
        { lastSlice.store ((int) pad, std::memory_order_relaxed); sliceStarts.fetch_add (1, std::memory_order_relaxed); zones[(size_t) pad].trigger (velocity, zoneP[(size_t) pad].data(), params[slicer::gVelAmp] / 100.0, ov); }
        // redéclenchement : la même part rejouée N fois, à l'écart choisi (calé sur le tempo)
        const auto count = slicer::retrigCountOf (params[slicer::gRetrig]);
        retrigLeft[(size_t) pad] = count - 1;
        retrigVel[(size_t) pad] = velocity;
        retrigWait[(size_t) pad] = retrigInterval (params);
        retrigOv[(size_t) pad] = ov; retrigGap[(size_t) pad] = 0.0; retrigStartRnd[(size_t) pad] = 0.0; retrigEndRnd[(size_t) pad] = 0.0;
        if (rat > 0 && rat + 1 > count)
        {
            retrigLeft[(size_t) pad] = rat;
            retrigGap[(size_t) pad] = std::max (16.0, sixteenth / (rat + 1));
            retrigWait[(size_t) pad] = retrigGap[(size_t) pad];
        }
    }
    void noteOff (int pad) noexcept override
    {
        if (pad < 0 || pad >= slicer::numZones || params == nullptr) return;
        zones[(size_t) pad].release (zoneP[(size_t) pad].data());
    }
    void allNotesOff() noexcept override { for (auto& z : zones) z.choke(); retrigLeft.fill (0); }
    void setTempo (double b) noexcept override { bpm = b; }

    void render (float* L, float* R, int n, const float* p) noexcept override
    {
        params = p;
        // 12 déc. 2026 : les orbites déclenchent les découpes au début du bloc (avant le rendu), avec leurs jeux
        orbiHost.runK (p, n, sr, bpm, [this, p] (int k, int pad, float v, double gap) { orbiHit (p, k, pad, v, gap); });
        // porte d'effet : seulement si une orbite qui joue a « Effets de piste » sur Non ou Hasard
        bool gating = false;
        // 13 déc. 2026 : une carte de découpe qui choisit « Effets de piste » Non ou Hasard ouvre aussi la porte
        if (cardsOn (p))
            for (int z = 0; z < slicer::numZones && ! gating; ++z) gating = p[cardBase + z * card::numFields + card::trackFx] > 0.5f;
        if (orbiOn >= 0 && p[orbiOn] > 0.5f && slBase >= 0 && hitsBase >= 0)
            for (int k = 0; k < orbi::numOrbits && ! gating; ++k)
                gating = p[hitsBase + k * orbiStride()] > 0.5f && p[slBase + k * orbi::slice::numFields + orbi::slice::fx] > 0.5f;
        internalFxGate = gating ? fxGate : -1.0f;
        const auto gain = dbToGain (p[slicer::gLevel]);
        const auto ft = std::clamp ((int) p[slicer::gFilterType], 0, 2);
        // réglages des zones (la part choisie au déclenchement remplace Début / Fin en mode découpes)
        for (int z = 0; z < slicer::numZones; ++z)
        {
            auto& zp = zoneP[(size_t) z];
            std::copy (p + z * slicer::zoneParams, p + (z + 1) * slicer::zoneParams, zp.begin());
            if (sliced[(size_t) z]) { zp[slicer::zStart] = partStart[(size_t) z]; zp[slicer::zEnd] = partEnd[(size_t) z]; }
        }
        // le bloc est coupé aux redéclenchements (au sample près)
        int pos = 0;
        while (pos < n)
        {
            int len = n - pos;
            for (int z = 0; z < slicer::numZones; ++z)
                if (retrigLeft[(size_t) z] > 0) len = std::min (len, std::max (1, (int) std::ceil (retrigWait[(size_t) z])));
            for (int z = 0; z < slicer::numZones; ++z) renderZone (z, L + pos, R + pos, pos, len, ft, gain);
            pos += len;
            for (int z = 0; z < slicer::numZones; ++z)
            {
                if (retrigLeft[(size_t) z] <= 0) continue;
                retrigWait[(size_t) z] -= len;
                if (retrigWait[(size_t) z] > 0.5) continue;
                --retrigLeft[(size_t) z];
                retrigWait[(size_t) z] += retrigGap[(size_t) z] > 0.0 ? retrigGap[(size_t) z] : retrigInterval (p);
                auto ov = retrigOv[(size_t) z];
                const auto rs = retrigSeed[(size_t) z] + (std::uint64_t) retrigLeft[(size_t) z] * 40503ULL;
                if (retrigStartRnd[(size_t) z] > 0.0)   // chaque répétition tire son propre début et sa fin (hasard figé)
                    ov.startShift = retrigStartOfs[(size_t) z] + retrigStartRnd[(size_t) z] * orbi::hash01 (rs);
                if (retrigEndRnd[(size_t) z] > 0.0)
                    ov.endShift = retrigEndOfs[(size_t) z] + retrigEndRnd[(size_t) z] * orbi::hash01 (rs + 7ULL);
                { lastSlice.store ((int) z, std::memory_order_relaxed); sliceStarts.fetch_add (1, std::memory_order_relaxed); zones[(size_t) z].trigger (retrigVel[(size_t) z], zoneP[(size_t) z].data(), p[slicer::gVelAmp] / 100.0, ov); }
            }
        }
    }

    bool isActive() const noexcept override
    {
        for (const auto& z : zones) if (z.isActive()) return true;
        for (auto r : retrigLeft) if (r > 0) return true;
        return false;
    }

private:
    /** 13 déc. 2026 : une zone, avec son effet et ses envois. Sans effet ni envoi : directement dans la piste. */
    void renderZone (int z, float* L, float* R, int pos, int len, int ft, double gain) noexcept
    {
        const float* fx = zfxBase >= 0 && params != nullptr ? params + zfxBase + z * 5 : nullptr;
        const int type = fx != nullptr ? std::clamp ((int) fx[0], 0, (int) PadFx::numTypes - 1) : 0;
        const float ga = fx != nullptr && busAL != nullptr ? fx[3] / 100.0f : 0.0f, gb = fx != nullptr && busBL != nullptr ? fx[4] / 100.0f : 0.0f;
        auto& zn = zones[(size_t) z];
        { static constexpr double lb[6] { 0.0, 2.0, 4.0, 8.0, 16.0, 32.0 }; zn.loopBeats = loopIdx >= 0 && params != nullptr ? lb[std::clamp ((int) params[loopIdx], 0, 5)] : 0.0; }
        if (type == 0 && ga <= 0.0f && gb <= 0.0f) { zn.render (L, R, len, zoneP[(size_t) z].data(), ft, gain, bpm); return; }
        if (! zn.isActive()) return;
        for (int at = 0; at < len; at += zfxChunk)
        {
            const int k = std::min (zfxChunk, len - at);
            std::fill (zl.begin(), zl.begin() + k, 0.0f); std::fill (zr.begin(), zr.begin() + k, 0.0f);
            zn.render (zl.data(), zr.data(), k, zoneP[(size_t) z].data(), ft, gain, bpm);
            if (type != 0)
            {
                zfxL[(size_t) z].process (zl.data(), k, type, fx[1] / 100.0, fx[2] / 100.0);
                zfxR[(size_t) z].process (zr.data(), k, type, fx[1] / 100.0, fx[2] / 100.0);
            }
            for (int i = 0; i < k; ++i)
            {
                L[at + i] += zl[(size_t) i]; R[at + i] += zr[(size_t) i];
                if (ga > 0.0f) { busAL[pos + at + i] += zl[(size_t) i] * ga; busAR[pos + at + i] += zr[(size_t) i] * ga; }
                if (gb > 0.0f) { busBL[pos + at + i] += zl[(size_t) i] * gb; busBR[pos + at + i] += zr[(size_t) i] * gb; }
            }
        }
    }
    static constexpr int zfxChunk = 256;
    std::array<float, zfxChunk> zl {}, zr {};
    std::array<PadFx, slicer::numZones> zfxL, zfxR;
    float* busAL = nullptr; float* busAR = nullptr; float* busBL = nullptr; float* busBR = nullptr;
    int zfxBase = -1;

    /** Écart entre les réglages de deux orbites dans la description (« ob1… » puis « ob2… » : même pas). */
    int orbiStride() const noexcept
    {
        static const int st = [] { const auto& d = slicer::desc(); return d.indexOf ("ob2hits") - d.indexOf ("ob1hits"); }();
        return st;
    }

    /** Un coup de l'Orbitorium : choisit la découpe et sa façon d'être jouée (jeux de l'orbite k), puis la lance. */
    void orbiHit (const float* p, int k, int pad, float vel, double gapSec) noexcept
    {
        if (k < 0 || k >= orbi::numOrbits || slBase < 0) { noteOn (pad, vel); return; } // variation d'ensemble : telle quelle
        namespace S = orbi::slice;
        const float* o = p + slBase + k * S::numFields;
        const auto cnt = hitCount[(size_t) k]++;
        const auto seed = (std::uint64_t) (slSeed >= 0 ? (int) p[slSeed] : 0);
        const auto rnd = [&] (int salt) { return orbi::hash01 ((seed * 1000003ULL + (std::uint64_t) k * 7919ULL + (std::uint64_t) salt) * 2654435761ULL + (std::uint64_t) cnt); };
        // découpes jouables : les 16 zones, ou les parts de la page en mode découpes
        const auto count = slicer::sliceCountOf (p[slicer::gSliceCount]);
        const int N = count == 0 ? slicer::numZones : std::clamp (count - std::clamp ((int) p[slicer::gSlicePage], 0, 7) * 16, 1, 16);
        int s = pad;
        switch ((int) o[S::mode])
        {
            case 1: s = (pad + (int) (cnt % (std::uint64_t) N)) % N; break;                             // suite
            case 2: s = std::min (N - 1, (int) (rnd (11) * N)); break;                                    // hasard figé
            case 3:                                                                                        // mélangeur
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
        if (spd == 4) ov.brake = std::exp (std::log (0.05) / gapS);                // freinage : presque arrêtée au coup suivant
        if (o[S::gate] < 99.5f) ov.gateSamples = gapS * o[S::gate] / 100.0;
        // début déplacé : fixe + au hasard figé (le bégaiement retire un début à chaque répétition)
        double ofs = 0.0, ornd = 0.0, eofs = 0.0, ernd = 0.0;
        if (sl2Base >= 0)
        {
            const float* o2 = p + sl2Base + k * S::numFields2;
            ofs = o2[S::startOfs] / 100.0; ornd = o2[S::startRnd] / 100.0;
            eofs = o2[S::endOfs] / 100.0; ernd = o2[S::endRnd] / 100.0;
        }
        ov.startShift = std::min (0.9, ofs + ornd * rnd (67));
        ov.endShift = std::min (0.9, eofs + ernd * rnd (74));
        // effets de piste : ce coup ouvre (Oui) ou ferme (Non) l'entrée des inserts
        const auto fxm = (int) o[S::fx];
        fxGate = fxm == 0 ? 1.0f : fxm == 1 ? 0.0f : (rnd (51) < 0.5 ? 1.0f : 0.0f);
        // lance la découpe (comme noteOn, avec ses jeux)
        if (s < 0 || s >= slicer::numZones) return;
        if (! regionFor (s, p)) return;
        if (! voiceGate (s, p)) return;
        // 13 déc. 2026 : la carte de la découpe s'ajoute aux variations de l'orbite
        int rat = 0; float fxo = -1.0f;
        {
            const auto cc = cardCnt[(size_t) s]++;
            const auto rc = [&] (int salt) { return orbi::hash01 ((seed * 1000003ULL + (std::uint64_t) s * 104729ULL + (std::uint64_t) salt) * 2654435761ULL + cc * 977ULL); };
            if (! card::apply (cardOf (s, p), ov, gapS, sr * 60.0 / std::max (40.0, bpm), (int) zoneP[(size_t) s][slicer::zMode], true, cc, rc, rat, fxo)) return;
            if (fxo >= 0.0f) fxGate = fxo;
        }
        { lastSlice.store ((int) s, std::memory_order_relaxed); sliceStarts.fetch_add (1, std::memory_order_relaxed); zones[(size_t) s].trigger (vel, zoneP[(size_t) s].data(), p[slicer::gVelAmp] / 100.0, ov); }
        const auto st = std::max (std::clamp ((int) o[S::stutter], 0, 3), rat);
        retrigVel[(size_t) s] = vel;
        retrigOv[(size_t) s] = ov;
        retrigStartOfs[(size_t) s] = ofs; retrigStartRnd[(size_t) s] = ornd;
        retrigEndOfs[(size_t) s] = eofs; retrigEndRnd[(size_t) s] = ernd;
        retrigSeed[(size_t) s] = (seed * 1000003ULL + (std::uint64_t) k * 7919ULL) * 2654435761ULL + cnt * 977ULL + 67ULL;
        if (st > 0)
        {
            const auto times = st + 1;                     // ×2, ×3, ×4 : coups répétés dans l'écart
            retrigLeft[(size_t) s] = times - 1;
            retrigGap[(size_t) s] = std::max (16.0, gapS / times);
        }
        else
        {
            retrigLeft[(size_t) s] = slicer::retrigCountOf (p[slicer::gRetrig]) - 1;
            retrigGap[(size_t) s] = 0.0;
        }
        retrigWait[(size_t) s] = retrigGap[(size_t) s] > 0.0 ? retrigGap[(size_t) s] : retrigInterval (p);
    }

    /** Part jouée par un pad. Zones libres : Début / Fin de la zone ; découpes : part (page × 16 + pad) sur N. */
    bool regionFor (int pad, const float* p) noexcept
    {
        auto& zp = zoneP[(size_t) pad];
        std::copy (p + pad * slicer::zoneParams, p + (pad + 1) * slicer::zoneParams, zp.begin());
        const auto count = slicer::sliceCountOf (p[slicer::gSliceCount]);
        sliced[(size_t) pad] = count > 0;
        if (count == 0) return true;
        const auto idx = std::clamp ((int) p[slicer::gSlicePage], 0, 7) * 16 + pad;
        if (idx >= count) { sliced[(size_t) pad] = false; return false; }
        partStart[(size_t) pad] = (float) idx * 100.0f / (float) count;
        partEnd[(size_t) pad] = (float) (idx + 1) * 100.0f / (float) count;
        zp[slicer::zStart] = partStart[(size_t) pad]; zp[slicer::zEnd] = partEnd[(size_t) pad];
        return true;
    }
    double retrigInterval (const float* p) const noexcept
    {
        return std::max (16.0, slicer::retrigQuarters (p[slicer::gRetrigTime]) * 60.0 / std::max (20.0, bpm) * sr);
    }

    std::array<SlicerZone, slicer::numZones> zones;
    std::array<const SampleBuffer*, slicer::numZones> samples {};
    std::array<std::array<float, slicer::zoneParams>, slicer::numZones> zoneP {};
    std::array<bool, slicer::numZones> sliced {};
    std::array<float, slicer::numZones> partStart {}, partEnd {}, retrigVel {};
    std::array<int, slicer::numZones> retrigLeft {};
    std::array<double, slicer::numZones> retrigWait {};
    const float* params = nullptr; // réglages du dernier bloc (le moteur appelle render avant les notes suivantes)
    double sr = 48000.0, bpm = 120.0;
    // 12 déc. 2026 : Orbitorium des découpes
    orbi::DrumHost orbiHost;
    std::array<SliceOv, slicer::numZones> retrigOv {};
    std::array<double, slicer::numZones> retrigGap {};       // écart du bégaiement (échantillons ; 0 : celui du réglage)
    std::array<std::uint64_t, orbi::numOrbits> hitCount {};  // coups de chaque orbite depuis le départ de la lecture
    std::atomic<int> lastSlice { -1 }, sliceStarts { 0 };   // 13 déc. 2026 : découpe jouée (pour l'écran)
    int slBase = -1, slSeed = -1, hitsBase = -1, orbiOn = -1, sl2Base = -1, cardBase = -1, loopIdx = -1;
    std::array<std::uint64_t, slicer::numZones> cardCnt {};
    // 13 déc. 2026 (Henrico) : la carte de jeu (vitesse, répétitions, chance, hasard, porte, groupe, priorité) ne
    // s'applique que l'Orbitorium allumé ; éteint, les zones jouent leurs réglages d'échantillon, tels quels
    bool cardsOn (const float* p) const noexcept { return cardBase >= 0 && p != nullptr && orbiOn >= 0 && p[orbiOn] > 0.5f; }
    const float* cardOf (int z, const float* p) const noexcept { return cardsOn (p) ? p + cardBase + z * card::numFields : nullptr; }
    int prioIdx = -1;
    bool voiceGate (int s, const float* p) noexcept
    {
        return card::voice (s, slicer::numZones, p[slicer::gChoke] > 0.5f, prioIdx >= 0 && cardsOn (p) ? (int) p[prioIdx] : 0,
                            [this] (int z) { return zones[(size_t) z].isActive(); },
                            [this, p] (int z) { const float* c = cardOf (z, p); return c != nullptr ? (int) c[card::group] : 0; },
                            [this] (int z) { zones[(size_t) z].choke(); retrigLeft[(size_t) z] = 0; });
    }
    std::array<double, slicer::numZones> retrigStartOfs {}, retrigStartRnd {}, retrigEndOfs {}, retrigEndRnd {}; // début et fin des répétitions
    std::array<std::uint64_t, slicer::numZones> retrigSeed {};
    float fxGate = 1.0f;
    bool wasPlaying = false;
};

//==============================================================================
namespace keys
{
    enum Slot
    {
        voices = 0, glide, level, velAmp, pan, tune, fine, root,
        start, end, loopMode, loopStart, loopEnd, reverse,
        aA, aD, aS, aR,
        fType, cutoff, reso, envAmt, keytrack, velFilter, fA, fD, fS, fR,
        trigMode,                       // v0.15 : note tenue (porte) ou en une fois (coup unique)
        numSlots
    };

    inline const ModuleDesc& desc()
    {
        static const ModuleDesc d = []
        {
            ModuleDesc m;
            m.type = "keys";
            m.name = "Chromasample";
            m.family = "Sampler";
            m.principle = "Un \xC3\xA9" "chantillon jou\xC3\xA9 sur tout le clavier, boucles, enveloppes d'ampli et de filtre (moteur StemSampler Pro)";
            m.params = {
                I ("voices", "Voix", "", 1, 8, 8),
                P ("glide", "Portamento", "ms", 0, 2000, 0, 0.4f),
                P ("level", "Niveau", "dB", -24, 6, 0),
                P ("velamp", "V\xC3\xA9l. ampli", "%", 0, 100, 50),
                P ("pan", "Panoramique", "pan", -100, 100, 0),
                P ("tune", "Accord", "dt", -24, 24, 0),
                P ("fine", "Fin", "ct", -50, 50, 0),
                I ("root", "Note de base", "note", 24, 96, 60),
                P ("start", "D\xC3\xA9" "but", "%", 0, 100, 0),
                P ("end", "Fin", "%", 0, 100, 100),
                C ("loop", "Boucle", { "Non", "Avant", "Aller-retour" }),
                P ("loopstart", "D\xC3\xA9" "but boucle", "%", 0, 100, 0),
                P ("loopend", "Fin boucle", "%", 0, 100, 100),
                C ("reverse", "Invers\xC3\xA9", { "Non", "Oui" }),
                P ("aa", "Attaque", "ms", 0.5f, 10000, 1, 0.3f), P ("ad", "D\xC3\xA9" "clin", "ms", 5, 10000, 1000, 0.3f),
                P ("as", "Maintien", "%", 0, 100, 100), P ("ar", "Rel\xC3\xA2" "chement", "ms", 5, 10000, 200, 0.3f),
                C ("ftype", "Filtre", { "Passe-bas", "Passe-bande", "Passe-haut" }),
                P ("cutoff", "Coupure", "Hz", 20, 20000, 20000, 0.3f),
                P ("reso", "R\xC3\xA9sonance", "%", 0, 100, 0),
                P ("envamt", "Enveloppe", "%", -100, 100, 0),
                P ("keytrack", "Suivi clavier", "%", 0, 100, 0),
                P ("velfilter", "V\xC3\xA9l. filtre", "%", 0, 100, 0),
                P ("fa", "Attaque", "ms", 0.5f, 10000, 2, 0.3f), P ("fd", "D\xC3\xA9" "clin", "ms", 5, 10000, 500, 0.3f),
                P ("fs", "Maintien", "%", 0, 100, 0), P ("fr", "Rel\xC3\xA2" "chement", "ms", 5, 10000, 300, 0.3f),
                C ("trigmode", "Lecture", { "Tant que tenue", "En une fois" }),
            };
            m.sections = {
                { "global", "Global", "global", { "voices", "glide", "tune", "fine", "root", "velamp", "pan", "level" }, "global" },
                { "sample", "\xC3\x89" "chantillon", "sample", { "start", "end", "loop", "loopstart", "loopend", "reverse", "trigmode" }, "osc" },
                { "filter", "Filtre", "filter", { "ftype", "cutoff", "reso", "envamt", "keytrack", "velfilter" }, "filter" },
                { "fenv", "Enveloppe filtre", "env", { "fa", "fd", "fs", "fr", "envamt" }, "env" },
                { "aenv", "Enveloppe ampli", "env", { "aa", "ad", "as", "ar", "velamp", "level" }, "amp" },
            };
            m.presets = {
                { "Naturel", {} },
                { "Nappe en boucle", { { "loop", 2 }, { "loopstart", 30 }, { "loopend", 70 }, { "aa", 600 }, { "ar", 1500 } } },
                { "Pluck filtr\xC3\xA9", { { "cutoff", 800 }, { "envamt", 70 }, { "fd", 250 }, { "as", 0 }, { "ad", 400 }, { "ar", 300 } } },
            };
            orbi::addMelodicAll (m); // 29 nov. 2026 : Orbitorium mélodique (réglages à la fin : projets plus anciens à l'arrêt)
            return m;
        }();
        return d;
    }
}

class KeysVoice
{
public:
    void prepare (double s) { sr = s; aenv.prepare (s); fenv.prepare (s); reset(); }
    void reset() noexcept { player.stop(); aenv.reset(); fenv.reset(); fl.reset(); fr.reset(); active = false; }
    void setSpread (int, int) noexcept {}
    void setSample (const SampleBuffer* s) noexcept { player.setSample (s); active = false; }

    void start (int note, float velocity, bool legatoStart, int prevNote) noexcept
    {
        if (velocity >= 0.0f) vel = velocity;
        target = note; from = prevNote; legatoPending = legatoStart && ! (pending && ! legatoPending); pending = true;
        active = player.hasSample();
    }
    // en une fois : la fin de la note ne coupe pas le son, l'échantillon joue jusqu'à sa fin
    void release() noexcept { if (! oneShot) { aenv.gate (false); fenv.gate (false); } }
    bool isActive() const noexcept { return active; }

    void render (float* L, float* R, int n, const float* p) noexcept
    {
        using namespace keys;
        oneShot = (int) p[trigMode] == 1;
        if (pending)
        {
            pending = false;
            pitch.jump ((double) (p[glide] > 0.5f && from >= 0 ? from : target));
            pitch.to ((double) target);
            if (! legatoPending || ! player.isActive())
            {
                SamplePlayer::Region r;
                r.start = p[keys::start] / 100.0; r.end = p[keys::end] / 100.0;
                r.loopStart = p[loopStart] / 100.0; r.loopEnd = p[loopEnd] / 100.0;
                r.loop = oneShot ? SamplePlayer::noLoop : (SamplePlayer::LoopMode) std::clamp ((int) p[loopMode], 0, 2); // en une fois : pas de boucle sans fin
                r.reverse = p[reverse] > 0.5f;
                player.start (r);
                aenv.gate (true); fenv.gate (true);
            }
        }
        if (! player.isActive()) { active = false; return; }
        aenv.set (p[aA], p[aD], p[aS] / 100.0, p[aR]);
        fenv.set (p[fA], p[fD], p[fS] / 100.0, p[fR]);
        const auto glideCoef = p[glide] < 0.5f ? 0.0 : std::exp (-1.0 / (p[glide] * 0.001 * sr * 0.35));
        const auto gain = dbToGain (p[level]) * velocityGain (vel, p[velAmp] / 100.0);
        const auto pn = p[pan] / 100.0;
        const auto gl = gain * std::min (1.0, 1.0 - pn), gr = gain * std::min (1.0, 1.0 + pn);
        const auto ft = std::clamp ((int) p[fType], 0, 2);
        const bool filtered = p[cutoff] < 19900.0f || p[reso] > 0.5f || ft != 0 || p[envAmt] != 0.0f;
        const auto baseRate = player.fileRate() / sr;
        const auto offset = p[tune] + p[fine] / 100.0 - std::round (p[root]);
        const auto velOct = (p[velFilter] / 100.0) * 2.0 * (vel - 0.5);

        for (int i = 0; i < n; ++i)
        {
            const auto a = aenv.next(), fe = fenv.next();
            const auto note = pitch.next (glideCoef);
            double l, r;
            player.next (baseRate * fastExp2 ((note + offset) / 12.0), l, r);
            if (filtered)
            {
                const auto oct = (p[envAmt] / 100.0) * 7.0 * fe + velOct + (p[keytrack] / 100.0) * (note - 60.0) / 12.0;
                SvfCoefs c;
                c.set (std::clamp ((double) p[cutoff] * fastExp2 (oct), 16.0, 0.45 * sr), p[reso] / 100.0, sr);
                const auto ol = fl.process (l, c), orr = fr.process (r, c);
                l = ft == 0 ? ol.low : (ft == 1 ? ol.band : ol.high);
                r = ft == 0 ? orr.low : (ft == 1 ? orr.band : orr.high);
            }
            L[i] += (float) (l * a * gl);
            R[i] += (float) (r * a * gr);
            if (! player.isActive()) { aenv.reset(); break; }
        }
        if (! aenv.isActive()) { active = false; player.stop(); }
    }

private:
    double sr = 48000.0;
    float vel = 1.0f;
    int target = 60, from = -1;
    bool pending = false, legatoPending = false, active = false, oneShot = false;
    SamplePlayer player;
    Adsr aenv, fenv;
    StateFilter fl, fr;
    Glide pitch;
};

class KeysSampler final : public SynthBase<KeysVoice, 8>
{
public:
    const ModuleDesc& desc() const noexcept override { return keys::desc(); }
    void setSample (int index, const SampleBuffer* s) noexcept override
    {
        if (index != 0) return;
        for (auto& v : voices) v.setSample (s);
    }
protected:
    void configure (const float* p) noexcept override
    {
        const auto v = std::clamp ((int) p[keys::voices], 1, 8);
        setMode (v == 1, true, v);
    }
};

//==============================================================================
namespace input
{
    enum Slot { gain = 0, monitor, channel, gate, width, numSlots };

    inline const ModuleDesc& desc()
    {
        static const ModuleDesc d = []
        {
            ModuleDesc m;
            m.type = "input";
            m.name = "Entr\xC3\xA9" "e audio";
            m.family = "Entr\xC3\xA9" "e";
            m.principle = "Entr\xC3\xA9" "e de la carte son ou de la piste du logiciel h\xC3\xB4te, trait\xC3\xA9" "e par les effets de la piste";
            m.params = {
                P ("gain", "Gain", "dB", -24, 24, 0),
                C ("monitor", "\xC3\x89" "coute", { "Non", "Oui" }),
                C ("channel", "Canaux", { "St\xC3\xA9r\xC3\xA9o", "Gauche", "Droite", "Mono" }),
                P ("gate", "Porte de bruit", "dB", -90, -20, -90),
                P ("width", "Largeur", "%", 0, 200, 100),
            };
            m.sections = { { "global", "Global", "global", { "gain", "monitor", "channel", "gate", "width" }, "global" } };
            return m;
        }();
        return d;
    }
}

/** Entrée audio : l'écoute est coupée par défaut (évite tout larsen micro → enceintes). */
class AudioInput final : public Instrument
{
public:
    const ModuleDesc& desc() const noexcept override { return input::desc(); }
    void prepare (double s, int) override { sr = s; reset(); }
    void reset() noexcept override { env = 0.0; gateGain = 0.0; }
    void noteOn (int, float) noexcept override {}
    void noteOff (int) noexcept override {}
    void setInput (const float* l, const float* r) noexcept override { inL = l; inR = r; }

    void render (float* L, float* R, int n, const float* p) noexcept override
    {
        if (p[input::monitor] < 0.5f || inL == nullptr) return;
        const auto g = dbToGain (p[input::gain]);
        const auto thr = p[input::gate] <= -89.9f ? 0.0 : dbToGain (p[input::gate]);
        const auto ch = (int) p[input::channel];
        const auto w = p[input::width] / 100.0;
        const auto envC = std::exp (-1.0 / (0.01 * sr)), gateC = std::exp (-1.0 / (0.005 * sr));
        for (int i = 0; i < n; ++i)
        {
            double l = inL[i], r = inR != nullptr ? inR[i] : inL[i];
            if (ch == 1) r = l; else if (ch == 2) l = r; else if (ch == 3) l = r = 0.5 * (l + r);
            const auto lvl = std::max (std::abs (l), std::abs (r));
            env = std::max (lvl, env * envC);
            const auto target = env >= thr ? 1.0 : 0.0;
            gateGain = target + (gateGain - target) * gateC;
            const auto m = 0.5 * (l + r), s = 0.5 * (l - r) * w;
            L[i] += (float) ((m + s) * g * gateGain);
            R[i] += (float) ((m - s) * g * gateGain);
        }
    }

private:
    const float* inL = nullptr;
    const float* inR = nullptr;
    double sr = 48000.0, env = 0.0, gateGain = 0.0;
};

} // namespace grv::instruments
