/*
    Groovebox — OFAD — AGPL-3.0-or-later

    « Fièvre Rouge » (6 déc. 2026, pour la 1.7) — principe des synthés « analogiques virtuels » allemands de la fin
    des années 90 à deux filtres et saturation entre les filtres (architecture et fonctions seulement : ni nom, ni
    logo, ni dessin de façade, ni contenu de mémoire morte ; les 64 ondes sont calculées par GOLEM).

    Voix (12 notes, unisson jumeau ou à 4 voix par note) :
      - deux oscillateurs à « forme » continue : au centre la scie ; vers la droite l'impulsion (50 %), dont la
        largeur se règle ensuite jusqu'à presque 0 ; vers la gauche une des 64 ondes spectrales (1 sinus,
        2 triangle, puis 62 ondes additives calculées : creuses, formants, orgues, cloches, peignes, cuivres…) ;
      - oscillateur 2 : demi-tons, désaccord, synchro sur l'oscillateur 1, FM linéaire par l'oscillateur 1
        (triangle positif, triangle, onde de l'oscillateur 1, bruit) ;
      - sous-oscillateur (carré ou triangle, une octave sous l'oscillateur 1), bruit à couleur réglable ;
      - « volume » : à gauche du centre le niveau du mélange ; à droite la quantité de saturation ;
      - deux filtres 2 pôles (passe-bas, passe-haut, passe-bande, réjection), coupure 2 en décalage, balance,
        quatre montages : SER 4 (2 + 2 pôles en série), SER 6 (filtre 1 à 4 pôles + filtre 2), PAR 4 (en
        parallèle), SPLIT (entrées séparées : osc. 1 + sous-osc. → filtre 1, osc. 2 + bruit → filtre 2) ;
      - la SATURATION est toujours juste après le filtre 1 : légère, douce, moyenne, dure (analogiques),
        numérique (écrêtage, jusqu'à 24 dB), façonneur (sinus qui replie le signal) ;
      - 2 enveloppes ADSTR (le « temps » fait descendre ou monter le maintien), 3 LFO (poly ou mono, un cycle
        par note, synchro au tempo), vélocité vers la forme, la FM et les filtres ;
      - effets : chorus / flanger (retour bipolaire), délai stéréo au tempo.
    Calcul : tout à la fréquence de travail (comme la machine d'origine, au son numérique assumé).
*/

#pragma once

#include "../synth/SynthBase.h"
#include "../synth/Wavetable.h"
#include "FactoryBanks.h"

namespace grv::instruments
{

using namespace grv::engine;
using namespace grv::synth;

namespace fievre
{
    enum Slot
    {
        voices = 0, unison, uniDetune, uniPan, glide, tune, level, velAmp,
        o1Shape, o1Wave, o1Pw, o1Semi,
        o2Shape, o2Wave, o2Pw, o2Semi, o2Detune, o2Sync, fmMode, fmAmt,
        oscBal, sub, subWave, noise, noiseCol, vol,
        routing, f1Mode, f2Mode, cutoff, cut2, reso1, reso2, env1, env2, pol1, pol2, key1, key2, fBal, satCurve,
        fA, fD, fS, fT, fR, aA, aD, aS, aT, aR,
        l1Shape, l1Rate, l1Sync, l1Poly, l1Env, l1Osc, l1Pw, l1Reso,
        l2Shape, l2Rate, l2Sync, l2Poly, l2Env, l2Shp, l2Cut, l2Pan,
        l3Shape, l3Rate, l3Sync, l3Dest, l3Amt,
        velShape, velFm, velEnv,
        chMix, chRate, chDepth, chDelay, chFb,
        dlSend, dlTime, dlFb, dlTone,
        numSlots
    };

    inline const std::vector<std::string>& lfoShapes() { static const std::vector<std::string> v { "Sinus", "Triangle", "Scie descendante", "Carré", "Échantillonné", "Échantillonné glissé" }; return v; }
    inline const std::vector<std::string>& filterModes() { static const std::vector<std::string> v { "Passe-bas", "Passe-haut", "Passe-bande", "Réjection" }; return v; }
    inline const std::vector<std::string>& curves() { static const std::vector<std::string> v { "Arrêt", "Légère", "Douce", "Moyenne", "Dure", "Numérique", "Façonneur" }; return v; }
    inline const std::vector<std::string>& delayTimes() { static const std::vector<std::string> v { "1/32", "1/16", "1/16 pointée", "1/8 triolet", "1/8", "1/8 pointée", "1/4", "1/4 pointée", "1/2" }; return v; }
    inline double delayBeats (int i) { static constexpr double b[9] { 0.125, 0.25, 0.375, 1.0 / 3.0, 0.5, 0.75, 1.0, 1.5, 2.0 }; return b[std::clamp (i, 0, 8)]; }

