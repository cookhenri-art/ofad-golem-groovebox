/*
    Groovebox — OFAD — AGPL-3.0-or-later

    « Mycélium » — instrument inventé pour GOLEM (28 nov. 2026). Ni soustractif, ni FM classique, ni table d'ondes :
    le son naît d'une ÉTINCELLE qui traverse trois CHAMBRES imbriquées (des délais dans des délais), et des
    GESTES bougent plusieurs réglages à la fois par des liens.
      - ÉTINCELLE (deux au choix, A et B, et leur dosage) : frappes (clic, frappe, pincé, goutte, zap), sons tenus
        (souffle, archet, grain de table d'ondes), pluies (crépitement, rafale au tempo) et sources vivantes
        (spores tirées de la mémoire, échantillon ou piste précédente) ; couleur, force, durée, dureté, enveloppe
        (sur l'étincelle tenue ; sur le son entier quand l'étincelle est une frappe, depuis le 29 nov. 2026) ;
      - TROIS CHAMBRES : la chambre 1 est dans la boucle de la chambre 2, elle-même dans la boucle de la chambre 3
        (la réinjection des chambres 2 et 3 revient à l'entrée de la chambre 1). Temps libre, calé sur la note jouée
        (la chambre chante la note) ou au tempo : la même chambre est corde, résonateur ou écho. Dans chaque boucle :
        filtre, phaser lent, diffusion (réverbération), transposition, saturation ; Étirer (la résonance dure plus
        longtemps, sans changer la hauteur), Geler (la boucle tourne seule) ; décalage gauche / droite en sortie ;
      - FM ENTRE LES CHAMBRES (facultative, coupée par défaut) : la sortie d'une chambre fait bouger le temps de la
        suivante (1 → 2, 2 → 3, 3 → 1). L'indice suit l'énergie de la chambre qui module, la Douceur filtre le
        modulateur, la réinjection de la chambre modulée baisse quand l'indice monte (le son reste lisible) ;
      - GÉNÉRATIONS : à chaque tour de la boucle choisie, une mutation (transposer, filtrer, raccourcir, retourner,
        saturer) dont l'ampleur suit une loi au choix (cinq lois) ; la FM peut aussi changer d'un tour à l'autre ;
      - VOIX INTRIQUÉES : les notes d'un accord s'échangent de l'énergie (vibration par sympathie) ;
      - MÉMOIRE : le son joué laisse une trace que les notes suivantes traversent (Trace, Récolte, Vider) ;
      - 16 GESTES : chacun bouge jusqu'à quatre réglages par des liens (ensemble, conservation, seuil, cycle),
        tous modifiables ;
      - L'ORB : le principe de celui de Croc Glacé (orbite, sous-orbite, orbe 3, physique), avec un geste dans chaque
        coin ; ORB X / Y et l'orbe 3 sont des sources (six routes directes et matrice) ;
      - SORTIE : distorsion (lampe, écrêtage, repli, grain, fuzz, granulaire) avant, entre ou après un double filtre
        A et B (série, parallèle, stéréo, morph ; 8 types, drive dans le filtre, enveloppe, suivi clavier, suiveur
        d'amplitude), phaser, largeur stéréo, limiteur de sécurité ;
      - le reste comme les autres synthés : matrice de modulation, macros, arpégiateur à pas, poly / mono / legato /
        unisson, glissé.

    Choix de modèle (latence nulle, rien d'alloué dans le rendu) : lignes à retard en puissance de deux lues en
    interpolation d'Hermite ; réglages des chambres recalculés tous les 16 échantillons, temps lissé à l'échantillon ;
    saturation à gain unité aux petits signaux dans les boucles (la boucle ne s'emballe pas) et écrêtage doux à
    l'écriture ; une voix se tait après sa Queue (−80 dB) ou quand elle est silencieuse depuis 0,3 s après le
    relâchement. Mémoire des voix : 6,25 s de lignes par voix (0,25 + 2 + 4 s).
*/

#pragma once

#include "CrocGlace.h" // ORB (formes, bruit lisse), tables d'ondes, phaser et stéréo de Croc Glacé
#include "../synth/Tuning.h"

#include <atomic>
#include <memory>

namespace grv::instruments
{

using namespace grv::engine;
using namespace grv::synth;

namespace myc
{
    constexpr int numSparks = 12, numChambers = 3, numGestes = 16, linksPerGeste = 4, linkStride = 4, numRoutes = 6,
                  numCorners = 4, numOrbOuts = 8, memSeconds = 4, laws = 5;
    // 28 nov. 2026 (après-midi) : mouvement de la note, comme Croc Glacé — 8 LFO et 4 couloirs de 32 pas
    constexpr int numLfos = 8, numLanes = 4, laneSteps = 32, lfoStride = 7, laneHead = 15, laneStride = laneHead + laneSteps * 2, numFmRatios = 13;

    enum Spark { skClic = 0, skFrappe, skPince, skGoutte, skZap, skSouffle, skArchet, skGrain, skCrepit, skRafale, skSpores, skSample };
    enum ChField { cMode = 0, cTime, cPitch, cFine, cDiv, cFb, cVerb, cOffset, cShift, cSat, cPhaser, cPhRate, cFType, cCut, cRes, cStretch, cFreeze, cLevel, numChFields };
    enum FiltField { fType = 0, fCut, fRes, fDrive, fEnv, fKey, fFollow, numFiltFields };
    enum LinkField { lDst = 0, lKind, lAmt, lTh };

    enum Slot
    {
        vMode = 0, voices, uniVoices, uniDetune, glide, tune, level, velAmp, spreadAmt, tailMs,
        spA, spB, spMix, spColor, spForce, spLen, spHard, spDensity, spSync, spPulses, spNoise, spSrc, spBow, spRafMode,
        spRafBase,                                             // rafale dessinée : 16 pas
        sA = spRafBase + 16, sD, sS, sR,
        tunSys, tunRoot, tunRef,                               // accordage
        chBase,                                                // 3 × numChFields
        fm12 = chBase + numChambers * numChFields, fm23, fm31, fmSoft, fmBreath, fmGen,
        genOn, genLaw, genMut, genAmt, genCh, genLen, genChaos,
        intric, memAmt, memTrace, memHold, memClear, memLen,
        gBase,                                                 // 16 gestes
        odType = gBase + numGestes, odPlace, odDrive, odMix,
        ofRoute, ofBal, faBase,                                // filtre A puis filtre B
        fbBase = faBase + numFiltFields, ofEnvA = fbBase + numFiltFields, ofEnvD,
        phMix, phRate, phDepth, phFb, phFreq, stWidth,
        orbOn, o1Shape, o1Dir, o1Sync, o1Rate, o1Size, o1Rot, o1Chaos,
        o2Shape, o2Size, o2Ratio, o2Dir, o2Phase,
        o3Shape, o3Size, o3Ratio, o3Dir, o3Phase,
        orbPhys, orbSpring, orbDamp, orbBounce, orbRetrig,
        morphOn, morphAmt, morphX, morphY, kA, kB, kC, kD,
        routeBase,                                             // 6 × : source, destination, quantité
        linkBase = routeBase + numRoutes * 3,                  // 16 gestes × 4 liens × (cible, sorte, quantité, seuil)
        // 28 nov. 2026 (après-midi, retours d'essais) : ajoutés après les liens
        smpGain = linkBase + numGestes * linksPerGeste * linkStride, smpAuto,  // échantillon de l'étincelle : gain, niveau auto
        feS, feR, feAmt,                                       // enveloppe Filtre (attaque et déclin : ofEnvA, ofEnvD)
        peA, peD, peS, peR, peAmt,                             // enveloppe Hauteur
        fmMode, fmR12, fmR23, fmR31,                           // FM : accordée / sauvage, rapports
        vie,                                                   // défauts de la note (dérive, flottement, tension)
        lfoBase,                                               // 8 LFO × (forme, synchro, vitesse, quantité, marches, départ, phase)
        laneBase = lfoBase + numLfos * lfoStride,              // 4 couloirs × (en-tête 15, puis 32 pas × (LFO, niveau))
        numSlots = laneBase + numLanes * laneStride
        // puis la modulation commune (matrice, macros, arpège)
    };
    enum LfoField { lfShape = 0, lfSync, lfRate, lfAmt, lfSteps, lfRetrig, lfPhase };
    enum LaneField { lnOn = 0, lnLen, lnDiv, lnDir, lnMode, lnSwing, lnSmooth, lnQuant, lnCurve, lnFold, lnJitter, lnDst, lnAmt, lnSrc, lnMotif };
    constexpr int linkAt (int g, int l, int f) noexcept { return linkBase + (g * linksPerGeste + l) * linkStride + f; }

    /** Cibles des liens des gestes et des routes de l'ORB. */
    enum ChDest { xTime = 0, xFb, xVerb, xShift, xSat, xPhaser, xCut, xRes, xStretch, xOffset, xLevel, xFreeze, numChDest };
    enum Dest
    {
        dNone = 0, dPitch, dSpColor, dSpForce, dSpMix, dSpDensity, dSpLen,
        dChBase,                                               // 3 × numChDest
        dFm12 = dChBase + numChambers * numChDest, dFm23, dFm31, dGenAmt, dIntric, dMem,
        dFaCut, dFaRes, dFaDrive, dFbCut, dFbRes, dFbDrive, dOfBal, dOdDrive, dOdMix, dPhMix, dVol, dTail,
        // 1er déc. 2026 (retour d'Henrico : « l'enveloppe Filtre dans la chambre 1 donne des sons méchants, à bouger
        // avec les gestes et l'ORB, et à mettre sur les autres chambres ») : à la FIN (projets convertis, format 24)
        dFeAmt1, dFeAmt2, dFeAmt3,
        numDests
    };
    constexpr int dch (int c, int f) noexcept { return dChBase + c * numChDest + f; }
    enum LinkKind { lkTogether = 0, lkConserve, lkThreshold, lkCycle };

    inline const std::vector<std::string>& sparkNames()
    {
        static const std::vector<std::string> n { "Clic", "Frappe", "Pinc\xC3\xA9", "Goutte", "Zap", "Souffle", "Archet", "Grain",
                                                  "Cr\xC3\xA9pitement", "Rafale", "Spores", "\xC3\x89" "chantillon / piste" };
        return n;
    }
    inline const std::vector<std::string>& gesteNames()
    {
        static const std::vector<std::string> n { "Mati\xC3\xA8re", "Tension", "Distance", "Chaos", "Respiration", "\xC3\x89tirement", "Liquide",
                                                  "\xC3\x89lectrique", "Organique", "Squelch", "Zap", "Tourbillon", "Cristal", "Grondement", "Glitch", "Cloche" };
        return n;
    }
    /** Noms affichés des lois de croissance (noms de produit). */
    inline const std::vector<std::string>& lawNames()
    {
        static const std::vector<std::string> n { "Foug\xC3\xA8re", "Lichen", "Racines", "Orage", "Sentier" };
        return n;
    }
    inline const std::vector<std::string>& destNames()
    {
        static const std::vector<std::string> v = []
        {
            std::vector<std::string> n { "Aucune", "Hauteur", "\xC3\x89tincelle couleur", "\xC3\x89tincelle force", "\xC3\x89tincelle A \xE2\x86\x92 B",
                                         "\xC3\x89tincelle densit\xC3\xA9", "\xC3\x89tincelle dur\xC3\xA9" "e" };
            static const char* f[numChDest] { "temps", "r\xC3\xA9injection", "r\xC3\xA9verb", "transposition", "saturation", "phaser", "coupure",
                                               "r\xC3\xA9sonance", "\xC3\xA9tirer", "d\xC3\xA9" "calage", "niveau", "geler" };
            for (int c = 0; c < numChambers; ++c)
                for (int k = 0; k < numChDest; ++k) n.push_back ("Chambre " + std::to_string (c + 1) + " " + f[k]);
            for (const char* s : { "FM 1 \xE2\x86\x92 2", "FM 2 \xE2\x86\x92 3", "FM 3 \xE2\x86\x92 1", "G\xC3\xA9n\xC3\xA9rations quantit\xC3\xA9", "Intrication", "M\xC3\xA9moire",
                                   "Filtre A coupure", "Filtre A r\xC3\xA9sonance", "Filtre A drive", "Filtre B coupure", "Filtre B r\xC3\xA9sonance", "Filtre B drive",
                                   "Balance A \xE2\x86\x94 B", "Distorsion drive", "Distorsion m\xC3\xA9lange", "Phaser m\xC3\xA9lange", "Volume", "Queue",
                                   "Env. filtre \xE2\x86\x92 chambre 1", "Env. filtre \xE2\x86\x92 chambre 2", "Env. filtre \xE2\x86\x92 chambre 3" })
                n.push_back (s);
            return n;
        }();
        return v;
    }
    /** Cibles des couloirs : les cibles des liens, puis les 16 gestes. */
    inline const std::vector<std::string>& laneDestNames()
    {
        static const std::vector<std::string> v = []
        {
            auto n = destNames();
            for (const auto& g : gesteNames()) n.push_back ("Geste " + g);
            return n;
        }();
        return v;
    }
    /** Rapports de la FM accordée (modulateur / chambre modulée). « Chambres » : la hauteur réelle de la chambre qui module. */
    inline const std::vector<std::string>& fmRatioNames()
    {
        static const std::vector<std::string> n { "Chambres (hauteurs r\xC3\xA9" "elles)", "1:1", "2:1", "3:1", "4:1", "1:2", "3:2", "4:3", "5:4", "5:2", "7:2",
                                                  "\xE2\x88\x9A" "2 (m\xC3\xA9tal)", "\xCF\x80 (m\xC3\xA9tal)" };
        return n;
    }
    inline double fmRatio (int k) noexcept
    {
        static constexpr double r[numFmRatios] { 0.0, 1.0, 2.0, 3.0, 4.0, 0.5, 1.5, 4.0 / 3.0, 1.25, 2.5, 3.5, 1.41421356237, 3.14159265359 };
        return r[std::clamp (k, 0, numFmRatios - 1)];
    }
    inline const std::vector<std::string>& filterNames()
    {
        static const std::vector<std::string> n { "Passe-bas 12", "Passe-bas 24", "Passe-bande", "Passe-haut", "Coupe-bande", "Peigne", "Formant", "Acide" };
        return n;
    }

    /** Sources propres offertes à la matrice (après les macros). */
    enum Extra { exOrbX = 0, exOrbY, exO3X, exO3Y, exEn1, exEn2, exEn3, exGen, exLane1, numExtras = exLane1 + numLanes };
    inline std::vector<std::string> extraNames()
    {
        return { "ORB X", "ORB Y", "Orbe 3 X", "Orbe 3 Y", "\xC3\x89nergie chambre 1", "\xC3\x89nergie chambre 2", "\xC3\x89nergie chambre 3", "G\xC3\xA9n\xC3\xA9ration",
                 "Couloir 1", "Couloir 2", "Couloir 3", "Couloir 4" };
    }

    /** Liens d'usine des 16 gestes : cible, sorte, quantité (%), seuil (%). */
    struct LinkDef { int dst, kind; float amt, th; };
    inline const std::array<std::array<LinkDef, linksPerGeste>, numGestes>& gesteLinks()
    {
        using L = LinkDef;
        static const std::array<std::array<LinkDef, linksPerGeste>, numGestes> g { {
            { { L { dSpColor, lkTogether, 90, 0 }, L { dch (0, xCut), lkTogether, 70, 0 }, L { dch (0, xStretch), lkTogether, 50, 0 }, L { dSpMix, lkTogether, 100, 0 } } },   // Matière (glisse de l'étincelle A vers B)
            { { L { dch (0, xFb), lkTogether, 40, 0 }, L { dch (0, xRes), lkTogether, 60, 0 }, L { dch (0, xSat), lkThreshold, 60, 50 }, L { dFaRes, lkTogether, 30, 0 } } },         // Tension
            { { L { dch (2, xLevel), lkTogether, 80, 0 }, L { dch (1, xVerb), lkTogether, 70, 0 }, L { dch (2, xVerb), lkTogether, 60, 0 }, L { dch (0, xLevel), lkConserve, 50, 0 } } }, // Distance
            { { L { dGenAmt, lkTogether, 90, 0 }, L { dSpDensity, lkTogether, 50, 0 }, L { dFm31, lkThreshold, 50, 60 }, L { dch (2, xOffset), lkTogether, 60, 0 } } },               // Chaos
            { { L { dch (1, xPhaser), lkTogether, 60, 0 }, L { dch (0, xCut), lkConserve, 40, 0 }, L { dTail, lkTogether, 50, 0 }, L { dch (1, xFb), lkTogether, 30, 0 } } },          // Respiration
            { { L { dch (0, xStretch), lkTogether, 90, 0 }, L { dch (1, xStretch), lkTogether, 70, 0 }, L { dch (2, xTime), lkTogether, 40, 0 }, L { dTail, lkTogether, 70, 0 } } },   // Étirement
            { { L { dch (1, xPhaser), lkTogether, 80, 0 }, L { dch (0, xCut), lkTogether, 40, 0 }, L { dch (1, xVerb), lkTogether, 40, 0 }, L { dSpColor, lkConserve, 30, 0 } } },     // Liquide
            { { L { dFm12, lkThreshold, 80, 30 }, L { dFm23, lkThreshold, 60, 50 }, L { dOdDrive, lkTogether, 60, 0 }, L { dch (0, xSat), lkTogether, 50, 0 } } },                    // Électrique
            { { L { dIntric, lkTogether, 80, 0 }, L { dMem, lkTogether, 60, 0 }, L { dch (1, xOffset), lkTogether, 40, 0 }, L { dGenAmt, lkTogether, 30, 0 } } },                      // Organique
            { { L { dch (0, xRes), lkTogether, 90, 0 }, L { dFaRes, lkTogether, 70, 0 }, L { dch (0, xSat), lkThreshold, 80, 50 }, L { dTail, lkConserve, 60, 0 } } },                 // Squelch
            { { L { dch (0, xShift), lkTogether, -50, 0 }, L { dSpColor, lkTogether, 60, 0 }, L { dch (0, xFb), lkConserve, 30, 0 }, L { dch (1, xShift), lkTogether, -30, 0 } } },    // Zap
            { { L { dch (1, xShift), lkCycle, 100, 20 }, L { dch (1, xPhaser), lkTogether, 70, 0 }, L { dch (2, xOffset), lkCycle, 100, 0 }, L { dPhMix, lkTogether, 50, 0 } } },      // Tourbillon
            { { L { dch (2, xShift), lkTogether, 50, 0 }, L { dch (2, xVerb), lkTogether, 80, 0 }, L { dch (0, xCut), lkTogether, 50, 0 }, L { dch (2, xFreeze), lkThreshold, 100, 90 } } }, // Cristal
            { { L { dch (2, xTime), lkTogether, 60, 0 }, L { dFbCut, lkConserve, 70, 0 }, L { dch (2, xSat), lkTogether, 70, 0 }, L { dOdDrive, lkTogether, 40, 0 } } },               // Grondement
            { { L { dch (2, xTime), lkCycle, 80, 40 }, L { dch (1, xFreeze), lkThreshold, 100, 70 }, L { dOdMix, lkThreshold, 80, 50 }, L { dch (1, xOffset), lkCycle, 100, 60 } } },  // Glitch
            { { L { dch (1, xTime), lkTogether, 23, 0 }, L { dch (2, xTime), lkTogether, -37, 0 }, L { dch (0, xRes), lkTogether, 60, 0 }, L { dFm12, lkTogether, 40, 0 } } },         // Cloche
        } };
        return g;
    }

    /** Valeur (-1..1) d'un lien pour un geste g (0..1). */
    inline double linkValue (int kind, double amt, double th, double g) noexcept
    {
        switch (kind)
        {
            case lkConserve: return -amt * g;                                                    // l'un monte, l'autre baisse
            case lkThreshold: return th >= 1.0 ? 0.0 : amt * std::max (0.0, (g - th) / (1.0 - th));
            case lkCycle: { const auto c = g * (1.0 + 7.0 * th); return amt * (c - std::floor (c)) * (g < 1.0 ? 1.0 : 0.0); } // repart du début
            default: return amt * g;
        }
    }

    /** Lois de croissance des générations : valeur (-1..1) de la génération n (loi C : 0..1 de 12 demi-tons).
        Loi D : suite bornée (état x), sa vivacité réglée par chaos (0..1). */
    inline double lawValue (int law, int n, double chaos, double& x) noexcept
    {
        switch (law)
        {
            case 0: { const auto f = (double) n * 0.6180339887498949; return 2.0 * (f - std::floor (f)) - 1.0; }
            case 1:
            {
                static constexpr int pr[32] { 2, 3, 5, 7, 11, 13, 17, 19, 23, 29, 31, 37, 41, 43, 47, 53, 59, 61, 67, 71, 73, 79, 83, 89, 97, 101, 103, 107, 109, 113, 127, 131 };
                return (double) (pr[n & 31] % 13) / 6.0 - 1.0;
            }
            case 2:
            {
                const auto h = 1 + (n % 8);
                const auto st = 12.0 * std::log2 ((double) h);
                return (st - 12.0 * std::floor (st / 12.0)) / 12.0;
            }
            case 3:
            {
                const auto r = 2.9 + 1.09 * std::clamp (chaos, 0.0, 1.0);
                x = r * x * (1.0 - x);
                if (! (x > 1.0e-6 && x < 1.0 - 1.0e-6)) x = 0.37;
                return 2.0 * x - 1.0;
            }
            default: return 0.0;
        }
    }

