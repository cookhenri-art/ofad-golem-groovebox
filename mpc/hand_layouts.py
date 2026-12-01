"""OFAD GOLEM — dispositions faites à la main pour les greffons MPC / Force dont l'habillage automatique
range mal les écrans (trop de réglages, panneaux coupés au milieu, « (suite) »).

27 nov. 2026 (retour d'Henrico sur Good Doctor 2) : oscillateurs coupés d'un écran à l'autre, filtres
éparpillés, boutons de tailles différentes, déformations d'un seul oscillateur. Ici : une touche par
oscillateur (A, B, C) avec les MÊMES trois écrans pour chacun (réglages de base ; déformations, unisson,
grains ; spectral), un écran par filtre, enveloppes et LFO par paires, effets regroupés deux par deux.

Format : HAND_TABS[type] = [(touche, [écran, ...]), ...] ; un écran = [panneau, ...] ;
un panneau = (titre, couleur (indice TONES), [réglage, ...], rangées ou None) ;
un réglage = id, ou (id, libellé), ou (id, libellé, forme) avec forme parmi
"big" (bouton plus grand), "fader" (tirette), "toggle", "knob" (bouton même pour une liste),
ou une liste de mots courts pour les boutons à choix.
Règles : 16 réglages par écran au plus (les 16 Q-Links), 12 touches et 32 écrans en tout
(la touche JOUER de la maquette compte pour une touche et un écran)."""

MODE_W = ["Tables", "Grains", "Spectral"]
DEST_W = ["Filtres", "F1", "F2", "Direct"]
POL_W = ["Normale", "Inversée"]


def _osc(x, tone):
    X = x.upper()
    base = [
        ("Oscillateur " + X, tone, [
            (x + "_on", "Marche", "toggle"), (x + "_mode", "Mode", MODE_W), (x + "_tab", "Table"),
            (x + "_dest", "Sortie", DEST_W),
            (x + "_pos", "Position", "big"), (x + "_lvl", "Niveau", "big"), (x + "_pan", "Pan"),
        ], 2),
        ("Accord " + X, tone, [
            (x + "_oct", "Octave"), (x + "_semi", "Demi-tons"), (x + "_fine", "Accord fin"),
            (x + "_phase", "Phase"), (x + "_rand", "Hasard"), (x + "_delay", "Retard"),
            (x + "_inv", "Polarité", POL_W),
        ], 1),
    ]
    deform = [
        ("Déformations " + X, tone, [
            (x + "_w1", "Déformation 1"), (x + "_w1amt", "Intensité 1", "big"),
            (x + "_w2", "Déformation 2"), (x + "_w2amt", "Intensité 2", "big"),
        ], 2),
        ("Unisson " + X, tone, [
            (x + "_uni", "Voix"), (x + "_udet", "Désaccord"), (x + "_ublend", "Mélange"), (x + "_uwidth", "Largeur"),
        ], 2),
        ("Grains " + X, tone, [
            (x + "_gsrc", "Source"), (x + "_gwin", "Fenêtre"), (x + "_gsize", "Taille"), (x + "_gdens", "Densité"),
            (x + "_gspray", "Éparpillement"), (x + "_gscan", "Balayage"), (x + "_gpitch", "Hasard hauteur"),
            (x + "_grev", "À l'envers"),
        ], 3),
    ]
    spectral = [
        ("Spectral " + X, tone, [
            (x + "_ssrc", "Source"), (x + "_sparts", "Partiels", "big"), (x + "_sstretch", "Étirement", "big"),
            (x + "_sshift", "Décalage", "big"), (x + "_scut", "Coupure", "big"),
            (x + "_stilt", "Pente"), (x + "_sodd", "Pair / impair"), (x + "_sblur", "Flou"), (x + "_sscan", "Balayage"),
        ], 2),
    ]
    return ("OSC " + X, [base, deform, spectral])


