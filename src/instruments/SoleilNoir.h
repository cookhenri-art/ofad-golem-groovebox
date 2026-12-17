/*
    Groovebox — OFAD — AGPL-3.0-or-later

    « Soleil Noir » (12 déc. 2026, pour la 1.8) — instrument mono pour la psytrance et le hardcore.
    Synthèse conçue par OFAD ; aucune machine existante n'est copiée (voir la fiche SPEC-SOLEIL-NOIR).

    Chaîne du signal (chaque étage se dose, à zéro il disparaît) :
      1. SOURCE « harmoniques en orbite » : une forme d'onde de N harmoniques ; chacune bat sur sa propre
         orbite, calée sur le tempo (de 0,25 à 512 cycles par temps : du rythme au timbre). La forme d'onde
         est reconstruite toutes les 64 échantillons et fondue d'un état à l'autre.
      2. ESSAIM : 1 à 9 voix autour de la note, couplées entre elles par un modèle de phases (champ moyen,
         type Kuramoto). Le coup de kick disperse les phases ; la cohésion revient en quelques dizaines de ms.
      3. COURBE TOURNANTE : la distorsion passe en continu d'une courbe douce à une courbe repliée, avec un
         biais, au rythme de la rotation (tours par temps) ; puis « boucle de cri » : peigne accordé sur la
         note, qui monte en fin de phrase.
      4. SOLEIL : kick interne (sinus à chute de hauteur) ; à chaque coup, pompage du volume, plongée de
         hauteur, dispersion de l'essaim et claque de distorsion. « Kick audible » = Non : tout suit le temps,
         seul le kick lui-même se tait (kick externe).
    Par-dessus : trajectoires de hauteur à chaque note, filtre passe-bas, enveloppes, bouton Énergie.
    Calcul : tout en double, à la fréquence de travail ; aucune allocation dans le rendu.
*/

#pragma once
// 17 déc. 2026 : Soleil Noir est mis de côté (Henrico 13/12 : sons « crades » ; choix B validé : un synthé refait
// proprement, en attente). Hors du catalogue tant que GROOVEBOX_SOLEIL vaut 0 ; le code reste.
#ifndef GROOVEBOX_SOLEIL
 #define GROOVEBOX_SOLEIL 0
#endif

#include "../synth/SynthBase.h"
#include "FactoryBanks.h"

namespace grv::instruments
{

using namespace grv::engine;
using namespace grv::synth;

namespace soleil
{
    enum Slot
    {
        level = 0, glide, tune, velamp,
        hn, orbRate, orbSpread, orbDepth, slope, orbShape, orbMode, orbAccel,
        swarm, radius, couple, rise, recov, spread,
        drive, curve, driveRise, rot, bias, scream, screamDiv, phrase,
        kickOn, kickPat, kickFreq, kickDecay, kickDrive, kickLvl, pump, pumpMs, dive, disp, clap,
        traj, trajAmt, trajMs,
        cutoff, reso, fenv, fa, fd, fs, fr, aa, ad, as, ar,
        energy,
        // 12 déc. 2026 (soir, retours d'essai) : ajoutés à la fin
        orbWave, harmSet, dMix, dTone, dLow, fType, fKey, trajLoop, chaos, chaosRate,
        // 12 déc. (nuit) : éclat des orbites, mode de l'essaim
        eclat, swMode,
        numSlots
    };

    inline const std::vector<std::string>& trajNames() { static const std::vector<std::string> v { "Aucune", "Glissé", "Escalier", "Dépassement", "Saccade", "Chute", "Trille", "Vibrato qui s'ouvre", "Hasard lissé", "Montée" }; return v; }
    inline const std::vector<std::string>& orbShapes() { static const std::vector<std::string> v { "Cosinus", "Coup qui s'éteint", "Triangle", "Rampe montante", "Porte", "Hasard figé", "Rebond" }; return v; }
    inline const std::vector<std::string>& orbModes() { static const std::vector<std::string> v { "Écart régulier", "Rapports 1·2·1,5·4·3·0,5", "Polyrythmes 3·4·5", "Nombre d'or", "Hasard figé", "Miroir (sens inverse)" }; return v; }
    inline const std::vector<std::string>& curves() { static const std::vector<std::string> v { "Mélange tournant", "Onde tournante", "Douce" }; return v; }
    inline const std::vector<std::string>& waves() { static const std::vector<std::string> v { "Sinus", "Triangle", "Scie", "Carré", "Impulsion", "Voix" }; return v; }
    inline const std::vector<std::string>& harmSets() { static const std::vector<std::string> v { "Toutes", "Impaires", "Paires et fondamentale", "Octaves", "Quintes et octaves", "Premières (2, 3, 5, 7…)" }; return v; }
    inline const std::vector<std::string>& filterTypes() { static const std::vector<std::string> v { "Passe-bas 12", "Passe-bas 24", "Passe-haut", "Passe-bande", "Réjection", "Peigne +", "Peigne −", "Voyelles" }; return v; }
    inline const std::vector<std::string>& trajLoops() { static const std::vector<std::string> v { "Une fois", "En boucle", "Aller-retour" }; return v; }
    inline const std::vector<std::string>& chaosRates() { static const std::vector<std::string> v { "1/16", "1/8", "1/4", "1/2", "1 mesure", "2 mesures", "4 mesures" }; return v; }
    inline const std::vector<std::string>& kickPats() { static const std::vector<std::string> v { "Arrêt", "Chaque temps", "Un temps sur deux" }; return v; }

