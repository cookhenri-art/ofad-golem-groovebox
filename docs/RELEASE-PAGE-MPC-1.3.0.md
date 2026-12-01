![OFAD GOLEM for MPC & Force 1.3.0](https://github.com/cookhenri-art/ofad-golem-groovebox/releases/download/mpc-1.3.0/OFAD-GOLEM-MPC-1.3.0-preview-EN.jpg)

**37 instruments** from the OFAD GOLEM groovebox as plugins for **MPC and Force standalone** (32-bit Force / MPC Live / X / One and 64-bit MPC Live II / One+ / Key / X SE), and **59 effects** (with the new **Relay**, for the side-chain), in **French and English** versions. Free and open source (AGPL-3.0-or-later). Engine: OFAD GOLEM 1.4.0.

## What's new in 1.3.0

### Two new instruments

- **Mycelium** — the instrument invented for GOLEM: a spark (strike, breath, bow, showers, spores) travels through **three nested delay chambers** that sing the note, resonate or echo, and the sound **mutates on every pass** of the loop. Its screens are laid out by hand: the first key, **GESTES**, puts the **16 gestures on the 16 Q-Links** (Matter, Tension, Chaos, Liquid, Electric, Squelch, Zap, Swirl, Crystal, Rumble, Glitch…), then SOUND (sparks, envelopes, voices, tuning), CHAMBERS (the three chambers, freeze, FM, generations, memory), NETWORK (the living network echo, its auto-rhythm and its 16 steps), OUTPUT (distortion, two filters, phaser, reverb, bite and density), ORB, MOTION, MATRIX, ARP and ORBI. The **Filter envelope** opens each of the three chambers (Chamber 1, 2, 3 knobs, also targets of the gestures, the ORB and the routings), and on the machine **chambers 2 and 3 are shared** by all notes: with all three chambers on, Mycelium costs about as much as with one. 88 factory sounds as programs, including the new gamelan bank. The gesture links, lanes 3-4, LFOs 5-8 and matrix slots 9-16 stay editable in GOLEM.
- **Frost Fang** (*Croc Glacé*) — the psy wavetable synth with the ORB and the LFO sequencer; 44 factory sounds as programs.
- Both are **heavy**: one instance at a time on a 32-bit Force.

### The Orbitorium on every synth and drum machine

Every synth and every drum machine gets an **ORBI** key, right after the first key (on drum machines, after GLOBAL): the Orbitorium of GOLEM — orbits turning around a centre, each at its own speed, playing notes of the scale or the sounds of the kit. It plays **while the machine plays**, in time with its tempo and loop. There is no animated diagram on the machine; the screens are:
- **ORBI 1**: on / off, **ORBI preset** — **Init** (a clean start: every orbit muted except the centre, one hit per beat) and the style presets of GOLEM (31 for synths, one role each — bass, arpeggio, pluck, lead, chords, pad — in trance, psytrance, techno, house, drum & bass, dubstep, hardcore, free party; 58 for drum machines: also breakbeat, big beat, electro, build-ups and breaks), scale (33, including 18 world scales: slendro, pelog, kumoi, ragas…), tonic, octave, swing, progression, evolution, circle of fifths; on synths, **chord voicing** and **accent strength** too. Drum machines: **39 ensemble variations** at the end of each phrase (breaks that roll, accelerating rolls, triplets, snare build-ups, toms, kick rolls, stutter, half-time, reversed…) and the downbeat; each style preset brings its own.
- **ORBI 2**: **Orbit** chooses the orbit (Centre, Orbit 1…), and the other controls set that orbit: note or sound, hits, cycle, start, grid, motif, velocity, length, probability, accents, variation, phrase, follows chord, mute and solo side by side.
- **ORBI 3** (when there is room): the rest of the orbit (free cycle, direction, range, motif length, step, shift), its **phrase end** (every 1 to 32 bars: an end gesture — push, triplet, roll, gap, run up to the next chord, approach… — an end pattern played only on the last bar, and **Plays**: every other bar, 1-2 or 3-4 of 4…), its **play mode** (note, chord, stab), **ornament** and its probability, and **anticipation**. On drum machines, the **phrase end** of the chosen orbit is on ORBI 1.
- **ORBI 4** (when there is room): **Composition** (sevenths, inversion bass, phrase form, borrowed chords, accents on) and the **key order**.

**Composition** (synths, as in GOLEM 1.4.0): chord voicing (inversions, voice leading, open chord, sevenths), each orbit can play a note, the **chord** or a **stab**, a **magnet** pulls notes to the chord, **ornaments** (passing note, appoggiatura, neighbour note, echo…) and **anticipations**, **phrase forms** (call / response, sequences, A A A′ A), **borrowed chords** and **accents you can hear** (velocity and length); 20 variations. Five new presets show it off: House piano, Dub techno stabs, Trance call / response, Goa sequence, Liquid open sevenths.

The **seed** now also picks which hits drop out when an orbit is below 100 %. There is no "Print" on the machine: a plugin cannot write notes into the machine's sequences (record the track's audio to freeze what it plays). When the track arpeggio is on, the orbits play through it, as in GOLEM. A project saved with 1.2.0 opens with the Orbitorium off. As in GOLEM, the three samplers (Cutsample, Vinyl Dust, Octopus 8) have no Orbitorium.