    /** Les 64 ondes : 1 sinus, 2 triangle, puis 62 ondes additives calculées (familles de timbres des ondes
        « spectrales » de ces machines, recréées par GOLEM : aucune donnée d'origine). */
    inline const WaveBank& waves()
    {
        static const WaveBank bank = []
        {
            WaveBank b;
            using C = std::complex<double>;
            const auto sine = [] (double a) { return C (0.0, -a); }; // harmonique en sinus
            b.addWave ([&] (int h) { return h == 1 ? sine (1.0) : C(); });                                                  // 1 sinus
            b.addWave ([&] (int h) { return (h & 1) ? sine (((h / 2) & 1 ? -1.0 : 1.0) / (double) (h * h)) : C(); });      // 2 triangle
            // 3-10 : carrés adoucis puis brillants (harmoniques impaires, pente variable)
            for (int k = 0; k < 8; ++k)
            {
                const double slope = 2.2 - 0.18 * k;
                b.addWave ([=] (int h) { return (h & 1) ? sine (1.0 / std::pow ((double) h, slope)) : C(); });
            }
            // 11-22 : formants (une bosse d'harmoniques centrée sur l'harmonique 2 à 13, sur une base de scie)
            for (int k = 0; k < 12; ++k)
            {
                const double centre = 2.0 + k, width = 1.2 + 0.15 * k;
                b.addWave ([=] (int h) { const double g = std::exp (-0.5 * std::pow ((h - centre) / width, 2.0)); return sine ((0.25 / h + g) / (1.0 + 0.02 * h)); });
            }
            // 23-32 : orgues (tirettes 1, 2, 3, 4, 6, 8 dans des dosages différents)
            static constexpr double organs[10][6] {
                { 1, .8, .0, .6, .0, .3 }, { 1, .0, .7, .0, .5, .0 }, { .6, 1, .0, .5, .0, .4 }, { 1, .5, .5, .5, .5, .5 }, { .3, .0, 1, .0, .0, .6 },
                { 1, 1, .0, .0, .0, .0 }, { 1, .0, .0, 1, .0, .0 }, { .5, .7, .9, .7, .5, .3 }, { 1, .3, .6, .2, .4, .1 }, { .2, .4, .0, 1, .0, .8 } };
            static constexpr int stops[6] { 1, 2, 3, 4, 6, 8 };
            for (const auto& o : organs)
                b.addWave ([&o] (int h) { double a = 0.0; for (int s = 0; s < 6; ++s) if (h == stops[s]) a = o[s]; return C (0.0, -a); });
            // 33-40 : cloches et verre (peu d'harmoniques, élevées et écartées)
            static constexpr int bells[8][4] { { 1, 4, 9, 15 }, { 1, 3, 7, 11 }, { 2, 5, 9, 14 }, { 1, 6, 11, 17 }, { 1, 5, 8, 13 }, { 3, 7, 10, 19 }, { 1, 2, 9, 21 }, { 4, 6, 11, 23 } };
            for (const auto& bl : bells)
                b.addWave ([&bl] (int h) { double a = 0.0; for (int s = 0; s < 4; ++s) if (h == bl[s]) a = 1.0 / (1.0 + 0.35 * s); return C (0.0, -a); });
            // 41-48 : scies creuses (une harmonique sur n retirée) et peignes
            for (int k = 0; k < 8; ++k)
            {
                const int n = 2 + k;
                b.addWave ([=] (int h) { return (h % n == 0) ? C() : sine (1.0 / h); });
            }
            // 49-56 : spectres d'impulsions étroites (largeurs 1/3 à 1/16), riches et nasillards
            for (int k = 0; k < 8; ++k)
            {
                const double w = 1.0 / (3.0 + 1.8 * k);
                b.addWave ([=] (int h) { return sine (std::sin (kPi * h * w) / (kPi * h) * 2.0); });
            }
            // 57-60 : synchro figée (spectre d'une scie synchronisée à 2, 3, 4,5 et 6 fois la fréquence)
            for (int k = 0; k < 4; ++k)
            {
                const double ratio = 2.0 + 1.3 * k;
                b.addWaveTime ([=] (double x) { const double ph = std::fmod (x * ratio, 1.0); return C ((2.0 * ph - 1.0) * (1.0 - 0.6 * x), 0.0); });
            }
            // 61-64 : cuivre, voix « a », bourdon numérique (toutes harmoniques égales), clavecin
            b.addWave ([&] (int h) { return sine (std::pow ((double) h, -0.8) * std::exp (-0.08 * h)); });
            b.addWave ([&] (int h) { const double f1 = std::exp (-0.5 * std::pow ((h - 3.5) / 1.4, 2.0)), f2 = 0.6 * std::exp (-0.5 * std::pow ((h - 9.0) / 1.8, 2.0)); return sine (f1 + f2 + 0.05 / h); });
            b.addWave ([&] (int h) { return h <= 24 ? sine (0.35) : C(); });
            b.addWave ([&] (int h) { return sine ((h & 1 ? 1.0 : 0.55) / std::pow ((double) h, 0.9) * (1.0 + 0.5 * std::sin (h * 0.7))); });
            return b;
        }();
        return bank;
    }