    inline const ModuleDesc& desc()
    {
        static const ModuleDesc d = []
        {
            const std::vector<std::string> onOff { "Non", "Oui" };
            ModuleDesc m;
            m.type = "myc";
            m.name = "Myc\xC3\xA9lium";
            m.family = "Nappes";
            m.principle = "Instrument invent\xC3\xA9 : une \xC3\xA9tincelle traverse trois chambres imbriqu\xC3\xA9" "es (des d\xC3\xA9lais dans des d\xC3\xA9lais), des gestes bougent "
                          "plusieurs r\xC3\xA9glages \xC3\xA0 la fois, le son mute \xC3\xA0 chaque tour de la boucle";
            std::vector<std::string> spBn { "Aucune" };
            for (const auto& s : sparkNames()) spBn.push_back (s);
            m.params = {
                C ("vmode", "Jeu", { "Poly", "Mono", "Legato", "Unisson" }, 0),
                I ("voices", "Voix", "", 1, 8, 8),
                I ("univoices", "Voix d'unisson", "", 2, 8, 3),
                P ("unidetune", "D\xC3\xA9saccord d'unisson", "ct", 0, 50, 10),
                P ("glide", "Gliss\xC3\xA9", "ms", 0, 2000, 0, 0.4f),
                P ("tune", "Accord", "dt", -24, 24, 0),
                P ("level", "Volume", "dB", -60, 12, 0),
                P ("velamp", "V\xC3\xA9l. ampli", "%", 0, 100, 50),
                P ("spread", "Largeur", "%", 0, 100, 40),
                P ("tail", "Queue", "ms", 50, 30000, 2500, 0.3f),
                C ("spa", "\xC3\x89tincelle A", sparkNames(), skPince),
                C ("spb", "\xC3\x89tincelle B", spBn, 0),
                P ("spmix", "Dosage A \xE2\x86\x92 B", "%", 0, 100, 50),
                P ("spcolor", "Couleur", "%", 0, 100, 60),
                P ("spforce", "Force", "%", 0, 100, 80),
                P ("splen", "Dur\xC3\xA9" "e", "ms", 0.5f, 2000, 12, 0.3f),
                P ("sphard", "Duret\xC3\xA9", "%", 0, 100, 50),
                P ("spdensity", "Densit\xC3\xA9", "Hz", 0.5f, 2000, 30, 0.3f),
                C ("spsync", "Rafale division", croc::divNames(), 4),
                I ("sppulses", "Rafale coups (sur 16)", "", 1, 16, 5),
                C ("spnoise", "Bruit", { "Blanc", "Rose", "Brun", "Bleu" }, 1),
                C ("spsrc", "Source", { "\xC3\x89" "chantillon", "Piste pr\xC3\xA9" "c\xC3\xA9" "dente" }, 0),
                P ("spbow", "Archet vitesse", "%", 0, 100, 50),
                C ("sprafmode", "Rafale", { "Euclidienne", "Dessin\xC3\xA9" "e" }, 0),
                P ("sa", "Attaque", "ms", 0.5f, 10000, 2, 0.3f),
                P ("sd", "D\xC3\xA9" "clin", "ms", 5, 10000, 400, 0.3f),
                P ("ss", "Maintien", "%", 0, 100, 100),
                P ("sr", "Rel\xC3\xA2" "chement", "ms", 5, 10000, 1250, 0.3f),
                C ("tunsys", "Accordage", tuning::names(), 0),
                C ("tunroot", "Tonique", { "Do", "Do\xE2\x99\xAF", "R\xC3\xA9", "Mi\xE2\x99\xAD", "Mi", "Fa", "Fa\xE2\x99\xAF", "Sol", "La\xE2\x99\xAD", "La", "Si\xE2\x99\xAD", "Si" }, 0),
                P ("tunref", "Diapason (la)", "Hz", 415, 466, 440),
            };
            {
                // rafale dessinée : 16 pas (motif de départ : 3 + 3 + 2, deux fois)
                static constexpr int def[16] { 1, 0, 0, 1, 0, 0, 1, 0, 1, 0, 0, 1, 0, 0, 1, 0 };
                std::vector<ParamDesc> pas;
                for (int k = 0; k < 16; ++k) pas.push_back (C ("spr" + std::to_string (k + 1), "Rafale pas " + std::to_string (k + 1), onOff, def[k]));
                const auto at = std::find_if (m.params.begin(), m.params.end(), [] (const ParamDesc& x) { return x.id == "sa"; });
                m.params.insert (at, pas.begin(), pas.end());
            }
            static const int modeDef[numChambers] { 1, 0, 2 }, divDef[numChambers] { 3, 3, 9 };
            static const float timeDef[numChambers] { 5, 375, 500 }, fbDef[numChambers] { 95, 0, 0 }, lvDef[numChambers] { 100, 0, 0 }, cutDef[numChambers] { 7000, 6000, 5000 };
            for (int c = 0; c < numChambers; ++c)
            {
                const auto id = "c" + std::to_string (c + 1);
                const auto nm = "Chambre " + std::to_string (c + 1) + " ";
                static const float maxMs[numChambers] { 250, 2000, 4000 };
                m.params.push_back (C (id + "mode", nm + "temps sur", { "Libre", "Note jou\xC3\xA9" "e", "Tempo" }, modeDef[c]));
                m.params.push_back (P (id + "time", nm + "temps", "ms", 0.05f, maxMs[c], timeDef[c], 0.25f));
                m.params.push_back (I (id + "pitch", nm + "hauteur", "dt", -36, 36, 0));
                m.params.push_back (P (id + "fine", nm + "fin", "ct", -100, 100, 0));
                m.params.push_back (C (id + "div", nm + "division", croc::divNames(), divDef[c]));
                m.params.push_back (P (id + "fb", nm + "r\xC3\xA9injection", "%", 0, 120, fbDef[c]));
                m.params.push_back (P (id + "verb", nm + "r\xC3\xA9verb", "%", 0, 100, 0));
                m.params.push_back (P (id + "offset", nm + "d\xC3\xA9" "calage G / D", "%", -100, 100, 0));
                m.params.push_back (P (id + "shift", nm + "transposition", "dt", -24, 24, 0));
                m.params.push_back (P (id + "sat", nm + "saturation", "%", 0, 100, 0));
                m.params.push_back (P (id + "phaser", nm + "phaser", "%", 0, 100, 0));
                m.params.push_back (P (id + "phrate", nm + "phaser vitesse", "Hz", 0.01f, 10, 0.1f, 0.3f));
                m.params.push_back (C (id + "ftype", nm + "filtre", { "Passe-bas", "Passe-haut", "Passe-bande" }, 0));
                m.params.push_back (P (id + "cut", nm + "coupure", "Hz", 20, 20000, cutDef[c], 0.25f));
                m.params.push_back (P (id + "res", nm + "r\xC3\xA9sonance", "%", 0, 100, 0));
                m.params.push_back (P (id + "stretch", nm + "\xC3\xA9tirer", "%", 0, 100, 0));
                m.params.push_back (C (id + "freeze", nm + "geler", onOff, 0));
                m.params.push_back (P (id + "level", nm + "niveau", "%", 0, 100, lvDef[c]));
            }
            for (const auto& p : std::vector<ParamDesc> {
                P ("fm12", "FM 1 \xE2\x86\x92 2", "%", 0, 100, 0),
                P ("fm23", "FM 2 \xE2\x86\x92 3", "%", 0, 100, 0),
                P ("fm31", "FM 3 \xE2\x86\x92 1", "%", 0, 100, 0),
                P ("fmsoft", "Douceur", "%", 0, 100, 30),
                P ("fmbreath", "Respire avec l'\xC3\xA9nergie", "%", 0, 100, 100),
                P ("fmgen", "FM par g\xC3\xA9n\xC3\xA9rations", "%", 0, 100, 0),
                C ("genon", "G\xC3\xA9n\xC3\xA9rations", { "Arr\xC3\xAAt", "Marche" }, 0),
                C ("genlaw", "Loi", lawNames(), 0),
                C ("genmut", "Mutation", { "Transposer", "Filtrer", "Raccourcir", "Retourner", "Saturer", "Tout" }, 0),
                P ("genamt", "Ampleur", "%", 0, 100, 50),
                C ("gench", "Boucle compt\xC3\xA9" "e", { "Chambre 1", "Chambre 2", "Chambre 3" }, 1),
                I ("genlen", "Cycle (g\xC3\xA9n\xC3\xA9rations)", "", 2, 64, 16),
                P ("genchaos", "Vivacit\xC3\xA9", "%", 0, 100, 60),
                P ("intric", "Intrication", "%", 0, 100, 0),
                P ("memamt", "M\xC3\xA9moire", "%", 0, 100, 0),
                C ("memtrace", "Trace (ce que la m\xC3\xA9moire enregistre)", { "Arr\xC3\xAAt", "Myc\xC3\xA9lium", "Piste pr\xC3\xA9" "c\xC3\xA9" "dente" }, 1),
                C ("memhold", "R\xC3\xA9" "colte (fige)", onOff, 0),
                C ("memclear", "Vider", { "\xE2\x80\x94", "Vider" }, 0),
                P ("memlen", "Fen\xC3\xAAtre", "ms", 50, 4000, 1500, 0.4f) })
                m.params.push_back (p);
            m.params[(size_t) memClear].momentary = true;
            m.params[(size_t) memClear].noMod = true;
            for (int g = 0; g < numGestes; ++g)
                m.params.push_back (P ("g" + std::to_string (g + 1), gesteNames()[(size_t) g], "%", 0, 100, 0));
            for (const auto& p : std::vector<ParamDesc> {
                C ("odtype", "Distorsion type", { "Lampe", "\xC3\x89" "cr\xC3\xAA" "tage", "Repli", "Grain", "Fuzz", "Granulaire" }, 0),
                C ("odplace", "Distorsion place", { "Avant les filtres", "Entre A et B", "Apr\xC3\xA8s les filtres" }, 0),
                P ("oddrive", "Distorsion drive", "%", 0, 100, 40),
                P ("odmix", "Distorsion m\xC3\xA9lange", "%", 0, 100, 0),
                C ("ofroute", "Double filtre", { "Arr\xC3\xAAt", "S\xC3\xA9rie", "Parall\xC3\xA8le", "St\xC3\xA9r\xC3\xA9o (A gauche, B droite)", "Morph A \xE2\x86\x92 B" }, 0),
                P ("ofbal", "Balance A \xE2\x86\x94 B", "%", 0, 100, 50) })
                m.params.push_back (p);
            for (int f = 0; f < 2; ++f)
            {
                const std::string id = f == 0 ? "fa" : "fb", nm = f == 0 ? "Filtre A " : "Filtre B ";
                m.params.push_back (C (id + "type", nm + "type", filterNames(), f == 0 ? 1 : 3));
                m.params.push_back (P (id + "cut", nm + "coupure", "Hz", 20, 20000, f == 0 ? 2000.0f : 120.0f, 0.25f));
                m.params.push_back (P (id + "res", nm + "r\xC3\xA9sonance", "%", 0, 100, 20));
                m.params.push_back (P (id + "drive", nm + "drive", "%", 0, 100, 0));
                m.params.push_back (P (id + "env", nm + "enveloppe", "%", -100, 100, 0));
                m.params.push_back (P (id + "key", nm + "suivi clavier", "%", 0, 100, 0));
                m.params.push_back (P (id + "follow", nm + "suiveur", "%", -100, 100, 0));
            }
            for (const auto& p : std::vector<ParamDesc> {
                P ("ofenva", "Env. filtre attaque", "ms", 0.5f, 5000, 2, 0.3f),
                P ("ofenvd", "Env. filtre d\xC3\xA9" "clin", "ms", 5, 10000, 300, 0.3f),
                P ("phmix", "Phaser m\xC3\xA9lange", "%", 0, 100, 0),
                P ("phrate", "Phaser vitesse", "Hz", 0.02f, 20, 0.15f, 0.3f),
                P ("phdepth", "Phaser profondeur", "%", 0, 100, 70),
                P ("phfb", "Phaser r\xC3\xA9troaction", "%", -95, 95, 50),
                P ("phfreq", "Phaser fr\xC3\xA9quence", "Hz", 60, 8000, 700, 0.3f),
                P ("stwidth", "St\xC3\xA9r\xC3\xA9o largeur", "%", 0, 200, 100) })
                m.params.push_back (p);
            const std::vector<std::string> rel { "Oppos\xC3\xA9", "M\xC3\xAAme sens" };
            for (const auto& p : std::vector<ParamDesc> {
                C ("orbon", "Orbite en marche", onOff, 0),
                C ("o1shape", "Orbite forme", croc::orbShapeNames(), croc::osSpiral),
                C ("o1dir", "Orbite sens", { "Avant", "Arri\xC3\xA8re", "Aller-retour" }, 0),
                C ("o1sync", "Orbite synchro", lfoSyncChoices(), 4),
                P ("o1rate", "Orbite vitesse", "Hz", 0.02f, 80, 0.25f, 0.3f),
                P ("o1size", "Orbite taille", "%", 0, 100, 70),
                P ("o1rot", "Orbite rotation", "\xC2\xB0", 0, 360, 0),
                P ("o1chaos", "Orbite chaos", "%", 0, 100, 0),
                C ("o2shape", "Sous-orbite forme", croc::orbShapeNames(), croc::osCircle),
                P ("o2size", "Sous-orbite taille", "%", 0, 100, 0),
                P ("o2ratio", "Sous-orbite vitesse", "\xC3\x97", 0.125f, 16, 3, 0.35f),
                C ("o2dir", "Sous-orbite sens", rel, 0),
                P ("o2phase", "Sous-orbite phase", "\xC2\xB0", 0, 360, 0),
                C ("o3shape", "Orbe 3 forme", croc::orbShapeNames(), croc::osEllipse),
                P ("o3size", "Orbe 3 taille", "%", 0, 100, 60),
                P ("o3ratio", "Orbe 3 vitesse", "\xC3\x97", 0.125f, 16, 0.5f, 0.35f),
                C ("o3dir", "Orbe 3 sens", rel, 0),
                P ("o3phase", "Orbe 3 phase", "\xC2\xB0", 0, 360, 90),
                C ("orbphys", "Physique", { "Rigide", "\xC3\x89lastique", "Gravit\xC3\xA9" }, 0),
                P ("orbspring", "\xC3\x89lasticit\xC3\xA9", "%", 0, 100, 40),
                P ("orbdamp", "Amortissement", "%", 0, 100, 30),
                P ("orbbounce", "Rebond", "%", 0, 100, 60),
                C ("orbretrig", "D\xC3\xA9part de l'orbite", { "Libre", "\xC3\x80 chaque note" }, 0),
                C ("morphon", "ORB (gestes des coins)", { "Arr\xC3\xAAt", "Marche" }, 0),
                P ("morphamt", "Profondeur de l'ORB", "%", 0, 100, 100),
                P ("morphx", "Point X", "%", -100, 100, 0),
                P ("morphy", "Point Y", "%", -100, 100, 0),
                C ("ka", "Coin A (haut gauche)", gesteNames(), 1),
                C ("kb", "Coin B (haut droite)", gesteNames(), 6),
                C ("kc", "Coin C (bas gauche)", gesteNames(), 3),
                C ("kd", "Coin D (bas droite)", gesteNames(), 12) })
                m.params.push_back (p);
            static const int rSrc[numRoutes] { 0, 1, 2, 3, 4, 5 }, rDst[numRoutes] { dFaCut, dch (0, xFb), dch (1, xPhaser), dch (0, xCut), dch (1, xShift), dOfBal };
            for (int r = 0; r < numRoutes; ++r)
            {
                const auto n = std::to_string (r + 1);
                m.params.push_back (C ("r" + n + "src", "Route " + n + " source", croc::orbOutNames(), rSrc[r]));
                m.params.push_back (C ("r" + n + "dst", "Route " + n + " destination", destNames(), rDst[r]));
                m.params.push_back (P ("r" + n + "amt", "Route " + n + " quantit\xC3\xA9", "%", -100, 100, 0));
            }
            const auto& gl = gesteLinks();
            for (int g = 0; g < numGestes; ++g)
                for (int l = 0; l < linksPerGeste; ++l)
                {
                    const auto id = "g" + std::to_string (g + 1) + "l" + std::to_string (l + 1);
                    const auto nm = gesteNames()[(size_t) g] + " lien " + std::to_string (l + 1) + " ";
                    const auto& def = gl[(size_t) g][(size_t) l];
                    m.params.push_back (C (id + "dst", nm + "cible", destNames(), def.dst));
                    m.params.push_back (C (id + "kind", nm + "sorte", { "Ensemble", "Conservation", "Seuil", "Cycle" }, def.kind));
                    m.params.push_back (P (id + "amt", nm + "quantit\xC3\xA9", "%", -100, 100, def.amt));
                    m.params.push_back (P (id + "th", nm + "seuil", "%", 0, 100, def.th));
                }
            // --- 28 nov. 2026 (après-midi) : retours d'essais d'Henrico
            for (const auto& p : std::vector<ParamDesc> {
                P ("smpgain", "\xC3\x89" "chantillon gain", "dB", -24, 12, 0),
                C ("smpauto", "\xC3\x89" "chantillon niveau auto", onOff, 1),
                P ("fes", "Env. filtre maintien", "%", 0, 100, 0),
                P ("fer", "Env. filtre rel\xC3\xA2" "chement", "ms", 5, 10000, 300, 0.3f),
                P ("feamt", "Env. filtre \xE2\x86\x92 chambre 1", "%", -100, 100, 0),
                P ("pea", "Env. hauteur attaque", "ms", 0.5f, 10000, 0.5f, 0.3f),
                P ("ped", "Env. hauteur d\xC3\xA9" "clin", "ms", 5, 10000, 120, 0.3f),
                P ("pes", "Env. hauteur maintien", "%", 0, 100, 0),
                P ("per", "Env. hauteur rel\xC3\xA2" "chement", "ms", 5, 10000, 200, 0.3f),
                P ("peamt", "Env. hauteur quantit\xC3\xA9", "dt", -48, 48, 0),
                C ("fmmode", "FM mode", { "Accord\xC3\xA9" "e", "Sauvage" }, 0),
                C ("fmr12", "FM 1 \xE2\x86\x92 2 rapport", fmRatioNames(), 1),
                C ("fmr23", "FM 2 \xE2\x86\x92 3 rapport", fmRatioNames(), 1),
                C ("fmr31", "FM 3 \xE2\x86\x92 1 rapport", fmRatioNames(), 2),
                P ("vie", "Vie (d\xC3\xA9" "fauts de la note)", "%", 0, 100, 0) })
                m.params.push_back (p);
            // mouvement : 8 LFO (au tempo par défaut) et 4 couloirs, comme Croc Glacé
            {
                static const int lSyncDef[numLfos] { 6, 7, 7, 8, 9, 7, 9, 8 }, lShapeDef[numLfos] { 0, 1, 6, 2, 5, 3, 8, 4 };
                for (int k = 0; k < numLfos; ++k)
                {
                    const auto id = "lf" + std::to_string (k + 1);
                    const auto nm = "LFO " + std::to_string (k + 1) + " ";
                    m.params.push_back (C (id + "shape", nm + "forme", croc::lfoShapeNames(), lShapeDef[k]));
                    m.params.push_back (C (id + "sync", nm + "synchro", lfoSyncChoices(), lSyncDef[k]));
                    m.params.push_back (P (id + "rate", nm + "vitesse", "Hz", 0.02f, 200, 1, 0.2f));
                    m.params.push_back (P (id + "amt", nm + "quantit\xC3\xA9", "%", 0, 100, 100));
                    m.params.push_back (I (id + "steps", nm + "marches (lisse \xE2\x86\x92 num\xC3\xA9rique)", "", 0, 32, 0));
                    m.params.push_back (C (id + "retrig", nm + "repart \xC3\xA0 la note", onOff, 0));
                    m.params.push_back (P (id + "phase", nm + "phase", "\xC2\xB0", 0, 360, 0));
                }
                static const int lnDstDef[numLanes] { dch (0, xCut), dPitch, dSpColor, numDests + 6 }; // coupure de la note, hauteur, couleur, geste Liquide
                for (int l = 0; l < numLanes; ++l)
                {
                    const auto id = "co" + std::to_string (l + 1);
                    const auto nm = "Couloir " + std::to_string (l + 1) + " ";
                    m.params.push_back (C (id + "on", nm + "en marche", onOff, 0));
                    m.params.push_back (I (id + "len", nm + "longueur", "", 1, laneSteps, 16));
                    m.params.push_back (C (id + "div", nm + "division", croc::divNames(), 4));
                    m.params.push_back (C (id + "dir", nm + "sens", { "Avant", "Arri\xC3\xA8re", "Aller-retour", "Hasard" }, 0));
                    m.params.push_back (C (id + "mode", nm + "mode", { "Grille du morceau", "\xC3\x80 chaque note", "Libre" }, 0));
                    m.params.push_back (P (id + "swing", nm + "swing", "%", 50, 75, 50));
                    m.params.push_back (P (id + "smooth", nm + "lissage", "%", 0, 100, 0));
                    m.params.push_back (I (id + "quant", nm + "quantification", "", 0, 32, 0));
                    m.params.push_back (P (id + "curve", nm + "courbe", "%", -100, 100, 0));
                    m.params.push_back (P (id + "fold", nm + "repli", "%", 0, 100, 0));
                    m.params.push_back (P (id + "jit", nm + "hasard par pas", "%", 0, 100, 0));
                    m.params.push_back (C (id + "dst", nm + "destination", laneDestNames(), lnDstDef[l]));
                    m.params.push_back (P (id + "amt", nm + "quantit\xC3\xA9", "%", -100, 100, 0));
                    std::vector<std::string> srcN { "S\xC3\xA9quence (les pas)" };
                    for (int k = 0; k < numLfos; ++k) srcN.push_back ("LFO " + std::to_string (k + 1) + " seul");
                    m.params.push_back (C (id + "src", nm + "source", srcN, 0));
                    m.params.push_back (C (id + "motif", nm + "motif", croc::motifNames(), 0));
                    for (int st = 0; st < laneSteps; ++st)
                    {
                        const auto n = std::to_string (st + 1);
                        m.params.push_back (C (id + "l" + n, nm + "pas " + n + " LFO", croc::lfoPick(), st % numLfos));
                        m.params.push_back (P (id + "v" + n, nm + "pas " + n + " niveau", "%", 0, 100, 100));
                    }
                }
            }

            m.sections = {
                { "voice", "Voix et sortie", "global", { "vmode", "voices", "univoices", "unidetune", "glide", "tune", "spread", "level" }, "global" },
                { "play", "Jeu", "global", { "velamp", "tail", "intric" }, "global" },
                { "spark", "\xC3\x89tincelle", "osc", { "spa", "spb", "spmix", "spcolor", "spforce", "splen", "sphard" }, "osc" },
                { "spark2", "\xC3\x89tincelle : pluie et source", "osc", { "spdensity", "spsync", "sppulses", "sprafmode", "spnoise", "spsrc", "spbow" }, "osc" },
                { "spraf1", "Rafale dessin\xC3\xA9" "e : pas 1 \xC3\xA0 8", "osc", { "spr1", "spr2", "spr3", "spr4", "spr5", "spr6", "spr7", "spr8" }, "osc" },
                { "spraf2", "Rafale dessin\xC3\xA9" "e : pas 9 \xC3\xA0 16", "osc", { "spr9", "spr10", "spr11", "spr12", "spr13", "spr14", "spr15", "spr16" }, "osc" },
                { "senv", "\xC3\x89tincelle : enveloppe", "env", { "sa", "sd", "ss", "sr" }, "env" },
                { "fenv", "Enveloppe Filtre", "env", { "ofenva", "ofenvd", "fes", "fer", "feamt", "fe2amt", "fe3amt" }, "env" },
                { "penv", "Enveloppe Hauteur", "env", { "pea", "ped", "pes", "per", "peamt" }, "env" },
                { "smp", "\xC3\x89" "chantillon de l'\xC3\xA9tincelle", "osc", { "smpgain", "smpauto" }, "osc" },
                { "vie", "Vie de la note", "global", { "vie" }, "global" },
                { "tuning", "Accordage", "global", { "tunsys", "tunroot", "tunref" }, "global" },
            };
            for (int c = 0; c < numChambers; ++c)
            {
                const auto id = "c" + std::to_string (c + 1);
                const auto nm = "Chambre " + std::to_string (c + 1);
                m.sections.push_back ({ "ch" + std::to_string (c + 1), nm, "filter", { id + "mode", id + "time", id + "pitch", id + "fine", id + "div", id + "fb", id + "level", id + "offset" }, "filter" });
                m.sections.push_back ({ "ch" + std::to_string (c + 1) + "loop", nm + " : boucle", "fx",
                                        { id + "verb", id + "shift", id + "sat", id + "phaser", id + "phrate", id + "ftype", id + "cut", id + "res" }, "filter" });
                m.sections.push_back ({ "ch" + std::to_string (c + 1) + "hold", nm + " : \xC3\xA9tirer et geler", "fx", { id + "stretch", id + "freeze" }, "filter" });
            }
            m.sections.push_back ({ "fm", "FM entre chambres", "osc", { "fm12", "fm23", "fm31", "fmsoft", "fmbreath", "fmgen" }, "mod" });
            m.sections.push_back ({ "fm2", "FM : mode et rapports", "osc", { "fmmode", "fmr12", "fmr23", "fmr31" }, "mod" });
            for (int k = 0; k < numLfos; k += 2)
            {
                std::vector<std::string> ids;
                for (int j = k; j < k + 2; ++j)
                    for (const char* f : { "shape", "sync", "rate", "amt", "steps", "retrig", "phase" }) ids.push_back ("lf" + std::to_string (j + 1) + f);
                m.sections.push_back ({ "lfo" + std::to_string (k + 1), "LFO " + std::to_string (k + 1) + " et " + std::to_string (k + 2), "lfo", ids, "mod" });
            }
            for (int l = 0; l < numLanes; ++l)
            {
                const auto id = "co" + std::to_string (l + 1);
                const auto nm = "Couloir " + std::to_string (l + 1);
                m.sections.push_back ({ "lane" + std::to_string (l + 1), nm, "lfo", { id + "on", id + "len", id + "div", id + "dir", id + "mode", id + "swing", id + "dst", id + "amt" }, "mod" });
                m.sections.push_back ({ "lanemod" + std::to_string (l + 1), nm + " : source et sortie", "lfo", { id + "src", id + "motif", id + "smooth", id + "quant", id + "curve", id + "fold", id + "jit" }, "mod" });
            }
            m.sections.push_back ({ "gen", "G\xC3\xA9n\xC3\xA9rations", "mod", { "genon", "genlaw", "genmut", "genamt", "gench", "genlen", "genchaos" }, "mod" });
            m.sections.push_back ({ "mem", "M\xC3\xA9moire", "mod", { "memamt", "memtrace", "memhold", "memclear", "memlen" }, "mod" });
            m.sections.push_back ({ "gestes1", "Gestes 1 \xC3\xA0 8", "mod", { "g1", "g2", "g3", "g4", "g5", "g6", "g7", "g8" }, "mod" });
            m.sections.push_back ({ "gestes2", "Gestes 9 \xC3\xA0 16", "mod", { "g9", "g10", "g11", "g12", "g13", "g14", "g15", "g16" }, "mod" });
            m.sections.push_back ({ "odist", "Sortie : distorsion", "dist", { "odtype", "odplace", "oddrive", "odmix" }, "amp" });
            m.sections.push_back ({ "ofilt", "Sortie : double filtre", "filter", { "ofroute", "ofbal" }, "amp" });
            for (const char* f : { "fa", "fb" })
            {
                const std::string id = f;
                m.sections.push_back ({ "of" + id, id == "fa" ? "Filtre A" : "Filtre B", "filter",
                                        { id + "type", id + "cut", id + "res", id + "drive", id + "env", id + "key", id + "follow" }, "amp" });
            }
            m.sections.push_back ({ "ophaser", "Sortie : phaser et st\xC3\xA9r\xC3\xA9o", "fx", { "phmix", "phrate", "phdepth", "phfb", "phfreq", "stwidth" }, "amp" });
            m.sections.push_back ({ "orbcorners", "ORB : gestes des coins", "mod", { "morphon", "morphamt", "morphx", "morphy", "ka", "kb", "kc", "kd" }, "mod" });
            m.sections.push_back ({ "orbit", "ORB : orbite", "mod", { "orbon", "o1shape", "o1dir", "o1sync", "o1rate", "o1size", "o1rot", "o1chaos" }, "mod" });
            m.sections.push_back ({ "orb2", "ORB : sous-orbite (sens oppos\xC3\xA9)", "mod", { "o2shape", "o2size", "o2ratio", "o2dir", "o2phase" }, "mod" });
            m.sections.push_back ({ "orb3", "ORB : orbe 3", "mod", { "o3shape", "o3size", "o3ratio", "o3dir", "o3phase" }, "mod" });
            m.sections.push_back ({ "orbphys", "ORB : physique", "mod", { "orbphys", "orbspring", "orbdamp", "orbbounce", "orbretrig" }, "mod" });
            for (int r = 0; r < numRoutes; r += 2)
            {
                const auto a = std::to_string (r + 1), b = std::to_string (r + 2);
                m.sections.push_back ({ "routes" + a, "ORB : routes " + a + " et " + b, "mod",
                                        { "r" + a + "src", "r" + a + "dst", "r" + a + "amt", "r" + b + "src", "r" + b + "dst", "r" + b + "amt" }, "mod" });
            }
            for (int g = 0; g < numGestes; ++g)
                for (int h = 0; h < 2; ++h)
                {
                    std::vector<std::string> ids;
                    for (int l = h * 2; l < h * 2 + 2; ++l)
                        for (const char* f : { "dst", "kind", "amt", "th" }) ids.push_back ("g" + std::to_string (g + 1) + "l" + std::to_string (l + 1) + f);
                    m.sections.push_back ({ "links" + std::to_string (g + 1) + (h == 0 ? "a" : "b"),
                                            gesteNames()[(size_t) g] + (h == 0 ? " : liens 1 et 2" : " : liens 3 et 4"), "mod", ids, "mod" });
                }

            // sons d'usine (calculés par GOLEM)
            using PV = std::vector<std::pair<std::string, float>>;
            auto pr = [&m] (const std::string& name, const std::string& cat, PV v) { m.presets.push_back ({ name, std::move (v), cat }); };
            pr ("Init", "", {});
            // --- cordes pincées (le timbre de la chambre 1 qui chante la note)
            pr ("Corde de myc\xC3\xA9lium", "Plucks", { { "spcolor", 55 }, { "c1fb", 97 }, { "c1cut", 5000 }, { "c2mode", 2 }, { "c2div", 9 }, { "c2fb", 35 }, { "c2level", 40 },
                { "c2verb", 30 }, { "c2cut", 3500 }, { "tail", 3000 } });
            pr ("Koto fongique", "Plucks", { { "spcolor", 70 }, { "c1fb", 96 }, { "c1cut", 6500 }, { "c1res", 15 }, { "c2mode", 1 }, { "c2pitch", 12 }, { "c2fb", 30 }, { "c2level", 20 },
                { "peamt", 1 }, { "ped", 40 }, { "feamt", 40 }, { "ofenvd", 300 }, { "vie", 35 }, { "tail", 3500 } });
            pr ("Shamisen des spores", "Plucks", { { "spa", skFrappe }, { "sphard", 85 }, { "splen", 2 }, { "c1fb", 93 }, { "c1cut", 4000 }, { "c1sat", 30 }, { "feamt", 60 },
                { "ofenvd", 120 }, { "odtype", 1 }, { "odmix", 15 }, { "vie", 20 }, { "tail", 1800 } });
            pr ("Basse psy roulante", "Basses", { { "vmode", 1 }, { "spa", skFrappe }, { "sphard", 55 }, { "splen", 5 }, { "c1fb", 94 }, { "c1cut", 1800 }, { "c1sat", 40 },
                { "ofroute", 2 }, { "ofbal", 0 }, { "fatype", 1 }, { "facut", 700 }, { "fares", 35 }, { "faenv", 55 }, { "ofenvd", 160 }, { "tail", 250 }, { "sr", 60 } });
            pr ("Squelch acide", "Acide", { { "vmode", 1 }, { "spa", skClic }, { "spcolor", 40 }, { "c1fb", 85 }, { "c1cut", 1500 }, { "c1res", 40 }, { "g10", 55 },
                { "ofroute", 2 }, { "ofbal", 0 }, { "fatype", 7 }, { "facut", 500 }, { "fares", 75 }, { "faenv", 70 }, { "ofenvd", 150 },
                { "odmix", 45 }, { "oddrive", 45 }, { "tail", 300 }, { "sr", 80 } });
            pr ("Harpe de ros\xC3\xA9" "e", "Plucks", { { "spa", skGoutte }, { "splen", 30 }, { "spcolor", 80 }, { "c1fb", 97 }, { "c1cut", 8000 }, { "c3div", 9 }, { "c3fb", 35 },
                { "c3level", 35 }, { "c3verb", 40 }, { "intric", 60 }, { "tail", 5000 } });
            pr ("Pizz de lichen", "Plucks", { { "spa", skClic }, { "spcolor", 30 }, { "c1fb", 88 }, { "c1cut", 2500 }, { "genon", 1 }, { "genlaw", 1 }, { "gench", 0 }, { "genmut", 1 },
                { "genamt", 40 }, { "tail", 800 } });
            pr ("Sitar sympathique", "Plucks", { { "c1fb", 98 }, { "c1cut", 9000 }, { "c1res", 20 }, { "c2mode", 1 }, { "c2pitch", 7 }, { "c2fine", 2 }, { "c2fb", 35 }, { "c2level", 35 },
                { "c3mode", 1 }, { "c3pitch", 12 }, { "c3fb", 20 }, { "c3level", 25 }, { "intric", 80 }, { "fm31", 15 }, { "fmr31", 2 }, { "vie", 25 }, { "tail", 6000 } });
            // --- basses
            pr ("Grondement", "Basses", { { "vmode", 1 }, { "spa", skSouffle }, { "spnoise", 2 }, { "spb", 1 + skFrappe }, { "spmix", 50 }, { "c1pitch", -24 }, { "c1fb", 95 },
                { "c1cut", 400 }, { "c1sat", 50 }, { "c3mode", 0 }, { "c3time", 2500 }, { "c3fb", 50 }, { "c3level", 50 }, { "c3cut", 300 }, { "g14", 60 },
                { "ofroute", 2 }, { "ofbal", 0 }, { "fatype", 1 }, { "facut", 300 }, { "tail", 2000 } });
            pr ("Basse corde tendue", "Basses", { { "vmode", 1 }, { "spcolor", 40 }, { "c1pitch", -12 }, { "c1fb", 97 }, { "c1cut", 1200 }, { "peamt", 12 }, { "ped", 25 },
                { "feamt", 50 }, { "ofenvd", 180 }, { "ofroute", 1 }, { "fatype", 1 }, { "facut", 900 }, { "fares", 30 }, { "faenv", 40 }, { "tail", 400 } });
            pr ("Basse FM ronde", "Basses", { { "vmode", 1 }, { "spa", skFrappe }, { "sphard", 30 }, { "splen", 3 }, { "c1pitch", -12 }, { "c1fb", 95 }, { "c1cut", 3000 },
                { "fm31", 55 }, { "fmr31", 1 }, { "tail", 500 }, { "sr", 80 } });
            pr ("Sub fongique", "Basses", { { "vmode", 1 }, { "spa", skSouffle }, { "spnoise", 2 }, { "spforce", 50 }, { "sa", 5 }, { "sd", 300 }, { "ss", 70 }, { "sr", 150 },
                { "c1pitch", -24 }, { "c1fb", 99 }, { "c1cut", 300 }, { "ofroute", 1 }, { "fatype", 0 }, { "facut", 250 }, { "tail", 400 } });
            // --- acide
            pr ("Basse acide liquide", "Acide", { { "vmode", 1 }, { "glide", 70 }, { "spa", skClic }, { "c1fb", 90 }, { "c1cut", 1200 }, { "c1res", 50 }, { "g10", 45 }, { "g7", 30 },
                { "ofroute", 2 }, { "ofbal", 0 }, { "fatype", 7 }, { "facut", 600 }, { "fares", 80 }, { "faenv", 75 }, { "ofenvd", 140 }, { "odmix", 30 },
                { "co1on", 1 }, { "co1dst", dch (0, xCut) }, { "co1amt", 40 }, { "co1motif", 18 }, { "tail", 300 } });
            pr ("Acide mutant", "Acide", { { "vmode", 1 }, { "spa", skClic }, { "c1fb", 85 }, { "c1cut", 1500 }, { "c1res", 45 }, { "genon", 1 }, { "genlaw", 1 }, { "gench", 0 },
                { "genmut", 1 }, { "genamt", 50 }, { "ofroute", 2 }, { "ofbal", 0 }, { "fatype", 7 }, { "facut", 700 }, { "fares", 70 }, { "faenv", 65 }, { "ofenvd", 160 },
                { "co1on", 1 }, { "co1dst", dFaRes }, { "co1amt", 35 }, { "co1motif", 2 }, { "odtype", 4 }, { "odmix", 25 }, { "tail", 250 } });
            // --- leads (chacun son caractère)
            pr ("Archet vivant", "Leads", { { "vmode", 2 }, { "glide", 60 }, { "spa", skArchet }, { "sphard", 60 }, { "spbow", 35 }, { "spforce", 50 }, { "sa", 80 }, { "c1fb", 96 },
                { "c1cut", 5000 }, { "c2mode", 1 }, { "c2pitch", 12 }, { "c2fb", 20 }, { "c2level", 25 }, { "vie", 60 }, { "lf1sync", 0 }, { "lf1rate", 5.5f },
                { "co1on", 1 }, { "co1src", 1 }, { "co1dst", dPitch }, { "co1amt", 1.5f }, { "feamt", 30 }, { "ofenvd", 600 }, { "tail", 1200 } });
            pr ("Lead \xC3\xA9lectrique", "Leads", { { "vmode", 2 }, { "glide", 30 }, { "spa", skClic }, { "c1fb", 97 }, { "c1cut", 9000 }, { "fm31", 70 }, { "fmr31", 2 },
                { "odtype", 4 }, { "oddrive", 45 }, { "odmix", 50 }, { "ofroute", 1 }, { "fatype", 1 }, { "facut", 4500 }, { "fares", 25 }, { "g8", 40 }, { "tail", 700 } });
            pr ("Fl\xC3\xBBte de bambou", "Leads", { { "vmode", 2 }, { "spa", skSouffle }, { "spnoise", 1 }, { "spforce", 55 }, { "sa", 60 }, { "ss", 80 }, { "c1fb", 99 },
                { "c1cut", 2500 }, { "c1verb", 15 }, { "vie", 45 }, { "lf1sync", 0 }, { "lf1rate", 4.5f }, { "co1on", 1 }, { "co1src", 1 }, { "co1dst", dPitch },
                { "co1amt", 1 }, { "tail", 900 } });
            pr ("Lead squelch glissant", "Leads", { { "vmode", 2 }, { "glide", 120 }, { "spa", skZap }, { "splen", 25 }, { "spcolor", 70 }, { "c1fb", 92 }, { "c1cut", 3000 },
                { "c1res", 55 }, { "g10", 40 }, { "odmix", 35 }, { "tail", 500 } });
            // --- nappes et atmosphères
            pr ("Nappe spor\xC3\xA9" "e", "Nappes", { { "spa", skSouffle }, { "spforce", 40 }, { "sa", 800 }, { "sr", 2500 }, { "c1fb", 99 }, { "c1cut", 3000 },
                { "c2time", 700 }, { "c2fb", 50 }, { "c2verb", 70 }, { "c2phaser", 40 }, { "c2level", 60 }, { "c3div", 1 }, { "c3fb", 40 }, { "c3verb", 50 }, { "c3level", 40 },
                { "intric", 50 }, { "tail", 6000 }, { "phmix", 30 } });
            pr ("Drone de racines", "Nappes", { { "spa", skSouffle }, { "spnoise", 2 }, { "spforce", 45 }, { "sa", 1500 }, { "sr", 3000 }, { "c1pitch", -12 }, { "c1fb", 99.5f },
                { "c2mode", 2 }, { "c2div", 0 }, { "c2fb", 60 }, { "c2shift", 7 }, { "c2verb", 60 }, { "c2level", 60 }, { "c3mode", 0 }, { "c3time", 3000 }, { "c3fb", 50 },
                { "c3level", 50 }, { "genon", 1 }, { "genlaw", 2 }, { "genmut", 0 }, { "genamt", 100 }, { "gench", 1 }, { "tail", 8000 } });
            pr ("Cristal gel\xC3\xA9", "Nappes", { { "spa", skGoutte }, { "spb", 1 + skPince }, { "c1pitch", 12 }, { "c1fb", 97 }, { "c3mode", 0 }, { "c3time", 1500 },
                { "c3fb", 60 }, { "c3verb", 80 }, { "c3shift", 12 }, { "c3level", 60 }, { "g13", 50 }, { "tail", 7000 } });
            pr ("Orbe vivant", "Nappes", { { "spa", skSouffle }, { "spb", 1 + skArchet }, { "spforce", 40 }, { "sa", 400 }, { "c1fb", 98 }, { "c2time", 500 }, { "c2fb", 45 },
                { "c2verb", 40 }, { "c2level", 50 }, { "orbon", 1 }, { "morphon", 1 }, { "o1sync", 3 }, { "o2size", 25 }, { "tail", 5000 } });
            pr ("Aube m\xC3\xA9tallique", "Nappes", { { "spa", skArchet }, { "spbow", 20 }, { "spforce", 40 }, { "sa", 1200 }, { "sr", 2500 }, { "c1fb", 98 }, { "fm31", 25 },
                { "fmr31", 12 }, { "c2mode", 1 }, { "c2pitch", 19 }, { "c2level", 30 }, { "c2fb", 30 }, { "tail", 6000 } });
            pr ("Brume de lichen", "Atmosph\xC3\xA8res", { { "spa", skSouffle }, { "spnoise", 1 }, { "spforce", 35 }, { "sa", 1500 }, { "sr", 3000 }, { "c1fb", 99 }, { "c1cut", 4500 },
                { "c2time", 1300 }, { "c2shift", 12 }, { "c2fb", 55 }, { "c2verb", 80 }, { "c2phaser", 50 }, { "c2level", 55 }, { "c3div", 1 }, { "c3fb", 45 }, { "c3verb", 70 }, { "c3level", 40 },
                { "genon", 1 }, { "genlaw", 1 }, { "gench", 1 }, { "genmut", 0 }, { "genamt", 25 }, { "intric", 60 }, { "memamt", 25 }, { "phmix", 25 }, { "tail", 8000 } });
            pr ("Cath\xC3\xA9" "drale de spores", "Atmosph\xC3\xA8res", { { "spa", skGoutte }, { "spb", 1 + skSouffle }, { "spmix", 40 }, { "c1fb", 98 }, { "c2time", 1200 }, { "c2fb", 70 },
                { "c2verb", 90 }, { "c2shift", 12 }, { "c2level", 50 }, { "c3time", 2600 }, { "c3mode", 0 }, { "c3fb", 50 }, { "c3verb", 80 }, { "c3level", 40 }, { "g13", 40 },
                { "stwidth", 140 }, { "tail", 12000 } });
            pr ("Souffle des racines", "Atmosph\xC3\xA8res", { { "spa", skSouffle }, { "spnoise", 2 }, { "spforce", 50 }, { "sa", 900 }, { "sr", 4000 }, { "c1pitch", -12 }, { "c1fb", 99.5f },
                { "c1cut", 900 }, { "c2mode", 1 }, { "c2pitch", 7 }, { "c2fb", 40 }, { "c2level", 30 }, { "c3mode", 1 }, { "c3pitch", 12 }, { "c3level", 20 }, { "vie", 80 }, { "tail", 9000 } });
            pr ("Mar\xC3\xA9" "e fongique", "Atmosph\xC3\xA8res", { { "spa", skSouffle }, { "spforce", 45 }, { "sa", 600 }, { "c1mode", 0 }, { "c1time", 12 }, { "c1fb", 85 }, { "c1phaser", 60 },
                { "c1phrate", 0.08f }, { "c2time", 900 }, { "c2fb", 60 }, { "c2verb", 70 }, { "c2level", 50 }, { "orbon", 1 }, { "morphon", 1 }, { "o1rate", 0.08f },
                { "ka", 6 }, { "kb", 4 }, { "tail", 7000 } });
            // --- effets
            pr ("Zap laser", "Effets", { { "spa", skZap }, { "spcolor", 90 }, { "splen", 60 }, { "c1fb", 60 }, { "c2time", 90 }, { "c2fb", 55 }, { "c2shift", -5 },
                { "c2level", 60 }, { "c2cut", 9000 }, { "tail", 2500 } });
            pr ("Foug\xC3\xA8re qui pousse", "Effets", { { "spa", skGoutte }, { "splen", 40 }, { "c1fb", 90 }, { "c2mode", 2 }, { "c2div", 3 }, { "c2fb", 75 }, { "c2level", 70 },
                { "c2verb", 30 }, { "genon", 1 }, { "genlaw", 0 }, { "genmut", 5 }, { "genamt", 60 }, { "fmmode", 1 }, { "fmgen", 50 }, { "fm12", 30 }, { "tail", 6000 } });
            pr ("Tourbillon", "Effets", { { "spa", skSouffle }, { "spnoise", 0 }, { "spforce", 35 }, { "sa", 300 }, { "c1mode", 0 }, { "c1time", 5 }, { "c1fb", 80 },
                { "c2time", 400 }, { "c2fb", 70 }, { "c2shift", 12 }, { "c2phaser", 60 }, { "c2level", 70 }, { "g12", 70 }, { "orbon", 1 }, { "morphon", 1 }, { "tail", 5000 } });
            pr ("M\xC3\xA9moire du r\xC3\xA9seau", "Effets", { { "spa", skSpores }, { "spdensity", 12 }, { "splen", 60 }, { "memamt", 50 }, { "c2mode", 2 }, { "c2div", 2 },
                { "c2fb", 60 }, { "c2verb", 50 }, { "c2level", 60 }, { "tail", 5000 } });
            pr ("Pluie d'\xC3\xA9toiles", "Effets", { { "spa", skCrepit }, { "spdensity", 25 }, { "spcolor", 85 }, { "c1fb", 96 }, { "c2mode", 2 }, { "c2div", 4 }, { "c2fb", 60 },
                { "c2shift", 12 }, { "c2verb", 40 }, { "c2level", 55 }, { "c3div", 9 }, { "c3fb", 50 }, { "c3level", 40 }, { "tail", 6000 } });
            pr ("Sonar des profondeurs", "Effets", { { "spa", skGoutte }, { "splen", 80 }, { "spcolor", 30 }, { "c1pitch", -12 }, { "c1fb", 97 }, { "c2time", 750 }, { "c2fb", 75 },
                { "c2cut", 1500 }, { "c2level", 60 }, { "c2verb", 30 }, { "peamt", -5 }, { "ped", 800 }, { "tail", 8000 } });
            pr ("Mont\xC3\xA9" "e en spirale", "Effets", { { "spa", skSouffle }, { "spforce", 45 }, { "sa", 400 }, { "c2time", 120 }, { "c2fb", 85 }, { "c2shift", 7 }, { "c2level", 60 },
                { "g12", 80 }, { "orbon", 1 }, { "tail", 6000 } });
            pr ("Ruche \xC3\xA9lectrique", "Effets", { { "spa", skCrepit }, { "spdensity", 200 }, { "c1mode", 0 }, { "c1time", 2.5f }, { "c1fb", 90 }, { "c1sat", 40 },
                { "fmmode", 1 }, { "fm12", 60 }, { "c2time", 30 }, { "c2fb", 60 }, { "c2level", 50 }, { "g8", 60 }, { "tail", 2000 } });
            pr ("Larmes de verre", "Effets", { { "spa", skGoutte }, { "c1pitch", 12 }, { "c1fb", 98 }, { "c1cut", 12000 }, { "c2mode", 2 }, { "c2div", 3 }, { "c2fb", 55 },
                { "c2shift", -12 }, { "c2level", 45 }, { "c2verb", 35 }, { "tail", 6000 } });
            // --- glitch
            pr ("Temp\xC3\xAAte", "Glitch", { { "spa", skCrepit }, { "spdensity", 40 }, { "c1mode", 0 }, { "c1time", 30 }, { "c1fb", 70 }, { "c2mode", 2 }, { "c2div", 4 },
                { "c2fb", 60 }, { "c2level", 70 }, { "genon", 1 }, { "genlaw", 3 }, { "genmut", 2 }, { "genamt", 70 }, { "g4", 60 }, { "odtype", 5 }, { "oddrive", 50 },
                { "odmix", 40 }, { "tail", 3000 } });
            pr ("Glitch FM", "Glitch", { { "spa", skClic }, { "c1fb", 90 }, { "c2mode", 2 }, { "c2div", 5 }, { "c2fb", 70 }, { "c2level", 60 }, { "fmmode", 1 }, { "fm12", 70 },
                { "fm23", 50 }, { "fmgen", 80 }, { "genon", 1 }, { "genlaw", 1 }, { "genmut", 2 }, { "genamt", 60 }, { "g15", 50 }, { "tail", 2500 } });
            pr ("Hachoir de spores", "Glitch", { { "spa", skRafale }, { "sppulses", 11 }, { "spsync", 5 }, { "c1fb", 85 }, { "odtype", 5 }, { "odmix", 60 }, { "oddrive", 50 },
                { "g15", 70 }, { "genon", 1 }, { "genlaw", 3 }, { "genmut", 2 }, { "genamt", 60 }, { "gench", 1 }, { "c2mode", 2 }, { "c2div", 4 }, { "c2fb", 50 },
                { "c2level", 60 }, { "tail", 2500 } });
            pr ("B\xC3\xA9gaiement", "Glitch", { { "spa", skClic }, { "c2mode", 2 }, { "c2div", 5 }, { "c2fb", 90 }, { "c2level", 70 }, { "g15", 50 },
                { "co1on", 1 }, { "co1dst", dch (1, xFreeze) }, { "co1motif", 7 }, { "co1amt", 100 }, { "tail", 3000 } });
            // --- métal et claviers
            pr ("Cloche fongique", "M\xC3\xA9tal", { { "spa", skFrappe }, { "sphard", 90 }, { "splen", 3 }, { "c1fb", 98 }, { "c1cut", 9000 }, { "c2mode", 1 }, { "c2pitch", 19 },
                { "c2fine", 37 }, { "c2fb", 30 }, { "c2level", 55 }, { "c3mode", 1 }, { "c3pitch", 28 }, { "c3fine", -42 }, { "c3level", 40 }, { "fm12", 30 }, { "fmr12", 0 }, { "tail", 5000 } });
            pr ("Gong de racines", "M\xC3\xA9tal", { { "spa", skFrappe }, { "sphard", 70 }, { "splen", 6 }, { "c1pitch", -12 }, { "c1fb", 99 }, { "c1cut", 5000 }, { "fm31", 45 },
                { "fmr31", 12 }, { "c2mode", 1 }, { "c2pitch", 17 }, { "c2fine", 30 }, { "c2level", 35 }, { "c2fb", 40 }, { "c3mode", 1 }, { "c3pitch", 26 }, { "c3fine", -20 },
                { "c3level", 25 }, { "vie", 20 }, { "tail", 10000 } });
            pr ("Cloches FM accord\xC3\xA9" "es", "M\xC3\xA9tal", { { "spa", skFrappe }, { "sphard", 95 }, { "splen", 2 }, { "c1fb", 98.5f }, { "c1cut", 10000 }, { "fm31", 50 },
                { "fmr31", 10 }, { "tail", 5000 } });
            pr ("Piano \xC3\xA9lectrique fongique", "Claviers", { { "spa", skFrappe }, { "sphard", 40 }, { "splen", 3 }, { "spcolor", 45 }, { "c1fb", 97 }, { "c1cut", 6000 },
                { "fm31", 30 }, { "fmr31", 1 }, { "feamt", 30 }, { "ofenvd", 400 }, { "vie", 15 }, { "intric", 30 }, { "tail", 2500 } });
            // --- séquences (la rafale au tempo, les échos, les couloirs)
            pr ("Pluie de spores", "S\xC3\xA9quences", { { "spa", skRafale }, { "sppulses", 7 }, { "spsync", 4 }, { "c1fb", 80 }, { "c1cut", 4000 }, { "c2mode", 2 }, { "c2div", 9 },
                { "c2fb", 40 }, { "c2level", 50 }, { "memamt", 30 }, { "tail", 2500 } });
            pr ("Rafale foug\xC3\xA8re", "S\xC3\xA9quences", { { "spa", skRafale }, { "sppulses", 5 }, { "spsync", 4 }, { "c1fb", 92 }, { "c1cut", 3500 }, { "c3div", 3 }, { "c3fb", 40 },
                { "c3level", 40 }, { "genon", 1 }, { "genlaw", 0 }, { "gench", 2 }, { "genmut", 0 }, { "genamt", 50 }, { "tail", 3000 } });
            pr ("Pas du sentier", "S\xC3\xA9quences", { { "spa", skRafale }, { "sprafmode", 1 }, { "spr2", 1 }, { "spr6", 0 }, { "spr11", 1 }, { "c1fb", 94 }, { "c2mode", 2 },
                { "c2div", 4 }, { "c2fb", 30 }, { "c2level", 35 }, { "genon", 1 }, { "genlaw", 4 }, { "gench", 1 }, { "genmut", 0 }, { "genamt", 40 }, { "genlen", 8 }, { "tail", 2500 } });
            pr ("Grains de lichen", "S\xC3\xA9quences", { { "spa", skRafale }, { "sppulses", 9 }, { "spsync", 4 }, { "spb", 1 + skGoutte }, { "spmix", 40 }, { "c1fb", 95 },
                { "c1cut", 5000 }, { "co1on", 1 }, { "co1dst", dPitch }, { "co1motif", 19 }, { "co1amt", 25 }, { "co1quant", 8 }, { "tail", 2000 } });
            pr ("Spores en \xC3\xA9" "cho", "S\xC3\xA9quences", { { "spa", skRafale }, { "sppulses", 3 }, { "spsync", 3 }, { "c1fb", 97 }, { "c2mode", 2 }, { "c2div", 9 }, { "c2fb", 55 },
                { "c2level", 50 }, { "c3div", 7 }, { "c3fb", 40 }, { "c3shift", 12 }, { "c3level", 30 }, { "memamt", 40 }, { "tail", 3000 } });
            pr ("Machine organique", "S\xC3\xA9quences", { { "spa", skRafale }, { "sppulses", 7 }, { "spsync", 4 }, { "c1mode", 0 }, { "c1time", 4 }, { "c1fb", 80 }, { "c1res", 40 },
                { "co1on", 1 }, { "co1dst", dch (0, xCut) }, { "co1motif", 2 }, { "co1amt", 60 }, { "co2on", 1 }, { "co2dst", dch (0, xTime) }, { "co2motif", 9 },
                { "co2amt", 30 }, { "g9", 40 }, { "tail", 1500 } });
            pr ("Pulsation de racines", "S\xC3\xA9quences", { { "spa", skRafale }, { "sppulses", 4 }, { "spsync", 4 }, { "splen", 40 }, { "c1pitch", -12 }, { "c1fb", 96 }, { "c1cut", 1500 },
                { "odmix", 30 }, { "ofroute", 1 }, { "fatype", 1 }, { "facut", 800 }, { "co1on", 1 }, { "co1dst", dFaCut }, { "co1motif", 7 }, { "co1amt", 50 }, { "tail", 800 } });
            pr ("Goutte \xC3\xA0 goutte", "S\xC3\xA9quences", { { "spa", skRafale }, { "sprafmode", 1 }, { "spr4", 0 }, { "spr7", 0 }, { "spr9", 0 }, { "spr13", 1 }, { "spb", 1 + skGoutte },
                { "spmix", 70 }, { "c1fb", 96 }, { "c1cut", 7000 }, { "c3div", 3 }, { "c3fb", 45 }, { "c3level", 40 }, { "c3verb", 40 }, { "intric", 40 }, { "tail", 3000 } });
            pr ("Psy roulant vivant", "S\xC3\xA9quences", { { "vmode", 1 }, { "spa", skRafale }, { "sppulses", 12 }, { "spsync", 4 }, { "splen", 15 }, { "spforce", 100 }, { "c1pitch", -12 },
                { "c1fb", 95 }, { "c1cut", 1800 }, { "c1sat", 30 }, { "ofroute", 1 }, { "fatype", 1 }, { "facut", 1100 }, { "fares", 30 }, { "odmix", 25 }, { "co1on", 1 },
                { "co1dst", dSpForce }, { "co1motif", 2 }, { "co1amt", -25 }, { "tail", 400 } });
            // --- percussions
            pr ("Kick spore", "Percussions", { { "vmode", 1 }, { "spa", skZap }, { "spcolor", 30 }, { "splen", 80 }, { "c1pitch", -12 }, { "c1fb", 40 }, { "c1cut", 1500 }, { "tail", 600 }, { "sr", 40 } });
            pr ("Tom de bois", "Percussions", { { "spa", skFrappe }, { "sphard", 40 }, { "splen", 4 }, { "c1pitch", -12 }, { "c1fb", 80 }, { "c1cut", 3000 }, { "peamt", 7 },
                { "ped", 60 }, { "tail", 500 } });
            pr ("Clave fongique", "Percussions", { { "spa", skClic }, { "c1mode", 0 }, { "c1time", 1.1f }, { "c1fb", 92 }, { "c1res", 30 }, { "c1cut", 6000 }, { "tail", 250 } });
            pr ("Caisse de spores", "Percussions", { { "spa", skCrepit }, { "spdensity", 800 }, { "splen", 80 }, { "spb", 1 + skFrappe }, { "spmix", 40 }, { "sd", 120 }, { "ss", 0 },
                { "c1mode", 0 }, { "c1time", 3 }, { "c1fb", 60 }, { "tail", 300 } });
            // --- organiques (le vivant, hors des sentiers battus)
            pr ("Ch\xC5\x93ur de mousses", "Organiques", { { "spa", skSouffle }, { "spnoise", 1 }, { "sa", 300 }, { "c1fb", 99 }, { "c1cut", 2000 }, { "c2mode", 1 }, { "c2fine", 8 },
                { "c2fb", 70 }, { "c2level", 40 }, { "c3mode", 1 }, { "c3pitch", 12 }, { "c3fine", -6 }, { "c3fb", 50 }, { "c3level", 25 }, { "ofroute", 2 },
                { "fatype", 6 }, { "facut", 800 }, { "fares", 60 }, { "ofbal", 60 }, { "vie", 70 }, { "intric", 70 }, { "tail", 4000 } });
            pr ("Respiration du r\xC3\xA9seau", "Organiques", { { "spa", skSouffle }, { "sa", 2000 }, { "sr", 3000 }, { "c1fb", 99 }, { "c2time", 600 }, { "c2fb", 50 }, { "c2level", 50 },
                { "g5", 40 }, { "co1on", 1 }, { "co1src", 1 }, { "co1dst", numDests + 4 }, { "co1amt", 50 }, { "lf1sync", 4 }, { "tail", 7000 } });
            pr ("Cr\xC3\xA9" "ature", "Organiques", { { "vmode", 2 }, { "glide", 200 }, { "spa", skArchet }, { "spbow", 10 }, { "sphard", 80 }, { "c1fb", 97 }, { "c1res", 40 },
                { "c2mode", 1 }, { "c2pitch", -5 }, { "c2level", 30 }, { "c2fb", 40 }, { "vie", 100 }, { "co1on", 1 }, { "co1dst", numDests + 9 }, { "co1motif", 19 },
                { "co1smooth", 60 }, { "co1amt", 60 }, { "co2on", 1 }, { "co2dst", dPitch }, { "co2motif", 20 }, { "co2smooth", 80 }, { "co2amt", 4 }, { "odmix", 20 }, { "tail", 1500 } });
            pr ("Insectes nocturnes", "Organiques", { { "spa", skCrepit }, { "spdensity", 6 }, { "spcolor", 95 }, { "c1pitch", 24 }, { "c1fb", 97 }, { "c2mode", 2 }, { "c2div", 5 },
                { "c2fb", 40 }, { "c2level", 35 }, { "vie", 90 }, { "orbon", 1 }, { "morphon", 1 }, { "o1shape", croc::osChaos }, { "ka", 3 }, { "kb", 14 },
                { "stwidth", 160 }, { "tail", 4000 } });
            pr ("For\xC3\xAAt de spores", "Organiques", { { "spa", skSpores }, { "spdensity", 30 }, { "splen", 50 }, { "memamt", 60 }, { "c2time", 450 }, { "c2fb", 50 }, { "c2verb", 60 },
                { "c2level", 50 }, { "genon", 1 }, { "genlaw", 0 }, { "gench", 1 }, { "genmut", 5 }, { "genamt", 40 }, { "intric", 50 }, { "tail", 6000 } });
            pr ("Batterie fant\xC3\xB4me", "Organiques", { { "memtrace", 2 }, { "memamt", 70 }, { "spa", skSpores }, { "spdensity", 40 }, { "splen", 40 }, { "c2mode", 2 }, { "c2div", 4 },
                { "c2fb", 50 }, { "c2level", 50 }, { "c2verb", 30 }, { "tail", 4000 } });

            // --- 29 nov. 2026 — MYCÉLIUM 2 « le réseau vivant » : sons qui tapent, réseau qui s'entretient et respire,
            // autorythmes, glitch qui se forme tout seul, vraie réverbération (réglages ajoutés : voir plus bas)
            pr ("Psy qui tape", "Basses", { { "vmode", 1 }, { "spa", skFrappe }, { "sphard", 70 }, { "splen", 4 }, { "c1fb", 95 }, { "c1cut", 2200 }, { "c1sat", 55 },
                { "ofroute", 2 }, { "ofbal", 0 }, { "fatype", 1 }, { "facut", 900 }, { "fares", 40 }, { "faenv", 65 }, { "ofenvd", 120 }, { "odtype", 1 }, { "oddrive", 35 },
                { "odmix", 30 }, { "tail", 220 }, { "sr", 50 }, { "punch", 70 }, { "dense", 75 } });
            pr ("Roulement du r\xC3\xA9seau", "Basses", { { "vmode", 1 }, { "spa", skFrappe }, { "sphard", 60 }, { "splen", 4 }, { "c1fb", 94 }, { "c1cut", 1600 }, { "c1sat", 40 },
                { "neton", 1 }, { "netsend", 70 }, { "netdiv", 4 }, { "netratio", 0 }, { "netfb", 55 }, { "netcross", 0 }, { "netcolor", -10 }, { "netdrive", 30 }, { "netlevel", 85 },
                { "ngmode", 2 }, { "ngtarget", 1 }, { "ngdiv", 4 }, { "ngs1", 0 }, { "ngs2", 1 }, { "ngs3", 1 }, { "ngs4", 1 }, { "ngs5", 0 }, { "ngs6", 1 }, { "ngs7", 1 }, { "ngs8", 1 },
                { "ngs9", 0 }, { "ngs10", 1 }, { "ngs11", 1 }, { "ngs12", 1 }, { "ngs13", 0 }, { "ngs14", 1 }, { "ngs15", 1 }, { "ngs16", 1 },
                { "punch", 50 }, { "dense", 70 }, { "tail", 300 } });
            pr ("Goa liquide", "Acide", { { "vmode", 1 }, { "glide", 50 }, { "spa", skClic }, { "c1fb", 90 }, { "c1cut", 1400 }, { "c1res", 45 }, { "ofroute", 2 }, { "ofbal", 0 },
                { "fatype", 7 }, { "facut", 650 }, { "fares", 78 }, { "faenv", 72 }, { "ofenvd", 130 }, { "odtype", 1 }, { "oddrive", 40 }, { "odmix", 35 },
                { "neton", 1 }, { "netsend", 28 }, { "netdiv", 7 }, { "netratio", 1 }, { "netfb", 60 }, { "netcolor", 45 }, { "netdrive", 50 }, { "netcross", 55 }, { "netlevel", 55 },
                { "punch", 35 }, { "dense", 65 }, { "tail", 300 } });
            pr ("Lead psy hurlant", "Leads", { { "vmode", 2 }, { "glide", 25 }, { "spa", skZap }, { "splen", 15 }, { "spcolor", 80 }, { "c1fb", 96 }, { "c1cut", 6000 }, { "c1res", 30 },
                { "c1sat", 40 }, { "fm31", 40 }, { "fmr31", 2 }, { "odtype", 4 }, { "oddrive", 55 }, { "odmix", 45 },
                { "neton", 1 }, { "netsend", 30 }, { "netdiv", 4 }, { "netratio", 2 }, { "netfb", 62 }, { "netcross", 60 }, { "netcolor", 40 }, { "netdrive", 60 }, { "netwob", 15 },
                { "netlevel", 60 }, { "rvmix", 15 }, { "rvsize", 55 }, { "rvdecay", 2 }, { "punch", 35 }, { "dense", 65 }, { "tail", 700 } });
            pr ("Corde qui respire", "Leads", { { "vmode", 2 }, { "glide", 40 }, { "spa", skClic }, { "spcolor", 60 }, { "c1fb", 103 }, { "c1cut", 4000 }, { "c1sat", 30 }, { "selfosc", 85 },
                { "vie", 40 }, { "rvmix", 22 }, { "rvsize", 70 }, { "rvdecay", 3 }, { "dense", 40 }, { "tail", 900 } });
            pr ("Koto du r\xC3\xA9seau", "Plucks", { { "spcolor", 70 }, { "c1fb", 96 }, { "c1cut", 6500 }, { "c1res", 15 }, { "c2mode", 1 }, { "c2pitch", 12 }, { "c2fb", 30 }, { "c2level", 20 },
                { "peamt", 1 }, { "ped", 40 }, { "feamt", 40 }, { "ofenvd", 300 }, { "vie", 35 },
                { "neton", 1 }, { "netsend", 30 }, { "netdiv", 9 }, { "netratio", 1 }, { "netfb", 55 }, { "netcross", 70 }, { "netcolor", 25 }, { "netback", 35 }, { "netlevel", 55 },
                { "rvmix", 28 }, { "rvsize", 75 }, { "rvdecay", 3.2f }, { "rvpre", 6 }, { "dense", 35 }, { "tail", 3500 } });
            pr ("R\xC3\xA9seau qui respire", "Nappes", { { "spa", skArchet }, { "spbow", 25 }, { "sphard", 40 }, { "spforce", 45 }, { "sa", 600 }, { "sr", 2000 }, { "c1pitch", -12 },
                { "c1fb", 99 }, { "c1cut", 2500 }, { "c2time", 600 }, { "c2fb", 40 }, { "c2level", 40 }, { "neton", 1 }, { "netsend", 35 }, { "netdiv", 1 }, { "netratio", 4 },
                { "netfb", 112 }, { "netbreath", 85 }, { "netcolor", -10 }, { "netshift", 7 },
                { "netdrive", 20 }, { "netwob", 35 }, { "netlevel", 60 }, { "rvmix", 40 }, { "rvsize", 90 }, { "rvdecay", 6 }, { "rvduck", 10 }, { "dense", 25 }, { "tail", 6000 },
                { "stwidth", 130 } });
            pr ("Cath\xC3\xA9" "drale vivante", "Atmosph\xC3\xA8res", { { "spa", skGoutte }, { "spb", 1 + skSouffle }, { "spmix", 50 }, { "c1fb", 98 }, { "c1cut", 6000 },
                { "neton", 1 }, { "netsend", 30 }, { "netsync", 0 }, { "nettime", 850 }, { "netratio", 6 }, { "netshift", 12 }, { "netfb", 70 }, { "netcolor", 10 }, { "netwob", 25 },
                { "netlevel", 50 }, { "rvmix", 55 }, { "rvsize", 100 }, { "rvdecay", 7.5f }, { "rvpre", 6 }, { "rvbright", 12000 }, { "dense", 20 }, { "tail", 8000 } });
            pr ("Larsen de spores", "Effets", { { "spa", skZap }, { "splen", 30 }, { "spcolor", 70 }, { "c1fb", 90 }, { "c1cut", 5000 },
                { "neton", 1 }, { "netsend", 50 }, { "netdiv", 9 }, { "netratio", 1 }, { "netfb", 122 }, { "netbreath", 70 }, { "netdrive", 55 }, { "netcolor", 20 }, { "netwob", 20 },
                { "netglitch", 15 }, { "netlevel", 60 }, { "rvmix", 20 }, { "dense", 40 }, { "tail", 5000 } });
            pr ("Givre par \xC3\xA0-coups", "Effets", { { "spa", skGoutte }, { "splen", 25 }, { "spcolor", 60 }, { "c1pitch", 12 }, { "c1fb", 97 }, { "c1cut", 9000 },
                { "neton", 1 }, { "netsend", 40 }, { "netdiv", 3 }, { "netfb", 80 }, { "netcross", 60 }, { "netcolor", 50 }, { "netlevel", 65 }, { "ngfreeze", 45 }, { "ngdiv", 3 },
                { "rvmix", 25 }, { "rvsize", 75 }, { "rvdecay", 3.5f }, { "dense", 35 }, { "tail", 5000 } });
            pr ("Hachoir vivant", "Glitch", { { "spa", skRafale }, { "sppulses", 9 }, { "spsync", 4 }, { "c1fb", 92 }, { "c1cut", 4000 }, { "c1sat", 30 },
                { "neton", 1 }, { "netsend", 35 }, { "netdiv", 4 }, { "netratio", 2 }, { "netfb", 95 }, { "netglitch", 50 }, { "netdrive", 50 }, { "netlevel", 60 },
                { "ngmode", 3 }, { "ngprob", 65 }, { "ngtarget", 3 }, { "ngdepth", 95 }, { "ngdiv", 4 }, { "ngcycle", 1 }, { "ngstut", 30 }, { "ngstdiv", 1 },
                { "punch", 45 }, { "dense", 60 }, { "tail", 2500 } });
            pr ("Orage de glitch", "Glitch", { { "spa", skClic }, { "spb", 1 + skZap }, { "spmix", 40 }, { "c1fb", 90 }, { "c2mode", 2 }, { "c2div", 5 }, { "c2fb", 60 }, { "c2level", 50 },
                { "fmmode", 1 }, { "fm12", 50 }, { "neton", 1 }, { "netsend", 40 }, { "netdiv", 5 }, { "netratio", 3 }, { "netfb", 105 }, { "selfosc", 50 }, { "netglitch", 60 },
                { "netdrive", 60 }, { "netbreath", 70 }, { "ngstut", 35 }, { "ngstdiv", 2 }, { "ngfreeze", 15 }, { "ngdiv", 4 }, { "ngmode", 3 }, { "ngprob", 75 }, { "ngtarget", 1 },
                { "netlevel", 60 }, { "punch", 40 }, { "dense", 60 }, { "tail", 3000 } });
            pr ("B\xC3\xA9gaiement fongique", "Glitch", { { "spa", skFrappe }, { "sphard", 70 }, { "splen", 4 }, { "c1fb", 95 }, { "c1cut", 5000 }, { "c2mode", 2 }, { "c2div", 4 },
                { "c2fb", 40 }, { "c2level", 40 }, { "ngstut", 55 }, { "ngstdiv", 1 }, { "ngdiv", 3 }, { "neton", 1 }, { "netsend", 25 }, { "netdiv", 4 }, { "netfb", 50 },
                { "netglitch", 20 }, { "netlevel", 50 }, { "punch", 40 }, { "dense", 55 }, { "tail", 2000 } });
            pr ("Porte euclidienne", "S\xC3\xA9quences", { { "spa", skArchet }, { "spbow", 40 }, { "spforce", 60 }, { "sa", 20 }, { "c1fb", 98 }, { "c1cut", 5000 }, { "c2mode", 1 },
                { "c2pitch", 12 }, { "c2level", 30 }, { "c2fb", 30 }, { "ngmode", 1 }, { "nghits", 7 }, { "ngdiv", 4 }, { "ngtarget", 3 }, { "ngdepth", 100 }, { "ngglide", 3 },
                { "neton", 1 }, { "netsend", 25 }, { "netdiv", 9 }, { "netfb", 55 }, { "netcolor", 30 }, { "netlevel", 45 }, { "rvmix", 22 }, { "rvsize", 70 }, { "rvdecay", 3 },
                { "dense", 45 }, { "tail", 1500 } });
            pr ("Coupure \xC3\xA0 la mesure", "S\xC3\xA9quences", { { "spa", skFrappe }, { "sphard", 50 }, { "splen", 4 }, { "c1fb", 96 }, { "c1cut", 4500 },
                { "neton", 1 }, { "netsend", 45 }, { "netdiv", 3 }, { "netfb", 92 }, { "netcross", 50 }, { "netdrive", 40 }, { "netcolor", 15 }, { "netlevel", 65 },
                { "ngmode", 1 }, { "ngdiv", 0 }, { "ngsteps", 4 }, { "nghits", 3 }, { "ngtarget", 0 }, { "ngglide", 10 }, { "rvmix", 18 }, { "dense", 45 }, { "tail", 4000 } });
            pr ("Tribe des racines", "S\xC3\xA9quences", { { "spa", skFrappe }, { "sphard", 45 }, { "splen", 5 }, { "c1pitch", -12 }, { "c1fb", 94 }, { "c1cut", 1500 }, { "c1sat", 40 },
                { "neton", 1 }, { "netsend", 40 }, { "netdiv", 4 }, { "netfb", 70 }, { "netdrive", 45 }, { "netcolor", 5 }, { "netlevel", 70 },
                { "ngmode", 3 }, { "ngprob", 80 }, { "ngdiv", 4 }, { "ngtarget", 1 }, { "ngcycle", 1 }, { "punch", 50 }, { "dense", 65 }, { "tail", 500 } });
            pr ("Kick du r\xC3\xA9seau", "Percussions", { { "vmode", 1 }, { "spa", skZap }, { "spcolor", 25 }, { "splen", 90 }, { "c1pitch", -12 }, { "c1fb", 45 }, { "c1cut", 1200 },
                { "odtype", 0 }, { "oddrive", 30 }, { "odmix", 25 }, { "punch", 80 }, { "dense", 75 }, { "tail", 500 }, { "sr", 40 } });
            pr ("Caisse broy\xC3\xA9" "e", "Percussions", { { "spa", skCrepit }, { "spdensity", 900 }, { "splen", 70 }, { "spb", 1 + skFrappe }, { "spmix", 45 }, { "sd", 110 }, { "ss", 0 },
                { "c1mode", 0 }, { "c1time", 2.5f }, { "c1fb", 70 }, { "neton", 1 }, { "netsend", 30 }, { "netdiv", 4 }, { "netfb", 45 }, { "netglitch", 35 }, { "netdrive", 60 },
                { "netlevel", 50 }, { "punch", 60 }, { "dense", 60 }, { "rvmix", 14 }, { "rvsize", 40 }, { "rvdecay", 1.2f }, { "tail", 400 } });

            // --- 29 nov. 2026 (soir, retour d'Henrico : « un son de gamelan ») : GAMELAN — métallophones et gongs de bronze,
            // dans les vrais accordages Slendro (11) et Pelog (12) : partiels inharmoniques des lames (×2,76 et ×5,4 :
            // +17,6 et +29,2 demi-tons), gongs à mamelon (léger glissé de hauteur à la frappe), et l'« ombak » balinais :
            // deux résonances accordées à quelques cents d'écart qui battent (5 à 7 battements par seconde).
            // Avec l'Orbitorium en marche, une orbite joue un degré de l'accordage (vrai gamelan).
            pr ("Saron de bronze", "Gamelan", { { "tunsys", 11 }, { "spa", skFrappe }, { "sphard", 85 }, { "splen", 3 }, { "spcolor", 75 }, { "c1fb", 98.5f }, { "c1cut", 9000 },
                { "c2mode", 1 }, { "c2pitch", 17 }, { "c2fine", 57 }, { "c2fb", 40 }, { "c2level", 40 }, { "c3mode", 1 }, { "c3pitch", 29 }, { "c3fine", 20 }, { "c3fb", 25 },
                { "c3level", 20 }, { "rvmix", 20 }, { "rvsize", 55 }, { "rvdecay", 2.5f }, { "dense", 40 }, { "punch", 25 }, { "tail", 3500 } });
            pr ("Gender qui bat", "Gamelan", { { "tunsys", 12 }, { "spa", skFrappe }, { "sphard", 35 }, { "splen", 6 }, { "spcolor", 40 }, { "c1fb", 99 }, { "c1cut", 5000 },
                { "c2mode", 1 }, { "c2pitch", 0 }, { "c2fine", 18 }, { "c2fb", 99 }, { "c2level", 60 }, { "c3mode", 1 }, { "c3pitch", 17 }, { "c3fine", 57 }, { "c3level", 15 },
                { "vie", 20 }, { "rvmix", 25 }, { "rvsize", 65 }, { "rvdecay", 3.5f }, { "dense", 35 }, { "tail", 5000 } });
            pr ("Bonang des racines", "Gamelan", { { "tunsys", 11 }, { "spa", skFrappe }, { "sphard", 70 }, { "splen", 4 }, { "c1fb", 98 }, { "c1cut", 6000 }, { "peamt", 1 },
                { "ped", 30 }, { "c2mode", 1 }, { "c2pitch", 12 }, { "c2fine", 30 }, { "c2level", 35 }, { "c3mode", 1 }, { "c3pitch", 19 }, { "c3fine", -30 }, { "c3level", 20 },
                { "fm12", 15 }, { "rvmix", 22 }, { "rvsize", 60 }, { "rvdecay", 2.8f }, { "dense", 40 }, { "punch", 20 }, { "tail", 3000 } });
            pr ("Gong ageng", "Gamelan", { { "tunsys", 11 }, { "spa", skFrappe }, { "sphard", 50 }, { "splen", 12 }, { "c1pitch", -24 }, { "c1fb", 99.5f }, { "c1cut", 2500 },
                { "c2mode", 1 }, { "c2pitch", 0 }, { "c2fine", 8 }, { "c2fb", 99 }, { "c2level", 60 }, { "c3mode", 1 }, { "c3pitch", 12 }, { "c3fine", 35 }, { "c3level", 30 },
                { "peamt", 1 }, { "ped", 120 }, { "vie", 30 }, { "rvmix", 35 }, { "rvsize", 90 }, { "rvdecay", 6 }, { "dense", 30 }, { "tail", 12000 } });
            pr ("Kempul brumeux", "Gamelan", { { "tunsys", 12 }, { "spa", skFrappe }, { "sphard", 45 }, { "splen", 8 }, { "c1pitch", -12 }, { "c1fb", 99 }, { "c1cut", 3500 },
                { "c2mode", 1 }, { "c2pitch", 0 }, { "c2fine", 12 }, { "c2fb", 98 }, { "c2level", 50 }, { "c3mode", 1 }, { "c3pitch", 15 }, { "c3fine", 40 }, { "c3level", 20 },
                { "peamt", 1 }, { "ped", 80 }, { "rvmix", 40 }, { "rvsize", 85 }, { "rvdecay", 5 }, { "rvduck", 20 }, { "dense", 30 }, { "tail", 8000 } });
            pr ("Gamelan balinais", "Gamelan", { { "tunsys", 12 }, { "spa", skFrappe }, { "sphard", 90 }, { "splen", 2 }, { "spcolor", 85 }, { "c1fb", 98.5f }, { "c1cut", 11000 },
                { "c2mode", 1 }, { "c2pitch", 0 }, { "c2fine", 25 }, { "c2fb", 98.5f }, { "c2level", 65 }, { "c3mode", 1 }, { "c3pitch", 17 }, { "c3fine", 57 }, { "c3level", 18 },
                { "neton", 1 }, { "netsend", 18 }, { "netdiv", 4 }, { "netfb", 35 }, { "netcross", 80 }, { "netcolor", 40 }, { "netlevel", 40 },
                { "rvmix", 22 }, { "rvsize", 60 }, { "rvdecay", 2.8f }, { "dense", 40 }, { "punch", 30 }, { "tail", 3500 } });

            // 28 nov. 2026 (soir) : TOURBILLON — les nappes, atmosphères, sons organiques et plusieurs effets tournent dans
            // l'espace (retour d'Henrico : « pas assez de sons qui tournent dans tous les sens, comme Croc Glacé »).
            // L'orbite de l'ORB (4 mesures) déplace les chambres 2 et 3 en sens opposés entre gauche et droite (petit
            // décalage qui balaie, avec un léger effet Doppler), l'orbe 3 promène le phaser de la chambre 2 et fait
            // respirer le filtre de la chambre 1. Rien n'est ajouté quand le son règle déjà ces commandes.
            {
                static const std::vector<std::pair<std::string, float>> sw {
                    { "Nappe spor\xC3\xA9" "e", 1.0f }, { "Drone de racines", 0.8f }, { "Cristal gel\xC3\xA9", 1.0f }, { "Orbe vivant", 1.0f },
                    { "Aube m\xC3\xA9tallique", 0.9f }, { "Brume de lichen", 1.0f }, { "Cath\xC3\xA9" "drale de spores", 0.8f }, { "Souffle des racines", 1.0f },
                    { "Mar\xC3\xA9" "e fongique", 1.0f }, { "Ch\xC5\x93ur de mousses", 0.8f }, { "Respiration du r\xC3\xA9seau", 0.9f }, { "For\xC3\xAAt de spores", 1.0f },
                    { "Insectes nocturnes", 1.0f }, { "Cr\xC3\xA9" "ature", 0.8f }, { "Tourbillon", 1.0f }, { "Mont\xC3\xA9" "e en spirale", 1.0f },
                    { "M\xC3\xA9moire du r\xC3\xA9seau", 0.9f }, { "Pluie d'\xC3\xA9toiles", 1.0f }, { "Sonar des profondeurs", 0.8f }, { "Archet vivant", 0.5f },
                    { "Fl\xC3\xBBte de bambou", 0.4f }, { "Pluie de spores", 0.6f }, { "Spores en \xC3\xA9" "cho", 0.8f }, { "Goutte \xC3\xA0 goutte", 0.6f },
                    { "Harpe de ros\xC3\xA9" "e", 0.5f }, { "Sitar sympathique", 0.5f } };
                for (auto& pz : m.presets)
                    for (const auto& e : sw)
                        if (pz.name == e.first)
                        {
                            const auto has = [&] (const char* id) { for (const auto& v : pz.values) if (v.first == id) return true; return false; };
                            const auto add = [&] (const char* id, float v) { if (! has (id)) pz.values.push_back ({ id, v }); };
                            const auto d = e.second;
                            add ("orbon", 1); add ("o1sync", 3);
                            add ("r3src", 2); add ("r3dst", (float) dch (1, xOffset)); add ("r3amt", 55.0f * d);
                            add ("r4src", 3); add ("r4dst", (float) dch (2, xOffset)); add ("r4amt", -55.0f * d);
                            add ("r5src", 4); add ("r5dst", (float) dch (1, xPhaser)); add ("r5amt", 45.0f * d);
                            add ("r6src", 5); add ("r6dst", (float) dch (0, xCut)); add ("r6amt", 12.0f * d);
                            add ("stwidth", 130);
                        }
            }

            // 29 nov. 2026 : l'enveloppe agit maintenant sur le son des frappes (voir render) et le relâchement par défaut
            // passe de 300 à 1 250 ms (la moitié de la Queue par défaut : le son de départ ne change pas). Les sons
            // d'usine gardent exactement leur son :
            //   - frappes seules : relâchement = moitié de la Queue. Même pente que la Queue (−40 dB en Relâchement,
            //     −80 dB en Queue), le son après le relâchement est donc identique. Leur ancien relâchement ne faisait
            //     rien sur une frappe ;
            //   - les autres (étincelle tenue) gardent le relâchement de 300 ms qu'ils avaient quand ils n'en
            //     donnaient pas.
            for (auto& pr : m.presets)
            {
                auto val = [&] (const char* id) -> float
                {
                    for (const auto& [k, v] : pr.values) if (k == id) return v;
                    for (const auto& x : m.params) if (x.id == id) return x.def;
                    return 0.0f;
                };
                auto put = [&] (const char* id, float v)
                {
                    for (auto& [k, x] : pr.values) if (k == id) { x = v; return; }
                    pr.values.push_back ({ id, v });
                };
                const auto a = (int) val ("spa"), b = (int) val ("spb") - 1;
                const auto mix = b >= 0 ? std::clamp (val ("spmix") / 100.0f, 0.0f, 1.0f) : 0.0f;
                const auto sust = (a > skZap ? 1.0f - mix : 0.0f) + (b > skZap ? mix : 0.0f);
                bool hasSr = false;
                for (const auto& kv : pr.values) hasSr = hasSr || kv.first == "sr";
                if (sust <= 0.0f) put ("sr", std::clamp (val ("tail") * 0.5f, 5.0f, 10000.0f));
                else if (! hasSr) put ("sr", 300.0f);
            }

            // 29 nov. 2026 — MYCÉLIUM 2 : les sons d'usine reprennent le réseau, la réverbération de sortie, le mordant et
            // la densité (retours d'Henrico : « pas de réinjection, pas assez d'agressivité, les volumes pas forts,
            // la réverb étouffe »). Les cordes d'Asie (koto, shamisen, sitar, harpe, corde, flûte) gardent leur caractère :
            // de l'espace et de la densité seulement. Un réglage déjà donné par le son n'est pas remplacé.
            {
                using PVs = std::vector<std::pair<std::string, float>>;
                static const std::vector<std::pair<std::string, PVs>> m2 {
                    { "Corde de myc\xC3\xA9lium", { { "rvmix", 22 }, { "rvsize", 60 }, { "rvdecay", 2.5f }, { "dense", 35 }, { "punch", 15 } } },
                    { "Koto fongique", { { "rvmix", 24 }, { "rvsize", 65 }, { "rvdecay", 2.8f }, { "rvpre", 6 }, { "neton", 1 }, { "netsend", 18 }, { "netdiv", 2 }, { "netfb", 35 },
                                         { "netcross", 60 }, { "netcolor", 30 }, { "netdrive", 10 }, { "netlevel", 55 }, { "dense", 35 } } },
                    { "Shamisen des spores", { { "rvmix", 16 }, { "rvsize", 45 }, { "rvdecay", 1.8f }, { "dense", 40 }, { "punch", 25 } } },
                    { "Harpe de ros\xC3\xA9" "e", { { "rvmix", 28 }, { "rvsize", 75 }, { "rvdecay", 3.5f }, { "dense", 30 } } },
                    { "Pizz de lichen", { { "rvmix", 18 }, { "rvsize", 50 }, { "rvdecay", 1.6f }, { "dense", 70 }, { "punch", 30 }, { "neton", 1 }, { "netsend", 22 }, { "netdiv", 9 },
                                          { "netfb", 40 }, { "netratio", 1 }, { "netcross", 70 }, { "netcolor", 35 }, { "netlevel", 60 } } },
                    { "Sitar sympathique", { { "rvmix", 22 }, { "rvsize", 70 }, { "rvdecay", 3 }, { "dense", 30 } } },
                    { "Basse psy roulante", { { "punch", 55 }, { "dense", 65 } } },
                    { "Grondement", { { "dense", 55 }, { "punch", 30 } } },
                    { "Basse corde tendue", { { "punch", 50 }, { "dense", 60 } } },
                    { "Basse FM ronde", { { "punch", 40 }, { "dense", 55 } } },
                    { "Sub fongique", { { "dense", 50 } } },
                    { "Squelch acide", { { "punch", 40 }, { "dense", 60 }, { "neton", 1 }, { "netsend", 22 }, { "netdiv", 9 }, { "netfb", 45 }, { "netcolor", 45 }, { "netdrive", 45 },
                                         { "netcross", 50 }, { "netlevel", 55 } } },
                    { "Basse acide liquide", { { "punch", 35 }, { "dense", 55 }, { "neton", 1 }, { "netsend", 18 }, { "netdiv", 3 }, { "netratio", 1 }, { "netfb", 40 }, { "netcolor", 50 },
                                               { "netdrive", 35 }, { "netlevel", 50 } } },
                    { "Acide mutant", { { "punch", 35 }, { "dense", 60 }, { "neton", 1 }, { "netsend", 25 }, { "netdiv", 7 }, { "netfb", 55 }, { "netcolor", 40 }, { "netdrive", 55 },
                                        { "netglitch", 12 }, { "netlevel", 55 } } },
                    { "Archet vivant", { { "rvmix", 20 }, { "rvsize", 60 }, { "rvdecay", 2.5f }, { "dense", 40 }, { "neton", 1 }, { "netsend", 25 }, { "netdiv", 9 }, { "netratio", 1 },
                                         { "netfb", 45 }, { "netcross", 55 }, { "netcolor", 20 }, { "netlevel", 55 } } },
                    { "Lead \xC3\xA9lectrique", { { "punch", 30 }, { "dense", 55 }, { "neton", 1 }, { "netsend", 28 }, { "netdiv", 9 }, { "netratio", 1 }, { "netfb", 50 }, { "netcross", 60 },
                                                  { "netcolor", 30 }, { "netdrive", 40 }, { "netlevel", 55 }, { "rvmix", 14 } } },
                    { "Fl\xC3\xBBte de bambou", { { "rvmix", 24 }, { "rvsize", 70 }, { "rvdecay", 3 }, { "dense", 30 }, { "neton", 1 }, { "netsend", 15 }, { "netdiv", 2 }, { "netfb", 30 },
                                                  { "netcolor", 10 }, { "netlevel", 45 } } },
                    { "Lead squelch glissant", { { "punch", 30 }, { "dense", 55 }, { "neton", 1 }, { "netsend", 25 }, { "netdiv", 4 }, { "netratio", 2 }, { "netfb", 55 }, { "netcolor", 35 },
                                                 { "netdrive", 50 }, { "netwob", 25 }, { "netlevel", 55 } } },
                    { "Nappe spor\xC3\xA9" "e", { { "rvmix", 30 }, { "rvsize", 85 }, { "rvdecay", 5 }, { "rvduck", 15 }, { "dense", 25 }, { "neton", 1 }, { "netsend", 25 }, { "netdiv", 2 },
                                                  { "netratio", 4 }, { "netfb", 70 }, { "netcross", 60 }, { "netcolor", -60 }, { "netwob", 35 }, { "netbreath", 60 }, { "netlevel", 60 } } },
                    { "Drone de racines", { { "rvmix", 35 }, { "rvsize", 90 }, { "rvdecay", 6 }, { "dense", 25 } } },
                    { "Cristal gel\xC3\xA9", { { "rvmix", 40 }, { "rvsize", 85 }, { "rvdecay", 6 }, { "rvbright", 14000 }, { "dense", 25 }, { "neton", 1 }, { "netsend", 25 }, { "netsync", 0 },
                                               { "nettime", 700 }, { "netshift", 12 }, { "netfb", 55 }, { "netcolor", 20 }, { "netwob", 15 }, { "netlevel", 50 } } },
                    { "Orbe vivant", { { "rvmix", 35 }, { "rvsize", 80 }, { "rvdecay", 5 }, { "dense", 30 }, { "neton", 1 }, { "netsend", 20 }, { "netdiv", 1 }, { "netfb", 65 },
                                       { "netcolor", -30 }, { "netwob", 40 }, { "netbreath", 70 }, { "netlevel", 55 } } },
                    { "Aube m\xC3\xA9tallique", { { "rvmix", 38 }, { "rvsize", 85 }, { "rvdecay", 6 }, { "dense", 25 } } },
                    { "Brume de lichen", { { "rvmix", 45 }, { "rvsize", 95 }, { "rvdecay", 7 }, { "dense", 20 }, { "neton", 1 }, { "netsend", 22 }, { "netsync", 0 }, { "nettime", 1100 },
                                           { "netshift", 12 }, { "netfb", 60 }, { "netcolor", 75 }, { "netwob", 20 }, { "netlevel", 65 } } },
                    { "Cath\xC3\xA9" "drale de spores", { { "rvmix", 45 }, { "rvsize", 100 }, { "rvdecay", 7 }, { "dense", 20 } } },
                    { "Souffle des racines", { { "rvmix", 40 }, { "rvsize", 90 }, { "rvdecay", 6 }, { "dense", 20 } } },
                    { "Mar\xC3\xA9" "e fongique", { { "rvmix", 40 }, { "rvsize", 90 }, { "rvdecay", 6 }, { "dense", 20 }, { "neton", 1 }, { "netsend", 20 }, { "netdiv", 1 }, { "netfb", 70 },
                                                    { "netcolor", -35 }, { "netwob", 50 }, { "netbreath", 80 }, { "netlevel", 50 } } },
                    { "Zap laser", { { "rvmix", 20 }, { "rvsize", 60 }, { "rvdecay", 2 }, { "neton", 1 }, { "netsend", 30 }, { "netdiv", 4 }, { "netratio", 3 }, { "netfb", 60 },
                                     { "netcolor", 40 }, { "netdrive", 40 }, { "netshift", -5 }, { "netlevel", 55 }, { "dense", 40 }, { "punch", 30 } } },
                    { "Foug\xC3\xA8re qui pousse", { { "rvmix", 25 }, { "rvsize", 70 }, { "rvdecay", 3.5f }, { "dense", 30 } } },
                    { "Tourbillon", { { "rvmix", 30 }, { "rvsize", 80 }, { "rvdecay", 4 }, { "dense", 30 } } },
                    { "M\xC3\xA9moire du r\xC3\xA9seau", { { "rvmix", 30 }, { "rvsize", 80 }, { "rvdecay", 4 }, { "dense", 35 }, { "neton", 1 }, { "netsend", 25 }, { "netdiv", 2 },
                                                            { "netfb", 80 }, { "netglitch", 15 }, { "netback", 30 }, { "netlevel", 55 } } },
                    { "Pluie d'\xC3\xA9toiles", { { "rvmix", 30 }, { "rvsize", 85 }, { "rvdecay", 4.5f }, { "dense", 30 } } },
                    { "Sonar des profondeurs", { { "rvmix", 30 }, { "rvsize", 90 }, { "rvdecay", 5 }, { "dense", 30 } } },
                    { "Mont\xC3\xA9" "e en spirale", { { "rvmix", 30 }, { "rvsize", 80 }, { "rvdecay", 4 }, { "dense", 30 } } },
                    { "Ruche \xC3\xA9lectrique", { { "rvmix", 18 }, { "rvsize", 55 }, { "rvdecay", 2 }, { "dense", 45 }, { "punch", 20 }, { "neton", 1 }, { "netsend", 25 }, { "netdiv", 5 },
                                                   { "netfb", 70 }, { "netglitch", 25 }, { "netdrive", 50 }, { "netlevel", 55 } } },
                    { "Larmes de verre", { { "rvmix", 30 }, { "rvsize", 80 }, { "rvdecay", 4.5f }, { "dense", 30 } } },
                    { "Temp\xC3\xAAte", { { "dense", 50 }, { "punch", 30 }, { "neton", 1 }, { "netsend", 30 }, { "netdiv", 4 }, { "netfb", 85 }, { "netglitch", 40 }, { "netdrive", 50 },
                                          { "netcolor", 15 }, { "netlevel", 60 }, { "ngstut", 25 }, { "ngdiv", 4 }, { "ngfreeze", 10 }, { "rvmix", 15 } } },
                    { "Glitch FM", { { "dense", 50 }, { "punch", 40 }, { "neton", 1 }, { "netsend", 30 }, { "netdiv", 5 }, { "netratio", 2 }, { "netfb", 80 }, { "netglitch", 45 },
                                     { "netdrive", 45 }, { "netlevel", 60 }, { "ngstut", 30 }, { "ngstdiv", 1 }, { "ngdiv", 4 }, { "ngmode", 3 }, { "ngprob", 70 }, { "ngtarget", 1 } } },
                    { "Hachoir de spores", { { "dense", 55 }, { "punch", 45 }, { "ngmode", 3 }, { "ngprob", 65 }, { "ngtarget", 3 }, { "ngdiv", 4 }, { "ngdepth", 90 }, { "ngstut", 20 },
                                             { "neton", 1 }, { "netsend", 25 }, { "netdiv", 4 }, { "netfb", 70 }, { "netglitch", 30 }, { "netlevel", 55 } } },
                    { "B\xC3\xA9gaiement", { { "dense", 50 }, { "punch", 40 }, { "ngstut", 45 }, { "ngstdiv", 1 }, { "ngdiv", 3 }, { "neton", 1 }, { "netsend", 20 }, { "netdiv", 3 },
                                             { "netfb", 60 }, { "netglitch", 25 }, { "netlevel", 50 } } },
                    { "Cloche fongique", { { "rvmix", 28 }, { "rvsize", 75 }, { "rvdecay", 4 }, { "dense", 30 } } },
                    { "Gong de racines", { { "rvmix", 30 }, { "rvsize", 85 }, { "rvdecay", 5.5f }, { "dense", 25 } } },
                    { "Cloches FM accord\xC3\xA9" "es", { { "rvmix", 26 }, { "rvsize", 75 }, { "rvdecay", 4 }, { "dense", 35 }, { "neton", 1 }, { "netsend", 15 }, { "netdiv", 2 },
                                                          { "netfb", 40 }, { "netcolor", 30 }, { "netlevel", 45 } } },
                    { "Piano \xC3\xA9lectrique fongique", { { "rvmix", 18 }, { "rvsize", 55 }, { "rvdecay", 2.2f }, { "dense", 35 }, { "punch", 15 } } },
                    { "Pluie de spores", { { "rvmix", 18 }, { "dense", 40 }, { "neton", 1 }, { "netsend", 22 }, { "netdiv", 9 }, { "netfb", 55 }, { "netcross", 70 }, { "netcolor", 30 },
                                           { "netlevel", 50 }, { "ngmode", 1 }, { "nghits", 7 }, { "ngdiv", 4 }, { "ngtarget", 1 }, { "ngdepth", 85 } } },
                    { "Rafale foug\xC3\xA8re", { { "rvmix", 18 }, { "dense", 40 }, { "punch", 25 }, { "neton", 1 }, { "netsend", 25 }, { "netdiv", 3 }, { "netfb", 60 }, { "netlevel", 50 },
                                                 { "ngmode", 1 }, { "nghits", 5 }, { "ngtarget", 1 }, { "ngdepth", 90 } } },
                    { "Pas du sentier", { { "rvmix", 15 }, { "dense", 40 }, { "punch", 25 } } },
                    { "Grains de lichen", { { "rvmix", 20 }, { "dense", 40 }, { "neton", 1 }, { "netsend", 20 }, { "netdiv", 9 }, { "netfb", 50 }, { "netcolor", 35 }, { "netlevel", 50 } } },
                    { "Spores en \xC3\xA9" "cho", { { "rvmix", 22 }, { "dense", 35 }, { "neton", 1 }, { "netsend", 25 }, { "netdiv", 7 }, { "netfb", 70 }, { "netcolor", 25 }, { "netlevel", 45 },
                                                    { "ngmode", 2 }, { "ngtarget", 1 }, { "ngdepth", 80 } } },
                    { "Machine organique", { { "dense", 45 }, { "punch", 35 }, { "ngstut", 15 }, { "ngdiv", 4 }, { "neton", 1 }, { "netsend", 20 }, { "netdiv", 4 }, { "netfb", 65 },
                                             { "netglitch", 20 }, { "netdrive", 40 }, { "netlevel", 50 } } },
                    { "Pulsation de racines", { { "dense", 55 }, { "punch", 40 } } },
                    { "Goutte \xC3\xA0 goutte", { { "rvmix", 25 }, { "dense", 35 }, { "neton", 1 }, { "netsend", 20 }, { "netdiv", 9 }, { "netfb", 55 }, { "netcross", 80 }, { "netlevel", 45 } } },
                    { "Psy roulant vivant", { { "dense", 65 }, { "punch", 50 } } },
                    { "Kick spore", { { "dense", 60 }, { "punch", 60 } } },
                    { "Tom de bois", { { "dense", 50 }, { "punch", 50 }, { "rvmix", 12 }, { "rvsize", 35 }, { "rvdecay", 1 } } },
                    { "Clave fongique", { { "dense", 80 }, { "punch", 50 }, { "rvmix", 14 }, { "rvsize", 40 }, { "rvdecay", 1.2f } } },
                    { "Caisse de spores", { { "dense", 55 }, { "punch", 50 }, { "rvmix", 14 }, { "rvsize", 45 }, { "rvdecay", 1.3f } } },
                    { "Ch\xC5\x93ur de mousses", { { "rvmix", 35 }, { "rvsize", 85 }, { "rvdecay", 5 }, { "dense", 25 } } },
                    { "Respiration du r\xC3\xA9seau", { { "rvmix", 35 }, { "rvsize", 85 }, { "rvdecay", 5 }, { "dense", 25 }, { "neton", 1 }, { "netsend", 25 }, { "netdiv", 1 },
                                                         { "netfb", 105 }, { "netbreath", 90 }, { "netcolor", -25 }, { "netwob", 30 }, { "netlevel", 50 } } },
                    { "Cr\xC3\xA9" "ature", { { "rvmix", 22 }, { "rvsize", 60 }, { "rvdecay", 2.5f }, { "dense", 40 }, { "neton", 1 }, { "netsend", 22 }, { "netdiv", 9 }, { "netfb", 50 },
                                              { "netshift", -5 }, { "netwob", 40 }, { "netlevel", 45 }, { "netglitch", 10 } } },
                    { "Insectes nocturnes", { { "rvmix", 30 }, { "rvsize", 80 }, { "rvdecay", 4 }, { "dense", 25 } } },
                    { "For\xC3\xAAt de spores", { { "rvmix", 35 }, { "rvsize", 90 }, { "rvdecay", 5 }, { "dense", 25 } } },
                    { "Batterie fant\xC3\xB4me", { { "dense", 40 }, { "rvmix", 20 }, { "neton", 1 }, { "netsend", 20 }, { "netdiv", 4 }, { "netfb", 60 }, { "netglitch", 20 }, { "ngstut", 15 },
                                                   { "netlevel", 50 } } } };
                for (auto& pz : m.presets)
                    for (const auto& e : m2)
                        if (pz.name == e.first)
                            for (const auto& [k, v] : e.second)
                            {
                                bool has = false;
                                for (const auto& kv : pz.values) has = has || kv.first == k;
                                if (! has) pz.values.push_back ({ k, v });
                            }
            }

            // niveaux mesurés (tools/PresetCheck) : -16 LUFS, -18 pour les effets ; 28 nov. 2026 (soir) : -13,5 pour les nappes,
            // atmosphères et sons organiques (mesurés sur un accord de 4 notes, ils se jouent souvent note à note)
            {
                static const std::vector<std::pair<std::string, float>> lv {
                    { "Init", 3.4f },
                    { "Acide mutant", -14.0f },
                    { "Archet vivant", -8.8f },
                    { "Aube m\xC3\xA9tallique", -9.4f },
                    { "Basse FM ronde", 1.7f },
                    { "Basse acide liquide", -15.4f },
                    { "Basse corde tendue", 3.1f },
                    { "Basse psy roulante", -0.2f },
                    { "Batterie fant\xC3\xB4me", -4.4f },
                    { "Brume de lichen", 9.5f },
                    { "B\xC3\xA9gaiement", 2.5f },
                    { "Caisse de spores", -10.3f },
                    { "Cath\xC3\xA9" "drale de spores", -4.6f },
                    { "Ch\xC5\x93ur de mousses", -5.0f },
                    { "Clave fongique", 8.6f },
                    { "Cloche fongique", -0.8f },
                    { "Cloches FM accord\xC3\xA9" "es", 0.4f },
                    { "Corde de myc\xC3\xA9lium", 1.4f },
                    { "Cristal gel\xC3\xA9", 3.8f },
                    { "Cr\xC3\xA9" "ature", -9.9f },
                    { "Drone de racines", -4.4f },
                    { "Fl\xC3\xBBte de bambou", 11.0f },
                    { "For\xC3\xAAt de spores", -16.1f },
                    { "Foug\xC3\xA8re qui pousse", -2.4f },
                    { "Glitch FM", 3.2f },
                    { "Gong de racines", -4.7f },
                    { "Goutte \xC3\xA0 goutte", -1.5f },
                    { "Grains de lichen", 1.7f },
                    { "Grondement", 0.1f },
                    { "Hachoir de spores", -10.4f },
                    { "Harpe de ros\xC3\xA9" "e", -5.0f },
                    { "Insectes nocturnes", 3.4f },
                    { "Kick spore", -3.3f },
                    { "Koto fongique", -3.4f },
                    { "Larmes de verre", 2.7f },
                    { "Lead squelch glissant", -16.4f },
                    { "Lead \xC3\xA9lectrique", 2.4f },
                    { "Machine organique", -11.0f },
                    { "Mar\xC3\xA9" "e fongique", 2.6f },
                    { "Mont\xC3\xA9" "e en spirale", 4.7f },
                    { "M\xC3\xA9moire du r\xC3\xA9seau", -12.9f },
                    { "Nappe spor\xC3\xA9" "e", 4.7f },
                    { "Orbe vivant", -14.8f },
                    { "Pas du sentier", -6.9f },
                    { "Piano \xC3\xA9lectrique fongique", -1.4f },
                    { "Pizz de lichen", 7.5f },
                    { "Pluie d'\xC3\xA9toiles", -2.0f },
                    { "Pluie de spores", 2.3f },
                    { "Pulsation de racines", 0.5f },
                    { "Rafale foug\xC3\xA8re", 1.8f },
                    { "Respiration du r\xC3\xA9seau", -0.2f },
                    { "Ruche \xC3\xA9lectrique", -6.3f },
                    { "Shamisen des spores", -2.6f },
                    { "Sitar sympathique", -4.6f },
                    { "Sonar des profondeurs", -5.3f },
                    { "Souffle des racines", 2.5f },
                    { "Spores en \xC3\xA9" "cho", -1.0f },
                    { "Squelch acide", -14.1f },
                    { "Sub fongique", 11.2f },
                    { "Temp\xC3\xAAte", -13.2f },
                    { "Tom de bois", 6.7f },
                    { "Tourbillon", 2.8f },
                    { "Zap laser", -6.7f },
                    { "Psy roulant vivant", 1.4f },
                    { "Psy qui tape", -4.5f },
                    { "Roulement du r\xC3\xA9seau", -2.1f },
                    { "Goa liquide", -12.3f },
                    { "Lead psy hurlant", -11.4f },
                    { "Corde qui respire", -0.6f },
                    { "Koto du r\xC3\xA9seau", -3.7f },
                    { "R\xC3\xA9seau qui respire", -12.6f },
                    { "Cath\xC3\xA9" "drale vivante", -1.2f },
                    { "Larsen de spores", -3.5f },
                    { "Givre par \xC3\xA0-coups", 0.5f },
                    { "Hachoir vivant", -9.3f },
                    { "Orage de glitch", -4.1f },
                    { "B\xC3\xA9gaiement fongique", -7.3f },
                    { "Porte euclidienne", -15.2f },
                    { "Coupure \xC3\xA0 la mesure", -1.9f },
                    { "Tribe des racines", -1.9f },
                    { "Kick du r\xC3\xA9seau", -6.6f },
                    { "Caisse broy\xC3\xA9" "e", -12.1f },
                    { "Saron de bronze", -5.6f },
                    { "Gender qui bat", -11.9f },
                    { "Bonang des racines", -4.3f },
                    { "Gong ageng", -4.2f },
                    { "Kempul brumeux", -10.1f },
                    { "Gamelan balinais", -11.8f } };
                for (auto& pz : m.presets)
                    for (const auto& e : lv)
                        if (pz.name == e.first) pz.values.push_back ({ "level", e.second });
            }

            HubSpec hub;
            hub.extEnvs = { "Env. \xC3\xA9tincelle", "Env. filtre", "Env. hauteur" };
            hub.envs = 2; hub.firstEnv = 1; hub.envName = "Env. libre";
            hub.lfos = 2; hub.firstLfo = 1;
            hub.slots = 16; hub.macros = 4; hub.arp = true; hub.arpSteps = true;
            hub.extraSources = extraNames();
            addModHub (m, hub);
            resolveHubPresetDests (m);
            // 29 nov. 2026 — MYCÉLIUM 2 « le réseau vivant » (retours d'essais d'Henrico : pas assez de vie, pas de
            // réinjection qui se forme toute seule, réverbération qui étouffe, volumes trop sages). Réglages ajoutés après
            // la modulation commune : dans un projet plus ancien, réseau, autorythme, réverbération de sortie, mordant,
            // densité et vie des boucles sont à l'arrêt (valeurs par défaut) : le son ne change pas.
            {
                const auto& dv = croc::divNames();
                const std::vector<std::string> ny { "Non", "Oui" };
                m.params.push_back (C ("neton", "R\xC3\xA9seau", { "Arr\xC3\xAAt", "Marche" }));
                m.params.push_back (P ("netsend", "R\xC3\xA9seau : envoi", "%", 0, 100, 50));
                m.params.push_back (C ("netsync", "R\xC3\xA9seau : temps sur", { "Libre", "Tempo" }, 1));
                m.params.push_back (P ("nettime", "R\xC3\xA9seau : temps", "ms", 1, 4000, 250, 0.35f));
                m.params.push_back (C ("netdiv", "R\xC3\xA9seau : division", dv, 9));
                m.params.push_back (C ("netratio", "R\xC3\xA9seau : temps de droite", { "Le m\xC3\xAAme", "\xC3\x97 3/4", "\xC3\x97 2/3", "\xC3\x97 1/2",
                                                                                         "\xC3\x97 4/3", "\xC3\x97 3/2", "\xC3\x97 0,618 (dor\xC3\xA9)" }, 1));
                m.params.push_back (P ("netfb", "R\xC3\xA9seau : r\xC3\xA9injection", "%", 0, 130, 60));
                m.params.push_back (P ("netcross", "R\xC3\xA9seau : croisement", "%", 0, 100, 35));
                m.params.push_back (P ("netcolor", "R\xC3\xA9seau : couleur", "%", -100, 100, 0));
                m.params.push_back (P ("netdrive", "R\xC3\xA9seau : morsure", "%", 0, 100, 25));
                m.params.push_back (P ("netshift", "R\xC3\xA9seau : transpo", "dt", -12, 12, 0));
                m.params.push_back (P ("netwob", "R\xC3\xA9seau : flottement", "%", 0, 100, 10));
                m.params.push_back (P ("netglitch", "R\xC3\xA9seau : glitch", "%", 0, 100, 0));
                m.params.push_back (P ("netback", "R\xC3\xA9seau : retour aux cordes", "%", 0, 100, 0));
                m.params.push_back (P ("netbreath", "R\xC3\xA9seau : respiration", "%", 0, 100, 50));
                m.params.push_back (P ("netlevel", "R\xC3\xA9seau : niveau", "%", 0, 150, 80));
                m.params.push_back (I ("netseed", "R\xC3\xA9seau : graine", "", 1, 999, 1));
                // autorythme : une porte au tempo sur la réinjection, le retour, l'entrée ou tout le son
                m.params.push_back (C ("ngmode", "Autorythme", { "Arr\xC3\xAAt", "Euclidien", "Pas dessin\xC3\xA9s", "Hasard" }));
                m.params.push_back (C ("ngdiv", "Autorythme : pas", dv, 4));
                m.params.push_back (I ("nghits", "Autorythme : coups", "", 1, 16, 5));
                m.params.push_back (I ("ngsteps", "Autorythme : longueur", "pas", 2, 16, 16));
                m.params.push_back (I ("ngrot", "Autorythme : d\xC3\xA9" "calage", "pas", 0, 15, 0));
                m.params.push_back (P ("ngprob", "Autorythme : probabilit\xC3\xA9", "%", 0, 100, 100));
                m.params.push_back (C ("ngcycle", "Autorythme : le hasard revient", { "Chaque mesure", "Toutes les 2 mesures", "Toutes les 4 mesures",
                                                                                     "Toutes les 8 mesures", "Jamais" }, 1));
                m.params.push_back (P ("ngdepth", "Autorythme : profondeur", "%", 0, 100, 100));
                m.params.push_back (C ("ngtarget", "Autorythme : coupe", { "La r\xC3\xA9injection", "Le retour", "L'entr\xC3\xA9" "e", "Tout le son" }, 1));
                m.params.push_back (P ("ngglide", "Autorythme : fondu", "ms", 1, 60, 4, 0.5f));
                {
                    static constexpr int def332[16] { 1, 0, 0, 1, 0, 0, 1, 0, 1, 0, 0, 1, 0, 0, 1, 0 }; // 3-3-2 : x..x..x.x..x..x.
                    for (int k = 0; k < 16; ++k) m.params.push_back (C ("ngs" + std::to_string (k + 1), "Autorythme : pas " + std::to_string (k + 1), ny, def332[k]));
                }
                m.params.push_back (P ("ngfreeze", "Gel par \xC3\xA0-coups", "%", 0, 100, 0));
                m.params.push_back (P ("ngstut", "B\xC3\xA9gaiement", "%", 0, 100, 0));
                m.params.push_back (C ("ngstdiv", "B\xC3\xA9gaiement : morceau", { "1/16", "1/32", "1/64", "1/16T", "1/32T" }, 1));
                // réverbération de sortie (huit lignes, celle de l'effet « Nave »), pré-délai au tempo, effacement
                m.params.push_back (P ("rvmix", "R\xC3\xA9verb\xC3\xA9ration", "%", 0, 100, 0));
                m.params.push_back (P ("rvsize", "R\xC3\xA9verb\xC3\xA9ration : espace", "%", 0, 100, 60));
                m.params.push_back (P ("rvdecay", "R\xC3\xA9verb\xC3\xA9ration : dur\xC3\xA9" "e", "s", 0.2f, 20, 3, 0.4f));
                m.params.push_back (C ("rvpre", "R\xC3\xA9verb\xC3\xA9ration : pr\xC3\xA9-d\xC3\xA9lai", { "0 ms", "10 ms", "20 ms", "40 ms", "1/64", "1/32", "1/16", "1/8" }, 5));
                m.params.push_back (P ("rvbright", "R\xC3\xA9verb\xC3\xA9ration : brillance", "Hz", 1500, 18000, 9000, 0.4f));
                m.params.push_back (P ("rvlow", "R\xC3\xA9verb\xC3\xA9ration : coupe-bas", "Hz", 20, 1000, 180, 0.4f));
                m.params.push_back (P ("rvhigh", "R\xC3\xA9verb\xC3\xA9ration : coupe-haut", "Hz", 2000, 20000, 14000, 0.4f));
                m.params.push_back (P ("rvduck", "R\xC3\xA9verb\xC3\xA9ration : effacement", "%", 0, 100, 35));
                m.params.push_back (P ("rvwidth", "R\xC3\xA9verb\xC3\xA9ration : largeur", "%", 0, 150, 120));
                m.params.push_back (C ("rvfreeze", "R\xC3\xA9verb\xC3\xA9ration : gel", ny));
                // mordant, densité, vie des boucles
                m.params.push_back (P ("punch", "Mordant", "%", 0, 100, 0));
                m.params.push_back (P ("dense", "Densit\xC3\xA9", "%", 0, 100, 0));
                m.params.push_back (P ("selfosc", "Vie des boucles", "%", 0, 100, 0));
                // 1er déc. 2026 (retour d'Henrico) : l'enveloppe Filtre aussi sur les chambres 2 et 3
                m.params.push_back (P ("fe2amt", "Env. filtre \xE2\x86\x92 chambre 2", "%", -100, 100, 0));
                m.params.push_back (P ("fe3amt", "Env. filtre \xE2\x86\x92 chambre 3", "%", -100, 100, 0));
                m.sections.push_back ({ "net", "R\xC3\xA9seau vivant", "fx", { "neton", "netsend", "netfb", "netcross", "netcolor", "netdrive", "netlevel", "netback" }, "fx" });
                m.sections.push_back ({ "nettime", "R\xC3\xA9seau : temps et vie", "fx", { "netsync", "nettime", "netdiv", "netratio", "netshift", "netwob", "netbreath", "netglitch" }, "fx" });
                m.sections.push_back ({ "netgate", "Autorythme", "fx", { "ngmode", "ngdiv", "nghits", "ngsteps", "ngrot", "ngprob", "ngdepth", "ngtarget" }, "fx" });
                m.sections.push_back ({ "netgate2", "Autorythme : hasard, gel, b\xC3\xA9gaiement", "fx", { "ngcycle", "netseed", "ngglide", "ngfreeze", "ngstut", "ngstdiv" }, "fx" });
                {
                    std::vector<std::string> a, b;
                    for (int k = 0; k < 8; ++k) { a.push_back ("ngs" + std::to_string (k + 1)); b.push_back ("ngs" + std::to_string (k + 9)); }
                    m.sections.push_back ({ "netsteps1", "Autorythme : pas 1 \xC3\xA0 8", "fx", a, "fx" });
                    m.sections.push_back ({ "netsteps2", "Autorythme : pas 9 \xC3\xA0 16", "fx", b, "fx" });
                }
                m.sections.push_back ({ "outverb", "Sortie : r\xC3\xA9verb\xC3\xA9ration", "reverb", { "rvmix", "rvsize", "rvdecay", "rvpre", "rvbright", "rvlow", "rvhigh", "rvduck" }, "fx" });
                m.sections.push_back ({ "outpunch", "Sortie : mordant et densit\xC3\xA9", "comp", { "punch", "dense", "selfosc", "rvwidth", "rvfreeze" }, "amp" });
            }
            orbi::addMelodicAll (m); // 29 nov. 2026 : Orbitorium mélodique (réglages à la fin : projets plus anciens à l'arrêt)
            return m;
        }();
        return d;
    }