    inline const ModuleDesc& desc()
    {
        static const ModuleDesc d = []
        {
            const std::vector<std::string> onOff { "Non", "Oui" };
            ModuleDesc m;
            m.type = "soleil";
            m.name = "Soleil Noir";
            m.family = "Monos";
            m.principle = "Harmoniques en orbite, essaim couplé, courbe de distorsion tournante et kick interne qui disperse l'essaim";
            m.params = {
                P ("level", "Volume", "dB", -24, 6, -12),
                P ("glide", "Portamento", "ms", 0, 2000, 0, 0.4f),
                P ("tune", "Accord", "dt", -24, 24, 0),
                P ("velamp", "Vél. ampli", "%", 0, 100, 30),

                I ("hn", "Harmoniques", "", 1, 24, 12),
                P ("orbrate", "Vitesse des orbites", "cyc/tps", 0.25f, 512, 2, 0.35f),
                P ("orbspread", "Écart entre orbites", "%", 0, 100, 25),
                P ("orbdepth", "Profondeur des orbites", "%", 0, 100, 40),
                P ("slope", "Pente du spectre", "", 0.3f, 2.0f, 1.0f),
                C ("orbshape", "Forme de l'orbite", orbShapes()),
                C ("orbmode", "Rapports des orbites", orbModes()),
                P ("orbaccel", "Accélération (octaves)", "oct", 0, 9, 0),

                I ("swarm", "Voix de l'essaim", "", 1, 9, 5),
                P ("radius", "Rayon (désaccord)", "ct", 0, 80, 18),
                P ("couple", "Couplage", "%", 0, 100, 60),
                P ("rise", "Montée du couplage sur la phrase", "%", 0, 100, 0),
                P ("recov", "Retour de la cohésion", "ms", 20, 1000, 120, 0.4f),
                P ("spread", "Écart stéréo", "%", 0, 100, 60),

                P ("drive", "Distorsion", "%", 0, 100, 40),
                C ("curve", "Courbe", curves()),
                P ("driverise", "Montée de la distorsion sur la phrase", "%", 0, 100, 0),
                P ("rot", "Rotation de la courbe", "tr/tps", 0, 4, 0.5f),
                P ("bias", "Biais", "%", 0, 100, 30),
                P ("scream", "Boucle de cri", "%", 0, 100, 0),
                I ("screamdiv", "Cri : périodes de retard", "", 1, 6, 1),
                I ("phrase", "Phrase", "mes.", 1, 32, 4),

                C ("kickon", "Kick audible", onOff, 1),
                C ("kickpat", "Kick sur", kickPats(), 0),
                P ("kickfreq", "Hauteur du kick", "Hz", 38, 90, 55),
                P ("kickdecay", "Longueur du kick", "ms", 60, 500, 220, 0.5f),
                P ("kickdrive", "Saturation du kick", "%", 0, 100, 40),
                P ("kicklvl", "Niveau du kick", "dB", -24, 0, -6),
                P ("pump", "Pompage", "%", 0, 100, 60),
                P ("pumpms", "Retour du pompage", "ms", 40, 400, 160, 0.5f),
                P ("dive", "Plongée de hauteur", "dt", 0, 24, 5),
                P ("disp", "Dispersion de l'essaim", "%", 0, 100, 70),
                P ("clap", "Claque de distorsion", "%", 0, 100, 40),

                C ("traj", "Trajectoire", trajNames()),
                P ("trajamt", "Amplitude", "dt", 0, 24, 7),
                P ("trajms", "Durée", "ms", 10, 800, 90, 0.5f),

                P ("cutoff", "Coupure", "Hz", 40, 18000, 3000, 0.3f),
                P ("reso", "Résonance", "%", 0, 100, 25),
                P ("fenv", "Env. filtre", "%", 0, 100, 40),
                P ("fa", "Attaque", "ms", 0.5f, 10000, 2, 0.3f),
                P ("fd", "Déclin", "ms", 5, 10000, 400, 0.3f),
                P ("fs", "Maintien", "%", 0, 100, 30),
                P ("fr", "Relâchement", "ms", 5, 10000, 300, 0.3f),
                P ("aa", "Attaque", "ms", 0.5f, 10000, 2, 0.3f),
                P ("ad", "Déclin", "ms", 5, 10000, 800, 0.3f),
                P ("as", "Maintien", "%", 0, 100, 85),
                P ("ar", "Relâchement", "ms", 5, 10000, 250, 0.3f),

                P ("energy", "Énergie", "%", 0, 100, 50),

                // 12 déc. 2026 (soir) : onde de départ de chaque harmonique, harmoniques jouées, distorsion
                // dosable, types de filtre, répétition des trajectoires, chaos
                C ("orbwave", "Onde de départ", waves()),
                C ("harmset", "Harmoniques jouées", harmSets()),
                P ("dmix", "Mélange de la distorsion", "%", 0, 100, 100),
                P ("dtone", "Tonalité de la distorsion", "Hz", 800, 18000, 18000, 0.3f),
                P ("dlow", "Graves propres", "Hz", 0, 400, 0),
                C ("ftype", "Type de filtre", filterTypes()),
                P ("fkey", "Suivi du clavier", "%", 0, 100, 0),
                C ("trajloop", "Répétition", trajLoops()),
                P ("chaos", "Chaos", "%", 0, 100, 0),
                C ("chaosrate", "Vitesse du chaos", chaosRates(), 2),
                // 12 déc. (nuit) : l'harmonique au sommet de son orbite ressort (0 = comme avant) ;
                // essaim couplé (voix qui se soudent) ou unisson large (voix libres, désaccord et stéréo larges)
                P ("eclat", "Éclat des orbites", "%", 0, 300, 0),
                C ("swmode", "Mode de l'essaim", std::vector<std::string> { "Couplé", "Unisson large" }),
            };
            m.sections = {
                { "global", "Global", "global", { "level", "glide", "tune", "velamp", "energy" }, "global" },
                { "orbits", "Harmoniques en orbite", "osc", { "hn", "orbrate", "orbspread", "orbdepth", "slope", "orbshape", "orbmode", "orbaccel", "orbwave", "harmset", "eclat" }, "osc" },
                { "swarm", "Essaim", "osc", { "swarm", "radius", "couple", "rise", "recov", "spread", "swmode" }, "osc" },
                { "curve", "Courbe tournante", "dist", { "drive", "curve", "driverise", "rot", "bias", "scream", "screamdiv", "phrase", "dmix", "dtone", "dlow" }, "dist" },
                { "sun", "Soleil (kick)", "mix", { "kickon", "kickpat", "kickfreq", "kickdecay", "kickdrive", "kicklvl", "pump", "pumpms", "dive", "disp", "clap" }, "osc" },
                { "traj", "Trajectoires", "osc", { "traj", "trajamt", "trajms", "trajloop" }, "osc" },
                { "chaos", "Chaos", "osc", { "chaos", "chaosrate" }, "osc" },
                { "filter", "Filtre", "filter", { "cutoff", "reso", "fenv", "ftype", "fkey" }, "filter" },
                { "fenv", "Enveloppe filtre", "env", { "fa", "fd", "fs", "fr" }, "env" },
                { "aenv", "Enveloppe ampli", "env", { "aa", "ad", "as", "ar" }, "amp" },
            };
            using V = std::vector<std::pair<std::string, float>>;
            const auto pr = [&m] (const char* name, const char* cat, V v)
            {
                // les sons de style jouent le kick interne à chaque temps ; « Init » reste sans kick
                if (std::string (name) != "Init") { bool has = false; for (const auto& kv : v) has = has || kv.first == "kickpat"; if (! has) v.insert (v.begin(), { "kickpat", 1.0f }); }
                m.presets.push_back ({ name, std::move (v), cat });
            };
            pr ("Init", "Init", { { "hn", 8 }, { "swarm", 1 }, { "orbdepth", 0 }, { "drive", 0 }, { "kickon", 0 }, { "pump", 0 }, { "traj", 0 }, { "cutoff", 18000 }, { "fenv", 0 } });
            // les trois principes de départ (essais A, B, C du 12/12), retrouvables par les réglages
            pr ("Principe A — essaim couplé", "Principes", { { "level", -8 }, { "hn", 24 }, { "slope", 1 }, { "orbdepth", 0 }, { "swarm", 7 }, { "radius", 51 }, { "couple", 46 }, { "rise", 100 }, { "recov", 120 }, { "phrase", 4 }, { "drive", 20 }, { "curve", 2 }, { "rot", 0 }, { "bias", 0 }, { "cutoff", 9000 }, { "reso", 0 }, { "fenv", 0 }, { "glide", 150 }, { "as", 100 }, { "kickfreq", 45 }, { "kickdecay", 160 }, { "kickdrive", 25 }, { "kicklvl", -1 }, { "pump", 85 }, { "pumpms", 90 }, { "dive", 0 }, { "disp", 70 }, { "clap", 0 }, { "energy", 50 } });
            pr ("Principe B — harmoniques en orbite", "Principes", { { "level", -8 }, { "hn", 24 }, { "slope", 1 }, { "orbrate", 1 }, { "orbdepth", 100 }, { "orbshape", 1 }, { "orbmode", 1 }, { "orbaccel", 9 }, { "phrase", 10 }, { "swarm", 1 }, { "drive", 50 }, { "curve", 2 }, { "rot", 0 }, { "cutoff", 18000 }, { "reso", 0 }, { "fenv", 0 }, { "as", 100 }, { "kickfreq", 45 }, { "kickdecay", 160 }, { "kickdrive", 25 }, { "kicklvl", -1 }, { "pump", 80 }, { "pumpms", 90 }, { "dive", 0 }, { "disp", 0 }, { "clap", 0 }, { "energy", 50 } });
            pr ("Principe C — courbe tournante et cri", "Principes", { { "level", -8 }, { "hn", 1 }, { "swarm", 1 }, { "orbdepth", 0 }, { "drive", 100 }, { "curve", 1 }, { "driverise", 100 }, { "rot", 0.5f }, { "scream", 100 }, { "screamdiv", 3 }, { "phrase", 2 }, { "cutoff", 18000 }, { "reso", 0 }, { "fenv", 0 }, { "glide", 10 }, { "as", 100 }, { "kickfreq", 45 }, { "kickdecay", 160 }, { "kickdrive", 25 }, { "kicklvl", -1 }, { "pump", 85 }, { "pumpms", 80 }, { "dive", 10.4f }, { "disp", 0 }, { "clap", 0 }, { "energy", 50 } });
            // les trois mélanges de départ (essais G, H, I) : pour l'exploration et les sons atypiques
            pr ("Mélange G — essaim d'harmoniques", "Principes", { { "level", -8 }, { "hn", 12 }, { "slope", 1 }, { "orbrate", 1 }, { "orbdepth", 100 }, { "orbshape", 1 }, { "orbmode", 1 }, { "orbaccel", 8 }, { "phrase", 10 }, { "swarm", 5 }, { "radius", 51 }, { "couple", 46 }, { "rise", 100 }, { "recov", 120 }, { "drive", 32 }, { "curve", 2 }, { "cutoff", 9000 }, { "reso", 0 }, { "fenv", 0 }, { "as", 100 }, { "kickfreq", 45 }, { "kickdecay", 160 }, { "kickdrive", 25 }, { "kicklvl", -1 }, { "pump", 85 }, { "pumpms", 90 }, { "dive", 0 }, { "disp", 70 }, { "clap", 0 }, { "energy", 50 } });
            pr ("Mélange H — essaim dans la courbe", "Principes", { { "level", -8 }, { "hn", 1 }, { "orbdepth", 0 }, { "swarm", 7 }, { "radius", 51 }, { "couple", 46 }, { "rise", 100 }, { "recov", 120 }, { "drive", 100 }, { "curve", 1 }, { "driverise", 100 }, { "rot", 0.5f }, { "phrase", 2 }, { "cutoff", 18000 }, { "reso", 0 }, { "fenv", 0 }, { "as", 100 }, { "kickfreq", 45 }, { "kickdecay", 160 }, { "kickdrive", 25 }, { "kicklvl", -1 }, { "pump", 85 }, { "pumpms", 90 }, { "dive", 8 }, { "disp", 70 }, { "clap", 0 }, { "energy", 50 } });
            pr ("Mélange I — orbites dans la courbe", "Principes", { { "level", -8 }, { "hn", 24 }, { "slope", 1 }, { "orbrate", 1 }, { "orbdepth", 100 }, { "orbshape", 1 }, { "orbmode", 1 }, { "orbaccel", 9 }, { "phrase", 10 }, { "swarm", 1 }, { "drive", 50 }, { "curve", 1 }, { "driverise", 100 }, { "rot", 0.5f }, { "cutoff", 18000 }, { "reso", 0 }, { "fenv", 0 }, { "as", 100 }, { "kickfreq", 45 }, { "kickdecay", 160 }, { "kickdrive", 25 }, { "kicklvl", -1 }, { "pump", 80 }, { "pumpms", 90 }, { "dive", 6 }, { "disp", 0 }, { "clap", 0 }, { "energy", 50 } });
            // psytrance
            pr ("Full-on roulante", "Psytrance", { { "level", -10 }, { "hn", 14 }, { "orbrate", 4 }, { "orbdepth", 35 }, { "swarm", 3 }, { "radius", 9 }, { "couple", 80 }, { "drive", 45 }, { "rot", 0.5f }, { "bias", 25 }, { "kickfreq", 52 }, { "pump", 75 }, { "pumpms", 150 }, { "dive", 2 }, { "disp", 45 }, { "clap", 30 }, { "cutoff", 900 }, { "reso", 35 }, { "fenv", 55 }, { "fd", 150 }, { "fs", 0 }, { "ad", 180 }, { "as", 0 }, { "energy", 55 } });
            pr ("Psy sombre", "Psytrance", { { "level", -10 }, { "hn", 18 }, { "slope", 1.3f }, { "orbrate", 1 }, { "orbspread", 40 }, { "orbdepth", 60 }, { "swarm", 5 }, { "radius", 14 }, { "couple", 45 }, { "drive", 55 }, { "rot", 0.25f }, { "bias", 45 }, { "scream", 30 }, { "kickfreq", 50 }, { "pump", 55 }, { "dive", 3 }, { "disp", 60 }, { "cutoff", 1400 }, { "reso", 40 }, { "fenv", 45 }, { "energy", 50 } });
            pr ("Goa lead", "Psytrance", { { "level", -11 }, { "hn", 16 }, { "orbrate", 3 }, { "orbdepth", 30 }, { "swarm", 6 }, { "radius", 16 }, { "couple", 55 }, { "drive", 35 }, { "traj", 1 }, { "trajamt", 5 }, { "trajms", 70 }, { "glide", 40 }, { "kickfreq", 54 }, { "pump", 50 }, { "disp", 55 }, { "cutoff", 3200 }, { "reso", 30 }, { "fenv", 40 }, { "energy", 55 } });
            pr ("Acide psy", "Psytrance", { { "level", -9 }, { "hn", 12 }, { "orbrate", 6 }, { "orbdepth", 50 }, { "swarm", 2 }, { "radius", 10 }, { "couple", 85 }, { "drive", 60 }, { "rot", 1 }, { "bias", 35 }, { "traj", 3 }, { "trajamt", 4 }, { "trajms", 60 }, { "glide", 70 }, { "kickfreq", 52 }, { "pump", 65 }, { "disp", 40 }, { "cutoff", 700 }, { "reso", 70 }, { "fenv", 75 }, { "fd", 260 }, { "fs", 8 }, { "energy", 60 } });
            // hardcore
            pr ("Hoover qui plonge", "Hardcore", { { "level", -11 }, { "hn", 14 }, { "orbrate", 2 }, { "orbdepth", 25 }, { "swarm", 7 }, { "radius", 35 }, { "couple", 50 }, { "drive", 65 }, { "rot", 0.5f }, { "bias", 40 }, { "traj", 5 }, { "trajamt", 12 }, { "trajms", 140 }, { "kickfreq", 58 }, { "kickdrive", 70 }, { "pump", 80 }, { "dive", 9 }, { "disp", 85 }, { "clap", 55 }, { "cutoff", 4200 }, { "reso", 20 }, { "fenv", 25 }, { "energy", 65 } });
            pr ("Screech", "Hardcore", { { "level", -12 }, { "hn", 20 }, { "slope", 0.7f }, { "orbrate", 8 }, { "orbdepth", 55 }, { "swarm", 4 }, { "radius", 22 }, { "couple", 70 }, { "drive", 80 }, { "rot", 1.5f }, { "bias", 50 }, { "traj", 4 }, { "trajamt", 7 }, { "trajms", 100 }, { "kickfreq", 60 }, { "kickdrive", 75 }, { "pump", 70 }, { "disp", 75 }, { "clap", 60 }, { "cutoff", 6500 }, { "reso", 30 }, { "energy", 70 } });
            pr ("Nappe hachée", "Hardcore", { { "level", -12 }, { "hn", 10 }, { "orbrate", 1 }, { "orbdepth", 40 }, { "swarm", 9 }, { "radius", 28 }, { "couple", 30 }, { "drive", 40 }, { "kickfreq", 56 }, { "pump", 95 }, { "pumpms", 220 }, { "dive", 4 }, { "disp", 95 }, { "recov", 220 }, { "cutoff", 2600 }, { "reso", 15 }, { "fenv", 15 }, { "aa", 300 }, { "as", 100 }, { "energy", 50 } });
            pr ("Frenchcore mélodique", "Hardcore", { { "level", -11 }, { "hn", 16 }, { "orbrate", 2 }, { "orbdepth", 20 }, { "swarm", 5 }, { "radius", 14 }, { "couple", 65 }, { "drive", 55 }, { "rot", 0.5f }, { "bias", 30 }, { "traj", 1 }, { "trajamt", 7 }, { "trajms", 60 }, { "kickfreq", 57 }, { "kickdecay", 180 }, { "kickdrive", 80 }, { "pump", 70 }, { "dive", 6 }, { "disp", 70 }, { "clap", 50 }, { "scream", 25 }, { "cutoff", 3800 }, { "reso", 25 }, { "fenv", 30 }, { "energy", 60 } });
            // 12 déc. (nuit) : explorations (onde de départ, unisson large, orbites à vitesse audio, éclat, filtres, chaos)
            pr ("Super-scie en orbite", "Explorations", { { "kickpat", 0 }, { "level", -7 }, { "hn", 10 }, { "slope", 0.8f }, { "orbwave", 2 }, { "orbrate", 2 }, { "orbdepth", 60 }, { "eclat", 120 }, { "swarm", 7 }, { "swmode", 1 }, { "radius", 35 }, { "spread", 100 }, { "drive", 20 }, { "curve", 2 }, { "cutoff", 6000 }, { "reso", 20 }, { "fenv", 30 }, { "as", 100 }, { "energy", 50 } });
            pr ("Hoover super-scie", "Explorations", { { "level", -12 }, { "hn", 8 }, { "orbwave", 2 }, { "orbdepth", 20 }, { "swarm", 9 }, { "swmode", 1 }, { "radius", 45 }, { "spread", 100 }, { "traj", 5 }, { "trajamt", 12 }, { "trajms", 160 }, { "drive", 50 }, { "curve", 2 }, { "dlow", 150 }, { "cutoff", 5000 }, { "pump", 60 }, { "energy", 60 } });
            pr ("Cloche qui déchire", "Explorations", { { "kickpat", 0 }, { "level", -10 }, { "hn", 16 }, { "slope", 0.6f }, { "orbrate", 256 }, { "orbmode", 4 }, { "orbdepth", 100 }, { "eclat", 200 }, { "drive", 0 }, { "aa", 2 }, { "ad", 900 }, { "as", 0 }, { "ar", 600 }, { "cutoff", 12000 }, { "fenv", 0 }, { "energy", 50 } });
            pr ("Métal à vitesse audio", "Explorations", { { "level", -12 }, { "hn", 20 }, { "orbrate", 128 }, { "orbspread", 60 }, { "orbdepth", 90 }, { "orbwave", 3 }, { "drive", 40 }, { "curve", 0 }, { "dlow", 150 }, { "dtone", 6000 }, { "dmix", 70 }, { "cutoff", 5000 }, { "reso", 30 }, { "energy", 55 } });
            pr ("Orgue des octaves", "Explorations", { { "kickpat", 0 }, { "level", -8 }, { "harmset", 3 }, { "hn", 8 }, { "orbrate", 0.5f }, { "orbdepth", 70 }, { "eclat", 150 }, { "swarm", 3 }, { "swmode", 1 }, { "radius", 8 }, { "spread", 80 }, { "drive", 0 }, { "cutoff", 18000 }, { "fenv", 0 }, { "aa", 30 }, { "as", 100 }, { "energy", 50 } });
            pr ("Voix qui tourne", "Explorations", { { "kickpat", 0 }, { "level", -7 }, { "orbwave", 5 }, { "hn", 6 }, { "orbrate", 1 }, { "orbdepth", 50 }, { "swarm", 4 }, { "swmode", 1 }, { "radius", 20 }, { "spread", 70 }, { "ftype", 7 }, { "cutoff", 1500 }, { "reso", 60 }, { "fenv", 0 }, { "chaos", 40 }, { "chaosrate", 3 }, { "as", 100 }, { "energy", 50 } });
            pr ("Peigne métallique", "Explorations", { { "level", -12 }, { "hn", 12 }, { "orbwave", 4 }, { "orbrate", 4 }, { "orbdepth", 80 }, { "ftype", 5 }, { "cutoff", 220 }, { "reso", 85 }, { "fkey", 100 }, { "fenv", 0 }, { "drive", 30 }, { "energy", 50 } });
            pr ("Basse impaire roulante", "Explorations", { { "level", -9 }, { "harmset", 1 }, { "hn", 10 }, { "orbwave", 3 }, { "orbrate", 4 }, { "orbdepth", 50 }, { "swarm", 1 }, { "drive", 40 }, { "curve", 2 }, { "dlow", 120 }, { "cutoff", 700 }, { "reso", 45 }, { "fenv", 60 }, { "fd", 140 }, { "fs", 0 }, { "ad", 160 }, { "as", 0 }, { "pump", 70 }, { "energy", 55 } });
            pr ("Trille psy en boucle", "Explorations", { { "level", -11 }, { "hn", 14 }, { "orbwave", 2 }, { "orbrate", 8 }, { "orbdepth", 40 }, { "traj", 6 }, { "trajloop", 1 }, { "trajamt", 3 }, { "trajms", 120 }, { "drive", 45 }, { "cutoff", 2500 }, { "reso", 40 }, { "energy", 55 } });
            pr ("Chaos lent", "Explorations", { { "kickpat", 0 }, { "level", -7 }, { "hn", 18 }, { "orbrate", 2 }, { "orbdepth", 70 }, { "eclat", 100 }, { "swarm", 5 }, { "swmode", 1 }, { "radius", 25 }, { "spread", 90 }, { "drive", 30 }, { "curve", 1 }, { "rot", 0.25f }, { "chaos", 80 }, { "chaosrate", 5 }, { "cutoff", 4000 }, { "aa", 400 }, { "as", 100 }, { "ar", 1200 }, { "energy", 50 } });
            pr ("Hasard figé qui saute", "Explorations", { { "level", -11 }, { "hn", 16 }, { "orbshape", 5 }, { "orbmode", 4 }, { "orbrate", 4 }, { "orbdepth", 100 }, { "eclat", 200 }, { "drive", 35 }, { "cutoff", 7000 }, { "energy", 55 } });
            HubSpec hub;
            hub.envs = 1; hub.firstEnv = 1; hub.lfos = 2; hub.firstLfo = 1; hub.slots = 16; hub.arp = true; // 12 déc. (soir)
            addModHub (m, hub);
            addFactoryBank (m);
            orbi::addMelodicAll (m);
            return m;
        }();
        return d;
    }