    inline const ModuleDesc& desc()
    {
        static const ModuleDesc d = []
        {
            const std::vector<std::string> onOff { "Non", "Oui" };
            ModuleDesc m;
            m.type = "fievre";
            m.name = "Fièvre Rouge";
            m.family = "Polys";
            m.principle = "Analogique virtuel à 2 oscillateurs à 64 ondes, 2 filtres en 4 montages et saturation entre les filtres";
            m.params = {
                I ("voices", "Voix", "", 1, 12, 8),
                C ("unison", "Unisson", { "Arrêt", "Jumeau", "4 voix" }),
                P ("unidetune", "Désaccord unisson", "ct", 0, 60, 12),
                P ("unipan", "Écart stéréo", "%", 0, 100, 60),
                P ("glide", "Portamento", "ms", 0, 2000, 0, 0.4f),
                P ("tune", "Accord", "dt", -24, 24, 0),
                P ("level", "Volume", "dB", -24, 6, -16),
                P ("velamp", "Vél. ampli", "%", 0, 100, 30),

                P ("o1shape", "Forme 1", "%", -100, 100, 0),
                I ("o1wave", "Onde 1", "", 1, 64, 3),
                P ("o1pw", "Largeur 1", "%", 0, 100, 0),
                I ("o1semi", "Demi-tons 1", "dt", -48, 48, 0),
                P ("o2shape", "Forme 2", "%", -100, 100, 0),
                I ("o2wave", "Onde 2", "", 1, 64, 3),
                P ("o2pw", "Largeur 2", "%", 0, 100, 0),
                I ("o2semi", "Demi-tons 2", "dt", -48, 48, 0),
                P ("o2detune", "Désaccord 2", "ct", 0, 100, 8),
                C ("o2sync", "Synchro 2 sur 1", onOff),
                C ("fmmode", "Mode FM", { "Triangle positif", "Triangle", "Onde de l'osc. 1", "Bruit" }),
                P ("fmamt", "FM", "%", 0, 100, 0),

                P ("oscbal", "Balance osc. 1 / 2", "%", 0, 100, 50),
                P ("sub", "Sous-oscillateur", "%", 0, 100, 0),
                C ("subwave", "Onde du sous-osc.", { "Carré", "Triangle" }),
                P ("noise", "Bruit", "%", 0, 100, 0),
                P ("noisecol", "Couleur du bruit", "%", -100, 100, 0),
                P ("vol", "Volume / saturation", "%", 0, 100, 50),

                C ("routing", "Montage des filtres", { "SER 4", "SER 6", "PAR 4", "SPLIT" }),
                C ("f1mode", "Mode filtre 1", filterModes()),
                C ("f2mode", "Mode filtre 2", filterModes()),
                P ("cutoff", "Coupure", "Hz", 20, 18000, 1600, 0.3f),
                P ("cut2", "Coupure 2 (décalage)", "%", -100, 100, 0),
                P ("reso1", "Résonance 1", "%", 0, 100, 25),
                P ("reso2", "Résonance 2", "%", 0, 100, 0),
                P ("env1", "Env. filtre 1", "%", 0, 100, 40),
                P ("env2", "Env. filtre 2", "%", 0, 100, 0),
                C ("pol1", "Polarité env. 1", { "Positive", "Négative" }),
                C ("pol2", "Polarité env. 2", { "Positive", "Négative" }),
                P ("key1", "Suivi clavier 1", "%", -100, 100, 0),
                P ("key2", "Suivi clavier 2", "%", -100, 100, 0),
                P ("fbal", "Balance des filtres", "%", 0, 100, 50),
                C ("satcurve", "Saturation", curves()),

                P ("fa", "Attaque", "ms", 0.5f, 10000, 3, 0.3f),
                P ("fd", "Déclin", "ms", 5, 10000, 600, 0.3f),
                P ("fs", "Maintien", "%", 0, 100, 30),
                P ("ft", "Temps (chute ↔ montée)", "%", -100, 100, 0),
                P ("fr", "Relâchement", "ms", 5, 10000, 500, 0.3f),
                P ("aa", "Attaque", "ms", 0.5f, 10000, 2, 0.3f),
                P ("ad", "Déclin", "ms", 5, 10000, 900, 0.3f),
                P ("as", "Maintien", "%", 0, 100, 85),
                P ("at", "Temps (chute ↔ montée)", "%", -100, 100, 0),
                P ("ar", "Relâchement", "ms", 5, 10000, 450, 0.3f),

                C ("l1shape", "Forme", lfoShapes(), 1),
                P ("l1rate", "Vitesse", "Hz", 0.02f, 40, 3, 0.35f),
                C ("l1sync", "Synchro", lfoSyncChoices()),
                C ("l1poly", "Par voix", { "Poly", "Mono" }),
                C ("l1env", "Un cycle par note", onOff),
                P ("l1osc", "→ hauteurs", "%", 0, 100, 0),
                P ("l1pw", "→ largeurs", "%", 0, 100, 0),
                P ("l1reso", "→ résonances", "%", 0, 100, 0),
                C ("l2shape", "Forme", lfoShapes()),
                P ("l2rate", "Vitesse", "Hz", 0.02f, 40, 0.5f, 0.35f),
                C ("l2sync", "Synchro", lfoSyncChoices()),
                C ("l2poly", "Par voix", { "Poly", "Mono" }),
                C ("l2env", "Un cycle par note", onOff),
                P ("l2shp", "→ formes", "%", 0, 100, 0),
                P ("l2cut", "→ coupures", "%", 0, 100, 0),
                P ("l2pan", "→ panoramique", "%", 0, 100, 0),
                C ("l3shape", "Forme", lfoShapes()),
                P ("l3rate", "Vitesse", "Hz", 0.02f, 40, 5, 0.35f),
                C ("l3sync", "Synchro", lfoSyncChoices()),
                C ("l3dest", "Destination", { "Hauteur osc. 1", "Hauteur osc. 2", "Largeurs", "Volume", "FM", "Coupure 2" }),
                P ("l3amt", "Quantité", "%", 0, 100, 0),

                P ("velshape", "Vél. → formes", "%", -100, 100, 0),
                P ("velfm", "Vél. → FM", "%", 0, 100, 0),
                P ("velenv", "Vél. → env. filtres", "%", 0, 100, 30),

                P ("chmix", "Chorus", "%", 0, 100, 0),
                P ("chrate", "Vitesse", "Hz", 0.03f, 10, 0.6f, 0.4f),
                P ("chdepth", "Profondeur", "%", 0, 100, 40),
                P ("chdelay", "Retard", "ms", 1, 40, 8, 0.5f),
                P ("chfb", "Retour", "%", -90, 90, 0),
                P ("dlsend", "Délai", "%", 0, 100, 0),
                C ("dltime", "Temps", delayTimes(), 5),
                P ("dlfb", "Retour", "%", 0, 95, 35),
                P ("dltone", "Couleur", "Hz", 800, 16000, 5000, 0.4f),
            };
            m.sections = {
                { "global", "Global", "global", { "voices", "unison", "unidetune", "unipan", "glide", "tune", "level", "velamp" }, "global" },
                { "osc1", "Oscillateur 1", "osc", { "o1shape", "o1wave", "o1pw", "o1semi" }, "osc" },
                { "osc2", "Oscillateur 2", "osc", { "o2shape", "o2wave", "o2pw", "o2semi", "o2detune", "o2sync", "fmmode", "fmamt" }, "osc" },
                { "mix", "Mélangeur", "mix", { "oscbal", "sub", "subwave", "noise", "noisecol", "vol" }, "osc" },
                { "filter", "Filtres et saturation", "filter", { "routing", "cutoff", "cut2", "reso1", "reso2", "env1", "env2", "key1", "key2", "fbal", "satcurve", "f1mode", "f2mode", "pol1", "pol2" }, "filter" },
                { "fenv", "Enveloppe filtre", "env", { "fa", "fd", "fs", "ft", "fr" }, "env" },
                { "aenv", "Enveloppe ampli", "env", { "aa", "ad", "as", "at", "ar" }, "amp" },
                { "lfo1", "LFO 1", "lfo", { "l1shape", "l1rate", "l1sync", "l1poly", "l1env", "l1osc", "l1pw", "l1reso" }, "mod" },
                { "lfo2", "LFO 2", "lfo", { "l2shape", "l2rate", "l2sync", "l2poly", "l2env", "l2shp", "l2cut", "l2pan" }, "mod" },
                { "lfo3", "LFO 3", "lfo", { "l3shape", "l3rate", "l3sync", "l3dest", "l3amt" }, "mod" },
                { "vel", "Vélocité", "mod", { "velshape", "velfm", "velenv" }, "mod" },
                { "fx", "Chorus et délai", "fx", { "chmix", "chrate", "chdepth", "chdelay", "chfb", "dlsend", "dltime", "dlfb", "dltone" }, "fx" },
            };
            using V = std::vector<std::pair<std::string, float>>;
            const auto pr = [&m] (const char* name, const char* cat, V v) { m.presets.push_back ({ name, std::move (v), cat }); };
            pr ("Init", "Init", { { "level", -18.6f }, { "env1", 0 }, { "cutoff", 18000 }, { "reso1", 0 } });
            // leads trance et psy
            pr ("Lead fiévreux", "Leads", { { "level", -14.2f }, { "o1shape", 0 }, { "o2shape", 0 }, { "o2detune", 14 }, { "unison", 1 }, { "cutoff", 2400 }, { "reso1", 35 }, { "env1", 45 }, { "satcurve", 3 }, { "vol", 70 }, { "fd", 500 }, { "fs", 40 }, { "chmix", 20 }, { "dlsend", 25 } });
            pr ("Lead psy acide", "Psytrance", { { "level", -8.4f }, { "voices", 1 }, { "o1shape", 40 }, { "o1pw", 30 }, { "o2shape", 0 }, { "routing", 1 }, { "cutoff", 900 }, { "reso1", 70 }, { "env1", 70 }, { "fd", 280 }, { "fs", 10 }, { "satcurve", 4 }, { "vol", 75 }, { "glide", 60 }, { "dlsend", 30 }, { "dltime", 5 } });
            pr ("Hoover fiévreux", "Leads", { { "level", -13.8f }, { "voices", 1 }, { "o1shape", 100 }, { "o1pw", 55 }, { "o2shape", 0 }, { "o2detune", 40 }, { "unison", 2 }, { "unidetune", 35 }, { "l1osc", 8 }, { "l1rate", 5.5f }, { "glide", 120 }, { "cutoff", 3000 }, { "reso1", 15 }, { "env1", 20 }, { "satcurve", 2 }, { "vol", 68 }, { "chmix", 40 } });
            pr ("Spectral qui chante", "Leads", { { "level", -2.5f }, { "o1shape", -100 }, { "o1wave", 17 }, { "o2shape", -100 }, { "o2wave", 19 }, { "o2detune", 10 }, { "cutoff", 4000 }, { "env1", 25 }, { "l2shp", 30 }, { "l2rate", 0.3f }, { "dlsend", 30 } });
            // basses
            pr ("Basse fiévreuse", "Basses", { { "level", -10.0f }, { "o1shape", 0 }, { "o2shape", 60 }, { "o2semi", -12 }, { "sub", 60 }, { "routing", 1 }, { "cutoff", 400 }, { "reso1", 30 }, { "env1", 55 }, { "fd", 250 }, { "fs", 15 }, { "satcurve", 3 }, { "vol", 72 }, { "voices", 1 } });
            pr ("Basse psy roulante", "Psytrance", { { "level", -8.2f }, { "o1shape", 0 }, { "o2shape", 0 }, { "o2detune", 5 }, { "routing", 1 }, { "cutoff", 350 }, { "reso1", 20 }, { "env1", 60 }, { "fd", 150 }, { "fs", 0 }, { "ad", 180 }, { "as", 0 }, { "satcurve", 4 }, { "vol", 70 } });
            pr ("Basse FM numérique", "Basses", { { "level", -13.4f }, { "o1shape", -100 }, { "o1wave", 1 }, { "o2shape", -100 }, { "o2wave", 1 }, { "fmmode", 1 }, { "fmamt", 45 }, { "o2semi", 12 }, { "oscbal", 100 }, { "cutoff", 2500 }, { "env1", 30 }, { "fd", 300 }, { "fs", 20 }, { "velfm", 40 } });
            // nappes et accords
            pr ("Nappe en série", "Nappes", { { "level", -11.4f }, { "o1shape", -60 }, { "o1wave", 26 }, { "o2shape", 0 }, { "o2detune", 18 }, { "routing", 0 }, { "cutoff", 1200 }, { "reso1", 20 }, { "env1", 15 }, { "fa", 1200 }, { "fd", 2500 }, { "aa", 900 }, { "ar", 2500 }, { "chmix", 45 }, { "l2cut", 15 }, { "l2rate", 0.15f } });
            pr ("Accords SPLIT", "Claviers", { { "level", -20.1f }, { "routing", 3 }, { "f2mode", 1 }, { "cut2", 30 }, { "o1shape", 0 }, { "o2shape", 80 }, { "unipan", 90 }, { "unison", 1 }, { "cutoff", 1800 }, { "env1", 35 }, { "env2", 35 }, { "fd", 700 }, { "fs", 30 }, { "chmix", 25 } });
            pr ("Stab trance", "Stabs", { { "level", -21.8f }, { "o1shape", 0 }, { "o2shape", 0 }, { "o2detune", 22 }, { "unison", 2 }, { "unidetune", 25 }, { "cutoff", 900 }, { "reso1", 30 }, { "env1", 75 }, { "fd", 220 }, { "fs", 0 }, { "ad", 400 }, { "as", 0 }, { "satcurve", 3 }, { "vol", 66 }, { "dlsend", 35 } });
            pr ("Pluck saturé", "Plucks", { { "level", -8.0f }, { "o1shape", 50 }, { "o1pw", 40 }, { "cutoff", 700 }, { "reso1", 45 }, { "env1", 80 }, { "fd", 180 }, { "fs", 0 }, { "ad", 600 }, { "as", 0 }, { "satcurve", 5 }, { "vol", 62 }, { "dlsend", 30 } });
            pr ("Façonneur cloches", "Effets", { { "level", -9.4f }, { "o1shape", -100 }, { "o1wave", 36 }, { "satcurve", 6 }, { "vol", 80 }, { "cutoff", 5000 }, { "env1", 20 }, { "ad", 1500 }, { "as", 0 }, { "ar", 1500 }, { "dlsend", 40 } });
            pr ("Sirène synchro", "Effets", { { "level", -15.5f }, { "o2sync", 1 }, { "o2semi", 19 }, { "oscbal", 100 }, { "l1osc", 0 }, { "l3dest", 1 }, { "l3amt", 60 }, { "l3rate", 0.4f }, { "l3shape", 1 }, { "cutoff", 4000 }, { "satcurve", 4 }, { "vol", 70 } });
            HubSpec hub;
            hub.envs = 0; hub.lfos = 0; hub.slots = 0; hub.arp = true;
            addModHub (m, hub);
            addFactoryBank (m);
            orbi::addMelodicAll (m);
            return m;
        }();
        return d;
    }