    /** 29 nov. 2026 (Mycélium 2) : positions des réglages ajoutés après la modulation commune (réseau, autorythme,
        réverbération de sortie, mordant, densité, vie des boucles), lues une fois. */
    struct NetIx
    {
        int on, send, sync, time, div, ratio, fb, cross, color, drive, shift, wob, glitch, back, breath, level, seed,
            gmode, gdiv, ghits, gsteps, grot, gprob, gcycle, gdepth, gtarget, gglide, gs1, gfreeze, gstut, gstdiv,
            rvmix, rvsize, rvdecay, rvpre, rvbright, rvlow, rvhigh, rvduck, rvwidth, rvfreeze, punch, dense, selfosc,
            fe2, fe3; // 1er déc. 2026 : enveloppe Filtre des chambres 2 et 3
    };
    inline const NetIx& netIx()
    {
        static const NetIx x = []
        {
            const auto& d = desc();
            auto i = [&d] (const char* id) { const auto k = d.indexOf (id); return k < 0 ? 0 : k; };
            return NetIx { i ("neton"), i ("netsend"), i ("netsync"), i ("nettime"), i ("netdiv"), i ("netratio"), i ("netfb"), i ("netcross"),
                           i ("netcolor"), i ("netdrive"), i ("netshift"), i ("netwob"), i ("netglitch"), i ("netback"), i ("netbreath"), i ("netlevel"),
                           i ("netseed"), i ("ngmode"), i ("ngdiv"), i ("nghits"), i ("ngsteps"), i ("ngrot"), i ("ngprob"), i ("ngcycle"), i ("ngdepth"),
                           i ("ngtarget"), i ("ngglide"), i ("ngs1"), i ("ngfreeze"), i ("ngstut"), i ("ngstdiv"), i ("rvmix"), i ("rvsize"), i ("rvdecay"),
                           i ("rvpre"), i ("rvbright"), i ("rvlow"), i ("rvhigh"), i ("rvduck"), i ("rvwidth"), i ("rvfreeze"), i ("punch"), i ("dense"),
                           i ("selfosc"), i ("fe2amt"), i ("fe3amt") };
        }();
        return x;
    }