    constexpr int tabN = 512, maxHarm = 24, maxSwarm = 9, updEvery = 64;

    /** Table de sinus partagée (indice entier, 512 points). */
    inline const std::array<float, tabN>& sinTab()
    {
        static const auto t = [] { std::array<float, tabN> a {}; for (int i = 0; i < tabN; ++i) a[(size_t) i] = (float) std::sin (kTwoPi * i / tabN); return a; }();
        return t;
    }

    inline double hash01 (std::uint32_t x) noexcept
    {
        x ^= x >> 16; x *= 0x7feb352du; x ^= x >> 15; x *= 0x846ca68bu; x ^= x >> 16;
        return (double) (x >> 8) / 16777216.0;
    }

    /** Décalage de hauteur (demi-tons) de la trajectoire à l'instant u = t / durée (0..1). */
    inline double trajectory (int kind, double amt, double u, std::uint32_t seed) noexcept
    {
        if (u >= 1.0 || kind <= 0) return 0.0;
        switch (kind)
        {
            case 1: { const auto v = 1.0 - u; return -amt * v * v; }                                  // glissé depuis le bas
            case 2: { const auto k = std::min (3, (int) (u * 4.0)); return -amt * (3 - k) / 3.0; }    // escalier
            case 3: return -amt * std::exp (-3.0 * u) * std::cos (kTwoPi * 1.25 * u);                  // dépassement
            case 4: { const auto s = (int) (u * 6.0); return amt * (1.0 - u) * (hash01 (seed + (std::uint32_t) s * 977u) * 2.0 - 1.0); } // saccade
            case 5: return amt * (1.0 - u) * (1.0 - u);                                                // chute depuis le haut
            case 6: return (((int) (u * 8.0)) & 1) ? amt : 0.0;                                       // trille : note, note + amplitude
            case 7: return amt * u * std::sin (kTwoPi * 6.0 * u);                                      // vibrato qui s'ouvre
            case 8:                                                                                    // hasard lissé (5 points)
            {
                const double x = u * 4.0; const int i = (int) x; const double f = x - i, sm = f * f * (3.0 - 2.0 * f);
                const double a = hash01 (seed + (std::uint32_t) i * 977u) * 2.0 - 1.0, b = hash01 (seed + (std::uint32_t) (i + 1) * 977u) * 2.0 - 1.0;
                return amt * (a + (b - a) * sm);
            }
            default: return amt * u * u;                                                               // montée vers le haut
        }
    }

