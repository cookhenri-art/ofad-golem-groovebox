/*
    Groovebox — OFAD — AGPL-3.0-or-later

    Orbitorium (28 nov. 2026, idée d'Henrico) : une autre façon d'écrire un rythme, sans poser de notes. Chaque son
    de la batterie tourne sur son orbite ; le centre (la grosse caisse par défaut) bat sur son propre cycle ; chaque
    orbite a sa longueur de cycle (de 1/4 de temps à 16 mesures, ou libre en secondes, hors tempo) et ses coups
    répartis régulièrement sur le tour, à partir d'un point de départ (rotation). Les sons tournent à des vitesses
    différentes : la rythmique naît de leurs rencontres.
      - une orbite = un son (pad) choisi : on échange les places en changeant le son d'une orbite ;
      - coups : 0 (orbite muette) à 16 par tour ; vélocité ; probabilité (tirage fixe par tour : le même tour joue
        toujours pareil) ;
      - tourne avec la lecture du morceau (orbites au tempo calées sur la position, orbites libres comptées en
        secondes depuis le départ de la lecture) ;
      - sens (avant / arrière), coupure et solo par orbite, cadenas (le hasard de l'écran ne la touche pas) ;
      - swing commun (les doubles croches paires des orbites au tempo sont retardées) ;
      - gravité : à chaque coup du centre, les autres sons sont un instant baissés (sidechain doux).
    Essai d'abord sur la batterie « Club 90 » ; brique commune pour les autres batteries ensuite. Rien n'est alloué
    dans le rendu.

    Orbitorium MÉLODIQUE (28 nov. 2026, après-midi, idée d'Henrico ; essai sur Good Doctor 2) : le même principe sur
    un synthé, chaque orbite joue une NOTE au lieu d'un son ; le centre joue la tonique. Les notes se choisissent
    par degré de la gamme choisie (15 gammes : modes, pentatoniques, blues, japonaises…) ou librement en demi-tons ;
    « notes de la gamme seulement » : les hasards de l'écran ne tirent que des notes de la gamme ; durée de chaque
    note (part de l'écart entre deux coups).

    v2 (28 nov. 2026, soir, demande d'Henrico après l'essai sur Good Doctor 2 : « plus guidé, plus musical, des
    mélodies qui tournent moins en boucle ») — réglages ajoutés après ceux de la v1, valeurs par défaut = la v1 :
      - grille par orbite au tempo (croches, doubles, triples croches, triolets de croches et de doubles) : les
        coups se posent sur les pas de la grille, répartis à l'euclidienne (3 coups sur 8 croches = 3-3-2), le
        départ avance d'un pas de grille ;
      - accents (premier coup, temps forts, contretemps, crescendo et decrescendo de phrase, hasard figé, psy) ;
      - phrase de 2 à 16 tours et variation sur son dernier tour (mélodique : réponse à la quinte, tierce, octave,
        renversement, à l'envers, plus dense, respiration, envolée ; batterie : fill, plus dense, respiration,
        décalé, roulement final, break du dernier temps) ;
      - mélodique : motif par orbite (montée, descente, aller-retour, pédales, broderie, arpèges, question /
        réponse, cellules psy, goa, techno, acide, contours de Croc Glacé, marche et hasard figés), ambitus et
        longueur du motif ; progression d'accords commune (les orbites qui « suivent l'accord » partent de sa
        fondamentale) ; évolution lente figée par une graine ;
      - batterie : motif rythmique (montée de caisse claire qui accélère des noires aux triples croches sur la
        phrase, ralenti, roulements ×2 et ×3, flam, écho fantôme, galop).
    Le générateur (tourHits) est recopié à l'identique dans l'interface (orbiCore.ts) pour « Imprimer ».
*/

#pragma once

#include "../engine/NoteStarts.h"
#include "../engine/Params.h"
#include "../engine/Arpeggiator.h"
#include "../synth/Tuning.h"

#include <algorithm>
#include <array>
#include <atomic>
#include <cctype>
#include <cmath>
#include <cstdint>
#include <string>
#include <vector>

namespace grv::instruments::orbi
{
    constexpr int numOrbits = 16;
    enum Field { oPad = 0, oLen, oHits, oRot, oFree, oVel, oProb, oDir, oMute, oSolo, oLock, numFields };
    constexpr int numGlobals = 3; // orbion, orbiswing, orbigrav
    // mélodique : 8 orbites (le centre et 7), un champ de plus (durée), 7 réglages communs
    constexpr int melOrbits = 8, melFields = numFields + 1, melGlobals = 7;
    enum MelGlobal { mgOn = 0, mgSwing, mgScale, mgRoot, mgOct, mgScaleOnly, mgRange };

    /** Les gammes de l'Orbitorium mélodique (demi-tons depuis la tonique). */
    struct Scale { const char* name; int n; int st[12]; };
    inline const std::vector<Scale>& scales()
    {
        static const std::vector<Scale> v {
            { "Majeure", 7, { 0, 2, 4, 5, 7, 9, 11 } }, { "Mineure naturelle", 7, { 0, 2, 3, 5, 7, 8, 10 } },
            { "Mineure harmonique", 7, { 0, 2, 3, 5, 7, 8, 11 } }, { "Dorien", 7, { 0, 2, 3, 5, 7, 9, 10 } },
            { "Phrygien", 7, { 0, 1, 3, 5, 7, 8, 10 } }, { "Lydien", 7, { 0, 2, 4, 6, 7, 9, 11 } },
            { "Mixolydien", 7, { 0, 2, 4, 5, 7, 9, 10 } }, { "Phrygien dominant (psy)", 7, { 0, 1, 4, 5, 7, 8, 10 } },
            { "Pentatonique majeure", 5, { 0, 2, 4, 7, 9 } }, { "Pentatonique mineure", 5, { 0, 3, 5, 7, 10 } },
            { "Blues", 6, { 0, 3, 5, 6, 7, 10 } }, { "Par tons", 6, { 0, 2, 4, 6, 8, 10 } },
            { "Hirajoshi (Japon)", 5, { 0, 2, 3, 7, 8 } }, { "In (Japon)", 5, { 0, 1, 5, 7, 8 } },
            { "Chromatique", 12, { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11 } },
            // 29 nov. 2026 (retour d'Henrico : « des gammes exotiques, le gamelan ») — À LA FIN (projets : format 22).
            // Gamelan approché en demi-tons (sur un synthé à accordage, Mycélium en Slendro ou Pelog, l'Orbitorium
            // joue les vrais degrés : voir noteOf).
            { "Slendro (gamelan)", 5, { 0, 2, 5, 7, 10 } }, { "Pelog selisir (gamelan)", 5, { 0, 1, 3, 7, 8 } },
            { "Pelog 7 notes (gamelan)", 7, { 0, 1, 3, 6, 7, 8, 10 } }, { "Kumoi (Japon)", 5, { 0, 2, 3, 7, 9 } },
            { "Iwato (Japon)", 5, { 0, 1, 5, 6, 10 } }, { "Yo (Japon)", 5, { 0, 2, 5, 7, 9 } },
            { "Ry\xC5\xABky\xC5\xAB (Okinawa)", 5, { 0, 4, 5, 7, 11 } }, { "Double harmonique (raga Bhairav)", 7, { 0, 1, 4, 5, 7, 8, 11 } },
            { "Raga Todi (Inde)", 7, { 0, 1, 3, 6, 7, 8, 11 } }, { "Hongroise mineure", 7, { 0, 2, 3, 6, 7, 8, 11 } },
            { "Persane", 7, { 0, 1, 4, 5, 6, 8, 11 } }, { "Napolitaine mineure", 7, { 0, 1, 3, 5, 7, 8, 11 } },
            { "Mineure m\xC3\xA9lodique", 7, { 0, 2, 3, 5, 7, 9, 11 } }, { "Locrien", 7, { 0, 1, 3, 5, 6, 8, 10 } },
            { "\xC3\x89nigmatique", 7, { 0, 1, 4, 6, 8, 10, 11 } }, { "Diminu\xC3\xA9" "e (ton, demi-ton)", 8, { 0, 2, 3, 5, 6, 8, 9, 11 } },
            { "Bebop dominante", 8, { 0, 2, 4, 5, 7, 9, 10, 11 } }, { "Prom\xC3\xA9th\xC3\xA9" "e", 6, { 0, 2, 4, 6, 9, 10 } },
        };
        return v;
    }
    inline std::vector<std::string> scaleNames() { std::vector<std::string> n; for (const auto& s : scales()) n.push_back (s.name); return n; }
    /** Demi-tons d'un degré (négatif : sous la tonique) dans une gamme. */
    inline int degreeSemis (int scale, int deg) noexcept
    {
        const auto& s = scales()[(size_t) std::clamp (scale, 0, (int) scales().size() - 1)];
        const auto oct = (int) std::floor ((double) deg / s.n);
        const auto i = deg - oct * s.n;
        return oct * 12 + s.st[i];
    }
    /** Note MIDI jouée par une orbite (valeur : degré de la gamme, ou demi-tons quand « gamme seulement » est coupé). */
    inline int melNote (const float* g, int value) noexcept
    {
        const auto root = 12 * (std::clamp ((int) g[mgOct], 0, 8) + 1) + std::clamp ((int) g[mgRoot], 0, 11);
        const auto semi = g[mgScaleOnly] > 0.5f ? degreeSemis ((int) g[mgScale], value) : value;
        return std::clamp (root + semi, 0, 127);
    }

    inline const std::vector<std::string>& lenNames()
    {
        static const std::vector<std::string> n { "1/4 de temps", "1/2 temps", "1 temps", "2 temps", "3 temps", "4 temps (1 mesure)", "5 temps", "6 temps",
                                                  "7 temps", "2 mesures", "3 mesures", "4 mesures", "8 mesures", "16 mesures", "Libre (secondes)" };
        return n;
    }
    /** Longueur du cycle en noires (-1 : libre, en secondes). */
    inline double lenQuarters (int i) noexcept
    {
        static constexpr double q[] { 0.25, 0.5, 1, 2, 3, 4, 5, 6, 7, 8, 12, 16, 32, 64, -1 };
        return q[i < 0 ? 0 : i > 14 ? 14 : i];
    }
    constexpr int lenFree = 14;

    /** Ajoute l'Orbitorium mélodique à la FIN d'un synthé (projets plus anciens : à l'arrêt). Départ : la tonique au
        centre (un coup par temps), la tierce, la quinte et l'octave sur des cycles différents.
        1er déc. 2026 (demande d'Henrico : « au moins avoir une fois toutes les notes de la gamme ») : les orbites
        rangées dans l'ordre de la gamme — centre do, 1 ré, 2 mi, 3 fa, 4 sol, 5 la, 6 si, 7 do à l'octave (en do
        majeur) ; jouent au départ le centre, la tierce (2), la quinte (4) et l'octave (7), les autres attendent muettes
        (avant : do mi sol la do fa si mi, il manquait le ré). Les projets enregistrent leurs orbites : rien ne change
        pour eux. */
    inline void addMelodicParams (grv::engine::ModuleDesc& m)
    {
        using grv::engine::P; using grv::engine::C; using grv::engine::I;
        const std::vector<std::string> onOff { "Non", "Oui" };
        m.params.push_back (C ("omon", "Orbitorium", { "Arr\xC3\xAAt", "Marche" }, 0));
        m.params.push_back (P ("omswing", "Orbitorium swing", "%", 50, 75, 50));
        // 1er déc. 2026 (Henrico : « en do majeur normal ») : départ en do majeur (avant : la pentatonique mineure,
        // où les orbites de départ donnaient la, ré, sol — des quartes, pas un accord). Les projets gardent les leurs.
        m.params.push_back (C ("omscale", "Orbitorium gamme", scaleNames(), 0));
        m.params.push_back (C ("omroot", "Orbitorium tonique", { "Do", "Do\xE2\x99\xAF", "R\xC3\xA9", "Mi\xE2\x99\xAD", "Mi", "Fa", "Fa\xE2\x99\xAF", "Sol", "La\xE2\x99\xAD", "La", "Si\xE2\x99\xAD", "Si" }, 0));
        m.params.push_back (I ("omoct", "Orbitorium octave", "", 0, 7, 3));
        m.params.push_back (C ("omscaleonly", "Orbitorium notes de la gamme seulement", onOff, 1));
        m.params.push_back (I ("omrange", "Orbitorium \xC3\xA9tendue du hasard", "oct", 1, 3, 2));
        //                              note  cycle coups départ vél.
        static const int defs[melOrbits][5] { { 0, 2, 1, 0, 100 }, { 1, 3, 3, 0, 80 }, { 2, 4, 2, 25, 85 }, { 3, 5, 3, 10, 70 },
                                              { 4, 6, 2, 50, 75 }, { 5, 8, 5, 0, 60 }, { 6, 9, 3, 30, 65 }, { 7, 11, 2, 0, 60 } };
        for (int k = 0; k < melOrbits; ++k)
        {
            const auto id = "om" + std::to_string (k + 1);
            const auto nm = k == 0 ? std::string ("Centre ") : "Orbite " + std::to_string (k) + " ";
            m.params.push_back (I (id + "note", nm + "note", "", -24, 24, defs[k][0]));
            m.params.push_back (C (id + "len", nm + "cycle", lenNames(), defs[k][1]));
            m.params.push_back (I (id + "hits", nm + "coups", "", 0, 16, k == 0 || k == 2 || k == 4 || k == 7 ? defs[k][2] : 0));
            m.params.push_back (P (id + "rot", nm + "d\xC3\xA9part", "%", 0, 100, (float) defs[k][3]));
            m.params.push_back (P (id + "free", nm + "cycle libre", "s", 0.1f, 30, 2.7f, 0.4f));
            m.params.push_back (P (id + "vel", nm + "v\xC3\xA9locit\xC3\xA9", "%", 0, 100, (float) defs[k][4]));
            m.params.push_back (P (id + "prob", nm + "probabilit\xC3\xA9", "%", 0, 100, 100));
            m.params.push_back (C (id + "dir", nm + "sens", { "Avant", "Arri\xC3\xA8re" }, 0));
            m.params.push_back (C (id + "mute", nm + "coupure", onOff, 0));
            m.params.push_back (C (id + "solo", nm + "solo", onOff, 0));
            m.params.push_back (C (id + "lock", nm + "cadenas", onOff, 0));
            m.params.push_back (P (id + "gate", nm + "dur\xC3\xA9" "e", "%", 5, 100, 60));
        }
    }


    /** 1er déc. 2026 (format de projet 25) : valeurs de départ d'avant pour les réglages de l'Orbitorium des synthés
        dont le départ a changé (gamme, tonique, notes et coups des orbites). Un projet ou une photo
        n'enregistre pas un réglage resté à son départ : à la lecture d'un projet plus ancien, un réglage absent
        reprend sa valeur d'avant (son inchangé). Rend false pour les autres réglages. (La voix des accords garde son
        départ « Fondamental » : elle compte aussi pour les arpèges qui suivent l'accord ; seul l'Init met l'accord
        ouvert.) */
    inline bool melDefaultBefore25 (const std::string& id, float& v) noexcept
    {
        if (id == "omscale" || id == "omroot") { v = 9.0f; return true; }   // la pentatonique mineure
        if (id.size() < 4 || id.compare (0, 2, "om") != 0 || id[2] < '1' || id[2] > '8') return false;
        const int k = id[2] - '1';
        const auto f = id.substr (3);
        static constexpr int notes[8] { 0, 2, 4, 5, 7, 3, 6, 9 }, hits[8] { 1, 3, 2, 3, 0, 0, 0, 0 };
        if (f == "note") { v = (float) notes[k]; return true; }
        if (f == "hits") { v = (float) hits[k]; return true; }
        return false;
    }

    /** Ajoute les réglages de l'Orbitorium à la FIN d'une batterie (projets plus anciens : à l'arrêt). Les orbites
        sont rangées d'avance : la grosse caisse au centre (un coup par temps), caisse claire et clap sur les temps 2
        et 4, charley fermé à contretemps ; les autres sons sont placés, muets (0 coup). */
    /** Noms des sons d'une batterie pour l'Orbitorium : ses pads, ou un seul « Coup » (percussions à une voix :
        principe DFAM, Kick Forge — chaque orbite déclenche alors le même son). */
    inline std::vector<std::string> padNamesOf (const grv::engine::ModuleDesc& m)
    {
        return m.padNames.empty() ? std::vector<std::string> { "Coup" } : m.padNames;
    }
    inline void addParams (grv::engine::ModuleDesc& m)
    {
        using grv::engine::P; using grv::engine::C; using grv::engine::I;
        const auto names = padNamesOf (m);
        const auto kinds = m.padKinds.empty() ? std::vector<std::string> { "kick" } : m.padKinds;
        std::vector<int> order;
        int kick = -1;
        for (int p = 0; p < (int) kinds.size(); ++p) if (kinds[(size_t) p] == "kick") { kick = p; break; }
        if (kick < 0) kick = 0;
        order.push_back (kick);
        for (int p = 0; p < (int) names.size() && (int) order.size() < numOrbits; ++p) if (p != kick) order.push_back (p);
        while ((int) order.size() < numOrbits) order.push_back (0);
        const std::vector<std::string> onOff { "Non", "Oui" };
        m.params.push_back (C ("orbion", "Orbitorium", { "Arr\xC3\xAAt", "Marche" }, 0));
        m.params.push_back (P ("orbiswing", "Orbitorium swing", "%", 50, 75, 50));
        m.params.push_back (P ("orbigrav", "Orbitorium gravit\xC3\xA9", "%", 0, 100, 0));
        bool snareDone = false, clapDone = false, hatDone = false;
        for (int k = 0; k < numOrbits; ++k)
        {
            const auto pad = order[(size_t) k];
            const auto& kind = pad < (int) kinds.size() ? kinds[(size_t) pad] : std::string();
            int len = 2, hits = 0; float rot = 0;
            if (k == 0) { len = 2; hits = 1; }
            else if (kind == "snare" && ! snareDone) { len = 3; hits = 1; rot = 50; snareDone = true; }
            else if (kind == "clap" && ! clapDone) { len = 3; hits = 1; rot = 50; clapDone = true; }
            else if (kind == "hatClosed" && ! hatDone) { len = 2; hits = 1; rot = 50; hatDone = true; }
            const auto id = "ob" + std::to_string (k + 1);
            const auto nm = k == 0 ? std::string ("Centre ") : "Orbite " + std::to_string (k) + " ";
            m.params.push_back (C (id + "pad", nm + "son", names, pad));
            m.params.push_back (C (id + "len", nm + "cycle", lenNames(), len));
            m.params.push_back (I (id + "hits", nm + "coups", "", 0, 16, hits));
            m.params.push_back (P (id + "rot", nm + "d\xC3\xA9part", "%", 0, 100, rot));
            m.params.push_back (P (id + "free", nm + "cycle libre", "s", 0.1f, 30, 2.7f, 0.4f));
            m.params.push_back (P (id + "vel", nm + "v\xC3\xA9locit\xC3\xA9", "%", 0, 100, 100));
            m.params.push_back (P (id + "prob", nm + "probabilit\xC3\xA9", "%", 0, 100, 100));
            m.params.push_back (C (id + "dir", nm + "sens", { "Avant", "Arri\xC3\xA8re" }, 0));
            m.params.push_back (C (id + "mute", nm + "coupure", onOff, 0));
            m.params.push_back (C (id + "solo", nm + "solo", onOff, 0));
            m.params.push_back (C (id + "lock", nm + "cadenas", onOff, 0));
        }
    }

    /** 17 déc. 2026 : durée d'un coup d'orbite (échantillons ; < 0 : jusqu'au bout). v : Auto, jusqu'au coup suivant,
        moitié de l'écart, 1/32, 1/16, 1/8, 1/8 pointée, 1/4, 1/2, 1 mesure. held : le son a une fin à décider (porte,
        boucle, « tant qu'appuyé ») ; Auto vaut alors « jusqu'au coup suivant », sinon « jusqu'au bout ». */
    inline double noteLength (int v, bool held, double gapS, double beatS) noexcept
    {
        static constexpr double f[10] { 0.0, 0.0, 0.0, 0.125, 0.25, 0.5, 0.75, 1.0, 2.0, 4.0 };
        if (v <= 0) return held ? gapS : -1.0;
        if (v == 1) return gapS;
        if (v == 2) return gapS * 0.5;
        return v < 10 ? beatS * f[v] : -1.0;
    }
    inline const std::vector<std::string>& noteLengthNames()
    {
        static const std::vector<std::string> v { "Auto", "Jusqu'au coup suivant", "Moiti\xC3\xA9 de l'\xC3\xA9" "cart", "1/32", "1/16", "1/8",
            "1/8 point\xC3\xA9" "e", "1/4", "1/2", "1 mesure" };
        return v;
    }
    inline double hash01 (std::uint64_t n) noexcept
    {
        n ^= n >> 33; n *= 0xff51afd7ed558ccdULL; n ^= n >> 33; n *= 0xc4ceb9fe1a85ec53ULL; n ^= n >> 33;
        return (double) (n >> 11) * (1.0 / 9007199254740992.0);
    }

    //==========================================================================================================
    // v2 (28 nov. 2026, soir, demande d'Henrico) : grilles musicales, motifs, accords, variations, rythmique.
    // Réglages ajoutés APRÈS ceux de la v1 (positions figées) ; leurs valeurs par défaut redonnent exactement la v1.

    /** Grille d'une orbite au tempo : pas par noire (0 : libre, les coups répartis exactement comme en v1). */
    inline const std::vector<std::string>& gridNames()
    {
        static const std::vector<std::string> n { "Libre (r\xC3\xA9parti)", "Croches", "Doubles croches", "Triples croches", "Triolets de croches", "Triolets de doubles" };
        return n;
    }
    inline int gridStepsPerQuarter (int g) noexcept { static constexpr int s[] { 0, 2, 4, 8, 3, 6 }; return s[g < 0 ? 0 : g > 5 ? 5 : g]; }

    // 29 nov. 2026 (retour d'Henrico) : accents de volume par style, à la FIN. Lus sur la place du coup dans le temps
    // (1, e, &, a : les quatre doubles croches) ; règles de la compétence rythmique et des guides de programmation :
    // les temps et les contretemps plus forts que les doubles « e » et « a », les notes faibles « enveloppent » celle
    // qui ressort. Shaker : croches pleines, doubles entre deux plus douces, le temps (geste vers l'avant) le plus fort ;
    // goa : le temps et le contretemps forts, la dernière double relance ; trance : montée vers le contretemps (1 très
    // doux, e moyen, & fort) ; charley house : le contretemps seul ; galop : 1, & et a ; fantômes : le temps, puis des
    // notes à 30-40 % ; doubles balancées : fort / faible (110-127 contre 60-90) ; crescendo par temps : relance vers le
    // temps suivant ; temps 2 et 4 ; tribe (croches de la mesure : 1 et 3 forts, relance en fin de mesure) ; hasard
    // vivant : ±9 % qui change à chaque tour (jamais sur grosse caisse et caisse claire principales).
    enum Accent { aNone = 0, aFirst, aStrong, aOff, aCresc, aDecresc, aRandom, aPsy,
                  aShaker, aGoa, aTrance, aHouse, aGallopAcc, aGhost, aSwing16, aBeatCresc, aBackbeat, aTribe, aHuman, numAccents };
    inline const std::vector<std::string>& accentNames()
    {
        static const std::vector<std::string> n { "Aucun", "Premier coup", "Temps forts", "Contretemps", "Crescendo", "Decrescendo", "Hasard fig\xC3\xA9", "Accents psy",
                                                  "Shaker", "Goa (relance)", "Trance (vers le contretemps)", "Charley house", "Galop", "Fant\xC3\xB4mes",
                                                  "Doubles balanc\xC3\xA9" "es", "Crescendo par temps", "Temps 2 et 4", "Tribe", "Hasard vivant" };
        return n;
    }
    /** Accent d'un coup selon le style : tq en noires depuis le départ (au tempo), j : rang du coup dans le tour. */
    inline double styleAccent (int acc, bool tempo, double tq, int j, std::uint64_t key) noexcept
    {
        const double s16 = tq * 4.0, r16 = std::round (s16);
        const bool grid16 = tempo && std::abs (s16 - r16) < 1.0e-6;
        const int p4 = grid16 ? (int) (((long long) r16 % 4 + 4) % 4) : (j & 3); // place dans le temps (doubles)
        static constexpr double shaker[] { 1.0, 0.5, 0.85, 0.5 }, goa[] { 1.0, 0.45, 0.85, 0.6 }, trance[] { 0.35, 0.6, 1.0, 0.55 },
            house[] { 0.4, 0.3, 1.0, 0.3 }, gallop[] { 1.0, 0.3, 0.75, 0.9 }, ghost[] { 1.0, 0.3, 0.4, 0.3 }, swing[] { 1.0, 0.55, 0.9, 0.55 },
            cresc[] { 0.5, 0.67, 0.83, 1.0 }, tribe[] { 1.0, 0.5, 0.7, 0.55, 0.9, 0.5, 0.7, 0.85 };
        switch (acc)
        {
            case aShaker: return shaker[p4];
            case aGoa: return goa[p4];
            case aTrance: return trance[p4];
            case aHouse: return house[p4];
            case aGallopAcc: return gallop[p4];
            case aGhost: return ghost[p4];
            case aSwing16: return swing[p4];
            case aBeatCresc: return cresc[p4];
            case aBackbeat:
            {
                if (! tempo) return (j & 1) ? 1.0 : 0.7;
                const auto beat = (long long) std::floor (tq + 1.0e-9);
                const bool onBeat = std::abs (tq - std::round (tq)) < 1.0e-6;
                return ! onBeat ? 0.6 : ((beat % 2 + 2) % 2 == 1 ? 1.0 : 0.7);
            }
            case aTribe:
            {
                const auto e8 = tempo ? (long long) std::floor (tq * 2.0 + 1.0e-9) : (long long) j;
                return tribe[(e8 % 8 + 8) % 8];
            }
            case aHuman: return 0.82 + 0.18 * hash01 (key);
            default: return 1.0;
        }
    }

    /** Variations de fin de phrase (le dernier tour de chaque phrase). */
    enum MelVar { vNone = 0, vAnswer, vTranspose, vOctave, vInvert, vRetro, vDense, vBreath, vSoar,
                  // 30 nov. 2026 (« Composition », demande d'Henrico) : à la FIN (projets convertis, format 24)
                  vInv1, vInv2, vInvUp, vAntic, vRit, vTrip, vLegato, vShiftStep, vEcho, vAppog, vBrod, numMelVars };
    inline const std::vector<std::string>& melVarNames()
    {
        static const std::vector<std::string> n { "Aucune", "R\xC3\xA9ponse (quinte)", "Transposer (tierce)", "Octave", "Renverser", "\xC3\x80 l'envers", "Plus dense", "Respiration", "Envol\xC3\xA9" "e",
                                                  "Accord renvers\xC3\xA9 (1er)", "Accord renvers\xC3\xA9 (2e)", "Renversements qui montent", "Anticipations", "Ralenti", "Triolets de fin",
                                                  "Legato", "D\xC3\xA9" "calage d'un pas", "\xC3\x89" "cho", "Appoggiatures", "Broderies" };
        return n;
    }
    /** « Suit l'accord » (30 nov. 2026 : 4 choix, « Transpose » = l'ancien « Oui »). */
    inline const std::vector<std::string>& followNames()
    {
        static const std::vector<std::string> n { "Non", "Transpose", "Aimant (temps forts)", "Aimant (toutes les notes)" };
        return n;
    }
    enum DrumVar { dvNone = 0, dvFill, dvDense, dvBreath, dvShift, dvRoll, dvBreak };
    inline const std::vector<std::string>& drumVarNames()
    {
        static const std::vector<std::string> n { "Aucune", "Fill", "Plus dense", "Respiration", "D\xC3\xA9" "cal\xC3\xA9", "Roulement final", "Break (dernier temps)" };
        return n;
    }
    inline const std::vector<std::string>& phraseNames() { static const std::vector<std::string> n { "2 tours", "4 tours", "8 tours", "16 tours" }; return n; }
    inline int phraseTours (int i) noexcept { static constexpr int t[] { 2, 4, 8, 16 }; return t[i < 0 ? 0 : i > 3 ? 3 : i]; }