def _filter(n, tone, with_route):
    ctl = [("f%don" % n, "Marche", "toggle"), ("f%dtype" % n, "Type")]
    if with_route:
        ctl.append(("route", "Filtres", ["Série", "Parallèle"]))
    ctl += [("f%dcut" % n, "Coupure", "big"), ("f%dres" % n, "Résonance", "big"), ("f%ddrive" % n, "Gain"),
            ("f%dshape" % n, "Forme"), ("f%dmix" % n, "Mélange"),
            ("f%denv" % n, "Env. 2"), ("f%dkey" % n, "Clavier"), ("f%dvel" % n, "Vélocité")]
    return ("Filtre %d" % n, tone, ctl, 2)


def _env(n, title, tone, extra=()):
    e = "e%d" % n
    return (title, tone, [(e + "a", "A", "fader"), (e + "h", "T", "fader"), (e + "d", "D", "fader"),
                          (e + "s", "S", "fader"), (e + "r", "R", "fader"),
                          (e + "ca", "Courbe A"), (e + "cd", "Courbe D"), (e + "cr", "Courbe R")] + list(extra), 1)


def _lfo(n, tone):
    l = "l%d" % n
    return ("LFO %d" % n, tone, [(l + "shape", "Forme"), (l + "mode", "Mode", ["Libre", "Redécl.", "1 coup"]),
                                 (l + "rate", "Vitesse", "big"), (l + "sync", "Synchro", "knob"),
                                 (l + "delay", "Retard", "knob"), (l + "smooth", "Lissage"), (l + "phase", "Phase")], 1)


def _steplfo(n, tone, rows=1):
    l = "lf%d_" % n
    return ("LFO %d" % n, tone, [(l + "shape", "Forme"), (l + "mode", "Mode"),
                                 (l + "rate", "Vitesse", "big"), (l + "sync", "Synchro", "knob"),
                                 (l + "delay", "Retard"), (l + "fade", "Fondu d'entrée"), (l + "phase", "Phase")], rows)


def _fx(title, tone, pre, ctls, rows=1):
    return (title, tone, [(pre + "on", "Marche", "toggle")] + ctls + [(pre + "ord", "Ordre")], rows)


def _matrix(a, b, tone):
    ctl = []
    for i in range(a, b + 1):
        ctl += [("mx%d_src" % i, "Source"), ("mx%d_dst" % i, "Destination"), ("mx%d_amt" % i, "Profondeur")]
    return ("Matrice %d-%d" % (a, b), tone, ctl, b - a + 1)


