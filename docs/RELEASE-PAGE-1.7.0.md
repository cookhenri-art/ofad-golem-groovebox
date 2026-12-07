<p align="center">
  <img src="https://raw.githubusercontent.com/cookhenri-art/ofad-golem-groovebox/main/ui/public/golem/golem-512.png" width="200" alt="OFAD GOLEM">
</p>

<p align="center"><b>🇬🇧 English speakers: <a href="#english-version">full English version below ↓</a></b></p>

<h2 align="center">OFAD GOLEM — Groovebox 1.7.0</h2>

<p align="center"><a href="https://ko-fi.com/ofadgolem"><img src="https://img.shields.io/badge/☕_Offrir_un_café-Ko--fi-FF5E5B?style=for-the-badge" alt="M'offrir un café sur Ko-fi"></a><br>☕ Si GOLEM vous plaît, un café sur <a href="https://ko-fi.com/ofadgolem"><b>Ko-fi</b></a> aide à le garder libre et gratuit.</p>

<p align="center"><b>🔥 La 1.7, ce sont deux nouveaux synthés : Fièvre Rouge et Titane Noir</b>, 192 sons d'usine à eux deux. Et aussi : les préréglages de batterie gardent leurs échantillons, et l'horloge MIDI reçue est bien plus stable.</p>

<p align="center">🔔 <b>Suivez le projet, testez-le et partagez-le un max</b> pour que tout le monde puisse en profiter.</p>

<p align="center">OFAD GOLEM, c'est une groovebox complète dans l'ordinateur, la tablette ou le téléphone, pensée pour <b>toutes les musiques électroniques</b> : techno, house, acid, psytrance, hardtek et tribe, hardcore, drum & bass, électro, ambient, beatmaking, chiptune… 51 instruments, 54 effets, les séquenceurs qu'on connaît tous (pas à pas, verrous, acide, conditions, orbites), 16 pistes, 16 pads, scènes, morceau et montage audio. Logiciel libre (AGPL-3.0).</p>

<table>
<tr>
<td align="center"><img src="https://raw.githubusercontent.com/cookhenri-art/ofad-golem-groovebox/main/docs/img/v170/pc-fievre.jpg" alt="Fièvre Rouge : façade rouge, deux oscillateurs, deux filtres et saturation entre les filtres"><br><b>Fièvre Rouge</b></td>
<td align="center"><img src="https://raw.githubusercontent.com/cookhenri-art/ofad-golem-groovebox/main/docs/img/v170/pc-titane.jpg" alt="Titane Noir : façade anthracite, oscillateur 1 en hyper-scie"><br><b>Titane Noir</b></td>
</tr>
</table>

### 🔥 Fièvre Rouge (Polys)

- Analogique virtuel à **deux filtres en quatre montages** (SER 4, SER 6, PAR 4, SPLIT) et **saturation entre les filtres** (7 courbes).
- Oscillateurs à **forme continue** : de **64 ondes spectrales** à la scie, puis à l'impulsion ; synchro, FM, **unisson** jusqu'à 4 voix par note.
- Enveloppes ADSTR, 3 LFO, chorus et délai.
- **93 sons d'usine** : basses, leads, nappes, plucks, claviers, acid, cordes, cuivres, arpèges, psytrance et effets.

### 🖤 Titane Noir (Nappes)