    /** Motifs mélodiques : la note de l'orbite avance d'un pas du motif à chaque coup (en degrés de la gamme). */
    enum Motif { mFixed = 0, mUp, mDown, mUpDown, mStairs, mWaves, mPedalUp, mPedalDown, mNeighbor, mTrill, mOctave,
                 mArp135, mArp1358, mArp158, mArp135853, mArpDown, mAnswer, mPsy, mGoa, mTechno, mAcid, mAccPsy, mGallop,
                 mGate, mWalk, mRandom,
                 // 29 nov. 2026 (retour d'Henrico : plus de combinaisons de mélodies) : à la FIN
                 mStepsUp, mStepsDown, mSeqUp, mSeqDown, mSpiral, mPedalTop, mCascade, mConverge,
                 // 1er déc. 2026 (boîte à outils d'écriture, demande d'Henrico) : à la FIN — accroches courtes de 3 à 5
                 // notes (compétence « Mélodies et rythmes électro » : note répétée + saut, 3 à 5 hauteurs, question /
                 // réponse), puis les deux motifs écrits à la main (« Mon motif A / B », réglages communs)
                 mRep5, mRep8, mHook1154, mDesc5431, mTurn1321, mRise1235, mSway, mQuestion, mPsyHook, mTechnoHook, mSong, mFifths,
                 mCustomA, mCustomB, numMotifs };
    inline const std::vector<std::string>& motifNames()
    {
        static const std::vector<std::string> n { "Fixe (une note)", "Mont\xC3\xA9" "e", "Descente", "Aller-retour", "Escalier", "Vagues",
            "P\xC3\xA9" "dale montante", "P\xC3\xA9" "dale descendante", "Broderie", "Trille", "Saut d'octave", "Arp\xC3\xA8ge 1-3-5", "Arp\xC3\xA8ge 1-3-5-8",
            "Arp\xC3\xA8ge 1-5-8", "Arp\xC3\xA8ge 1-3-5-8-5-3", "Arp\xC3\xA8ge 8-5-3-1", "Question / r\xC3\xA9ponse", "Psy 1-1-2-1", "Goa 1-8-5-8",
            "Techno 1-7-1-5", "Acide", "Accents psy", "Galop", "Porte de trance", "Marche fig\xC3\xA9" "e", "Hasard fig\xC3\xA9",
            "Paliers montants", "Paliers descendants", "S\xC3\xA9quence montante (1-2-3, 2-3-4\xE2\x80\xA6)", "S\xC3\xA9quence descendante", "Spirale (1-3-2-4\xE2\x80\xA6)", "P\xC3\xA9" "dale en haut", "Cascade (groupes de 3)", "Resserrement",
            "R\xC3\xA9p\xC3\xA9t\xC3\xA9" "e + quinte (1-1-1-5)", "R\xC3\xA9p\xC3\xA9t\xC3\xA9" "e + octave (1-1-8-1)", "Accroche 1-1-5-4", "Descente 5-4-3-1", "Tour 1-3-2-1",
            "Mont\xC3\xA9" "e 1-2-3-5", "Balancement 3-2-1-2", "Question (finit sur la 2de)", "Psy 1-2-1-4", "Techno 1-1-3-1", "Chanson 1-2-3-1-5", "Quintes 1-5",
            "Mon motif A", "Mon motif B" };
        return n;
    }
    /** Motifs rythmiques (batteries). */
    enum RhythmMotif { rFixed = 0, rBuild, rSlow, rRatchet2, rRatchet3, rFlam, rEcho, rGallop,
                       // 29 nov. 2026 (retour d'Henrico : plus de variété, breakbeat, drum & bass) : à la FIN
                       rGhostBefore, rDrag, rTriplet, rStutter, numRhythmMotifs };
    inline const std::vector<std::string>& rhythmMotifNames()
    {
        static const std::vector<std::string> n { "Fixe", "Mont\xC3\xA9" "e (roulement)", "Ralenti", "Roulement \xC3\x97" "2", "Roulement \xC3\x97" "3", "Flam", "\xC3\x89" "cho fant\xC3\xB4me", "Galop",
                                                  "Fant\xC3\xB4me avant", "Drag", "Triolet", "B\xC3\xA9gaiement" };
        return n;
    }

    /** Progressions : fondamentale de chaque accord en degrés depuis la tonique (voix proches de la tonique). */
    struct Progression { const char* name; int n; int deg[8]; };
    inline const std::vector<Progression>& progressions()
    {
        static const std::vector<Progression> v {
            { "Aucune", 1, { 0 } },
            { "i \xE2\x80\x93 VI \xE2\x80\x93 III \xE2\x80\x93 VII (trance)", 4, { 0, -2, 2, -1 } },
            { "i \xE2\x80\x93 VI \xE2\x80\x93 VII \xE2\x80\x93 i", 4, { 0, -2, -1, 0 } },
            { "VI \xE2\x80\x93 VII \xE2\x80\x93 i \xE2\x80\x93 i", 4, { -2, -1, 0, 0 } },
            { "i \xE2\x80\x93 VII \xE2\x80\x93 VI \xE2\x80\x93 VII", 4, { 0, -1, -2, -1 } },
            { "i \xE2\x80\x93 iv \xE2\x80\x93 VI \xE2\x80\x93 V (mineur harmonique)", 4, { 0, 3, -2, -3 } },
            { "i \xE2\x80\x93 \xE2\x99\xAD" "VII (techno)", 2, { 0, -1 } },
            { "i \xE2\x80\x93 iv (dub)", 2, { 0, 3 } },
            { "i \xE2\x80\x93 \xE2\x99\xAD" "II (psy)", 2, { 0, 1 } },
            { "P\xC3\xA9" "dale goa (i i i \xE2\x99\xAD" "II)", 4, { 0, 0, 0, 1 } },
            { "I \xE2\x80\x93 V \xE2\x80\x93 vi \xE2\x80\x93 IV (majeur)", 4, { 0, -3, -2, -4 } },
            // 29 nov. 2026 (retour d'Henrico : plus de progressions trance et psytrance) : à la FIN
            { "i \xE2\x80\x93 VI \xE2\x80\x93 iv \xE2\x80\x93 VII (trance \xC3\xA9pique)", 4, { 0, -2, 3, -1 } },
            { "i \xE2\x80\x93 iv \xE2\x80\x93 VII \xE2\x80\x93 III (trance)", 4, { 0, 3, -1, 2 } },
            { "VI \xE2\x80\x93 III \xE2\x80\x93 VII \xE2\x80\x93 i (uplifting)", 4, { -2, 2, -1, 0 } },
            { "i \xE2\x80\x93 III \xE2\x80\x93 VII \xE2\x80\x93 VI (descente)", 4, { 0, 2, -1, -2 } },
            { "i \xE2\x80\x93 VI \xE2\x80\x93 VII \xE2\x80\x93 v (\xC3\xA9pique)", 4, { 0, -2, -1, -3 } },
            { "i \xE2\x80\x93 v \xE2\x80\x93 VI \xE2\x80\x93 iv (hymne)", 4, { 0, -3, -2, 3 } },
            { "Uplifting 8 accords (i VI III VII iv VI III VII)", 8, { 0, -2, 2, -1, 3, -2, 2, -1 } },
            { "i \xE2\x80\x93 VII \xE2\x80\x93 VI \xE2\x80\x93 v (descente andalouse)", 4, { 0, -1, -2, -3 } },
            { "Progressive (i i VI VII)", 4, { 0, 0, -2, -1 } },
            { "Psy : i \xE2\x80\x93 \xE2\x99\xADII \xE2\x80\x93 i \xE2\x80\x93 \xE2\x99\xADVII", 4, { 0, 1, 0, -1 } },
            { "Psy : i \xE2\x80\x93 \xE2\x99\xADII \xE2\x80\x93 \xE2\x99\xADIII \xE2\x80\x93 \xE2\x99\xADII (phrygien)", 4, { 0, 1, 2, 1 } },
            { "Psy sombre : i \xE2\x80\x93 iv \xE2\x80\x93 \xE2\x99\xADII \xE2\x80\x93 i", 4, { 0, 3, 1, 0 } },
            { "Goa : i \xE2\x80\x93 \xE2\x99\xADVII \xE2\x80\x93 \xE2\x99\xADVI \xE2\x80\x93 \xE2\x99\xADII", 4, { 0, -1, -2, 1 } },
            { "Full-on : i \xE2\x80\x93 \xE2\x99\xADIII \xE2\x80\x93 iv \xE2\x80\x93 \xE2\x99\xADIII", 4, { 0, 2, 3, 2 } },
            { "Mont\xC3\xA9" "e psy (i \xE2\x99\xADII \xE2\x99\xADIII iv)", 4, { 0, 1, 2, 3 } },
        };
        return v;
    }
    inline std::vector<std::string> progressionNames() { std::vector<std::string> n; for (const auto& p : progressions()) n.push_back (p.name); return n; }
    /** 3 déc. 2026 (Henrico) : RYTHMES IRRÉGULIERS pour les accords et les tonalités — chaque pas dure sa part (en noires),
        puis on recommence : 2 + 1 + 1 mesures, 1 + 1 + ½ + ½ (la relance de fin de boucle), 1½ + 1½ + 1 (accords en
        3-3-2), 3 + 1… */
    struct RhythmPat { int n; double q[6]; };
    constexpr int numRhythmPats = 12;
    inline const RhythmPat* rhythmPats() noexcept
    {
        static const RhythmPat p[numRhythmPats] { { 3, { 4, 4, 8 } }, { 3, { 8, 4, 4 } }, { 5, { 4, 4, 4, 2, 2 } }, { 4, { 4, 4, 2, 2 } }, { 4, { 8, 8, 4, 4 } },
                                                  { 4, { 8, 4, 2, 2 } }, { 2, { 6, 2 } }, { 2, { 12, 4 } }, { 3, { 2, 2, 4 } }, { 3, { 6, 6, 4 } }, { 3, { 16, 8, 8 } }, { 3, { 4, 2, 2 } } };
        return p;
    }
    /** Le pas en cours à l'instant q (en noires) d'un rythme irrégulier (compté depuis le début). */
    inline long long patStep (int pat, double q) noexcept
    {
        const auto& P = rhythmPats()[std::clamp (pat, 0, numRhythmPats - 1)];
        double total = 0.0;
        for (int i = 0; i < P.n; ++i) total += P.q[i];
        q = std::max (0.0, q);
        const auto cyc = (long long) std::floor (q / total + 1.0e-9);
        double r = q - (double) cyc * total, acc = P.q[0];
        int i = 0;
        while (i < P.n - 1 && r >= acc - 1.0e-9) { ++i; acc += P.q[i]; }
        return cyc * P.n + i;
    }
    inline const std::vector<std::string>& chordLenNames()
    {
        static const std::vector<std::string> n { "1/2 mesure", "1 mesure", "2 mesures", "4 mesures",
            "1 + 1 + 2 mesures", "2 + 1 + 1 mesures", "1 + 1 + 1 + \xC2\xBD + \xC2\xBD", "1 + 1 + \xC2\xBD + \xC2\xBD", "2 + 2 + 1 + 1 mesures", "2 + 1 + \xC2\xBD + \xC2\xBD",
            "1\xC2\xBD + \xC2\xBD mesure", "3 + 1 mesures", "\xC2\xBD + \xC2\xBD + 1 mesure", "1\xC2\xBD + 1\xC2\xBD + 1 mesure" };
        return n;
    }
    inline double chordQuarters (int i) noexcept { static constexpr double q[] { 2, 4, 8, 16 }; return q[i < 0 ? 0 : i > 3 ? 3 : i]; }
    /** Rythme irrégulier d'une durée d'accord (-1 : régulier). */
    inline int chordPatOf (int i) noexcept { return i >= 4 && i <= 13 ? i - 4 : -1; }
    inline const std::vector<std::string>& evolPerNames() { static const std::vector<std::string> n { "4 mesures", "8 mesures", "16 mesures", "32 mesures" }; return n; }
    inline double evolQuarters (int i) noexcept { static constexpr double q[] { 16, 32, 64, 128 }; return q[i < 0 ? 0 : i > 3 ? 3 : i]; }

    /** Champs v2 de chaque orbite (bloc ajouté après la v1) : les 4 premiers sont communs aux batteries et aux synthés. */
    enum ExtField { xGrid = 0, xAcc, xVar, xPhrase, xMotif, xAmb, xMlen, xFollow };
    constexpr int extDrumFields = 5, extMelFields = 8, extDrumGlobals = 1, extMelGlobals = 5;
    enum MelExtGlobal { egProg = 0, egChord, egEvol, egEvolPer, egSeed };

    /** v2 des synthés : à la FIN, après addMelodicParams. */
    inline void addMelodicParamsV2 (grv::engine::ModuleDesc& m)
    {
        using grv::engine::P; using grv::engine::C; using grv::engine::I;
        m.params.push_back (C ("omprog", "Orbitorium progression", progressionNames(), 0));
        m.params.push_back (C ("omchord", "Orbitorium dur\xC3\xA9" "e de l'accord", chordLenNames(), 1));
        m.params.push_back (P ("omevol", "Orbitorium \xC3\xA9volution", "%", 0, 100, 0));
        m.params.push_back (C ("omevolper", "Orbitorium \xC3\xA9volution tous les", evolPerNames(), 1));
        m.params.push_back (I ("omseed", "Orbitorium graine", "", 0, 999, 1));
        for (int k = 0; k < melOrbits; ++k)
        {
            const auto id = "om" + std::to_string (k + 1);
            const auto nm = k == 0 ? std::string ("Centre ") : "Orbite " + std::to_string (k) + " ";
            m.params.push_back (C (id + "grid", nm + "grille", gridNames(), 0));
            m.params.push_back (C (id + "acc", nm + "accents", accentNames(), 0));
            m.params.push_back (C (id + "var", nm + "variation", melVarNames(), 0));
            m.params.push_back (C (id + "phrase", nm + "phrase", phraseNames(), 1));
            m.params.push_back (C (id + "motif", nm + "motif", motifNames(), 0));
            m.params.push_back (I (id + "amb", nm + "ambitus", "", 1, 14, 4));
            m.params.push_back (I (id + "mlen", nm + "longueur du motif", "", 0, 16, 0));
            m.params.push_back (C (id + "follow", nm + "suit l'accord", followNames(), 1));
        }
    }
    /** v3 des synthés (29 nov. 2026) : pas et décalage du motif de chaque orbite, à la FIN, après addMelodicParamsV2.
        Valeurs de départ : seconde, décalage 0 (les mélodies d'avant ne changent pas). */
    enum V3Field { yStep = 0, yShift };
    constexpr int v3MelFields = 2;
    inline const std::vector<std::string>& stepNames()
    {
        static const std::vector<std::string> n { "Seconde", "Tierce", "Quarte", "Quinte" };
        return n;
    }
    inline void addMelodicParamsV3 (grv::engine::ModuleDesc& m)
    {
        using grv::engine::C; using grv::engine::I;
        for (int k = 0; k < melOrbits; ++k)
        {
            const auto id = "om" + std::to_string (k + 1);
            const auto nm = k == 0 ? std::string ("Centre ") : "Orbite " + std::to_string (k) + " ";
            m.params.push_back (C (id + "step", nm + "pas du motif", stepNames(), 0));
            m.params.push_back (I (id + "shift", nm + "d\xC3\xA9" "calage du motif", "", 0, 15, 0));
        }
    }
    /** 29 nov. 2026 (retour d'Henrico) : variation d'ENSEMBLE des batteries — sur la dernière mesure de chaque phrase
        (en mesures, commune à toutes les orbites au tempo), et quelque chose sur le premier temps de la phrase. */
    /** 30 nov. 2026 (retour d'Henrico : « un break qui fait juste un silence, ce n'est pas ce qu'on attend ») : 31
        variations de plus, À LA FIN de la liste (projets : version 23 du format). Les deux « Break » d'avant
        s'appellent « Trou » (c'est ce qu'ils font : le trou avant la reprise) ; les vrais breaks coupent le groove ET
        roulent dedans. Familles (compétences de composition électro : fills, montées, breaks, stutter) :
        - breaks : le groove se coupe sur la fin, un roulement (caisse, triolets, caisse + toms, kick) remplit le trou ;
        - roulements par-dessus le groove : 2 temps, accéléré (croches → triolets → doubles → triples), triolets,
          une mesure, montée de caisse sur la phrase ou sur les 2 dernières mesures (noires → croches → doubles →
          triples, en crescendo), fill 3 contre 4 ;
        - toms : descente, montée, triolets, caisse puis toms (fill « rock ») ;
        - kick : roulement du dernier temps, roulement accéléré sur la mesure (hardcore, frenchcore) ;
        - le groove transformé sur la dernière mesure : stutter (le 1er temps répété, ou de plus en plus court),
          demi-temps, à l'envers, contretemps seuls, sans le kick, kick seul, charleys seuls, haché, crescendo,
          ratchets, shuffle, respiration (la dernière croche coupée).
        Les fills jouent les sons du kit trouvés par famille (caisse = « Son du roulement », toms, kick), voir FillPads. */
    enum EnsVar { evNone = 0, evFill, evFillTri, evDense, evSilence, evBreak1, evBreak2, evRoll,
                  evBrRoll1, evBrRoll2, evBrTri, evBrToms, evBrKick,
                  evRoll2, evRollAccel, evRollTri, evRollBar, evBuild, evBuild2, evPoly3,
                  evTomsDown, evTomsUp, evTomsTri, evRockFill,
                  evKickRoll, evKickRollBar,
                  evStutter, evStutterAcc, evHalf, evReverse, evOff, evNoKick, evKickOnly, evHatsOnly, evGate, evCresc, evRatchet, evShuffle, evBreathe,
                  numEnsVars };
    inline const std::vector<std::string>& ensVarNames()
    {
        static const std::vector<std::string> n { "Aucune", "Fill (doubles)", "Fill (triolets)", "Plus dense", "Silence", "Trou (dernier temps)",
                                                  "Trou (deux derniers temps)", "Roulement final",
                                                  "Break + roulement (dernier temps)", "Break + roulement acc\xC3\xA9l\xC3\xA9r\xC3\xA9", "Break + triolets",
                                                  "Break + caisse et toms", "Break + roulement de kick",
                                                  "Roulement (deux temps)", "Roulement acc\xC3\xA9l\xC3\xA9r\xC3\xA9 (mesure)", "Roulement en triolets",
                                                  "Roulement d'une mesure", "Mont\xC3\xA9" "e de caisse (phrase)", "Mont\xC3\xA9" "e de caisse (2 mesures)",
                                                  "Fill 3 contre 4",
                                                  "Toms qui descendent", "Toms qui montent", "Toms en triolets", "Caisse puis toms",
                                                  "Roulement de kick", "Roulement de kick (mesure)",
                                                  "Stutter (1er temps r\xC3\xA9p\xC3\xA9t\xC3\xA9)", "Stutter acc\xC3\xA9l\xC3\xA9r\xC3\xA9", "Demi-temps",
                                                  "\xC3\x80 l'envers", "Contretemps seuls", "Sans le kick", "Kick seul", "Charleys seuls", "Hach\xC3\xA9",
                                                  "Crescendo", "Ratchets", "Shuffle", "Respiration (derni\xC3\xA8re croche)" };
        return n;
    }
    /** Variations qui jouent des coups à elles (fills sur des sons du kit), en plus des orbites. */
    inline bool ensHasFill (int v) noexcept
    {
        return v == evRoll || (v >= evBrRoll1 && v <= evKickRollBar);
    }
    /** Où le groove des orbites s'arrête dans la dernière mesure (en noires depuis le début de la mesure). */
    inline double ensCut (int v) noexcept
    {
        switch (v)
        {
            case evSilence: return 0.0;
            case evBreak1: case evBrRoll1: return 3.0;
            case evBreak2: case evBrRoll2: case evBrTri: case evBrToms: case evBrKick: case evHalf: return 2.0;
            case evStutter: case evStutterAcc: return 1.0;
            case evBreathe: return 3.5;
            default: return 4.0;
        }
    }
    /** Marge en noires pour retrouver les coups déplacés par la variation (en arrière / en avant). */
    inline double ensLookBack (int v) noexcept { return v == evNone ? 0.0 : (v == evStutter || v == evStutterAcc || v == evHalf || v == evReverse) ? 4.0 : 2.0; }
    inline double ensLookAhead (int v) noexcept { return v == evReverse ? 4.0 : 0.0; }
    /** Les sons du kit pour les fills, trouvés par famille de pad (calculés hors du fil audio). */
    struct FillPads
    {
        int kick = 0, low = -1, mid = -1, high = -1;
        std::uint32_t kickMask = 1u, hatMask = 0u;
    };
    inline FillPads fillPadsOf (const std::vector<std::string>& kinds, const std::vector<std::string>& names)
    {
        FillPads f;
        f.kickMask = 0u;
        std::vector<int> toms;
        auto lower = [] (std::string t) { for (auto& ch : t) ch = (char) std::tolower ((unsigned char) ch); return t; };
        int kick = -1;
        for (int p = 0; p < (int) kinds.size() && p < 16; ++p)
        {
            const auto& k = kinds[(size_t) p];
            if (k == "kick") { f.kickMask |= 1u << p; if (kick < 0) kick = p; }
            if (k == "hatClosed" || k == "hatOpen") f.hatMask |= 1u << p;
            if (k == "tom") toms.push_back (p);
        }
        f.kick = std::max (0, kick);
        if (f.kickMask == 0u) f.kickMask = 1u;
        int lo = -1, hi = -1, mi = -1;
        for (int p : toms)
        {
            const auto nm = p < (int) names.size() ? lower (names[(size_t) p]) : std::string();
            if (lo < 0 && (nm.find ("grave") != std::string::npos || nm.find ("low") != std::string::npos || nm.find ("basse") != std::string::npos)) lo = p;
            else if (hi < 0 && (nm.find ("aigu") != std::string::npos || nm.find ("high") != std::string::npos || nm.find ("haut") != std::string::npos)) hi = p;
            else if (mi < 0) mi = p;
        }
        // sans nom parlant : dans l'ordre des pads (grave, médium, aigu)
        if (lo < 0 && ! toms.empty()) lo = toms.front();
        if (hi < 0 && toms.size() > 1) hi = toms.back();
        if (mi < 0 && toms.size() > 2) mi = toms[toms.size() / 2];
        if (mi < 0) mi = lo >= 0 && hi >= 0 ? (lo < hi ? lo : hi) : std::max (lo, hi);
        if (hi < 0) hi = mi;
        if (lo < 0) lo = mi;
        f.low = lo; f.mid = mi; f.high = hi;
        return f;
    }
    inline const std::vector<std::string>& ensPhraseNames() { static const std::vector<std::string> n { "1 mesure", "2 mesures", "4 mesures", "8 mesures", "16 mesures" }; return n; }
    inline int ensPhraseBars (int i) noexcept { static constexpr int b[] { 1, 2, 4, 8, 16 }; return b[i < 0 ? 0 : i > 4 ? 4 : i]; }
    enum EnsFirst { efNone = 0, efAccent, efPad, efBoth };
    enum EnsGlobal { enVar = 0, enPhrase, enScope, enRollPad, enFirst, enFirstPad, numEnsGlobals };
    /** v3 des batteries (29 nov. 2026) : à la FIN, après addParamsV2. */
    inline void addParamsV3 (grv::engine::ModuleDesc& m)
    {
        using grv::engine::C;
        auto lower = [] (std::string t) { for (auto& ch : t) ch = (char) std::tolower ((unsigned char) ch); return t; };
        int roll = -1, first = -1;
        for (int p = 0; p < (int) m.padKinds.size() && roll < 0; ++p) if (m.padKinds[(size_t) p] == "snare") roll = p;
        for (int p = 0; p < (int) m.padKinds.size() && roll < 0; ++p) if (m.padKinds[(size_t) p] == "clap") roll = p;
        for (int p = 0; p < (int) m.padNames.size() && first < 0; ++p) if (lower (m.padNames[(size_t) p]).find ("crash") != std::string::npos) first = p;
        for (int p = 0; p < (int) m.padKinds.size() && first < 0; ++p) if (m.padKinds[(size_t) p] == "cymbal") first = p;
        for (int p = 0; p < (int) m.padKinds.size() && first < 0; ++p) if (m.padKinds[(size_t) p] == "hatOpen") first = p;
        m.params.push_back (C ("orbiensvar", "Orbitorium variation d'ensemble", ensVarNames(), 0));
        m.params.push_back (C ("orbiensphr", "Orbitorium phrase d'ensemble", ensPhraseNames(), 2));
        m.params.push_back (C ("orbiensscope", "Orbitorium variation d'ensemble du centre", { "Sans le centre", "Avec le centre" }, 0));
        m.params.push_back (C ("orbiensroll", "Orbitorium son du roulement", padNamesOf (m), (float) std::max (0, roll)));
        m.params.push_back (C ("orbiensfirst", "Orbitorium premier temps de la phrase", { "Rien", "Accent", "Son choisi", "Accent et son choisi" }, 0));
        m.params.push_back (C ("orbiensfpad", "Orbitorium son du premier temps", padNamesOf (m), (float) std::max (0, first)));
    }
    /** v4 des synthés (29 nov. 2026, retour d'Henrico) : CYCLE DES QUINTES — la tonalité peut changer toute seule,
        toutes les N mesures, en restant entre tons voisins : quintes montantes ou descendantes, relatif (majeur ↔
        mineur, mêmes notes), homonyme (même tonique), aller-retour à la dominante ou à la sous-dominante, tour I-IV-V,
        tons voisins au hasard (figé par la graine), montée d'un ton ou d'un demi-ton. Les notes des orbites restent des
        degrés : la mélodie suit la nouvelle tonalité. */
    enum KeyMove { kmNone = 0, kmFifthUp, kmFifthDown, kmRelative, kmParallel, kmDominant, kmSubdominant, kmI_IV_V, kmNeighbours, kmToneUp, kmSemiUp, numKeyMoves };
    inline const std::vector<std::string>& keyMoveNames()
    {
        static const std::vector<std::string> n { "Aucun", "Quintes montantes (\xE2\x99\xAF)", "Quintes descendantes (\xE2\x99\xAD)", "Relatif (majeur \xE2\x86\x94 mineur)",
                                                  "Homonyme (m\xC3\xAA" "me tonique)", "Dominante (aller-retour)", "Sous-dominante (aller-retour)", "Tour I - IV - V - I",
                                                  "Tons voisins (hasard)", "Mont\xC3\xA9" "e d'un ton", "Mont\xC3\xA9" "e d'un demi-ton" };
        return n;
    }
    inline const std::vector<std::string>& keyPerNames()
    {
        static const std::vector<std::string> n { "2 mesures", "4 mesures", "8 mesures", "16 mesures", "32 mesures",
            // 3 déc. 2026 (Henrico) : plus court, et irrégulier
            "1 mesure", "1/2 mesure", "2 + 1 + 1 mesures", "1 + 1 + 2 mesures", "4 + 2 + 2 mesures", "2 + 2 + 1 + 1 mesures", "Acc\xC3\xA9l\xC3\xA8re : 1 + \xC2\xBD + \xC2\xBD",
            "Acc\xC3\xA9l\xC3\xA8re : 2 + 1 + \xC2\xBD + \xC2\xBD" };
        return n;
    }
    /** Durée d'une tonalité en noires ; négative : -(rythme irrégulier + 1). */
    inline double keyPerQuarters (int i) noexcept
    {
        static constexpr double q[] { 8, 16, 32, 64, 128, 4, 2 };
        static constexpr int pats[] { 1, 0, 10, 4, 11, 5 };
        if (i >= 7 && i <= 12) return -(double) (pats[i - 7] + 1);
        return q[i < 0 ? 0 : i > 6 ? 6 : i];
    }
    /** Le pas de tonalité à l'instant q (durée régulière, ou rythme irrégulier codé en négatif). */
    inline long long keyStep (double perQ, double q) noexcept
    {
        if (perQ < 0.0) return patStep ((int) std::lround (-perQ) - 1, q);
        return (long long) std::floor (std::max (0.0, q) / std::max (1.0, perQ));
    }
    /** Gamme « majeure » (majeure, lydien, mixolydien, pentatonique majeure) ? */
    /** Gamme sans majeur ni mineur (par tons, chromatique, gammes du monde ajoutées le 29 nov. sauf mineure
        mélodique, locrien et bebop) : relatif et homonyme ne changent que la tonique. */
    inline bool fixedModeScale (int sc) noexcept { return sc == 11 || sc == 14 || (sc >= 15 && sc != 27 && sc != 28 && sc != 31); }
    inline bool majorLike (int sc) noexcept { return sc == 0 || sc == 5 || sc == 6 || sc == 8 || sc == 31; }
    /** Gamme du relatif / de l'homonyme (les pentatoniques restent pentatoniques ; par tons et chromatique ne changent pas). */
    inline int otherModeScale (int sc) noexcept
    {
        if (fixedModeScale (sc)) return sc;
        switch (sc) { case 0: case 5: case 6: case 31: return 1; case 8: return 9; case 9: case 10: return 8; default: return 0; }
    }
    /** Ramène un décalage de tonique entre −5 et +6 demi-tons (la mélodie reste dans son registre). */
    inline int foldKey (int x) noexcept { return ((x % 12) + 12 + 5) % 12 - 5; }
    struct Key { int add = 0, scale = 0; };
    /** Tonalité à l'instant q (en noires) : décalage de la tonique et gamme, d'après la tonalité de départ. */
    inline Key keyAt (int move, double perQ, int seed, int baseScale, double q) noexcept
    {
        Key k { 0, baseScale };
        if (move <= kmNone || move >= numKeyMoves) return k;
        const auto st = keyStep (perQ, q);
        const bool odd = (st & 1) != 0;
        const bool fixedMode = fixedModeScale (baseScale);
        auto relative = [&] (Key& x) { if (fixedMode) return; x.add += majorLike (x.scale) ? -3 : 3; x.scale = otherModeScale (x.scale); };
        switch (move)
        {
            case kmFifthUp: k.add = foldKey ((int) ((7 * st) % 12)); break;
            case kmFifthDown: k.add = foldKey ((int) ((5 * st) % 12)); break;
            case kmRelative: if (odd) relative (k); break;
            case kmParallel: if (odd && ! fixedMode) k.scale = otherModeScale (k.scale); break;
            case kmDominant: if (odd) k.add = foldKey (7); break;
            case kmSubdominant: if (odd) k.add = foldKey (5); break;
            case kmI_IV_V: { static constexpr int t[] { 0, 5, 7, 0 }; k.add = foldKey (t[st % 4]); break; }
            case kmNeighbours:
                if (st > 0)
                {
                    // les tons voisins : la tonalité, sa dominante, sa sous-dominante, et leurs relatifs
                    const int pick = std::min (5, (int) (hash01 ((std::uint64_t) (seed + 11) * 2654435761ULL + (std::uint64_t) st * 40503ULL) * 6.0));
                    if (pick == 1 || pick == 4) k.add = foldKey (7);
                    if (pick == 2 || pick == 5) k.add = foldKey (5);
                    if (pick >= 3) relative (k);
                    k.add = foldKey (k.add);
                }
                break;
            case kmToneUp: k.add = foldKey ((int) ((2 * st) % 12)); break;
            case kmSemiUp: k.add = foldKey ((int) (st % 12)); break;
            default: break;
        }
        return k;
    }
    /** 29 nov. 2026 (retour d'Henrico) : ORDRE MANUEL DES TONALITÉS dans le cycle des quintes (indépendant de la
        progression d'accords, qui continue dans chaque tonalité) — cinq cases ; les cases
        remplies jouent dans l'ordre (2, 3, 4 ou 5 tonalités), une tonalité tous les N mesures (« Tous les »), puis on
        recommence. Case : 0 vide, 1 à 12 les tonalités majeures dans l'ordre du cycle (Do, Sol, Ré…), 13 à 24 leurs
        relatives mineures (La m, Mi m, Si m…). La gamme suit : majeure pour une case majeure, mineure pour une case
        mineure (les pentatoniques restent pentatoniques ; par tons et chromatique ne changent pas). */
    constexpr int pathSlots = 5;
    inline const std::vector<std::string>& pathKeyNames()
    {
        static const std::vector<std::string> n { "\xE2\x80\x94",
            "Do", "Sol", "R\xC3\xA9", "La", "Mi", "Si", "Fa\xE2\x99\xAF", "R\xC3\xA9\xE2\x99\xAD", "La\xE2\x99\xAD", "Mi\xE2\x99\xAD", "Si\xE2\x99\xAD", "Fa",
            "La m", "Mi m", "Si m", "Fa\xE2\x99\xAF m", "Do\xE2\x99\xAF m", "Sol\xE2\x99\xAF m", "Mi\xE2\x99\xAD m", "Si\xE2\x99\xAD m", "Fa m", "Do m", "Sol m", "R\xC3\xA9 m" };
        return n;
    }
    /** Tonique (0 = do) d'une case remplie. */
    inline int pathRoot (int v) noexcept
    {
        static constexpr int maj[12] { 0, 7, 2, 9, 4, 11, 6, 1, 8, 3, 10, 5 };
        return v <= 12 ? maj[std::clamp (v, 1, 12) - 1] : (maj[std::clamp (v, 13, 24) - 13] + 9) % 12;
    }
    /** Tonalité de l'ordre manuel à l'instant q ; faux si aucune case n'est remplie. */
    inline bool pathKeyAt (const int* slots, int n, double perQ, int tonic, int baseScale, double q, Key& k) noexcept
    {
        int filled[pathSlots] {};
        int c = 0;
        for (int i = 0; i < n && i < pathSlots; ++i) if (slots[i] >= 1 && slots[i] <= 24) filled[c++] = slots[i];
        if (c == 0) return false;
        const auto st = keyStep (perQ, q);
        const int v = filled[st % c];
        const bool minor = v > 12;
        k.add = foldKey (pathRoot (v) - tonic);
        const bool fixedMode = fixedModeScale (baseScale);
        k.scale = fixedMode || majorLike (baseScale) == ! minor ? baseScale : otherModeScale (baseScale);
        return true;
    }
    /** Note MIDI d'une orbite dans une tonalité donnée (cycle des quintes). */
    inline int melNoteKey (const float* g, int value, const Key& k) noexcept
    {
        const auto root = 12 * (std::clamp ((int) g[mgOct], 0, 8) + 1) + std::clamp ((int) g[mgRoot], 0, 11) + k.add;
        const auto semi = g[mgScaleOnly] > 0.5f ? degreeSemis (k.scale, value) : value;
        return std::clamp (root + semi, 0, 127);
    }
    inline void addMelodicParamsV4 (grv::engine::ModuleDesc& m)
    {
        using grv::engine::C;
        m.params.push_back (C ("omkeymove", "Orbitorium cycle des quintes", keyMoveNames(), 0));
        m.params.push_back (C ("omkeyper", "Orbitorium changement de tonalit\xC3\xA9 tous les", keyPerNames(), 2));
    }
    /** v5 (29 nov. 2026) : ordre manuel des tonalités dans le cycle des quintes, à la FIN. */
    inline void addMelodicParamsV5 (grv::engine::ModuleDesc& m)
    {
        using grv::engine::C;
        for (int i = 0; i < pathSlots; ++i)
            m.params.push_back (C ("omkp" + std::to_string (i + 1), "Orbitorium ordre des tonalit\xC3\xA9s " + std::to_string (i + 1), pathKeyNames(), 0));
    }