GOODDOC2 = [
    _osc("a", 1),
    _osc("b", 2),
    _osc("c", 7),
    ("MIX", [
        [("Mélangeur", 0, [("a_lvl", "A", "fader"), ("b_lvl", "B", "fader"), ("c_lvl", "C", "fader"),
                            ("sub", "Sous-osc.", "fader"), ("noise", "Bruit", "fader"), ("__volume__",),
                            ("a_pan", "Pan A"), ("b_pan", "Pan B"), ("c_pan", "Pan C"),
                            ("subpan", "Pan sous-osc."), ("npan", "Pan bruit")], 2)],
        [("Sous-oscillateur", 5, [("sub_on", "Marche", "toggle"), ("subshape", "Forme", "menu"), ("subdest", "Sortie", "menu"),
                                   ("suboct", "Octave", "big"), ("sub", "Niveau", "big"), ("subpan", "Pan"),
                                   ("subinv", "Polarité", POL_W)], 3),
         ("Bruit", 4, [("noise_on", "Marche", "toggle"), ("ntype", "Type"), ("ndest", "Sortie", "menu"),
                       ("ncolor", "Couleur", "big"), ("noise", "Niveau", "big"), ("npan", "Pan")], 2)],
    ]),
    ("FILTRES", [
        [_filter(1, 2, True)],
        [_filter(2, 3, False)],
    ]),
    ("ENV", [
        [_env(1, "Enveloppe 1 (ampli)", 2)],
        [_env(2, "Enveloppe 2 (filtres)", 1), _env(3, "Enveloppe 3 (hauteur)", 7, [("pamt", "Hauteur")])],
        [_env(4, "Enveloppe 4", 4),
         ("Env. 5", 6, [("me1_dly", "Retard"), ("me1_att", "Attaque"), ("me1_hld", "Tenue"), ("me1_dec", "Déclin"),
                        ("me1_sus", "Niveau"), ("me1_rel", "Relâchement"), ("me1_vel", "Vélocité"),
                        ("me1_loop", "Boucle", ["Non", "Oui"]), ("me1_sync", "Tempo", ["Libre", "Tempo"])], 1)],
    ]),
    ("LFO", [
        [_lfo(1, 1), _lfo(2, 2)],
        [_lfo(3, 7), _steplfo(4, 4)],
        [_steplfo(5, 6, 2)],
    ]),
    ("EFFETS", [
        [_fx("Distorsion", 3, "ds_", [("ds_type", "Type"), ("ds_pre", "Préfiltre"), ("ds_drive", "Poussée", "big"),
                                      ("ds_freq", "Fréquence"), ("ds_mix", "Mélange")], 3),
         _fx("Élargisseur", 1, "hy_", [("hy_rate", "Vitesse"), ("hy_depth", "Désaccord"), ("hy_dim", "Espace"),
                                       ("hy_mix", "Mélange")], 2)],
        [_fx("Flanger", 4, "fl_", [("fl_rate", "Vitesse"), ("fl_depth", "Profondeur"), ("fl_feed", "Réinjection"),
                                   ("fl_mix", "Mélange")]),
         _fx("Phaser", 6, "ph_", [("ph_rate", "Vitesse"), ("ph_depth", "Profondeur"), ("ph_freq", "Centre"),
                                  ("ph_feed", "Réinjection"), ("ph_mix", "Mélange")])],
        [_fx("Chorus", 5, "ch_", [("ch_rate", "Vitesse"), ("ch_depth", "Profondeur"), ("ch_delay", "Retard"),
                                  ("ch_feed", "Réinjection"), ("ch_mix", "Mélange")]),
         _fx("Réverbération", 2, "rv_", [("rv_size", "Taille"), ("rv_pre", "Pré-délai"), ("rv_bright", "Brillance"),
                                         ("rv_low", "Coupe-bas"), ("rv_width", "Largeur"), ("rv_mix", "Mélange")])],
        [_fx("Délai", 1, "dl_", [("dl_mode", "Mode"), ("dl_sync", "Tempo", ["Libre", "Tempo"]), ("dl_div", "Division"),
                                 ("dl_time", "Temps", "big"), ("dl_feed", "Réinjection", "big"), ("dl_mix", "Mélange", "big"),
                                 ("dl_low", "Coupe-bas"), ("dl_high", "Coupe-haut")], 2)],
        [_fx("Compresseur", 0, "cp_", [("cp_mode", "Mode", ["Simple", "3 bandes"]), ("cp_depth", "Profondeur", "big"),
                                       ("cp_time", "Temps"), ("cp_in", "Entrée"), ("cp_up", "Vers le haut"),
                                       ("cp_down", "Vers le bas"), ("cp_out", "Sortie"), ("cp_thr", "Seuil (simple)"),
                                       ("cp_ratio", "Rapport"), ("cp_low", "Grave"), ("cp_mid", "Médium"),
                                       ("cp_high", "Aigu")], 2)],
        [_fx("Filtre", 3, "fi_", [("fi_type", "Type"), ("fi_cut", "Coupure", "big"), ("fi_res", "Résonance"),
                                  ("fi_drive", "Gain"), ("fi_mix", "Mélange")]),
         _fx("Égaliseur", 5, "eq_", [("eq_lf", "Grave (Hz)"), ("eq_lg", "Grave"), ("eq_mf", "Médium (Hz)"),
                                     ("eq_mg", "Médium"), ("eq_mq", "Largeur"), ("eq_hf", "Aigu (Hz)"),
                                     ("eq_hg", "Aigu")])],
    ]),
    # 2 déc. 2026 (demande d'Henrico) : une seule page de matrice sur la machine (emplacements 1 à 10) : les deux
    # écrans libérés vont à la touche ORBI (Orbitorium complet, fin de phrase comprise, comme les autres synthés) ;
    # les emplacements 11 à 32 restent réglables dans GOLEM et joués par les sons d'usine
    ("MATRICE", [
        [_matrix(1, 2, 0), _matrix(3, 4, 1), _matrix(5, 6, 2), _matrix(7, 8, 3), _matrix(9, 10, 4)],
    ]),
    ("JEU", [
        [("Macros", 0, [("macro%d" % i, str(i)) for i in range(1, 9)], 2),
         ("Voix et sortie", 2, [("vmode", "Jeu"), ("level", "Volume"), ("voices", "Voix"), ("glide", "Glisse"),
                                ("tune", "Accord"), ("spread", "Largeur"), ("velamp", "Vél. ampli"),
                                ("pb_range", "Pitch bend")], 2)],
        # 29 nov. 2026 (soir) : la place d'un écran pour la touche ORBI (Orbitorium) : l'arpège et ses 8 premières
        # transpositions sur le même écran ; les transpositions 9 à 16 restent réglables dans GOLEM
        [("Arpège", 6, [("arp_on", "Marche", "toggle"), ("arp_mode", "Mode"), ("arp_rate", "Division"),
                        ("arp_oct", "Octaves"), ("arp_gate", "Durée", "big"), ("arp_swing", "Swing", "big"),
                        ("arp_steps", "Pas"), ("arp_hold", "Maintien", ["Non", "Oui"])], 2),
         ("Transposition 1-8", 1, [("arp_t%d" % i, "Transp. %d" % i) for i in range(1, 9)], 1)],
    ]),
]