### Side-chain on the machine

On the machine an effect only hears its own track: in 1.2.0, the *Track 1…16* choices of the compressors' **Side-chain** menu did nothing. The five OFAD compressors (Lumen, Thunder, Cement, Scalpel, Velvet) now offer:
- **Internal**: the compressor listens to its own input;
- **Bus 1 to 4**: filled by the new **Relay** effect (*Side-chain - Relay*), inserted on the track that drives (the kick), as Akai's Mother Ducker; its output stays normal or is muted (ghost track that drives without being heard);
- **Pump 1/2, 1/4, 1/8**: a pump in time with the machine's tempo, without a kick track; the threshold sets its depth. Cement's **Pump** preset uses Pump 1/4.

### Also new

- **Your samples on the drum machines**: Electronic kit, Boom 80, Club 90, Dragon Fist and Cut of the Beat get the **LOAD** page (as the samplers): one WAV per pad, from any folder of the SD card, USB drive or internal drive.
- **Drum machines**: **GLOBAL** and **ORBI** right after the KIT key (no more scrolling past the 16 sounds); **GLOBAL** holds the **pad layout** and the volume. The drawn buttons that led nowhere ("Mixage", "Bus", "Groupes", "Retard") are gone; the help line says "press KIT again: other sounds".
- **Sustain pedal** (CC 64) on every instrument: note releases wait until the pedal goes up.
- **Arpeggios**: the arpeggio no longer stops when the loop of the machine goes back to the start (2, 4 bars…); it carries on its pattern.
- **Good Doctor 2**: no more click on retriggered notes; the arpeggio's steps 9-16 transpositions and modulation matrix slots 11-32 leave the screens to make room for the full ORBI key, phrase end included (they stay editable in GOLEM and keep playing in the factory sounds).
- **Orbitorium in time with the machine**: its own steady clock, set on the machine's position: no more hit played twice (an odd, louder hit now and then), and phrases of 8, 16 or 32 bars now land whatever the length of the sequence (they stopped at 4 bars).
- Engine of GOLEM 1.4.0 (sounds and fixes).

## Upgrading from 1.2.0

1. Copy the new `OFAD - VST - …` instrument folders over the old ones (same names), then **restart the MPC / Force** (it keeps the old screens and Q-Links until it restarts).
2. Replace the effects too with the 1.3.0 ones (side-chain), and add **Relay**.
3. Projects open with the new versions; the Orbitorium is off in them.

## Download

| File | Contents |
|---|---|
| `OFAD-GOLEM-MPC-Instruments-1.3.0-EN.zip` | 37 instruments, English version |
| `OFAD-GOLEM-MPC-Instruments-1.3.0.zip` | 37 instruments, French version |
| `OFAD-GOLEM-MPC-Effects-1.3.0-EN.zip` · `OFAD-GOLEM-MPC-Effects-1.3.0.zip` | 59 effects (English / French) |
| `OFAD-GOLEM-MPC-Screenshots-1.3.0-EN.zip` · `OFAD-GOLEM-MPC-Screenshots-1.3.0.zip` | One screenshot per instrument (English / French) |
| `OFAD-GOLEM-MPC-sources-1.3.0.tar.gz` | Source code |
| `CATALOGUE-EN.md` · `INSTALL-EN.txt` · `LISEZ-MOI-FR.txt` | Catalogue and instructions |
| `SHA256SUMS.txt` | Checksums |