    /** Saturation (après le filtre 1) : u déjà amplifié. */
    inline double saturate (double u, int curve) noexcept
    {
        switch (curve)
        {
            case 1: return u / (1.0 + 0.28 * std::abs (u));                       // légère
            case 2: return u / (1.0 + std::abs (u));                              // douce
            case 3: return fastTanh (u);                                          // moyenne
            case 4: return u / std::sqrt (std::sqrt (1.0 + u * u * u * u));       // dure (coude net)
            case 5: return std::clamp (u, -1.0, 1.0);                             // numérique : écrêtage
            case 6: return std::sin (u * 1.3);                                    // façonneur : replie
            default: return u;
        }
    }

    /** Enveloppe ADSTR : après le déclin, le maintien descend (temps < 0) ou monte (temps > 0). */
    class Adstr
    {
    public:
        void prepare (double s) noexcept { sr = s; }
        void reset() noexcept { stage = 0; value = 0.0; }
        void gate (bool on) noexcept { if (on) stage = 1; else if (stage != 0) stage = 4; }
        bool isActive() const noexcept { return stage != 0; }
        void set (double aMs, double dMs, double sus, double time, double rMs) noexcept
        {
            if (aMs != a) { a = aMs; aC = coef (a, 0.8); }
            if (dMs != d) { d = dMs; dC = coef (d, 0.01); }
            if (rMs != r) { r = rMs; rC = coef (r, 0.01); }
            s = std::clamp (sus, 0.0, 1.0);
            if (time != t)
            {
                t = time;
                const auto mag = std::abs (t);
                tC = mag < 0.02 ? 1.0 : coef (30000.0 * std::pow (1.0 - std::min (0.98, mag), 2.5) + 40.0, 0.01);
            }
        }
        double next() noexcept
        {
            switch (stage)
            {
                case 1: value = 1.3 + (value - 1.3) * aC; if (value >= 1.0) { value = 1.0; stage = 2; } break;
                case 2: value = s + (value - s) * dC; if (std::abs (value - s) < 1.0e-4) { value = s; stage = 3; } break;
                case 3: if (std::abs (t) >= 0.02) { const auto goal = t < 0.0 ? 0.0 : 1.0; value = goal + (value - goal) * tC; } break;
                case 4: value *= rC; if (value < 1.0e-5) { value = 0.0; stage = 0; } break;
                default: break;
            }
            return value;
        }
    private:
        double coef (double ms, double ratio) const noexcept { return std::exp (std::log (ratio) / std::max (1.0, ms * 0.001 * sr)); }
        double sr = 48000.0, value = 0.0, s = 0.7, a = -1, d = -1, r = -1, t = 99, aC = 0, dC = 0, rC = 0, tC = 1.0;
        int stage = 0;
    };