    /** Enveloppe ADSR simple (déclin et relâchement exponentiels). */
    class Env
    {
    public:
        void prepare (double s) noexcept { sr = s; }
        void reset() noexcept { stage = 0; v = 0.0; }
        void gate (bool on) noexcept { if (on) stage = 1; else if (stage) stage = 4; }
        bool isActive() const noexcept { return stage != 0; }
        void set (double aMs, double dMs, double sus, double rMs) noexcept
        {
            aC = 1.0 - std::exp (-1.0 / (std::max (0.3, aMs) * 0.001 * sr * 0.35));
            dC = 1.0 - std::exp (-1.0 / (std::max (3.0, dMs) * 0.001 * sr * 0.3));
            rC = 1.0 - std::exp (-1.0 / (std::max (3.0, rMs) * 0.001 * sr * 0.3));
            s = std::clamp (sus, 0.0, 1.0);
        }
        double next() noexcept
        {
            switch (stage)
            {
                case 1: v += (1.15 - v) * aC; if (v >= 1.0) { v = 1.0; stage = 2; } break;
                case 2: v += (s - v) * dC; if (std::abs (v - s) < 1.0e-4) stage = 3; break;
                case 3: v = s; break;
                case 4: v -= v * rC; if (v < 1.0e-4) { v = 0.0; stage = 0; } break;
                default: break;
            }
            return v;
        }
    private:
        double sr = 48000.0, aC = 0.01, dC = 0.001, rC = 0.001, s = 1.0, v = 0.0;
        int stage = 0;
    };
}

class SoleilNoir final : public Instrument
{
public:
    const ModuleDesc& desc() const noexcept override { return soleil::desc(); }

    void prepare (double s, int) override
    {
        sr = s;
        fenvE.prepare (s); aenvE.prepare (s);
        pbRange = soleil::desc().indexOf ("pb_range");
        orbiHost.bind (soleil::desc());
        hub.bind (soleil::desc()); hub.prepare (s);
        nParams = std::min ((int) soleil::desc().params.size(), instrumentSlots);
        reset();
    }

    void reset() noexcept override
    {
        held.fill (-1); heldN = 0;
        std::fill (tabA.begin(), tabA.end(), 0.0f); tabB = tabA;
        for (int i = 0; i < soleil::maxSwarm; ++i) { ph[(size_t) i] = (double) i / soleil::maxSwarm; }
        fL.reset(); fR.reset(); fenvE.reset(); aenvE.reset(); orbiHost.reset();
        cri.fill (0.0f); criW = 0; dcL = dcR = dcLx = dcRx = 0.0;
        kickAge = 1.0e9; kickPh = 0.0; lastBeatInt = -1; updCount = 0; sinceStart = 1.0e9;
        pitch = 60.0; pitchSet = false; tail = 0; bend = bendT = 0.0;
        pumpEnv = 0.0; scatter = 0.0; orbPh.fill (0.0); lastSweep = 0.0; updN = 64;
        hub.reset(); firstPress = false; fastOrb = false; fN = 0; fH = 0;
        fL2.reset(); fR2.reset(); fV1L.reset(); fV2L.reset(); fV1R.reset(); fV2R.reset();
        comb.fill (0.0f); combW = 0; lowS.fill (0.0); toneS.fill (0.0); prevIn.fill (0.0); prevSh.fill (0.0);
    }

    void noteOn (int note, float velocity) noexcept override
    {
        note = std::clamp (note, 0, 127);
        const bool legato = heldN > 0;
        if (! legato) firstPress = true;   // 12 déc. (soir) : le kick part dès l'appui (voir renderBlock)
        hub.start (0, note, velocity >= 0.0f ? velocity : vel, legato, hubParams);
        removeHeld (note);
        if (heldN < (int) held.size()) held[(size_t) heldN++] = note;
        target = note;
        vel = velocity >= 0.0f ? velocity : vel;
        if (! pitchSet) pitch = note;
        pitchSet = true;
        sinceStart = 0.0; trajSeed += 7919u;
        fenvE.gate (true); aenvE.gate (true);
        if (! legato) { fenvStart = true; }
    }

    void noteOff (int note) noexcept override
    {
        removeHeld (note);
        if (heldN > 0) { target = held[(size_t) (heldN - 1)]; return; }
        fenvE.gate (false); aenvE.gate (false); hub.release (0);
    }

    void allNotesOff() noexcept override { heldN = 0; fenvE.gate (false); aenvE.gate (false); hub.release (0); }
    void setTempo (double b) noexcept override { bpm = b; }
    void setExpression (float b, float w, float pr) noexcept override { bendT = b; hub.setExpression (b, w, pr); }
    void setPosition (double ppq, bool playing) noexcept override
    {
        orbiHost.setPosition (ppq, playing);
        isPlaying = playing;
        if (playing) { if (std::abs (beat - ppq) > 0.02) beat = ppq; }
    }
    int status (float* out, int max) const noexcept override { return orbiHost.status (out, max); }