    //----------------------------------------------------------------------------------------------------------
    // v6 (30 nov. 2026, demande d'Henrico : « je veux absolument tout ») : « Composition » — accords et renversements,
    // jeu en accords, ornements à probabilité, anticipations, formes de phrase, emprunts, accents qui s'entendent.
    // Réglages à la FIN (positions figées) ; à leurs valeurs de départ, le jeu d'avant ne change pas (sauf la force
    // des accents : 60 % pour les nouveaux, 0 % pour les projets d'avant, par la conversion du format 24).
    enum Voice { voRoot = 0, voInv1, voInv2, voLead, voTurn, voOpen, numVoices };
    enum Form { fmFree = 0, fmQA, fmMarchDown, fmMarchUp, fmMarchThirds, fmAABA, numForms };
    enum Orn { onNone = 0, onPass, onAppog, onBrod, onHold, onEcho, onRandom, numOrns };
    enum Play { plNote = 0, plChord, plStab };
    enum Follow { flNone = 0, flTranspose, flMagnetStrong, flMagnetAll };
    enum AccTarget { atVel = 0, atDur, atBoth };
    enum V6Global { zgVoice = 0, zgSeventh, zgBass, zgForm, zgBorrow, zgAccF, zgAccT };
    enum V6Field { zPlay = 0, zOrn, zOrnP, zAntic };
    constexpr int v6Globals = 7, v6Fields = 4;
    inline const std::vector<std::string>& voiceNames()
    {
        static const std::vector<std::string> n { "Fondamental", "1er renversement", "2e renversement", "Conduite des voix", "Renversement qui tourne", "Accord ouvert" };
        return n;
    }
    inline const std::vector<std::string>& formNames()
    {
        static const std::vector<std::string> n { "Libre", "Question / r\xC3\xA9ponse", "Marche descendante", "Marche montante", "Marche par tierces", "A A A\xE2\x80\xB2 A" };
        return n;
    }
    inline const std::vector<std::string>& borrowNames() { static const std::vector<std::string> n { "Aucun", "Rares", "Souvent" }; return n; }
    inline const std::vector<std::string>& accTargetNames() { static const std::vector<std::string> n { "V\xC3\xA9locit\xC3\xA9", "Dur\xC3\xA9" "e", "V\xC3\xA9locit\xC3\xA9 et dur\xC3\xA9" "e" }; return n; }
    inline const std::vector<std::string>& playNames() { static const std::vector<std::string> n { "Note", "Accord plaqu\xC3\xA9", "Accord court" }; return n; }   // 1er déc. : « plaqué » (anglais : Block chord ; « Accord » seul donnait « Tune »)
    inline const std::vector<std::string>& ornNames()
    {
        static const std::vector<std::string> n { "Aucun", "Note de passage", "Appoggiature", "Broderie", "Note tenue", "\xC3\x89" "cho", "Au hasard" };
        return n;
    }
    inline void addMelodicParamsV6 (grv::engine::ModuleDesc& m)
    {
        using grv::engine::P; using grv::engine::C;
        const std::vector<std::string> onOff { "Non", "Oui" };
        m.params.push_back (C ("omvoice", "Orbitorium voix des accords", voiceNames(), 0)); // l'Init met l'accord ouvert
        m.params.push_back (C ("om7th", "Orbitorium septi\xC3\xA8mes", onOff, 0));
        m.params.push_back (C ("ombass", "Orbitorium basse du renversement", onOff, 0));
        m.params.push_back (C ("omform", "Orbitorium forme de phrase", formNames(), 0));
        m.params.push_back (C ("omborrow", "Orbitorium emprunts", borrowNames(), 0));
        m.params.push_back (P ("omaccf", "Orbitorium force des accents", "%", 0, 100, 60));
        m.params.push_back (C ("omacct", "Orbitorium accents sur", accTargetNames(), atBoth));
        for (int k = 0; k < melOrbits; ++k)
        {
            const auto id = "om" + std::to_string (k + 1);
            const auto nm = k == 0 ? std::string ("Centre ") : "Orbite " + std::to_string (k) + " ";
            m.params.push_back (C (id + "play", nm + "jeu", playNames(), 0));
            m.params.push_back (C (id + "orn", nm + "ornement", ornNames(), 0));
            m.params.push_back (P (id + "ornp", nm + "probabilit\xC3\xA9 de l'ornement", "%", 0, 100, 25));
            m.params.push_back (P (id + "antic", nm + "anticipation", "%", 0, 100, 0));
        }
    }

    //----------------------------------------------------------------------------------------------------------
    // v7 (1er déc. 2026, demande d'Henrico : « une boîte à outils pour écrire de la musique électronique, simple et
    // intuitive ») — compétences « Mélodies et rythmes électro » et « Compositeur électro » :
    //   · FIN DE PHRASE par orbite : toutes les 1, 2, 4, 8, 16 ou 32 mesures (comptées depuis le début du morceau), un
    //     geste sur la fin de la dernière mesure — relance (le dernier coup doublé d'une double), triolet, triples
    //     croches, coup avant, décalé, accent final, trou, dernier temps coupé, roulements (doubles, triolets, qui
    //     accélère) ; synthés : montée, descente, approche de l'accord suivant, octave, fin sur la tonique ou la quinte,
    //     accord plaqué, tenue ;
    //   · JOUE : toujours, ou une mesure sur deux, les mesures 1-2 (ou 3-4) de 4, 1-4 (ou 5-8) de 8… (question /
    //     réponse entre deux orbites, coups qui ne viennent qu'en fin de phrase) ;
    //   · MON MOTIF A et B (synthés) : deux suites de 1 à 16 notes écrites à la main (rangs dans la gamme, « — » :
    //     silence), que toute orbite peut jouer comme motif.
    // Réglages à la FIN (positions figées) ; au départ (« Non », « Toujours ») rien ne change.
    enum FinGesture { fgNone = 0, fgDouble, fgTriplet, fgRatchet, fgPickup, fgShift, fgAccent, fgDrop, fgCutBeat, fgRoll, fgRollTri, fgRollAcc,
                      numDrumGestures, fgRise = numDrumGestures, fgFall, fgApproach, fgOctave, fgTonic, fgFifth, fgChord, fgHold, numMelGestures };
    inline const std::vector<std::string>& finPeriodNames()
    {
        static const std::vector<std::string> n { "Non", "Chaque mesure", "Toutes les 2 mesures", "Toutes les 4 mesures", "Toutes les 8 mesures",
                                                  "Toutes les 16 mesures", "Toutes les 32 mesures" };
        return n;
    }
    inline int finPeriodBars (int i) noexcept { static constexpr int b[] { 0, 1, 2, 4, 8, 16, 32 }; return b[i < 0 ? 0 : i > 6 ? 6 : i]; }
    inline const std::vector<std::string>& gestureNames (bool mel)
    {
        static const std::vector<std::string> d { "Aucun", "Relance (doubl\xC3\xA9)", "Triolet", "Triples croches", "Coup avant", "D\xC3\xA9" "cal\xC3\xA9",
            "Accent final", "Trou", "Dernier temps coup\xC3\xA9", "Roulement", "Roulement en triolets", "Roulement qui acc\xC3\xA9l\xC3\xA8re" };
        static const std::vector<std::string> m = [] {
            auto v = d;
            for (const char* x : { "Mont\xC3\xA9" "e", "Descente", "Approche de l'accord suivant", "Octave", "Fin sur la tonique", "Fin sur la quinte",
                                   "Accord plaqu\xC3\xA9", "Tenue" })
                v.push_back (x);
            return v;
        }();
        return mel ? m : d;
    }
    /** Durée (en noires) de la fin de mesure remplacée par le geste (0 : le geste touche le dernier coup seulement). */
    inline double finSpanQ (int g) noexcept
    {
        switch (g) { case fgCutBeat: case fgRoll: case fgRollTri: case fgRise: case fgFall: return 1.0; case fgRollAcc: return 2.0; default: return 0.0; }
    }
    enum When { whAll = 0, wh1of2, wh2of2, wh12of4, wh34of4, wh4of4, wh14of8, wh58of8, wh8of8,
                // 3 déc. 2026 (Henrico) : tout sauf la dernière (1-2-3 rien), et l'inverse
                wh123of4, wh17of8, wh1of4, wh234of4, numWhens };
    inline const std::vector<std::string>& whenNames()
    {
        static const std::vector<std::string> n { "Toujours", "Mesure 1 sur 2", "Mesure 2 sur 2", "Mesures 1-2 sur 4", "Mesures 3-4 sur 4",
                                                  "Mesure 4 sur 4", "Mesures 1-4 sur 8", "Mesures 5-8 sur 8", "Mesure 8 sur 8",
                                                  "Mesures 1-3 sur 4 (pas la 4e)", "Mesures 1-7 sur 8 (pas la 8e)", "Mesure 1 sur 4", "Mesures 2-4 sur 4" };
        return n;
    }
    /** La mesure (comptée depuis 0) est-elle jouée par une orbite réglée sur « Joue » w ? */
    inline bool barPlays (int w, long long bar) noexcept
    {
        const auto m = [bar] (long long p) { return (int) (((bar % p) + p) % p); };
        switch (w)
        {
            case wh1of2: return m (2) == 0;   case wh2of2: return m (2) == 1;
            case wh12of4: return m (4) < 2;   case wh34of4: return m (4) >= 2; case wh4of4: return m (4) == 3;
            case wh14of8: return m (8) < 4;   case wh58of8: return m (8) >= 4; case wh8of8: return m (8) == 7;
            case wh123of4: return m (4) < 3;  case wh17of8: return m (8) < 7;  case wh1of4: return m (4) == 0; case wh234of4: return m (4) >= 1;
            default: return true;
        }
    }
    constexpr int v7Fields = 4, cmMax = 16, cmRest = -8; // fin (période, geste), joue, motif de fin ; motif à soi : 16 notes, -8 = silence
    enum V7Field { wPer = 0, wGes, wWhen, wMot };
    /** Motif de fin (demande d'Henrico : « un rythme fixe, et d'un coup un galop à la fin ») : un motif rythmique joué
        seulement sur la dernière mesure de la phrase, sur tous les coups de l'orbite dans cette mesure. */
    inline const std::vector<std::string>& finMotifNames()
    {
        static const std::vector<std::string> n { "Aucun", "Galop", "Ratchet \xC3\x97" "2", "Ratchet \xC3\x97" "3", "Flam", "\xC3\x89" "cho", "Triolet",
                                                  "B\xC3\xA9gaiement", "Drag", "Fant\xC3\xB4me avant", "Doubl\xC3\xA9 (coups \xC3\x97" "2)" };
        return n;
    }
    constexpr int fmDense = 10; // « Doublé » : un coup au milieu de chaque écart
    inline int finMotifRhythm (int i) noexcept
    {
        static constexpr int r[] { rFixed, rGallop, rRatchet2, rRatchet3, rFlam, rEcho, rTriplet, rStutter, rDrag, rGhostBefore, rFixed };
        return r[i < 0 ? 0 : i > 10 ? 10 : i];
    }
    /** Par orbite (synthés et batteries), à la FIN : période et geste de fin de phrase, « Joue ». */
    inline void addOrbitParamsV7 (grv::engine::ModuleDesc& m, bool mel)
    {
        using grv::engine::C;
        const int count = mel ? melOrbits : numOrbits;
        for (int k = 0; k < count; ++k)
        {
            const auto id = std::string (mel ? "om" : "ob") + std::to_string (k + 1);
            const auto nm = mel ? (k == 0 ? std::string ("Centre ") : "Orbite " + std::to_string (k) + " ") : "Orbite " + std::to_string (k + 1) + " ";
            m.params.push_back (C (id + "fper", nm + "fin de phrase", finPeriodNames(), 0));
            m.params.push_back (C (id + "fges", nm + "geste de fin", gestureNames (mel), 0));
            m.params.push_back (C (id + "when", nm + "joue", whenNames(), 0));
            m.params.push_back (C (id + "fmot", nm + "motif de fin", finMotifNames(), 0));
        }
    }
    /** Synthés, à la FIN : fin de phrase et « Joue » des 8 orbites, puis Mon motif A et B (longueur, 16 notes). Départ :
        A = 1-3-5-5 · 4-3-2-2 (une question), B = 1-3-5-5 · 4-3-2-1 (sa réponse). */
    inline void addMelodicParamsV7 (grv::engine::ModuleDesc& m)
    {
        using grv::engine::I;
        addOrbitParamsV7 (m, true);
        static constexpr int A[cmMax] { 0, 2, 4, 4, 3, 2, 1, 1 }, B[cmMax] { 0, 2, 4, 4, 3, 2, 1, 0 };
        for (int w = 0; w < 2; ++w)
        {
            const std::string id = w == 0 ? "omcma" : "omcmb", nm = w == 0 ? "Mon motif A" : "Mon motif B";
            m.params.push_back (I (id + "len", "Orbitorium " + nm + " : notes", "", 1, cmMax, 8));
            for (int i = 0; i < cmMax; ++i)
                m.params.push_back (I (id + std::to_string (i + 1), "Orbitorium " + nm + " : note " + std::to_string (i + 1), "", cmRest, 14, (float) (w == 0 ? A : B)[i]));
        }
    }
    /** Batteries, à la FIN : fin de phrase et « Joue » des 16 orbites. */
    inline void addParamsV4 (grv::engine::ModuleDesc& m) { addOrbitParamsV7 (m, false); }

    /** Place (en degrés depuis la fondamentale) de la i-ème note de l'accord par tierces dans une gamme de n notes :
        0, 2, 4, 6 sur 7 notes ; 0, 1, 3, 4 sur 5 (pentatonique mineure : accord m7) ; 0, 3, 7, 10 sur 12. */
    inline int chordOff (int i, int n) noexcept { return (4 * i * n + 7) / 14; }
    inline int floorDivI (int a, int b) noexcept { int q = a / b; if ((a % b) != 0 && ((a < 0) != (b < 0))) --q; return q; }
    /** Un accord placé : m notes (3, ou 4 avec la septième), en degrés depuis la fondamentale, du grave à l'aigu. */
    struct Voicing { int m = 3; int w[4] {}; };
    /** Renversement t (0 : fondamental) : les t premières notes montent d'une octave ; shift : toute la voix décalée. */
    inline Voicing invVoicing (int t, int m, int n, int shift) noexcept
    {
        Voicing v; v.m = m;
        for (int i = 0; i < m; ++i) { const int s = i + t; v.w[i] = chordOff (s % m, n) + (s >= m ? n : 0) + shift; }
        return v;
    }
    /** La voix de l'accord selon le réglage « Voix » ; ci : rang de l'accord (renversement qui tourne), r : sa
        fondamentale (conduite des voix : le renversement le plus proche de l'accord de la tonique). */
    inline Voicing chooseVoicing (int mode, long long ci, int r, int m, int n) noexcept
    {
        switch (mode)
        {
            case voInv1: return invVoicing (1, m, n, 0);
            case voInv2: return invVoicing (2, m, n, -n); // la quinte au grave, l'accord redescendu d'une octave (même registre)
            case voLead:
            {
                int s0 = 0;
                for (int i = 0; i < m; ++i) s0 += chordOff (i, n);
                auto best = invVoicing (0, m, n, 0);
                int bd = -1;
                for (int t = 0; t < m; ++t)
                    for (int si = 0; si < 3; ++si)
                    {
                        const auto v = invVoicing (t, m, n, si == 0 ? 0 : si == 1 ? -n : n);
                        int s = 0;
                        for (int i = 0; i < m; ++i) s += r + v.w[i];
                        const int d = std::abs (s - s0);
                        if (bd < 0 || d < bd) { bd = d; best = v; }
                    }
                return best;
            }
            case voTurn: { const int t = (int) (((ci % m) + m) % m); return invVoicing (t, m, n, t >= 2 ? -n : 0); }
            case voOpen:
            {
                // la tierce monte d'une octave : fondamentale, quinte (septième), dixième
                Voicing v; v.m = m;
                v.w[0] = 0; v.w[1] = chordOff (2, n);
                if (m == 4) { v.w[2] = chordOff (3, n); v.w[3] = n + chordOff (1, n); }
                else v.w[2] = n + chordOff (1, n);
                return v;
            }
            default: return invVoicing (0, m, n, 0);
        }
    }
    /** Un degré d (depuis la fondamentale) passé dans la voix de l'accord : les notes de l'accord prennent leur place
        dans le renversement, les notes de passage suivent la note de l'accord en dessous (fondamental : inchangé). */
    inline int mapVoicing (int d, const Voicing& v, int n) noexcept
    {
        const int o = floorDivI (d, n), rem = d - o * n;
        int ci = 0;
        while (ci + 1 < v.m && chordOff (ci + 1, n) <= rem) ++ci;
        return o * n + v.w[ci] + rem - chordOff (ci, n);
    }
    /** Aimant : la note de l'accord (fondamentale r) la plus proche du degré d (à égalité : la plus grave). */
    inline int snapToChord (int d, int r, int m, int n) noexcept
    {
        int best = d, bd = 1 << 30;
        for (int i = 0; i < m; ++i)
        {
            const int c = r + chordOff (i, n);
            const int lo = c + floorDivI (d - c, n) * n, hi = lo + n;
            if (d - lo < bd || (d - lo == bd && lo < best)) { bd = d - lo; best = lo; }
            if (hi - d < bd || (hi - d == bd && hi < best)) { bd = hi - d; best = hi; }
        }
        return best;
    }
    /** Le degré de classe c (modulo n) le plus proche de d (à égalité : le plus grave). */
    inline int snapToClass (int d, int c, int n) noexcept
    {
        const int lo = c + floorDivI (d - c, n) * n, hi = lo + n;
        return hi - d < d - lo ? hi : lo;
    }
    /** Emprunt (gammes à 7 notes) : altération en demi-tons de la classe de degré cls pendant un accord emprunté de
        fondamentale rc. I, IV et V à quinte juste : la tierce change de couleur (en mineur : tierce picarde, IV et V
        majeurs ; en majeur : i, iv et v mineurs) ; en majeur, vi devient ♭VI et vii° devient ♭VII. */
    inline int borrowAlt (int scale, int rc, int cls) noexcept
    {
        const auto& s = scales()[(size_t) std::clamp (scale, 0, (int) scales().size() - 1)];
        if (s.n != 7) return 0;
        const auto st = [&] (int d) { return s.st[((d % 7) + 7) % 7]; };
        const int t3 = (st (rc + 2) - st (rc) + 12) % 12, t5 = (st (rc + 4) - st (rc) + 12) % 12;
        if ((rc == 0 || rc == 3 || rc == 4) && t5 == 7) return cls == (rc + 2) % 7 ? (t3 == 3 ? 1 : t3 == 4 ? -1 : 0) : 0;
        const bool major = st (2) == 4 && st (6) == 11;
        if (major && rc == 5) return cls == 5 || cls == 2 ? -1 : 0;
        if (major && rc == 6) return cls == 6 ? -1 : 0;
        return 0;
    }

    /** v2 des batteries : à la FIN, après addParams. */
    inline void addParamsV2 (grv::engine::ModuleDesc& m)
    {
        using grv::engine::C; using grv::engine::I;
        m.params.push_back (I ("orbiseed", "Orbitorium graine", "", 0, 999, 1));
        for (int k = 0; k < numOrbits; ++k)
        {
            const auto id = "ob" + std::to_string (k + 1);
            const auto nm = k == 0 ? std::string ("Centre ") : "Orbite " + std::to_string (k) + " ";
            m.params.push_back (C (id + "grid", nm + "grille", gridNames(), 0));
            m.params.push_back (C (id + "acc", nm + "accents", accentNames(), 0));
            m.params.push_back (C (id + "var", nm + "variation", drumVarNames(), 0));
            m.params.push_back (C (id + "phrase", nm + "phrase", phraseNames(), 1));
            m.params.push_back (C (id + "rmotif", nm + "motif rythmique", rhythmMotifNames(), 0));
        }
    }