    /** État commun à toutes les voix pour un bloc. */
    constexpr int kBus = 1024; // intrication : les chambres 1 des voix sur tout le bloc (jusqu'à 1024 échantillons)
    struct Shared
    {
        double sr = 48000.0, bpm = 120.0;
        std::array<double, numDests> mod {};          // gestes et routes de l'ORB (bloc en cours)
        const float* mem = nullptr;                   // mémoire du réseau (mono)
        int memSize = 0, memW = 0;
        bool memAny = false;
        std::array<float, kBus> busPrev {};           // chambres 1 de toutes les voix, bloc précédent (intrication)
        std::array<float, kBus> busCur {};
        int nPrev = 0, nCur = 0, lenPrev = 0, lenCur = 0; // voix et longueur des blocs du bus
        const SampleBuffer* sample = nullptr;
        double smpNorm = 1.0;                         // niveau auto de l'échantillon (efficace ramené à −14 dBFS)
        const float* nbL = nullptr;
        const float* nbR = nullptr;
        // 29 nov. 2026 (Mycélium 2) : sortie du réseau partagé (mono, bloc précédent), renvoyée dans les chambres 1
        std::array<float, kBus> netPrev {};
        int netLen = 0;
        // 1er déc. 2026 (greffon Force, charge) : CHAMBRES 2 ET 3 PARTAGÉES. Quand elles font écho (temps libre ou au
        // tempo, sans FM sauvage), une seule chambre 2 et une seule chambre 3 servent toutes les notes : chaque voix ne
        // calcule que sa chambre 1, reçoit les retours des chambres partagées (divisés par le nombre de voix) et
        // nourrit la chambre 2 avec la sortie de sa chambre 1 (le bus de l'intrication).
        static constexpr int kShare = 64;             // les voix sont rendues par blocs de 64 au plus
        bool shareOn = false;
        double shInvN = 1.0;
        std::array<float, kShare> shY1 {}, shY2 {};   // sorties des chambres 2 et 3 partagées sur le bloc
    };

