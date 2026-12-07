![OFAD GOLEM for MPC & Force 1.4.0](https://github.com/cookhenri-art/ofad-golem-groovebox/releases/download/mpc-1.4.0/OFAD-GOLEM-MPC-1.4.0-preview-EN.jpg)

<p align="center"><a href="https://ko-fi.com/ofadgolem"><img src="https://img.shields.io/badge/☕_Buy_me_a_coffee-Ko--fi-FF5E5B?style=for-the-badge" alt="Buy me a coffee on Ko-fi"></a><br>☕ If you like GOLEM, a coffee on <a href="https://ko-fi.com/ofadgolem"><b>Ko-fi</b></a> helps keep it free.</p>

**44 instruments** from the OFAD GOLEM groovebox as plugins for **MPC and Force standalone** (32-bit Force / MPC Live / X / One and 64-bit MPC Live II / One+ / Key / X SE), and **59 effects** (with the new **Relay**, for the side-chain), in **French and English** versions. Free and open source (AGPL-3.0-or-later). Engine: OFAD GOLEM 1.7.0.

## What's new since 1.2.0

### Nine new instruments

- **Fièvre Rouge** (*Poly - Fievre Rouge*) — virtual analogue with **two filters in four routings** and **saturation between the filters**, oscillators morphing from 64 spectral waves to saw and pulse, unison up to 4 voices per note; 93 factory sounds.
- **Titane Noir** (*Nappe - Titane Noir*) — **hyper-saw** (up to 9 saws), wavetable or formants, 3 oscillators, self-oscillating ladder filter, built-in chorus, delay and reverb; 99 factory sounds.
- **Concert piano** and **Electric piano** (*Clavier - …*) — physically modelled, no samples: strings, felt hammers, soundboard and lid; tines or reeds, pickup distance, tremolo and chorus.
- **Nylon guitar** and **Electric guitar** (*Guitare - …*) — modelled, played like a guitarist would: one note per string, strumming, fingerpicking, bass + chord; pickups and amp on the electric.
- **Acid Crunch** (*Basse - Acid Crunch*) — the acid engine with a two-note vibrato and 6 distortions.
- **Mycelium** — the instrument invented for GOLEM: a spark (strike, breath, bow, showers, spores) travels through **three nested delay chambers** that sing the note, resonate or echo, and the sound **mutates on every pass**. The first key, **GESTES**, puts its **16 gestures on the 16 Q-Links**; 88 factory sounds, including a gamelan bank. Heavy: one at a time on a 32-bit Force.
- **Frost Fang** (*Croc Glacé*) — the psy wavetable synth with the ORB and the LFO sequencer; 44 factory sounds. Heavy: one at a time on a 32-bit Force.

### Acid Lover rebuilt

Rebuilt from measurements of the original sequencer bass (square and saw, diode-ladder filter, accents that build up, slide), plus pedal-style distortion, echo and reverb; 29 factory sounds.

### The Orbitorium on every synth and drum machine

Every synth and every drum machine gets an **ORBI** key, right after the first key (on drum machines, after GLOBAL): the Orbitorium of GOLEM, which plays **while the machine plays**, in time with its tempo and loop. There is no animated diagram on the machine, and no "Print": a plugin cannot write notes into the machine's sequences.

- **Synths: the Circle** — the root at the centre and one ring per interval (2nd… octave), each with its own **life line** of 8 cells (rest, A, B). **ORBI preset** offers **Init** and the **59 Circle presets** of GOLEM, by role and style (acid, techno, trance, psytrance, goa, hardcore, free party, piano and guitar…). **Ring** chooses the root or one of the seven rings; the CIRCLE screens set it: mother, answers to, placement, **figure** (94: repeats, runs, arpeggios, octave bounces, ornaments, style riffs), value, variant B, slide, accent, the **8 life cells**, then the line's rhythm, note and octave, the **chain** of figures and how the motif comes back. Also on the ORBI key: scale (33, including 18 world scales), tonic, progression, chord voicing, accent strength, circle of fifths, phrase ends (every 1 to 32 bars) and **Composition** (sevenths, inversions, phrase forms, borrowed chords). Up to **7 screens**; long names stay readable on the machine ("Montee 3-5-8", "Rebond 1-8-1"…).
- **Drum machines**: orbits that play the sounds of the kit; **58 style presets** (also breakbeat, big beat, electro, build-ups and breaks), **39 ensemble variations** at the end of each phrase (rolling breaks, accelerating rolls, triplets, snare build-ups, toms, kick rolls, stutter, half-time, reversed…) and the downbeat; on each orbit, a **phrase end** every 1 to 32 bars.
- The Orbitorium keeps its own steady clock, set on the machine's position: no hit played twice, and phrases of 8, 16 or 32 bars land whatever the length of the sequence. As in GOLEM, the three samplers have no Orbitorium.

### Side-chain on the machine

On the machine an effect only hears its own track. The five OFAD compressors (Lumen, Thunder, Cement, Scalpel, Velvet) now offer **Internal**, **Bus 1 to 4** — filled by the new **Relay** effect (*Side-chain - Relay*) inserted on the track that drives (the kick), with its output normal or muted — and **Pump 1/2, 1/4, 1/8**, a pump in time with the machine's tempo without a kick track.

### Also new

- **Your samples on the drum machines**: Electronic kit, Boom 80, Club 90, Dragon Fist and Cut of the Beat get the **LOAD** page: one WAV per pad, from any folder. **GLOBAL** and **ORBI** come right after the KIT key.
- **Drum machines**: retrigger and held playback as in GOLEM, sounds cut cleanly when the preset changes.
- **Sustain pedal** (CC 64) on every instrument; the arpeggio no longer stops when the machine's loop goes back to the start.
- **Good Doctor 2**: no more click on retriggered notes.
- Engine of GOLEM 1.7.0 (sounds and fixes).

## Upgrading from 1.2.0

1. Copy the new `OFAD - VST - …` folders (instruments **and** effects) over the old ones (same names), add the new ones (9 instruments and **Relay**), then **restart the MPC / Force** (it keeps the old screens and Q-Links until it restarts).
2. Projects saved with 1.2.0 open with the new versions; the Orbitorium is off in them.

## Download

| File | Contents |
|---|---|
| `OFAD-GOLEM-MPC-Instruments-1.4.0-EN.zip` | 44 instruments, English version |
| `OFAD-GOLEM-MPC-Instruments-1.4.0.zip` | 44 instruments, French version |
| `OFAD-GOLEM-MPC-Effects-1.4.0-EN.zip` · `OFAD-GOLEM-MPC-Effects-1.4.0.zip` | 59 effects (English / French) |
| `OFAD-GOLEM-MPC-Screenshots-1.4.0-EN.zip` · `OFAD-GOLEM-MPC-Screenshots-1.4.0.zip` | One screenshot per plugin (English / French) |
| `OFAD-GOLEM-MPC-sources-1.4.0.tar.gz` | Source code |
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

![OFAD GOLEM pour MPC et Force 1.4.0](https://github.com/cookhenri-art/ofad-golem-groovebox/releases/download/mpc-1.4.0/OFAD-GOLEM-MPC-1.4.0-apercu.jpg)

<p align="center"><a href="https://ko-fi.com/ofadgolem"><img src="https://img.shields.io/badge/☕_Offrir_un_café-Ko--fi-FF5E5B?style=for-the-badge" alt="M'offrir un café sur Ko-fi"></a></p>

**44 instruments** de la groovebox OFAD GOLEM en greffons pour MPC et Force, et **59 effets** (avec le nouveau **Relais**, pour le side-chain), en version française et en version anglaise, gratuits et libres. Moteur : OFAD GOLEM 1.7.0.

**Nouveautés depuis la 1.2.0**
- **Neuf nouveaux instruments** : **Fièvre Rouge** (deux filtres en quatre montages, saturation entre les filtres, 93 sons), **Titane Noir** (hyper-scie, table d'ondes ou formants, filtre en échelle, chorus, délai et réverbération, 99 sons), **Piano de concert** et **Piano électrique** (modélisés, aucun échantillon), **Guitare nylon** et **Guitare électrique** (modélisées, jouées comme par un guitariste), **Acid Crunch** (vibrato à deux notes, 6 distorsions), **Mycélium** (l'instrument inventé pour GOLEM : une étincelle traverse trois chambres de délais imbriquées et le son mute à chaque tour ; la touche **GESTES** met ses **16 gestes sur les 16 Q-Links** ; 88 sons) et **Croc Glacé** (le synthé psy à tables d'ondes, à l'ORB et au séquenceur de LFO ; 44 sons). Mycélium et Croc Glacé sont lourds : un seul à la fois sur une Force 32 bits.
- **Acid Lover refait** : recalculé à partir de la vraie basse à séquenceur, avec distorsion façon pédale, écho et réverbération ; 29 sons.
- **L'Orbitorium sur tous les synthés et toutes les boîtes à rythmes**, touche **ORBI**, qui joue pendant la lecture de la machine, à son tempo et dans sa boucle. **Synthés : le Cercle** — la fondamentale au centre et un anneau par écart, une **ligne de vie** de 8 cases par note ; **ORBI préréglage** propose **Init** et les **59 préréglages du Cercle** ; **Anneau** choisit la note, et les écrans CERCLE la règlent (mère, répond à, placement, **figure** parmi 94, valeur, variante B, glissé, accent, les **8 cases de vie**, rythme, note et octave de la ligne, **enchaînement** des figures, retour du motif) ; aussi gamme (33, dont 18 gammes du monde), tonique, progression, voix des accords, force des accents, cycle des quintes, fins de phrase et **Composition**. Jusqu'à **7 écrans** ; les noms longs restent lisibles (« Montee 3-5-8 »…). **Boîtes à rythmes** : les orbites jouent les sons du kit, **58 préréglages** par style, **39 variations d'ensemble** de fin de phrase et premier temps, fin de phrase sur chaque orbite. Horloge régulière calée sur la machine : plus de coup joué deux fois. Les trois samplers n'ont pas d'Orbitorium.
- **Side-chain sur la machine** : les cinq compresseurs OFAD proposent **Interne**, **Bus 1 à 4** — remplis par le nouvel effet **Relais** posé sur la piste qui pilote (la grosse caisse), sortie normale ou coupée — et **Pompe 1/2, 1/4, 1/8** au tempo de la machine.
- **Vos samples sur les boîtes à rythmes** (page **CHARGER**, un WAV par pad), **GLOBAL** et **ORBI** juste après KIT ; redéclenchement et lecture tenue comme dans GOLEM ; **pédale de maintien** sur tous les instruments ; l'arpège ne s'arrête plus quand la boucle revient au début ; Good Doctor 2 sans claquement.

**Mise à jour depuis la 1.2.0** : copier les nouveaux dossiers `OFAD - VST - …` (instruments **et** effets) à la place des anciens (mêmes noms), ajouter les nouveaux (9 instruments et **Relais**), puis **redémarrer la MPC / Force**. Les projets de la 1.2.0 s'ouvrent avec les nouvelles versions, l'Orbitorium y est à l'arrêt.