    bool isActive() const noexcept override { return aenvE.isActive() || tail > 0; }

    void render (float* L, float* R, int n, const float* p) noexcept override
    {
        // blocs de 64 : modulation (LFO, enveloppe, matrice), chaos et Orbitorium à 0,7 ms près
        for (int o = 0; o < n; o += 64)
        {
            const int k = std::min (64, n - o);
            hubParams = p;
            const auto* common = hub.beginBlock (p, k, bpm);
            if (orbiHost.needed (common))
                orbiHost.run (common, k, sr, bpm, [this] (int nt, float v) { noteOn (nt, v); }, [this] (int nt) { noteOff (nt); });
            const auto* vp = hub.voiceParams (0, common);
            renderBlock (L + o, R + o, k, applyChaos (vp));
        }
    }

private:
    static constexpr int criSize = 8192;

    void removeHeld (int note) noexcept
    {
        int w = 0;
        for (int i = 0; i < heldN; ++i) if (held[(size_t) i] != note) held[(size_t) w++] = held[(size_t) i];
        heldN = w;
    }

    /** Numéro de l'harmonique jouée au rang k (1..) selon la série choisie. */
    static int harmNumber (int set, int k) noexcept
    {
        static constexpr int primes[24] { 1, 2, 3, 5, 7, 11, 13, 17, 19, 23, 29, 31, 37, 41, 43, 47, 53, 59, 61, 67, 71, 73, 79, 83 };
        static constexpr int fifths[24] { 1, 2, 3, 4, 6, 8, 12, 16, 24, 32, 48, 64, 96, 128, 192, 256, 384, 512, 768, 1024, 1536, 2048, 3072, 4096 };
        switch (set)
        {
            case 1: return 2 * k - 1;                       // impaires (son creux)
            case 2: return k == 1 ? 1 : 2 * (k - 1);        // paires et fondamentale
            case 3: return 1 << std::min (k - 1, 12);       // octaves (orgue)
            case 4: return fifths[std::clamp (k - 1, 0, 23)];
            case 5: return primes[std::clamp (k - 1, 0, 23)];
            default: return k;
        }
    }

    /** Valeur de l'orbite (0..1) pour la forme choisie, au cycle cyc de l'harmonique k. */
    static double orbitValue (int shape, double cyc, int k) noexcept
    {
        const double f = cyc - std::floor (cyc);
        switch (shape)
        {
            case 1: return fastExp2 (-7.2135 * f);                                       // coup qui s'éteint
            case 2: return 1.0 - std::abs (2.0 * f - 1.0);                               // triangle
            case 3: return f;                                                            // rampe montante
            case 4: return f < 0.5 ? 1.0 : 0.0;                                          // porte
            case 5: return soleil::hash01 ((std::uint32_t) k * 7919u + (std::uint32_t) (std::int64_t) std::floor (cyc) * 2654435761u); // hasard figé
            case 6: return fastExp2 (-4.328 * f) * std::abs (fastSin2Pi (1.5 * f + 0.25)); // rebond
            default: return 0.5 + 0.5 * fastSin2Pi (cyc + 0.25);                           // cosinus
        }
    }

    /** Rapport de vitesse de l'orbite de l'harmonique de rang k. */
    static double orbitRatio (int mode, int k, double spreadR) noexcept
    {
        static constexpr double r6[6] { 1.0, 2.0, 1.5, 4.0, 3.0, 0.5 };
        static constexpr double r3[3] { 0.75, 1.0, 1.25 };
        switch (mode)
        {
            case 1: return r6[(k - 1) % 6] / (1.0 + (k - 1) / 6);
            case 2: return r3[(k - 1) % 3] * (1.0 + ((k - 1) / 3) * spreadR);                       // 3·4·5
            case 3: return std::pow (1.6180339887, (double) ((k - 1) % 4)) / (1.0 + (k - 1) / 4);   // nombre d'or
            case 4: return 0.25 + 2.75 * soleil::hash01 ((std::uint32_t) k * 131u + 17u);            // hasard figé
            case 5: return ((k & 1) ? 1.0 : -1.0) * (1.0 + (k - 1) * spreadR);                     // miroir : une sur deux à l'envers
            default: return 1.0 + (k - 1) * spreadR;
        }
    }

    /** Reconstruit la forme d'onde (512 points) : harmoniques dont l'amplitude suit son orbite ; chaque
        harmonique est jouée avec l'onde de départ choisie (sinus seul, ou sa propre série d'harmoniques :
        triangle, scie, carré, impulsion, voix), toujours sous la moitié de la fréquence de travail.
        step = nombre d'échantillons depuis la dernière reconstruction ; sweep = place dans la phrase (0..1). */
    /** Gain d'une harmonique sur son orbite : (1 − profondeur) + profondeur·v, plus l'éclat au sommet (v⁶). */
    static double orbitGain (double v, double depth, double ecl) noexcept
    {
        const double v2 = v * v;
        return ((1.0 - depth) + depth * v + ecl * v2 * v2 * v2) / (1.0 + 0.25 * ecl);
    }

    void buildTable (std::array<float, soleil::tabN>& out, const float* p, double f0, double e, int step, double sweep, bool fast = false) noexcept
    {
        using namespace soleil;
        const auto& st = sinTab();
        const int H = std::clamp ((int) p[hn], 1, maxHarm);
        const int set = std::clamp ((int) p[harmSet], 0, 5), wave = std::clamp ((int) p[orbWave], 0, 5);
        const int top = std::min (tabN / 2 - 1, std::max (1, (int) (0.42 * sr / std::max (20.0, f0 * (1.0 + p[radius] / 600.0)))));
        const double depth = std::clamp (p[orbDepth] / 100.0 * (0.5 + 0.5 * e), 0.0, 1.0);
        const double sw = std::sin (kPi * sweep);
        const double accel = std::pow (2.0, p[orbAccel] * sw * sw);   // vitesse des orbites : ×1 → ×2^accélération → ×1
        const double rate = p[orbRate] * e * accel, spreadR = p[orbSpread] / 100.0;
        const int mode = std::clamp ((int) p[orbMode], 0, 5), shape = std::clamp ((int) p[orbShape], 0, 6);
        const bool accum = p[orbAccel] > 0.01f;
        const double ecl = p[eclat] / 100.0 * 2.0;
        fEcl = ecl; fDepth = depth; fShape = shape; fN = 0; fH = 0;
        const double sl = p[slope];
        const double dBeatStep = std::max (40.0, bpm) / 60.0 / sr * step;
        if (sweep < lastSweep) std::fill (orbPh.begin(), orbPh.end(), 0.0);   // nouvelle phrase : les orbites repartent
        lastSweep = sweep;
        // coefficients de l'onde de départ (harmonique m de chaque partiel)
        constexpr int maxM = 16;
        double cw[maxM + 1] {};
        int nm = 1; cw[1] = 1.0;
        if (wave > 0)
        {
            nm = maxM;
            for (int m = 1; m <= maxM; ++m)
            {
                switch (wave)
                {
                    case 1: cw[m] = (m & 1) ? (((m - 1) / 2) & 1 ? -1.0 : 1.0) / (double) (m * m) : 0.0; break; // triangle
                    case 2: cw[m] = 1.0 / m; break;                                                          // scie
                    case 3: cw[m] = (m & 1) ? 1.0 / m : 0.0; break;                                         // carré
                    case 4: cw[m] = std::pow ((double) m, -0.35); break;                                    // impulsion
                    default:                                                                                // voix : deux formants (« a »)
                    {
                        const double hz = m * f0;
                        cw[m] = std::exp (-std::pow ((hz - 750.0) / 260.0, 2.0)) + 0.7 * std::exp (-std::pow ((hz - 1250.0) / 300.0, 2.0)) + (m == 1 ? 0.35 : 0.0);
                        break;
                    }
                }
            }
        }
        // spectre : amplitudes avec orbites (spec) et sans (ref, pour un volume stable)
        float spec[tabN / 2] {};
        double refSq = 0.0;
        for (int k = 1; k <= H; ++k)
        {
            const int h = harmNumber (set, k);
            if (h > top) break;
            const double rk = rate * orbitRatio (mode, k, spreadR);
            fRk[(size_t) k] = rk; fH = k;
            double g = 1.0;
            if (! fast)
            {
                double cyc;
                if (accum) { orbPh[(size_t) k] += rk * dBeatStep; cyc = orbPh[(size_t) k] + 0.37 * k; }
                else cyc = rk * beat + 0.37 * k;
                g = orbitGain (orbitValue (shape, cyc, k), depth, ecl);
            }
            const double a0 = std::pow ((double) k, -sl);
            for (int m = 1; m <= nm; ++m)
            {
                const int hm = h * m;
                if (hm > top) break;
                if (cw[m] == 0.0) continue;
                spec[hm] += (float) (a0 * g * cw[m]);
                refSq += a0 * a0 * cw[m] * cw[m];
                if (fast && fN < 64) { fBin[(size_t) fN] = hm; fAmp[(size_t) fN] = (float) (a0 * cw[m]); fRank[(size_t) fN] = k; ++fN; }
            }
        }
        const double norm = 0.55 / std::sqrt (std::max (1.0e-9, 0.5 * refSq));
        if (fast)
        {
            // orbites à vitesse audio : la table n'est pas utilisée ; raies et rangs pour le calcul échantillon par
            // échantillon (au plus 216 raies·voix : on garde les plus graves)
            const int cap = std::max (8, 216 / std::max (1, curM));
            fN = std::min (fN, cap);
            for (int q = 0; q < fN; ++q) fAmp[(size_t) q] = (float) (fAmp[(size_t) q] * norm);
            lastBins = fN;
            return;
        }
        // synthèse de la table : seulement les raies présentes (au plus 64, les plus graves)
        int bins[64]; float amp[64]; int nb = 0;
        for (int h = 1; h <= top && nb < 64; ++h) if (spec[h] != 0.0f) { bins[nb] = h; amp[nb] = (float) (spec[h] * norm); ++nb; }
        for (int j = 0; j < tabN; ++j)
        {
            float acc = 0.0f;
            for (int q = 0; q < nb; ++q) acc += amp[q] * st[(size_t) ((bins[q] * j) & (tabN - 1))];
            out[(size_t) j] = acc;
        }
        lastBins = nb;
    }