    //----------------------------------------------------------------------------------------------------------
    // Motifs mélodiques
    constexpr int kOct = 1000; // « l'octave » : la taille de la gamme (7 degrés en majeur, 5 en pentatonique)
    struct MotifTable { int n; bool level; int v[16]; }; // level : niveaux 0..100 ramenés à l'ambitus
    inline const MotifTable* motifTable (int motif) noexcept
    {
        static const MotifTable stairs { 4, true, { 25, 50, 75, 100 } }, accPsy { 4, true, { 100, 40, 70, 40 } },
            gallop { 4, true, { 100, 0, 100, 100 } }, gate { 16, true, { 100, 0, 100, 100, 0, 100, 100, 0, 100, 0, 100, 100, 0, 100, 100, 0 } },
            neighbor { 4, false, { 0, 1, 0, -1 } }, trill { 2, false, { 0, 1 } }, octave { 2, false, { 0, kOct } },
            a135 { 3, false, { 0, 2, 4 } }, a1358 { 4, false, { 0, 2, 4, kOct } }, a158 { 3, false, { 0, 4, kOct } },
            a135853 { 6, false, { 0, 2, 4, kOct, 4, 2 } }, aDown { 4, false, { kOct, 4, 2, 0 } }, answer { 8, false, { 0, 2, 4, 4, 3, 2, 1, 0 } },
            psy { 4, false, { 0, 0, 1, 0 } }, goa { 4, false, { 0, kOct, 4, kOct } }, techno { 4, false, { 0, -1, 0, 4 } },
            acid { 8, false, { 0, 0, kOct, 0, 2, 0, kOct, 1 } },
            // 1er déc. 2026 : accroches
            rep5 { 4, false, { 0, 0, 0, 4 } }, rep8 { 4, false, { 0, 0, kOct, 0 } }, h1154 { 4, false, { 0, 0, 4, 3 } },
            d5431 { 4, false, { 4, 3, 2, 0 } }, t1321 { 4, false, { 0, 2, 1, 0 } }, r1235 { 4, false, { 0, 1, 2, 4 } },
            sway { 4, false, { 2, 1, 0, 1 } }, question { 8, false, { 0, 2, 4, 4, 3, 2, 1, 1 } }, psyHook { 4, false, { 0, 1, 0, 3 } },
            technoHook { 4, false, { 0, 0, 2, 0 } }, song { 5, false, { 0, 1, 2, 0, 4 } }, fifths { 2, false, { 0, 4 } };
        switch (motif)
        {
            case mStairs: return &stairs;   case mAccPsy: return &accPsy;   case mGallop: return &gallop;   case mGate: return &gate;
            case mNeighbor: return &neighbor; case mTrill: return &trill;   case mOctave: return &octave;   case mArp135: return &a135;
            case mArp1358: return &a1358;   case mArp158: return &a158;     case mArp135853: return &a135853; case mArpDown: return &aDown;
            case mAnswer: return &answer;   case mPsy: return &psy;         case mGoa: return &goa;         case mTechno: return &techno;
            case mAcid: return &acid;
            case mRep5: return &rep5;       case mRep8: return &rep8;       case mHook1154: return &h1154;  case mDesc5431: return &d5431;
            case mTurn1321: return &t1321;  case mRise1235: return &r1235;  case mSway: return &sway;       case mQuestion: return &question;
            case mPsyHook: return &psyHook; case mTechnoHook: return &technoHook; case mSong: return &song;  case mFifths: return &fifths;
            default: return nullptr;
        }
    }
    /** Nombre de notes avant de reboucler (longueur réglée, sinon la longueur naturelle du motif). */
    inline int motifPeriod (int motif, int amb, int mlen) noexcept
    {
        if (motif <= mFixed) return 1;
        if (mlen > 0) return mlen;
        amb = std::max (1, amb);
        if (const auto* t = motifTable (motif)) return t->n;
        switch (motif)
        {
            case mUp: case mDown: return amb + 1;
            case mUpDown: case mPedalUp: case mPedalDown: return 2 * amb;
            case mWaves: case mRandom: return 8;
            case mWalk: return 16;
            case mStepsUp: case mStepsDown: return 2 * (amb + 1);
            case mSeqUp: case mSeqDown: case mCascade: return 3 * std::max (1, amb - 1);
            case mSpiral: return amb >= 2 ? 2 * (amb - 1) : 2;
            case mPedalTop: return 2 * amb;
            case mConverge: return amb + 1;
            default: return 1;
        }
    }
    /** Degré (depuis la note de l'orbite) du pas i (0..P-1) d'un motif ; n : taille de la gamme. */
    inline int motifDegree (int motif, long long i, int P, int amb, int n, int seed, int k) noexcept
    {
        if (motif <= mFixed || P <= 0) return 0;
        const int A = std::max (1, amb);
        if (const auto* t = motifTable (motif))
        {
            const int v = t->v[(size_t) (i % t->n)];
            if (t->level) return (int) std::lround (v / 100.0 * A);
            return v == kOct ? n : v;
        }
        const auto up = [&] { return P > 1 ? (int) std::lround ((double) i * A / (P - 1)) : 0; };
        const auto key = [&] (long long s) { return (std::uint64_t) (seed + 1) * 2654435761ULL + (std::uint64_t) (k + 1) * 40503ULL + (std::uint64_t) s * 9176ULL; };
        switch (motif)
        {
            case mUp: return up();
            case mDown: return A - up();
            case mUpDown: { const double x = P > 1 ? (double) i / P : 0.0; return (int) std::lround ((x <= 0.5 ? 2.0 * x : 2.0 - 2.0 * x) * A); }
            case mWaves: return (int) std::lround ((0.5 - 0.5 * std::cos (6.283185307179586 * (double) i / P)) * A);
            case mPedalUp: return (i & 1) ? 1 + (int) (((i - 1) / 2) % A) : 0;
            case mPedalDown: return (i & 1) ? A - (int) (((i - 1) / 2) % A) : 0;
            case mWalk:
            {
                // marche d'un degré à la fois, attirée vers le milieu de l'ambitus (sinon elle colle à la note de départ)
                int d = 0;
                for (long long s = 1; s <= i; ++s)
                {
                    const double pUp = 2 * d <= A ? 0.68 : 0.32;
                    d += hash01 (key (s)) < pUp ? 1 : -1;
                    d = std::clamp (d, 0, A);
                }
                return d;
            }
            case mRandom: return std::min (A, (int) (hash01 (key (i + 77)) * (A + 1)));
            // 29 nov. 2026 : paliers (chaque note deux fois), séquences de 3 notes qui avancent d'un cran, spirale
            // (deux pas en avant, un en arrière), pédale en haut (la note du haut reste, le bas monte), cascade (groupes
            // de 3 qui descendent, chaque groupe un cran plus haut), resserrement (le grave et l'aigu se rapprochent)
            case mStepsUp: return std::min (A, (int) (i / 2));
            case mStepsDown: return A - std::min (A, (int) (i / 2));
            case mSeqUp: return std::min (A, (int) (i / 3 + i % 3));
            case mSeqDown: return A - std::min (A, (int) (i / 3 + i % 3));
            case mCascade: return std::min (A, (int) (i / 3 + 2 - i % 3));
            case mSpiral: return std::min (A, (int) ((i & 1) ? i / 2 + 2 : i / 2));
            case mPedalTop: return (i & 1) ? (int) (((i - 1) / 2) % A) : A;
            case mConverge: return (i & 1) ? std::max (0, A - (int) (i / 2)) : std::min (A, (int) (i / 2));
            default: return 0;
        }
    }
    /** Le motif avance-t-il degré par degré (le pas l'agrandit) ? Les arpèges et motifs écrits sur l'accord gardent
        leurs intervalles. */
    inline bool motifScalable (int motif) noexcept
    {
        switch (motif)
        {
            case mOctave: case mArp135: case mArp1358: case mArp158: case mArp135853: case mArpDown: case mAnswer: case mGoa: case mTechno: case mAcid:
            case mRep5: case mRep8: case mHook1154: case mDesc5431: case mTurn1321: case mRise1235: case mSway: case mQuestion: case mPsyHook:
            case mTechnoHook: case mSong: case mFifths: case mCustomA: case mCustomB: return false;
            default: return true;
        }
    }
    /** Pas du motif (0 seconde, 1 tierce, 2 quarte, 3 quinte) : chaque cran vaut 1 à 4 degrés ; au-delà de deux octaves
        (ou sous une octave), la note est repliée d'une octave (le motif reste dans un registre jouable). */
    inline int stepScale (int motif, int d, int step, int n) noexcept
    {
        if (step <= 0 || ! motifScalable (motif)) return d;
        n = std::max (1, n);
        int v = d * (std::min (step, 3) + 1);
        while (v > 2 * n) v -= n;
        while (v < -n) v += n;
        return v;
    }

    //----------------------------------------------------------------------------------------------------------
    // Le générateur (commun au moteur et, recopié à l'identique, à l'interface : impression dans le pattern)

    /** Une orbite, lue dans les réglages. */
    struct Orb
    {
        int k = 0, hits = 0, value = 0;           // value : son (batterie) ou note (degré / demi-tons)
        double lq = 1.0, T = 2.7;                 // lq > 0 : au tempo (en noires) ; sinon cycle libre de T secondes
        double rot = 0.0, vel = 1.0, prob = 1.0;
        bool back = false, mel = false;
        int follow = flTranspose;                 // suit l'accord (30 nov. 2026 : Non, Transpose, Aimant temps forts / toutes)
        int grid = 0, acc = 0, var = 0, phrase = 4, motif = 0, amb = 4, mlen = 0;
        int step = 0, shift = 0;                  // v3 (synthés) : pas et décalage du motif
        int play = plNote, orn = onNone;          // v6 (synthés) : jeu (note, accord, accord court), ornement
        double ornp = 0.25, antic = 0.0;          // v6 : probabilité de l'ornement, de l'anticipation
        int fper = 0, fges = fgNone, when = whAll, fmot = 0; // v7 : fin de phrase (mesures, 0 : non ; geste), mesures jouées, motif de fin
    };
    /** Le contexte commun. */
    struct Ctx
    {
        double qps = 2.0, swingQ = 0.0, ppqNow = 0.0;
        int scale = 9, scaleSize = 5; bool scaleOnly = true;
        int prog = 0; double chordQ = 4.0, evol = 0.0, evolQ = 32.0; int seed = 1;
        int chordPat = -1;                         // 3 déc. 2026 : rythme irrégulier des accords (-1 : régulier)
        // 29 nov. 2026 : variation d'ensemble des batteries (phrase en mesures de 4 noires)
        int ensVar = 0, ensBars = 4; bool ensCentre = false; int ensFirst = 0;
        FillPads fp; // 30 nov. 2026 : sons du kit pour les fills et les variations « kick », « charleys »
        // 30 nov. 2026 : « Composition » des synthés (v6)
        int voice = voRoot; bool sev = false, bassInv = false; int form = fmFree, borrow = 0;
        double accF = 0.0; int accT = atBoth;
        int cmLen[2] { 8, 8 }; int cm[2][cmMax] {}; // v7 : Mon motif A et B
    };
    /** Un coup : t en noires (au tempo) ou en secondes (libre) depuis le départ ; gapSec : écart jusqu'au coup suivant.
        30 nov. 2026 (synthés) : len multiplie la durée (part de l'écart réglée par « Durée ») ; négative : note liée
        de |len| écarts (sans tenir compte de « Durée ») ; alt : altération en demi-tons (emprunt) ; kind : 0 note,
        1 ornement, 2 anticipation (écran) ; ci : rang dans l'accord joué (0 : la note du bas). */
    struct Hit { double t; float vel; int value; double gapSec; int j; float len = 1.0f; int alt = 0; int kind = 0; int ci = 0; };
    /** Rang de l'accord à l'instant q (en noires) : régulier, ou rythme irrégulier. */
    inline long long chordIndexAt (const Ctx& x, double q) noexcept
    {
        return x.chordPat >= 0 ? patStep (x.chordPat, q) : (long long) std::floor (q / std::max (0.5, x.chordQ) + 1.0e-9);
    }
    /** Durée d'une note d'orbite en secondes (gatePct : « Durée » en %), bornée. */
    inline double hitLenSec (double gapSec, float len, double gatePct) noexcept
    {
        return std::clamp (len < 0.0f ? gapSec * (double) -len : gapSec * gatePct / 100.0 * (double) len, 0.02, 8.0);
    }

    /** Décalage maximal des petits coups ajoutés après un coup (en noires) : pour regarder assez loin en arrière. */
    inline double extraLookQ (const Orb& o) noexcept
    {
        // 1er déc. 2026 : fin de phrase (petits coups après le dernier, roulements jusqu'à 2 temps)
        const double fin = o.fper > 0 && (o.fges > 0 || o.fmot > 0) ? 2.0 : 0.0;
        if (o.mel) return std::max (fin, 0.25); // 30 nov. 2026 : écho (3/16 après le coup)
        switch (o.motif) { case rRatchet2: return std::max (fin, 0.125); case rRatchet3: return std::max (fin, 2.0 / 12.0); case rFlam: return std::max (fin, 1.0 / 24.0);
                           case rEcho: return std::max (fin, 0.25); case rGallop: return std::max (fin, 0.75);
                           case rTriplet: return std::max (fin, 1.0 / 3.0); case rStutter: return std::max (fin, 0.375); default: return fin; }
    }
    /** Avance maximale des petits coups joués AVANT le coup (fantôme avant, drag), en noires : pour regarder assez loin
        en avant. */
    inline double extraAheadQ (const Orb& o) noexcept
    {
        const double fin = o.fper > 0 && (o.fges > 0 || o.fmot > 0) ? 0.5 : 0.0; // 1er déc. 2026 : coups de fin placés avant le dernier
        if (o.mel) return std::max (fin, 0.25); // 30 nov. 2026 : appoggiature et anticipation (une double avant le coup)
        switch (o.motif) { case rGhostBefore: return std::max (fin, 0.25); case rDrag: return std::max (fin, 1.0 / 6.0); default: return fin; }
    }