    /** L'ORB (principe de Croc Glacé), pour tout l'instrument. */
    struct Orb
    {
        double cyc = 0.0, ph2 = 0.0, ph3 = 0.0, ax = 0.1, ay = 0.0, az = 20.0, px = 0.0, py = 0.0, vx = 0.0, vy = 0.0, qx = 0.0, qy = 0.0, wx = 0.0, wy = 0.0;
        bool init = false;
        std::uint64_t seed = 0x5EEDu;

        void restart (const float* p) noexcept { cyc = 0.0; ph2 = p[o2Phase] / 360.0; ph3 = p[o3Phase] / 360.0; ax = 0.1; ay = 0.0; az = 20.0; }

        /** hPhys ≥ 0 : pas de la physique quand l'orbite est calée sur la grille (h = 0 : le cycle ne bouge pas tout
            seul). 29 nov. 2026 (retour d'Henrico) : sans lui, en lecture au tempo, le point et l'orbe 3 restaient figés
            en Élastique et en Gravité. */
        void step (const float* p, double h, std::array<double, numOrbOuts>& out, double hPhys = -1.0) noexcept
        {
            const bool on = p[orbOn] > 0.5f;
            const auto cx = std::clamp (p[morphX] / 100.0, -1.0, 1.0), cy = std::clamp (p[morphY] / 100.0, -1.0, 1.0);
            double ox = 0.0, oy = 0.0, tx = cx, ty = cy, t3x = cx, t3y = cy;
            const auto shape = std::clamp ((int) p[o1Shape], 0, croc::numOrbShapes - 1);
            if (on)
            {
                const auto dir = (int) p[o1Dir];
                const auto adv = std::clamp ((double) p[o1Rate], 0.0, 200.0) * h * (dir == 1 ? -1.0 : 1.0);
                cyc += adv;
                if (std::abs (cyc) > 1.0e7) cyc = 0.0;
                double u = 0.0, v = 0.0;
                if (shape == croc::osLorenz || shape == croc::osRossler)
                {
                    const auto dtA = std::min (0.02, std::abs (adv) * (shape == croc::osLorenz ? 0.8 : 6.0));
                    for (int k = 0; k < 2; ++k)
                    {
                        const auto e = dtA * 0.5;
                        double dx, dy, dz;
                        if (shape == croc::osLorenz) { dx = 10.0 * (ay - ax); dy = ax * (28.0 - az) - ay; dz = ax * ay - 8.0 / 3.0 * az; }
                        else { dx = -ay - az; dy = ax + 0.2 * ay; dz = 0.2 + az * (ax - 5.7); }
                        ax += dx * e; ay += dy * e; az += dz * e;
                    }
                    if (! std::isfinite (ax + ay + az) || std::abs (ax) > 1.0e3) { ax = 0.1; ay = 0.0; az = 20.0; }
                    if (shape == croc::osLorenz) { u = ax / 20.0; v = (az - 25.0) / 22.0; }
                    else { u = ax / 11.0; v = ay / 11.0; }
                }
                else if (shape == croc::osChaos) { u = croc::smoothNoise (cyc * 3.0, seed * 31 + 7); v = croc::smoothNoise (cyc * 3.0, seed * 31 + 19); }
                else
                {
                    auto ph = cyc;
                    if (dir == 2) { const auto pp = 2.0 * (ph * 0.5 - std::floor (ph * 0.5)); ph = pp < 1.0 ? pp : 2.0 - pp; }
                    croc::orbShape (shape, ph, u, v);
                }
                const auto chs = p[o1Chaos] / 100.0;
                if (chs > 0.0) { u += chs * 0.6 * croc::smoothNoise (cyc * 5.0, seed * 13 + 3); v += chs * 0.6 * croc::smoothNoise (cyc * 5.0, seed * 13 + 11); }
                const auto s1 = p[o1Size] / 100.0, rot = p[o1Rot] / 360.0;
                const auto cr = fastSin2Pi (rot + 0.25), sn = fastSin2Pi (rot);
                ox = s1 * (u * cr - v * sn); oy = s1 * (u * sn + v * cr);
                ph2 += adv * std::clamp ((double) p[o2Ratio], 0.0, 32.0) * (p[o2Dir] > 0.5f ? 1.0 : -1.0); ph2 -= std::floor (ph2);
                ph3 += adv * std::clamp ((double) p[o3Ratio], 0.0, 32.0) * (p[o3Dir] > 0.5f ? 1.0 : -1.0); ph3 -= std::floor (ph3);
                croc::orbShape (std::min ((int) p[o2Shape], (int) croc::osSquare), ph2, u, v);
                tx = cx + ox + p[o2Size] / 100.0 * u; ty = cy + oy + p[o2Size] / 100.0 * v;
                croc::orbShape (std::min ((int) p[o3Shape], (int) croc::osSquare), ph3, u, v);
                t3x = cx + p[o3Size] / 100.0 * u; t3y = cy + p[o3Size] / 100.0 * v;
            }
            const auto phys = on ? std::clamp ((int) p[orbPhys], 0, 2) : 0;
            if (phys == 0 || ! init) { px = tx; py = ty; qx = t3x; qy = t3y; vx = vy = wx = wy = 0.0; init = true; }
            else
            {
                // le pas de la physique reste petit (bloc entier) : sous-pas de 1 ms au plus
                const auto hp = hPhys >= 0.0 ? hPhys : h;
                const int steps = std::max (1, (int) std::ceil (hp / 0.001));
                const auto hs = hp / steps;
                const auto sp = p[orbSpring] / 100.0;
                const auto w0 = kTwoPi * (60.0 * (1.0 - 0.95 * sp));
                const auto k = w0 * w0, c = 2.0 * (0.05 + 0.9 * p[orbDamp] / 100.0) * w0;
                for (int s = 0; s < steps; ++s)
                {
                    vx += (k * (tx - px) - c * vx) * hs; vy += (k * (ty - py) - c * vy) * hs;
                    px += vx * hs; py += vy * hs;
                    if (phys == 2)
                    {
                        const auto dx = px - qx, dy = py - qy, d2 = dx * dx + dy * dy + 0.02;
                        const auto g = (30.0 + 600.0 * sp) / (d2 * std::sqrt (d2));
                        const auto k3 = k * 0.15;
                        wx += (g * dx + k3 * (t3x - qx) - c * 0.5 * wx) * hs; wy += (g * dy + k3 * (t3y - qy) - c * 0.5 * wy) * hs;
                        const auto vm = std::hypot (wx, wy);
                        if (vm > 400.0) { wx *= 400.0 / vm; wy *= 400.0 / vm; }
                        qx += wx * hs; qy += wy * hs;
                        const auto rest = p[orbBounce] / 100.0;
                        if (qx > 1.0) { qx = 1.0; wx = -std::abs (wx) * rest; } if (qx < -1.0) { qx = -1.0; wx = std::abs (wx) * rest; }
                        if (qy > 1.0) { qy = 1.0; wy = -std::abs (wy) * rest; } if (qy < -1.0) { qy = -1.0; wy = std::abs (wy) * rest; }
                    }
                    else { qx = t3x; qy = t3y; }
                }
                if (! std::isfinite (px + py + qx + qy + vx + vy + wx + wy)) { px = tx; py = ty; qx = t3x; qy = t3y; vx = vy = wx = wy = 0.0; }
            }
            auto cl = [] (double x) { return std::clamp (x, -1.0, 1.0); };
            out = { cl (px), cl (py), cl (cx + ox), cl (cy + oy), cl (qx), cl (qy),
                    std::clamp (std::hypot (px - qx, py - qy) * 0.5, 0.0, 1.0), std::atan2 (qy - py, qx - px) / kPi };
        }
    };

    /** Ligne à retard en puissance de deux, lecture d'Hermite. */
    struct Line
    {
        std::vector<float> b;
        int mask = 0, w = 0, hi = 0; // hi : plus grand retard lu depuis la dernière remise à zéro
        void prepare (int minSize) { int s = 16; while (s < minSize) s <<= 1; b.assign ((size_t) s, 0.0f); mask = s - 1; w = 0; hi = 0; }
        int size() const noexcept { return mask + 1; }
        void clearAll() noexcept { std::fill (b.begin(), b.end(), 0.0f); hi = 0; }
        /** Remet à zéro la partie déjà lue (une voix qui repart ne réentend pas l'ancienne note). */
        void clearRecent() noexcept
        {
            const auto n = std::min (size(), hi + 8);
            for (int k = 1; k <= n; ++k) b[(size_t) ((w - k) & mask)] = 0.0f;
            hi = 0;
        }
        double read (double d) noexcept
        {
            d = std::clamp (d, 3.0, (double) (mask - 4));
            const auto id = (int) d; // d ≥ 3 : la troncature est la partie entière
            if (id + 3 > hi) hi = id + 3;
            // 1er déc. 2026 (charge sur la Force) : position w − d = (w − id − 1) + (1 − fr), sans std::floor (un appel
            // de bibliothèque sur ARM 32 bits, trois fois par échantillon et par voix)
            const auto fr = d - (double) id;
            const int i0 = fr > 0.0 ? w - id - 1 : w - id;
            const auto f = fr > 0.0 ? 1.0 - fr : 0.0;
            return hermite4 (b[(size_t) ((i0 - 1) & mask)], b[(size_t) (i0 & mask)], b[(size_t) ((i0 + 1) & mask)], b[(size_t) ((i0 + 2) & mask)], f);
        }
        float readInt (int d) const noexcept { return b[(size_t) ((w - d) & mask)]; }
        void write (double x) noexcept { b[(size_t) w] = (float) x; w = (w + 1) & mask; }
    };

    /** Une chambre : ligne à retard et ce qui tourne dans sa boucle (filtre, phaser, diffusion, transposition). */
    struct Chamber
    {
        Line line, ps, oh;
        std::array<Line, 3> ap;
        std::array<int, 3> apLen {};
        StateFilter flt;
        DcBlocker dc;
        double d = 100.0, apz[6] {}, apA = 0.0, phPh = 0.0, psPh = 0.0, env = 0.0, lpFm = 0.0, last = 0.0, satComp = 1.0;
        void prepare (double sr, double maxSec)
        {
            line.prepare ((int) (maxSec * sr) + 16);
            dc.prepare (sr, 6.0);
            ps.prepare ((int) (0.05 * sr) + 16);
            oh.prepare ((int) (0.025 * sr) + 16);
            static constexpr double apMs[3] { 4.7, 11.3, 17.9 };
            for (int k = 0; k < 3; ++k) { apLen[(size_t) k] = std::max (8, (int) (apMs[k] * 0.001 * sr)); ap[(size_t) k].prepare (apLen[(size_t) k] + 8); }
            reset();
        }
        void reset() noexcept
        {
            line.clearAll(); ps.clearAll(); oh.clearAll();
            for (auto& a : ap) a.clearAll();
            clearState();
        }
        void clearState() noexcept
        {
            flt.reset(); dc.reset();
            for (auto& z : apz) z = 0.0;
            env = lpFm = last = 0.0; psPh = 0.0;
        }
        void restart() noexcept
        {
            line.clearRecent(); ps.clearAll(); oh.clearAll();
            for (auto& a : ap) a.clearAll();
            clearState();
        }
    };

    /** Réglages d'une chambre pour un point de commande. */
    struct ChSet
    {
        double target = 100.0, hz = 100.0, fb = 0.0, verb = 0.0, shift = 0.0, sat = 0.0, satG = 1.0, phaser = 0.0, phRate = 0.1, cut = 7000.0, res = 0.0, offset = 0.0, level = 0.0;
        double outG = 0.0; // niveau × √(gain de saturation), calculé au point de commande
        int ftype = 0;
        bool freeze = false, fltOn = false;
    };

    /** Ce qui tourne dans la boucle d'une chambre : filtre, phaser, flou, transposition, saturation. */
    inline double chamberLoop (Chamber& K, const ChSet& S, double x, double sr) noexcept
    {
        double y = x;
        if (S.fltOn)
        {
            const auto o = K.flt.process (y, S.cut, S.res * 0.92, sr);
            y = S.ftype == 1 ? o.high : S.ftype == 2 ? o.band * (1.0 + S.res) : o.low;
        }
        if (S.phaser > 0.0)
        {
            auto z = y;
            for (auto& st : K.apz) { const auto o = K.apA * z + st; st = z - K.apA * o; z = o; }
            y = y * (1.0 - 0.5 * S.phaser) + z * 0.5 * S.phaser;
        }
        if (S.verb > 0.0)
        {
            auto z = y;
            for (int k = 0; k < 3; ++k)
            {
                auto& A = K.ap[(size_t) k];
                const auto dly = (double) A.readInt (K.apLen[(size_t) k]);
                const auto vin = z + 0.62 * dly;
                A.write (vin);
                z = dly - 0.62 * vin;
            }
            y += (z - y) * S.verb;
        }
        if (std::abs (S.shift) > 0.01)
        {
            // transposition dans la boucle : deux têtes de lecture en fondu (fenêtre de 32 ms)
            K.ps.write (y);
            const auto W = 0.032 * sr;
            const auto rate = fastExp2 (S.shift / 12.0);
            K.psPh += (1.0 - rate) / W; K.psPh -= std::floor (K.psPh);
            const auto p2 = K.psPh + 0.5 - std::floor (K.psPh + 0.5);
            const auto w1 = 0.5 - 0.5 * fastSin2Pi (K.psPh + 0.25), w2 = 1.0 - w1;
            y = K.ps.read (K.psPh * W + 3.0) * w1 + K.ps.read (p2 * W + 3.0) * w2;
        }
        if (S.sat > 0.0) y = fastTanh (y * S.satG) / S.satG; // gain unité aux petits signaux : la boucle ne s'emballe pas
        return y;
    }

    /** Distorsion de sortie : lampe, écrêtage, repli, grain (bits et échantillonnage), fuzz, granulaire. */
    struct OutDist
    {
        std::vector<float> gb[2];
        int gw = 0, gmask = 0;
        struct Grain { double pos = 0.0, rate = 1.0, t = 1.0, len = 1.0; };
        std::array<Grain, 2> grains {};
        double hold[2] { 0.0, 0.0 }, dc[2][2] {};
        int count[2] { 0, 0 };
        std::uint32_t rng = 0x9E37u;
        double sr = 48000.0;
        void prepare (double s)
        {
            sr = s;
            int sz = 16; while (sz < (int) (0.3 * s)) sz <<= 1;
            for (auto& b : gb) b.assign ((size_t) sz, 0.0f);
            gmask = sz - 1; gw = 0;
            reset();
        }
        void reset() noexcept
        {
            for (auto& b : gb) std::fill (b.begin(), b.end(), 0.0f);
            for (auto& g : grains) g = {};
            grains[1].t = 0.5;
            hold[0] = hold[1] = 0.0; count[0] = count[1] = 0;
            for (auto& c : dc) c[0] = c[1] = 0.0;
        }
        double rnd() noexcept { rng = rng * 1664525u + 1013904223u; return (double) (rng >> 8) / 16777216.0; }
        void process (float* L, float* R, int n, int type, double drive, double mix) noexcept
        {
            drive = std::clamp (drive, 0.0, 1.0);
            mix = std::clamp (mix, 0.0, 1.0);
            if (mix <= 0.001) return;
            const auto g = 1.0 + 24.0 * drive * drive;
            const auto comp = 1.0 - 0.45 * drive;
            const auto levels = std::pow (2.0, 12.0 - 10.0 * drive);
            const auto holdN = 1 + (int) (drive * drive * 20.0);
            float* chn[2] { L, R };
            if (type == 5)
            {
                // granulaire : le son découpé en grains (60 ms → 3 ms) tirés des 250 dernières ms, rejoués à des vitesses
                // différentes (à l'envers au-delà de 60 %), deux grains qui se chevauchent
                const auto lenS = (60.0 * (1.0 - drive) + 3.0) * 0.001 * sr;
                for (int i = 0; i < n; ++i)
                {
                    gb[0][(size_t) gw] = L[i]; gb[1][(size_t) gw] = R[i];
                    double wl = 0.0, wr = 0.0;
                    for (auto& gr : grains)
                    {
                        if (gr.t >= 1.0)
                        {
                            gr.t -= 1.0; gr.len = lenS * (0.6 + 0.8 * rnd());
                            gr.pos = lenS + rnd() * (0.25 * sr - 2.0 * lenS);
                            gr.rate = 1.0 + drive * (rnd() - 0.5) * 1.2;
                            if (drive > 0.6 && rnd() < (drive - 0.6) * 1.5) gr.rate = -gr.rate;
                        }
                        const auto win = 0.5 - 0.5 * fastSin2Pi (gr.t + 0.25);
                        const auto back = std::clamp (gr.pos - (gr.rate - 1.0) * gr.t * gr.len, 2.0, (double) gmask - 2.0);
                        const auto rp = gw - back;
                        const auto i0 = (int) std::floor (rp);
                        const auto f = rp - i0;
                        for (int c = 0; c < 2; ++c)
                        {
                            const auto a = gb[c][(size_t) (i0 & gmask)], b = gb[c][(size_t) ((i0 + 1) & gmask)];
                            (c == 0 ? wl : wr) += win * (a + (b - a) * f);
                        }
                        gr.t += 1.0 / std::max (8.0, gr.len);
                    }
                    gw = (gw + 1) & gmask;
                    L[i] = (float) (L[i] + (wl - L[i]) * mix);
                    R[i] = (float) (R[i] + (wr - R[i]) * mix);
                }
                return;
            }
            for (int c = 0; c < 2; ++c)
                for (int i = 0; i < n; ++i)
                {
                    const auto x = (double) chn[c][i];
                    double y;
                    switch (type)
                    {
                        case 1: y = std::clamp (x * g, -1.0, 1.0) * 0.85 * comp; break;
                        case 2: y = fastSin2Pi (x * g * 0.25) * comp; break;
                        case 3:
                            if (--count[c] <= 0) { count[c] = holdN; hold[c] = std::round (x * levels) / levels; }
                            y = hold[c]; break;
                        case 4:
                        {
                            // fuzz : écrêtage asymétrique et une part redressée (octave), anti-continu
                            const auto a = x * g * 1.5;
                            auto f = (a >= 0.0 ? 1.0 - std::exp (-a) : -0.8 * (1.0 - std::exp (a * 1.25)));
                            f = 0.75 * f + 0.25 * std::abs (fastTanh (a));
                            const auto dcOut = f - dc[c][0] + 0.995 * dc[c][1];
                            dc[c][0] = f; dc[c][1] = dcOut;
                            y = dcOut * 0.8 * comp; break;
                        }
                        default: y = (std::tanh (x * g + 0.2) - std::tanh (0.2)) * comp; break;
                    }
                    chn[c][i] = (float) (x + (y - x) * mix);
                }
        }
    };

    /** Un filtre de sortie (deux canaux) : 8 types, drive dans le filtre. */
    struct OutFilter
    {
        struct Chn
        {
            StateFilter svf, f1, f2;
            Ladder lad;
            DiodeLadder dio;
            std::vector<float> comb;
            int cw = 0, cmask = 0;
        };
        std::array<Chn, 2> c;
        double sr = 48000.0;
        void prepare (double s)
        {
            sr = s;
            int sz = 16; while (sz < (int) (s / 18.0) + 8) sz <<= 1;
            for (auto& x : c) { x.dio.prepare (s); x.comb.assign ((size_t) sz, 0.0f); x.cmask = sz - 1; x.cw = 0; }
            reset();
        }
        void reset() noexcept
        {
            for (auto& x : c) { x.svf.reset(); x.f1.reset(); x.f2.reset(); x.lad.reset(); x.dio.reset(); std::fill (x.comb.begin(), x.comb.end(), 0.0f); }
        }
        double process (int k, double x, int type, double fc, double res, double drive) noexcept
        {
            auto& s = c[(size_t) k];
            fc = std::clamp (fc, 20.0, 0.45 * sr);
            res = std::clamp (res, 0.0, 1.0);
            const auto g = 1.0 + 6.0 * drive * drive;
            const auto post = 1.0 / (1.0 + 1.5 * drive);
            switch (type)
            {
                case 1: return s.lad.process (x, fc, res * 0.95, sr, Ladder::lp24, g) * post;
                case 7: return s.dio.process (fastTanh (x * g) / std::sqrt (g), fc, res * 0.9) * 1.4;
                case 5:
                {
                    // peigne : retard d'une période de la coupure, réinjection = résonance
                    const auto dl = std::clamp (sr / fc, 2.0, (double) s.cmask - 2.0);
                    const auto rp = s.cw - dl;
                    const auto i0 = (int) std::floor (rp);
                    const auto f = rp - i0;
                    const auto a = s.comb[(size_t) (i0 & s.cmask)], b = s.comb[(size_t) ((i0 + 1) & s.cmask)];
                    const auto y = a + (b - a) * f;
                    s.comb[(size_t) s.cw] = (float) fastTanh (x * g * 0.7 + 0.97 * res * y);
                    s.cw = (s.cw + 1) & s.cmask;
                    return (x + y) * 0.6 * post;
                }
                case 6:
                {
                    // formant : la coupure choisit la voyelle (A E I O U), deux bandes
                    static constexpr double F[5][2] { { 730, 1090 }, { 530, 1840 }, { 270, 2290 }, { 570, 840 }, { 300, 870 } };
                    const auto pos = std::clamp (std::log2 (fc / 80.0) / std::log2 (250.0), 0.0, 1.0) * 4.0;
                    const auto i0 = std::min (3, (int) pos);
                    const auto f = pos - i0;
                    const auto f1 = F[i0][0] + (F[i0 + 1][0] - F[i0][0]) * f, f2 = F[i0][1] + (F[i0 + 1][1] - F[i0][1]) * f;
                    const auto q = 0.55 + 0.4 * res;
                    const auto xi = fastTanh (x * g) / std::sqrt (g);
                    return (s.f1.process (xi, f1, q, sr).band + 0.7 * s.f2.process (xi, f2, q, sr).band) * 2.2;
                }
                default:
                {
                    const auto xi = drive > 0.001 ? fastTanh (x * g) / std::sqrt (g) * (1.0 + drive) : x;
                    const auto o = s.svf.process (xi, fc, res * 0.97, sr);
                    switch (type)
                    {
                        case 2: return o.band * (1.0 + res);
                        case 3: return o.high;
                        case 4: return o.low + o.high;
                        default: return o.low;
                    }
                }
            }
        }
    };
}

/** Une voix : deux étincelles, trois chambres imbriquées, générations. */
class MyceliumVoice
{
public:
    void prepare (double s)
    {
        sr = s;
        senv.prepare (s); fenvV.prepare (s); penvV.prepare (s);
        static constexpr double maxSec[myc::numChambers] { 0.25, 2.0, 4.0 };
        for (int c = 0; c < myc::numChambers; ++c) ch[(size_t) c].prepare (s, maxSec[c]);
        reset();
    }
    void reset() noexcept
    {
        for (auto& c : ch) c.reset();
        senv.reset(); fenvV.reset(); penvV.reset();
        feLast = peLast = 0.0; vt = 0.0; vieJit = vieJitT = 0.0; vieAcc = 0.0; fmPh = {};
        active = false; pending = false; released = false;
        tailG = 1.0; quiet = 0; gen = 0; genAcc = 0.0; orageX = 0.37;
        for (auto& s : spk) s = {};
        own.fill (0.0f);
    }
    void setSpread (int index, int count) noexcept { spread = count > 1 ? (2.0 * index / (count - 1) - 1.0) : 0.0; }
    void seed (std::uint32_t s) noexcept { vseed = (std::uint64_t) s * 2654435761u + 17u; rng = s; for (int k = 0; k < 2; ++k) { spk[(size_t) k].noise.r = s * (5u + 2u * (std::uint32_t) k) + 1u; spk[(size_t) k].rng = s * 13u + (std::uint32_t) k; } }
    void setShared (const myc::Shared* s) noexcept { sh = s; }

    void start (int note, float velocity, bool legatoStart, int prevNote) noexcept
    {
        if (velocity >= 0.0f) vel = velocity;
        target = note; from = prevNote; legatoPending = legatoStart && ! (pending && ! legatoPending); pending = true; releaseAfterStart = false;
        wasActive = active;
        active = true;
        brake = 1.0;
        rng = rng * 1664525u + 1013904223u;
        pan = (double) (rng >> 8) / 8388608.0 - 1.0;
    }
    void release() noexcept { senv.gate (false); fenvV.gate (false); penvV.gate (false); released = true; if (pending) releaseAfterStart = true; }
    bool isActive() const noexcept { return active; }
    bool isHeld() const noexcept { return (active || pending) && ! released; } // 29 nov. 2026 : une touche tenue
    void modSources (double* env, double* /*lfo*/) const noexcept { env[0] = lastEnv; env[1] = feLast; env[2] = peLast; }
    double filterEnv() const noexcept { return feLast; }

    std::array<double, myc::numChambers> energy {};
    int generation() const noexcept { return gen; }
    std::array<double, myc::numChambers> timesMs {};
    std::array<bool, myc::numChambers> live { true, true, true }; // chambres calculées (1er déc. 2026 : les coupées ne le sont plus)
    std::array<myc::ChSet, myc::numChambers> lastCs {};          // 1er déc. 2026 : chambres partagées (réglages de la note jouée)
    std::array<float, myc::Shared::kShare> gainL {}, gainR {};    // gain de sortie par échantillon (chambres partagées)
    bool wasShared = false;
    const std::array<float, myc::kBus>& ownBus() const noexcept { return own; }
    const std::array<myc::ChSet, myc::numChambers>& chamberSettings() const noexcept { return lastCs; }
    const std::array<float, myc::Shared::kShare>& sharedGainL() const noexcept { return gainL; }
    const std::array<float, myc::Shared::kShare>& sharedGainR() const noexcept { return gainR; }