    /** sin(2π·x) par table fine (4096 points, interpolation linéaire). */
    static float sinFine (double x) noexcept
    {
        static const auto t = []
        {
            std::array<float, 4097> a {};
            for (int i = 0; i <= 4096; ++i) a[(size_t) i] = (float) std::sin (2.0 * 3.14159265358979323846 * i / 4096.0);
            return a;
        }();
        const double u = (x - std::floor (x)) * 4096.0;
        const int i = (int) u; const float f = (float) (u - i);
        return t[(size_t) i] + (t[(size_t) i + 1] - t[(size_t) i]) * f;
    }

    float readTab (const std::array<float, soleil::tabN>& t, double phase) const noexcept
    {
        const double x = phase * soleil::tabN;
        const int i0 = (int) x & (soleil::tabN - 1);
        const float f = (float) (x - std::floor (x));
        return t[(size_t) i0] + (t[(size_t) ((i0 + 1) & (soleil::tabN - 1))] - t[(size_t) i0]) * f;
    }

    /** Chaos : dérives au hasard figé, lissées et calées sur le tempo, sur les orbites, la courbe, le filtre,
        la distorsion et le couplage. Sans chaos : les réglages tels quels. */
    const float* applyChaos (const float* p) noexcept
    {
        using namespace soleil;
        const double c = std::clamp (p[chaos] / 100.0, 0.0, 1.0);
        if (c <= 0.0) return p;
        std::copy (p, p + nParams, chaosP.begin());
        static constexpr double divs[7] { 0.25, 0.5, 1.0, 2.0, 4.0, 8.0, 16.0 };
        const double div = divs[std::clamp ((int) p[chaosRate], 0, 6)];
        const double x = beat / div; const auto seg = (std::int64_t) std::floor (x);
        const double f = x - (double) seg, sm = f * f * (3.0 - 2.0 * f);
        const auto rv = [&] (std::uint32_t t)
        {
            const double a = hash01 ((std::uint32_t) seg * 2654435761u + t * 40503u) * 2.0 - 1.0;
            const double b = hash01 ((std::uint32_t) (seg + 1) * 2654435761u + t * 40503u) * 2.0 - 1.0;
            return a + (b - a) * sm;
        };
        auto& q = chaosP;
        q[orbRate] = (float) std::clamp (p[orbRate] * std::pow (2.0, 2.0 * c * rv (1)), 0.25, 512.0);
        q[rot] = (float) std::clamp (p[rot] + c * rv (2) * 1.5, 0.0, 4.0);
        q[cutoff] = (float) std::clamp (p[cutoff] * std::pow (2.0, 3.0 * c * rv (3)), 40.0, 18000.0);
        q[drive] = (float) std::clamp (p[drive] + 50.0 * c * rv (4), 0.0, 100.0);
        q[couple] = (float) std::clamp (p[couple] + 45.0 * c * rv (5), 0.0, 100.0);
        q[orbDepth] = (float) std::clamp (p[orbDepth] + 45.0 * c * rv (6), 0.0, 100.0);
        q[bias] = (float) std::clamp (p[bias] + 45.0 * c * rv (7), 0.0, 100.0);
        return q.data();
    }

    /** Une forme de distorsion (sans mémoire), d'après la courbe choisie. */
    double shapeOne (double x, int curveT, double dd, double th, double wd, double bs, double b0) const noexcept
    {
        if (curveT == 1)
        {
            // la courbe de distorsion est une onde qui tourne : 0,7 sin(d·π·x + θ) + 0,3 sin(2·d·π·x − 2θ),
            // dosée par la distorsion de base (à zéro : son propre)
            const double depthC = 0.6 + 2.4 * dd, a = x * 1.28;
            const double w = (0.7 * std::sin (depthC * kPi * a + th) + 0.3 * std::sin (2.0 * depthC * kPi * a - 2.0 * th)) * 0.9;
            return x * (1.0 - wd) + w * wd;
        }
        if (dd <= 1.0e-4) return x;
        const double g = 1.0 + 18.0 * dd * dd + 2.0 * dd;
        if (curveT == 2) return fastTanh (g * x) * 0.8;
        const double mixC = 0.5 + 0.5 * std::sin (th);
        const double soft = fastTanh (g * x + bs) - b0;
        const double fold = std::sin (0.8 * g * x + bs) - std::sin (bs);
        return ((1.0 - mixC) * soft + mixC * fold * 0.8) * 0.8;
    }