    /** LFO : forme, phase, valeur aléatoire tenue ou glissée ; « un cycle » s'arrête à la fin de la période. */
    struct Lfo
    {
        double phase = 0.0, held = 0.0, prevHeld = 0.0;
        bool done = false;
        std::uint32_t rng = 0x1F2Eu;
        void restart() noexcept { phase = 0.0; done = false; }
        double step (int shape, double hz, int n, double sr, bool oneShot) noexcept
        {
            if (! done)
            {
                phase += hz * n / sr;
                if (phase >= 1.0)
                {
                    if (oneShot) { phase = 1.0; done = true; }
                    else phase -= std::floor (phase);
                    rng = rng * 1664525u + 1013904223u;
                    prevHeld = held; held = (double) (rng >> 8) / 8388608.0 - 1.0;
                }
            }
            const auto ph = phase;
            double v;
            switch (shape)
            {
                case 1: v = 1.0 - 4.0 * std::abs (ph - 0.5); break;
                case 2: v = 1.0 - 2.0 * ph; break;
                case 3: v = ph < 0.5 ? 1.0 : -1.0; break;
                case 4: v = held; break;
                case 5: v = prevHeld + (held - prevHeld) * ph; break;
                default: v = fastSin2Pi (ph); break;
            }
            return oneShot ? 0.5 * (v + 1.0) : v; // un cycle : unipolaire, comme une enveloppe
        }
    };

    struct Shared { double bend = 0.0, l1 = 0.0, l2 = 0.0, l3 = 0.0, bpm = 120.0; };
}

class FievreVoice
{
public:
    void prepare (double s) { sr = s; fenv.prepare (s); aenv.prepare (s); reset(); }
    void reset() noexcept
    {
        saw1.reset(); pul1.reset(); saw2.reset(); pul2.reset(); subO.reset();
        for (auto* f : { &f1a, &f1b, &f2, &f2b }) f->reset();
        fenv.reset(); aenv.reset(); dcL.reset(); dcR.reset(); active = false; ph1 = ph2 = 0.0; noiseLp = 0.0;
    }
    void setSpread (int index, int count) noexcept { spread = count > 1 ? (2.0 * index / (count - 1) - 1.0) : 0.0; }
    void seed (std::uint32_t s) noexcept { rng = s; l1.rng = s ^ 0x55u; l2.rng = s ^ 0xAAu; rateVar = 1.0 + 0.03 * (((s >> 3) & 15) / 15.0 - 0.5); }

    void start (int note, float velocity, bool legato, int prevNote) noexcept
    {
        if (velocity >= 0.0f) vel = velocity;
        target = note; from = prevNote; legatoPending = legato; pending = true; active = true;
    }
    /** Relâchement ; une note pas encore jouée (départ en attente) est annulée, sinon le prochain rendu rouvrirait ses portes. */
    void release() noexcept
    {
        if (pending) { pending = false; if (! aenv.isActive()) active = false; }
        fenv.gate (false); aenv.gate (false);
    }
    bool isActive() const noexcept { return active; }