- Oscillateur 1 en **hyper-scie** (jusqu'à 9 scies), **table d'ondes** ou **formants** ; 3 oscillateurs, modulateur en anneau, sous-oscillateur, bruit.
- Filtre en **échelle** qui oscille seul, 2 filtres, saturations en plus (redresseur, bits, échantillonnage).
- Chorus, délai et réverbération intégrés.
- **99 sons d'usine** : 31 nappes, basses, leads, plucks, claviers, acid, cordes, cuivres, arpèges et effets.

### 🥁 Les préréglages de batterie gardent leurs échantillons

Enregistrer un préréglage de kit (ou de pad) range aussi **les échantillons de ses pads**, dans un dossier « <nom> - échantillons » à côté du préréglage. En le rechargeant, chaque pad retrouve son échantillon (un pad qui n'en avait pas est vidé). Vos anciens préréglages ne touchent pas aux échantillons des pads.

### ⏱️ Horloge MIDI reçue : plus stable, le pas 1 joue

Merci à **gabosogal** pour ses tests avec son Akai Fire sous firmware FLAME :

- **Tempo stable** : GOLEM calcule le tempo sur une droite ajustée à toutes les impulsions, au lieu d'une moyenne trop sensible à la gigue. Avec une horloge qui tremble de ±2 ms à 124 BPM, la 1.6 oscillait entre 122,4 et 125,6 BPM ; la 1.7 reste entre 123,9 et 124,1.
- Nouveau réglage **Lissage** : **Rapide**, **Normal** (par défaut) ou **Stable**, pour les horloges qui tremblent (USB d'un microcontrôleur).
- Nouveau réglage **Décalage** de -50 à +50 ms : pour caler le son de GOLEM sur celui de l'autre machine.
- **La note du pas 1 joue dès le Start** : elle était sautée avant.

<p align="center"><img src="https://raw.githubusercontent.com/cookhenri-art/ofad-golem-groovebox/main/docs/img/v170/pc-sync.jpg" width="820" alt="Réglages › Contrôleur MIDI › Synchro MIDI : Lissage Rapide, Normal, Stable et Décalage"></p>

### ⬇️ Télécharger (en bas de cette page, « Assets »)
| Fichier | Pour quoi |
|---|---|
| **`OFAD-GOLEM-1.7.0-Windows-installateur.exe`** | **Windows** : application, plugin VST3 (au choix), notice, catalogue et sources |
| **`OFAD-GOLEM-1.7.0-Android.apk`** | **Android** : téléphones et tablettes |
| **`Notice-OFAD-GOLEM.pdf`** | Notice de prise en main et **raccourcis**, avec captures annotées (Fièvre Rouge et Titane Noir compris) |
| **`Notice-OFAD-GOLEM-EN.pdf`** | **Manual in English** |
| **`Catalogue-OFAD-GOLEM.pdf`** | Les 51 instruments et les 54 effets, avec leurs façades |
| **`Implementation-MIDI-OFAD-GOLEM.pdf`** | Tout le MIDI de GOLEM : notes, CC, banques et changements de programme, horloge |
| **`OFAD-GOLEM-1.7.0-sources.tar.gz`** | Les sources de cette version (AGPL-3.0) |
| **`OFAD-GOLEM-1.7.0-firmwares-sources.tar.gz`** | Les sources des 15 firmwares fournis avec le FM Player (GPL-3.0 / MPL-2.0) |
| **`SHA256SUMS.txt`** | Les empreintes de tous les fichiers, pour vérifier vos téléchargements |

> **Windows** : le programme n'est pas encore signé. Si Windows affiche « Windows a protégé votre ordinateur », cliquer sur « Informations complémentaires » puis « Exécuter quand même ».

> **Android** : cette APK s'installe **par-dessus la 1.6, la 1.5, la 1.4 ou la 1.3.0 du 27 novembre** (même clé), vos projets restent. Si vous aviez une version plus ancienne (avant le 27 novembre), exportez d'abord vos projets (Réglages › **Exporter une copie…**), désinstallez GOLEM une fois, puis installez cette APK.

### 🍎 Version Mac et iPhone / iPad (essai)

| Fichier | Pour quoi |
|---|---|
| **`OFAD-GOLEM-1.7.0-Mac-app.zip`** | **Mac** : l'application seule, sans logiciel de musique |
| **`OFAD-GOLEM-1.7.0-Mac-AU.zip`** | **Mac** : plugin AU (Logic Pro, GarageBand, Ableton Live…) |
| **`OFAD-GOLEM-1.7.0-Mac-VST3.zip`** | **Mac** : plugin VST3 (Ableton Live, Reaper, Bitwig, Studio One…) |
| **`OFAD-GOLEM-1.7.0-iOS-non-signe.ipa`** | **iPhone / iPad** (essai) : application non signée, à installer avec AltStore ou Sideloadly |

> **Version d'essai** : compilée pour les Mac à puce Apple et Intel (macOS 11 ou plus récent), pas encore testée sur un vrai Mac. Vos retours sont les bienvenus dans l'onglet [Issues](https://github.com/cookhenri-art/ofad-golem-groovebox/issues).
>
> **Installation** — **Application** : décompresser, glisser `Groovebox.app` dans **Applications**. **AU** : `Groovebox.component` dans `~/Bibliothèque/Audio/Plug-Ins/Components`. **VST3** : `Groovebox.vst3` dans `~/Bibliothèque/Audio/Plug-Ins/VST3`.
>
> **Premier lancement** : l'appli n'est pas encore signée par Apple. **Clic droit › Ouvrir**, ou **Réglages Système › Confidentialité et sécurité › Ouvrir quand même**. Si macOS dit que l'appli est « endommagée » : `xattr -cr /Applications/Groovebox.app` dans le Terminal.

Les nouveautés de la 1.6 (synchro par horloge MIDI) : voir la [page de la 1.6.0](https://github.com/cookhenri-art/ofad-golem-groovebox/releases/tag/v1.6.0). Celles de la 1.5 (pianos, guitares, le Cercle, basses acides) : [page de la 1.5.0](https://github.com/cookhenri-art/ofad-golem-groovebox/releases/tag/v1.5.0). Celles de la 1.4 (Orbitorium, Mycélium) : [page de la 1.4.0](https://github.com/cookhenri-art/ofad-golem-groovebox/releases/tag/v1.4.0). Celles de la 1.3 (Gamer Lover, Croc Glacé) : [page de la 1.3.0](https://github.com/cookhenri-art/ofad-golem-groovebox/releases/tag/v1.3.0).

🔔 **Abonnez-vous / suivez le dépôt** (bouton **Watch › Releases** en haut de la page GitHub) pour les dernières mises à jour.

🧪 **Vos retours de test sont précieux** : vos sons préférés de Fièvre Rouge et Titane Noir, ceux qui manquent, comment l'horloge MIDI se comporte avec vos machines, ce qui coince, dans l'onglet **[Issues](https://github.com/cookhenri-art/ofad-golem-groovebox/issues)**.

<sub>OFAD GOLEM est un projet indépendant. Ses instruments et ses effets reprennent des principes de synthèse et de traitement connus, sans utiliser les noms, logos, façades ni sons d'usine d'aucun fabricant. Akai, Fire, M-VAVE et FM-1 sont des marques de leurs propriétaires respectifs ; OFAD GOLEM n'est ni affilié, ni approuvé, ni sponsorisé par eux.</sub>

---


<a id="english-version"></a>

<p align="center">
  <img src="https://raw.githubusercontent.com/cookhenri-art/ofad-golem-groovebox/main/ui/public/golem/golem-512.png" width="120" alt="OFAD GOLEM">
</p>

<h2 align="center">OFAD GOLEM — Groovebox 1.7.0 (English)</h2>

<p align="center"><a href="https://ko-fi.com/ofadgolem"><img src="https://img.shields.io/badge/☕_Buy_me_a_coffee-Ko--fi-FF5E5B?style=for-the-badge" alt="Buy me a coffee on Ko-fi"></a><br>☕ If you like GOLEM, a coffee on <a href="https://ko-fi.com/ofadgolem"><b>Ko-fi</b></a> helps keep it free.</p>

<p align="center"><b>🔥 1.7 brings two new synths: Fièvre Rouge and Titane Noir</b>, 192 factory sounds between them. Also: drum presets keep their samples, and the received MIDI clock is far steadier.</p>

<p align="center">🔔 <b>Follow the project, try it and share it widely</b> so everyone can enjoy it.</p>

<table>
<tr>
<td align="center"><img src="https://raw.githubusercontent.com/cookhenri-art/ofad-golem-groovebox/main/docs/img/v170/en/pc-fievre.jpg" alt="Fièvre Rouge: red panel, two oscillators, two filters and saturation between the filters"><br><b>Fièvre Rouge</b></td>
<td align="center"><img src="https://raw.githubusercontent.com/cookhenri-art/ofad-golem-groovebox/main/docs/img/v170/en/pc-titane.jpg" alt="Titane Noir: anthracite panel, oscillator 1 in hyper-saw mode"><br><b>Titane Noir</b></td>
</tr>
</table>

### 🔥 Fièvre Rouge (Polys)

- Virtual analogue with **two filters in four routings** (SER 4, SER 6, PAR 4, SPLIT) and **saturation between the filters** (7 curves).
- **Continuous-shape** oscillators: from **64 spectral waves** to saw, then pulse; sync, FM, **unison** up to 4 voices per note.
- ADSTR envelopes, 3 LFOs, chorus and delay.
- **93 factory sounds**: basses, leads, pads, plucks, keys, acid, strings, brass, arpeggios, psytrance and effects.

### 🖤 Titane Noir (Pads)

- Oscillator 1 as a **hyper-saw** (up to 9 saws), **wavetable** or **formants**; 3 oscillators, ring modulator, sub, noise.
- Self-oscillating **ladder** filter, 2 filters, extra saturations (rectifier, bits, sample & hold).
- Built-in chorus, delay and reverb.
- **99 factory sounds**: 31 pads, basses, leads, plucks, keys, acid, strings, brass, arpeggios and effects.

### 🥁 Drum presets keep their samples

Saving a kit preset (or a pad preset) also stores **the samples of its pads**, in a "<name> - échantillons" folder next to the preset. Loading it puts each sample back on its pad (a pad that had none is cleared). Your older presets leave the pads' samples untouched.

### ⏱️ Received MIDI clock: steadier, step 1 plays

Thanks to **gabosogal** for testing with his Akai Fire running the FLAME firmware:

- **Steady tempo**: GOLEM computes the tempo from a line fitted to every pulse, instead of an average that was too sensitive to jitter. With a clock jittering by ±2 ms at 124 BPM, 1.6 swung between 122.4 and 125.6 BPM; 1.7 stays between 123.9 and 124.1.
- New **Smoothing** setting: **Fast**, **Normal** (default) or **Stable**, for jittery clocks (USB from a microcontroller).
- New **Offset** setting from -50 to +50 ms: to line GOLEM's sound up with the other machine's.
- **The note on step 1 plays right from Start**: it used to be skipped.

<p align="center"><img src="https://raw.githubusercontent.com/cookhenri-art/ofad-golem-groovebox/main/docs/img/v170/en/pc-sync.jpg" width="820" alt="Settings › MIDI controller › MIDI sync: Smoothing Fast, Normal, Stable and Offset"></p>

### ⬇️ Download (at the bottom of this page, "Assets")
| File | What for |
|---|---|
| **`OFAD-GOLEM-1.7.0-Windows-installateur.exe`** | **Windows**: application, VST3 plugin (optional), manual, catalogue and sources |
| **`OFAD-GOLEM-1.7.0-Android.apk`** | **Android**: phones and tablets |
| **`Notice-OFAD-GOLEM-EN.pdf`** | **Manual in English**: getting started and **shortcuts**, with annotated screenshots (Fièvre Rouge and Titane Noir included) |
| **`Notice-OFAD-GOLEM.pdf`** | The same manual in French |
| **`Catalogue-OFAD-GOLEM.pdf`** | The 51 instruments and 54 effects, with their panels |
| **`Implementation-MIDI-OFAD-GOLEM.pdf`** | All of GOLEM's MIDI: notes, CC, banks and program changes, clock |
| **`OFAD-GOLEM-1.7.0-sources.tar.gz`** | Source code of this release (AGPL-3.0) |
| **`OFAD-GOLEM-1.7.0-firmwares-sources.tar.gz`** | Sources of the 15 firmwares bundled with the FM Player (GPL-3.0 / MPL-2.0) |
| **`SHA256SUMS.txt`** | Checksums of every file, to verify your downloads |

> **Windows**: the program is not signed yet. If Windows shows "Windows protected your PC", click "More info" then "Run anyway".

> **Android**: this APK installs **over 1.6, 1.5, 1.4 or the 1.3.0 of 27 November** (same key), your projects stay. If you had an older version (before 27 November), export your projects first (Settings › **Export a copy…**), uninstall GOLEM once, then install this APK.

### 🍎 Mac and iPhone / iPad (preview)

| File | What for |
|---|---|
| **`OFAD-GOLEM-1.7.0-Mac-app.zip`** | **Mac**: the standalone app, no music software needed |
| **`OFAD-GOLEM-1.7.0-Mac-AU.zip`** | **Mac**: AU plugin (Logic Pro, GarageBand, Ableton Live…) |
| **`OFAD-GOLEM-1.7.0-Mac-VST3.zip`** | **Mac**: VST3 plugin (Ableton Live, Reaper, Bitwig, Studio One…) |
| **`OFAD-GOLEM-1.7.0-iOS-non-signe.ipa`** | **iPhone / iPad** (preview): unsigned app, install with AltStore or Sideloadly |

> **Preview build**: compiled for Apple silicon and Intel Macs (macOS 11 or later), not yet tested on a real Mac. Feedback is welcome in [Issues](https://github.com/cookhenri-art/ofad-golem-groovebox/issues).
>
> **Install** — **App**: unzip, drag `Groovebox.app` to **Applications**. **AU**: `Groovebox.component` into `~/Library/Audio/Plug-Ins/Components`. **VST3**: `Groovebox.vst3` into `~/Library/Audio/Plug-Ins/VST3`.
>
> **First launch**: the app is not signed by Apple yet. **Right-click › Open**, or **System Settings › Privacy & Security › Open Anyway**. If macOS says the app is "damaged": `xattr -cr /Applications/Groovebox.app` in Terminal.

Everything new in 1.6 (MIDI clock sync): see the [1.6.0 page](https://github.com/cookhenri-art/ofad-golem-groovebox/releases/tag/v1.6.0). In 1.5 (pianos, guitars, the Circle, acid basses): [1.5.0 page](https://github.com/cookhenri-art/ofad-golem-groovebox/releases/tag/v1.5.0). In 1.4 (Orbitorium, Mycelium): [1.4.0 page](https://github.com/cookhenri-art/ofad-golem-groovebox/releases/tag/v1.4.0). In 1.3 (Gamer Lover, Frost Fang): [1.3.0 page](https://github.com/cookhenri-art/ofad-golem-groovebox/releases/tag/v1.3.0).

🧪 **Your test feedback matters**: your favourite Fièvre Rouge and Titane Noir sounds, the ones you miss, how the MIDI clock behaves with your gear, what gets in the way, in the **[Issues](https://github.com/cookhenri-art/ofad-golem-groovebox/issues)** tab.

<sub>OFAD GOLEM is an independent project. Its instruments and effects follow well-known synthesis and processing principles, without using any manufacturer's names, logos, panels or factory sounds. Akai, Fire, M-VAVE and FM-1 are trademarks of their respective owners; OFAD GOLEM is not affiliated with, endorsed or sponsored by them.</sub>