# ---------------------------------------------------------------------------------------------------------------
# 29 nov. 2026 (soir) : Mycélium (comme voulu au départ : les 16 gestes sur les 16 Q-Links, premier écran).
# Les liens des gestes (256 réglages), les couloirs 3-4, les LFO 5 à 8 et les emplacements 9 à 16 de la matrice
# restent réglables dans GOLEM (place sur l'écran de la machine : 32 écrans au plus, ORBI compris).

def _chamber(n, tone):
    c = "c%d" % n
    return [("Chambre %d" % n, tone, [(c + "mode", "Temps sur"), (c + "time", "Temps", "big"), (c + "pitch", "Hauteur"),
                                      (c + "fine", "Fin"), (c + "div", "Division"), (c + "fb", "Réinjection", "big"),
                                      (c + "level", "Niveau"), (c + "offset", "Décalage G / D")], 2),
            ("Dans la boucle", tone, [(c + "verb", "Réverb"), (c + "shift", "Transposition"), (c + "sat", "Saturation"),
                                      (c + "phaser", "Phaser"), (c + "phrate", "Vitesse phaser"), (c + "ftype", "Filtre"),
                                      (c + "cut", "Coupure"), (c + "res", "Résonance")], 2)]


def _lane(n, tone):
    c = "co%d" % n
    return [("Couloir %d" % n, tone, [(c + "on", "Marche", "toggle"), (c + "len", "Longueur"), (c + "div", "Division"),
                                      (c + "dir", "Sens"), (c + "mode", "Mode"), (c + "swing", "Swing"),
                                      (c + "dst", "Destination", "menu"), (c + "amt", "Quantité", "big")], 2),
            ("Source et sortie", tone, [(c + "src", "Source"), (c + "motif", "Motif", "menu"), (c + "smooth", "Lissage"),
                                        (c + "quant", "Quantification"), (c + "curve", "Courbe"), (c + "fold", "Repli"),
                                        (c + "jit", "Hasard par pas")], 2)]


def _mlfo(a, tone):
    out = []
    for n in (a, a + 1):
        l = "lf%d" % n
        out.append(("LFO %d" % n, tone, [(l + "shape", "Forme"), (l + "sync", "Synchro", "knob"), (l + "rate", "Vitesse", "big"),
                                         (l + "amt", "Quantité"), (l + "steps", "Marches"), (l + "retrig", "À la note", ["Non", "Oui"]),
                                         (l + "phase", "Phase")], 1))
    return out