    void render (float* L, float* R, int n, const float* p, const fievre::Shared& sh) noexcept
    {
        using namespace fievre;
        const auto& wb = waves();
        if (pending)
        {
            pending = false;
            if (p[glide] > 0.5f && from >= 0) pitch.jump ((double) from); else pitch.jump ((double) target);
            pitch.to ((double) target);
            if (! legatoPending || ! aenv.isActive()) { fenv.gate (true); aenv.gate (true); l1.restart(); l2.restart(); }
        }
        fenv.set (p[fA], p[fD], p[fS] / 100.0, p[fT] / 100.0, p[fR]);
        aenv.set (p[aA], p[aD], p[aS] / 100.0, p[aT] / 100.0, p[aR]);

        // LFO 1 et 2 : par voix (vitesses un peu différentes) ou communs ; LFO 3 commun
        const auto lf1 = p[l1Poly] < 0.5f ? l1.step ((int) p[l1Shape], lfoSyncHz ((int) p[l1Sync], p[l1Rate], sh.bpm) * rateVar, n, sr, p[l1Env] > 0.5f) : sh.l1;
        const auto lf2 = p[l2Poly] < 0.5f ? l2.step ((int) p[l2Shape], lfoSyncHz ((int) p[l2Sync], p[l2Rate], sh.bpm) * rateVar, n, sr, p[l2Env] > 0.5f) : sh.l2;
        const auto lf3 = sh.l3 * p[l3Amt] / 100.0;
        const int d3 = (int) p[l3Dest];

        const auto glideCoef = p[glide] < 0.5f ? 0.0 : std::exp (-1.0 / (p[glide] * 0.001 * sr * 0.35));
        const auto detune = spread * p[uniDetune] / 100.0;
        const auto gain = dbToGain (p[level] + 10.0) * velocityGain (vel, p[velAmp] / 100.0) * (1.0 + (d3 == 3 ? 0.5 * lf3 : 0.0));
        const auto pitchMod = lf1 * p[l1Osc] / 100.0 * 2.0;                      // ±2 demi-tons au maximum
        const auto pwMod = lf1 * p[l1Pw] / 100.0 * 0.45 + (d3 == 2 ? lf3 * 0.45 : 0.0);
        const auto vShape = (vel - 0.6) * p[velShape] / 100.0;
        const auto shp1 = std::clamp (p[o1Shape] / 100.0 + lf2 * p[l2Shp] / 100.0 + vShape, -1.0, 1.0);
        const auto shp2 = std::clamp (p[o2Shape] / 100.0 + lf2 * p[l2Shp] / 100.0 + vShape, -1.0, 1.0);
        const auto pw1 = std::clamp (0.5 - 0.48 * p[o1Pw] / 100.0 + pwMod, 0.02, 0.98);
        const auto pw2 = std::clamp (0.5 - 0.48 * p[o2Pw] / 100.0 + pwMod, 0.02, 0.98);
        const int w1 = std::clamp ((int) p[o1Wave] - 1, 0, wb.size() - 1), w2 = std::clamp ((int) p[o2Wave] - 1, 0, wb.size() - 1);
        const bool sync = p[o2Sync] > 0.5f;
        const int fm = (int) p[fmMode];
        const auto fmA = std::clamp (p[fmAmt] / 100.0 + vel * p[velFm] / 100.0 * 0.5 + (d3 == 4 ? lf3 * 0.5 : 0.0), 0.0, 1.5);
        const auto bal = p[oscBal] / 100.0, subL = p[sub] / 100.0, noiseL = p[noise] / 100.0;
        const auto ncol = p[noiseCol] / 100.0;
        const auto nk = 1.0 - std::exp (-kTwoPi * std::clamp (2000.0 * fastExp2 (ncol * 3.0), 50.0, 0.45 * sr) / sr);
        const auto v = p[vol] / 100.0;
        const int curve = (int) p[satCurve];
        const auto preGain = v <= 0.5 ? 2.0 * v : 1.0;
        const auto satDb = (v > 0.5 && curve > 0) ? (v - 0.5) * 2.0 * (curve == 5 ? 24.0 : 12.0) : 0.0;
        const auto satG = dbToGain (satDb) * 1.6, satMk = 1.0 / std::sqrt (dbToGain (satDb));
        const int route = (int) p[routing], m1 = (int) p[f1Mode], m2 = (int) p[f2Mode];
        const auto velE = 1.0 + (p[velEnv] / 100.0) * (vel - 0.6);
        const auto e1 = p[env1] / 100.0 * (p[pol1] > 0.5f ? -1.0 : 1.0) * velE * 8.0;  // octaves
        const auto e2 = p[env2] / 100.0 * (p[pol2] > 0.5f ? -1.0 : 1.0) * velE * 8.0;
        const auto r1 = std::clamp (p[reso1] / 100.0 + lf1 * p[l1Reso] / 100.0 * 0.3, 0.0, 1.0) * 0.985;
        const auto r2 = std::clamp (p[reso2] / 100.0 + lf1 * p[l1Reso] / 100.0 * 0.3, 0.0, 1.0) * 0.985;
        const auto c2 = p[cut2] / 100.0 * 4.0 + (d3 == 5 ? lf3 * 3.0 : 0.0);         // octaves
        const auto cutLfo = lf2 * p[l2Cut] / 100.0 * 4.0;
        const auto fb = p[fBal] / 100.0;
        const auto pan = std::clamp (spread * p[uniPan] / 100.0 + lf2 * p[l2Pan] / 100.0, -1.0, 1.0);
        const auto panL = std::sqrt (0.5 * (1.0 - pan)) * 1.4142, panR = std::sqrt (0.5 * (1.0 + pan)) * 1.4142;
        const auto splitPan = route == 3 ? p[uniPan] / 100.0 * 0.6 : 0.0;

        const auto pick = [] (const StateFilter::Out& o, int mode) { switch (mode) { case 1: return o.high; case 2: return o.band; case 3: return o.low + o.high; default: return o.low; } };

        for (int i = 0; i < n; ++i)
        {
            const auto fe = fenv.next();
            const auto ae = aenv.next();
            const auto note = pitch.next (glideCoef) + p[tune] + detune + sh.bend + pitchMod;

            // oscillateur 1 : scie toujours calculée (bouclage = maître de la synchro)
            const auto n1 = note + std::round (p[o1Semi]) + (d3 == 0 ? lf3 * 12.0 : 0.0);
            const auto dt1 = std::clamp (noteHz (n1) / sr, 1.0e-7, 0.45);
            double wrap = -1.0;
            const auto s1 = saw1.next (Osc::saw, dt1, pw1, -1.0, &wrap);
            double o1;
            if (shp1 > 0.0) o1 = s1 + (pul1.next (Osc::pulse, dt1, pw1) - s1) * shp1;
            else if (shp1 < 0.0)
            {
                ph1 += dt1; if (ph1 >= 1.0) ph1 -= 1.0;
                o1 = s1 + ((double) wb.read (w1, WaveBank::mipFor (dt1), ph1) - s1) * (-shp1);
            }
            else o1 = s1;
            const auto tri1 = 1.0 - 4.0 * std::abs (saw1.getPhase() - 0.5);

            // bruit (couleur : passe-bas / passe-haut autour de 2 kHz)
            rng = rng * 1664525u + 1013904223u;
            const auto white = (double) (rng >> 8) / 8388608.0 - 1.0;
            noiseLp += (white - noiseLp) * nk;
            const auto nz = ncol >= 0.0 ? white - noiseLp * (1.0 - ncol) : noiseLp;

            // oscillateur 2 : FM linéaire par l'oscillateur 1, synchro
            double fmSig = 0.0;
            switch (fm) { case 0: fmSig = 0.5 * (tri1 + 1.0); break; case 1: fmSig = tri1; break; case 2: fmSig = o1; break; default: fmSig = white; break; }
            const auto n2 = note + std::round (p[o2Semi]) + p[o2Detune] / 100.0 * 0.5 + (d3 == 1 ? lf3 * 12.0 : 0.0);
            const auto dt2 = std::clamp (noteHz (n2) / sr * (1.0 + fmA * 3.0 * fmSig), 1.0e-7, 0.45);
            const auto syncAt = sync ? wrap : -1.0;
            const auto s2 = saw2.next (Osc::saw, dt2, pw2, syncAt);
            double o2;
            if (shp2 > 0.0) o2 = s2 + (pul2.next (Osc::pulse, dt2, pw2, syncAt) - s2) * shp2;
            else if (shp2 < 0.0)
            {
                ph2 += dt2; if (ph2 >= 1.0) ph2 -= 1.0;
                if (syncAt > 0.0) ph2 = (1.0 - syncAt) * dt2;
                o2 = s2 + ((double) wb.read (w2, WaveBank::mipFor (dt2), ph2) - s2) * (-shp2);
            }
            else o2 = s2;
            const auto so = subO.next (p[subWave] > 0.5f ? Osc::triangle : Osc::pulse, dt1 * 0.5, 0.5);

            // mélangeur
            const auto a = (o1 * (1.0 - bal) + so * subL) * preGain * 0.5;
            const auto b = (o2 * bal + nz * noiseL * 0.7) * preGain * 0.5;

            // filtres
            const auto kt = (note - 36.0) / 12.0;
            const auto oct1 = e1 * fe + p[key1] / 100.0 * kt + cutLfo;
            const auto oct2 = e2 * fe + p[key2] / 100.0 * kt + cutLfo + c2;
            const auto fc1 = std::clamp ((double) p[cutoff] * fastExp2 (oct1), 16.0, 0.45 * sr);
            const auto fc2 = std::clamp ((double) p[cutoff] * fastExp2 (oct2), 16.0, 0.45 * sr);
            double yl = 0.0, yr = 0.0;
            if (route <= 1)
            {
                // en série : filtre 1 (2 ou 4 pôles) → saturation → filtre 2 ; balance : filtre 1 seul ↔ les deux ↔ filtre 2 seul
                auto x = pick (f1a.process (a + b, fc1, r1, sr), m1);
                if (route == 1) x = pick (f1b.process (x, fc1, route == 1 ? r1 * 0.6 : r1, sr), m1);
                x = curve > 0 ? saturate (x * satG, curve) * satMk / 1.6 : x;
                const auto ser = pick (f2.process (x, fc2, r2, sr), m2);
                double y;
                if (fb <= 0.5) y = x + (ser - x) * (fb * 2.0);
                else { const auto only2 = pick (f2b.process (a + b, fc2, r2, sr), m2); y = ser + (only2 - ser) * ((fb - 0.5) * 2.0); }
                yl = yr = y;
            }
            else
            {
                // en parallèle (PAR 4 : même entrée ; SPLIT : entrées séparées), saturation après le filtre 1
                const auto in1 = route == 3 ? a * 1.4 : a + b, in2 = route == 3 ? b * 1.4 : a + b;
                auto x1 = pick (f1a.process (in1, fc1, r1, sr), m1);
                x1 = curve > 0 ? saturate (x1 * satG, curve) * satMk / 1.6 : x1;
                const auto x2 = pick (f2.process (in2, fc2, r2, sr), m2);
                const auto g1 = std::min (1.0, 2.0 * (1.0 - fb)), g2 = std::min (1.0, 2.0 * fb);
                yl = x1 * g1 * (1.0 + splitPan) + x2 * g2 * (1.0 - splitPan);
                yr = x1 * g1 * (1.0 - splitPan) + x2 * g2 * (1.0 + splitPan);
            }
            const auto amp = ae * gain;
            L[i] += (float) (dcL.process (yl) * amp * panL);
            R[i] += (float) (dcR.process (yr) * amp * panR);
        }
        if (! aenv.isActive()) active = false;
    }

private:
    double sr = 48000.0, spread = 0.0, ph1 = 0.0, ph2 = 0.0, noiseLp = 0.0, rateVar = 1.0;
    float vel = 1.0f;
    int target = 60, from = -1;
    bool pending = false, legatoPending = false, active = false;
    std::uint32_t rng = 0xF1E5u;
    Osc saw1, pul1, saw2, pul2, subO;
    StateFilter f1a, f1b, f2, f2b;
    fievre::Adstr fenv, aenv;
    fievre::Lfo l1, l2;
    Glide pitch;
    DcBlocker dcL, dcR;
};

class FievreRouge final : public Instrument
{
public:
    FievreRouge() { for (int i = 0; i < maxVoices; ++i) voices[(size_t) i].seed (0xF13Du * (std::uint32_t) (i + 7)); }