    void render (float* L, float* R, int n, const float* p) noexcept
    {
        using namespace myc;
        if (pending)
        {
            pending = false;
            const bool lg = legatoPending && wasActive && ! released;
            const bool glideOn = p[glide] > 0.5f && from >= 0 && ((int) p[vMode] != 2 || lg);
            pitch.jump ((double) (glideOn ? from : target));
            pitch.to ((double) target);
            if (! lg)
            {
                if (! wasActive) { for (auto& c : ch) c.restart(); gen = 0; genAcc = 0.0; orageX = 0.37; }
                senv.gate (true); fenvV.gate (true); penvV.gate (true); vt = 0.0;
                for (auto& s : spk) { const auto nr = s.noise.r; const auto r = s.rng; s = {}; s.noise.r = nr; s.rng = r; }
                released = false; tailG = 1.0; quiet = 0;
                if (sh != nullptr && sh->memSize > 0)
                {
                    rng = rng * 1664525u + 1013904223u;
                    const auto win = std::clamp ((int) (p[memLen] * 0.001 * sr), 64, sh->memSize - 64);
                    memPos = (double) ((sh->memW - win + (int) ((rng >> 8) % (std::uint32_t) std::max (1, win / 2)) + sh->memSize) % sh->memSize);
                }
            }
            if (releaseAfterStart) { releaseAfterStart = false; senv.gate (false); fenvV.gate (false); penvV.gate (false); released = true; }
        }
        const auto* md = sh != nullptr ? sh->mod.data() : zeroMod.data();
        // 1er déc. 2026 (greffon Force) : chambres 2 et 3 partagées par toutes les voix ; en repassant aux chambres de la
        // voix, elles repartent à vide (pas un vieil écho)
        const bool shared = sh != nullptr && sh->shareOn && n <= myc::Shared::kShare;
        if (wasShared && ! shared) { ch[1].restart(); ch[2].restart(); }
        wasShared = shared;
        senv.set (p[sA], p[sD], p[sS] / 100.0, p[sR]);
        fenvV.set (p[ofEnvA], p[ofEnvD], p[feS] / 100.0, p[feR]);
        penvV.set (p[peA], p[peD], p[peS] / 100.0, p[peR]);
        const auto peAmtV = (double) p[peAmt], vieV = std::clamp (p[vie] / 100.0, 0.0, 1.0);
        // enveloppe Filtre sur la coupure de chaque chambre (1er déc. 2026 : chambres 2 et 3, et cibles des gestes et de l'ORB)
        const double feAmtC[numChambers] { std::clamp (p[feAmt] / 100.0 + md[dFeAmt1], -1.0, 1.0), std::clamp (p[netIx().fe2] / 100.0 + md[dFeAmt2], -1.0, 1.0),
                                           std::clamp (p[netIx().fe3] / 100.0 + md[dFeAmt3], -1.0, 1.0) };
        smpG = dbToGain (std::clamp (p[smpGain], -24.0f, 12.0f)) * (p[smpAuto] > 0.5f && sh != nullptr && p[spSrc] < 0.5f ? sh->smpNorm : 1.0);
        const auto glideCoef = p[glide] < 0.5f ? 0.0 : std::exp (-16.0 / (p[glide] * 0.001 * sr * 0.35));
        const auto baseGain = velocityGain (vel, p[velAmp] / 100.0); // le volume est appliqué en sortie (après filtres et distorsion)
        const auto basePan = spread != 0.0 ? spread * std::max (0.6, p[spreadAmt] / 100.0) : pan * p[spreadAmt] / 100.0;
        const auto gl = std::sqrt (0.5 * (1.0 - basePan)), gr = std::sqrt (0.5 * (1.0 + basePan));
        const auto det = spread * p[uniDetune] / 100.0;
        const auto tailS = std::clamp ((double) p[tailMs] * fastExp2 (std::clamp (md[dTail], -1.0, 1.0) * 3.0), 20.0, 60000.0) * 0.001 * sr;
        const auto tailCoef = std::exp (std::log (1.0e-4) / std::max (1.0, tailS));
        const auto typeA = std::clamp ((int) p[spA], 0, numSparks - 1), typeB = std::clamp ((int) p[spB], 0, numSparks) - 1;
        const auto mixB = typeB >= 0 ? std::clamp (p[spMix] / 100.0 + md[dSpMix], 0.0, 1.0) : 0.0;
        // 29 nov. 2026 (retour d'Henrico) : l'enveloppe de l'étincelle façonne aussi le SON quand l'étincelle est une
        // frappe (clic, frappe, pincé, goutte, zap). Ce sont des coups brefs : avant, l'enveloppe ne pouvait rien
        // leur faire, et tourner l'attaque, le déclin ou le relâchement ne changeait rien. Maintenant :
        //   - l'attaque fait monter le son ;
        //   - le déclin et le maintien font baisser la résonance pendant qu'on tient la note ;
        //   - le relâchement éteint le son après le relâchement (le plus court du relâchement et de la Queue l'emporte).
        // Dès qu'une étincelle tenue est dosée (plus de 10 %), l'enveloppe façonne l'étincelle tenue, comme avant.
        const auto sustW = (typeA > skZap ? 1.0 - mixB : 0.0) + (typeB > skZap ? mixB : 0.0);
        const auto envOut = std::clamp (1.0 - sustW * 10.0, 0.0, 1.0);
        // une attaque très courte (2 ms, la valeur de départ) laisse passer le coup tel quel : le son de départ et les
        // sons d'usine ne changent pas ; l'attaque agit pleinement à partir de 10 ms
        const auto atkW = std::clamp ((p[sA] - 2.0) / 8.0, 0.0, 1.0);
        const auto force = std::clamp (p[spForce] / 100.0 + md[dSpForce], 0.0, 1.5) * (0.35 + 0.65 * vel);
        const auto color = std::clamp (p[spColor] / 100.0 + md[dSpColor], 0.0, 1.0);
        const auto hard = std::clamp (p[spHard] / 100.0, 0.0, 1.0);
        const auto lenMs = std::clamp ((double) p[spLen] * fastExp2 (std::clamp (md[dSpLen], -1.0, 1.0) * 3.0), 0.3, 4000.0);
        const auto density = std::clamp ((double) p[spDensity] * fastExp2 (std::clamp (md[dSpDensity], -1.0, 1.0) * 4.0), 0.1, 4000.0);
        const auto intricV = std::clamp (p[intric] / 100.0 + md[dIntric], 0.0, 1.0);
        const auto memV = std::clamp (p[memAmt] / 100.0 + md[dMem], 0.0, 1.0);
        const bool genRun = p[genOn] > 0.5f;
        const auto genAmtV = std::clamp (p[genAmt] / 100.0 + md[dGenAmt], 0.0, 1.0);
        const auto gch = std::clamp ((int) p[genCh], 0, numChambers - 1);
        const auto gmut = std::clamp ((int) p[genMut], 0, 5);
        const auto glaw = std::clamp ((int) p[genLaw], 0, laws - 1);
        const auto glen = std::clamp ((int) p[genLen], 2, 64);
        const auto fmSoftHz = 12000.0 * fastExp2 (-6.0 * std::clamp (p[fmSoft] / 100.0, 0.0, 1.0));
        const auto fmSoftC = 1.0 - std::exp (-kTwoPi * fmSoftHz / sr);
        const auto breath = std::clamp (p[fmBreath] / 100.0, 0.0, 1.0);
        const auto fmGenV = std::clamp (p[fmGen] / 100.0, 0.0, 1.0);
        double fmIdx0[numChambers] { std::clamp (p[fm31] / 100.0 + md[dFm31], 0.0, 1.5), std::clamp (p[fm12] / 100.0 + md[dFm12], 0.0, 1.5),
                                     std::clamp (p[fm23] / 100.0 + md[dFm23], 0.0, 1.5) }; // chambre modulée 1 (par 3), 2 (par 1), 3 (par 2)
        // FM accordée : seulement sur une chambre qui chante la note (sur un écho, elle hacherait le son : mode Sauvage)
        const bool fmTuned = p[fmMode] < 0.5f;
        const int fmRat[numChambers] { (int) p[fmR31], (int) p[fmR12], (int) p[fmR23] };
        int chMode[numChambers] {};
        for (int c = 0; c < numChambers; ++c)
        {
            chMode[c] = (int) p[chBase + c * numChFields + cMode];
            if (fmTuned && chMode[c] != 1) fmIdx0[c] = 0.0;
        }
        const auto dGlide = 1.0 - std::exp (-1.0 / (0.004 * sr)); // temps des chambres lissé (4 ms)
        const auto nPrev = sh != nullptr ? sh->nPrev : 0;
        const auto qps = std::clamp (sh != nullptr ? sh->bpm : 120.0, 20.0, 400.0) / 60.0;

        std::array<ChSet, numChambers> cs {};
        double pk = 0.0;
        int i = 0;
        while (i < n)
        {
            const int len = std::min (16, n - i);
            // --- hauteur et réglages des chambres (une fois par point de commande)
            // accordage : la touche (glissé, pitch bend, accord compris) prend la hauteur de son degré dans la gamme choisie
            const auto note = tuning::map ((int) p[tunSys], (int) p[tunRoot], pitch.next (glideCoef) + p[tune] + md[dPitch] * 24.0 + peAmtV * peLast)
                              + 12.0 * std::log2 (std::clamp ((double) p[tunRef], 400.0, 480.0) / 440.0) + det * 0.3;
            const auto hz = noteHz (note);
            // vie : dérive lente et flottement (chaque chambre à sa façon), tension de la corde qui varie à chaque tour
            double vieCents[numChambers] {};
            if (vieV > 0.0)
            {
                vieAcc += len;
                for (int guard = 0; vieAcc >= ch[0].d && guard < 8; ++guard)
                {
                    vieAcc -= std::max (3.0, ch[0].d);
                    rng = rng * 1664525u + 1013904223u;
                    vieJitT = (double) (rng >> 8) / 8388608.0 - 1.0;
                }
                vieJit += (vieJitT - vieJit) * 0.35;
                const auto flut = croc::smoothNoise (vt * 6.5, vseed + 101u) * 4.0;
                for (int c = 0; c < numChambers; ++c)
                {
                    const auto drift = croc::smoothNoise (vt * (0.11 + 0.04 * c), vseed + 31u * (std::uint64_t) (c + 1)) * 18.0;
                    vieCents[c] = vieV * (drift + flut + (c == 0 ? 7.0 * vieJit : 0.0)) * (chMode[c] == 1 ? 1.0 : 0.35);
                }
            }
            vt += len / sr;
            for (int c = 0; c < numChambers; ++c)
            {
                const auto* C = p + chBase + c * numChFields;
                auto& S = cs[(size_t) c];
                const auto mo = [&] (int f) { return md[dChBase + c * numChDest + f]; };
                double tSec;
                switch ((int) C[cMode])
                {
                    case 1: tSec = 1.0 / std::max (8.0, noteHz (note + std::round (C[cPitch]) + C[cFine] / 100.0)); break;
                    case 2: tSec = croc::divQuarters ((int) C[cDiv]) / qps; break;
                    default: tSec = C[cTime] * 0.001; break;
                }
                tSec *= fastExp2 (std::clamp (mo (xTime), -1.0, 1.0) * 3.0 - vieCents[c] / 1200.0);
                auto fb = std::clamp (C[cFb] / 100.0 + mo (xFb) * 0.6, 0.0, 1.2);
                if (c == 0 && vieV > 0.0) fb *= 1.0 - vieV * 0.004 * (1.0 + vieJit);
                const auto stretch = std::clamp (C[cStretch] / 100.0 + mo (xStretch), 0.0, 1.0);
                const auto top = c == 0 ? 0.998 : 0.95;
                if (fb < top) fb += (top - fb) * stretch;
                S.verb = std::clamp (C[cVerb] / 100.0 + mo (xVerb), 0.0, 1.0);
                S.shift = std::clamp (C[cShift] + mo (xShift) * 24.0, -36.0, 36.0);
                S.sat = std::clamp (C[cSat] / 100.0 + mo (xSat), 0.0, 1.0);
                S.phaser = std::clamp (C[cPhaser] / 100.0 + mo (xPhaser), 0.0, 1.0);
                S.phRate = C[cPhRate];
                S.cut = std::clamp ((double) C[cCut] * fastExp2 (std::clamp (mo (xCut), -1.0, 1.0) * 5.0), 20.0, 0.45 * sr);
                S.res = std::clamp (C[cRes] / 100.0 + mo (xRes), 0.0, 1.0);
                S.offset = std::clamp (C[cOffset] / 100.0 + mo (xOffset), -1.0, 1.0);
                S.level = std::clamp (C[cLevel] / 100.0 + mo (xLevel), 0.0, 1.5);
                S.freeze = C[cFreeze] > 0.5f || mo (xFreeze) > 0.5;
                S.ftype = std::clamp ((int) C[cFType], 0, 2);
                // mutations de la génération en cours (boucle comptée)
                if (genRun && c == gch)
                {
                    const auto a = genAmtV * (gmut == 5 ? 0.6 : 1.0);
                    if (gmut == 0 || gmut == 5) S.shift = std::clamp (S.shift + genV * 12.0 * a, -36.0, 36.0);
                    if (gmut == 1 || gmut == 5) S.cut = std::clamp (S.cut * fastExp2 (genV * 3.0 * a), 20.0, 0.45 * sr);
                    if (gmut == 2 || gmut == 5) tSec *= 1.0 - 0.6 * a * std::abs (genV);
                    if ((gmut == 3 || gmut == 5) && genV * a > 0.25) fb = -fb;
                    if (gmut == 4 || gmut == 5) S.sat = std::clamp (S.sat + a * std::abs (genV), 0.0, 1.0);
                }
                // enveloppe Filtre : la corde s'assombrit (ou s'éclaircit) au fil de la note
                if (feAmtC[c] != 0.0) S.cut = std::clamp (S.cut * fastExp2 (feAmtC[c] * 5.0 * feLast), 20.0, 0.45 * sr);
                // FM : quand l'indice monte, la réinjection de la chambre modulée baisse un peu (le son reste lisible)
                if (! fmTuned) fb *= 1.0 - 0.3 * std::min (1.0, fmIdx0[c]);
                S.fb = fb;
                S.satG = 1.0 + 7.0 * S.sat * S.sat;
                S.outG = S.level * std::sqrt (S.satG);
                S.fltOn = ! (S.ftype == 0 && S.cut > 17000.0 && S.res < 0.02);
                // chambre qui chante la note : le retard du filtre passe-bas de la boucle est retiré (note juste)
                double comp = 0.0;
                if ((int) C[cMode] == 1 && S.fltOn && S.ftype == 0)
                {
                    const auto f = 1.0 / std::max (1.0e-5, tSec), r = std::tan (kPi * std::min (f, 0.45 * sr) / sr) / std::tan (kPi * S.cut / sr), k = 2.0 - 1.98 * S.res * 0.92;
                    comp = std::atan2 (k * r, 1.0 - r * r) / (kTwoPi * f) * sr;
                }
                S.target = std::clamp (tSec * sr - comp, 3.0, (double) (ch[(size_t) c].line.mask - 8));
                S.hz = 1.0 / std::max (1.0e-5, tSec); // hauteur réelle de la boucle (FM accordée calée dessus)
                timesMs[(size_t) c] = tSec * 1000.0;
                // coefficients du phaser de la boucle (lent, ±2 octaves autour de 900 Hz)
                if (S.phaser > 0.0)
                {
                    auto& K = ch[(size_t) c];
                    K.phPh += S.phRate * len / sr; K.phPh -= std::floor (K.phPh);
                    const auto f = std::clamp (900.0 * fastExp2 (2.0 * fastSin2Pi (K.phPh + 0.33 * c)), 40.0, 0.4 * sr);
                    const auto t = std::tan (kPi * f / sr);
                    K.apA = (t - 1.0) / (t + 1.0);
                }
            }
            const auto env0 = senv.level();
            // 28 nov. 2026 (soir) : GARDE-FOU D'EMBALLEMENT à seuils, à la place du bridage permanent. Tant qu'aucune
            // chambre ne sature, il ne fait rien (le son garde tout son niveau) ; quand une chambre approche de la
            // saturation (au-dessus de 0,75), les réinjections baissent doucement ; au-dessus de 0,97 elles baissent
            // vite (jusqu'à 35 % au plus bas) ; elles remontent seules en une seconde environ quand tout redescend.
            // 29 nov. 2026 (Mycélium 2) : VIE DES BOUCLES. À 0 % (projets plus anciens, réglage par défaut), le garde-fou
            // reste celui d'avant. Plus elle monte, moins il freine : il ne descend plus qu'au gain où la boucle se tient
            // tout juste (1 / réinjection), si bien qu'une chambre réglée au-delà de 100 % s'entretient et RESPIRE (elle
            // enfle, se retient, repart) au lieu de s'effondrer à 35 % puis de remonter (ce qui coupait le son).
            {
                double hot = 0.0, mf = 0.0;
                for (const auto& K : ch) hot = std::max (hot, K.env);
                for (const auto& S : cs) mf = std::max (mf, std::abs (S.fb));
                const auto so = std::clamp (p[netIx().selfosc] / 100.0, 0.0, 1.0);
                const auto fWarm = 0.35 + (std::min (1.0, 0.995 / std::max (1.0e-3, mf)) - 0.35) * so;
                const auto fHot = 0.35 + (std::min (1.0, 0.95 / std::max (1.0e-3, mf)) - 0.35) * so;
                const auto dtS = len / sr;
                if (hot > 0.97) brake = std::max (fHot, brake * std::exp (-dtS / 0.025));
                else if (hot > 0.75) brake = std::max (fWarm, brake * std::exp (-dtS / 0.25));
                else brake += (1.0 - brake) * (1.0 - std::exp (-dtS / (0.8 + 1.2 * so)));
                if (brake < 0.999) for (auto& S : cs) S.fb *= brake;
            }
            // 1er déc. 2026 (charge sur la Force) : une chambre 2 ou 3 coupée (niveau 0, sans réinjection) n'est plus lue ni
            // filtrée : elle ne s'entend pas et ne revient nulle part. Elle reste calculée si une chambre suivante en a
            // besoin (la chambre 3 écoute la chambre 2) ou si elle module une chambre en FM sauvage. Son entrée continue
            // d'être écrite (rallumée, elle repart de ce qu'elle a reçu, comme avant).
            live[2] = ! shared && (cs[2].level > 0.0005 || std::abs (cs[2].fb) > 1.0e-9 || (! fmTuned && fmIdx0[0] > 0.0005));
            live[1] = ! shared && (live[2] || cs[1].level > 0.0005 || std::abs (cs[1].fb) > 1.0e-9);
            live[0] = true;
            const auto retScale = std::max (0.03, 1.0 - std::min (1.0, std::abs (cs[0].fb)));
            // couplages entre les voix (intrication, mémoire) ramenés au gain de la chambre 1 : une corde très réinjectée
            // amplifie ce qu'on lui envoie jusqu'à 1 / (1 − réinjection) ; sans cette mesure, un accord s'emballait
            // (+20 à +30 dB, le limiteur écrasait tout et les nappes étaient réglées très bas) ; ainsi la vibration
            // par sympathie reste là, sur les harmoniques communes, sans emballement
            const auto coup = std::clamp (1.0 - std::abs (cs[0].fb), 0.02, 1.0);
            const auto memDiv = 1.0 / std::max (1, nPrev);
            // 29 nov. 2026 (Mycélium 2) : le réseau partagé revient dans les cordes (toutes les notes l'entendent)
            const auto netBackV = sh != nullptr && sh->netLen > 0 && p[netIx().on] > 0.5f ? std::clamp (p[netIx().back] / 100.0, 0.0, 1.0) * 0.8 : 0.0;
            for (int k = 0; k < len; ++k, ++i)
            {
                // --- étincelle
                const auto e = senv.next();
                feLast = fenvV.next(); peLast = penvV.next();
                double s = spark (0, typeA, hz, color, hard, lenMs, density, e, p, i) * (1.0 - mixB);
                if (typeB >= 0 && mixB > 0.0) s += spark (1, typeB, hz, color, hard, lenMs, density, e, p, i) * mixB;
                s *= force * tailG;
                // mémoire : la note traverse la trace laissée par le son joué
                if (memV > 0.0 && sh != nullptr && sh->mem != nullptr && sh->memAny)
                {
                    const auto mi = ((int) memPos) % sh->memSize;
                    s += memV * 0.6 * std::max (0.05, coup) * memDiv * sh->mem[(size_t) mi] * tailG;
                    memPos += 1.0;
                    if (memPos >= sh->memSize) memPos -= sh->memSize;
                }
                // intrication : un peu de l'énergie des chambres 1 des autres voix (bloc précédent)
                if (intricV > 0.0 && nPrev > 1 && i < sh->lenPrev)
                    s += intricV * 0.9 * coup * ((double) sh->busPrev[(size_t) i] - (double) own[(size_t) i]) / (double) (nPrev - 1);
                if (netBackV > 0.0 && i < sh->netLen) s += netBackV * coup * (double) sh->netPrev[(size_t) i];

                // --- les trois chambres : lecture (FM : la chambre qui module pousse le temps de la suivante)
                double y[numChambers], raw[numChambers], fmo[numChambers] {}, fmDisp[numChambers] {};
                bool fmTap[numChambers] {};
                for (int c = 0; c < numChambers; ++c)
                {
                    auto& K = ch[(size_t) c];
                    const auto& S = cs[(size_t) c];
                    K.d += (S.target - K.d) * dGlide;
                    if (! live[(size_t) c])
                    {
                        raw[c] = 0.0;
                        y[c] = ! shared || c == 0 ? 0.0 : (double) (c == 1 ? sh->shY1[(size_t) i] : sh->shY2[(size_t) i]) * sh->shInvN; // retours partagés
                        continue;
                    }
                    double dl = K.d;
                    const auto idx = fmIdx0[c] * (fmGenV > 0.0 ? std::clamp (1.0 + fmGenV * genV * 1.5, 0.0, 2.5) : 1.0);
                    if (idx > 0.0005)
                    {
                        const auto& M = ch[(size_t) ((c + 2) % numChambers)];
                        const auto carrierHz = fmTuned ? S.hz : sr / std::max (3.0, dl);
                        if (fmTuned)
                        {
                            // accordée : une onde pure, au rapport choisi de la note de la chambre (ou à la hauteur réelle de la chambre
                            // qui module) ; son volume suit l'énergie de la chambre modulée (respire : fort à l'attaque, s'éteint avec
                            // la queue) ; indice dosé selon la hauteur
                            const auto r = fmRatio (fmRat[c]);
                            const auto mHz = r > 0.0 ? carrierHz * r : cs[(size_t) ((c + 2) % numChambers)].hz;
                            fmPh[(size_t) c] += mHz / sr; fmPh[(size_t) c] -= std::floor (fmPh[(size_t) c]);
                            const auto amp = (1.0 - breath) + breath * std::clamp (K.env * 4.0, 0.0, 1.0);
                            const auto beta = 3.5 * idx * amp * std::clamp (800.0 / carrierHz, 0.2, 1.0);
                            // sur la sortie de la chambre seulement (une tête de lecture à part) : la boucle reste stable,
                            // la FM ne s'accumule pas d'un tour à l'autre (sinon elle tournerait au bruit)
                            fmDisp[c] = fastSin2Pi (fmPh[(size_t) c]) * beta * (sr / std::max (1.0, carrierHz)) / kTwoPi;
                            fmTap[c] = true;
                        }
                        else
                        {
                            // sauvage : la sortie brute de la chambre qui module (crachements, glitch)
                            const auto norm = breath + (1.0 - breath) / std::max (0.03, M.env);
                            const auto a = std::clamp (M.lpFm * norm * 2.0, -1.5, 1.5);
                            const auto beta = 6.0 * std::clamp (1200.0 / carrierHz, 0.12, 1.0) * idx;
                            dl = std::clamp (dl + a * beta * dl / kTwoPi, 3.0, std::max (3.0, dl * 1.9));
                        }
                    }
                    raw[c] = K.line.read (dl);
                    if (fmTap[c]) fmo[c] = K.line.read (std::clamp (dl + fmDisp[c], 3.0, (double) (K.line.mask - 8))) - raw[c];
                    y[c] = loop (K, S, raw[c]);
                }
                // --- écritures : réinjections des chambres 2 et 3 à l'entrée de la chambre 1 (imbrication)
                // les retours passent par la résonance de la chambre 1 : ils sont ramenés à son gain (1 − réinjection),
                // sinon une corde très réinjectée dans un écho s'emballe ; anti-continu dans chaque boucle
                const auto in1 = s + retScale * (cs[1].fb * y[1] + cs[2].fb * y[2]);
                ch[0].line.write (cs[0].freeze ? raw[0] : fastTanh (ch[0].dc.process (in1 + cs[0].fb * y[0])));
                if (! shared && (live[1] || ! cs[1].freeze)) ch[1].line.write (cs[1].freeze ? raw[1] : fastTanh (ch[1].dc.process (y[0])));
                if (! shared && (live[2] || ! cs[2].freeze)) ch[2].line.write (cs[2].freeze ? raw[2] : fastTanh (ch[2].dc.process (y[1]))); // gelée et coupée : intacte
                if (i < myc::kBus) own[(size_t) i] = (float) y[0];
                // --- sortie : chaque chambre à son niveau, décalage gauche / droite par une courte mémoire de sortie
                double oL = 0.0, oR = 0.0;
                for (int c = 0; c < numChambers; ++c)
                {
                    auto& K = ch[(size_t) c];
                    const auto& S = cs[(size_t) c];
                    if (! live[(size_t) c]) { K.lpFm = K.env = 0.0; continue; }
                    K.lpFm += (y[c] - K.lpFm) * fmSoftC;
                    const auto ay = std::abs (y[c]);
                    K.env = ay > K.env ? ay : K.env * 0.9995;
                    if (S.level <= 0.0005) continue;
                    const auto o = (y[c] + fmo[c]) * S.outG;
                    K.oh.write (o);
                    if (std::abs (S.offset) > 0.001)
                    {
                        const auto dd = std::abs (S.offset) * 0.02 * sr;
                        const auto del = K.oh.read (dd + 3.0);
                        oL += S.offset < 0.0 ? del : o; oR += S.offset > 0.0 ? del : o;
                    }
                    else { oL += o; oR += o; }
                }
                // --- générations : un tour de la boucle comptée
                if (genRun || fmGenV > 0.0)
                {
                    genAcc += 1.0;
                    const auto loopLen = std::max (8.0, ch[(size_t) gch].d + (gch > 0 ? ch[0].d : 0.0) + (gch > 1 ? ch[1].d : 0.0));
                    if (genAcc >= loopLen)
                    {
                        genAcc -= loopLen;
                        gen = (gen + 1) % glen;
                        genV = glaw == 4 ? (double) gen / (double) (glen - 1) * 2.0 - 1.0 : lawValue (glaw, gen, p[genChaos] / 100.0 + md[dGenAmt] * 0.5, orageX);
                    }
                }
                const auto eo = senv.getStage() == Adsr::attack ? 1.0 - atkW * (1.0 - e) : e;
                const auto amp = envOut > 0.0 ? tailG - envOut * std::max (0.0, tailG - eo) : tailG;
                const auto g = baseGain * amp * 2.0;
                const auto l = oL * g * gl, r = oR * g * gr;
                L[i] += (float) l; R[i] += (float) r;
                if (shared && i < myc::Shared::kShare) { gainL[(size_t) i] = (float) (g * gl); gainR[(size_t) i] = (float) (g * gr); }
                pk = std::max (pk, std::abs (l) + std::abs (r));
                if (released) tailG *= tailCoef;
            }
            (void) env0;
        }
        lastEnv = senv.level();
        lastCs = cs; // 1er déc. 2026 : réglages des chambres du dernier point de commande (chambres partagées)
        for (int c = 0; c < numChambers; ++c) energy[(size_t) c] = ch[(size_t) c].env;
        // fin de la voix : queue écoulée, ou silence depuis 0,3 s après le relâchement
        // 29 nov. 2026 (Mycélium 2, « des choses qui se coupent ») : le silence doit aussi durer plus longtemps qu'un
        // tour des chambres. Un écho de 500 ms sur une frappe brève laisse 0,5 s de silence entre deux répétitions :
        // la voix se taisait au premier trou et l'écho était coupé net.
        if (released)
        {
            quiet = pk < 1.0e-6 ? quiet + n : 0;
            const auto quietMax = std::min (8.0 * sr, 0.3 * sr + 1.5 * 0.001 * sr * (timesMs[0] + (live[1] ? timesMs[1] : 0.0) + (live[2] ? timesMs[2] : 0.0)));
            if (tailG < 1.0e-4 || quiet > (int) quietMax) { active = false; for (auto& c : ch) c.clearState(); }
        }
        // garde-fou : aucune valeur invalide ne reste dans les boucles
        for (auto& c : ch) if (! std::isfinite (c.env + c.lpFm + c.d)) { c.reset(); c.d = 100.0; }
    }

private:
    /** Ce qui tourne dans la boucle d'une chambre : filtre, phaser, diffusion, transposition, saturation. */
    double loop (myc::Chamber& K, const myc::ChSet& S, double x) noexcept { return myc::chamberLoop (K, S, x, sr); }

    struct SparkState
    {
        double t = 0.0, ph = 0.0, lp = 0.0, amp = 0.0, prevW = 0.0, gpos[2] {}, gt[2] { 1.0, 1.5 }, glen[2] { 1.0, 1.0 }, smp = 0.0;
        int lastStep = -1;
        std::uint32_t rng = 1;
        croc::Noise noise;
        StateFilter f;
        double rnd() noexcept { rng = rng * 1664525u + 1013904223u; return (double) (rng >> 8) / 16777216.0; }
    };

    /** Une étincelle (k : A ou B). e : enveloppe de l'étincelle (sons tenus ; les frappes l'ont sur le son, dans render). */
    double spark (int k, int type, double hz, double color, double hard, double lenMs, double density, double e, const float* p, int idx) noexcept
    {
        using namespace myc;
        auto& S = spk[(size_t) k];
        const auto t = S.t;
        S.t += 1.0;
        const auto lenS = std::max (1.0, lenMs * 0.001 * sr);
        const auto lpC = 0.03 + 0.97 * color * color;
        double x = 0.0;
        switch (type)
        {
            case skClic:
            {
                const auto w = 1.0 + (1.0 - color) * 24.0;
                x = t < w ? 1.0 : 0.0;
                break;
            }
            case skFrappe:
            {
                if (t > lenS * 8.0) break;
                const auto n = S.noise.next (0.0);
                const auto fc = 200.0 * fastExp2 (hard * 6.5);
                x = S.f.process (n, fc, 0.15, sr).low * std::exp (-t / lenS) * 4.0 + (t < 2.0 ? 1.0 : 0.0);
                break;
            }
            case skPince:
            {
                const auto per = sr / std::max (8.0, hz);
                if (t < per) { S.lp += (S.noise.next (0.0) - S.lp) * lpC; x = S.lp * 1.4; }
                break;
            }
            case skGoutte:
            {
                if (t > lenS * 6.0) break;
                const auto base = 400.0 * fastExp2 (color * 3.0);
                const auto f = base * (1.0 + 1.5 * (1.0 - std::exp (-t / (lenS * 0.3))));
                S.ph += f / sr; S.ph -= std::floor (S.ph);
                x = fastSin2Pi (S.ph) * std::exp (-t / lenS);
                break;
            }
            case skZap:
            {
                if (t > lenS * 5.0) break;
                const auto fz = 1000.0 * fastExp2 (color * 4.0);
                const auto f = hz + (fz - hz) * std::exp (-t / (lenS * 0.4));
                S.ph += f / sr; S.ph -= std::floor (S.ph);
                x = fastSin2Pi (S.ph) * std::exp (-t / (lenS * 1.2));
                break;
            }
            case skSouffle:
            {
                const auto col = std::clamp ((int) p[spNoise], 0, 3);
                const auto w = S.noise.next (col == 1 ? 0.5 : col == 2 ? 1.0 : 0.0);
                x = col == 3 ? (w - S.prevW) * 0.7 : w;
                S.prevW = w;
                S.lp += (x - S.lp) * lpC;
                x = S.lp * e * 0.5;
                break;
            }
            case skArchet:
            {
                const auto dt = std::clamp (hz / sr, 1.0e-6, 0.45);
                S.ph += dt; if (S.ph >= 1.0) S.ph -= 1.0;
                const auto saw = 2.0 * S.ph - 1.0 - polyBlep (S.ph, dt);
                const auto nz = S.noise.next (0.0);
                // pression (dureté) : plus de frottement que de souffle ; vitesse : plus fort et plus brillant
                const auto speed = std::clamp (p[spBow] / 100.0, 0.0, 1.0);
                const auto v = saw * (0.3 + 0.7 * hard) * (1.0 + 0.15 * nz) + nz * 0.4 * (1.0 - hard);
                S.lp += (v - S.lp) * std::min (1.0, lpC * (0.5 + speed));
                x = S.lp * e * 0.35 * (0.4 + 1.2 * speed);
                break;
            }
            case skGrain:
            {
                const auto& wb = croc::bank();
                const auto dt = std::clamp (hz / sr, 1.0e-6, 0.45);
                S.ph += dt; if (S.ph >= 1.0) S.ph -= 1.0;
                const auto tab = std::clamp ((int) (hard * 10.99), 0, croc::numTables - 1);
                const auto pos = color * (croc::frames - 1);
                const auto f0 = std::min (croc::frames - 2, (int) pos);
                const auto fr = pos - f0;
                const auto mip = WaveBank::mipFor (dt);
                const auto a = wb.read (tab * croc::frames + f0, mip, S.ph), b = wb.read (tab * croc::frames + f0 + 1, mip, S.ph);
                x = (a + (b - a) * fr) * e * 0.4;
                break;
            }
            case skCrepit:
            {
                if (S.rnd() < density / sr) S.amp = (0.3 + 0.7 * S.rnd()) * (S.rnd() < 0.5 ? -1.0 : 1.0);
                S.lp += (S.amp - S.lp) * lpC;
                x = S.lp * e;
                S.amp *= 0.97;
                break;
            }
            case skRafale:
            {
                const auto stepS = std::max (16.0, croc::divQuarters ((int) p[spSync]) / std::max (0.1, (sh != nullptr ? sh->bpm : 120.0) / 60.0) * sr);
                const auto step = (int) std::floor (t / stepS);
                const auto pulses = std::clamp ((int) p[spPulses], 1, 16);
                if (step != S.lastStep)
                {
                    S.lastStep = step;
                    const auto st = step % 16;
                    const bool drawn = p[spRafMode] > 0.5f;
                    if (drawn ? p[spRafBase + st] > 0.5f : (st * pulses) % 16 < pulses) S.amp = 1.0;
                }
                const auto n = S.noise.next (0.0);
                S.lp += (n * S.amp - S.lp) * lpC;
                x = (S.lp * 1.5 + (S.amp > 0.99 ? 0.5 : 0.0)) * e;
                S.amp *= std::exp (-1.0 / (0.004 * sr + lenS * 0.2));
                break;
            }
            case skSpores:
            {
                // grains tirés de la mémoire du réseau, sur un fin crépitement (la graine : il réveille une mémoire vide)
                if (S.rnd() < density / sr) S.amp = 0.5 * (S.rnd() < 0.5 ? -1.0 : 1.0);
                S.lp += (S.amp - S.lp) * lpC;
                S.amp *= 0.95;
                if (sh == nullptr || sh->mem == nullptr || ! sh->memAny) { x = S.lp * e; break; }
                x = S.lp * 0.35;
                const auto win = std::clamp ((int) (p[memLen] * 0.001 * sr), 64, sh->memSize - 64);
                for (int g = 0; g < 2; ++g)
                {
                    if (S.gt[g] >= 1.0)
                    {
                        if (S.rnd() > std::min (1.0, density * S.glen[g] / sr * 2.0) && t > 0.0) { S.gt[g] = 1.0; continue; }
                        S.gt[g] = 0.0;
                        S.glen[g] = std::max (32.0, lenS * (2.0 + 2.0 * S.rnd()));
                        S.gpos[g] = (double) ((sh->memW - win + (int) (S.rnd() * (win - S.glen[g] - 8)) + 2 * sh->memSize) % sh->memSize);
                    }
                    const auto w = 0.5 - 0.5 * fastSin2Pi (S.gt[g] + 0.25);
                    x += w * sh->mem[(size_t) (((int) S.gpos[g]) % sh->memSize)];
                    S.gpos[g] += 1.0; if (S.gpos[g] >= sh->memSize) S.gpos[g] -= sh->memSize;
                    S.gt[g] += 1.0 / S.glen[g];
                }
                x *= e * 1.2;
                break;
            }
            case skSample:
            {
                if (p[spSrc] > 0.5f)
                {
                    // piste précédente : son entrée traverse les chambres
                    if (sh != nullptr && sh->nbL != nullptr && sh->nbR != nullptr && idx < 32)
                        x = 0.5 * ((double) sh->nbL[idx] + (double) sh->nbR[idx]) * e * smpG;
                    break;
                }
                if (smpPtr () == nullptr) break;
                const auto& d = smpPtr()->data;
                const auto rate = hz / 261.6255653 * smpPtr()->sampleRate / sr;
                const auto i0 = (size_t) S.smp;
                if (i0 + 1 >= d.size()) break;
                const auto f = S.smp - (double) i0;
                x = (d[i0] + (d[i0 + 1] - d[i0]) * f) * e * smpG;
                S.smp += rate;
                break;
            }
            default: break;
        }
        return x;
    }
    const SampleBuffer* smpPtr() const noexcept { return sh != nullptr ? sh->sample : nullptr; }

    double sr = 48000.0, vel = 0.8, pan = 0.0, spread = 0.0, tailG = 1.0, genAcc = 0.0, genV = 0.0, orageX = 0.37, memPos = 0.0, lastEnv = 0.0;
    double feLast = 0.0, peLast = 0.0, vt = 0.0, vieJit = 0.0, vieJitT = 0.0, vieAcc = 0.0, smpG = 1.0;
    std::array<double, myc::numChambers> fmPh {};
    std::uint64_t vseed = 1;
    Adsr fenvV, penvV;
    std::array<myc::Chamber, myc::numChambers> ch;
    std::array<SparkState, 2> spk {};
    std::array<float, myc::kBus> own {};
    double brake = 1.0; // garde-fou d'emballement (1 : libre ; baisse seulement quand une chambre sature)
    Adsr senv;
    Glide pitch;
    const myc::Shared* sh = nullptr;
    std::array<double, myc::numDests> zeroMod {};
    std::uint32_t rng = 1;
    int target = 60, from = -1, quiet = 0, gen = 0;
    bool active = false, pending = false, released = false, legatoPending = false, releaseAfterStart = false, wasActive = false;
};

namespace myc
{
    /** 29 nov. 2026 — MYCÉLIUM 2 : le RÉSEAU partagé, après toutes les voix. Un écho stéréo que toutes les notes
        nourrissent et qui peut revenir dans leurs cordes (Retour aux cordes) : réinjection jusqu'à 130 % tenue par
        un régulateur qui RESPIRE (au-delà de 100 %, le réseau s'entretient seul, enfle et se retient au rythme de la
        mesure), croisement gauche / droite, couleur, morsure (saturation dans la boucle), transposition,
        flottement ; au tempo, des événements tirés d'une graine (le même motif revient à chaque cycle) : porte
        (autorythme), gel par à-coups, bégaiement, glitch (lecture à l'envers, à double vitesse, à demi-vitesse,
        broyée) — le glitch est réenregistré dans la boucle : le son se transforme tout seul de tour en tour.
        Rien n'est alloué dans le rendu : lignes de 8,5 s, transposition de 0,1 s, bégaiement de 1,5 s. */
    struct Net
    {
        Line l[2], ps[2], st[2];
        double dCur[2] { -1.0, -1.0 }, lp[2] {}, hp[2] {}, dcx[2] {}, dcy[2] {}, env = 0.0, gov = 1.0, psPh = 0.0, wobPh = 0.0;
        double gate = 1.0, gateT = 1.0, idleG = 1.0, stMix = 0.0, gl = 0.0, crushH[2] {}, crushN = 0.0, outEnv = 0.0, peak = 0.0;
        std::int64_t step = std::numeric_limits<std::int64_t>::min();
        int stepLen = 1, stepT = 0, glitch = -1, crushHold = 8, stW0 = 0, stLen = 64, pagePos = -1, idleN = 0;
        bool frozen = false, stut = false, was = false;
        float pageMask = 0.0f;
        void prepare (double sr)
        {
            for (auto& x : l) x.prepare ((int) (8.5 * sr));
            for (auto& x : ps) x.prepare ((int) (0.1 * sr));
            for (auto& x : st) x.prepare ((int) (1.5 * sr));
            clear();
        }
        void clear() noexcept
        {
            for (auto& x : l) x.clearAll();
            for (auto& x : ps) x.clearAll();
            for (auto& x : st) x.clearAll();
            dCur[0] = dCur[1] = -1.0;
            for (int c = 0; c < 2; ++c) { lp[c] = hp[c] = dcx[c] = dcy[c] = crushH[c] = 0.0; }
            env = 0.0; gov = 1.0; psPh = 0.0; wobPh = 0.0; gate = gateT = 1.0; idleG = 1.0; stMix = 0.0; gl = 0.0; crushN = 0.0;
            outEnv = 0.0; peak = 0.0; step = std::numeric_limits<std::int64_t>::min(); stepT = 0; glitch = -1; frozen = stut = false;
            pagePos = -1; idleN = 0; pageMask = 0.0f;
        }
    };