    void renderBlock (float* L, float* R, int n, const float* p) noexcept
    {
        using namespace soleil;
        const double e = 0.5 + p[energy] / 100.0;
        const int M = std::clamp ((int) p[swarm], 1, maxSwarm);
        glideOn = p[glide] > 0.5f;
        const double glideCoef = glideOn ? 1.0 - std::exp (-1.0 / (p[glide] * 0.001 * sr * 0.4)) : 1.0;
        bend += (bendT - bend) * std::min (1.0, (double) n / (0.004 * sr));
        const double bendSemi = hub.enabled() ? 0.0 : (pbRange >= 0 ? bend * p[pbRange] : bend * 2.0);   // sinon : déjà dans « tune »
        const double dBeat = std::max (40.0, bpm) / 60.0 / sr;
        const bool running = isPlaying || heldN > 0 || aenvE.isActive();
        const double dBeatS = running ? dBeat : 0.0;
        const bool unison = p[swMode] > 0.5f;
        const int kp = std::clamp ((int) p[kickPat], 0, 2);
        const double kickG = dbToGain (p[kickLvl]);
        const double outG = dbToGain (p[level]) * 1.0;

        fenvE.set (p[fa], p[fd], p[fs] / 100.0, p[fr]);
        aenvE.set (p[aa], p[ad], p[as] / 100.0, p[ar]);

        const double coupleK = std::pow (std::clamp (p[couple] * e, 0.0, 100.0) / 100.0, 2.0) * 300.0;
        const double recovC = std::exp (-1.0 / (std::max (10.0, (double) p[recov]) * 0.001 * sr));
        const double pumpC = std::exp (-1.0 / (std::max (20.0, (double) p[pumpMs]) * 0.001 * sr));
        const double diveC = std::exp (-1.0 / (0.07 * sr));
        const double clapC = std::exp (-1.0 / (0.04 * sr));
        const double kickEnvC = std::exp (-1.0 / (std::max (30.0, (double) p[kickDecay]) * 0.001 * sr));
        const double kickPitchC = std::exp (-1.0 / (0.022 * sr));
        const double velG = 1.0 - p[velamp] / 100.0 + p[velamp] / 100.0 * vel;
        const auto& st = sinTab();
        const double trajT = std::max (10.0, (double) p[trajMs]) * 0.001 * sr;
        const int phraseBars = std::clamp ((int) p[phrase], 1, 32);
        const double scr = std::clamp (p[scream] / 100.0, 0.0, 1.0);
        const double phraseBeats = 4.0 * phraseBars;
        const double riseK = p[rise] / 100.0, riseD = p[driveRise] / 100.0;
        const int curveT = std::clamp ((int) p[curve], 0, 2);
        const int cDiv = std::clamp ((int) p[screamDiv], 1, 6);
        const int tLoop = std::clamp ((int) p[trajLoop], 0, 2), fT = std::clamp ((int) p[fType], 0, 7);
        const double dMixV = std::clamp (p[dMix] / 100.0, 0.0, 1.0);
        const bool toneOn = p[dTone] < 17900.0f, lowOn = p[dLow] > 20.0f;
        const double aTone = toneOn ? 1.0 - std::exp (-kTwoPi * p[dTone] / sr) : 1.0;
        const double aLow = lowOn ? 1.0 - std::exp (-kTwoPi * p[dLow] / sr) : 0.0;
        const double wdC = std::min (1.0, p[drive] / 100.0 * 3.0);   // dosage de « Onde tournante » par la distorsion de base

        const auto fireKick = [&]
        {
            kickAge = 0.0; kickPh = 0.0;
            pumpEnv = 1.0; diveEnv = 1.0; clapEnv = 1.0; scatter = 1.0;
            // dispersion : les phases de l'essaim sont déplacées au hasard
            const double d = p[disp] / 100.0;
            for (int k = 0; k < M; ++k) ph[(size_t) k] += (hash01 (rngKick += 2654435761u) - 0.5) * d;
        };
        // 12 déc. (soir, retour d'essai) : le kick part DÈS L'APPUI. Lecture arrêtée : le temps démarre sur l'appui.
        // Lecture en cours : appui dans les 3/4 du temps → coup tout de suite ; dans le dernier quart → le coup
        // tombe sur le temps qui arrive. Il ne joue que tant qu'une touche est tenue (relâchée : plus de coup).
        if (firstPress)
        {
            firstPress = false;
            if (unison) for (int k = 0; k < M; ++k) ph[(size_t) k] = hash01 (rngKick += 2654435761u);   // phases libres
            if (! isPlaying) beat = 0.0;
            const long bi0 = (long) std::floor (beat);
            const double fr = beat - (double) bi0;
            lastBeatInt = bi0;
            if ((! isPlaying || fr < 0.75) && (kp == 1 || (kp == 2 && (bi0 & 1) == 0))) fireKick();
        }

        bool any = aenvE.isActive();
        for (int i = 0; i < n; ++i)
        {
            if (running) beat += dBeat;
            // --- kick : un coup à chaque temps entier (ou un sur deux), touche tenue
            const long bi = (long) std::floor (beat);
            if (running && bi != lastBeatInt)
            {
                lastBeatInt = bi;
                if (heldN > 0 && (kp == 1 || (kp == 2 && (bi & 1) == 0))) fireKick();
            }
            kickAge += 1.0;
            pumpEnv *= pumpC; diveEnv *= diveC; clapEnv *= clapC; scatter *= recovC;

            // --- hauteur : portamento, trajectoire, plongée, courbure
            pitch += (target - pitch) * glideCoef;
            sinceStart += 1.0;
            double tu = sinceStart / trajT; std::uint32_t tseed = trajSeed;
            if (tLoop > 0)
            {
                const double cy = std::floor (tu); tu -= cy;
                tseed += (std::uint32_t) cy * 977u;
                if (tLoop == 2 && (((std::int64_t) cy) & 1)) tu = 1.0 - tu;   // aller-retour
            }
            const double sem = pitch + p[tune] + bendSemi + trajectory ((int) p[traj], p[trajAmt], tu, tseed) - p[dive] * diveEnv;
            const double f0 = noteHz (sem);

            // --- forme d'onde : reconstruite toutes les 64 échantillons, fondue de l'ancienne à la nouvelle
            const double sweepNow = std::fmod (beat, phraseBeats) / phraseBeats;
            if (updCount == 0)
            {
                // 12 déc. (nuit) : au-delà de 12 orbites par seconde, les orbites sont calculées à chaque
                // échantillon (modulation à vitesse audio : bandes latérales, sons métalliques, qui déchirent)
                const double swN = std::sin (kPi * sweepNow);
                const double baseHz = p[orbRate] * e * std::pow (2.0, p[orbAccel] * swN * swN) * std::max (40.0, bpm) / 60.0;
                const bool wantFast = baseHz > 12.0 && p[orbDepth] > 0.5f;
                curM = M;
                if (wantFast)
                {
                    if (! fastOrb) for (int k = 1; k <= soleil::maxHarm; ++k) fOph[(size_t) k] = fRk[(size_t) k] * beat + 0.37 * k;
                    fastOrb = true; updN = 32;
                    buildTable (tabB, p, f0, e, updN, sweepNow, true);
                }
                else
                {
                    if (fastOrb) { fastOrb = false; buildTable (tabB, p, f0, e, updN, sweepNow); }
                    tabA = tabB;
                // plus les orbites sont rapides, plus la forme d'onde est reconstruite souvent (16 échantillons au plus serré)
                const double orbHz = p[orbRate] * e * std::pow (2.0, (double) p[orbAccel]) * 4.0 * std::max (40.0, bpm) / 60.0 * (p[orbMode] > 0.5f ? 1.0 : 1.0 + 0.0);
                updN = std::clamp ((int) (sr / (8.0 * std::max (1.0, orbHz))) / 8 * 8, lastBins > 28 ? 32 : 16, updEvery);
                buildTable (tabB, p, f0, e, updN, sweepNow);
                }
            }
            const float xf = (float) updCount / (float) updN;
            float effA[64];
            if (fastOrb)
            {
                float gk[soleil::maxHarm + 1];
                for (int k = 1; k <= fH; ++k)
                {
                    fOph[(size_t) k] += fRk[(size_t) k] * dBeatS;
                    gk[k] = (float) orbitGain (orbitValue (fShape, fOph[(size_t) k], k), fDepth, fEcl);
                }
                for (int q = 0; q < fN; ++q) effA[q] = fAmp[(size_t) q] * gk[fRank[(size_t) q]];
            }
            if (++updCount >= updN) updCount = 0;

            // --- essaim couplé (champ moyen)
            double C = 0.0, S = 0.0;
            float cs[maxSwarm], sn[maxSwarm];
            for (int k = 0; k < M; ++k)
            {
                const double a = ph[(size_t) k] - std::floor (ph[(size_t) k]);
                sn[k] = (float) fastSin2Pi (a); cs[k] = (float) fastSin2Pi (a + 0.25);
                C += cs[k]; S += sn[k];
            }
            const double kSweep = (1.0 - riseK) + riseK * (0.0125 + 0.9875 * sweepNow * sweepNow);
            const double Keff = unison ? 0.0 : coupleK * kSweep * (1.0 - scatter * (p[disp] / 100.0));
            const double invM = 1.0 / M;
            double sumL = 0.0, sumR = 0.0;
            const double wide = p[spread] / 100.0 * (unison ? 1.0 : 0.7);
            for (int k = 0; k < M; ++k)
            {
                // unisson large : voix alternées gauche / droite, désaccord ×1,6 réparti comme une super-scie
                const double rel0 = M > 1 ? (2.0 * k / (M - 1) - 1.0) : 0.0;
                const double rel = unison ? rel0 * (0.55 + 0.45 * std::abs (rel0)) * 1.6 : rel0;
                const double fk = f0 * (1.0 + rel * p[radius] / 1200.0 * 0.6931 + 0.0004 * (hash01 ((std::uint32_t) k * 31u + 7u) - 0.5));
                double dph = fk / sr;
                if (M > 1) dph += Keff * (S * cs[k] - C * sn[k]) * invM / sr;
                ph[(size_t) k] += dph;
                if (ph[(size_t) k] >= 1.0e6) ph[(size_t) k] -= 1.0e6;
                const double a = ph[(size_t) k] - std::floor (ph[(size_t) k]);
                double s;
                if (fastOrb) { float acc = 0.0f; for (int q = 0; q < fN; ++q) acc += effA[q] * sinFine (fBin[(size_t) q] * a); s = acc; }
                else s = (double) readTab (tabA, a) * (1.0 - xf) + (double) readTab (tabB, a) * xf;
                const double pan = unison ? ((k & 1) ? 1.0 : -1.0) * std::min (1.0, std::abs (rel0) + 0.35) * wide : rel * wide;
                sumL += s * (pan > 0.0 ? 1.0 - pan : 1.0);
                sumR += s * (pan < 0.0 ? 1.0 + pan : 1.0);
            }
            const double sc = 1.0 / std::sqrt ((double) M);
            double xl = sumL * sc, xr = sumR * sc;

            // --- filtre passe-bas (coupure et résonance, enveloppe)
            const double fe = fenvE.next();
            const double fc = std::clamp ((double) p[cutoff] * fastExp2 (p[fenv] / 100.0 * fe * 4.0 + (sem - 60.0) / 12.0 * p[fKey] / 100.0), 30.0, 0.45 * sr);
            const double rs = std::clamp (p[reso] / 100.0, 0.0, 0.97);
            if (fT <= 4)
            {
                const auto ol = fL.process (xl, fc, rs, sr), orr = fR.process (xr, fc, rs, sr);
                switch (fT)
                {
                    case 1: xl = fL2.process (ol.low, fc, rs * 0.5, sr).low; xr = fR2.process (orr.low, fc, rs * 0.5, sr).low; break;
                    case 2: xl = ol.high; xr = orr.high; break;
                    case 3: xl = ol.band * 1.5; xr = orr.band * 1.5; break;
                    case 4: xl = ol.low + ol.high; xr = orr.low + orr.high; break;
                    default: xl = ol.low; xr = orr.low; break;
                }
            }
            else if (fT <= 6)
            {
                // peigne accordé sur la coupure : retour + (creux entre les dents) ou − (son creux, nasal)
                const double d = std::clamp (sr / fc, 2.0, (double) combSize - 4.0);
                double pos = (double) combW - d; if (pos < 0.0) pos += combSize;
                const int i0 = (int) pos; const double fr0 = pos - i0;
                const auto at = [this] (int ix, int ch) { return (double) comb[(size_t) (((ix) & (combSize - 1)) * 2 + ch)]; };
                const double fb = (fT == 5 ? 1.0 : -1.0) * (0.3 + 0.65 * rs);
                const double yl = xl + fb * (at (i0, 0) * (1.0 - fr0) + at (i0 + 1, 0) * fr0);
                const double yr = xr + fb * (at (i0, 1) * (1.0 - fr0) + at (i0 + 1, 1) * fr0);
                comb[(size_t) (combW * 2)] = (float) fastTanh (yl); comb[(size_t) (combW * 2 + 1)] = (float) fastTanh (yr);
                combW = (combW + 1) & (combSize - 1);
                xl = yl * 0.6; xr = yr * 0.6;
            }
            else
            {
                // voyelles A E I O U : la coupure fait glisser d'une voyelle à l'autre, la résonance resserre
                static constexpr double F1[5] { 730, 530, 270, 570, 300 }, F2[5] { 1090, 1840, 2290, 840, 870 };
                const double t = std::clamp (std::log (fc / 40.0) / std::log (18000.0 / 40.0), 0.0, 1.0) * 4.0;
                const int v0 = std::min (3, (int) t); const double vf = t - v0;
                const double f1 = F1[v0] + (F1[v0 + 1] - F1[v0]) * vf, f2 = F2[v0] + (F2[v0 + 1] - F2[v0]) * vf;
                const double q = 0.55 + 0.4 * rs;
                xl = (fV1L.process (xl, f1, q, sr).band + 0.7 * fV2L.process (xl, f2, q, sr).band) * 1.6;
                xr = (fV1R.process (xr, f1, q, sr).band + 0.7 * fV2R.process (xr, f2, q, sr).band) * 1.6;
            }

            // --- courbe tournante (trois courbes : mélange doux / replié, onde tournante, douce)
            //     12 déc. (soir) : graves propres (sous la fréquence choisie, la basse ne passe pas dans la courbe),
            //     calcul à fréquence double (moins de repliement : son moins brouillon), tonalité, mélange
            const double th = kTwoPi * (p[rot] * e) * beat;
            const double riseDv = (1.0 - riseD) + riseD * sweepNow;
            const double dd = std::clamp (p[drive] / 100.0 * e * riseDv + p[clap] / 100.0 * clapEnv * 0.7, 0.0, 1.5);
            const double bs = p[bias] / 100.0 * 0.6 * std::cos (th), b0 = fastTanh (bs);
            const bool shaping = curveT == 1 ? wdC > 1.0e-4 : dd > 1.0e-4;
            if (shaping)
            {
                double io[2] { xl, xr };
                for (int c = 0; c < 2; ++c)
                {
                    const double in = io[c];
                    double low = 0.0, hi = in;
                    if (lowOn) { lowS[(size_t) c] += (in - lowS[(size_t) c]) * aLow; low = lowS[(size_t) c]; hi = in - low; }
                    const double mid = 0.5 * (prevIn[(size_t) c] + hi);
                    const double s1 = shapeOne (mid, curveT, dd, th, wdC, bs, b0), s2 = shapeOne (hi, curveT, dd, th, wdC, bs, b0);
                    double y = 0.25 * prevSh[(size_t) c] + 0.5 * s1 + 0.25 * s2;
                    prevIn[(size_t) c] = hi; prevSh[(size_t) c] = s2;
                    if (toneOn) { toneS[(size_t) c] += (y - toneS[(size_t) c]) * aTone; y = toneS[(size_t) c]; }
                    y += low;
                    io[c] = in * (1.0 - dMixV) + y * dMixV;
                }
                xl = io[0]; xr = io[1];
            }
            else { prevIn[0] = xl; prevIn[1] = xr; prevSh[0] = xl; prevSh[1] = xr; }

            // --- boucle de cri : peigne accordé sur la note (1 à 6 périodes de retard) ; 0,45 du retour au repos,
            //     0,93 pendant les deux derniers temps de la phrase
            if (scr > 0.0)
            {
                const double into = std::clamp ((sweepNow * phraseBeats - (phraseBeats - 2.0)) / 2.0, 0.0, 1.0);
                const double d = std::clamp ((double) cDiv * sr / std::max (30.0, f0), 8.0, (double) criSize - 4.0);
                double pos = (double) criW - d; if (pos < 0.0) pos += criSize;
                const int i0 = (int) pos; const double fr0 = pos - i0;
                const auto at = [this] (int ix, int c) { return (double) cri[(size_t) (((ix) & (criSize - 1)) * 2 + c)]; };
                const double yl = at (i0, 0) * (1.0 - fr0) + at (i0 + 1, 0) * fr0;
                const double yr = at (i0, 1) * (1.0 - fr0) + at (i0 + 1, 1) * fr0;
                const double fb = scr * (0.45 + 0.48 * into);
                const double ol = fastTanh (1.6 * (xl + fb * yl)), orr = fastTanh (1.6 * (xr + fb * yr));
                cri[(size_t) (criW * 2)] = (float) ol; cri[(size_t) (criW * 2 + 1)] = (float) orr;
                criW = (criW + 1) & (criSize - 1);
                xl = ol; xr = orr;
                criTail = (int) (sr * 0.5);
            }
            else if (criTail > 0) --criTail;

            // --- volume : enveloppe, vélocité, pompage
            const double ae = aenvE.next();
            const double duck = 1.0 - p[pump] / 100.0 * pumpEnv;
            const double amp = ae * velG * duck * outG;
            double yl = xl * amp, yr = xr * amp;

            // --- kick interne (hors pompage et hors distorsion)
            if (p[kickOn] > 0.5f && kickAge < sr * 1.2)
            {
                const double a = kickAge;
                const double fk = p[kickFreq] * (1.0 + 3.0 * std::exp (-a / (0.022 * sr)));
                kickPh += fk / sr; kickPh -= std::floor (kickPh);
                double ks = fastSin2Pi (kickPh) * std::exp (-a / (std::max (30.0, (double) p[kickDecay]) * 0.001 * sr));
                const double kd = 1.0 + 6.0 * p[kickDrive] / 100.0;
                ks = fastTanh (ks * kd) / std::sqrt (kd * 0.5 + 0.5) * kickG;
                yl += ks; yr += ks;
            }
            (void) kickEnvC; (void) kickPitchC; (void) st;

            // --- anti-continu et limite douce
            const double ol2 = yl - dcLx + 0.995 * dcL; dcLx = yl; dcL = ol2;
            const double or2 = yr - dcRx + 0.995 * dcR; dcRx = yr; dcR = or2;
            L[i] += (float) fastTanh (ol2); R[i] += (float) fastTanh (or2);
            if (std::abs (ol2) + std::abs (or2) > 1.0e-5) any = true;
        }
        (void) fenvStart;
        tail = (any || (p[kickOn] > 0.5f && kickAge < sr * 1.2) || criTail > 0) ? (int) (sr * 0.3 / std::max (1, n)) + 2 : (tail > 0 ? tail - 1 : 0);
    }