    const ModuleDesc& desc() const noexcept override { return fievre::desc(); }
    void prepare (double s, int) override
    {
        sr = s;
        for (auto& v : voices) v.prepare (s);
        pbRange = fievre::desc().indexOf ("pb_range");
        orbiHost.bind (fievre::desc());
        dlL.assign ((size_t) (s * 2.2) + 8, 0.0f); dlR.assign (dlL.size(), 0.0f);
        reset();
    }
    void reset() noexcept override
    {
        for (auto& v : voices) v.reset();
        alloc.clear(); orbiHost.reset(); qn = 0;
        chBuf.fill (0.0f); chW = 0; chPh = 0.0; chFbL = chFbR = 0.0;
        std::fill (dlL.begin(), dlL.end(), 0.0f); std::fill (dlR.begin(), dlR.end(), 0.0f); dlW = 0; dlLpL = dlLpR = 0.0; tail = 0;
    }

    /** Les notes sont mises en file et jouées au début du rendu suivant, une fois le mode d'unisson du son connu
        (sinon un son à l'unisson joué dès son chargement perdrait ses premières notes). */
    void noteOn (int note, float velocity) noexcept override { queue (note, velocity); }
    void noteOff (int note) noexcept override { queue (note, -1.0f); }

private:
    struct QEv { int note; float vel; };
    std::array<QEv, 128> q {};
    int qn = 0;
    void queue (int note, float vel) noexcept
    {
        if (qn == (int) q.size()) flushQueue();
        q[(size_t) qn++] = { note, vel };
    }
    void flushQueue() noexcept
    {
        for (int i = 0; i < qn; ++i) { if (q[(size_t) i].vel >= 0.0f) startNote (q[(size_t) i].note, q[(size_t) i].vel); else stopNote (q[(size_t) i].note); }
        qn = 0;
    }
    void startNote (int note, float velocity) noexcept
    {
        const auto prev = lastNote; lastNote = note;
        const auto g = alloc.noteOn (note, groups, [this] (int k) { return groupActive (k); });
        for (int i = 0; i < uniN; ++i)
        {
            auto& v = voices[(size_t) (g * uniN + i)];
            v.setSpread (i, uniN);
            v.start (note, velocity, false, prev);
        }
    }
    void stopNote (int note) noexcept
    {
        const auto g = alloc.noteOff (note);
        if (g >= 0) for (int i = 0; i < uniN; ++i) voices[(size_t) (g * uniN + i)].release();
    }
    void releaseAll() noexcept { for (auto& v : voices) v.release(); alloc.clear(); }

public:
    void allNotesOff() noexcept override { qn = 0; releaseAll(); }
    void setTempo (double b) noexcept override { bpm = b; }
    void setExpression (float b, float, float) noexcept override { bendT = b; }