    /** Tous les coups du tour c (c ≥ 0) d'une orbite, dans l'ordre du motif ; emit (const Hit&). */
    template <typename Emit>
    void tourHits (const Orb& o, const Ctx& x, long long c, Emit&& emit) noexcept
    {
        if (c < 0 || o.hits <= 0) return;
        const bool tempo = o.lq > 0.0;
        const double L = tempo ? o.lq : std::max (0.1, o.T);
        const int N = std::max (1, o.phrase);
        const int tin = (int) (c % N);
        bool last = tin == N - 1;
        // 30 nov. 2026 : forme A A A′ A (synthés) : la variation joue sur la 3e mesure de chaque groupe de 4
        if (o.mel && x.form == fmAABA && o.lq > 0.0 && o.lq < 16.0 - 1.0e-9)
            last = ((long long) std::floor ((double) c * o.lq / 4.0 + 1.0e-9) % 4) == 2;
        const int v = o.var;
        if (last && (o.mel ? v == vBreath : v == dvBreath)) return;
        int h = std::clamp (o.hits, 0, 16);
        const int spq = tempo ? gridStepsPerQuarter (o.grid) : 0;
        const int S = spq > 0 ? std::max (1, (int) std::lround (o.lq * spq)) : 0;
        if (S > 0 && h > S) h = S;
        int mult = 1;
        if (! o.mel && (o.motif == rBuild || o.motif == rSlow))
        {
            const int lvl = std::min (3, (4 * tin) / N);
            mult = 1 << (o.motif == rBuild ? lvl : 3 - lvl);
        }
        if (last && (o.mel ? (v == vDense || v == vSoar) : (v == dvDense || v == dvFill))) mult *= 2;
        const int hc = std::min (h * mult, 128);
        int Sc = S * mult;
        if (Sc > 4096) Sc = 0;
        int rotSteps = S > 0 ? (int) std::lround (o.rot * S) : 0;
        double rotF = o.rot;
        if (last && (o.mel ? v == vShiftStep : v == dvShift)) { if (S > 0) ++rotSteps; else rotF += 0.5 / h; }
        const double gapSec = (L / hc) / (tempo ? x.qps : 1.0);
        const int n = std::max (1, x.scaleSize);
        // v7 : Mon motif A / B (longueur réglée en commun, ou celle de l'orbite)
        const int cw = o.motif == mCustomA ? 0 : o.motif == mCustomB ? 1 : -1;
        const int P = o.mel ? (cw >= 0 ? (o.mlen > 0 ? o.mlen : std::clamp (x.cmLen[cw], 1, cmMax)) : motifPeriod (o.motif, o.amb, o.mlen)) : 1;
        const double toQ = tempo ? 1.0 : x.qps; // une unité de temps en noires (libre : les secondes)
        // v7 : fin de phrase — le dernier coup d'une mesure est celui dont le suivant (positions du tour, sans tirage)
        // passe la barre ; un geste qui remplace la fin de la mesure (roulement…) enlève les coups qui y tombent
        const bool finOn = tempo && o.fper > 0 && o.fges > 0;
        const double finSpan = finOn ? finSpanQ (o.fges) : 0.0;
        const auto phaseOf = [&] (int j) -> double
        {
            double ph;
            if (Sc > 0)
            {
                const long long pos = ((long long) j * Sc + hc - 1) / hc; // euclidien : 3 sur 8 = 3-3-2
                ph = (double) ((pos + (long long) rotSteps * mult) % Sc) / Sc;
            }
            else { ph = (double) j / hc + rotF; ph -= std::floor (ph); }
            if (o.back) { ph = 1.0 - ph; if (ph >= 1.0) ph -= 1.0; }
            return ph;
        };
        double phs[128];
        int nph = 0;
        if (finOn)
            for (int j = 0; j < hc && nph < 128; ++j)
            {
                const double ph = phaseOf (j);
                int k2 = nph - 1;
                while (k2 >= 0 && phs[k2] > ph) { phs[k2 + 1] = phs[k2]; --k2; }
                phs[k2 + 1] = ph; ++nph;
            }
        const auto nextHitQ = [&] (double ph) -> double
        {
            for (int i = 0; i < nph; ++i) if (phs[i] > ph + 1.0e-9) return ((double) c + phs[i]) * L;
            return ((double) c + 1.0 + (nph > 0 ? phs[0] : 0.0)) * L;
        };
        // les mesures de fin de phrase dont la partie remplacée commence dans ce tour : fn (début, barre, mesure)
        const auto finWindows = [&] (auto&& fn)
        {
            if (! finOn || finSpan <= 0.0) return;
            const double t0 = (double) c * L, t1 = t0 + L;
            for (auto bar = std::max (0LL, (long long) std::floor (t0 / 4.0) - 1); bar <= (long long) std::floor (t1 / 4.0) + 1; ++bar)
            {
                if ((bar + 1) % o.fper != 0 || ! barPlays (o.when, bar)) continue;
                const double barEnd = 4.0 * (double) (bar + 1), start = barEnd - finSpan;
                if (start >= t0 - 1.0e-9 && start < t1 - 1.0e-9) fn (start, barEnd, bar);
            }
        };
        // 30 nov. 2026 (« Composition ») : les notes des synthés passent par un tampon (ornements, anticipations, notes
        // tenues : il faut connaître la note suivante), puis partent dans l'ordre du temps
        struct MelNote { double t, tq, gs; float vel, len; int j, m, kind, rc; int F[4]; bool skip; bool fin = false; double fe = 0.0; };
        constexpr int maxMel = 96; // au plus 32 coups (16 × 2 en « plus dense ») + 3 triolets de fin ; v7 : coups de fin de phrase
        MelNote buf[maxMel];
        int nb = 0, tripJ = -1;
        const double unitSec = tempo ? 1.0 / x.qps : 1.0;
        const double gapNomT = L / hc;
        // degré du motif (avec les variations du dernier tour et l'évolution), comme avant
        const auto melMo = [&] (long long jj, double q, int jIdx) -> int
        {
            const long long idx = c * h + jj + o.shift; // v3 : le motif démarre plus loin (canon entre orbites)
            long long i = idx % P;
            bool retro = last && v == vRetro, inv = last && v == vInvert;
            int add = 0;
            if (last && v == vTranspose) add += 2;
            if (last && v == vOctave) add += n;
            if (o.k > 0 && x.evol > 0.0)
            {
                const auto ph8 = (long long) std::floor (q / std::max (1.0, x.evolQ));
                const auto ek = (std::uint64_t) (x.seed + 3) * 1000003ULL + (std::uint64_t) ph8 * 7919ULL + (std::uint64_t) o.k * 104729ULL;
                if (ph8 >= 1 && hash01 (ek) < x.evol)
                    switch ((int) (hash01 (ek + 5555ULL) * 6.0))
                    {
                        case 0: add += 1; break;
                        case 1: add -= 1; break;
                        case 2: add += 2; break;
                        case 3: add += n; break;
                        case 4: retro = ! retro; break;
                        default: inv = ! inv; break;
                    }
            }
            if (retro) i = P - 1 - i;
            int mo;
            if (cw >= 0) { const int cv = x.cm[cw][(size_t) (((i % P) + P) % P)]; mo = cv == cmRest ? 0 : cv; } // v7 : Mon motif A / B
            else mo = stepScale (o.motif, motifDegree (o.motif, i, P, o.amb, n, x.seed, o.k), o.step, n);
            if (inv) mo = -mo;
            if (last && v == vAnswer && jIdx == hc - 1) mo = 4;
            if (last && v == vSoar) mo = std::min (jIdx, 2 * n);
            return mo + add;
        };
        // les degrés joués (1 note, ou les notes de l'accord) : accord en cours, voix, aimant, forme, emprunt
        const auto melNotes = [&] (MelNote& b, long long jj, double tq, int jIdx, double gapQnom, bool asChord = false)
        {
            const bool chordPlay = o.play != plNote || asChord;
            const double q = tempo ? tq : x.ppqNow;
            int mo = melMo (jj, q, jIdx);
            const bool form = o.k > 0 && tempo;
            const int barPos = (int) ((((long long) std::floor (tq / 4.0 + 1.0e-9)) % 4 + 4) % 4);
            if (form && x.form == fmMarchDown) mo -= barPos;
            if (form && x.form == fmMarchUp) mo += barPos;
            if (form && x.form == fmMarchThirds) mo -= 2 * barPos;
            const auto ci = x.chordPat >= 0 ? patStep (x.chordPat, q) : (long long) std::floor (q / std::max (0.5, x.chordQ));
            int r = 0;
            if (x.prog > 0 && x.prog < (int) progressions().size())
            {
                const auto& pr = progressions()[(size_t) x.prog];
                r = pr.deg[(size_t) (((ci % pr.n) + pr.n) % pr.n)];
            }
            const int m = x.sev ? 4 : 3;
            const int rEff = o.follow == flNone ? 0 : r;
            Voicing V = invVoicing (0, m, n, 0);
            if (o.follow != flNone || chordPlay)
            {
                // le centre garde la fondamentale, sauf avec « basse du renversement »
                int mode = o.k == 0 && ! x.bassInv ? (int) voRoot : x.voice;
                if (last && v == vInv1) mode = voInv1;
                if (last && v == vInv2) mode = voInv2;
                V = last && v == vInvUp ? invVoicing (jIdx % m, m, n, std::min (1, jIdx / m) * n) : chooseVoicing (mode, ci, rEff, m, n);
            }
            b.m = 1;
            if (chordPlay)
            {
                b.m = m;
                for (int i = 0; i < m; ++i) b.F[i] = rEff + mapVoicing (mo + chordOff (i, n), V, n);
            }
            else if (o.follow == flNone) b.F[0] = mo;
            else if (o.follow == flTranspose) b.F[0] = r + mapVoicing (mo, V, n);
            else
            {
                const bool strong = tempo ? std::abs (tq - std::round (tq)) < 1.0e-6 : jIdx == 0;
                b.F[0] = o.follow == flMagnetAll || strong ? snapToChord (mo, r, m, n) : mo;
            }
            // question / réponse : la dernière note de la 2e mesure sur la quinte, celle de la 4e sur la tonique
            if (form && x.form == fmQA && o.play == plNote && (barPos == 1 || barPos == 3)
                && (long long) std::floor ((tq + gapQnom) / 4.0 + 1.0e-9) > (long long) std::floor (tq / 4.0 + 1.0e-9))
            {
                const int base = x.scaleOnly ? o.value : 0;
                b.F[0] = snapToClass (base + b.F[0], barPos == 1 ? chordOff (2, n) : 0, n) - base;
            }
            // emprunt : un accord sur quelques-uns change de couleur pendant sa durée (gammes à 7 notes)
            b.rc = -1;
            if (x.borrow > 0 && x.prog > 0 && n == 7
                && hash01 ((std::uint64_t) (x.seed + 41) * 2654435761ULL + (std::uint64_t) (std::int64_t) ci * 40503ULL + 1234567ULL) < (x.borrow == 1 ? 0.2 : 0.45))
                b.rc = ((r % 7) + 7) % 7;
        };
        int finJ0 = -1; // v7 : premier coup remplacé par la fin de phrase (indice du motif)
        for (int j = 0; j < hc; ++j)
        {
            const double ph = phaseOf (j);
            if (! o.mel && last && v == dvFill && (j & 1) != 0 && ph < 0.5) continue;
            if (! o.mel && last && v == dvBreak && (tempo ? ph * L >= L - std::min (1.0, L) - 1.0e-9 : ph >= 0.75)) continue;
            const double tq = ((double) c + ph) * L; // avant le swing
            // v7 : mesures jouées (« Joue ») et fin de phrase (dernier coup de la mesure, ou fin de mesure remplacée)
            const auto barQ = tempo ? (long long) std::floor (tq / 4.0 + 1.0e-9) : 0LL;
            if (tempo && o.when != whAll && ! barPlays (o.when, barQ)) continue;
            bool finHit = false;
            double finEnd = 0.0;
            const bool finBar = tempo && o.fper > 0 && (barQ + 1) % o.fper == 0; // dernière mesure de la phrase
            const int fMot = finBar ? o.fmot : 0;                                // motif de fin de cette mesure
            if (finBar) finEnd = 4.0 * (double) (barQ + 1);
            if (finOn && finBar)
            {
                finEnd = 4.0 * (double) (barQ + 1);
                if (finSpan > 0.0 && tq >= finEnd - finSpan - 1.0e-9) { if (finJ0 < 0) finJ0 = j; continue; }
                finHit = nextHitQ (ph) >= finEnd - 1.0e-9;
                if (finHit && o.fges == fgDrop) continue;
            }
            // 29 nov. 2026 : variation d'ensemble (dernière mesure de la phrase, toutes les orbites au tempo)
            const bool ens = ! o.mel && tempo && (x.ensVar != evNone || x.ensFirst != efNone);
            const auto bar = ens ? (long long) std::floor (tq / 4.0 + 1.0e-9) : 0LL;
            const double inBar = ens ? tq - 4.0 * (double) bar : 0.0;
            const bool ensBar = ens && x.ensVar != evNone && bar % std::max (1, x.ensBars) == x.ensBars - 1;
            const bool ensLast = ensBar && (o.k > 0 || x.ensCentre);
            if (ensLast && inBar >= ensCut (x.ensVar) - 1.0e-9) continue;
            if (ensLast && x.ensVar == evOff && std::abs (inBar - std::round (inBar)) < 1.0e-6) continue;
            if (ensLast && x.ensVar == evGate && (((long long) std::floor (inBar * 4.0 + 1.0e-6)) & 1LL) != 0) continue;
            // 30 nov. 2026 : variations par famille de son (kick, charleys) : toutes les orbites, centre compris
            if (ensBar && o.value >= 0 && o.value < 32)
            {
                const bool isKick = ((x.fp.kickMask >> o.value) & 1u) != 0u, isHat = ((x.fp.hatMask >> o.value) & 1u) != 0u;
                if ((x.ensVar == evNoKick && isKick) || (x.ensVar == evKickOnly && ! isKick) || (x.ensVar == evHatsOnly && ! isHat)) continue;
            }
            // déplacements dans la dernière mesure : demi-temps, à l'envers, shuffle
            double tqe = tq;
            if (ensLast && x.ensVar == evHalf) tqe = 4.0 * (double) bar + inBar * 2.0;
            if (ensLast && x.ensVar == evReverse && inBar > 1.0e-9) tqe = 4.0 * (double) bar + 4.0 - inBar;
            double t = tqe;
            const bool shuf = ensLast && x.ensVar == evShuffle && std::abs (tqe * 4.0 - std::round (tqe * 4.0)) < 1.0e-6
                              && (((long long) std::round (tqe * 4.0)) & 1LL) != 0;
            if (shuf) t += 1.0 / 12.0;
            else if (tempo && x.swingQ > 0.0)
            {
                const auto s16 = t * 4.0, r16 = std::round (s16);
                if (std::abs (s16 - r16) < 1.0e-6 && ((long long) r16 & 1LL) != 0) t += x.swingQ;
            }
            if (finHit && o.fges == fgShift) t += tq + 0.25 < finEnd - 1.0e-9 ? 0.25 : -0.25; // v7 : décalé d'une double
            // probabilité : le même tour rejoue pareil ; 30 nov. 2026 (demande d'Henrico) : la graine change le tirage
            if (o.prob < 1.0 && hash01 ((std::uint64_t) (std::int64_t) c * 7919u + (std::uint64_t) (o.k * 131 + j) * 104729u + 17u
                                        + (std::uint64_t) (std::int64_t) x.seed * 2654435761ULL) >= o.prob) continue;
            // accents
            const double prog = ((double) tin + ph) / N;
            double a = 1.0;
            switch (o.acc)
            {
                case aFirst: a = j == 0 ? 1.0 : 0.65; break;
                case aStrong: a = tempo ? (std::abs (tq - std::round (tq)) < 1.0e-6 ? 1.0 : 0.65) : (j == 0 ? 1.0 : 0.65); break;
                case aOff: { const auto f = tq - std::floor (tq); a = tempo && std::abs (f - 0.5) < 1.0e-6 ? 1.0 : 0.65; break; }
                case aCresc: a = 0.35 + 0.65 * prog; break;
                case aDecresc: a = 1.0 - 0.65 * prog; break;
                case aRandom: a = 0.5 + 0.5 * hash01 ((std::uint64_t) (x.seed + 7) * 2246822519ULL + (std::uint64_t) (o.k + 1) * 3266489917ULL + (std::uint64_t) (tin * 131 + j) * 668265263ULL); break;
                case aPsy: { static constexpr double ap[] { 1.0, 0.4, 0.7, 0.4 }; a = ap[j & 3]; break; }
                default:
                    if (o.acc >= aShaker)
                        a = styleAccent (o.acc, tempo, tq, j, (std::uint64_t) (x.seed + 29) * 2246822519ULL + (std::uint64_t) (std::int64_t) c * 3266489917ULL
                                                                 + (std::uint64_t) (o.k * 64 + j) * 668265263ULL);
                    break;
            }
            if (! o.mel && o.motif == rBuild) a *= 0.35 + 0.65 * prog;
            if (! o.mel && o.motif == rSlow) a *= 1.0 - 0.65 * prog;
            if (ensLast && x.ensVar == evCresc) a *= 0.35 + 0.65 * (inBar / 4.0);
            // premier temps de la phrase d'ensemble : accent (tout ce qui frappe sur le 1)
            const bool ensOne = ens && (x.ensFirst == efAccent || x.ensFirst == efBoth) && inBar < 1.0e-6 && bar % std::max (1, x.ensBars) == 0;
            double velD = ensOne ? std::max (o.vel * a * 1.3 + 0.1, 0.9) : o.vel * a;
            float lenMul = 1.0f;
            // 30 nov. 2026 : force des accents (synthés) : l'écart s'élargit, les accents montent à pleine vélocité ;
            // sur la durée : note accentuée longue, note faible courte (s'entend même sur un synthé sans vélocité)
            if (o.mel && x.accF > 0.0 && o.acc != aNone)
            {
                const double a2 = std::clamp (1.0 - (1.0 - a) * (1.0 + 0.5 * x.accF), 0.12, 1.0);
                if (x.accT != atDur)
                {
                    double vv = o.vel * a2;
                    vv += (1.0 - vv) * std::min (1.0, 2.0 * x.accF) * std::clamp ((a2 - 0.85) / 0.15, 0.0, 1.0);
                    velD = vv;
                }
                if (x.accT != atVel) lenMul = (float) (1.0 + x.accF * (a2 - 0.6) * 1.25);
            }
            if (finHit && o.fges == fgAccent) { velD = 1.0; lenMul = std::max (lenMul, 1.25f); } // v7 : accent final
            const auto vel = (float) std::clamp (velD, 0.02, 1.0);
            if (o.mel)
            {
                // v7 : Mon motif A / B — un « — » est un silence
                if (cw >= 0 && x.cm[cw][(size_t) ((((c * h + j + o.shift) % P) + P) % P)] == cmRest) continue;
                if (last && v == vRit && (j & 1) != 0) continue; // ralenti : un coup sur deux, les autres liés
                if (last && v == vTrip && (tempo ? ph * L >= L - std::min (1.0, L) - 1.0e-9 : ph >= 0.75)) { if (tripJ < 0) tripJ = j; continue; }
                if (nb >= maxMel) continue;
                auto& b = buf[nb++];
                b.t = t; b.tq = tq; b.gs = gapSec; b.vel = vel; b.j = j; b.kind = 0; b.skip = false;
                b.len = last && v == vLegato ? -1.02f : last && v == vRit ? -1.95f : lenMul;
                b.fin = finHit; b.fe = finEnd;
                melNotes (b, j, tq, j, tempo ? gapNomT : 0.0);
                continue;
            }
            const int value = o.value;
            const int rmo = fMot > 0 ? finMotifRhythm (fMot) : o.motif; // v7 : motif de fin sur la dernière mesure
            const bool flam = ! o.mel && rmo == rFlam; // le premier coup est l'appoggiature, le second le vrai coup
            emit (Hit { t, flam ? (float) std::max (0.02, vel * 0.55) : vel, value, gapSec, j });
            {
                // petits coups ajoutés après le coup (en noires, ramenés à l'unité de temps)
                const auto sub = [&] (double offQ, double g) { emit (Hit { t + offQ / toQ, (float) std::clamp (vel * g, 0.02, 1.0), value, gapSec, j }); };
                if (fMot == fmDense && L / hc >= 0.25 - 1.0e-9 && tq + 0.5 * L / hc < finEnd - 1.0e-9) sub (0.5 * L / hc, 0.7); // v7 : doublé
                switch (rmo)
                {
                    case rRatchet2: sub (0.125, 0.7); break;
                    case rRatchet3: sub (1.0 / 12.0, 0.65); sub (2.0 / 12.0, 0.8); break;
                    case rFlam: sub (1.0 / 24.0, 1.0); break;
                    case rEcho: sub (0.25, 0.35); break;
                    case rGallop: sub (0.5, 0.7); sub (0.75, 0.85); break;
                    // 29 nov. 2026 : une double douce juste avant ; deux petits coups serrés avant (triolets de triples) ;
                    // deux triolets de doubles après (le coup devient un triolet) ; le coup répété en triples croches
                    case rGhostBefore: sub (-0.25, 0.35); break;
                    case rDrag: sub (-1.0 / 6.0, 0.45); sub (-1.0 / 12.0, 0.6); break;
                    case rTriplet: sub (1.0 / 6.0, 0.6); sub (2.0 / 6.0, 0.75); break;
                    case rStutter: sub (0.125, 0.75); sub (0.25, 0.6); sub (0.375, 0.45); break;
                    default: break;
                }
                // variation d'ensemble : plus dense (un coup au milieu de chaque écart), fill de la deuxième moitié de
                // la mesure (doubles ou triolets jusqu'au coup suivant, en crescendo)
                if (ensLast)
                {
                    const double gapQ = L / hc;
                    if (x.ensVar == evDense && gapQ >= 0.25 - 1.0e-9 && inBar + gapQ * 0.5 < 4.0 - 1.0e-9) sub (gapQ * 0.5, 0.7);
                    if ((x.ensVar == evFill || x.ensVar == evFillTri) && inBar >= 2.0 - 1.0e-9)
                    {
                        const double g = x.ensVar == evFill ? 0.25 : 1.0 / 6.0;
                        for (int e = 1; e < 24 && e * g < gapQ - 1.0e-9 && inBar + e * g < 4.0 - 1.0e-9; ++e)
                            sub (e * g, 0.55 + 0.45 * std::clamp ((inBar + e * g - 2.0) / 2.0, 0.0, 1.0));
                    }
                    // 30 nov. 2026 : stutter (le 1er temps rejoué sur les temps 2, 3 et 4)
                    if (x.ensVar == evStutter)
                        for (int r = 1; r <= 3; ++r) sub ((double) r, 0.75 + 0.08 * r);
                    // stutter accéléré : la 1re croche deux fois (temps 2), la 1re double quatre fois (temps 3), la
                    // 1re triple croche huit fois (temps 4), en crescendo
                    if (x.ensVar == evStutterAcc)
                    {
                        if (inBar < 0.5 - 1.0e-9) for (int r = 0; r < 2; ++r) sub (1.0 + 0.5 * r, 0.6 + 0.05 * r);
                        if (inBar < 0.25 - 1.0e-9) for (int r = 0; r < 4; ++r) sub (2.0 + 0.25 * r, 0.7 + 0.04 * r);
                        if (inBar < 0.125 - 1.0e-9) for (int r = 0; r < 8; ++r) sub (3.0 + 0.125 * r, 0.82 + 0.025 * r);
                    }
                    // ratchets : chaque coup doublé une triple croche plus tard
                    if (x.ensVar == evRatchet && inBar + 0.125 < 4.0 - 1.0e-9) sub (0.125, 0.7);
                }
                // v7 : fin de phrase sur le dernier coup (après lui s'il y a la place avant la barre, sinon avant lui)
                if (finHit)
                {
                    const double room = finEnd - tq;
                    switch (o.fges)
                    {
                        case fgDouble: if (room > 0.25 + 1.0e-9) sub (0.25, 0.85); else sub (-0.25, 0.85); break;
                        case fgTriplet:
                            if (room > 1.0 / 3.0 + 1.0e-9) { sub (1.0 / 6.0, 0.75); sub (2.0 / 6.0, 0.9); }
                            else { sub (-2.0 / 6.0, 0.7); sub (-1.0 / 6.0, 0.85); }
                            break;
                        case fgRatchet:
                            if (room > 0.375 + 1.0e-9) { sub (0.125, 0.7); sub (0.25, 0.8); sub (0.375, 0.9); }
                            else { sub (-0.375, 0.65); sub (-0.25, 0.75); sub (-0.125, 0.85); }
                            break;
                        case fgPickup: sub (-0.25, 0.45); break;
                        default: break;
                    }
                }
            }
        }
        if (o.mel)
        {
            // v7 : fin de phrase des synthés — motif de fin (la note répétée sur la dernière mesure), geste sur la dernière
            // note, fin de mesure remplacée (roulement, montée, descente)
            const auto finCopy = [&] (const MelNote& src, double offQ, double g)
            {
                if (nb >= maxMel) return;
                auto& d = buf[nb++];
                d = src;
                d.t = src.t + offQ / toQ; d.tq = src.tq + offQ; d.vel = (float) std::clamp (src.vel * g, 0.02, 1.0);
                d.len = 1.0f; d.fin = false; d.kind = 0;
            };
            // les degrés visés : la note juste sous (ou sur) la fondamentale de l'accord qui commence à la barre
            const auto nextRoot = [&] (double barEnd) -> int
            {
                if (x.prog <= 0 || x.prog >= (int) progressions().size()) return 0;
                const auto& pr = progressions()[(size_t) x.prog];
                const auto ci = chordIndexAt (x, barEnd);
                return pr.deg[(size_t) (((ci % pr.n) + pr.n) % pr.n)];
            };
            const auto near = [n] (int d, int ref) { while (d - ref > n / 2) d -= n; while (ref - d > n / 2) d += n; return d; };
            const int nb0 = nb;
            for (int i = 0; i < nb0; ++i)
            {
                auto& b = buf[i];
                if (b.skip) continue;
                const auto bar = (long long) std::floor (b.tq / 4.0 + 1.0e-9);
                const bool finBar = tempo && o.fper > 0 && (bar + 1) % o.fper == 0;
                // motif de fin : sur toutes les notes de la dernière mesure
                if (finBar && o.fmot > 0)
                {
                    const double be = 4.0 * (double) (bar + 1), gq = b.gs * x.qps;
                    if (o.fmot == fmDense) { if (gq >= 0.25 - 1.0e-9 && b.tq + 0.5 * gq < be - 1.0e-9) finCopy (b, 0.5 * gq, 0.7); }
                    else
                        switch (finMotifRhythm (o.fmot))
                        {
                            case rRatchet2: finCopy (b, 0.125, 0.7); break;
                            case rRatchet3: finCopy (b, 1.0 / 12.0, 0.65); finCopy (b, 2.0 / 12.0, 0.8); break;
                            case rFlam: finCopy (b, -1.0 / 24.0, 0.55); break;
                            case rEcho: finCopy (b, 0.25, 0.35); break;
                            case rGallop: finCopy (b, 0.5, 0.7); finCopy (b, 0.75, 0.85); break;
                            case rGhostBefore: finCopy (b, -0.25, 0.35); break;
                            case rDrag: finCopy (b, -1.0 / 6.0, 0.45); finCopy (b, -1.0 / 12.0, 0.6); break;
                            case rTriplet: finCopy (b, 1.0 / 6.0, 0.6); finCopy (b, 2.0 / 6.0, 0.75); break;
                            case rStutter: finCopy (b, 0.125, 0.75); finCopy (b, 0.25, 0.6); finCopy (b, 0.375, 0.45); break;
                            default: break;
                        }
                }
                if (! b.fin) continue;
                // geste sur la dernière note de la mesure
                const double room = b.fe - b.tq;
                const int base = x.scaleOnly ? o.value : 0;
                switch (o.fges)
                {
                    case fgDouble: finCopy (b, room > 0.25 + 1.0e-9 ? 0.25 : -0.25, 0.85); break;
                    case fgTriplet:
                        if (room > 1.0 / 3.0 + 1.0e-9) { finCopy (b, 1.0 / 6.0, 0.75); finCopy (b, 2.0 / 6.0, 0.9); }
                        else { finCopy (b, -2.0 / 6.0, 0.7); finCopy (b, -1.0 / 6.0, 0.85); }
                        break;
                    case fgRatchet:
                        if (room > 0.375 + 1.0e-9) { finCopy (b, 0.125, 0.7); finCopy (b, 0.25, 0.8); finCopy (b, 0.375, 0.9); }
                        else { finCopy (b, -0.375, 0.65); finCopy (b, -0.25, 0.75); finCopy (b, -0.125, 0.85); }
                        break;
                    case fgPickup: finCopy (b, -0.25, 0.45); break;
                    case fgOctave: for (int ci = 0; ci < b.m; ++ci) b.F[ci] += n; break;
                    case fgTonic: case fgFifth:
                        if (b.m == 1) b.F[0] = snapToClass (base + b.F[0], o.fges == fgTonic ? 0 : chordOff (2, n), n) - base;
                        break;
                    case fgChord:
                    {
                        // l'accord du moment (progression), placé sous la note : le haut de l'accord près d'elle
                        int r = 0;
                        if (x.prog > 0 && x.prog < (int) progressions().size())
                        {
                            const auto& pr = progressions()[(size_t) x.prog];
                            const auto ci = chordIndexAt (x, b.tq);
                            r = pr.deg[(size_t) (((ci % pr.n) + pr.n) % pr.n)];
                        }
                        const int m = x.sev ? 4 : 3, top = near (r + chordOff (m - 1, n), b.F[0]), sh = top - (r + chordOff (m - 1, n));
                        b.m = m;
                        for (int ci = 0; ci < m; ++ci) b.F[ci] = r + chordOff (ci, n) + sh;
                        break;
                    }
                    case fgHold: b.len = (float) -std::max (0.05, (b.fe - b.tq) * 0.98 / std::max (1.0e-6, b.gs * x.qps)); break;
                    case fgApproach:
                    {
                        // une note sous la fondamentale de l'accord suivant (au-dessus si c'est déjà la dernière note), la
                        // double avant la barre, à la hauteur de la première note de la mesure suivante
                        MelNote nx = b;
                        const long long jn = ((long long) std::floor (b.fe / L + 1.0e-9) - c) * h;
                        melNotes (nx, jn, b.fe, (int) jn, 0.25);
                        int target = near (nextRoot (b.fe) - 1, nx.F[0]);
                        if (target == b.F[0]) target = near (nextRoot (b.fe) + 1, nx.F[0]);
                        if (std::abs (b.tq - (b.fe - 0.25)) < 1.0e-6) { b.m = 1; b.F[0] = target; }
                        else if (room > 0.25 + 1.0e-9 && nb < maxMel)
                        {
                            auto& d = buf[nb++];
                            d = b; d.m = 1; d.F[0] = target; d.t = b.t + (b.fe - 0.25 - b.tq) / toQ; d.tq = b.fe - 0.25;
                            d.vel = (float) std::clamp (b.vel * 0.85, 0.02, 1.0); d.gs = 0.25 / x.qps; d.len = 1.0f; d.fin = false; d.kind = 0;
                        }
                        break;
                    }
                    default: break;
                }
            }
            // fin de mesure remplacée : roulement (la note répétée), montée ou descente vers l'accord suivant
            finWindows ([&] (double start, double barEnd, long long)
            {
                if (o.fges == fgCutBeat) return;
                MelNote ref {};
                ref.t = start; ref.tq = start; ref.gs = 0.25 / x.qps; ref.vel = (float) o.vel; ref.len = 1.0f; ref.kind = 0; ref.skip = false; ref.rc = -1;
                const long long j0 = finJ0 >= 0 ? finJ0 : hc;
                ref.j = (int) j0;
                melNotes (ref, j0, start, (int) j0, 0.25);
                // la note jouée juste avant : le roulement la répète, la montée et la descente partent d'elle
                for (int i = 0, best = -1; i < nb0; ++i)
                    if (! buf[i].skip && buf[i].tq < start - 1.0e-9 && buf[i].tq > start - 4.0 - 1.0e-9 && (best < 0 || buf[i].tq > buf[best].tq))
                    {
                        best = i;
                        ref.m = buf[i].m; for (int ci = 0; ci < 4; ++ci) ref.F[ci] = buf[i].F[ci];
                        ref.rc = buf[i].rc;
                    }
                // roulement : 4 doubles ; en triolets : 6 ; qui accélère : 2 croches puis 4 doubles ; montée, descente : 4 doubles
                const int total = o.fges == fgRollTri || o.fges == fgRollAcc ? 6 : 4;
                // montée : la dernière note juste sous la fondamentale de l'accord suivant, à la hauteur de la première note
                // de la mesure suivante (on y arrive par le degré voisin) ; descente : juste au-dessus
                int target = 0;
                if (o.fges == fgRise || o.fges == fgFall)
                {
                    MelNote nx = ref;
                    const long long jn = ((long long) std::floor (barEnd / L + 1.0e-9) - c) * h;
                    melNotes (nx, jn, barEnd, (int) jn, 0.25);
                    target = near (nextRoot (barEnd) + (o.fges == fgRise ? -1 : 1), nx.F[0]);
                }
                for (int e = 0; e < total && nb < maxMel; ++e)
                {
                    const double off = o.fges == fgRollAcc ? (e < 2 ? 0.5 * e : 1.0 + 0.25 * (e - 2)) : (o.fges == fgRollTri ? e / 6.0 : 0.25 * e);
                    const double st = o.fges == fgRollAcc ? (e < 2 ? 0.5 : 0.25) : (o.fges == fgRollTri ? 1.0 / 6.0 : 0.25);
                    auto& d = buf[nb++];
                    d = ref;
                    d.t = start + off; d.tq = start + off; d.gs = st / x.qps; d.len = 1.0f; d.j = (int) (j0 + e);
                    d.vel = (float) std::clamp (o.vel * (0.55 + 0.45 * e / std::max (1, total - 1)), 0.02, 1.0);
                    if (o.fges == fgRise || o.fges == fgFall)
                    {
                        const int dd = o.fges == fgRise ? target - (total - 1 - e) : target + (total - 1 - e);
                        d.m = 1; d.F[0] = dd;
                    }
                }
            });
            // triolets de fin : le dernier temps du tour (le dernier quart en cycle libre) remplacé par 3 triolets qui
            // continuent le motif, en crescendo
            if (last && v == vTrip)
            {
                const double span = tempo ? std::min (1.0, L) : 0.25 * L;
                const long long j0 = tripJ >= 0 ? tripJ : hc;
                for (int e = 0; e < 3 && nb < maxMel; ++e)
                {
                    auto& b = buf[nb++];
                    b.t = (double) c * L + L - span + e * span / 3.0;
                    b.tq = b.t;
                    b.gs = span / 3.0 * unitSec;
                    b.vel = (float) std::clamp (o.vel * (0.75 + 0.125 * e), 0.02, 1.0);
                    b.len = 1.0f; b.j = (int) (j0 + e); b.kind = 0; b.skip = false;
                    melNotes (b, j0 + e, b.t, (int) (j0 + e), tempo ? span / 3.0 : 0.0);
                }
            }
            // dans l'ordre du temps (rotation, sens arrière, grilles euclidiennes : l'ordre des coups n'est pas celui du temps)
            for (int i = 1; i < nb; ++i) // tri par insertion (stable, sans allocation : fil audio)
            {
                const auto cur = buf[i];
                int k2 = i - 1;
                while (k2 >= 0 && cur.t < buf[k2].t) { buf[k2 + 1] = buf[k2]; --k2; }
                buf[k2 + 1] = cur;
            }
            // anticipation : un coup sur un temps arrive une double croche avant (s'il y a la place)
            if (tempo)
                for (int i = 0; i < nb; ++i)
                {
                    auto& b = buf[i];
                    if (std::abs (b.tq - std::round (b.tq)) >= 1.0e-6) continue;
                    const bool want = (last && v == vAntic)
                                      || (o.antic > 0.0 && hash01 ((std::uint64_t) (x.seed + 53) * 2654435761ULL + (std::uint64_t) c * 40503ULL
                                                                   + (std::uint64_t) (o.k * 131 + b.j) * 9176ULL) < o.antic);
                    // la place : depuis la note d'avant (la première du tour : l'écart régulier des coups)
                    if (want && (i > 0 ? buf[i - 1].t : b.t - gapNomT) < b.t - 0.25 - 1.0e-9) { b.t -= 0.25; b.kind = 2; }
                }
            const auto put = [&] (const MelNote& b, double tt, float vv, int Fv, double gs, float lm, int kind, int ci)
            {
                const int ad = x.scaleOnly ? o.value + Fv : Fv; // degré absolu (classe de l'emprunt)
                const int value = x.scaleOnly ? o.value + Fv : o.value + degreeSemis (x.scale, Fv);
                const int alt = b.rc >= 0 ? borrowAlt (x.scale, b.rc, ((ad % n) + n) % n) : 0;
                emit (Hit { tt, vv, value, gs, b.j, lm, alt, kind, ci });
            };
            for (int i = 0; i < nb; ++i)
            {
                auto& b = buf[i];
                if (b.skip) continue;
                const bool hasNext = i + 1 < nb;
                const double gapT = hasNext ? buf[i + 1].t - b.t : gapNomT;
                const double gapQ = gapT * toQ;
                // ornement : variation du dernier tour (sur toutes les notes), ou tirage (graine, tour, coup)
                int orn = onNone;
                if (last && v == vEcho) orn = onEcho;
                else if (last && v == vAppog) orn = onAppog;
                else if (last && v == vBrod) orn = onBrod;
                else if (o.orn > onNone && o.ornp > 0.0)
                {
                    const auto key = (std::uint64_t) (x.seed + 31) * 2246822519ULL + (std::uint64_t) c * 3266489917ULL + (std::uint64_t) (o.k * 131 + b.j) * 668265263ULL;
                    if (hash01 (key) < o.ornp) orn = o.orn == onRandom ? 1 + std::min (4, (int) (hash01 (key + 77ULL) * 5.0)) : o.orn;
                }
                if (b.m > 1 && orn != onHold && orn != onEcho) orn = onNone; // accords : note tenue et écho seulement
                float len = o.play == plStab ? b.len * 0.35f : b.len;
                const auto main = [&] { for (int ci = 0; ci < b.m; ++ci) put (b, b.t, b.vel, b.F[ci], b.gs, len, b.kind, ci); };
                switch (orn)
                {
                    case onPass:
                        // note de passage : au milieu de l'écart, entre deux notes à 2 degrés ou plus
                        if (hasNext && buf[i + 1].m == 1 && std::abs (buf[i + 1].F[0] - b.F[0]) >= 2)
                        {
                            len *= 0.5f;
                            main();
                            put (b, b.t + gapT * 0.5, (float) std::max (0.02, b.vel * 0.6), b.F[0] + (buf[i + 1].F[0] - b.F[0]) / 2, gapT * 0.5 * unitSec, 1.0f, 1, 0);
                        }
                        else main();
                        break;
                    case onAppog:
                        // appoggiature : la note voisine au-dessus une double avant (une triple si l'écart est court)
                        if (gapQ >= 0.25 - 1.0e-9)
                        {
                            const double off = gapQ >= 0.5 - 1.0e-9 ? 0.25 : 0.125;
                            put (b, b.t - off / toQ, (float) std::max (0.02, b.vel * 0.6), b.F[0] + 1, off / x.qps, 1.0f, 1, 0);
                        }
                        main();
                        break;
                    case onBrod:
                        // broderie : note, voisine, note dans l'écart (en triolet)
                        if (gapQ >= 0.375 - 1.0e-9)
                        {
                            len *= 0.34f;
                            main();
                            put (b, b.t + gapT / 3.0, (float) std::max (0.02, b.vel * 0.6), b.F[0] + 1, gapT / 3.0 * unitSec, 1.0f, 1, 0);
                            put (b, b.t + 2.0 * gapT / 3.0, (float) std::max (0.02, b.vel * 0.7), b.F[0], gapT / 3.0 * unitSec, 1.0f, 1, 0);
                        }
                        else main();
                        break;
                    case onHold:
                        // note tenue : elle couvre la suivante, qui ne joue pas
                        if (hasNext)
                        {
                            const double end = i + 2 < nb ? buf[i + 2].t : buf[i + 1].t + gapNomT;
                            len = (float) -((end - b.t) * 0.95 * unitSec / std::max (1.0e-6, b.gs));
                            buf[i + 1].skip = true;
                        }
                        main();
                        break;
                    case onEcho:
                        main();
                        for (int ci = 0; ci < b.m; ++ci) put (b, b.t + 0.1875 / toQ, (float) std::max (0.02, b.vel * 0.4), b.F[ci], 0.1875 / x.qps, 1.0f, 1, ci);
                        break;
                    default: main(); break;
                }
            }
            return;
        }
        // roulement final : le dernier temps de la phrase en doubles croches, en crescendo
        if (! o.mel && last && v == dvRoll && tempo && L >= 1.0)
            for (int e = 4; e >= 1; --e)
                emit (Hit { ((double) c + 1.0) * L - e * 0.25, (float) std::clamp (o.vel * (1.0 - 0.12 * e), 0.02, 1.0), o.value, 0.25 / x.qps, 100 + e });
        // v7 : roulements de fin de phrase (doubles, triolets, ou croches puis doubles), en crescendo
        if (! o.mel && (o.fges == fgRoll || o.fges == fgRollTri || o.fges == fgRollAcc))
            finWindows ([&] (double start, double, long long)
            {
                const int total = o.fges == fgRoll ? 4 : 6;
                for (int e = 0; e < total; ++e)
                {
                    const double off = o.fges == fgRollAcc ? (e < 2 ? 0.5 * e : 1.0 + 0.25 * (e - 2)) : (o.fges == fgRollTri ? e / 6.0 : 0.25 * e);
                    const double st = o.fges == fgRollAcc ? (e < 2 ? 0.5 : 0.25) : (o.fges == fgRollTri ? 1.0 / 6.0 : 0.25);
                    emit (Hit { start + off, (float) std::clamp (o.vel * (0.55 + 0.45 * e / (total - 1)), 0.02, 1.0), o.value, st / x.qps, 120 + e });
                }
            });
    }

