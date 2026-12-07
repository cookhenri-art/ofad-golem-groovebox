# Catalogue des instruments et des effets

Fichier écrit par `scripts/gen-docs.py` à partir du catalogue du moteur (`groovebox_catalog`) : ne pas le modifier à la main.
Les noms sont propres au Groovebox ; chaque module reprend le **principe** d'une famille de machines, jamais son nom,
sa façade ni ses sons.

**51 instruments** (3196 sons d'usine) et **54 effets**.

## Instruments

### Batteries

| | Instrument | Principe | Sons d'usine |
|---|---|---|---|
| <img src="../ui/public/thumbs/drumA.webp" width="120" alt=""> | **Machine électronique** | Batterie analogique à machines : 30 modèles de voix au choix par pad, chacun avec ses réglages, échantillon superposé, LFO, filtre analogique et VCA par pad | — |
| <img src="../ui/public/thumbs/drum80.webp" width="120" alt=""> | **Boum 80** | Boîte analogique du début des années 80 : circuits en T ponté, 6 oscillateurs pour les métaux | — |
| <img src="../ui/public/thumbs/drum90.webp" width="120" alt=""> | **Club 90** | Boîte hybride de la fin des années 80 : grosse caisse balayée, cymbales en basse résolution | — |
| <img src="../ui/public/thumbs/drumImp.webp" width="120" alt=""> | **Dragon Fist** | Boîte analogique compacte et agressive : dix voix, une couleur par voix, distorsion de sortie | — |
| <img src="../ui/public/thumbs/drumNrv.webp" width="120" alt=""> | **Cut of the Beat** | Batterie à échantillons : pads à déposer, précalcul par pad (synthèse ajoutée, sous-harmonique, résolution, écrêtage), GATE, compresseur interne | — |
| <img src="../ui/public/thumbs/dfam.webp" width="120" alt=""> | **Kick Killer** | Percussion analogique semi-modulaire : 2 VCO, bruit, filtre en échelle, 3 enveloppes à déclin, séquenceur 8 pas hauteur et vélocité | 91 (Basses 11, Effets 11, Percussions 45, Séquences 24) |
| <img src="../ui/public/thumbs/microton.webp" width="120" alt=""> | **Micro Tonnerre** | Générateur de rythmes à synthèse universelle : 8 canaux, oscillateur à modulation de hauteur et bruit filtré, égaliseur et distorsion | 64 (Classiques 7, Électro 7, Techno 7, House 7, Hip-hop 7, Minimal 7, Rave 96 8, Dur 7, Expérimental 7) |
| <img src="../ui/public/thumbs/kickforge.webp" width="120" alt=""> | **Kick Forge** | Constructeur de kicks par couches : morceaux calculés ou samples, fondus à la souris, rack de 9 effets, styles et tirage au hasard | 84 (Rumble 6, Reverse bass 6, Industriel 6, Psy 6, Schranz 6, Rumble propre 6, Newstyle 6, Rawstyle 6, Hard techno 6, Gabber 6, Frenchcore 6, Hardstyle 6, Techno 6, Psy · kick + basse 6) |

### Basses

| | Instrument | Principe | Sons d'usine |
|---|---|---|---|
| <img src="../ui/public/thumbs/acid.webp" width="120" alt=""> | **Acid Lover** | Basse acide transistor : carré et scie mesurés, filtre à diodes, accent qui s'accumule, glissé, pédale, écho, réverbération | 115 (Basses 21, Leads 8, Effets 13, Acide 56, Acid house 3, Acid techno 4, Acid trance 3, Psytrance 4, Free party 3) |
| <img src="../ui/public/thumbs/mono.webp" width="120" alt=""> | **Fatsub** | Monophonique / duo analogique : 2 oscillateurs, réinjection, filtre en échelle 6 à 24 dB, 2 bus de modulation, DAHDSR bouclables | 90 (Basses 41, Leads 25, Plucks 10, Arpèges 6, Effets 8) |
| <img src="../ui/public/thumbs/ms20.webp" width="120" alt=""> | **Hurleur 200** | Deux oscillateurs, filtres passe-haut et passe-bas 12 dB à réinjection saturée qui crient, générateur de modulation à forme réglable, échantillonneur-bloqueur | 94 (Basses 20, Leads 16, Nappes 6, Plucks 12, Claviers 4, Cordes 3, Cuivres 4, Effets 10, Acide 4) |
| <img src="../ui/public/thumbs/sh101.webp" width="120" alt=""> | **Mono First** | Un oscillateur, mélangeur impulsion / scie / sous-oscillateur / bruit, filtre 24 dB résonant, enveloppe déclenchée par la porte ou le LFO, arpège | 90 (Basses 22, Leads 18, Nappes 5, Plucks 10, Claviers 3, Cordes 2, Cuivres 3, Arpèges 4, Effets 8, Acide 4) |
| <img src="../ui/public/thumbs/crunch.webp" width="120" alt=""> | **Acid Crunch** | Basse acide à filtre à diodes, accent, glissé, vibrato et distorsion, très réglable | 31 (Basses 3, Effets 3, Acid trance 6, Psytrance 6, Goa 3, Acid techno 4, Free party 3, Acid house 3) |

### Polys

| | Instrument | Principe | Sons d'usine |
|---|---|---|---|
| <img src="../ui/public/thumbs/poly5.webp" width="120" alt=""> | **Poly Five** | Polyphonique analogique à 2 oscillateurs, Poly-Mod, Wheel-Mod, filtre en échelle 24 dB | 90 (Basses 13, Leads 13, Nappes 15, Plucks 9, Claviers 11, Cordes 8, Cuivres 10, Arpèges 6, Effets 5) |
| <img src="../ui/public/thumbs/polyj.webp" width="120" alt=""> | **Chorus 80** | Polyphonique à oscillateur numériquement contrôlé, filtre 24 dB, arpège, chorus stéréo à lignes à retard | 89 (Basses 12, Leads 8, Nappes 15, Plucks 10, Claviers 13, Cordes 10, Cuivres 7, Arpèges 9, Effets 5) |
| <img src="../ui/public/thumbs/hybrid.webp" width="120" alt=""> | **Micropointe** | Polyphonique hybride : 3 oscillateurs numériques, filtre multimode, saturation avant et distorsion après filtre | 89 (Basses 15, Leads 13, Nappes 15, Plucks 11, Claviers 10, Cordes 5, Cuivres 5, Arpèges 7, Effets 8) |
| <img src="../ui/public/thumbs/morph.webp" width="120" alt=""> | **Synthonde** | Balayage de tables d'ondes à 2 oscillateurs mutants, 2 filtres en série ou parallèle | 89 (Basses 14, Leads 12, Nappes 17, Plucks 10, Claviers 10, Cordes 5, Cuivres 5, Arpèges 7, Effets 9) |
| <img src="../ui/public/thumbs/fievre.webp" width="120" alt=""> | **Fièvre Rouge** | Analogique virtuel à 2 oscillateurs à 64 ondes, 2 filtres en 4 montages et saturation entre les filtres | 92 (Basses 18, Leads 17, Nappes 12, Plucks 9, Claviers 8, Cordes 4, Cuivres 4, Arpèges 4, Effets 7, Acide 6, Psytrance 2, Stabs 1) |
| <img src="../ui/public/thumbs/muse.webp" width="120" alt=""> | **World Tour** | Polyphonique analogique 8 voix : 2 oscillateurs à forme continue, oscillateur de modulation, 2 filtres en échelle (série, parallèle, stéréo), retard diffusant | 103 (Basses 12, Leads 12, Nappes 12, Plucks 11, Claviers 11, Cordes 11, Cuivres 11, Arpèges 11, Effets 12) |
| <img src="../ui/public/thumbs/gluta.webp" width="120" alt=""> | **Glutamake** | Tables d'ondes à morphs, bille sur une surface (physique de mouvement) et séquence à couloirs | 89 (Basses 20, Leads 16, Nappes 17, Plucks 10, Claviers 6, Cordes 4, Cuivres 3, Arpèges 4, Effets 4, Synthés 4, Séquences 1) |
| <img src="../ui/public/thumbs/gooddoc.webp" width="120" alt=""> | **Good Doctor** | Trois oscillateurs à tables d'ondes à double déformation, deux filtres en série ou parallèle, distorsion, matrice | 90 (Basses 26, Leads 12, Nappes 12, Plucks 8, Claviers 7, Cordes 5, Cuivres 5, Arpèges 6, Effets 5, Acide 4) |
| <img src="../ui/public/thumbs/fmplayer.webp" width="120" alt=""> | **FM Player** | Lecteur de firmwares du boîtier de synthèse FM-1 (processeur émulé) : chaque firmware .fwsc devient un instrument | — |
| <img src="../ui/public/thumbs/gooddoc2.webp" width="120" alt=""> | **Good Doctor 2** | Trois oscillateurs hybrides (tables d'ondes, granulaire, spectral) à double déformation et unisson, deux filtres, 4 enveloppes à courbes, LFO, matrice, rack de 10 effets dont compresseur trois bandes | 99 (Basses 42, Leads 12, Nappes 10, Plucks 8, Claviers 4, Cordes 3, Cuivres 3, Arpèges 4, Effets 11, Acide 2) |
| <img src="../ui/public/thumbs/gamer.webp" width="120" alt=""> | **Gamer Lover** | Puces des consoles de jeu 8 et 16 bits (carré, triangle, bruit, onde 4 bits, FM 4 opérateurs, échantillons compressés), tables à 60 Hz, batterie de console et sortie d'époque | 95 (Basses 17, Leads 20, Nappes 15, Claviers 7, Arpèges 14, Effets 14, Batteries 8) |

### Nappes

| | Instrument | Principe | Sons d'usine |
|---|---|---|---|
| <img src="../ui/public/thumbs/pads.webp" width="120" alt=""> | **Bignappe One** | Virtuel-analogique à deux parties, unisson épais jusqu'à 8 voix, filtres par partie, chorus intégré | 89 (Basses 11, Leads 12, Nappes 24, Plucks 12, Claviers 7, Cordes 6, Cuivres 4, Arpèges 8, Effets 5) |
| <img src="../ui/public/thumbs/blo.webp" width="120" alt=""> | **Ondes Bretzel** | Hybride numérique : 3 oscillateurs (formes analogiques ou tables), 2 filtres série / parallèle, 4 enveloppes, 3 LFO, matrice | 90 (Basses 18, Leads 14, Nappes 18, Plucks 12, Claviers 8, Cordes 3, Cuivres 3, Arpèges 6, Effets 8) |
| <img src="../ui/public/thumbs/ob6.webp" width="120" alt=""> | **État de Grâce** | Polyphonique analogique à 2 oscillateurs à forme continue, filtre d'état 2 pôles passe-bas → réjection → passe-haut, X-Mod | 89 (Basses 20, Leads 16, Nappes 13, Plucks 11, Claviers 9, Cordes 5, Cuivres 5, Arpèges 4, Effets 6) |
| <img src="../ui/public/thumbs/titane.webp" width="120" alt=""> | **Titane Noir** | Analogique virtuel à hyper-scie, tables et formants, 2 filtres (dont une échelle) et saturation entre les filtres | 98 (Basses 14, Leads 12, Nappes 31, Plucks 8, Claviers 7, Cordes 5, Cuivres 3, Arpèges 4, Effets 9, Acide 5) |
| <img src="../ui/public/thumbs/orbit.webp" width="120" alt=""> | **Orbiteur** | Synthèse vectorielle : 4 coins (générateurs d'harmoniques, mélange, filtre) mélangés par un orbe en orbite | 90 (Basses 18, Leads 14, Nappes 22, Plucks 9, Claviers 10, Cordes 3, Cuivres 3, Arpèges 5, Effets 6) |
| <img src="../ui/public/thumbs/croc.webp" width="120" alt=""> | **Croc Glacé** | Synthé psy : tables d'ondes porteuse et modulateur, FM et distorsion créative, 8 LFO joués en séquence par 4 couloirs, et l'ORB : quatre sons dans les coins, mélangés par un point en orbite | 44 (Basses 3, Nappes 5, Plucks 1, Arpèges 1, Effets 6, Drones 6, Textures 5, Glitch 7, Métal 6, Séquences 4) |
| <img src="../ui/public/thumbs/myc.webp" width="120" alt=""> | **Mycélium** | Instrument inventé : une étincelle traverse trois chambres imbriquées (des délais dans des délais), des gestes bougent plusieurs réglages à la fois, le son mute à chaque tour de la boucle | 87 (Basses 7, Leads 6, Nappes 6, Plucks 7, Claviers 1, Effets 11, Acide 4, Atmosphères 5, Glitch 7, Métal 3, Séquences 12, Percussions 6, Organiques 6, Gamelan 6) |

### Sampler

| | Instrument | Principe | Sons d'usine |
|---|---|---|---|
| <img src="../ui/public/thumbs/sampler.webp" width="120" alt=""> | **Cutsample** | 16 zones sur les pads, découpage automatique, calage au tempo (moteur StemSampler Pro) | — |
| <img src="../ui/public/thumbs/keys.webp" width="120" alt=""> | **Chromasample** | Un échantillon joué sur tout le clavier, boucles, enveloppes d'ampli et de filtre (moteur StemSampler Pro) | 3 |
| <img src="../ui/public/thumbs/sp.webp" width="120" alt=""> | **Poussière de Vinyle** | 16 pads à échantillons, deux bus d'effets à trois commandes : vinyle, lo-fi, cassette, filtre + saturation, isolateur, boucle DJ, écho, réverbération | 9 |
| <img src="../ui/public/thumbs/octa.webp" width="120" alt=""> | **Pieuvre 8** | 8 pistes internes (machines Flex et Pickup), réserve de 128 emplacements, découpes, étirement, enregistreurs, LFO à pas, 2 effets par piste | 10 |

### Synthés FM

| | Instrument | Principe | Sons d'usine |
|---|---|---|---|
| <img src="../ui/public/thumbs/fm6.webp" width="120" alt=""> | **Old Metal** | FM à 6 opérateurs, 32 algorithmes, enveloppes à 4 vitesses et 4 niveaux, échelle au clavier | 115 (Basses 17, Leads 12, Nappes 16, Plucks 12, Claviers 15, Cordes 11, Cuivres 11, Arpèges 10, Effets 11) |
| <img src="../ui/public/thumbs/fm4.webp" width="120" alt=""> | **New Metal** | FM à 4 opérateurs (C, A, B1-B2), 8 algorithmes à deux sorties mélangées, harmoniques, puis filtres et enveloppes soustractifs | 104 (Basses 12, Leads 11, Nappes 12, Plucks 12, Claviers 12, Cordes 11, Cuivres 11, Arpèges 11, Effets 12) |
| <img src="../ui/public/thumbs/fmx.webp" width="120" alt=""> | **Komodo Fuel** | FM à 6 opérateurs à algorithme libre (matrice 6 × 6), 12 formes d'onde balayées, enveloppes à 6 étapes en boucle, filtre multimode | 101 (Basses 11, Leads 11, Nappes 12, Plucks 11, Claviers 12, Cordes 11, Cuivres 11, Arpèges 11, Effets 11) |

### Drones

| | Instrument | Principe | Sons d'usine |
|---|---|---|---|
| <img src="../ui/public/thumbs/hots.webp" width="120" alt=""> | **Hot Sauce** | Hybride à deux moteurs (analogique, table d'ondes, harmonique, modal), FM de A vers B, sous-oscillateur et bruit, deux filtres série → parallèle, 3 LFO et 2 enveloppes | 92 (Basses 10, Leads 10, Nappes 11, Plucks 10, Claviers 10, Cordes 10, Cuivres 10, Arpèges 10, Effets 11) |
| <img src="../ui/public/thumbs/lyra.webp" width="120" alt=""> | **Octo Lyma** | 8 voix en paires et en groupes, FM croisée entre paires, tenue en bourdon, LFO hyper (ET / OU), retard modulé à deux lignes et distorsion | 92 (Basses 10, Leads 10, Nappes 11, Plucks 10, Claviers 10, Cordes 10, Cuivres 10, Arpèges 10, Effets 11) |
| <img src="../ui/public/thumbs/bitm.webp" width="120" alt=""> | **Komodo Dragon** | Synthèse par masques de bits : sinus découpé en segments, masques de 8 bits (256 par oscillateur), passage d'un masque à l'autre par une enveloppe delta, filtre d'état 12 dB | 92 (Basses 11, Leads 10, Nappes 11, Plucks 10, Claviers 10, Cordes 10, Cuivres 10, Arpèges 10, Effets 10) |

### Vocodeurs

| | Instrument | Principe | Sons d'usine |
|---|---|---|---|
| <img src="../ui/public/thumbs/voc16.webp" width="120" alt=""> | **Robot 78** | Vocodeur analogique 16 canaux : bandes fixes de 50 Hz à 5 080 Hz, souffle et bourdon, aigus directs, maintien, décalage des bandes | 90 (Basses 9, Leads 18, Nappes 20, Cordes 3, Effets 11, Voix 29) |
| <img src="../ui/public/thumbs/vocstr.webp" width="120" alt=""> | **Robot Choral** | Clavier cordes et vocodeur : porteuse à cordes (8' + 4', registre, ensemble), 16 à 40 bandes, formants, gel, sibilantes | 90 (Basses 9, Leads 18, Nappes 21, Cordes 3, Effets 9, Voix 30) |
| <img src="../ui/public/thumbs/vocspec.webp" width="120" alt=""> | **Spectral Vocal** | Vocodeur logiciel à algorithmes : 8 bancs (analogique, numérique, voyelles, inversé, cristal…), formants, expansion, traînes, stéréo, consonnes de synthèse | 92 (Basses 9, Leads 18, Nappes 21, Cordes 3, Effets 10, Voix 31) |
| <img src="../ui/public/thumbs/vocsyn.webp" width="120" alt=""> | **Speak Synth** | Processeur vocal à modules parallèles : vocodeur, voix d'ordinateur, boîte parlante, voix modélisée, épaississement | 90 (Basses 9, Leads 18, Nappes 18, Cordes 3, Effets 11, Voix 31) |

### Entrée

| | Instrument | Principe | Sons d'usine |
|---|---|---|---|
| <img src="../ui/public/thumbs/input.webp" width="120" alt=""> | **Entrée audio** | Entrée de la carte son ou de la piste du logiciel hôte, traitée par les effets de la piste | — |

### MIDI externe

| | Instrument | Principe | Sons d'usine |
|---|---|---|---|
| <img src="../ui/public/thumbs/midiext.webp" width="120" alt=""> | **Piste MIDI** | Joue un appareil MIDI externe : notes, CC, programme, avec le séquenceur, les verrous et les effets MIDI | — |

### Claviers

| | Instrument | Principe | Sons d'usine |
|---|---|---|---|
| <img src="../ui/public/thumbs/epiano.webp" width="120" alt=""> | **Piano électrique** | Modélisation physique : tiges frappées et barres couplées lues par un micro électromagnétique non linéaire, ou lames et micro électrostatique ; marteau, étouffoir, couleur FM, préampli, trémolo, chorus | 16 (Tiges 10, FM 2, Lames 4) |
| <img src="../ui/public/thumbs/piano.webp" width="120" alt=""> | **Piano de concert** | Modélisation physique d'un piano à queue : cordes raides à guide d'onde (1 à 3 par note, couplées), marteau en feutre non linéaire, table d'harmonie, étouffoirs | 8 (Piano 8) |

### Guitares

| | Instrument | Principe | Sons d'usine |
|---|---|---|---|
| <img src="../ui/public/thumbs/gtrny.webp" width="120" alt=""> | **Guitare nylon** | Modélisation physique : cordes à guide d'onde (deux plans de vibration), pincé à la pulpe, à l'ongle ou au médiator, caisse de résonance, grattage des accords | 12 (Nylon 8, Folk 4) |
| <img src="../ui/public/thumbs/gtrel.webp" width="120" alt=""> | **Guitare électrique** | Modélisation physique : cordes d'acier à guide d'onde, micros simple ou double bobinage lus à leur place, ampli clair / crunch / saturé, baffle, chorus, grattage | 9 (Clair 5, Crunch 2, Saturé 2) |

## Effets

### Égaliseurs

| | Effet | Principe | Préréglages |
|---|---|---|---|
| <img src="../ui/public/fxthumbs/eq.webp" width="120" alt=""> | **Prism** | Paramétrique 8 bandes statiques, dynamiques ou à dynamique spectrale (attaque, relâchement), sans latence | 28 |
| <img src="../ui/public/fxthumbs/tubeeq.webp" width="120" alt=""> | **Ember** | Égaliseur passif de studio : grave accentué et atténué sur la même fréquence, aigu en cloche, étage de lampe | 20 |
| <img src="../ui/public/fxthumbs/consoleeq.webp" width="120" alt=""> | **Strip** | Tranche de console : filtres 18 / 12 dB, 4 bandes, Q proportionnel ou constant, saturation d'entrée | 20 |

### Compresseurs et dynamique

| | Effet | Principe | Préréglages |
|---|---|---|---|
| <img src="../ui/public/fxthumbs/opto.webp" width="120" alt=""> | **Lumen** | Cellule photo-résistive : attaque douce, relâchement en deux temps dépendant du programme | 20 |
| <img src="../ui/public/fxthumbs/fet.webp" width="120" alt=""> | **Thunder** | Étage à transistor à effet de champ : attaque très rapide, coloration, mode tous rapports | 20 |
| <img src="../ui/public/fxthumbs/bus.webp" width="120" alt=""> | **Cement** | Compresseur de bus à crans : rapports 2, 4, 10, relâchement automatique, filtre de détection | 20 |
| <img src="../ui/public/fxthumbs/comp.webp" width="120" alt=""> | **Scalpel** | Compresseur polyvalent à 10 styles (propre, classique, opto, voix, mastering, bus, percussif, pompage, vari-mu, montant), caractère (lampe, diode, brillant), seuil automatique ; sans anticipation (aucune latence) | 20 |
| <img src="../ui/public/fxthumbs/limiter.webp" width="120" alt=""> | **Ceiling** | Limiteur sans anticipation (latence nulle), plafond garanti, écrêtage doux final, mode crête vraie | 20 |
| <img src="../ui/public/fxthumbs/gate.webp" width="120" alt=""> | **Sentinel** | Porte de bruit à hystérésis et maintien, filtre de détection ; dé-esseur sur la bande des sifflantes, sans latence | 21 |
| <img src="../ui/public/fxthumbs/mband.webp" width="120" alt=""> | **Quartet** | 4 bandes (compression ou expansion) + 2 bandes flottantes dynamiques, séparation sans latence | 20 |
| <img src="../ui/public/fxthumbs/varimu.webp" width="120" alt=""> | **Velvet** | Vari-mu : le rapport grandit avec le niveau, 6 constantes de temps (2 selon le programme), étage de lampe | 20 |
| <img src="../ui/public/fxthumbs/distcomp.webp" width="120" alt=""> | **Bruiser** | Seuil fixe poussé par l'entrée, rapports 1:1 à 20:1 et Nuke, distorsion 2 ou 3, filtres de détection, mode britannique | 20 |
| <img src="../ui/public/fxthumbs/transient.webp" width="120" alt=""> | **Snap** | Attaque et maintien relevés ou creusés sans seuil (deux paires de suiveurs comparés) | 20 |

### Mastering

| | Effet | Principe | Préréglages |
|---|---|---|---|
| <img src="../ui/public/fxthumbs/master.webp" width="120" alt=""> | **Varnish** | Chaîne de mastering tout-en-un : égaliseur, dynamique 3 bandes, image stéréo par bande, excitation, maximiseur à deux relâchements (sans pompage), crête vraie, latence nulle | 21 |

### Saturation

| | Effet | Principe | Préréglages |
|---|---|---|---|
| <img src="../ui/public/fxthumbs/dist.webp" width="120" alt=""> | **Furnace** | Deux moteurs de saturation, 14 algorithmes, asymétrie, 5 routages, filtres, dynamique et réinjection | 22 |
| <img src="../ui/public/fxthumbs/grinder.webp" width="120" alt=""> | **Grinder** | Distorsion multibande : 2 à 4 bandes, chacune avec porte, dynamique, réinjection accordée, 16 algorithmes, asymétrie ; 3 modulateurs | 20 |
| <img src="../ui/public/fxthumbs/tapesat.webp" width="120" alt=""> | **Ferrite** | Bande poussée : saturation à mémoire, polarisation, bosse du grave et perte d'aigus selon la vitesse, pleurage, souffle | 21 |
| <img src="../ui/public/fxthumbs/tubesat.webp" width="120" alt=""> | **Glow** | Étage de triode : courbe asymétrique (harmoniques paires), polarisation, affaissement de l'alimentation, tonalité | 20 |

### Échos

| | Effet | Principe | Préréglages |
|---|---|---|---|
| <img src="../ui/public/fxthumbs/delay.webp" width="120" alt=""> | **Ricochet** | Écho à caractères : simple, double, ping-pong, bande, analogique | 21 |
| <img src="../ui/public/fxthumbs/tapeecho.webp" width="120" alt=""> | **Reel** | Bande en boucle, 3 têtes de lecture, intensité jusqu'à l'auto-oscillation, usure, ressort intégré | 20 |
| <img src="../ui/public/fxthumbs/mdelay.webp" width="120" alt=""> | **Comet** | Délai multimode : numérique, bande, seau BBD, lo-fi, inverse, filtre balayé, double, ping-pong | 21 |

### Réverbérations

| | Effet | Principe | Préréglages |
|---|---|---|---|
| <img src="../ui/public/fxthumbs/reverb.webp" width="120" alt=""> | **Nave** | Réseau de 8 lignes à retard modulées, déclin RT60, brillance, rapport des graves, premières réflexions | 20 |
| <img src="../ui/public/fxthumbs/vintverb.webp" width="120" alt=""> | **Heirloom** | Réverbérations numériques des années 70-80 : réservoir en huit, 6 modes, couleurs 1970 / 1980 / actuelle | 20 |
| <img src="../ui/public/fxthumbs/plate.webp" width="120" alt=""> | **Gold Leaf** | Plaque à tôle tendue : très dense, amortisseur, pré-délai, brillance | 20 |
| <img src="../ui/public/fxthumbs/spring.webp" width="120" alt=""> | **Spiral** | Réverbération à ressorts : 1 à 3 ressorts dispersifs (le « boing »), ton, éclaboussure | 20 |
| <img src="../ui/public/fxthumbs/prestige.webp" width="120" alt=""> | **Sovereign** | Réseau de 8 lignes (matrice de Hadamard), premières réflexions, déclin séparé grave / aigu, 6 modes, gel ; sans latence | 20 |
| <img src="../ui/public/fxthumbs/atmos.webp" width="120" alt=""> | **Atmosphere** | Réverbération d'ambiance à 12 algorithmes : salle, plaque, chatoiement, nuage, floraison, pièce, ressort, gonflement, chorale, magnéto, non linéaire, réflexions ; gel, traîne | 22 |

### Modulation

| | Effet | Principe | Préréglages |
|---|---|---|---|
| <img src="../ui/public/fxthumbs/chorus.webp" width="120" alt=""> | **Moire** | Ensemble de 2 à 4 voix de lignes à retard modulées (principe BBD) | 20 |
| <img src="../ui/public/fxthumbs/phaser.webp" width="120" alt=""> | **Whirl** | 4 à 12 étages de passe-tout modulés, réinjection, décalage stéréo | 20 |
| <img src="../ui/public/fxthumbs/flanger.webp" width="120" alt=""> | **Contrail** | Flanger à seau (BBD) : ligne courte balayée, réinjection ±, mode matrice (balayage figé), mode inversé | 20 |
| <img src="../ui/public/fxthumbs/phaser2.webp" width="120" alt=""> | **Twinspin** | Deux phasers de 4 à 12 étages, deux balayages (libres ou au tempo), série, parallèle ou stéréo | 20 |
| <img src="../ui/public/fxthumbs/dimension.webp" width="120" alt=""> | **Expanse** | Chorus spatial à 4 réglages : deux lignes à seau en opposition, croisées et inversées ; large et compatible mono | 20 |
| <img src="../ui/public/fxthumbs/chorus3.webp" width="120" alt=""> | **Trinity** | Trois lignes à seau déphasées de 120° : chorus, vibrato ou ensemble (deux vitesses), largeur, ton | 20 |

### Filtres et performance

| | Effet | Principe | Préréglages |
|---|---|---|---|
| <img src="../ui/public/fxthumbs/stutter.webp" width="120" alt=""> | **Staccato** | Capture d'une tranche calée sur le tempo et répétition (stutter), probabilité, chute de hauteur | 20 |
| <img src="../ui/public/fxthumbs/filter.webp" width="120" alt=""> | **Iris** | Filtre multimode résonant modulé par LFO et par l'enveloppe du signal | 20 |
| <img src="../ui/public/fxthumbs/stepfx.webp" width="120" alt=""> | **Hopscotch** | Grille de 16 à 64 pas calée sur le tempo : un effet et son réglage par pas (préréglages par effet et 4 réglages perso) | 20 |
| <img src="../ui/public/fxthumbs/sculptor.webp" width="120" alt=""> | **Sculptor** | 9 effets pilotés chacun par sa courbe (14 formes, 1/16 à 4 mesures, au tempo ou à chaque attaque), sur tout le son ou une bande | 20 |
| <img src="../ui/public/fxthumbs/looper.webp" width="120" alt=""> | **Infinity** | Pédale de boucle : enregistrer, fermer, surcouches, arrêt, effacement ; longueur calée sur les mesures, vitesse, envers | 20 |

### Restauration

| | Effet | Principe | Préréglages |
|---|---|---|---|
| <img src="../ui/public/fxthumbs/rdenoise.webp" width="120" alt=""> | **Débruiteur** | Spectral : bruit estimé (statistiques minimales), appris ou figé, gain sans bruit musical ; latence 43 ms en direct, compensée au traitement | 4 |
| <img src="../ui/public/fxthumbs/rdehum.webp" width="120" alt=""> | **Anti-ronflement** | Coupe-bandes très étroits sur le 50 ou 60 Hz du secteur et ses harmoniques, fondamentale détectée ; sans latence | 4 |
| <img src="../ui/public/fxthumbs/rdeclick.webp" width="120" alt=""> | **Anti-clics** | Modèle autorégressif : clics détectés sur le résidu de prédiction, trous comblés par interpolation ; latence 21 ms en direct, compensée au traitement | 4 |
| <img src="../ui/public/fxthumbs/rdeess.webp" width="120" alt=""> | **Dé-esseur spectral** | Sifflantes atténuées dans leur bande seulement, quand elles dépassent : mode filtres sans latence, ou spectral (21 ms en direct) | 5 |
| <img src="../ui/public/fxthumbs/rdeplosive.webp" width="120" alt=""> | **Anti-plosives** | Bouffées graves détectées (consonnes explosives, souffle sur le micro), coupe-bas dynamique ; sans latence | 3 |
| <img src="../ui/public/fxthumbs/rdeclip.webp" width="120" alt=""> | **Anti-écrêtage** | Redessine les crêtes coupées d'un son saturé ; qualité maximale au traitement (reconstruction cohérente), version légère en direct (11 ms) | 3 |
| <img src="../ui/public/fxthumbs/rdereverb.webp" width="120" alt=""> | **Dé-réverb** | Réduit l'écho d'une pièce : prédiction linéaire pondérée au traitement, suppression de la queue en direct (43 ms) | 4 |

### Golem Titan FX

| | Effet | Principe | Préréglages |
|---|---|---|---|
| <img src="../ui/public/fxthumbs/tvintage.webp" width="120" alt=""> | **Titan Vintage** | 12 réverbérations numériques des années 70–80 et 3 couleurs d'époque (1970 à mi-fréquence, 1980 bruitée, Maintenant propre) ; sans latence | 10 |
| <img src="../ui/public/fxthumbs/tspace.webp" width="120" alt=""> | **Titan Espace** | Un bouton Espace (pièce → grande salle), durée réglée par bande dans la boucle (grave, médium, aigu), égaliseur de sortie, ducking ; sans latence | 8 |
| <img src="../ui/public/fxthumbs/tlimit.webp" width="120" alt=""> | **Titan Limiteur** | 8 styles de limitation (transparent à agressif, bus, sûr), anticipation 0–5 ms compensée, crête vraie, lien des voies, suréchantillonnage, écoute à gain unité | 7 |
| <img src="../ui/public/fxthumbs/techo.webp" width="120" alt=""> | **Titan Écho** | Deux lignes à bande (libres ou au tempo), réinjection croisée, ping-pong, temps « bande » ou « étirement » ; dans la boucle : 2 filtres, saturation, basse-fidélité, diffusion, hauteur ; ducking, gel | 9 |
| <img src="../ui/public/fxthumbs/tdecap.webp" width="120" alt=""> | **Titan Décapiteur** | 5 circuits (magnétophone à lampes, console, germanium, triode, pentode) ; coupe-bas, bosse et tonalité avant, coupe-haut doux ou raide après ; punition, gain auto ; sans latence | 9 |
| <img src="../ui/public/fxthumbs/tsaturn.webp" width="120" alt=""> | **Titan Saturne** | 1 à 4 bandes (Linkwitz-Riley recalées en phase), 16 styles par bande (lampes, bandes, transformateur, amplis, repli, bits, fuzz…), réinjection, dynamique, tonalité ; sans latence | 9 |
| <img src="../ui/public/fxthumbs/tphaser.webp" width="120" alt=""> | **Titan Phaseur** | 2 à 24 étages passe-tout, 8 styles de circuits, résonance, couleur, saturation ; LFO, rythme, pas, aléatoire, enveloppe, déclenchée ; sans latence | 9 |
| <img src="../ui/public/fxthumbs/tflange.webp" width="120" alt=""> | **Titan Flanger-Doubleur** | Flanger à deux bandes (auto, manuel, VSO à servo, enveloppe), polarité, passage par zéro (5 ms de latence), régénération ; doubleur de voix et doublage auto à 3 ms sans peigne | 8 |
| <img src="../ui/public/fxthumbs/tfilter.webp" width="120" alt=""> | **Titan Filtre** | 2 filtres (série, parallèle, stéréo), 8 types, 6 à 48 dB/oct, auto-oscillation, 9 styles non linéaires ; LFO, rythme, suiveur, aléatoire, déclenchée ; saturation à 7 styles ; sans latence | 9 |