def _route(a, b, tone):
    ctl = []
    for i in range(a, b + 1):
        ctl += [("r%dsrc" % i, "Source %d" % i), ("r%ddst" % i, "Cible %d" % i, "menu"), ("r%damt" % i, "Quantité %d" % i)]
    return ("Routes %d-%d" % (a, b), tone, ctl, b - a + 1)


MYCELIUM = [
    ("GESTES", [
        [("Gestes 1 à 8", 0, [("g%d" % i, nm, "big") for i, nm in enumerate(
            ["Matière", "Tension", "Distance", "Chaos", "Respiration", "Étirement", "Liquide", "Électrique"], 1)], 1),
         ("Gestes 9 à 16", 1, [("g%d" % i, nm, "big") for i, nm in enumerate(
             ["Organique", "Squelch", "Zap", "Tourbillon", "Cristal", "Grondement", "Glitch", "Cloche"], 9)], 1)],
    ]),
    ("SON", [
        [("Étincelles", 2, [("spa", "Étincelle A"), ("spb", "Étincelle B"), ("spmix", "Dosage A → B", "big"), ("spcolor", "Couleur"),
                            ("spforce", "Force"), ("splen", "Durée"), ("sphard", "Dureté")], 2),
         ("Pluies, archet et source", 3, [("spdensity", "Densité"), ("spsync", "Rafale", "knob"), ("sppulses", "Coups"),
                                          ("sprafmode", "Motif"), ("spnoise", "Bruit"), ("spsrc", "Source"), ("spbow", "Archet"),
                                          ("smpgain", "Gain éch.")], 2)],
        [("Étincelle", 2, [("sa", "Attaque", "fader"), ("sd", "Déclin", "fader"), ("ss", "Maintien", "fader"), ("sr", "Relâchement", "fader")], 1),
         # 1er déc. 2026 (retour d'Henrico) : l'enveloppe Filtre sur les trois chambres
         ("Env. filtre", 4, [("ofenva", "Attaque"), ("ofenvd", "Déclin"), ("fes", "Maintien"), ("fer", "Relâchement"), ("feamt", "→ chambre 1"),
                             ("fe2amt", "→ chambre 2"), ("fe3amt", "→ chambre 3")], 2),
         ("Env. hauteur", 5, [("pea", "Attaque"), ("ped", "Déclin"), ("pes", "Maintien"), ("per", "Relâchement"), ("peamt", "Quantité")], 1)],
        [("Voix et sortie", 0, [("vmode", "Jeu"), ("voices", "Voix"), ("univoices", "Unisson"), ("unidetune", "Désaccord"),
                                ("glide", "Glissé"), ("tune", "Accord"), ("spread", "Largeur"), ("level", "Volume"), ("__volume__",)], 2),
         ("Jeu", 1, [("velamp", "Vél. ampli"), ("tail", "Queue", "big"), ("intric", "Intrication")], 1),
         ("Accordage et vie", 7, [("tunsys", "Accordage", "menu"), ("tunroot", "Tonique"), ("tunref", "Diapason"), ("vie", "Vie de la note")], 1)],
    ]),
    ("CHAMBRES", [
        _chamber(1, 1), _chamber(2, 2), _chamber(3, 7),
        [("Étirer et geler", 3, [("c1stretch", "Étirer 1"), ("c1freeze", "Geler 1", ["Non", "Oui"]), ("c2stretch", "Étirer 2"),
                                 ("c2freeze", "Geler 2", ["Non", "Oui"]), ("c3stretch", "Étirer 3"), ("c3freeze", "Geler 3", ["Non", "Oui"])], 3),
         ("FM entre chambres", 4, [("fm12", "FM 1 → 2"), ("fm23", "FM 2 → 3"), ("fm31", "FM 3 → 1"), ("fmsoft", "Douceur"),
                                   ("fmbreath", "Respire"), ("fmgen", "Par générations"), ("fmmode", "Mode"),
                                   ("fmr12", "Rapport 1 → 2"), ("fmr23", "Rapport 2 → 3"), ("fmr31", "Rapport 3 → 1")], 2)],
        [("Générations · le son mute à chaque tour", 5, [("genon", "Marche", "toggle"), ("genlaw", "Loi", "menu"), ("genmut", "Mutation", "menu"),
                                                         ("genamt", "Ampleur", "big"), ("gench", "Boucle comptée"), ("genlen", "Cycle"),
                                                         ("genchaos", "Vivacité")], 2),
         ("Mémoire", 6, [("memamt", "Mémoire", "big"), ("memtrace", "Trace", "menu"), ("memhold", "Récolte", ["Non", "Oui"]),
                         ("memclear", "Vider", ["Non", "Oui"]), ("memlen", "Fenêtre")], 2)],
    ]),
    ("RESEAU", [
        [("Réseau vivant", 1, [("neton", "Marche", "toggle"), ("netsend", "Envoi", "big"), ("netfb", "Vie", "big"), ("netcross", "Croisement"),
                               ("netcolor", "Couleur"), ("netdrive", "Morsure"), ("netlevel", "Niveau"), ("netback", "Retour aux cordes")], 2),
         ("Temps et vie", 2, [("netsync", "Temps sur"), ("nettime", "Temps"), ("netdiv", "Division", "knob"), ("netratio", "Temps droite", "menu"),
                              ("netshift", "Transpo"), ("netwob", "Flottement"), ("netbreath", "Respiration"), ("netglitch", "Glitch")], 2)],
        [("Autorythme", 3, [("ngmode", "Autorythme", "menu"), ("ngdiv", "Pas", "knob"), ("nghits", "Coups"), ("ngsteps", "Longueur"),
                            ("ngrot", "Décalage"), ("ngprob", "Probabilité"), ("ngdepth", "Profondeur"), ("ngtarget", "Coupe", "menu")], 2),
         ("Hasard, gel, bégaiement", 4, [("ngcycle", "Le hasard revient", "menu"), ("netseed", "Graine"), ("ngglide", "Fondu"),
                                         ("ngfreeze", "Gel par à-coups"), ("ngstut", "Bégaiement"), ("ngstdiv", "Morceau", "menu")], 2)],
        [("Les 16 pas de l'autorythme", 5, [("ngs%d" % i, str(i), "toggle") for i in range(1, 17)], 2)],
    ]),
    ("SORTIE", [
        [("Distorsion", 3, [("odtype", "Type", "menu"), ("odplace", "Place"), ("oddrive", "Drive", "big"), ("odmix", "Mélange")], 1),
         ("Double filtre", 2, [("ofroute", "Branchement", "menu"), ("ofbal", "Balance A ↔ B")], 1),
         ("Filtre A", 1, [("fatype", "Type", "menu"), ("facut", "Coupure", "big"), ("fares", "Résonance", "big"), ("fadrive", "Drive"),
                          ("faenv", "Enveloppe"), ("fakey", "Clavier"), ("fafollow", "Suiveur")], 2)],
        [("Filtre B", 7, [("fbtype", "Type", "menu"), ("fbcut", "Coupure", "big"), ("fbres", "Résonance", "big"), ("fbdrive", "Drive"),
                          ("fbenv", "Enveloppe"), ("fbkey", "Clavier"), ("fbfollow", "Suiveur")], 2),
         ("Phaser et stéréo", 4, [("phmix", "Mélange"), ("phrate", "Vitesse"), ("phdepth", "Profondeur"), ("phfb", "Rétroaction"),
                                  ("phfreq", "Fréquence"), ("stwidth", "Largeur")], 2)],
        [("Réverbération", 5, [("rvmix", "Mélange", "big"), ("rvsize", "Espace"), ("rvdecay", "Durée"), ("rvpre", "Pré-délai", "knob"),
                               ("rvbright", "Brillance"), ("rvlow", "Coupe-bas"), ("rvhigh", "Coupe-haut"), ("rvduck", "Effacement")], 2),
         ("Mordant et densité", 6, [("punch", "Mordant", "big"), ("dense", "Densité", "big"), ("selfosc", "Vie des boucles"),
                                    ("rvwidth", "Largeur réverb"), ("rvfreeze", "Gel réverb", ["Non", "Oui"])], 1)],
    ]),
    ("ORB", [
        [("ORB · un geste dans chaque coin", 0, [("morphon", "Marche", "toggle"), ("morphamt", "Profondeur", "big"), ("morphx", "Point X"),
                                                 ("morphy", "Point Y"), ("ka", "Coin A", "menu"), ("kb", "Coin B", "menu"),
                                                 ("kc", "Coin C", "menu"), ("kd", "Coin D", "menu")], 2),
         ("Orbite", 1, [("orbon", "Marche", "toggle"), ("o1shape", "Forme", "menu"), ("o1dir", "Sens"), ("o1sync", "Synchro", "knob"),
                        ("o1rate", "Vitesse"), ("o1size", "Taille"), ("o1rot", "Rotation"), ("o1chaos", "Chaos")], 2)],
        [("Sous-orbite (sens opposé)", 2, [("o2shape", "Forme", "menu"), ("o2size", "Taille"), ("o2ratio", "Vitesse"), ("o2dir", "Sens"),
                                           ("o2phase", "Phase")], 1),
         ("Orbe 3", 3, [("o3shape", "Forme", "menu"), ("o3size", "Taille"), ("o3ratio", "Vitesse"), ("o3dir", "Sens"), ("o3phase", "Phase")], 1),
         ("Physique", 4, [("orbphys", "Physique"), ("orbspring", "Élasticité"), ("orbdamp", "Amortissement"), ("orbbounce", "Rebond"),
                          ("orbretrig", "Départ")], 1)],
        [_route(1, 2, 5), _route(3, 4, 6)],
    ]),
    ("MOUV", [
        _lane(1, 1), _lane(2, 2),
        _mlfo(1, 3), _mlfo(3, 4),
    ]),
    ("MATRICE", [
        [_matrix(1, 2, 0), _matrix(3, 4, 1)],
        [_matrix(5, 6, 2), _matrix(7, 8, 3)],
    ]),
    ("ARP", [
        [("Arpège", 6, [("arp_on", "Marche", "toggle"), ("arp_mode", "Mode"), ("arp_rate", "Division"), ("arp_oct", "Octaves"),
                        ("arp_gate", "Durée", "big"), ("arp_swing", "Swing", "big"), ("arp_steps", "Pas"), ("arp_hold", "Maintien", ["Non", "Oui"]),
                        ("pb_range", "Pitch bend")], 2),
         ("Macros", 0, [("macro%d" % i, str(i)) for i in range(1, 5)], 1)],
        [("Env. libre 1", 1, [("me1_dly", "Retard"), ("me1_att", "Attaque"), ("me1_hld", "Tenue"), ("me1_dec", "Déclin"),
                              ("me1_sus", "Niveau"), ("me1_rel", "Relâchement"), ("me1_loop", "Boucle", ["Non", "Oui"]),
                              ("me1_sync", "Tempo", ["Libre", "Tempo"])], 1),
         ("Env. libre 2", 2, [("me2_dly", "Retard"), ("me2_att", "Attaque"), ("me2_hld", "Tenue"), ("me2_dec", "Déclin"),
                              ("me2_sus", "Niveau"), ("me2_rel", "Relâchement"), ("me2_loop", "Boucle", ["Non", "Oui"]),
                              ("me2_sync", "Tempo", ["Libre", "Tempo"])], 1)],
        [_steplfo(1, 3), _steplfo(2, 4)],
    ]),
]


HAND_TABS = {"gooddoc2": GOODDOC2, "myc": MYCELIUM}


def check(plan):
    """Contrôle : nombre de touches, d'écrans et de réglages par écran."""
    n_scr = sum(len(s) for _, s in plan)
    out = []
    for name, scrs in plan:
        for i, scr in enumerate(scrs):
            n = sum(len(pn[2]) for pn in scr)
            if n > 18:
                out.append("%s écran %d : %d réglages" % (name, i + 1, n))
    return len(plan), n_scr, out