    /** 29 nov. 2026 : coups propres à la variation d'ensemble des batteries, dans [q0, q1[ (en noires, avant le swing) :
        le roulement final (le dernier temps de la phrase en doubles, en crescendo) et le son du premier temps.
        emit (const Hit&) ; Hit::j = 200 (roulement) ou 201 (premier temps). */
    template <typename Emit>
    void ensembleHits (const Ctx& x, int rollPad, int firstPad, double q0, double q1, Emit&& emit) noexcept
    {
        const int B = std::max (1, x.ensBars);
        const double P = 4.0 * B;
        const auto p0 = (long long) std::floor (q0 / P) - 1, p1 = (long long) std::floor (q1 / P) + 1;
        const int sn = rollPad, kk = x.fp.kick, lo = x.fp.low >= 0 ? x.fp.low : rollPad, mi = x.fp.mid >= 0 ? x.fp.mid : rollPad,
                  hi = x.fp.high >= 0 ? x.fp.high : rollPad;
        // un coup, s'il tombe dans la fenêtre
        const auto put = [&] (double t, double vel, int pad, double stepQ)
        {
            if (t >= q0 - 1.0e-12 && t < q1 - 1.0e-12) emit (Hit { t, (float) std::clamp (vel, 0.02, 1.0), pad, stepQ / x.qps, 200 });
        };
        // un roulement de t0 à t1 (pas de step noires), vélocité de v0 à v1
        const auto roll = [&] (double t0, double t1, double step, double v0, double v1, int pad)
        {
            const int n = std::max (1, (int) std::lround ((t1 - t0) / step));
            for (int e = 0; e < n; ++e) put (t0 + e * step, v0 + (v1 - v0) * e / std::max (1, n - 1), pad, step);
        };
        // une suite de sons, un par pas (vélocité de v0 à v1)
        const auto seq = [&] (double t0, double step, std::initializer_list<int> pads, double v0, double v1)
        {
            const int n = (int) pads.size();
            int e = 0;
            for (int pd : pads) { put (t0 + e * step, v0 + (v1 - v0) * e / std::max (1, n - 1), pd, step); ++e; }
        };
        for (auto ph = std::max (0LL, p0); ph <= p1; ++ph)
        {
            const double start = (double) ph * P, end = start + P;
            if ((x.ensFirst == efPad || x.ensFirst == efBoth) && start >= q0 - 1.0e-12 && start < q1 - 1.0e-12)
                emit (Hit { start, 1.0f, firstPad, 0.5 / x.qps, 201 });
            switch (x.ensVar)
            {
                case evRoll:
                    for (int e = 0; e < 4; ++e)
                    {
                        const double t = start + P - 1.0 + e * 0.25;
                        if (t >= q0 - 1.0e-12 && t < q1 - 1.0e-12) emit (Hit { t, (float) (0.5 + 0.15 * e), rollPad, 0.25 / x.qps, 200 });
                    }
                    break;
                case evBrRoll1: roll (end - 1.0, end, 0.125, 0.45, 1.0, sn); break;
                case evBrRoll2: roll (end - 2.0, end - 1.0, 0.25, 0.45, 0.7, sn); roll (end - 1.0, end, 0.125, 0.72, 1.0, sn); break;
                case evBrTri: case evRollTri: roll (end - 2.0, end, 1.0 / 6.0, 0.42, 1.0, sn); break;
                case evBrToms: seq (end - 2.0, 0.25, { sn, sn, hi, hi, mi, mi, lo, lo }, 0.6, 1.0); break;
                case evBrKick: roll (end - 2.0, end - 1.0, 0.5, 0.7, 0.8, kk); roll (end - 1.0, end, 0.25, 0.82, 1.0, kk); break;
                case evRoll2: roll (end - 2.0, end, 0.25, 0.4, 1.0, sn); break;
                case evRollAccel:
                    roll (end - 4.0, end - 3.0, 0.5, 0.35, 0.45, sn); roll (end - 3.0, end - 2.0, 1.0 / 3.0, 0.5, 0.6, sn);
                    roll (end - 2.0, end - 1.0, 0.25, 0.62, 0.8, sn); roll (end - 1.0, end, 0.125, 0.82, 1.0, sn);
                    break;
                case evRollBar: roll (end - 4.0, end, 0.25, 0.3, 1.0, sn); break;
                case evBuild: case evBuild2:
                {
                    // noires, croches, doubles, triples croches : un quart de la montée chacun, en crescendo
                    const double s0 = x.ensVar == evBuild ? start : std::max (start, end - 8.0), seg = (end - s0) / 4.0;
                    static constexpr double steps[] { 1.0, 0.5, 0.25, 0.125 };
                    for (int g = 0; g < 4; ++g)
                    {
                        const double a = s0 + g * seg, st = std::min (steps[g], seg);
                        const int n = std::max (1, (int) std::lround (seg / st));
                        for (int e = 0; e < n; ++e)
                        {
                            const double t = a + e * st;
                            put (t, 0.3 + 0.7 * (t - s0) / (end - s0), sn, st);
                        }
                    }
                    break;
                }
                case evPoly3: for (int e = 0; e < 6; ++e) put (end - 4.0 + e * 0.75, 0.5 + 0.1 * e, sn, 0.75); break;
                case evTomsDown: seq (end - 1.0, 0.25, { hi, hi, mi, lo }, 0.7, 1.0); break;
                case evTomsUp: seq (end - 2.0, 0.25, { lo, lo, mi, mi, hi, hi, sn, sn }, 0.55, 1.0); break;
                case evTomsTri: seq (end - 2.0, 1.0 / 6.0, { hi, hi, hi, hi, mi, mi, mi, mi, lo, lo, lo, lo }, 0.55, 1.0); break;
                case evRockFill: seq (end - 2.0, 0.25, { sn, sn, sn, sn, hi, mi, lo, lo }, 0.55, 1.0); break;
                case evKickRoll: roll (end - 1.0, end, 0.25, 0.7, 1.0, kk); break;
                case evKickRollBar:
                    roll (end - 4.0, end - 2.0, 0.5, 0.6, 0.75, kk); roll (end - 2.0, end - 1.0, 0.25, 0.78, 0.88, kk);
                    roll (end - 1.0, end, 0.125, 0.9, 1.0, kk);
                    break;
                default: break;
            }
        }
    }

    //----------------------------------------------------------------------------------------------------------
    // v8 (2 déc. 2026, soir, décidé avec Henrico) : le CERCLE — la fondamentale et ses sept écarts.
    // Une note se tient par rapport à une autre : au centre la fondamentale (l'orbite 0, avec son rythme d'orbite
    // rythmique), autour un anneau par écart — 2de, 3ce, 4te, 5te, 6te, 7e, octave (les orbites 1 à 7). Chaque
    // note a sa vie : une ligne de 8 cases (une par cycle, une mesure par défaut) qui vaut « · » (se tait), A (joue
    // sa figure) ou B (sa variante). Un anneau répond aux coups de sa mère (la fondamentale, ou un anneau plus bas
    // pour chaîner 3 → 5 → 8) : il se place juste à côté (avec, après une quadruple, une triple, une double…) et joue
    // sa figure (une note, répétée 3-3-3, montée 3-4-5, arpège 3-5-8, broderie, trille, rebond d'octave…) dans sa
    // valeur (croche… quadruple croche). Une seule harmonie pour tout : la hauteur d'un anneau se compte depuis la
    // fondamentale du moment (accords, cycle des quintes compris). Garde-fous : au plus 3 notes sur le même pas, une
    // figure ne déborde pas sur le coup suivant de sa mère, jamais deux cases B côte à côte. Le même système pour
    // tous les instruments : seuls les préréglages changent. Le mode « Libre » garde l'ancien fonctionnement.
    enum CircField { cMother = 0, cAns, cPlace, cFig, cVal, cGlide, cVarB, cAcc, cLife, circFields = cLife + 8 };
    enum CircGlobal { cgOn = 0, cgRet, cgLife, circGlobals };
    enum CircAns { caAll = 0, caFirst, caLast, caEveryOther, caStrong, numCircAns };
    enum CircFig { cfNote = 0, cfRepeat, cfRiseShort, cfArp, cfFall, cfBrod, cfTrill, cfOctBounce, cfAppog, cfDoubled, numCircFigs = 94 };
    // les variantes B : d'abord des transformations de la figure A, puis n'importe quelle autre figure (3 déc. 2026, Henrico :
    // « dans les variantes il faut les mêmes que dans les figures », pour A B A B = montée / descente, A A A B…)
    enum CircVarB { cbHigher = 0, cbOctave, cbInvert, cbTriplet, cbDoubled, cbGlide, cbFirstUp, cbRetro, cbOctDown, cbAccent, cbSlower, cbFaster,
                    cbLastOct, cbThirdUp, cbThirdDown, cbLower, numCircTrans, numCircVarBs = numCircTrans + numCircFigs };
    enum CircRet { crSame = 0, crFirst, crLast, crBoth };
    inline const std::vector<std::string>& circRingNames()
    {
        static const std::vector<std::string> n { "Fondamentale", "2de", "3ce", "4te", "5te", "6te", "7e", "Octave" };
        return n;
    }
    inline const std::vector<std::string>& circPlaceNames()
    {
        static const std::vector<std::string> n { "Avec", "Apr\xC3\xA8s 1 quadruple", "Apr\xC3\xA8s 1 triple", "Apr\xC3\xA8s 1 triolet de doubles", "Apr\xC3\xA8s 1 double",
                                                  "Apr\xC3\xA8s 1 triolet de croches", "Apr\xC3\xA8s 1 croche", "Au contretemps", "Avant 1 triple", "Avant 1 double" };
        return n;
    }
    constexpr int cpCounter = 7;
    /** Décalage d'un placement en noires (le contretemps se calcule : milieu de l'écart). */
    inline double circPlaceQ (int i) noexcept
    {
        static constexpr double q[] { 0.0, 1.0 / 16.0, 0.125, 1.0 / 6.0, 0.25, 1.0 / 3.0, 0.5, 0.0, -0.125, -0.25 };
        return q[std::clamp (i, 0, 9)];
    }
    inline const std::vector<std::string>& circValNames()
    {
        static const std::vector<std::string> n { "Croche", "Double", "Triolet de doubles", "Triple", "Quadruple" };
        return n;
    }
    inline double circValQ (int i) noexcept { static constexpr double q[] { 0.5, 0.25, 1.0 / 6.0, 0.125, 0.0625 }; return q[std::clamp (i, 0, 4)]; }
    /** Les figures (3 déc. 2026 : une soixantaine). Jetons : écart en degrés depuis la note de l'anneau ; 100 + i = i-e note
        de l'accord au-dessus, -100 - i = en dessous ; 1000 + v = une octave plus haut + v, -1000 + v = une octave plus bas + v.
        « Serré » : notes en quadruples croches au plus. Les 10 premières gardent leur place (réglages enregistrés). */
    struct CircFigDef { const char* name; int count; int t[16]; bool tight; };
    inline const CircFigDef* circFigs() noexcept
    {
        static const CircFigDef f[numCircFigs] {
            { "Note", 1, { 0 }, false },
            { "R\xC3\xA9p\xC3\xA9t\xC3\xA9" "e (3-3-3)", 3, { 0, 0, 0 }, false },
            { "Mont\xC3\xA9" "e courte (3-4-5)", 3, { 0, 1, 2 }, false },
            { "Mont\xC3\xA9" "e arp\xC3\xA8ge (3-5-8)", 3, { 0, 101, 102 }, false },
            { "Descente (5-4-3)", 3, { 0, -1, -2 }, false },
            { "Broderie (3-4-3)", 3, { 0, 1, 0 }, false },
            { "Trille (3-4-3-4)", 4, { 0, 1, 0, 1 }, false },
            { "Rebond d'octave (1-8-1)", 3, { 0, 1000, 0 }, false },
            { "Appoggiature (4 \xE2\x86\x92 3)", 2, { 1, 0 }, false },
            { "Doubl\xC3\xA9" "e", 2, { 0, 0 }, true },
            { "Mont\xC3\xA9" "e longue (1-2-3-4-5)", 5, { 0, 1, 2, 3, 4 }, false },
            { "Descente longue (5-4-3-2-1)", 5, { 0, -1, -2, -3, -4 }, false },
            { "Gamme jusqu'\xC3\xA0 l'octave (1 \xE2\x86\x92 8)", 8, { 0, 1, 2, 3, 4, 5, 6, 1000 }, false },
            { "Gamme qui tombe (8 \xE2\x86\x92 1)", 8, { 0, -1, -2, -3, -4, -5, -6, -1000 }, false },
            { "Arp\xC3\xA8ge 1-3-5-8", 4, { 0, 101, 102, 103 }, false },
            { "Arp\xC3\xA8ge descendant (8-5-3)", 3, { 0, -101, -102 }, false },
            { "Arp\xC3\xA8ge descendant long (8-5-3-1)", 4, { 0, -101, -102, -103 }, false },
            { "Arp\xC3\xA8ge aller-retour (1-3-5-3)", 4, { 0, 101, 102, 101 }, false },
            { "Arp\xC3\xA8ge en vague (1-3-5-8-5-3)", 6, { 0, 101, 102, 103, 102, 101 }, false },
            { "Accord bris\xC3\xA9 bas-haut (1-5-3)", 3, { 0, 102, 101 }, false },
            { "Broderie inf\xC3\xA9rieure (3-2-3)", 3, { 0, -1, 0 }, false },
            { "Double broderie (3-4-2-3)", 4, { 0, 1, -1, 0 }, false },
            { "Gruppetto (4-3-2-3)", 4, { 1, 0, -1, 0 }, false },
            { "Mordant (3-4-3 serr\xC3\xA9)", 3, { 0, 1, 0 }, true },
            { "Trille long (3-4-3-4-3-4)", 6, { 0, 1, 0, 1, 0, 1 }, false },
            { "Trille en dessous (3-2-3-2)", 4, { 0, -1, 0, -1 }, false },
            { "Appoggiature inf\xC3\xA9rieure (2 \xE2\x86\x92 3)", 2, { -1, 0 }, false },
            { "Retard (4-4-3)", 3, { 1, 1, 0 }, false },
            { "Double appoggiature (4-2-3)", 3, { 1, -1, 0 }, false },
            { "P\xC3\xA9" "dale montante (1-2-1-3)", 4, { 0, 1, 0, 2 }, false },
            { "P\xC3\xA9" "dale descendante (1-7-1-6)", 4, { 0, -1, 0, -2 }, false },
            { "Spirale (1-2-1-3-1-4)", 6, { 0, 1, 0, 2, 0, 3 }, false },
            { "Escalier montant (1-3-2-4)", 4, { 0, 2, 1, 3 }, false },
            { "Escalier descendant (5-3-4-2)", 4, { 0, -2, -1, -3 }, false },
            { "Tierces montantes (1-3-2-4-3-5)", 6, { 0, 2, 1, 3, 2, 4 }, false },
            { "Tierces descendantes (5-3-4-2-3-1)", 6, { 0, -2, -1, -3, -2, -4 }, false },
            { "Rebond d'octave inverse (8-1-8)", 3, { 0, -1000, 0 }, false },
            { "Saut d'octave (1-8)", 2, { 0, 1000 }, false },
            { "Chute d'octave (8-1)", 2, { 0, -1000 }, false },
            { "Saut de quinte (1-5-1)", 3, { 0, 4, 0 }, false },
            { "Saut de quarte (1-4-1)", 3, { 0, 3, 0 }, false },
            { "Sixte qui retombe (1-6-5)", 3, { 0, 5, 4 }, false },
            { "Question (1-2-5)", 3, { 0, 1, 4 }, false },
            { "R\xC3\xA9ponse (5-4-1)", 3, { 0, -1, -4 }, false },
            { "Appel (1-1-5)", 3, { 0, 0, 4 }, false },
            { "Cascade (8-7-5-3)", 4, { 0, -1, -101, -102 }, false },
            { "Fus\xC3\xA9" "e (1-3-5-8 serr\xC3\xA9)", 4, { 0, 101, 102, 103 }, true },
            { "Glissade (1-2-3-4 serr\xC3\xA9)", 4, { 0, 1, 2, 3 }, true },
            { "Acid (1-8-1-1)", 4, { 0, 1000, 0, 0 }, false },
            { "Acid tierce (1-1-3-1)", 4, { 0, 0, 2, 0 }, false },
            { "Acid octave-tierce (1-8-3-8)", 4, { 0, 1000, 2, 1000 }, false },
            { "Psy (1-1-2-1)", 4, { 0, 0, 1, 0 }, false },
            { "Psy roul\xC3\xA9 (1-2-1-1)", 4, { 0, 1, 0, 0 }, false },
            { "Goa (1-8-5-8)", 4, { 0, 1000, 4, 1000 }, false },
            { "Goa descendant (8-5-3-5)", 4, { 0, -101, -102, -101 }, false },
            { "Hoover (1-1-8-7)", 4, { 0, 0, 1000, 999 }, false },
            { "Stab r\xC3\xA9p\xC3\xA9t\xC3\xA9 (1-1)", 2, { 0, 0 }, false },
            { "Oiseau (8-7-8-5)", 4, { 0, -1, 0, -101 }, false },
            { "Valse (1-5-5)", 3, { 0, 4, 4 }, false },
            { "Basse march\xC3\xA9" "e (1-2-3-5)", 4, { 0, 1, 2, 4 }, false },
            { "Fin de phrase (5-4-2-1)", 4, { 0, -1, -3, -4 }, false },
            // 3 déc. 2026 (Henrico) : la même note répétée 4 fois, à la valeur choisie (2 fois : « Stab répété (1-1) »)
            { "R\xC3\xA9p\xC3\xA9t\xC3\xA9" "e \xC3\x97" "4 (1-1-1-1)", 4, { 0, 0, 0, 0 }, false },
            // 3 déc. 2026 (Henrico) : deux fois la note puis un saut (1-1-5 existe déjà : « Appel »)
            { "Appel tierce (1-1-3)", 3, { 0, 0, 2 }, false },
            { "Appel quarte (1-1-4)", 3, { 0, 0, 3 }, false },
            { "Appel octave (1-1-8)", 3, { 0, 0, 1000 }, false },
            // trois fois la note puis un saut
            { "Appel long seconde (1-1-1-2)", 4, { 0, 0, 0, 1 }, false },
            { "Appel long tierce (1-1-1-3)", 4, { 0, 0, 0, 2 }, false },
            { "Appel long quarte (1-1-1-4)", 4, { 0, 0, 0, 3 }, false },
            { "Appel long quinte (1-1-1-5)", 4, { 0, 0, 0, 4 }, false },
            { "Appel long octave (1-1-1-8)", 4, { 0, 0, 0, 1000 }, false },
            // 3 déc. 2026 (Henrico) : cellules courantes des styles (sauts de tierce, sixte, septième, sensible, riffs techno, acid, psy, goa, tekno)
            { "Saut de tierce (1-3-1)", 3, { 0, 2, 0 }, false },
            { "Saut de sixte (1-6-1)", 3, { 0, 5, 0 }, false },
            { "Saut de septi\xC3\xA8me (1-7-1)", 3, { 0, 6, 0 }, false },
            { "Septi\xC3\xA8me en dessous (1-7\xE2\x86\x93-1)", 3, { 0, -1, 0 }, false },
            { "Septi\xC3\xA8me en dessous \xC3\x97" "2 (1-7\xE2\x86\x93-1-7\xE2\x86\x93)", 4, { 0, -1, 0, -1 }, false },
            { "Quinte en dessous (1-5\xE2\x86\x93-1)", 3, { 0, -3, 0 }, false },
            { "Octave en dessous (1-8\xE2\x86\x93-1)", 3, { 0, -1000, 0 }, false },
            { "Mont\xC3\xA9" "e par la sensible (7\xE2\x86\x93-1-2-3)", 4, { -1, 0, 1, 2 }, false },
            { "Envol\xC3\xA9" "e (5-6-7-8)", 4, { 4, 5, 6, 1000 }, false },
            { "Retomb\xC3\xA9" "e (5-4-3-1)", 4, { 4, 3, 2, 0 }, false },
            { "Question longue (1-3-5-4)", 4, { 0, 2, 4, 3 }, false },
            { "Chant (1-1-6-5)", 4, { 0, 0, 5, 4 }, false },
            { "R\xC3\xA9ponse courte (1-3-2-1)", 4, { 0, 2, 1, 0 }, false },
            { "Sensible (7-8)", 2, { 6, 1000 }, false },
            { "Techno (1-7\xE2\x86\x93-1-5)", 4, { 0, -1, 0, 4 }, false },
            { "Techno tierce-septi\xC3\xA8me (3-1-1-7\xE2\x86\x93)", 4, { 2, 0, 0, -1 }, false },
            { "Acid quinte (1-1-5-1)", 4, { 0, 0, 4, 0 }, false },
            { "Acid septi\xC3\xA8me (1-7\xE2\x86\x93-1-8)", 4, { 0, -1, 0, 1000 }, false },
            { "Psy octave (1-1-8-1)", 4, { 0, 0, 1000, 0 }, false },
            { "Psy tierce (1-1-3-2)", 4, { 0, 0, 2, 1 }, false },
            { "Goa quinte (1-5-8-5)", 4, { 0, 4, 1000, 4 }, false },
            { "Goa descente (1-8-7-5)", 4, { 0, 1000, 6, 4 }, false },
            { "Hardtek (1-8-1-7\xE2\x86\x93)", 4, { 0, 1000, 0, -1 }, false },
            { "Tribe (1-7\xE2\x86\x93-1-3)", 4, { 0, -1, 0, 2 }, false },
        };
        return f;
    }
    inline const std::vector<std::string>& circFigNames()
    {
        static const std::vector<std::string> n = [] { std::vector<std::string> v; for (int i = 0; i < numCircFigs; ++i) v.emplace_back (circFigs()[i].name); return v; }();
        return n;
    }
    inline const std::vector<std::string>& circVarBNames()
    {
        static const std::vector<std::string> n = [] {
            std::vector<std::string> v { "Arriv\xC3\xA9" "e plus haute (3 \xE2\x86\x92 5 \xE2\x86\x92 8)", "\xC3\x80 l'octave", "Renvers\xC3\xA9" "e", "En triolet", "Notes doubl\xC3\xA9" "es", "Gliss\xC3\xA9" "e", "Premi\xC3\xA8re note +1", "\xC3\x80 l'envers (r\xC3\xA9trograde)", "Octave en dessous", "Accentu\xC3\xA9" "e", "Plus lente (valeur \xC3\x97 2)", "Plus rapide (valeur \xC3\xB7 2)", "Derni\xC3\xA8re note \xC3\xA0 l'octave", "Une tierce plus haut", "Une tierce plus bas", "Arriv\xC3\xA9" "e plus basse" };
            for (int i = 0; i < numCircFigs; ++i) v.emplace_back (circFigs()[i].name);   // 3 déc. : sans « Figure : » (trop long)
            return v; }();
        return n;
    }
    /** Enchaînement automatique des figures A : 2, 3, 4 ou 8 cases par figure. */
    /** Retour du motif (3 déc. 2026) : comment change la note — par défaut (tierce pour la première, quinte pour la
        dernière), un intervalle au-dessus ou en dessous, puis n'importe quelle figure (numRetSteps + figure). */
    constexpr int numRetSteps = 13;
    inline int circRetStep (int i, int n, bool first) noexcept
    {
        switch (std::clamp (i, 0, numRetSteps - 1))
        {
            case 0: return chordOff (first ? 1 : 2, n);
            case 7: return n;
            case 8: return -1; case 9: return -2; case 10: return -3; case 11: return -4;
            case 12: return -n;
            default: return std::min (i, n);   // 1 à 6 : 2de… 7e au-dessus
        }
    }
    inline const std::vector<std::string>& circRetNames()
    {
        static const std::vector<std::string> n = [] {
            std::vector<std::string> v { "Par d\xC3\xA9" "faut (tierce, quinte)", "2de au-dessus", "3ce au-dessus", "4te au-dessus", "5te au-dessus", "6te au-dessus", "7e au-dessus", "Octave au-dessus",
                                         "2de en dessous", "3ce en dessous", "4te en dessous", "5te en dessous", "Octave en dessous" };
            for (int i = 0; i < numCircFigs; ++i) v.emplace_back (circFigs()[i].name);   // 3 déc. : sans « Figure : » (trop long)
            return v; }();
        return n;
    }
    constexpr int circChainFields = 5;           // par note : enchaînement, figures 2 à 4, valeur B
    inline int circChainCells (int i) noexcept { static constexpr int c[] { 0, 2, 3, 4, 8, 1 }; return c[std::clamp (i, 0, 5)]; }   // 3 déc. : + chaque case (à la fin)

    /** Réglages du cercle lus d'un coup (un bloc). */
    struct CircleSet
    {
        bool on = false; int ret = crSame; double cycQ = 4.0;
        int mother[melOrbits] {}, ans[melOrbits] {}, place[melOrbits] {}, fig[melOrbits] {}, val[melOrbits] {}, varb[melOrbits] {};
        bool glide[melOrbits] {}, acc[melOrbits] {};
        int life[melOrbits][8] {};
        double vel[melOrbits] {};
        int chain[melOrbits] {};                 // 3 déc. 2026 : enchaînement des figures A (cases par figure, 0 = aucun)
        int seq[melOrbits][4] {};                // la suite des figures A (-1 = vide)
        int nseq[melOrbits] {};
        int valb[melOrbits] {};                  // 3 déc. 2026 : valeur de la variante B (0 = comme A, puis croche… quadruple)
        int retF = 0, retL = 0;                  // 3 déc. 2026 : comment change la première / la dernière note (retour du motif)
        int aseq[melOrbits][4] {};               // 3 déc. 2026 : « Répond à » de chaque étape de l'enchaînement + 1 (0 : comme ans)
        int vseq[melOrbits][4] {};               // 4 déc. 2026 : valeur A de chaque étape de l'enchaînement + 1 (0 : comme A)
        int noteSel[melOrbits] {};               // 4 déc. 2026 : note de la ligne (0 : celle de l'anneau, 1 : fondamentale, 2 : 2de… 7 : 7e)
        int octSel[melOrbits] {};                // 4 déc. 2026 : décalage d'octave de la ligne (-2… +3)
        bool own[melOrbits] {};                  // 4 déc. 2026 : la ligne suit son propre rythme (ses réglages d'orbite) au lieu de répondre à sa mère
    };
    /** La figure A d'une note pour le cycle cyc (enchaînement compris). */
    inline int circFigA (const CircleSet& s, int k, long long cyc) noexcept
    {
        if (s.chain[k] <= 0 || s.nseq[k] <= 1) return s.fig[k];
        const auto i = (int) ((((cyc < 0 ? 0 : cyc) / s.chain[k]) % s.nseq[k]));
        return s.seq[k][i];
    }
    /** Case de vie effective (3 déc. 2026 : deux B côte à côte permis). */
    /** « Répond à » d'un anneau pour le cycle cyc : il suit l'enchaînement, comme la figure A (3 déc. 2026, Henrico :
        un sur deux, puis le premier…). */
    inline int circAnsAt (const CircleSet& s, int k, long long cyc) noexcept
    {
        if (s.chain[k] <= 0 || s.nseq[k] <= 1) return s.ans[k];
        const int a = s.aseq[k][(int) ((std::max (0LL, cyc) / s.chain[k]) % s.nseq[k])];
        return a > 0 ? std::min (a - 1, numCircAns - 1) : s.ans[k];
    }
    /** 4 déc. 2026 (Henrico) : valeur A d'un anneau pour le cycle cyc (chaque étape de l'enchaînement peut avoir la sienne). */
    inline int circValAt (const CircleSet& s, int k, long long cyc) noexcept
    {
        if (s.chain[k] <= 0 || s.nseq[k] <= 1) return s.val[k];
        const int v = s.vseq[k][(int) ((std::max (0LL, cyc) / s.chain[k]) % s.nseq[k])];
        return v > 0 ? std::min (v - 1, 4) : s.val[k];
    }
    inline int circCell (const CircleSet& s, int k, long long cyc) noexcept
    {
        const int i = (int) (((cyc % 8) + 8) % 8);
        const int v = s.life[k][i];
        // 3 déc. 2026 (Henrico) : plus de règle « jamais deux B côte à côte » — on peut ne jouer que des B
        return v;
    }
    /** Écart d'un anneau en degrés depuis la fondamentale (gamme de n notes) : 2de = 1… 7e = 6, octave = n. */
    inline int circInterval (int k, int n) noexcept { return k >= 7 ? n : std::min (k, n); }
    /** 4 déc. 2026 (Henrico) : l'écart joué par une ligne — celui de son anneau, ou une autre note de la gamme choisie,
        décalée de -2 à +3 octaves (la ligne Octave peut jouer la quinte à l'octave, deux octaves au-dessus…). */
    inline int circLineD (const CircleSet& s, int k, int n) noexcept
    {
        const int base = s.noteSel[k] <= 0 ? (k == 0 ? 0 : circInterval (k, n)) : std::min (s.noteSel[k] - 1, n);
        return base + s.octSel[k] * n;
    }
    /** Les degrés d'une figure (depuis la note de l'anneau, d = son écart) dans out (16 places) ; rend le nombre de notes.
        vb : une transformation (cbHigher… cbLower) ou -1 ; stepQ (valeur en noires) et accent peuvent changer. */
    inline int circFigure (int fig, int vb, int d, int n, int* out, double& stepQ, bool& accent) noexcept
    {
        const int c1 = chordOff (1, n), c2 = chordOff (2, n);
        // notes de l'accord au-dessus / en dessous d'un degré (arpèges, arrivée plus haute ou plus basse)
        const auto chordAbove = [&] (int from) -> int
        {
            for (int o = 0; o < 4; ++o)
                for (int t : { 0, c1, c2 })
                    if (t + o * n > from) return t + o * n;
            return from + n;
        };
        const auto chordBelow = [&] (int from) -> int
        {
            for (int o = 3; o >= -4; --o)
                for (int t : { c2, c1, 0 })
                    if (t + o * n < from) return t + o * n;
            return from - n;
        };
        const auto& F = circFigs()[std::clamp (fig, 0, numCircFigs - 1)];
        int m = std::clamp (F.count, 1, 16);
        for (int i = 0; i < m; ++i)
        {
            const int t = F.t[i];
            if (t >= 500) out[i] = n + (t - 1000);
            else if (t <= -500) out[i] = -n + (t + 1000);
            else if (t >= 100) { int x = d; for (int j = 0; j < t - 100; ++j) x = chordAbove (x); out[i] = x - d; }
            else if (t <= -100) { int x = d; for (int j = 0; j < -t - 100; ++j) x = chordBelow (x); out[i] = x - d; }
            else out[i] = t;
        }
        if (F.tight) stepQ = std::min (stepQ, 0.0625);
        if (vb < 0) return m;
        switch (vb)
        {
            case cbHigher: out[m - 1] = chordAbove (d + out[m - 1]) - d; break;
            case cbOctave: for (int i = 0; i < m; ++i) out[i] += n; break;
            case cbInvert: for (int i = 0; i < m; ++i) out[i] = -out[i]; break;
            case cbTriplet: while (m < 3) { out[m] = out[m - 1]; ++m; } stepQ = 1.0 / 6.0; break;
            case cbDoubled:
            {
                const int mm = std::min (m, 8);
                for (int i = mm - 1; i >= 0; --i) { out[2 * i] = out[i]; out[2 * i + 1] = out[i]; }
                m = 2 * mm; stepQ *= 0.5; break;
            }
            case cbFirstUp: out[0] += 1; break;
            case cbRetro: for (int i = 0; i < m / 2; ++i) std::swap (out[i], out[m - 1 - i]); break;
            case cbOctDown: for (int i = 0; i < m; ++i) out[i] -= n; break;
            case cbAccent: accent = true; break;
            case cbSlower: stepQ *= 2.0; break;
            case cbFaster: stepQ = std::max (1.0 / 32.0, stepQ * 0.5); break;
            case cbLastOct: out[m - 1] += n; break;
            case cbThirdUp: for (int i = 0; i < m; ++i) out[i] += 2; break;
            case cbThirdDown: for (int i = 0; i < m; ++i) out[i] -= 2; break;
            case cbLower: out[m - 1] = chordBelow (d + out[m - 1]) - d; break;
            default: break;
        }
        return m;
    }
    /** Ajoute d degrés à une valeur d'orbite (degrés avec « gamme seulement », sinon demi-tons). */
    inline int circAdd (const Ctx& x, int value, int d) noexcept { return x.scaleOnly ? value + d : value + degreeSemis (x.scale, d); }