    /** Le pas d'un autorythme est-il joué ? (même calcul pour le son et pour l'écran) */
    inline bool gateStepOn (const float* p, std::int64_t st, int cycSteps, std::uint64_t seed) noexcept
    {
        const auto& X = netIx();
        const auto gm = std::clamp ((int) p[X.gmode], 0, 3);
        if (gm == 0) return true;
        const auto steps = std::clamp ((int) p[X.gsteps], 2, 16), hits = std::clamp ((int) p[X.ghits], 1, steps);
        const auto rot = std::clamp ((int) p[X.grot], 0, 15);
        const auto pos = (int) (((st % steps) + steps) % steps);
        const auto key = cycSteps > 0 ? ((st % cycSteps) + cycSteps) % cycSteps : st;
        const auto prob = std::clamp (p[X.gprob] / 100.0, 0.0, 1.0);
        auto h = [&] (std::uint64_t salt) { return croc::hash01 ((std::uint64_t) (key + 1000003) * 2654435761u + seed * 7919u + salt); };
        bool on = true;
        if (gm == 1) on = ((((pos + rot) % steps) * hits) % steps) < hits;
        else if (gm == 2) on = p[X.gs1 + pos] > 0.5f;
        else on = h (11) < prob;
        if (gm != 3 && on && prob < 0.999 && h (13) >= prob) on = false;
        return on;
    }
} // namespace myc

class Mycelium final : public SynthBase<MyceliumVoice, 8>
{
public:
    Mycelium()
    {
        (void) croc::bank();
        for (int i = 0; i < 8; ++i) { voices[(size_t) i].seed (0x3A7Cu * (std::uint32_t) (i + 3)); voices[(size_t) i].setShared (&sh); }
        orb.seed = 0x3A7Cu;
        for (int k = 0; k < myc::numLfos; ++k) { lfoNoise[(size_t) k].r = 0x51D3u + 7919u * (std::uint32_t) k; chaosX[(size_t) k] = 0.37; chaosLast[(size_t) k] = -1; }
        vx = { verb.index ("size"), verb.index ("decay"), verb.index ("predelay"), verb.index ("brightness"), verb.index ("lowcut"), verb.index ("highcut"),
               verb.index ("width"), verb.index ("mix"), verb.index ("freeze"), verb.index ("distance"), verb.index ("diffusion"), verb.index ("character") };
        (void) myc::netIx();
    }
    const ModuleDesc& desc() const noexcept override { return myc::desc(); }

    void prepare (double s, int maxBlock) override
    {
        mem.assign ((size_t) (s * myc::memSeconds) + 64, 0.0f);
        sh.mem = mem.data(); sh.memSize = (int) mem.size(); sh.memW = 0; sh.memAny = false;
        SynthBase::prepare (s, maxBlock);
        sh.sr = s;
        dist.prepare (s); fA.prepare (s); fB.prepare (s); stereo.prepare (s); phaser.reset();
        net.prepare (s); net.was = false;
        shCh[0].prepare (s, 2.0); shCh[1].prepare (s, 4.0); // 1er déc. 2026 : chambres 2 et 3 partagées (greffon Force)
        shWas = shTail = false; shHoldL = shHoldR = 0.0; shBrake = 1.0;
        verb.prepare (s, std::max (64, maxBlock));
        for (auto& v : vb) v.assign ((size_t) std::max (maxBlock, 1024), 0.0f);
        rvWas = false;
    }

    void reset() noexcept override
    {
        SynthBase::reset();
        dist.reset(); fA.reset(); fB.reset(); stereo.reset(); phaser.reset();
        for (auto& c : shCh) c.reset();
        sh.shareOn = false; shWas = shTail = false; shHoldL = shHoldR = 0.0; shBrake = 1.0; haveLeadCs = false;
        orb = {}; orb.seed = 0x3A7Cu;
        std::fill (mem.begin(), mem.end(), 0.0f);
        sh.memW = 0; sh.memAny = false; sh.busPrev.fill (0.0f); sh.busCur.fill (0.0f); sh.nPrev = sh.nCur = 0; sh.lenPrev = sh.lenCur = 0;
        fenv = 0.0; leadFe = 0.0; follow = 0.0; limG = 1.0; tailOn = false; quietOut = 0; clearWas = false;
        memLvl = 0.0; noteSec = 0.0; lfoAcc = {}; lanes = {}; chaosX.fill (0.37); chaosCur = {}; chaosPrev = {}; chaosLast.fill (-1);
        normFor = nullptr; sh.smpNorm = 1.0;
        net.clear(); net.was = false; sh.netLen = 0; sh.netPrev.fill (0.0f);
        verb.reset(); rvWas = false; rvEnv = rvPeak = 0.0; pFast = pSlow = 0.0; pG = 1.0; dEnv = 0.0; dPeak = 0.0;
    }

    void noteOn (int note, float velocity) noexcept override
    {
        SynthBase::noteOn (note, velocity);
        ++noteCount;
        keyNote = note;
    }

    void positionChanged (double ppq, bool playing) noexcept override { blockPpq = ppq; transport = playing; } // 29 nov. 2026 : par SynthBase (Orbitorium)
    void setSample (int index, const SampleBuffer* s) noexcept override { if (index == 0) sh.sample = s != nullptr && ! s->firmware && ! s->data.empty() ? s : nullptr; }
    void setNeighbor (const float* l, const float* r) noexcept override { sh.nbL = l; sh.nbR = r; }
    bool isActive() const noexcept override { return SynthBase::isActive() || tailOn || shTail; }
    /** 1er déc. 2026 : chambres 2 et 3 partagées par toutes les voix quand elles font écho (greffon Force, où la charge
        l'impose ; ailleurs, pour les essais). Le son reste très proche, il n'est pas identique : les échos de toutes les
        notes passent dans les mêmes chambres. */
    void setSharedChambers (bool on) noexcept { shareAllowed = on; }
    bool sharedChambersNow() const noexcept { return sh.shareOn; }

    /** Écran : ORB (6), énergie des chambres (3), génération, une voix sonne, poids des coins (4), ORB en marche,
        gestes effectifs (16), temps des chambres en ms (3), activité FM ; puis (48 valeurs) échanges d'intrication,
        remplissage de la mémoire, activité des spores, réservé, pas en cours des 4 couloirs, valeur des 4 couloirs. */
    int ownStatus (float* out, int max) const noexcept override // 29 nov. 2026 : l'Orbitorium suit à partir de 64
    {
        if (max < 36) return 0;
        if (max >= 48)
        {
            out[36] = shownIntric.load (std::memory_order_relaxed);
            out[37] = shownMem.load (std::memory_order_relaxed);
            out[38] = shownSpores.load (std::memory_order_relaxed);
            out[39] = 0.0f;
            for (int l = 0; l < 4; ++l) { out[40 + l] = (float) shownStep[(size_t) l].load (std::memory_order_relaxed); out[44 + l] = shownLane[(size_t) l].load (std::memory_order_relaxed); }
        }
        for (int k = 0; k < 6; ++k) out[k] = shownOrb[(size_t) k].load (std::memory_order_relaxed);
        for (int c = 0; c < 3; ++c) { out[6 + c] = shownEn[(size_t) c].load (std::memory_order_relaxed); out[32 + c] = shownMs[(size_t) c].load (std::memory_order_relaxed); }
        out[9] = (float) shownGen.load (std::memory_order_relaxed);
        out[10] = sounding.load (std::memory_order_relaxed) ? 1.0f : 0.0f;
        for (int c = 0; c < 4; ++c) out[11 + c] = shownW[(size_t) c].load (std::memory_order_relaxed);
        out[15] = shownMorphOn.load (std::memory_order_relaxed) ? 1.0f : 0.0f;
        for (int g = 0; g < 16; ++g) out[16 + g] = shownG[(size_t) g].load (std::memory_order_relaxed);
        out[35] = shownFm.load (std::memory_order_relaxed);
        // 29 nov. 2026 (Mycélium 2) : réseau (niveau, pas 0-15 ou −1, porte, vie du régulateur, gel 1 / bégaiement 2 /
        // glitch 4, niveau de la réverbération, motif des 16 pas en cours (bits), temps de la ligne de gauche en ms)
        if (max >= 56) for (int k = 0; k < 8; ++k) out[48 + k] = shownNet[(size_t) k].load (std::memory_order_relaxed);
        return max >= 56 ? 56 : max >= 48 ? 48 : 36;
    }

protected:
    const float* adjust (const float* p) noexcept override
    {
        return syncRates (p, myc::numSlots, { { myc::o1Rate, myc::o1Sync } });
        // (les 8 LFO du mouvement calculent leur vitesse au tempo eux-mêmes, voir blockStart)
    }

    void configure (const float* p) noexcept override
    {
        const auto v = std::clamp ((int) p[myc::voices], 1, 8);
        switch ((int) p[myc::vMode])
        {
            case 1: setMode (true, false, v); break;
            case 2: setMode (true, true, v); break;
            case 3: setMode (true, true, v, std::clamp ((int) p[myc::uniVoices], 2, 8)); break;
            default: setMode (v == 1, true, v); break;
        }
    }

    void voiceDone (int i, const float* /*vp*/) noexcept override
    {
        const auto& v = voices[(size_t) i];
        const auto& b = v.ownBus();
        for (int k = 0; k < sh.lenCur; ++k) sh.busCur[(size_t) k] += b[(size_t) k];
        ++sh.nCur;
        if (i == lastVoice) { leadEn = v.energy; leadGen = v.generation(); leadMs = v.timesMs; leadFe = v.filterEnv(); haveLead = true; }
        if (i == lastVoice || ! haveLeadCs) { leadCs = v.chamberSettings(); haveLeadCs = true; }
        if (sh.shareOn)
        {
            const auto& gL = v.sharedGainL();
            const auto& gR = v.sharedGainR();
            for (int k = 0; k < std::min (sh.lenCur, myc::Shared::kShare); ++k) { shGl[(size_t) k] += gL[(size_t) k]; shGr[(size_t) k] += gR[(size_t) k]; ++shCnt[(size_t) k]; }
        }
    }

    /** ORB, gestes et liens, routes de l'ORB : modulations communes du bloc. */
    void blockStart (const float* q, int n) noexcept override
    {
        using namespace myc;
        sh.bpm = bpm;
        // intrication : les chambres 1 du bloc précédent
        sh.busPrev = sh.busCur; sh.busCur.fill (0.0f); sh.nPrev = sh.nCur; sh.nCur = 0;
        sh.lenPrev = sh.lenCur; sh.lenCur = std::min (n, kBus);
        const auto dtB = (double) n / sr;
        const int notes = noteCount; noteCount = 0;
        if (notes > 0) { noteSec = 0.0; if (q[orbRetrig] > 0.5f) orb.restart (q); }
        const bool anyActive = SynthBase::isActive();
        const auto qps = std::clamp (bpm, 20.0, 400.0) / 60.0; // noires par seconde

        // --- échantillon de l'étincelle : niveau auto (efficace des 2 premières secondes)
        if (sh.sample != normFor)
        {
            normFor = sh.sample;
            sh.smpNorm = 1.0;
            if (normFor != nullptr)
            {
                const auto& d = normFor->data;
                const auto cnt = std::min (d.size(), (size_t) (2.0 * std::max (8000.0, normFor->sampleRate)));
                double e = 0.0;
                for (size_t k = 0; k < cnt; ++k) e += (double) d[k] * d[k];
                const auto rms = std::sqrt (e / (double) std::max<size_t> (1, cnt));
                sh.smpNorm = rms > 1.0e-6 ? std::clamp (0.2 / rms, 0.125, 8.0) : 1.0;
            }
        }

        // --- mouvement : les 8 LFO puis les 4 couloirs (chaque pas joue l'un des LFO, à son niveau), comme Croc Glacé
        std::array<double, numLfos> lv {};
        for (int k = 0; k < numLfos; ++k)
        {
            const auto* Lf = q + lfoBase + k * lfoStride;
            const auto hz = std::max (0.0, lfoSyncHz ((int) Lf[lfSync], (double) Lf[lfRate], bpm));
            const bool retrig = Lf[lfRetrig] > 0.5f, synced = Lf[lfSync] > 0.5f;
            double cyc;
            if (retrig) cyc = noteSec * hz;
            else if (synced && transport) cyc = blockPpq / qps * hz;
            else { lfoAcc[(size_t) k] += hz * dtB; if (lfoAcc[(size_t) k] > 1.0e7) lfoAcc[(size_t) k] = 0.0; cyc = lfoAcc[(size_t) k]; }
            lv[(size_t) k] = lfoValue ((int) Lf[lfShape], cyc + Lf[lfPhase] / 360.0, (int) std::lround (Lf[lfSteps]), k) * Lf[lfAmt] / 100.0;
        }
        std::array<double, numLanes> laneV {};
        std::array<int, numLanes> laneDst {};
        for (int l = 0; l < numLanes; ++l)
        {
            const auto* C = q + laneBase + l * laneStride;
            auto& st = lanes[(size_t) l];
            laneDst[(size_t) l] = -1;
            if (C[lnOn] < 0.5f)
            {
                st.value = 0.0;
                hub.setExtra (exLane1 + l, 0.0);
                shownStep[(size_t) l].store (-1, std::memory_order_relaxed);
                shownLane[(size_t) l].store (0.0f, std::memory_order_relaxed);
                continue;
            }
            const auto len = std::clamp ((int) std::lround (C[lnLen]), 1, laneSteps);
            const auto dq = croc::divQuarters ((int) C[lnDiv]);
            const auto mode = std::clamp ((int) C[lnMode], 0, 2);
            if (mode == 1 && notes > 0) st.acc = 0.0;
            const auto swing = std::clamp (C[lnSwing] / 100.0, 0.5, 0.75);
            const auto smooth = C[lnSmooth] / 100.0, curve = C[lnCurve] / 100.0, fold = C[lnFold] / 100.0, jit = C[lnJitter] / 100.0;
            const auto quant = (int) std::lround (C[lnQuant]);
            const auto dir = std::clamp ((int) C[lnDir], 0, 3);
            const auto single = std::clamp ((int) C[lnSrc], 0, numLfos);
            const auto motif = std::clamp ((int) C[lnMotif], 0, (int) croc::motifs().size());
            const croc::Motif* mt = motif > 0 ? &croc::motifs()[(size_t) (motif - 1)] : nullptr;
            const auto posQ = mode == 0 && transport ? blockPpq : st.acc;
            const auto pairPos = posQ / (2.0 * dq);
            const auto pairN = (std::int64_t) std::floor (pairPos);
            const auto fr = pairPos - (double) pairN;
            const auto stepN = pairN * 2 + (fr >= swing ? 1 : 0);
            const auto m = (int) (((stepN % len) + len) % len);
            int idx;
            switch (dir)
            {
                case 1: idx = len - 1 - m; break;
                case 2: { const auto per = std::max<std::int64_t> (1, 2 * len - 2); const auto k = (int) (((stepN % per) + per) % per); idx = len <= 1 ? 0 : (k < len ? k : (int) per - k); break; }
                case 3: idx = std::min (len - 1, (int) (croc::hash01 ((std::uint64_t) stepN * 977u + (std::uint64_t) l * 31u) * len)); break;
                default: idx = m; break;
            }
            double x;
            if (single > 0) x = lv[(size_t) (single - 1)];
            else
            {
                const auto lfo = mt != nullptr ? (int) mt->src[idx % 16] : std::clamp ((int) C[laneHead + idx * 2], 0, numLfos);
                const auto lvl = mt != nullptr ? mt->lvl[idx % 16] / 100.0 : C[laneHead + idx * 2 + 1] / 100.0;
                x = (lfo >= numLfos ? 1.0 : lv[(size_t) lfo]) * lvl;
            }
            if (jit > 0.0) x += jit * (croc::hash01 ((std::uint64_t) stepN * 131u + (std::uint64_t) l * 7u + 5u) * 2.0 - 1.0);
            if (curve != 0.0) { const auto e = curve > 0.0 ? 1.0 + 3.0 * curve : 1.0 / (1.0 - 3.0 * curve); x = (x < 0.0 ? -1.0 : 1.0) * std::pow (std::min (1.0, std::abs (x)), e); }
            if (fold > 0.0) x = fastSin2Pi (x * (1.0 + 4.0 * fold) * 0.25);
            if (quant >= 2) x = std::round ((std::clamp (x, -1.0, 1.0) + 1.0) * 0.5 * (quant - 1)) / (quant - 1) * 2.0 - 1.0;
            x = std::clamp (x, -1.0, 1.0);
            if (smooth > 0.0) st.value += (x - st.value) * (1.0 - std::exp (-dtB / std::max (1.0e-4, smooth * 0.7 * dq / qps)));
            else st.value = x;
            st.acc += dtB * qps;
            if (st.acc > 1.0e7) st.acc = 0.0;
            laneV[(size_t) l] = C[lnAmt] / 100.0 * st.value;
            laneDst[(size_t) l] = std::clamp ((int) C[lnDst], 0, numDests + numGestes - 1);
            hub.setExtra (exLane1 + l, st.value);
            shownStep[(size_t) l].store (idx, std::memory_order_relaxed);
            shownLane[(size_t) l].store ((float) st.value, std::memory_order_relaxed);
        }
        noteSec += dtB;

        // --- ORB (calé sur la grille quand il est au tempo et en lecture)
        std::array<double, numOrbOuts> o {};
        if (q[o1Sync] > 0.5f && transport && q[orbRetrig] < 0.5f && (int) q[o1Shape] < croc::osLorenz)
        {
            const auto hz = std::max (0.0, (double) q[o1Rate]) * ((int) q[o1Dir] == 1 ? -1.0 : 1.0);
            const auto targetC = blockPpq / qps * hz;
            orb.ph2 += (targetC - orb.cyc) * q[o2Ratio] * (q[o2Dir] > 0.5f ? 1.0 : -1.0);
            orb.ph3 += (targetC - orb.cyc) * q[o3Ratio] * (q[o3Dir] > 0.5f ? 1.0 : -1.0);
            orb.ph2 -= std::floor (orb.ph2); orb.ph3 -= std::floor (orb.ph3);
            orb.cyc = targetC;
            orb.step (q, 0.0, o, dtB); // l'orbite est calée sur la grille, la physique (élastique, gravité) avance quand même
        }
        else orb.step (q, dtB, o);

        // --- gestes : leur valeur, plus la part des coins de l'ORB
        std::array<double, numGestes> g {};
        for (int k = 0; k < numGestes; ++k) g[(size_t) k] = std::clamp (q[gBase + k] / 100.0, 0.0, 1.0);
        if (q[morphOn] > 0.5f)
        {
            const auto gx = 0.5 * (o[0] + 1.0), gy = 0.5 * (1.0 - o[1]);
            const std::array<double, numCorners> w { (1.0 - gx) * (1.0 - gy), gx * (1.0 - gy), (1.0 - gx) * gy, gx * gy };
            const auto amt = std::clamp (q[morphAmt] / 100.0, 0.0, 1.0);
            for (int c = 0; c < numCorners; ++c)
            {
                const auto k = std::clamp ((int) q[kA + c], 0, numGestes - 1);
                g[(size_t) k] = std::clamp (g[(size_t) k] + amt * w[(size_t) c], 0.0, 1.0);
                shownW[(size_t) c].store ((float) w[(size_t) c], std::memory_order_relaxed);
            }
            shownMorphOn.store (true, std::memory_order_relaxed);
        }
        else shownMorphOn.store (false, std::memory_order_relaxed);
        // couloirs qui jouent un geste
        for (int l = 0; l < numLanes; ++l)
            if (laneDst[(size_t) l] >= numDests)
            {
                const auto k = laneDst[(size_t) l] - numDests;
                g[(size_t) k] = std::clamp (g[(size_t) k] + laneV[(size_t) l], 0.0, 1.0);
            }

        // --- liens des gestes, puis routes de l'ORB, puis couloirs
        auto& md = sh.mod;
        md.fill (0.0);
        for (int k = 0; k < numGestes; ++k)
        {
            shownG[(size_t) k].store ((float) g[(size_t) k], std::memory_order_relaxed);
            if (g[(size_t) k] <= 0.0001) continue;
            for (int l = 0; l < linksPerGeste; ++l)
            {
                const auto dst = std::clamp ((int) q[linkAt (k, l, lDst)], 0, numDests - 1);
                if (dst == dNone) continue;
                md[(size_t) dst] += linkValue ((int) q[linkAt (k, l, lKind)], q[linkAt (k, l, lAmt)] / 100.0, q[linkAt (k, l, lTh)] / 100.0, g[(size_t) k]);
            }
        }
        for (int r = 0; r < numRoutes; ++r)
        {
            const auto* R = q + routeBase + r * 3;
            const auto dst = std::clamp ((int) R[1], 0, numDests - 1);
            if (dst != dNone && R[2] != 0.0f) md[(size_t) dst] += R[2] / 100.0 * o[(size_t) std::clamp ((int) R[0], 0, numOrbOuts - 1)];
        }
        for (int l = 0; l < numLanes; ++l)
            if (laneDst[(size_t) l] > dNone && laneDst[(size_t) l] < numDests) md[(size_t) laneDst[(size_t) l]] += laneV[(size_t) l];
        md[dNone] = 0.0;

        // --- mémoire : vider
        const bool clr = q[memClear] > 0.5f;
        if (clr && ! clearWas) { std::fill (mem.begin(), mem.end(), 0.0f); sh.memAny = false; memLvl = 0.0; }
        clearWas = clr;
        // écran : échanges d'intrication (chambres des autres notes), remplissage de la mémoire, spores
        {
            double e = 0.0;
            if (sh.nPrev > 1 && sh.lenPrev > 0) { for (int k = 0; k < sh.lenPrev; ++k) e += (double) sh.busPrev[(size_t) k] * sh.busPrev[(size_t) k]; e = std::sqrt (e / sh.lenPrev); }
            const auto it = std::clamp (q[intric] / 100.0 + md[dIntric], 0.0, 1.0);
            const bool polyLike = (int) q[vMode] == 0 || (int) q[vMode] == 3;
            shownIntric.store ((float) (polyLike ? std::clamp (e * it * 6.0, 0.0, 1.0) : 0.0), std::memory_order_relaxed);
            const auto lvl = sh.memAny ? std::clamp (memLvl * 3.0, 0.0, 1.0) : 0.0;
            shownMem.store ((float) lvl, std::memory_order_relaxed);
            const bool sp = (int) q[spA] == skSpores || (int) q[spB] - 1 == skSpores;
            const auto me = std::clamp (q[memAmt] / 100.0 + md[dMem], 0.0, 1.0);
            shownSpores.store ((float) std::clamp (lvl * (me + (sp ? 1.0 : 0.0)), 0.0, 1.0), std::memory_order_relaxed);
        }

        // --- 1er déc. 2026 (greffon Force) : chambres 2 et 3 partagées, calculées pour tout le bloc AVANT les voix (elles
        // lisent leur passé : la chambre 2 a un retard d'au moins un bloc ; la chambre 3 écoute la chambre 2)
        runSharedPre (q, n);

        // --- sources de la matrice et écran
        hub.setExtra (exOrbX, o[0]); hub.setExtra (exOrbY, o[1]); hub.setExtra (exO3X, o[4]); hub.setExtra (exO3Y, o[5]);
        if (! (haveLead && anyActive)) { haveLead = false; leadEn = {}; leadFe = 0.0; }
        for (int c = 0; c < 3; ++c)
        {
            if (sh.shareOn && c > 0) leadEn[(size_t) c] = shCh[(size_t) c - 1].env;
            hub.setExtra (exEn1 + c, std::clamp (leadEn[(size_t) c] * 2.0, 0.0, 1.0));
            shownEn[(size_t) c].store ((float) leadEn[(size_t) c], std::memory_order_relaxed);
            shownMs[(size_t) c].store ((float) leadMs[(size_t) c], std::memory_order_relaxed);
        }
        hub.setExtra (exGen, std::clamp ((double) leadGen / std::max (1.0, (double) q[genLen] - 1.0), 0.0, 1.0) * 2.0 - 1.0);
        shownGen.store (leadGen, std::memory_order_relaxed);
        for (int k = 0; k < 6; ++k) shownOrb[(size_t) k].store ((float) o[(size_t) k], std::memory_order_relaxed);
        shownFm.store ((float) std::clamp ((q[fm12] + q[fm23] + q[fm31]) / 100.0 + md[dFm12] + md[dFm23] + md[dFm31], 0.0, 3.0), std::memory_order_relaxed);
        sounding.store (anyActive, std::memory_order_relaxed);
    }

    void postProcess (float* L, float* R, int n, const float* p) noexcept override
    {
        using namespace myc;
        const auto& md = sh.mod;
        runSharedPost (L, R, n, p); // 1er déc. 2026 : chambres 2 et 3 partagées (greffon Force)
        // --- mémoire : le son des voix (ou de la piste précédente) laisse sa trace (sauf Récolte)
        const int trace = std::clamp ((int) p[memTrace], 0, 2);
        if (trace > 0 && p[memHold] < 0.5f && sh.memSize > 0)
        {
            const bool fromNb = trace == 2;
            const float* sl = fromNb ? sh.nbL : L;
            const float* sr_ = fromNb ? sh.nbR : R;
            const bool ok = fromNb ? (sl != nullptr && sr_ != nullptr) : SynthBase::isActive();
            if (ok)
            {
                const int m = fromNb ? std::min (n, 32) : n;
                float mpk = 0.0f;
                for (int i = 0; i < m; ++i)
                {
                    const auto v = 0.5f * (sl[i] + sr_[i]);
                    mem[(size_t) sh.memW] = v;
                    mpk = std::max (mpk, std::abs (v));
                    if (++sh.memW >= sh.memSize) sh.memW = 0;
                }
                if (mpk > 1.0e-4f) sh.memAny = true; // une mémoire qui n'a reçu que du silence reste « vide »
                memLvl += ((double) mpk - memLvl) * std::min (1.0, (double) m / (sr * std::max (0.05, p[memLen] * 0.001)));
            }
        }
        // 29 nov. 2026 (Mycélium 2) : le réseau partagé et ses événements au tempo, avant la sortie (la distorsion et
        // les filtres le travaillent avec les voix)
        runNetwork (L, R, n, p);
        const auto odType_ = std::clamp ((int) p[odType], 0, 5), place = std::clamp ((int) p[odPlace], 0, 2);
        const auto odDriveV = std::clamp (p[odDrive] / 100.0 + md[dOdDrive], 0.0, 1.0);
        const auto odMixV = std::clamp (p[odMix] / 100.0 + md[dOdMix], 0.0, 1.0);
        const bool distOn = odMixV > 0.002;
        const auto route = std::clamp ((int) p[ofRoute], 0, 4);
        const auto phMixV = std::clamp (p[phMix] / 100.0 + md[dPhMix], 0.0, 1.0);
        const bool phOn = phMixV > 0.002;

        if (distOn && place == 0) dist.process (L, R, n, odType_, odDriveV, odMixV);
        if (route > 0)
        {
            const auto bal = std::clamp (p[ofBal] / 100.0 + md[dOfBal], 0.0, 1.0);
            const auto ga = std::cos (bal * kPi * 0.5), gb = std::sin (bal * kPi * 0.5);
            const auto* A = p + faBase;
            const auto* B = p + fbBase;
            const auto eS = 1.0 - std::exp (-1.0 / (0.0007 * sr)); // enveloppe Filtre de la dernière note jouée, lissée
            const auto key = ((double) keyNote - 60.0) / 12.0;
            const int ta = std::clamp ((int) A[fType], 0, 7), tb = std::clamp ((int) B[fType], 0, 7);
            for (int i0 = 0; i0 < n; i0 += 16)
            {
                const int len = std::min (16, n - i0);
                // enveloppe des filtres (à chaque note) et suiveur d'amplitude, puis coupures
                for (int k = 0; k < len; ++k)
                {
                    fenv += (leadFe - fenv) * eS;
                    const auto a = std::max (std::abs (L[i0 + k]), std::abs (R[i0 + k]));
                    follow += (a - follow) * (a > follow ? 0.01 : 0.0004);
                }
                const auto fo = std::clamp (follow * 3.0, 0.0, 1.0);
                auto cutOf = [&] (const float* F, double m) {
                    return std::clamp ((double) F[fCut] * fastExp2 (F[fEnv] / 100.0 * 6.0 * fenv + F[fKey] / 100.0 * key + F[fFollow] / 100.0 * 6.0 * fo + std::clamp (m, -1.0, 1.0) * 5.0), 20.0, 0.45 * sr);
                };
                const auto cA = cutOf (A, md[dFaCut]);
                const auto cB = route == 4 ? cA : cutOf (B, md[dFbCut]);
                const auto rA = std::clamp (A[fRes] / 100.0 + md[dFaRes], 0.0, 1.0), rB = route == 4 ? rA : std::clamp (B[fRes] / 100.0 + md[dFbRes], 0.0, 1.0);
                const auto dA = std::clamp (A[fDrive] / 100.0 + md[dFaDrive], 0.0, 1.0), dB = std::clamp (B[fDrive] / 100.0 + md[dFbDrive], 0.0, 1.0);
                for (int k = 0; k < len; ++k)
                {
                    const auto i = i0 + k;
                    double l = L[i], r = R[i];
                    switch (route)
                    {
                        case 1: // série : A puis B (distorsion « entre » au milieu)
                        {
                            l = fA.process (0, l, ta, cA, rA, dA); r = fA.process (1, r, ta, cA, rA, dA);
                            if (distOn && place == 1) { float lf = (float) l, rf = (float) r; dist.process (&lf, &rf, 1, odType_, odDriveV, odMixV); l = lf; r = rf; }
                            l = fB.process (0, l, tb, cB, rB, dB); r = fB.process (1, r, tb, cB, rB, dB);
                            break;
                        }
                        case 3: // stéréo : A à gauche, B à droite
                        {
                            l = fA.process (0, l, ta, cA, rA, dA); r = fB.process (1, r, tb, cB, rB, dB);
                            if (distOn && place == 1) { float lf = (float) l, rf = (float) r; dist.process (&lf, &rf, 1, odType_, odDriveV, odMixV); l = lf; r = rf; }
                            break;
                        }
                        default: // parallèle (balance), morph (même coupure, le type glisse de A vers B)
                        {
                            auto al = fA.process (0, l, ta, cA, rA, dA), ar = fA.process (1, r, ta, cA, rA, dA);
                            if (distOn && place == 1) { float lf = (float) al, rf = (float) ar; dist.process (&lf, &rf, 1, odType_, odDriveV, odMixV); al = lf; ar = rf; }
                            const auto bl = fB.process (0, l, tb, cB, rB, dB), br = fB.process (1, r, tb, cB, rB, dB);
                            l = al * ga + bl * gb; r = ar * ga + br * gb;
                            break;
                        }
                    }
                    L[i] = (float) l; R[i] = (float) r;
                }
            }
        }
        else if (distOn && place == 1) dist.process (L, R, n, odType_, odDriveV, odMixV);
        if (distOn && place == 2) dist.process (L, R, n, odType_, odDriveV, odMixV);
        if (phOn) phaser.process (L, R, n, sr, 8, p[phFreq], p[phRate], std::clamp (p[phDepth] / 100.0, 0.0, 1.0), std::clamp (p[phFb] / 100.0, -0.95, 0.95), phMixV);
        else if (phWas) phaser.reset();
        phWas = phOn;
        const auto width = std::clamp (p[stWidth] / 100.0, 0.0, 2.0);
        if (std::abs (width - 1.0) > 0.005) stereo.process (L, R, n, sr, width, 0.0);
        // 29 nov. 2026 (Mycélium 2) : réverbération de sortie, puis mordant (avant le volume)
        runReverb (L, R, n, p);
        {
            const auto pu = std::clamp (p[netIx().punch] / 100.0, 0.0, 1.0);
            if (pu > 0.001) runPunch (L, R, n, pu); else { pFast = pSlow = 0.0; pG = 1.0; }
        }
        const auto dn = std::clamp (p[netIx().dense] / 100.0, 0.0, 1.0);
        if (dn > 0.001) runDense (L, R, n, dn); else { dEnv = 0.0; dPeak = 0.0; }
        // volume (après la sortie : la distorsion et les filtres ne dépendent pas du volume), fondu sur le bloc
        {
            const auto target = dbToGain (std::clamp (p[level] + (float) (md[dVol] * 24.0), -80.0f, 24.0f));
            const auto step = (target - volG) / std::max (1, n);
            for (int i = 0; i < n; ++i) { volG += step; L[i] = (float) (L[i] * volG); R[i] = (float) (R[i] * volG); }
            volG = target;
        }
        // 29 nov. 2026 (Mycélium 2) : écrêtage doux de la densité, après le volume
        if (dn > 0.001) runDenseClip (L, R, n, dn);
        // limiteur de sécurité (−1 dBFS), puis aucune valeur invalide
        const auto relC = std::exp (-1.0 / (0.08 * sr));
        float pk = 0.0f;
        for (int i = 0; i < n; ++i)
        {
            if (! std::isfinite (L[i])) L[i] = 0.0f;
            if (! std::isfinite (R[i])) R[i] = 0.0f;
            const auto a = std::max (std::abs (L[i]), std::abs (R[i]));
            const auto want = a > 0.89f ? 0.89 / a : 1.0;
            limG = want < limG ? want : limG + (1.0 - limG) * (1.0 - relC);
            L[i] = (float) (L[i] * limG); R[i] = (float) (R[i] * limG);
            pk = std::max (pk, std::max (std::abs (L[i]), std::abs (R[i])));
        }
        // queue des effets de sortie
        // 29 nov. 2026 (Mycélium 2) : le réseau et la réverbération de sortie ont leur queue ; un écho du réseau peut
        // laisser un silence plus long que 0,3 s entre deux répétitions (attendre un tour et demi de la ligne)
        const bool fxOn = phOn || (distOn && odType_ == 5) || route > 0 || net.was || rvWas;
        if (SynthBase::isActive()) { tailOn = fxOn; quietOut = 0; }
        else if (tailOn)
        {
            quietOut = pk < 1.0e-5f && net.peak < 1.0e-5 ? quietOut + n : 0;
            const auto quietMax = 0.3 * sr + (net.was ? 1.5 * std::max (net.dCur[0], net.dCur[1]) : 0.0);
            if (quietOut > (int) quietMax || ! fxOn) { tailOn = false; quietOut = 0; }
        }
        blockPpq += n / sr * std::clamp (bpm, 20.0, 400.0) / 60.0;
    }