    void render (float* L, float* R, int n, const float* p) noexcept override
    {
        if (! orbiHost.needed (p)) { renderBlock (L, R, n, p); return; }
        for (int o = 0; o < n; o += 64)
        {
            const int k = std::min (64, n - o);
            orbiHost.run (p, k, sr, bpm, [this] (int nt, float v) { noteOn (nt, v); }, [this] (int nt) { noteOff (nt); });
            renderBlock (L + o, R + o, k, p);
        }
    }
    void setPosition (double ppq, bool playing) noexcept override { orbiHost.setPosition (ppq, playing); }
    int status (float* out, int max) const noexcept override { return orbiHost.status (out, max); }
    bool isActive() const noexcept override { if (tail > 0 || qn > 0) return true; for (const auto& v : voices) if (v.isActive()) return true; return false; }

private:
    bool groupActive (int g) const noexcept { for (int i = 0; i < uniN; ++i) if (voices[(size_t) (g * uniN + i)].isActive()) return true; return false; }

    void renderBlock (float* L, float* R, int n, const float* p) noexcept
    {
        using namespace fievre;
        const int u = std::clamp ((int) p[unison], 0, 2);
        const int wantN = u == 0 ? 1 : (u == 1 ? 2 : 4);
        if (wantN != uniN) { releaseAll(); uniN = wantN; }
        groups = std::clamp ((int) p[fievre::voices], 1, std::min (12, maxVoices / uniN));
        flushQueue();
        bend += (bendT - bend) * std::min (1.0, (double) n / (0.004 * sr));

        Shared sh;
        sh.bpm = bpm;
        sh.bend = pbRange >= 0 ? bend * p[pbRange] : bend * 2.0;
        sh.l1 = gl1.step ((int) p[l1Shape], lfoSyncHz ((int) p[l1Sync], p[l1Rate], bpm), n, sr, false);
        sh.l2 = gl2.step ((int) p[l2Shape], lfoSyncHz ((int) p[l2Sync], p[l2Rate], bpm), n, sr, false);
        sh.l3 = gl3.step ((int) p[l3Shape], lfoSyncHz ((int) p[l3Sync], p[l3Rate], bpm), n, sr, false);

        bool any = false;
        for (int i = 0; i < maxVoices; ++i)
        {
            auto& v = voices[(size_t) i];
            if (! v.isActive()) continue;
            if (i >= groups * uniN) v.release();
            v.render (L, R, n, p, sh);
            any = true;
        }
        const bool fx = chorus (L, R, n, p) | delay (L, R, n, p);
        tail = (any || fx) ? (int) (sr * 2.5 / std::max (1, n)) + 2 : (tail > 0 ? tail - 1 : 0);
    }

    /** Chorus / flanger stéréo : deux lectures en opposition, retour bipolaire (négatif : flanger plus doux). */
    bool chorus (float* L, float* R, int n, const float* p) noexcept
    {
        using namespace fievre;
        const auto mix = p[chMix] / 100.0;
        if (mix <= 0.0) return false;
        const auto depth = p[chDepth] / 100.0 * std::min ((double) p[chDelay] * 0.9, 12.0);
        const auto fbk = p[chFb] / 100.0;
        for (int i = 0; i < n; ++i)
        {
            chPh += p[chRate] / sr; if (chPh >= 1.0) chPh -= 1.0;
            const auto s = fastSin2Pi (chPh);
            const auto dL = std::clamp ((p[chDelay] + depth * s) * 0.001 * sr, 1.0, (double) chSize - 4.0);
            const auto dR = std::clamp ((p[chDelay] - depth * s) * 0.001 * sr, 1.0, (double) chSize - 4.0);
            const auto yL = read (dL, 0), yR = read (dR, 1);
            chBuf[(size_t) (chW * 2)] = (float) (L[i] + fbk * yL);
            chBuf[(size_t) (chW * 2 + 1)] = (float) (R[i] + fbk * yR);
            chW = (chW + 1) & (chSize - 1);
            L[i] = (float) (L[i] * (1.0 - 0.5 * mix) + yL * mix);
            R[i] = (float) (R[i] * (1.0 - 0.5 * mix) + yR * mix);
        }
        return true;
    }
    double read (double d, int c) const noexcept
    {
        auto pos = (double) chW - d; if (pos < 0.0) pos += chSize;
        const auto i0 = (int) pos; const auto f = pos - i0;
        auto at = [this, c] (int k) { return (double) chBuf[(size_t) ((k & (chSize - 1)) * 2 + c)]; };
        return hermite4 (at (i0 - 1), at (i0), at (i0 + 1), at (i0 + 2), f);
    }

    /** Délai stéréo au tempo (envoi), retour filtré. */
    bool delay (float* L, float* R, int n, const float* p) noexcept
    {
        using namespace fievre;
        const auto send = p[dlSend] / 100.0;
        if ((send <= 0.0 && tail <= 0) || dlL.empty()) return false;
        const auto len = (int) dlL.size();
        const auto beat = 60.0 / std::max (40.0, bpm) * sr;
        const auto d = std::clamp ((int) (delayBeats ((int) std::round (p[dlTime])) * beat), 16, len - 4);
        const auto fbk = p[dlFb] / 100.0;
        const auto k = 1.0 - std::exp (-kTwoPi * std::min ((double) p[dlTone], 0.45 * sr) / sr);
        bool loud = false;
        for (int i = 0; i < n; ++i)
        {
            int rp = dlW - d; if (rp < 0) rp += len;
            const double eL = dlL[(size_t) rp], eR = dlR[(size_t) rp];
            dlLpL += (eL - dlLpL) * k; dlLpR += (eR - dlLpR) * k;
            dlL[(size_t) dlW] = (float) (send * 0.5 * (L[i] + R[i]) + fbk * dlLpR);   // croisé : ping-pong
            dlR[(size_t) dlW] = (float) (fbk * dlLpL);
            if (++dlW >= len) dlW = 0;
            L[i] += (float) eL; R[i] += (float) eR;
            if (std::abs (eL) + std::abs (eR) > 1.0e-5) loud = true;
        }
        return loud || send > 0.0;
    }

    static constexpr int maxVoices = 24, chSize = 4096;
    std::array<FievreVoice, maxVoices> voices;
    VoiceAllocator<12> alloc;
    fievre::Lfo gl1, gl2, gl3;
    orbi::MelodicHost orbiHost;
    std::array<float, chSize * 2> chBuf {};
    std::vector<float> dlL, dlR;
    double sr = 48000.0, bpm = 120.0, bend = 0.0, bendT = 0.0, chPh = 0.0, chFbL = 0.0, chFbR = 0.0, dlLpL = 0.0, dlLpR = 0.0;
    int uniN = 1, groups = 8, lastNote = -1, pbRange = -1, chW = 0, dlW = 0, tail = 0;
};

} // namespace grv::instruments