    /** Toutes les notes du cercle dont la mère frappe pendant le cycle de vie cyc (≥ 0) : emit (k, const Hit&).
        f : la fondamentale (orbite 0, au tempo). Les coups de la fondamentale viennent du générateur commun (son
        rythme, sa grille, ses accents, sa fin de phrase, ses accords). */
    template <typename Emit>
    void circleNotes (const Orb& f, const Ctx& x, const CircleSet& s, long long cyc, Emit&& emit, const Orb* orbs = nullptr) noexcept
    {
        if (cyc < 0 || f.lq <= 0.0 || f.hits <= 0) return;
        const double cq = s.cycQ, t0 = (double) cyc * cq, t1 = t0 + cq;
        const int n = std::max (1, x.scaleSize);
        // les coups de la fondamentale, du cycle et du suivant (pour savoir où tombe le prochain)
        struct Ev { double t; float vel; int value; double gs; float len; int alt; int kind; };
        constexpr int maxEv = 160;
        Ev ev[maxEv];
        int ne = 0;
        const double L = f.lq;
        for (auto c = std::max (0LL, (long long) std::floor ((t0 - 1.0) / L)); c <= (long long) std::floor ((t1 + cq) / L) && ne < maxEv; ++c)
            tourHits (f, x, c, [&] (const Hit& h) {
                if (ne >= maxEv || h.t < t0 - 1.0e-9 || h.t >= t1 + cq - 1.0e-9) return;
                ev[ne++] = { h.t, h.vel, h.value, h.gapSec, h.len, h.alt, h.kind };
            });
        for (int i = 1; i < ne; ++i) { const auto e = ev[i]; int j = i - 1; while (j >= 0 && e.t < ev[j].t) { ev[j + 1] = ev[j]; --j; } ev[j + 1] = e; }
        // les coups principaux du cycle (les mères des anneaux) ; le premier coup du cycle suivant
        int idx[64]; int ni = 0; double nextT = t1 + cq; int nextV = -99999;
        for (int i = 0; i < ne; ++i)
        {
            if (ev[i].kind != 0) continue;
            if (ev[i].t < t1 - 1.0e-9) { if (ni < 64) idx[ni++] = i; }
            else { nextT = ev[i].t; nextV = ev[i].value; break; }
        }
        // garde-fou : au plus 4 notes sur le même pas (1/48 de noire près) — 3 décembre : 4 pour un accord de septième plaqué
        double starts[256]; int ns = 0;
        const auto room = [&] (double t) { int c = 0; for (int i = 0; i < ns; ++i) if (std::abs (starts[i] - t) < 1.0 / 48.0) ++c; return c < 4; };
        const auto note = [&] (int k, double t, float vel, int value, double gsQ, float len, int alt, int j)
        {
            if (! room (t)) return false;
            if (ns < 256) starts[ns++] = t;
            emit (k, Hit { t, std::clamp (vel, 0.02f, 1.0f), value, std::max (1.0 / 64.0, gsQ) / x.qps, j, len, alt, 0, 0 });
            return true;
        };
        // une figure jouée depuis t (base : la valeur de la fondamentale, d : l'écart), arrêtée avant `until`
        struct Anchor { double t; int base; int alt; float vel; };
        const auto figure = [&] (int k, double t, int base, int d, int cell, double until, float vel, int alt, int jBase, double* lastT, int figOv, double nextHit, int nextVal) -> bool
        {
            int off[16]; double stepQ = circValQ (cell == 2 && s.valb[k] > 0 ? s.valb[k] - 1 : circValAt (s, k, cyc));
            // la figure A du cycle (enchaînement compris) ; une case B : une transformation de A, ou une autre figure ;
            // figOv : une figure imposée (retour du motif)
            int fg = circFigA (s, k, cyc), vb = -1;
            if (figOv >= 0) fg = figOv;
            else if (cell == 2) { if (s.varb[k] >= numCircTrans) fg = s.varb[k] - numCircTrans; else vb = s.varb[k]; }
            bool acc = s.acc[k];
            const int m = circFigure (fg, vb, d, n, off, stepQ, acc);
            const bool glide = s.glide[k] || vb == cbGlide;
            bool any = false;
            int cnt = 0;
            for (int i = 0; i < m; ++i) if (i == 0 || t + i * stepQ < until - 1.0e-9) cnt = i + 1;
            for (int i = 0; i < cnt; ++i)
            {
                const double tt = t + i * stepQ;
                const bool lastN = i == cnt - 1;
                double gsQ = lastN ? std::clamp (until - tt, stepQ, cnt > 1 ? std::max (stepQ, 1.0) : 4.0) : stepQ; // fin de figure : un temps au plus
                // 3 déc. 2026 : glissé — seulement vers une note de hauteur différente (comme une 303 : une note liée à la même
                // hauteur ne relancerait pas l'enveloppe du filtre) ; la dernière note glisse vers la note qui suit
                const int vNow = circAdd (x, base, d + off[i]);
                const int vNext = lastN ? nextVal : circAdd (x, base, d + off[i + 1]);
                const bool slide = glide && vNext != vNow;
                float len = slide && ! lastN ? -1.15f : 1.0f;
                if (slide && lastN && nextHit > tt + 1.0e-6) { gsQ = std::min (4.0, nextHit - tt); len = -1.12f; }
                float v = vel * (i == 0 ? 1.0f : 0.85f);
                if (acc && i == 0) { v = std::min (1.0f, v * 1.2f + 0.15f); if (len > 0.0f) len *= 1.25f; }
                if (note (k, tt, v, circAdd (x, base, d + off[i]), gsQ, len, alt, jBase + i)) { any = true; if (lastT) *lastT = tt; }
            }
            return any;
        };
        // la fondamentale : sa vie, sa figure, le retour du motif (première note, dernière note)
        Anchor anc[melOrbits][64] {}; int na[melOrbits] {};
        {
            const int cell = circCell (s, 0, cyc);
            for (int q = 0; q < ni; ++q)
            {
                const auto& e = ev[idx[q]];
                anc[0][na[0]++] = { e.t, e.value, e.alt, e.vel };
                if (cell == 0) continue;
                const int d0 = circLineD (s, 0, n);
                int value = d0 != 0 ? circAdd (x, e.value, d0) : e.value;
                // le retour du motif : la première note change une case sur deux, la dernière l'autre case ; 3 déc. 2026
                // (Henrico) : on choisit comment — par défaut (tierce / quinte), un intervalle, ou une figure
                int chg = -1; bool first = false;
                if ((s.ret == crFirst || s.ret == crBoth) && q == 0 && (cyc & 1) != 0) { chg = s.retF; first = true; }
                if ((s.ret == crLast || s.ret == crBoth) && q == ni - 1 && ni > 1 && (cyc & 1) == 0) chg = s.retL;
                int figOv = -1;
                if (chg >= 0)
                {
                    if (chg >= numRetSteps) figOv = std::min (chg - numRetSteps, numCircFigs - 1);
                    else value = circAdd (x, value, circRetStep (chg, n, first));
                }
                const double until = q + 1 < ni ? ev[idx[q + 1]].t : nextT;
                if (figOv < 0 && circFigA (s, 0, cyc) == cfNote && cell == 1 && ! s.acc[0] && ! s.glide[0]) note (0, e.t, e.vel, value, e.gs * x.qps, e.len, e.alt, q);
                else figure (0, e.t, value, 0, cell, until, e.vel, e.alt, q * 8, nullptr, figOv, until, (q + 1 < ni ? ev[idx[q + 1]].value : nextV) + (d0 != 0 ? circAdd (x, 0, d0) : 0));
            }
            // les ornements et notes ajoutées de la fondamentale (fin de phrase…) jouent avec elle
            if (cell != 0)
                for (int i = 0; i < ne; ++i)
                    if (ev[i].kind != 0 && ev[i].t >= t0 - 1.0e-9 && ev[i].t < t1 - 1.0e-9)
                        note (0, ev[i].t, ev[i].vel, ev[i].value, ev[i].gs * x.qps, ev[i].len, ev[i].alt, 500 + i);
        }
        // les anneaux, du plus bas au plus haut (une mère est toujours plus bas)
        for (int k = 1; k < melOrbits; ++k)
        {
            const int cell = circCell (s, k, cyc);
            if (cell == 0) continue;
            const int mo = s.mother[k] < k ? std::max (0, s.mother[k]) : 0;
            const int cntM = na[mo];
            const int d = circLineD (s, k, n);
            // 4 déc. 2026 (Henrico) : rythme propre — la ligne joue sur ses propres coups (longueur, coups, grille, départ de
            // son orbite), sur la note de la fondamentale du moment ; ses coups servent de mères aux lignes qui la suivent
            if (orbs != nullptr && s.own[k] && orbs[k].lq > 0.0 && orbs[k].hits > 0 && na[0] > 0)
            {
                const Orb& o = orbs[k];
                double ht[64]; float hv[64]; int nh = 0;
                for (auto c = std::max (0LL, (long long) std::floor ((t0 - 1.0) / o.lq)); c <= (long long) std::floor (t1 / o.lq) && nh < 64; ++c)
                    tourHits (o, x, c, [&] (const Hit& h) {
                        if (nh >= 64 || h.kind != 0 || h.t < t0 - 1.0e-9 || h.t >= t1 - 1.0e-9) return;
                        ht[nh] = h.t; hv[nh] = h.vel; ++nh;
                    });
                for (int i = 1; i < nh; ++i) { const double tt = ht[i]; const float vv = hv[i]; int j = i - 1; while (j >= 0 && tt < ht[j]) { ht[j + 1] = ht[j]; hv[j + 1] = hv[j]; --j; } ht[j + 1] = tt; hv[j + 1] = vv; }
                for (int q = 0; q < nh; ++q)
                {
                    int ai = 0;
                    for (int r = 0; r < na[0]; ++r) if (anc[0][r].t <= ht[q] + 1.0e-9) ai = r;
                    const auto& a = anc[0][ai];
                    const double until = q + 1 < nh ? ht[q + 1] : t1;
                    double lastT = ht[q];
                    const float vel = (float) (s.vel[k] * std::clamp ((double) hv[q], 0.3, 1.0));
                    if (figure (k, ht[q], a.base, d, cell, until, vel, a.alt, k * 1000 + q * 8, &lastT, -1, until, a.base) && na[k] < 64)
                        anc[k][na[k]++] = { lastT, a.base, a.alt, a.vel };
                }
                continue;
            }
            // les coups de la mère auxquels elle répond ; une figure peut courir jusqu'au prochain d'entre eux (3 déc. 2026 :
            // « le premier » laisse la figure entière au lieu de la couper au coup suivant de la fondamentale)
            bool take[64] {};
            const int ans = circAnsAt (s, k, cyc);
            for (int q = 0; q < cntM; ++q)
            {
                const auto& a = anc[mo][q];
                bool tk = true;
                switch (ans)
                {
                    case caFirst: tk = q == 0; break;
                    case caLast: tk = q == cntM - 1; break;
                    case caEveryOther: tk = (q & 1) == 0; break;
                    case caStrong: tk = std::abs (a.t - std::round (a.t)) < 1.0e-6; break;
                    default: break;
                }
                take[q] = tk;
            }
            for (int q = 0; q < cntM; ++q)
            {
                if (! take[q]) continue;
                const auto& a = anc[mo][q];
                const double nextMother = q + 1 < cntM ? anc[mo][q + 1].t : (mo == 0 ? nextT : t1);
                double until = (ans == caAll && mo == 0) ? nextT : t1;
                for (int r = q + 1; r < cntM; ++r) if (take[r]) { until = anc[mo][r].t; break; }
                double t = a.t;
                if (s.place[k] == cpCounter) t += 0.5 * (nextMother - a.t);
                else t += circPlaceQ (s.place[k]);
                if (t < t0 - 1.0 || t >= nextMother - 1.0e-9) continue;
                double lastT = t;
                const float vel = (float) (s.vel[k] * std::clamp ((double) a.vel / std::max (0.05, s.vel[0]), 0.6, 1.0));
                if (figure (k, t, a.base, d, cell, until, vel, a.alt, k * 1000 + q * 8, &lastT, -1, nextMother, q + 1 < cntM ? anc[mo][q + 1].base : a.base) && na[k] < 64)
                    anc[k][na[k]++] = { lastT, a.base, a.alt, a.vel };
            }
        }
    }

    /** v8, à la FIN des synthés : le cercle (mode, retour du motif, durée d'une case de vie), puis pour chaque note
        (la fondamentale, puis les anneaux 2de… octave) : mère, répond à, placement, figure, valeur, glissé,
        variante B, accent, 8 cases de vie. Départ : la fondamentale joue toujours ; la quinte répond au contretemps,
        une mesure sur deux, à l'octave sur la 8e. */
    inline void addMelodicParamsV8 (grv::engine::ModuleDesc& m)
    {
        using grv::engine::C;
        const std::vector<std::string> onOff { "Non", "Oui" };
        m.params.push_back (C ("omcircle", "Orbitorium mode", { "Libre", "Cercle" }, 1));
        m.params.push_back (C ("omret", "Orbitorium retour du motif", { "Identique", "Premi\xC3\xA8re note change", "Derni\xC3\xA8re note change", "Les deux" }, 0));
        m.params.push_back (C ("omlife", "Orbitorium case de vie", { "1 mesure", "2 mesures", "1/2 mesure" }, 0));
        static constexpr int fifth[8] { 0, 1, 0, 1, 0, 1, 0, 2 };
        for (int k = 0; k < melOrbits; ++k)
        {
            const auto id = "om" + std::to_string (k + 1) + "c";
            const auto nm = circRingNames()[(size_t) k] + " ";
            m.params.push_back (C (id + "moth", nm + "m\xC3\xA8re", circRingNames(), 0));
            m.params.push_back (C (id + "ans", nm + "r\xC3\xA9pond \xC3\xA0", { "Tous les coups", "Le premier", "Le dernier", "Un sur deux", "Temps forts" }, 0));
            m.params.push_back (C (id + "place", nm + "placement", circPlaceNames(), k == 0 ? 0 : k == 4 ? cpCounter : 4));
            m.params.push_back (C (id + "fig", nm + "figure", circFigNames(), 0));
            m.params.push_back (C (id + "val", nm + "valeur", circValNames(), 1));
            m.params.push_back (C (id + "glide", nm + "gliss\xC3\xA9", onOff, 0));
            m.params.push_back (C (id + "varb", nm + "variante B", circVarBNames(), k == 4 ? cbOctave : k == 0 ? cbFirstUp : cbHigher));
            m.params.push_back (C (id + "acc", nm + "accent", onOff, 0));
            for (int i = 0; i < 8; ++i)
                m.params.push_back (C (id + "l" + std::to_string (i + 1), nm + "vie " + std::to_string (i + 1), { "\xC2\xB7", "A", "B" }, k == 0 ? 1 : k == 4 ? fifth[i] : 0));
        }
        // 3 déc. 2026 (Henrico) : l'enchaînement automatique des figures A — la figure, puis la 2e, la 3e, la 4e, chacune
        // pendant 2, 3, 4 ou 8 cases ; une suite vide (« — ») est sautée
        std::vector<std::string> figOrNone { "\xE2\x80\x94" };
        for (const auto& f : circFigNames()) figOrNone.push_back (f);
        for (int k = 0; k < melOrbits; ++k)
        {
            const auto id = "om" + std::to_string (k + 1) + "c";
            const auto nm = circRingNames()[(size_t) k] + " ";
            m.params.push_back (C (id + "chain", nm + "encha\xC3\xAEnement", { "Aucun", "Toutes les 2 cases", "Toutes les 3 cases", "Toutes les 4 cases", "Toutes les 8 cases", "Chaque case (1)" }, 0));
            for (int j = 2; j <= 4; ++j)
                m.params.push_back (C (id + "fig" + std::to_string (j), nm + "figure " + std::to_string (j), figOrNone, 0));
            // 3 déc. 2026 (Henrico) : une valeur pour la variante B (A en croches, B en triples…)
            m.params.push_back (C (id + "valb", nm + "valeur B", { "Comme A", "Croche", "Double", "Triolet de doubles", "Triple", "Quadruple" }, 0));
        }
        // 3 déc. 2026 (Henrico) : comment change la première / la dernière note au retour du motif
        m.params.push_back (C ("omretf", "Orbitorium premi\xC3\xA8re note devient", circRetNames(), 0));
        m.params.push_back (C ("omretl", "Orbitorium derni\xC3\xA8re note devient", circRetNames(), 0));
        // 3 déc. 2026 (Henrico) : « Répond à » suit aussi l'enchaînement (2e, 3e, 4e ; « — » : comme le 1er)
        for (int k = 0; k < melOrbits; ++k)
        {
            const auto id = "om" + std::to_string (k + 1) + "c";
            const auto nm = circRingNames()[(size_t) k] + " ";
            for (int j = 2; j <= 4; ++j)
                m.params.push_back (C (id + "ans" + std::to_string (j), nm + "r\xC3\xA9pond \xC3\xA0 " + std::to_string (j),
                                       { "\xE2\x80\x94", "Tous les coups", "Le premier", "Le dernier", "Un sur deux", "Temps forts" }, 0));
        }
        // 4 déc. 2026 (Henrico) : la note de chaque ligne — celle de l'anneau par défaut, ou une autre note de la gamme,
        // décalée d'octaves (anciens projets : « celle de l'anneau », octave 0, rien ne change)
        for (int k = 0; k < melOrbits; ++k)
        {
            const auto id = "om" + std::to_string (k + 1) + "c";
            const auto nm = circRingNames()[(size_t) k] + " ";
            m.params.push_back (C (id + "note", nm + "note de la ligne", { "Celle de l'anneau", "Fondamentale", "2de", "3ce", "4te", "5te", "6te", "7e" }, 0));
            m.params.push_back (C (id + "oct", nm + "octave de la ligne", { "-2 oct.", "-1 oct.", "0", "+1 oct.", "+2 oct.", "+3 oct." }, 2));
            m.params.push_back (C (id + "rhy", nm + "rythme", { "R\xC3\xA9pond \xC3\xA0 sa m\xC3\xA8re", "Rythme propre" }, 0));
        }
        // 4 déc. 2026 (Henrico) : valeur A de chaque étape de l'enchaînement (2e à 4e), « Comme A » par défaut
        for (int k = 0; k < melOrbits; ++k)
        {
            const auto id = "om" + std::to_string (k + 1) + "c";
            const auto nm = circRingNames()[(size_t) k] + " ";
            for (int j = 2; j <= 4; ++j)
                m.params.push_back (C (id + "val" + std::to_string (j), nm + "valeur A " + std::to_string (j),
                                       { "Comme A", "Croche", "Double", "Triolet de doubles", "Triple", "Quadruple" }, 0));
        }
    }

    /** Le générateur : appelé au début de chaque bloc (fil audio). trigger (orbite, son ou note, vélocité, écart en s). */
    struct Runner
    {
        int base = -1;          // index de « orbion » / « omon » (-1 : pas d'Orbitorium)
        int count = numOrbits, stride = numFields, globals = numGlobals; // batterie (16 orbites) ou synthé (8, mélodique)
        int extBase = -1, extStride = extDrumFields, extGlobals = extDrumGlobals; // v2 (-1 : réglages v1 seuls)
        int v3Base = -1;                                                           // v3 des synthés (-1 : absent)
        int v6Base = -1;                                                           // v6 des synthés : « Composition » (-1 : absent)
        int v7Base = -1, cmBase = -1;                                              // v7 : fin de phrase, « Joue » ; Mon motif A / B (synthés)
        int v8Base = -1, v8cBase = -1, v8nBase = -1;                                             // v8 : le cercle (synthés) ; 3 déc. : enchaînement
        bool mel = false;
        double freeT = 0.0;     // secondes depuis le départ de la lecture (orbites libres)
        bool wasPlaying = false;
        double doneQ = -1.0e18; // 2 déc. 2026 : jusqu'où les coups au tempo ont été joués (en noires)
        std::array<std::atomic<float>, numOrbits> phase {};   // position sur le tour (écran), -1 : muette
        std::array<std::atomic<float>, numOrbits> flash {};   // 1 au coup, puis retombe
        std::array<std::atomic<float>, melOrbits> lastNote {}; // dernière note jouée (mélodique, écran)
        std::atomic<bool> running { false };
        std::array<float, numOrbits> fl {};

        int ensBase = -1;       // 29 nov. 2026 : variation d'ensemble des batteries (-1 : absente)
        int keyBase = -1;       // 29 nov. 2026 : cycle des quintes des synthés (-1 : absent)
        int pathBase = -1;      // 29 nov. 2026 : ordre manuel des tonalités (5 cases, -1 : absent)
        Key curKey;             // tonalité du coup en cours (pendant trigger) ; noteOf() s'en sert
        int curAlt = 0;         // 30 nov. 2026 : altération du coup en cours (emprunt), en demi-tons ; noteOf() s'en sert
        float curLen = 1.0f;    // 30 nov. 2026 : durée du coup en cours (Hit::len) ; MelodicHost s'en sert
        std::atomic<int> keyShown { 0 }; // écran : décalage de la tonique × 100 + gamme
        /** 29 nov. 2026 : sur un synthé à accordage (Mycélium) dont la gamme n'a pas 12 degrés (Slendro, Pelog, 19 égaux…),
            une touche = un degré de l'accordage : l'orbite joue le degré lui-même (vrai gamelan), l'octave de l'Orbitorium
            vaut une période de l'accordage, tonique et changements de tonalité sont ramenés en degrés. */
        int noteOf (const float* g, int value) const noexcept
        {
            if (tunCount <= 0 || tunCount == 12) return std::clamp (melNoteKey (g, value, curKey) + curAlt, 0, 127);
            const auto shift = (int) std::lround ((std::clamp ((int) g[mgRoot], 0, 11) - tunRoot + curKey.add) * tunCount / 12.0);
            return std::clamp (60 + tunRoot + (std::clamp ((int) g[mgOct], 0, 8) - 4) * tunCount + shift + value, 0, 127);
        }
        int tunBase = -1, tunRootIdx = -1, tunCount = 0, tunRoot = 0; // accordage du synthé (-1 : sans accordage)
        FillPads fillPads;      // 30 nov. 2026 : sons du kit pour les fills d'ensemble
        void bind (const grv::engine::ModuleDesc& d)
        {
            base = d.indexOf ("orbion"); extBase = d.indexOf ("orbiseed"); ensBase = d.indexOf ("orbiensvar");
            v7Base = d.indexOf ("ob1fper");
            fillPads = fillPadsOf (d.padKinds, d.padNames);
        }
        void bindMelodic (const grv::engine::ModuleDesc& d)
        {
            base = d.indexOf ("omon"); count = melOrbits; stride = melFields; globals = melGlobals; mel = true;
            extBase = d.indexOf ("omprog"); extStride = extMelFields; extGlobals = extMelGlobals;
            v3Base = d.indexOf ("om1step");
            v6Base = d.indexOf ("omvoice");
            v7Base = d.indexOf ("om1fper"); cmBase = d.indexOf ("omcmalen"); v8Base = d.indexOf ("omcircle"); v8cBase = d.indexOf ("om1cchain"); v8nBase = d.indexOf ("om1cnote");
            keyBase = d.indexOf ("omkeymove");
            pathBase = d.indexOf ("omkp1");
            tunBase = d.indexOf ("tunsys");
            tunRootIdx = d.indexOf ("tunroot");
            for (auto& n : lastNote) n.store (-1.0f, std::memory_order_relaxed);
        }
        bool present() const noexcept { return base >= 0; }

        bool centreHit = false;     // le centre a frappé pendant le bloc (gravité)
        int centrePad = 0;