    double sr = 48000.0, bpm = 120.0, beat = 0.0, bend = 0.0, bendT = 0.0, sinceStart = 1.0e9;
    double pitch = 60.0, target = 60.0, kickAge = 1.0e9, kickPh = 0.0;
    double pumpEnv = 0.0, diveEnv = 0.0, clapEnv = 0.0, scatter = 0.0;
    double dcL = 0.0, dcR = 0.0, dcLx = 0.0, dcRx = 0.0;
    float vel = 1.0f;
    long lastBeatInt = -1;
    int heldN = 0, pbRange = -1, updCount = 0, criW = 0, criTail = 0, tail = 0;
    std::uint32_t rngKick = 0x50EDu, trajSeed = 0x77u;
    bool glideOn = false, pitchSet = false, isPlaying = false, fenvStart = false;
    std::array<int, 16> held {};
    std::array<double, soleil::maxSwarm> ph {};
    std::array<double, soleil::maxHarm + 1> orbPh {};
    double lastSweep = 0.0;
    int updN = 64;
    std::array<float, soleil::tabN> tabA {}, tabB {};
    std::array<float, criSize * 2> cri {};
    StateFilter fL, fR, fL2, fR2, fV1L, fV2L, fV1R, fV2R;
    static constexpr int combSize = 4096;
    std::array<float, combSize * 2> comb {};
    int combW = 0, lastBins = 24, nParams = 0;
    std::array<double, 2> lowS {}, toneS {}, prevIn {}, prevSh {};
    bool firstPress = false, fastOrb = false;
    std::array<double, soleil::maxHarm + 1> fOph {}, fRk {};
    std::array<int, 64> fBin {}, fRank {};
    std::array<float, 64> fAmp {};
    int fN = 0, fH = 0, fShape = 0, curM = 1;
    double fDepth = 0.0, fEcl = 0.0;
    ModHub<1> hub;
    const float* hubParams = nullptr;
    std::array<float, instrumentSlots> chaosP {};
    soleil::Env fenvE, aenvE;
    orbi::MelodicHost orbiHost;
};

} // namespace grv::instruments