## Install

1. Update the MPC or Force to firmware 3.10.1 or later.
2. Menu > Preferences > Enhancements: enable the enhancements and **External Plugin Support**.
3. At the root of the SD card, USB drive or internal drive, create a folder named exactly `VST2 Plugins`.
4. Copy the `OFAD - VST - …` folders directly into it (no subfolder, do not rename them), then restart. The plugins are listed under OFAD.

## Notes

- Third-party plugins run inside the MPC software: save your project first. inMusic does not support third-party plugins.
- On a 32-bit Force, use only 1 or 2 instances of the heavy plugins (see the catalogue); Mycelium and Frost Fang: one at a time.
- Not available on MPC / Force: GOLEM's audio input track, MIDI track and FM Player; Frost Fang's custom WAV wavetables.
- The French and English versions are separate plugins: install one or both.

---

## En français

![OFAD GOLEM pour MPC et Force 1.3.0](https://github.com/cookhenri-art/ofad-golem-groovebox/releases/download/mpc-1.3.0/OFAD-GOLEM-MPC-1.3.0-apercu.jpg)

**37 instruments** de la groovebox OFAD GOLEM en greffons pour MPC et Force, et **59 effets** (avec le nouveau **Relais**, pour le side-chain), en version française et en version anglaise, gratuits et libres. Moteur : OFAD GOLEM 1.4.0.

**Nouveautés de la 1.3.0**
- **Mycélium** arrive : l'instrument inventé pour GOLEM (une étincelle traverse trois chambres de délais imbriquées, le son mute à chaque tour). Écrans rangés à la main : la première touche, **GESTES**, met les **16 gestes sur les 16 Q-Links** ; puis SON, CHAMBRES, RÉSEAU (le réseau vivant, son autorythme et ses 16 pas), SORTIE, ORB, MOUV, MATRICE, ARP et ORBI. L'**enveloppe Filtre** ouvre chacune des trois chambres (boutons Chambre 1, 2, 3, aussi cibles des gestes, de l'ORB et des routages), et sur la machine **les chambres 2 et 3 sont partagées** par toutes les notes : avec les trois chambres, Mycélium coûte à peu près le prix d'une seule. 88 sons d'usine en programmes, dont la nouvelle banque gamelan. Les liens des gestes, les couloirs 3-4, les LFO 5 à 8 et les emplacements 9 à 16 de la matrice restent réglables dans GOLEM.
- **Croc Glacé** arrive : le synthé psy à tables d'ondes, à l'ORB et au séquenceur de LFO ; 44 sons d'usine.
- Ces deux instruments sont **lourds** : un seul à la fois sur une Force 32 bits.
- **L'Orbitorium sur tous les synthés et toutes les boîtes à rythmes** : une touche **ORBI**. Comme dans GOLEM, les trois samplers (Cutsample, Poussière de vinyle, Pieuvre 8) n'en ont pas. La touche ORBI vient juste après la première (batteries : après GLOBAL). Les orbites jouent pendant la lecture de la machine, à son tempo et dans sa boucle (sans le schéma animé de GOLEM, et sans « Imprimer » : un greffon ne peut pas écrire de notes dans les séquences de la machine). ORBI 1 : marche, **ORBI préréglage** (**Init** pour repartir de zéro, puis les préréglages par style de GOLEM : 31 pour les synthés, un rôle chacun, 58 pour les batteries), gamme (33, dont 18 gammes du monde), tonique, progression, évolution, cycle des quintes, et sur les synthés la **voix des accords** et la **force des accents** ; batteries : **39 variations d'ensemble** de fin de phrase (breaks qui roulent, roulements accélérés, triolets, montées de caisse, toms, roulements de kick, stutter, demi-temps, à l'envers…) et premier temps ; chaque préréglage de style a la sienne. La **graine** choisit aussi les coups qui sautent (probabilité sous 100 %). ORBI 2 : **Orbite** choisit l'orbite, les autres réglages sont ceux de cette orbite (note ou son, coups, cycle, départ, grille, motif… et, côte à côte, muette et solo). ORBI 3 (quand il y a la place) : la suite de l'orbite, sa **fin de phrase** (toutes les 1 à 32 mesures : un geste de fin — relance, triolet, roulement, trou, montée vers l'accord suivant, approche… —, un motif de fin joué seulement sur la dernière mesure, et **Joue** : une mesure sur deux, 1-2 ou 3-4 sur 4…), son **jeu** (note, accord, stab), son **ornement** et sa probabilité, l'**anticipation**. Sur les boîtes à rythmes, la **fin de phrase** de l'orbite choisie est sur ORBI 1. ORBI 4 (quand il y a la place) : **Composition** (septièmes, basse du renversement, forme de phrase, emprunts, accents sur) et l'ordre des tonalités.
- **Composition** (synthés, comme dans GOLEM 1.4.0) : voix des accords (renversements, conduite des voix, accord ouvert, septièmes), chaque orbite joue une note, l'**accord** ou un **stab**, **aimant** vers les notes de l'accord, **ornements** (note de passage, appoggiature, broderie, écho…) et **anticipations**, **formes de phrase** (question / réponse, marches, A A A′ A), **emprunts** et **accents qui s'entendent** (vélocité et durée) ; 20 variations. Cinq nouveaux préréglages la montrent : House piano, Dub techno en écho, Trance question / réponse, Marche goa, Liquid en septièmes ouvertes.
- **Side-chain sur la machine** : un effet n'entend que sa propre piste (en 1.2.0, les choix *Piste 1…16* du menu **Side-chain** ne faisaient rien). Les cinq compresseurs OFAD (Lumen, Thunder, Cement, Scalpel, Velvet) proposent maintenant **Interne**, **Bus 1 à 4** — remplis par le nouvel effet **Relais** (*Side-chain - Relais*) posé sur la piste qui pilote (la grosse caisse), comme le Mother Ducker d'Akai, avec sortie normale ou coupée (piste fantôme) — et **Pompe 1/2, 1/4, 1/8**, une pompe au tempo de la machine sans piste de grosse caisse (le seuil règle la profondeur ; le préréglage **Pompe** de Cement prend la Pompe 1/4).
- **Vos samples sur les boîtes à rythmes** : Machine électronique, Boum 80, Club 90, Dragon Fist et Cut of the Beat ont la page **CHARGER** (comme les samplers) : un WAV par pad, pris dans n'importe quel dossier.
- **Boîtes à rythmes** : **GLOBAL** et **ORBI** juste après la touche KIT (plus besoin de défiler après les 16 sons) ; **GLOBAL** réunit la **disposition des pads** et le volume. Les boutons dessinés qui ne menaient nulle part (« Mixage », « Bus », « Groupes », « Retard ») sont partis ; la ligne d'aide dit « rappuyer sur KIT : autres sons ».
- **Pédale de maintien** (CC 64) sur tous les instruments.
- **Arpèges** : l'arpège ne s'arrête plus quand la boucle de la machine revient au début ; il continue son motif.
- **Good Doctor 2** : plus de claquement sur les notes rejouées ; les transpositions 9 à 16 de l'arpège et les emplacements 11 à 32 de la matrice quittent l'écran pour laisser la place à la touche ORBI complète, fin de phrase comprise (ils restent réglables dans GOLEM et joués par les sons d'usine).
- **Orbitorium calé sur la machine** : sa propre horloge régulière, calée sur la position de la machine : plus de coup joué deux fois (un coup bizarre, plus fort, de temps en temps), et les phrases de 8, 16 ou 32 mesures tombent quelle que soit la longueur de la séquence (elles s'arrêtaient à 4 mesures).

**Mise à jour depuis la 1.2.0** : copier les nouveaux dossiers d'instruments `OFAD - VST - …` à la place des anciens (mêmes noms), puis **redémarrer la MPC / Force**. Remplacer aussi les effets par ceux de la 1.3.0 (side-chain) et ajouter **Relais**. Les projets s'ouvrent avec les nouvelles versions, l'Orbitorium y est à l'arrêt.