        /** Lit une orbite dans les réglages (v1 + v2). */
        Orb orbit (const float* p, int k) const noexcept
        {
            const auto* o = p + base + globals + k * stride;
            Orb b;
            b.k = k; b.mel = mel;
            b.hits = std::clamp ((int) std::lround (o[oHits]), 0, 16);
            b.value = (int) std::lround (o[oPad]);
            const auto li = std::clamp ((int) o[oLen], 0, lenFree);
            b.lq = lenQuarters (li);
            b.T = std::max (0.1, (double) o[oFree]);
            b.rot = std::clamp (o[oRot] / 100.0, 0.0, 1.0);
            b.vel = std::clamp (o[oVel] / 100.0, 0.0, 1.0);
            b.prob = std::clamp (o[oProb] / 100.0, 0.0, 1.0);
            b.back = o[oDir] > 0.5f;
            if (extBase >= 0)
            {
                const auto* e = p + extBase + extGlobals + k * extStride;
                b.grid = std::clamp ((int) e[xGrid], 0, 5);
                b.acc = std::clamp ((int) e[xAcc], 0, numAccents - 1);
                b.var = std::clamp ((int) e[xVar], 0, mel ? numMelVars - 1 : 6);
                b.phrase = phraseTours ((int) e[xPhrase]);
                b.motif = std::clamp ((int) e[xMotif], 0, mel ? numMotifs - 1 : numRhythmMotifs - 1);
                if (mel)
                {
                    b.amb = std::clamp ((int) std::lround (e[xAmb]), 1, 14);
                    b.mlen = std::clamp ((int) std::lround (e[xMlen]), 0, 16);
                    b.follow = std::clamp ((int) std::lround (e[xFollow]), 0, 3);
                }
            }
            if (mel && v3Base >= 0)
            {
                const auto* y = p + v3Base + k * v3MelFields;
                b.step = std::clamp ((int) y[yStep], 0, 3);
                b.shift = std::clamp ((int) std::lround (y[yShift]), 0, 15);
            }
            if (mel && v6Base >= 0)
            {
                const auto* z = p + v6Base + v6Globals + k * v6Fields;
                b.play = std::clamp ((int) z[zPlay], 0, 2);
                b.orn = std::clamp ((int) z[zOrn], 0, numOrns - 1);
                b.ornp = std::clamp (z[zOrnP] / 100.0, 0.0, 1.0);
                b.antic = std::clamp (z[zAntic] / 100.0, 0.0, 1.0);
            }
            if (v7Base >= 0)
            {
                const auto* w = p + v7Base + k * v7Fields;
                b.fper = finPeriodBars ((int) w[wPer]);
                b.fges = std::clamp ((int) w[wGes], 0, (mel ? (int) numMelGestures : (int) numDrumGestures) - 1);
                b.when = std::clamp ((int) w[wWhen], 0, numWhens - 1);
                b.fmot = std::clamp ((int) w[wMot], 0, (int) finMotifNames().size() - 1);
            }
            return b;
        }
        /** v8 : les réglages du cercle (synthés). */
        CircleSet circleSet (const float* p) const noexcept
        {
            CircleSet s;
            if (! mel || v8Base < 0) return s;
            const auto* g = p + v8Base;
            s.on = g[cgOn] > 0.5f;
            s.ret = std::clamp ((int) g[cgRet], 0, 3);
            static constexpr double cq[] { 4.0, 8.0, 2.0 };
            s.cycQ = cq[std::clamp ((int) g[cgLife], 0, 2)];
            if (v8cBase >= 0)
            {
                const auto* r = p + v8cBase + melOrbits * circChainFields;
                s.retF = std::clamp ((int) std::lround (r[0]), 0, numRetSteps + numCircFigs - 1);
                s.retL = std::clamp ((int) std::lround (r[1]), 0, numRetSteps + numCircFigs - 1);
            }
            for (int k = 0; k < melOrbits; ++k)
            {
                const auto* c = p + v8Base + circGlobals + k * circFields;
                s.mother[k] = std::clamp ((int) std::lround (c[cMother]), 0, melOrbits - 1);
                s.ans[k] = std::clamp ((int) std::lround (c[cAns]), 0, numCircAns - 1);
                s.place[k] = std::clamp ((int) std::lround (c[cPlace]), 0, 9);
                s.fig[k] = std::clamp ((int) std::lround (c[cFig]), 0, numCircFigs - 1);
                s.val[k] = std::clamp ((int) std::lround (c[cVal]), 0, 4);
                s.glide[k] = c[cGlide] > 0.5f;
                s.varb[k] = std::clamp ((int) std::lround (c[cVarB]), 0, numCircVarBs - 1);
                s.acc[k] = c[cAcc] > 0.5f;
                for (int i = 0; i < 8; ++i) s.life[k][i] = std::clamp ((int) std::lround (c[cLife + i]), 0, 2);
                s.vel[k] = std::clamp (p[base + globals + k * stride + oVel] / 100.0, 0.0, 1.0);
                s.seq[k][0] = s.fig[k]; s.aseq[k][0] = 0; s.vseq[k][0] = 0; s.nseq[k] = 1;
                if (v8cBase >= 0)
                {
                    const auto* q = p + v8cBase + k * circChainFields;
                    const auto* a = p + v8cBase + melOrbits * circChainFields + 2 + k * 3;   // « Répond à » 2e à 4e
                    s.chain[k] = circChainCells ((int) std::lround (q[0]));
                    for (int j = 1; j < 4; ++j)
                    {
                        // une étape compte si sa figure ou sa réponse est choisie ; sinon elle est sautée
                        const int f = (int) std::lround (q[j]) - 1;
                        const int an = (int) std::lround (a[j - 1]) - 1;
                        const int vv = v8nBase >= 0 ? (int) std::lround (p[v8nBase + melOrbits * 3 + k * 3 + (j - 1)]) : 0;   // 4 déc. : valeur de l'étape
                        const bool fOk = f >= 0 && f < numCircFigs, aOk = an >= 0 && an < numCircAns, vOk = vv > 0 && vv <= 5;
                        if (! fOk && ! aOk && ! vOk) continue;
                        s.seq[k][s.nseq[k]] = fOk ? f : s.fig[k];
                        s.aseq[k][s.nseq[k]] = aOk ? an + 1 : 0;
                        s.vseq[k][s.nseq[k]] = vOk ? vv : 0;
                        ++s.nseq[k];
                    }
                    s.valb[k] = std::clamp ((int) std::lround (q[4]), 0, 5);
                }
                s.noteSel[k] = 0; s.octSel[k] = 0; s.own[k] = false;
                if (v8nBase >= 0)
                {
                    s.noteSel[k] = std::clamp ((int) std::lround (p[v8nBase + 3 * k]), 0, 7);
                    s.octSel[k] = std::clamp ((int) std::lround (p[v8nBase + 3 * k + 1]), 0, 5) - 2;
                    s.own[k] = k > 0 && p[v8nBase + 3 * k + 2] > 0.5f;
                }
            }
            return s;
        }
        /** Le contexte commun (swing, gamme, accords, évolution). */
        Ctx context (const float* p, double ppq, double bpm) const noexcept
        {
            Ctx x;
            x.qps = std::clamp (bpm, 20.0, 400.0) / 60.0;
            x.swingQ = (std::clamp ((double) p[base + 1], 50.0, 75.0) / 100.0 - 0.5) * 0.5;
            x.ppqNow = ppq;
            if (mel)
            {
                const auto* g = p + base;
                x.scale = std::clamp ((int) g[mgScale], 0, (int) scales().size() - 1);
                x.scaleSize = scales()[(size_t) x.scale].n;
                x.scaleOnly = g[mgScaleOnly] > 0.5f;
            }
            if (extBase >= 0)
            {
                const auto* e = p + extBase;
                if (mel)
                {
                    x.prog = std::clamp ((int) e[egProg], 0, (int) progressions().size() - 1);
                    x.chordQ = chordQuarters ((int) e[egChord]);
                    x.chordPat = chordPatOf ((int) std::lround (e[egChord]));
                    x.evol = std::clamp (e[egEvol] / 100.0, 0.0, 1.0);
                    x.evolQ = evolQuarters ((int) e[egEvolPer]);
                    x.seed = (int) std::lround (e[egSeed]);
                }
                else x.seed = (int) std::lround (e[0]);
            }
            if (mel && v6Base >= 0)
            {
                const auto* z = p + v6Base;
                x.voice = std::clamp ((int) z[zgVoice], 0, numVoices - 1);
                x.sev = z[zgSeventh] > 0.5f;
                x.bassInv = z[zgBass] > 0.5f;
                x.form = std::clamp ((int) z[zgForm], 0, numForms - 1);
                x.borrow = std::clamp ((int) z[zgBorrow], 0, 2);
                x.accF = std::clamp (z[zgAccF] / 100.0, 0.0, 1.0);
                x.accT = std::clamp ((int) z[zgAccT], 0, 2);
            }
            if (mel && cmBase >= 0)
                for (int w = 0; w < 2; ++w)
                {
                    const auto* q = p + cmBase + w * (cmMax + 1);
                    x.cmLen[w] = std::clamp ((int) std::lround (q[0]), 1, cmMax);
                    for (int i = 0; i < cmMax; ++i) x.cm[w][i] = std::clamp ((int) std::lround (q[1 + i]), cmRest, 14);
                }
            if (! mel && ensBase >= 0)
            {
                const auto* e = p + ensBase;
                x.ensVar = std::clamp ((int) e[enVar], 0, numEnsVars - 1);
                x.ensBars = ensPhraseBars ((int) e[enPhrase]);
                x.ensCentre = e[enScope] > 0.5f;
                x.ensFirst = std::clamp ((int) e[enFirst], 0, 3);
                x.fp = fillPads;
            }
            return x;
        }

        template <typename Trigger>
        void run (const float* p, double ppq, bool playing, double bpm, int n, double sr, Trigger&& trigger0) noexcept
        {
            // 3 déc. 2026 : chaque note lancée est comptée pour relancer les LFO de la piste (Note, Un cycle…)
            auto trigger = [&] (int k, int value, float vel, double gapSec)
            {
                ++grv::engine::internalNoteStarts;
                grv::engine::internalNoteVel = std::max (grv::engine::internalNoteVel, vel);
                trigger0 (k, value, vel, gapSec);
            };
            centreHit = false;
            if (base < 0) return;
            const bool on = p[base] > 0.5f;
            running.store (on && playing, std::memory_order_relaxed);
            if (playing && ! wasPlaying) { freeT = 0.0; doneQ = -1.0e18; }
            wasPlaying = playing;
            const auto dt = (double) n / sr;
            const auto x = context (p, ppq, bpm);
            const auto dq = dt * x.qps;
            // 2 déc. 2026 : un coup n'est jamais joué deux fois ni sauté. Si la position donnée par l'hôte tremble d'un
            // bloc à l'autre (Akai Force), on repart de là où le bloc précédent s'est arrêté : un petit recul ne rejoue
            // rien, une petite avance joue tout de suite le bout manqué ; un vrai saut (plus d'une double) repart de là.
            if (! playing || std::abs (ppq - doneQ) > 0.25) doneQ = ppq;
            const double from = doneQ;
            const auto decay = std::exp (-dt / 0.12);
            // cycle des quintes : la tonalité du moment (au début du bloc), puis celle de chaque coup
            const int kMove = mel && keyBase >= 0 ? std::clamp ((int) p[keyBase], 0, numKeyMoves - 1) : 0;
            const double kPer = mel && keyBase >= 0 ? keyPerQuarters ((int) p[keyBase + 1]) : 32.0;
            // ordre manuel des tonalités (cases remplies) : il passe avant le changement automatique
            int slots[pathSlots] {};
            bool pathOn = false;
            if (mel && pathBase >= 0)
                for (int i = 0; i < pathSlots; ++i) { slots[i] = (int) std::lround (p[pathBase + i]); pathOn = pathOn || (slots[i] >= 1 && slots[i] <= 24); }
            const int tonic = mel ? std::clamp ((int) p[base + mgRoot], 0, 11) : 0;
            if (mel && tunBase >= 0)
            {
                const auto ts = std::clamp ((int) p[tunBase], 0, grv::synth::tuning::count - 1);
                tunCount = ts > 0 ? grv::synth::tuning::table (ts).count : 0;
                tunRoot = tunRootIdx >= 0 ? std::clamp ((int) p[tunRootIdx], 0, 11) : 0;
            }
            else tunCount = 0;
            auto keyNow = [&] (double q) { Key k; if (pathOn && pathKeyAt (slots, pathSlots, kPer, tonic, x.scale, q, k)) return k; return keyAt (kMove, kPer, x.seed, x.scale, q); };
            curKey = keyNow (ppq);
            if (mel) keyShown.store (curKey.add * 100 + curKey.scale, std::memory_order_relaxed);
            bool anySolo = false;
            for (int k = 0; k < count; ++k) anySolo = anySolo || p[base + globals + k * stride + oSolo] > 0.5f;
            centrePad = std::clamp ((int) p[base + globals + oPad], 0, 15);
            // v8 : le cercle (la fondamentale au tempo) remplace les orbites indépendantes
            const auto cs = circleSet (p);
            const bool circ = cs.on && orbit (p, 0).lq > 0.0;
            for (int k = 0; k < count; ++k)
            {
                const auto* o = p + base + globals + k * stride;
                const auto b = orbit (p, k);
                const bool audible = ! (o[oMute] > 0.5f) && (! anySolo || o[oSolo] > 0.5f);
                const bool tempo = b.lq > 0.0;
                const double L = tempo ? b.lq : b.T;
                const double c0 = tempo ? ppq / L : freeT / L;
                fl[(size_t) k] *= (float) decay;
                const auto frac = c0 - std::floor (c0);
                if (circ && k > 0)
                {
                    const double cf = ppq / cs.cycQ - std::floor (ppq / cs.cycQ);
                    phase[(size_t) k].store (on ? (float) cf : -1.0f, std::memory_order_relaxed);
                }
                else phase[(size_t) k].store (on && b.hits > 0 ? (float) (b.back ? 1.0 - frac : frac) : -1.0f, std::memory_order_relaxed);
                if (on && playing && b.hits > 0 && audible && ! circ)
                {
                    // fenêtre du bloc, en noires (au tempo) ou en secondes (libre) ; on regarde en arrière de quoi
                    // retrouver les petits coups ajoutés et le swing
                    const double a0 = tempo ? ppq : freeT, a1 = tempo ? ppq + dq : freeT + dt;
                    const double look = (0.13 + extraLookQ (b) + x.swingQ + ensLookBack (x.ensVar)) / (tempo ? 1.0 : x.qps);
                    const auto cFirst = std::max (0LL, (long long) std::floor ((a0 - look) / L) - 1);
                    const auto cLast = (long long) std::floor ((a1 + (extraAheadQ (b) + ensLookAhead (x.ensVar)) / (tempo ? 1.0 : x.qps)) / L);
                    for (auto c = cFirst; c <= cLast && c - cFirst < 512; ++c)
                        tourHits (b, x, c, [&] (const Hit& h) {
                            if (h.t < (tempo ? from : a0) - 1.0e-12 || h.t >= a1 - 1.0e-12) return;
                            if (kMove != kmNone || pathOn) curKey = keyNow (tempo ? h.t : ppq);
                            curAlt = h.alt; curLen = h.len;
                            trigger (k, h.value, h.vel, h.gapSec);
                            fl[(size_t) k] = 1.0f;
                            if (k == 0) centreHit = true;
                            if (mel && k < melOrbits) lastNote[(size_t) k].store ((float) noteOf (p + base, h.value), std::memory_order_relaxed); // la touche jouée (accordage compris)
                        });
                }
                flash[(size_t) k].store (fl[(size_t) k], std::memory_order_relaxed);
            }
            // v8 : les notes du cercle (la fondamentale et ses anneaux), cycle de vie par cycle de vie
            if (circ && on && playing)
            {
                const auto f = orbit (p, 0);
                Orb ownOrbs[melOrbits];
                for (int k = 0; k < melOrbits && k < count; ++k) ownOrbs[k] = k == 0 ? f : orbit (p, k);
                const double a1 = ppq + dq;
                bool aud[melOrbits] {};
                for (int k = 0; k < melOrbits && k < count; ++k)
                {
                    const auto* o = p + base + globals + k * stride;
                    aud[k] = ! (o[oMute] > 0.5f) && (! anySolo || o[oSolo] > 0.5f);
                }
                const auto y0 = std::max (0LL, (long long) std::floor ((from - 2.0) / cs.cycQ));
                const auto y1 = (long long) std::floor ((a1 + 0.5) / cs.cycQ);
                for (auto y = y0; y <= y1 && y - y0 < 64; ++y)
                    circleNotes (f, x, cs, y, [&] (int k, const Hit& h) {
                        if (k < 0 || k >= melOrbits || ! aud[k] || h.t < from - 1.0e-12 || h.t >= a1 - 1.0e-12) return;
                        if (kMove != kmNone || pathOn) curKey = keyNow (h.t);
                        curAlt = h.alt; curLen = h.len;
                        trigger (k, h.value, h.vel, h.gapSec);
                        fl[(size_t) k] = 1.0f;
                        flash[(size_t) k].store (1.0f, std::memory_order_relaxed);
                        if (k == 0) centreHit = true;
                        lastNote[(size_t) k].store ((float) noteOf (p + base, h.value), std::memory_order_relaxed);
                    }, ownOrbs);
            }
            // variation d'ensemble : roulement final et son du premier temps (pas en solo)
            if (on && playing && ! mel && ensBase >= 0 && ! anySolo && (ensHasFill (x.ensVar) || x.ensFirst == efPad || x.ensFirst == efBoth))
            {
                const auto* e = p + ensBase;
                ensembleHits (x, std::clamp ((int) e[enRollPad], 0, 15), std::clamp ((int) e[enFirstPad], 0, 15), from, std::max (from, ppq + dq),
                              [&] (const Hit& h) { trigger (-1, h.value, h.vel, h.gapSec); });
            }
            if (playing) { freeT += dt; doneQ = std::max (doneQ, ppq + dq); }
        }

        /** Gravité (0..1) : part de baisse des autres sons après un coup du centre. */
        double gravity (const float* p) const noexcept { return base < 0 ? 0.0 : std::clamp (p[base + 2] / 100.0, 0.0, 1.0); }

        /** Écran : en marche, puis 16 positions (−1 : muette), puis 16 éclats ; 33 valeurs (mélodique : + 8 notes, puis la
            tonalité en cours : décalage de la tonique et gamme ; 43 valeurs). */
        int status (float* out, int max) const noexcept
        {
            if (base < 0 || max < 33) return 0;
            out[0] = running.load (std::memory_order_relaxed) ? 1.0f : 0.0f;
            for (int k = 0; k < numOrbits; ++k)
            {
                out[1 + k] = k < count ? phase[(size_t) k].load (std::memory_order_relaxed) : -1.0f;
                out[17 + k] = k < count ? flash[(size_t) k].load (std::memory_order_relaxed) : 0.0f;
            }
            if (! mel || max < 33 + melOrbits + 2) return 33;
            for (int k = 0; k < melOrbits; ++k) out[33 + k] = lastNote[(size_t) k].load (std::memory_order_relaxed);
            // 29 nov. 2026 : la tonalité en cours (cycle des quintes) : décalage de la tonique, gamme
            const auto ks = keyShown.load (std::memory_order_relaxed);
            const auto kadd = (int) std::lround (ks / 100.0);
            out[33 + melOrbits] = (float) kadd;
            out[34 + melOrbits] = (float) (ks - kadd * 100);
            return 35 + melOrbits;
        }
    };

    /** Orbitorium mélodique joué par un instrument (29 nov. 2026 : commun à tous les synthés, repris de Good Doctor 2).
        - Les notes des orbites sont tenues le temps de leur durée (une part de l'écart jusqu'au coup suivant).
        - Quand l'arpège de la piste est en marche, elles passent par un arpège aux mêmes réglages : chaque orbite tient
          sa note, l'arpège joue les notes tenues (le clavier et le séquenceur gardent l'arpège de la piste, à part).
        L'instrument appelle bind() (sa description), setPosition() à chaque bloc du moteur, et run() avant de rendre
        chaque petit bloc (64 échantillons au plus), avec ses réglages ; run() joue par les fonctions données. */
    struct MelodicHost
    {
        Runner r;
        struct Held { int note = -1; double left = 0.0; };
        std::array<Held, 16> held {};
        double ppq = 0.0;
        bool playing = false, arpOn = false, any = false;
        grv::engine::Arpeggiator arp;
        int arpI = -1, arpOnI = -1, arpStepsI = -1;

        void bind (const grv::engine::ModuleDesc& d)
        {
            r.bindMelodic (d);
            arpI = d.indexOf ("arp_mode"); arpOnI = d.indexOf ("arp_on");
            arpStepsI = arpI >= 0 && d.indexOf ("arp_steps") == arpI + 6 ? arpI + 6 : -1;
        }
        bool present() const noexcept { return r.present(); }
        void setPosition (double q, bool pl) noexcept { ppq = q; playing = pl; }
        void reset() noexcept { for (auto& h : held) h = {}; arp.clear(); arpOn = false; any = false; }
        /** Faut-il appeler run() ? (en marche, ou des notes à relâcher) */
        bool needed (const float* p) const noexcept { return present() && (p[r.base + mgOn] > 0.5f || any || arpOn); }
        /** Écran : celui de l'instrument (own valeurs) au début, celui de l'Orbitorium à partir de la valeur 64. */
        static constexpr int statusAt = 64;
        int status (float* out, int max, int own = 0) const noexcept
        {
            if (! present() || own > statusAt || max < statusAt + 35 + melOrbits) return own;
            for (int k = std::max (0, own); k < statusAt; ++k) out[k] = 0.0f;
            return statusAt + r.status (out + statusAt, max - statusAt);
        }

        template <typename On, typename Off>
        void run (const float* p, int n, double sr, double bpm, On&& noteOn, Off&& noteOff) noexcept
        {
            if (! present()) return;
            const auto dt = (double) n / sr;
            const bool arpWanted = arpI >= 0 && p[arpI] >= 0.5f && (arpOnI < 0 || p[arpOnI] >= 0.5f);
            auto hold = [&] (int note, float vel) { if (arpOn) arp.noteOn (note, vel, false); else noteOn (note, vel); };
            auto drop = [&] (int note) { if (arpOn) arp.noteOff (note); else noteOff (note); };
            if (arpWanted != arpOn)
            {
                // l'arpège vient d'être mis en marche ou coupé : les notes tenues repartent de l'autre côté
                for (auto& h : held) if (h.note >= 0) { drop (h.note); h = {}; }
                if (arpOn) arp.flush ([&] (int note) { noteOff (note); });
                arpOn = arpWanted;
            }
            for (auto& h : held)
                if (h.note >= 0) { h.left -= dt; if (h.left <= 0.0) { drop (h.note); h = {}; } }
            const auto* g = p + r.base;
            const bool on = g[mgOn] > 0.5f;
            if (! (on && playing))
                for (auto& h : held) if (h.note >= 0) { drop (h.note); h = {}; }
            const auto qps = std::clamp (bpm, 20.0, 400.0) / 60.0;
            r.run (p, ppq, playing, bpm, n, sr, [&] (int k, int value, float vel, double gapSec) {
                const auto* o = g + melGlobals + k * melFields;
                const auto note = r.noteOf (g, value); // 29 nov. 2026 : dans la tonalité du moment (cycle des quintes)
                // 30 nov. 2026 : durée réglée par le générateur (accents sur la durée, notes liées, accord court)
                const auto lm = r.curLen;
                const auto len = std::clamp (lm < 0.0f ? gapSec * (double) -lm : gapSec * o[numFields] / 100.0 * (double) lm, 0.02, 8.0);
                for (auto& w : held) if (w.note == note) { drop (note); w = {}; } // la même note repart
                size_t slot = 0;
                for (size_t i = 0; i < held.size(); ++i) { if (held[i].note < 0) { slot = i; break; } if (held[i].left < held[slot].left) slot = i; }
                if (held[slot].note >= 0) drop (held[slot].note);
                hold (note, std::max (0.05f, vel));
                held[slot] = { note, len };
            });
            if (arpOn)
            {
                static constexpr double rates[] { 1.0, 0.5, 1.0 / 3.0, 0.25, 1.0 / 6.0, 0.125, 0.75, 1.0 / 12.0 };
                const float* q = p + arpI;
                grv::engine::Arpeggiator::Settings s;
                s.mode = (int) q[0];
                s.octaves = (int) std::lround (q[1]);
                s.stepQuarters = rates[std::clamp ((int) q[2], 0, 7)];
                s.gate = q[3] / 100.0;
                s.hold = false; // les orbites tiennent leurs notes elles-mêmes (le maintien de la piste reste au clavier)
                s.swing = q[5] / 100.0;
                if (arpStepsI >= 0) { s.steps = (int) std::lround (p[arpStepsI]); s.transpose = p + arpStepsI + 1; s.velocity = p + arpStepsI + 17; }
                arp.process (s, ppq, playing && on, qps / sr, n, [&] (int note, float vel) { noteOn (note, vel); }, [&] (int note) { noteOff (note); });
            }
            any = false;
            for (const auto& h : held) any = any || h.note >= 0;
            ppq += dt * qps;
        }
    };

    /** Réglages de l'Orbitorium des batteries, toutes versions, à la FIN d'une description (29 nov. 2026 : toutes les
        boîtes à rythmes). */
    inline void addDrumAll (grv::engine::ModuleDesc& m) { addParams (m); addParamsV2 (m); addParamsV3 (m); addParamsV4 (m); }

    /** Orbitorium des batteries joué par un instrument qui n'est pas une DrumKit (Micro Tonnerre, DFAM, Kick Forge) :
        l'instrument appelle bind(), setPosition() et run() au début de chaque bloc ; run() déclenche par hit (pad,
        vélocité). Gravité : gain() pour les sons autres que celui du centre. */
    struct DrumHost
    {
        Runner r;
        double ppq = 0.0, grav = 0.0;
        bool playing = false;
        void bind (const grv::engine::ModuleDesc& d) { r.bind (d); }
        bool present() const noexcept { return r.present(); }
        void setPosition (double q, bool pl) noexcept { ppq = q; playing = pl; }
        int status (float* out, int max) const noexcept { return r.status (out, max); }
        template <typename Hit>
        void run (const float* p, int n, double sr, double bpm, Hit&& hit) noexcept
        {
            runK (p, n, sr, bpm, [&] (int, int pad, float v, double) { hit (pad, v); });
        }
        /** 12 déc. 2026 : comme run(), avec l'orbite (0 à 15 ; 200 et plus : variation d'ensemble) et l'écart jusqu'au
            coup suivant (s) : l'Orbitorium des découpes en a besoin pour ses jeux par orbite. */
        template <typename Hit>
        void runK (const float* p, int n, double sr, double bpm, Hit&& hit) noexcept
        {
            if (! present()) return;
            r.run (p, ppq, playing, bpm, n, sr, [&] (int k, int pad, float v, double gap) { hit (k, std::clamp (pad, 0, 15), v, gap); });
            ppq += n / sr * std::clamp (bpm, 20.0, 400.0) / 60.0;
            if (r.centreHit) grav = 1.0;
            grav *= std::exp (-(double) n / (sr * 0.15));
        }
        /** Gain d'un son (gravité : les autres sons baissent un instant après un coup du centre). */
        float gain (const float* p, int pad) const noexcept { return present() && pad != r.centrePad ? 1.0f - (float) (r.gravity (p) * grav) : 1.0f; }
    };

    //==========================================================================================================
    // 12 déc. 2026 (idée d'Henrico) : Orbitorium des DÉCOUPES (Cutsample, puis la Pieuvre). Chaque orbite joue une
    // découpe ; ses « jeux » changent la façon dont elle est jouée. Réglages à la FIN (après addDrumAll), par orbite
    // dans cet ordre (positions figées) ; valeurs par défaut : la découpe de l'orbite jouée normalement.
    namespace slice
    {
        enum Field { mode = 0, rev, speed, tune, tuneRnd, gate, stutter, fx, numFields };
        enum Field2 { startOfs = 0, startRnd, endOfs, endRnd, numFields2 };  // 12 déc. 2026, après-midi : début et fin de la découpe
        inline const std::vector<std::string>& modeNames() { static const std::vector<std::string> n { "Fixe", "Suite", "Hasard fig\xC3\xA9", "Ordre m\xC3\xA9lang\xC3\xA9" }; return n; }
        inline const std::vector<std::string>& revNames() { static const std::vector<std::string> n { "Normal", "\xC3\x80 l'envers", "Altern\xC3\xA9", "Hasard fig\xC3\xA9" }; return n; }
        inline const std::vector<std::string>& speedNames() { static const std::vector<std::string> n { "\xC3\x97" "1", "\xC3\x97" "0,5", "\xC3\x97" "0,75", "\xC3\x97" "2", "Freinage" }; return n; }
        inline double speedMul (int v) noexcept { static constexpr double m[5] { 1.0, 0.5, 0.75, 2.0, 1.0 }; return m[std::clamp (v, 0, 4)]; }
        inline const std::vector<std::string>& stutterNames() { static const std::vector<std::string> n { "Aucun", "\xC3\x97" "2", "\xC3\x97" "3", "\xC3\x97" "4" }; return n; }
        inline const std::vector<std::string>& fxNames() { static const std::vector<std::string> n { "Oui", "Non", "Hasard fig\xC3\xA9" }; return n; }
    }
    inline void addSliceParams (grv::engine::ModuleDesc& m)
    {
        using grv::engine::P; using grv::engine::C; using grv::engine::I;
        m.params.push_back (I ("orbislseed", "Orbitorium graine des d\xC3\xA9" "coupes", "", 0, 999, 0));
        for (int k = 0; k < numOrbits; ++k)
        {
            const auto id = "ob" + std::to_string (k + 1);
            const auto nm = k == 0 ? std::string ("Centre ") : "Orbite " + std::to_string (k) + " ";
            m.params.push_back (C (id + "slmode", nm + "d\xC3\xA9" "coupe jou\xC3\xA9" "e", slice::modeNames(), 0));
            m.params.push_back (C (id + "slrev", nm + "sens de lecture", slice::revNames(), 0));
            m.params.push_back (C (id + "slspd", nm + "vitesse", slice::speedNames(), 0));
            m.params.push_back (I (id + "sltune", nm + "transposition", "dt", -12, 12, 0));
            m.params.push_back (I (id + "slrnd", nm + "transposition au hasard", "dt", 0, 12, 0));
            m.params.push_back (P (id + "slgate", nm + "porte", "%", 5, 100, 100));
            m.params.push_back (C (id + "slstut", nm + "b\xC3\xA9gaiement", slice::stutterNames(), 0));
            m.params.push_back (C (id + "slfx", nm + "effets de piste", slice::fxNames(), 0));
        }
        // 12 déc. 2026, après-midi (Henrico) : début et fin de la découpe déplacés, fixes et au hasard figé (chaque
        // coup et chaque répétition du bégaiement tirent les leurs ; à l'envers, la fin devient l'attaque). Ajoutés
        // après les précédents (positions figées).
        for (int k = 0; k < numOrbits; ++k)
        {
            const auto id = "ob" + std::to_string (k + 1);
            const auto nm = k == 0 ? std::string ("Centre ") : "Orbite " + std::to_string (k) + " ";
            m.params.push_back (P (id + "slofs", nm + "d\xC3\xA9" "but d\xC3\xA9" "plac\xC3\xA9", "%", 0, 90, 0));
            m.params.push_back (P (id + "slorn", nm + "d\xC3\xA9" "but au hasard", "%", 0, 90, 0));
            m.params.push_back (P (id + "slefs", nm + "fin d\xC3\xA9" "plac\xC3\xA9" "e", "%", 0, 90, 0));
            m.params.push_back (P (id + "slern", nm + "fin au hasard", "%", 0, 90, 0));
        }
    }

    /** Réglages de l'Orbitorium mélodique, toutes versions, à la FIN d'une description (synthés). */
    inline void addMelodicAll (grv::engine::ModuleDesc& m) { addMelodicParams (m); addMelodicParamsV2 (m); addMelodicParamsV3 (m); addMelodicParamsV4 (m); addMelodicParamsV5 (m); addMelodicParamsV6 (m); addMelodicParamsV7 (m); addMelodicParamsV8 (m); }
}