    /** 1er déc. 2026 (greffon Force) : décide si les chambres 2 et 3 sont partagées pour ce bloc, puis les calcule sur
        tout le bloc. Partagées quand elles font écho : ni l'une ni l'autre ne suit la note jouée, pas de FM sauvage, et
        la chambre 2 a au moins un bloc de retard. */
    void runSharedPre (const float* q, int n) noexcept
    {
        using namespace myc;
        const auto& md = sh.mod;
        const auto& S1 = leadCs[1];
        const auto& S2 = leadCs[2];
        bool lv2 = S2.level > 0.0005 || std::abs (S2.fb) > 1.0e-9;
        bool lv1 = lv2 || S1.level > 0.0005 || std::abs (S1.fb) > 1.0e-9;
        bool delayOk = S1.target >= (double) (Shared::kShare + 4);
        if (! haveLeadCs)
        {
            // avant la première note : d'après les réglages (les chambres sont vides, elles lisent du silence ; ainsi le
            // début de la première note entre dans les chambres partagées)
            const auto* C2 = q + chBase + numChFields;
            const auto* C3 = q + chBase + 2 * numChFields;
            lv2 = C3[cLevel] > 0.05f || C3[cFb] > 0.0f;
            lv1 = lv2 || C2[cLevel] > 0.05f || C2[cFb] > 0.0f;
            const auto t2 = (int) C2[cMode] == 2 ? croc::divQuarters ((int) C2[cDiv]) / (std::clamp (bpm, 20.0, 400.0) / 60.0) : C2[cTime] * 0.001;
            delayOk = t2 * sr >= (double) (Shared::kShare + 4);
        }
        const bool wild = q[fmMode] >= 0.5f;
        const bool fmOk = ! wild || (q[fm12] / 100.0 + md[dFm12] <= 0.0005 && q[fm23] / 100.0 + md[dFm23] <= 0.0005 && q[fm31] / 100.0 + md[dFm31] <= 0.0005);
        const bool modesOk = (int) q[chBase + numChFields + cMode] != 1 && (int) q[chBase + 2 * numChFields + cMode] != 1;
        const bool share = shareAllowed && lv1 && fmOk && modesOk && n <= Shared::kShare && delayOk
                           && (! shWas || shCh[0].d >= (double) (Shared::kShare + 4) || ! haveLeadCs);
        if (share && ! shWas)
        {
            for (int c = 0; c < 2; ++c) { shCh[(size_t) c].restart(); shCh[(size_t) c].d = leadCs[(size_t) c + 1].target; shCh[(size_t) c].env = 0.0; }
            shBrake = 1.0; shHoldL = shHoldR = 0.0;
        }
        shWas = share;
        sh.shareOn = share;
        if (! share) { shTail = false; return; }
        sh.shInvN = 1.0 / std::max (1, sh.nPrev);
        shLive = { lv1, lv2 };
        shSet = { S1, S2 };
        // garde-fou des chambres partagées (comme dans la voix)
        {
            const auto hot = std::max (shCh[0].env, shCh[1].env), mf = std::max (std::abs (S1.fb), std::abs (S2.fb));
            const auto so = std::clamp (q[netIx().selfosc] / 100.0, 0.0, 1.0);
            const auto fWarm = 0.35 + (std::min (1.0, 0.995 / std::max (1.0e-3, mf)) - 0.35) * so;
            const auto fHot = 0.35 + (std::min (1.0, 0.95 / std::max (1.0e-3, mf)) - 0.35) * so;
            const auto dtS = n / sr;
            if (hot > 0.97) shBrake = std::max (fHot, shBrake * std::exp (-dtS / 0.025));
            else if (hot > 0.75) shBrake = std::max (fWarm, shBrake * std::exp (-dtS / 0.25));
            else shBrake += (1.0 - shBrake) * (1.0 - std::exp (-dtS / (0.8 + 1.2 * so)));
            if (shBrake < 0.999) for (auto& S : shSet) S.fb *= shBrake;
        }
        const auto dGlide = 1.0 - std::exp (-1.0 / (0.004 * sr));
        auto& K1 = shCh[0];
        auto& K2 = shCh[1];
        for (int k = 0; k < n; ++k)
        {
            K1.d += (shSet[0].target - K1.d) * dGlide;
            K2.d += (shSet[1].target - K2.d) * dGlide;
            // la chambre 2 n'est écrite qu'après les voix : sa tête d'écriture n'a pas encore avancé dans ce bloc
            const auto raw1 = lv1 ? K1.line.read (K1.d - (double) k) : 0.0;
            const auto y1 = lv1 ? chamberLoop (K1, shSet[0], raw1, sr) : 0.0;
            const auto raw2 = lv2 ? K2.line.read (K2.d) : 0.0;
            const auto y2 = lv2 ? chamberLoop (K2, shSet[1], raw2, sr) : 0.0;
            if (lv2 || ! shSet[1].freeze) K2.line.write (shSet[1].freeze ? raw2 : fastTanh (K2.dc.process (y1)));
            sh.shY1[(size_t) k] = (float) y1; sh.shY2[(size_t) k] = (float) y2; shRaw1[(size_t) k] = (float) raw1;
            K1.env = std::abs (y1) > K1.env ? std::abs (y1) : K1.env * 0.9995;
            K2.env = std::abs (y2) > K2.env ? std::abs (y2) : K2.env * 0.9995;
            shGl[(size_t) k] = shGr[(size_t) k] = 0.0f; shCnt[(size_t) k] = 0;
        }
    }

    /** Après les voix : la chambre 2 partagée reçoit la somme de leurs chambres 1, puis les chambres partagées sonnent au
        gain moyen des voix (qui jouent, ou le dernier, éteint avec la Queue quand plus rien ne joue). */
    void runSharedPost (float* L, float* R, int n, const float* p) noexcept
    {
        using namespace myc;
        if (! sh.shareOn) return;
        const auto tailS = std::clamp ((double) p[tailMs], 20.0, 60000.0) * 0.001 * sr;
        const auto tailCoef = std::exp (std::log (1.0e-4) / std::max (1.0, tailS));
        auto& K1 = shCh[0];
        double pk = 0.0;
        for (int k = 0; k < n; ++k)
        {
            if (shLive[0] || ! shSet[0].freeze)
                K1.line.write (shSet[0].freeze ? (double) shRaw1[(size_t) k] : fastTanh (K1.dc.process (k < sh.lenCur ? (double) sh.busCur[(size_t) k] : 0.0)));
            if (shCnt[(size_t) k] > 0) { shHoldL = shGl[(size_t) k] / shCnt[(size_t) k]; shHoldR = shGr[(size_t) k] / shCnt[(size_t) k]; }
            else { shHoldL *= tailCoef; shHoldR *= tailCoef; }
            double oL = 0.0, oR = 0.0;
            for (int c = 0; c < 2; ++c)
            {
                const auto& S = shSet[(size_t) c];
                if (S.level <= 0.0005) continue;
                auto& K = shCh[(size_t) c];
                const auto o = (double) (c == 0 ? sh.shY1[(size_t) k] : sh.shY2[(size_t) k]) * S.outG;
                K.oh.write (o);
                if (std::abs (S.offset) > 0.001)
                {
                    const auto del = K.oh.read (std::abs (S.offset) * 0.02 * sr + 3.0);
                    oL += S.offset < 0.0 ? del : o; oR += S.offset > 0.0 ? del : o;
                }
                else { oL += o; oR += o; }
            }
            const auto l = oL * shHoldL, r = oR * shHoldR;
            L[k] += (float) l; R[k] += (float) r;
            pk = std::max (pk, std::abs (l) + std::abs (r));
        }
        // plus rien ne joue et les chambres partagées se sont tues : elles repartent à vide pour la note suivante
        const bool voicesOn = SynthBase::isActive();
        shTail = ! voicesOn && (std::max (shHoldL, shHoldR) > 1.0e-4 && (pk > 1.0e-6 || std::max (shCh[0].env, shCh[1].env) > 1.0e-5));
        if (! voicesOn && ! shTail && std::max (shHoldL, shHoldR) > 0.0)
        {
            for (auto& c : shCh) { c.restart(); c.env = 0.0; }
            shHoldL = shHoldR = 0.0;
        }
    }

    /** 29 nov. 2026 (Mycélium 2) : le réseau partagé, les événements au tempo (porte, gel, bégaiement, glitch). */
    void runNetwork (float* L, float* R, int n, const float* p) noexcept
    {
        using namespace myc;
        const auto& X = netIx();
        auto& N = net;
        const bool on = p[X.on] > 0.5f;
        const auto gm = std::clamp ((int) p[X.gmode], 0, 3);
        const auto frzP = std::clamp (p[X.gfreeze] / 100.0, 0.0, 1.0), stutP = std::clamp (p[X.gstut] / 100.0, 0.0, 1.0);
        const auto glP = on ? std::clamp (p[X.glitch] / 100.0, 0.0, 1.0) : 0.0;
        sh.netLen = 0;
        if (! on && gm == 0 && stutP <= 0.0)
        {
            if (N.was) { N.clear(); N.was = false; }
            shownNet[1].store (-1.0f, std::memory_order_relaxed);
            return;
        }
        if (! N.was) { N.clear(); N.was = true; }
        const auto qps = std::clamp (bpm, 20.0, 400.0) / 60.0;
        const auto seed = (std::uint64_t) std::clamp ((int) p[X.seed], 1, 999);
        // temps des deux lignes (gauche, droite), lissés : changer de tempo ou de division glisse sans craquer
        static constexpr double ratios[7] { 1.0, 0.75, 2.0 / 3.0, 0.5, 4.0 / 3.0, 1.5, 0.618 };
        const auto tSec = std::clamp (p[X.sync] > 0.5f ? croc::divQuarters ((int) p[X.div]) / qps : (double) p[X.time] * 0.001, 0.001, 4.0);
        const auto rat = ratios[std::clamp ((int) p[X.ratio], 0, 6)];
        const double dT[2] { std::max (4.0, tSec * sr), std::max (4.0, std::min (4.0, tSec * rat) * sr) };
        for (int c = 0; c < 2; ++c) if (N.dCur[c] < 0.0) N.dCur[c] = dT[c];
        const auto dGl = 1.0 - std::exp (-1.0 / (0.06 * sr));
        const auto fb = std::clamp (p[X.fb] / 100.0, 0.0, 1.3);
        const auto cross = std::clamp (p[X.cross] / 100.0, 0.0, 1.0) * 0.5;
        const auto color = std::clamp (p[X.color] / 100.0, -1.0, 1.0);
        const auto lpC = color < 0.0 ? 1.0 - std::exp (-kTwoPi * std::min (0.45 * sr, 20000.0 * fastExp2 (color * 7.0)) / sr) : 1.0;
        const auto hpC = color > 0.0 ? 1.0 - std::exp (-kTwoPi * 20.0 * fastExp2 (color * 7.5) / sr) : 0.0;
        const auto drv = std::clamp (p[X.drive] / 100.0, 0.0, 1.0);
        const auto dg = 1.0 + 15.0 * drv * drv, outComp = std::sqrt (dg);
        const auto shift = std::clamp ((double) p[X.shift], -12.0, 12.0);
        const bool shiftOn = on && std::abs (shift) > 0.01;
        const auto psW = 0.04 * sr, psRate = fastExp2 (shift / 12.0);
        const auto wob = std::clamp (p[X.wob] / 100.0, 0.0, 1.0) * 0.0035 * sr;
        const auto send = std::clamp (p[X.send] / 100.0, 0.0, 1.0);
        const auto lvl = std::clamp (p[X.level] / 100.0, 0.0, 1.5);
        const auto breath = std::clamp (p[X.breath] / 100.0, 0.0, 1.0);
        const auto depth = std::clamp (p[X.gdepth] / 100.0, 0.0, 1.0);
        const auto target = on ? std::clamp ((int) p[X.gtarget], 0, 3) : 3; // sans réseau, la porte coupe tout le son
        const auto gK = 1.0 - std::exp (-1.0 / (std::clamp ((double) p[X.gglide], 1.0, 60.0) * 0.001 * sr));
        const auto stepQ = croc::divQuarters ((int) p[X.gdiv]);
        static constexpr int cycBars[5] { 1, 2, 4, 8, 0 };
        const auto cb = cycBars[std::clamp ((int) p[X.gcycle], 0, 4)];
        const auto cycSteps = cb > 0 ? std::max (1, (int) std::lround (4.0 * cb / stepQ)) : 0;
        static constexpr double sliceQ[5] { 0.25, 0.125, 0.0625, 1.0 / 6.0, 1.0 / 12.0 };
        const auto sliceS = std::max (32, (int) (sliceQ[std::clamp ((int) p[X.gstdiv], 0, 4)] / qps * sr));
        const auto envA = 1.0 - std::exp (-1.0 / (0.005 * sr)), envR = 1.0 - std::exp (-1.0 / (0.25 * sr));
        const auto govDn = std::exp (-1.0 / (0.05 * sr)), govUp = 1.0 - std::exp (-1.0 / (0.45 * sr));
        const auto govFloor = fb > 0.97 ? 0.97 / fb : 1.0;
        // plus aucune touche tenue : le réseau garde sa réinjection la moitié de la Queue, puis s'éteint (−80 dB) dans
        // l'autre moitié, même réinjecté au-delà de 100 % ou gelé — il s'arrête avec les notes, aucun son sans fin
        const auto tailS = std::clamp ((double) p[tailMs], 50.0, 30000.0) * 0.001 * sr;
        const auto idleCoef = std::exp (std::log (1.0e-4) / std::max (1.0, 0.5 * tailS + 0.2 * sr));
        bool idle = true;
        for (const auto& v : voices) if (v.isHeld()) { idle = false; break; }
        double pk = 0.0, oPk = 0.0;
        auto& m0 = N.l[0];
        for (int i = 0; i < n; ++i)
        {
            // --- pas du tempo : porte, gel, bégaiement, glitch (tirés de la graine : le motif revient à chaque cycle)
            const auto ppq = blockPpq + (double) i / sr * qps;
            const auto st = (std::int64_t) std::floor (ppq / stepQ + 1.0e-9);
            if (st != N.step)
            {
                N.step = st;
                N.stepT = 0;
                N.stepLen = std::max (16, (int) (stepQ / qps * sr));
                const auto key = cycSteps > 0 ? ((st % cycSteps) + cycSteps) % cycSteps : st;
                auto h = [&] (std::uint64_t salt) { return croc::hash01 ((std::uint64_t) (key + 1000003) * 2654435761u + seed * 7919u + salt); };
                const bool stepOn = gateStepOn (p, st, cycSteps, seed);
                N.gateT = gm == 0 ? 1.0 : (stepOn ? 1.0 : 1.0 - depth);
                N.frozen = on && frzP > 0.0 && h (17) < frzP;
                const bool wasStut = N.stut;
                N.stut = stutP > 0.0 && h (19) < stutP && sliceS * 2 <= N.stepLen + 8;
                if (N.stut && N.stepLen + 2 * sliceS >= N.st[0].size()) N.stut = false;
                if (N.stut) N.stW0 = N.st[0].w;
                (void) wasStut;
                N.stLen = sliceS;
                N.glitch = -1;
                if (glP > 0.0 && h (23) < glP)
                {
                    auto g = (int) (h (29) * 4.0);
                    const auto room = (double) (m0.size() - 64);
                    if ((g == 0 && dT[0] + 2.0 * N.stepLen > room) || (g == 1 && dT[0] + N.stepLen > room) || (g == 2 && dT[0] + 0.5 * N.stepLen > room)) g = 3;
                    N.glitch = g;
                    N.crushHold = 4 + (int) (h (31) * 20.0);
                }
                N.pagePos = (int) (((st % 16) + 16) % 16);
            }
            const auto t = N.stepT++;
            N.gate += (N.gateT - N.gate) * gK;
            const auto inL = (double) L[i], inR = (double) R[i];
            double oL = 0.0, oR = 0.0;
            if (on)
            {
                // régulateur qui respire : au-delà de 100 %, la boucle s'entretient jusqu'au plafond, qui enfle et se
                // retient sur deux mesures (Respiration), puis repart
                const auto bph = ppq / 8.0;
                const auto ceil = 0.55 * (1.0 - 0.8 * breath * (0.5 + 0.5 * fastSin2Pi (bph - std::floor (bph))))
                                * (1.0 + 0.25 * breath * croc::smoothNoise (ppq * 0.75, seed * 131u + 7u));
                if (N.env > ceil) N.gov = std::max (govFloor, N.gov * govDn);
                else N.gov += (1.0 - N.gov) * govUp;
                if (idle) { if (++N.idleN > (int) (0.5 * tailS)) N.idleG *= idleCoef; }
                else { N.idleN = 0; N.idleG = 1.0; }
                auto fbEff = fb * N.gov * N.idleG;
                auto sendV = send;
                if (target == 0 || target == 3) fbEff *= target == 0 ? N.gate : 1.0;
                if (target == 2) sendV *= N.gate;
                if (N.frozen) { fbEff = N.idleG; sendV = 0.0; }
                // lecture : flottement, glitch (en fondu de 3 ms à l'entrée et à la sortie du pas)
                N.wobPh += (0.23 + 0.11 * breath) / sr; N.wobPh -= std::floor (N.wobPh);
                const auto wm = wob > 0.0 ? wob * (0.6 * fastSin2Pi (N.wobPh) + 0.4 * croc::smoothNoise (ppq * 1.3, seed * 17u + 3u)) : 0.0;
                const auto fade = std::max (1.0, 0.003 * sr);
                const auto glW = N.glitch >= 0 ? std::clamp (std::min ((double) t, (double) (N.stepLen - t)) / fade, 0.0, 1.0) : 0.0;
                N.gl += (glW - N.gl) * 0.2;
                double y[2];
                for (int c = 0; c < 2; ++c)
                {
                    N.dCur[c] += (dT[c] - N.dCur[c]) * dGl;
                    const auto d = N.dCur[c] + (c == 0 ? wm : -wm);
                    auto r = N.l[c].read (d);
                    if (N.gl > 1.0e-4 && N.glitch >= 0)
                    {
                        double gd = d;
                        if (N.glitch == 0) gd = d + 2.0 * t;                      // à l'envers
                        else if (N.glitch == 1) gd = d + (double) (N.stepLen - t);  // double vitesse (octave au-dessus)
                        else if (N.glitch == 2) gd = d + 0.5 * t;                 // demi-vitesse (octave en dessous)
                        auto g = N.glitch == 3 ? r : N.l[c].read (gd);
                        if (N.glitch == 3)                                        // broyé : bits et échantillonnage réduits
                        {
                            if (c == 0) { N.crushN += 1.0; }
                            if (N.crushN >= N.crushHold) { N.crushH[0] = std::round (N.l[0].read (d) * 24.0) / 24.0; N.crushH[1] = std::round (N.l[1].read (d) * 24.0) / 24.0; N.crushN = 0.0; }
                            g = N.crushH[c];
                        }
                        r += (g - r) * N.gl;
                    }
                    y[c] = r;
                }
                // croisement, couleur, morsure
                const double xl = y[0] * (1.0 - cross) + y[1] * cross, xr = y[1] * (1.0 - cross) + y[0] * cross;
                double z[2] { xl, xr };
                for (int c = 0; c < 2; ++c)
                {
                    auto v = z[c];
                    if (! N.frozen)
                    {
                        if (lpC < 1.0) { N.lp[c] += (v - N.lp[c]) * lpC; v = N.lp[c]; }
                        if (hpC > 0.0) { N.hp[c] += (v - N.hp[c]) * hpC; v -= N.hp[c]; }
                        v = fastTanh (v * dg) / dg;
                    }
                    z[c] = v;
                }
                // transposition dans la boucle (deux têtes en fondu, fenêtre de 40 ms)
                if (shiftOn && ! N.frozen)
                {
                    N.psPh += (1.0 - psRate) / psW; N.psPh -= std::floor (N.psPh);
                    const auto p2 = N.psPh + 0.5 - std::floor (N.psPh + 0.5);
                    const auto w1 = 0.5 - 0.5 * fastSin2Pi (N.psPh + 0.25), w2 = 1.0 - w1;
                    for (int c = 0; c < 2; ++c)
                    {
                        N.ps[c].write (z[c]);
                        z[c] = N.ps[c].read (N.psPh * psW + 3.0) * w1 + N.ps[c].read (p2 * psW + 3.0) * w2;
                    }
                }
                const auto a = std::max (std::abs (z[0]), std::abs (z[1])) * dg;
                N.env += (a - N.env) * (a > N.env ? envA : envR);
                // écriture (anti-continu, écrêtage doux de sécurité)
                const double in[2] { inL * sendV, inR * sendV };
                for (int c = 0; c < 2; ++c)
                {
                    auto wv = in[c] + fbEff * z[c];
                    const auto yv = wv - N.dcx[c] + 0.9995 * N.dcy[c];
                    N.dcx[c] = wv; N.dcy[c] = yv;
                    wv = N.frozen ? yv : 1.6 * fastTanh (yv * 0.625);
                    N.l[c].write (wv);
                    pk = std::max (pk, std::abs (wv));
                }
                auto ret = lvl * outComp;
                if (target == 1) ret *= N.gate;
                oL = z[0] * ret; oR = z[1] * ret;
                if (i < kBus) sh.netPrev[(size_t) i] = (float) (0.5 * (oL + oR));
            }
            const auto dryG = target == 3 ? N.gate : 1.0;
            auto l = inL * dryG + oL * (target == 3 ? N.gate : 1.0), r = inR * dryG + oR * (target == 3 ? N.gate : 1.0);
            // bégaiement : le premier morceau du pas est enregistré, puis rejoué jusqu'à la fin du pas
            N.st[0].write (l); N.st[1].write (r);
            const bool stutPlay = N.stut && t >= N.stLen;
            N.stMix += ((stutPlay ? 1.0 : 0.0) - N.stMix) * 0.08;
            if (N.stMix > 1.0e-4)
            {
                const auto ph = (t - N.stLen) % N.stLen;
                const auto idx = N.stW0 + std::max (0, ph);
                const auto fw = std::min (64.0, N.stLen * 0.25);
                const auto wgt = std::clamp (std::min ((double) ph, (double) (N.stLen - ph)) / fw, 0.0, 1.0);
                const auto sl = (double) N.st[0].b[(size_t) (idx & N.st[0].mask)] * wgt, sr_ = (double) N.st[1].b[(size_t) (idx & N.st[1].mask)] * wgt;
                l += (sl - l) * N.stMix; r += (sr_ - r) * N.stMix;
            }
            L[i] = (float) l; R[i] = (float) r;
            oPk = std::max (oPk, std::max (std::abs (oL), std::abs (oR)));
        }
        if (on) sh.netLen = std::min (n, kBus);
        N.peak = pk;
        N.outEnv = std::max (oPk, N.outEnv * 0.9);
        // écran : niveau du réseau, pas en cours (0-15), porte, vie du régulateur, gel / bégaiement / glitch, motif
        shownNet[0].store ((float) std::min (1.0, N.outEnv), std::memory_order_relaxed);
        shownNet[1].store (gm > 0 || frzP > 0.0 || stutP > 0.0 || glP > 0.0 ? (float) N.pagePos : -1.0f, std::memory_order_relaxed);
        shownNet[2].store ((float) N.gate, std::memory_order_relaxed);
        shownNet[3].store (on ? (float) (N.gov * N.idleG) : 0.0f, std::memory_order_relaxed);
        shownNet[4].store ((float) ((N.frozen ? 1 : 0) + (N.stut ? 2 : 0) + (N.glitch >= 0 ? 4 : 0)), std::memory_order_relaxed);
        {
            const auto page = N.step >= 0 ? N.step - (((N.step % 16) + 16) % 16) : (std::int64_t) 0;
            std::uint32_t mask = 0;
            for (int j = 0; j < 16; ++j) if (gateStepOn (p, page + j, cycSteps, seed)) mask |= 1u << j;
            shownNet[6].store ((float) mask, std::memory_order_relaxed);
        }
        shownNet[7].store ((float) (dT[0] / sr * 1000.0), std::memory_order_relaxed);
    }

    /** 29 nov. 2026 (Mycélium 2) : réverbération de sortie (huit lignes de l'effet « Nave »), effacement sous le son. */
    void runReverb (float* L, float* R, int n, const float* p) noexcept
    {
        const auto& X = myc::netIx();
        const auto mix = std::clamp (p[X.rvmix] / 100.0, 0.0, 1.0);
        if (mix < 0.0005)
        {
            if (rvWas) { verb.reset(); rvWas = false; rvEnv = 0.0; }
            shownNet[5].store (0.0f, std::memory_order_relaxed);
            return;
        }
        rvWas = true;
        const auto qps = std::clamp (bpm, 20.0, 400.0) / 60.0;
        static constexpr double preMs[4] { 0.0, 10.0, 20.0, 40.0 };
        static constexpr double preQ[4] { 1.0 / 16.0, 0.125, 0.25, 0.5 };
        const auto pi = std::clamp ((int) p[X.rvpre], 0, 7);
        const auto pre = std::min (580.0, pi < 4 ? preMs[pi] : preQ[pi - 4] / qps * 1000.0);
        verb.set (vx.size, p[X.rvsize]); verb.set (vx.decay, p[X.rvdecay]); verb.set (vx.pre, (float) pre);
        verb.set (vx.bright, p[X.rvbright]); verb.set (vx.low, p[X.rvlow]); verb.set (vx.high, p[X.rvhigh]);
        verb.set (vx.width, p[X.rvwidth]); verb.set (vx.mix, 100.0f); verb.set (vx.freeze, p[X.rvfreeze] > 0.5f ? 1.0f : 0.0f);
        verb.set (vx.distance, 62.0f); verb.set (vx.diffusion, 82.0f); verb.set (vx.character, 45.0f);
        const auto m = std::min (n, (int) vb[0].size());
        std::copy (L, L + m, vb[0].begin()); std::copy (R, R + m, vb[1].begin());
        verb.process (vb[0].data(), vb[1].data(), m, bpm);
        const auto duck = std::clamp (p[X.rvduck] / 100.0, 0.0, 1.0) * 7.0;
        const auto aK = 1.0 - std::exp (-1.0 / (0.004 * sr)), rK = 1.0 - std::exp (-1.0 / (0.28 * sr));
        double pk = 0.0;
        for (int i = 0; i < m; ++i)
        {
            const auto a = std::max (std::abs (L[i]), std::abs (R[i]));
            rvEnv += ((double) a - rvEnv) * (a > rvEnv ? aK : rK);
            const auto g = mix * 1.35 / (1.0 + duck * rvEnv);
            const auto wl = (double) vb[0][(size_t) i] - 0.5 * L[i], wr = (double) vb[1][(size_t) i] - 0.5 * R[i];
            L[i] = (float) (L[i] + wl * g); R[i] = (float) (R[i] + wr * g);
            pk = std::max (pk, std::max (std::abs (wl), std::abs (wr)) * g);
        }
        rvPeak = pk;
        shownNet[5].store ((float) std::min (1.0, pk * 2.0), std::memory_order_relaxed);
    }

    /** 29 nov. 2026 (Mycélium 2) : Mordant (les attaques ressortent) — avant le volume. */
    void runPunch (float* L, float* R, int n, double amt) noexcept
    {
        const auto qA = 1.0 - std::exp (-1.0 / (0.0003 * sr)), qR = 1.0 - std::exp (-1.0 / (0.025 * sr));
        const auto sA = 1.0 - std::exp (-1.0 / (0.012 * sr)), sR = 1.0 - std::exp (-1.0 / (0.15 * sr));
        for (int i = 0; i < n; ++i)
        {
            const auto a = (double) std::max (std::abs (L[i]), std::abs (R[i]));
            pFast += (a - pFast) * (a > pFast ? qA : qR);
            pSlow += (a - pSlow) * (a > pSlow ? sA : sR);
            const auto r = pFast / (pSlow + 1.0e-6);
            const auto g = 1.0 + amt * 2.6 * std::clamp (r - 1.0, 0.0, 1.2);
            pG += (g - pG) * 0.25;
            L[i] = (float) (L[i] * pG); R[i] = (float) (R[i] * pG);
        }
    }

    /** 29 nov. 2026 (Mycélium 2) : Densité — un compresseur rapide qui garde le niveau des crêtes du son (suivi lent
        de sa crête) et fait remonter tout ce qui est en dessous : le corps du son monte, les fins de notes tiennent ;
        la compensation s'efface loin sous le seuil (les queues ne remontent pas). Avant le Volume, et relatif au son
        lui-même : le Volume garde tout son effet. L'écrêtage doux sous −1 dB vient après le Volume (runDenseClip). */
    void runDense (float* L, float* R, int n, double d) noexcept
    {
        const auto drop = 20.0 * d, ex = 1.0 - 1.0 / (1.0 + 4.0 * d);
        const auto M = drop * ex;
        const auto aK = 1.0 - std::exp (-1.0 / (0.002 * sr)), rK = 1.0 - std::exp (-1.0 / (0.07 * sr));
        const auto pA = 1.0 - std::exp (-1.0 / (0.005 * sr)), pR = 1.0 - std::exp (-1.0 / (2.0 * sr));
        for (int i = 0; i < n; ++i)
        {
            const auto a = (double) std::max (std::abs (L[i]), std::abs (R[i]));
            dEnv += (a - dEnv) * (a > dEnv ? aK : rK);
            dPeak += (a - dPeak) * (a > dPeak ? pA : pR);
            const auto e = 6.0206 * std::log2 ((dEnv + 1.0e-9) / (dPeak + 1.0e-9)); // sous la crête suivie, en dB (≤ 0)
            const auto T = -drop;
            const auto gdb = e > T ? M - (e - T) * ex : M * std::clamp ((e - (T - 48.0)) / 24.0, 0.0, 1.0);
            const auto g = fastExp2 (gdb / 6.0206);
            L[i] = (float) (L[i] * g); R[i] = (float) (R[i] * g);
        }
    }
    /** Écrêtage doux de la Densité (après le Volume) : les crêtes s'arrondissent sous −1 dB. */
    void runDenseClip (float* L, float* R, int n, double d) noexcept
    {
        const auto clipW = std::min (1.0, d * 2.0);
        auto sc = [] (double x) { constexpr double k = 0.6, c = 0.88; const auto a = std::abs (x); if (a <= k) return x; const auto y = k + (c - k) * std::tanh ((a - k) / (c - k)); return x < 0.0 ? -y : y; };
        for (int i = 0; i < n; ++i)
        {
            double l = L[i], r = R[i];
            l += (sc (l) - l) * clipW; r += (sc (r) - r) * clipW;
            L[i] = (float) l; R[i] = (float) r;
        }
    }

private:
    myc::Shared sh;
    std::vector<float> mem;
    myc::Orb orb;
    myc::OutDist dist;
    myc::OutFilter fA, fB;
    croc::Phaser phaser;
    croc::Stereo stereo;
    std::array<double, myc::numChambers> leadEn {}, leadMs {};
    int leadGen = 0, noteCount = 0, keyNote = 60, quietOut = 0;
    double fenv = 0.0, leadFe = 0.0, follow = 0.0, limG = 1.0, volG = 1.0, blockPpq = 0.0, memLvl = 0.0, noteSec = 0.0;
    const SampleBuffer* normFor = nullptr;
    struct LaneState { double acc = 0.0, value = 0.0; };
    std::array<LaneState, myc::numLanes> lanes {};
    std::array<double, myc::numLfos> lfoAcc {}, chaosX {}, chaosCur {}, chaosPrev {};
    std::array<std::int64_t, myc::numLfos> chaosLast {};
    std::array<croc::Noise, myc::numLfos> lfoNoise {};
    std::array<std::atomic<int>, myc::numLanes> shownStep {};
    std::array<std::atomic<float>, myc::numLanes> shownLane {};
    std::atomic<float> shownIntric { 0.0f }, shownMem { 0.0f }, shownSpores { 0.0f };
    // 29 nov. 2026 (Mycélium 2) : réseau partagé, réverbération de sortie, mordant, densité
    myc::Net net;
    gd2::MappedFx verb { std::make_unique<grv::effects::Reverb>() };
    struct VerbIx { int size = 0, decay = 0, pre = 0, bright = 0, low = 0, high = 0, width = 0, mix = 0, freeze = 0, distance = 0, diffusion = 0, character = 0; } vx;
    std::array<std::vector<float>, 2> vb;
    bool rvWas = false;
    double rvEnv = 0.0, rvPeak = 0.0, pFast = 0.0, pSlow = 0.0, pG = 1.0, dEnv = 0.0, dPeak = 0.0;
    std::array<std::atomic<float>, 8> shownNet {};

    /** Les formes des LFO du mouvement (celles de Croc Glacé). */
    double lfoValue (int shape, double cyc, int steps, int k) noexcept
    {
        const auto f = cyc - std::floor (cyc);
        const auto i0 = (std::int64_t) std::floor (cyc);
        double y;
        switch (shape)
        {
            case 1: y = 1.0 - 4.0 * std::abs (f - 0.5); break;
            case 2: y = 1.0 - 2.0 * f; break;
            case 3: y = 2.0 * f - 1.0; break;
            case 4: y = f < 0.5 ? 1.0 : -1.0; break;
            case 5: y = 2.0 * croc::hash01 ((std::uint64_t) i0 * 7u + (std::uint64_t) k * 1013u) - 1.0; break;
            case 6: y = croc::smoothNoise (cyc, (std::uint64_t) k * 1013u + 1u); break;
            case 7: case 8:
            {
                auto& x = chaosX[(size_t) k];
                if (chaosLast[(size_t) k] != i0)
                {
                    chaosPrev[(size_t) k] = chaosCur[(size_t) k];
                    x = 3.99 * x * (1.0 - x);
                    if (x < 1.0e-6 || x > 1.0 - 1.0e-6) x = 0.2 + 0.6 * croc::hash01 ((std::uint64_t) i0 + 77u * (std::uint64_t) (k + 1));
                    chaosCur[(size_t) k] = 2.0 * x - 1.0;
                    chaosLast[(size_t) k] = i0;
                }
                if (shape == 7) { y = chaosCur[(size_t) k]; break; }
                const auto sm = 0.5 - 0.5 * fastSin2Pi (f * 0.5 + 0.25);
                y = chaosPrev[(size_t) k] + (chaosCur[(size_t) k] - chaosPrev[(size_t) k]) * sm;
                break;
            }
            case 9: y = lfoNoise[(size_t) k].next (0.0); break;
            case 10: y = std::clamp (lfoNoise[(size_t) k].next (0.5) * 2.2, -1.0, 1.0); break;
            default: y = fastSin2Pi (cyc); break;
        }
        if (steps >= 2) y = std::round ((y + 1.0) * 0.5 * (steps - 1)) / (steps - 1) * 2.0 - 1.0;
        return y;
    }
    bool haveLead = false, transport = false, tailOn = false, phWas = false, clearWas = false;
    // 1er déc. 2026 (greffon Force) : chambres 2 et 3 partagées
#if defined (GRV_MPC)
    bool shareAllowed = true;
#else
    bool shareAllowed = false;
#endif
    std::array<myc::Chamber, 2> shCh;                       // chambres 2 et 3 partagées
    std::array<myc::ChSet, myc::numChambers> leadCs {};      // réglages de la dernière note jouée
    std::array<myc::ChSet, 2> shSet {};                      // réglages du bloc (réinjection freinée)
    std::array<bool, 2> shLive { false, false };
    std::array<float, myc::Shared::kShare> shRaw1 {}, shGl {}, shGr {};
    std::array<int, myc::Shared::kShare> shCnt {};
    double shBrake = 1.0, shHoldL = 0.0, shHoldR = 0.0;
    bool haveLeadCs = false, shWas = false, shTail = false;
    std::array<std::atomic<float>, 6> shownOrb {};
    std::array<std::atomic<float>, 3> shownEn {}, shownMs {};
    std::array<std::atomic<float>, 4> shownW {};
    std::array<std::atomic<float>, 16> shownG {};
    std::atomic<int> shownGen { 0 };
    std::atomic<float> shownFm { 0.0f };
    std::atomic<bool> shownMorphOn { false }, sounding { false };
};

} // namespace grv::instruments
