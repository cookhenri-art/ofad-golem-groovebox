<p align="center">
  <img src="https://raw.githubusercontent.com/cookhenri-art/ofad-golem-groovebox/main/ui/public/golem/golem-512.png" width="200" alt="OFAD GOLEM">
</p>

<p align="center"><b>🇬🇧 English speakers: <a href="#english-version">full English version below ↓</a></b></p>

<h2 align="center">OFAD GOLEM — Groovebox 1.6.0</h2>

<p align="center"><a href="https://ko-fi.com/ofadgolem"><img src="https://img.shields.io/badge/☕_Offrir_un_café-Ko--fi-FF5E5B?style=for-the-badge" alt="M'offrir un café sur Ko-fi"></a><br>☕ Si GOLEM vous plaît, un café sur <a href="https://ko-fi.com/ofadgolem"><b>Ko-fi</b></a> aide à le garder libre et gratuit.</p>

<p align="center"><b>⏱️ La 1.6, c'est la synchro par horloge MIDI</b> : GOLEM suit votre séquenceur externe, ou c'est lui qui donne le tempo à vos machines. Demandé par un utilisateur, fait pour ceux qui jouent avec du matériel.</p>

<p align="center">🔔 <b>Suivez le projet, testez-le et partagez-le un max</b> pour que tout le monde puisse en profiter.</p>

<p align="center">OFAD GOLEM, c'est une groovebox complète dans l'ordinateur, la tablette ou le téléphone, pensée pour <b>toutes les musiques électroniques</b> : techno, house, acid, psytrance, hardtek et tribe, hardcore, drum & bass, électro, ambient, beatmaking, chiptune… 49 instruments, 54 effets, les séquenceurs qu'on connaît tous (pas à pas, verrous, acide, conditions, orbites), 16 pistes, 16 pads, scènes, morceau et montage audio. Logiciel libre (AGPL-3.0).</p>

<p align="center"><img src="https://raw.githubusercontent.com/cookhenri-art/ofad-golem-groovebox/main/docs/img/v160/pc-sync.jpg" width="820" alt="Réglages › Contrôleur MIDI › Synchro MIDI : tempo interne, horloge MIDI externe, envoyer l'horloge"></p>

### ⏱️ En vedette : la synchro par horloge MIDI

Réglages › **Contrôleur MIDI** › **Synchro MIDI**.

- **Horloge MIDI externe** : GOLEM suit un séquenceur, une boîte à rythmes ou un logiciel qui envoie son horloge MIDI — le **tempo**, **Start**, **Stop**, **Continue** et la **position dans le morceau** (SPP). Le témoin affiche le tempo reçu.
- **Calé sans à-coups** : les impulsions d'horloge n'arrivent jamais pile à l'heure (câbles, pilotes, Bluetooth). GOLEM corrige son tempo **en douceur** pour rester calé : ni saut, ni note rejouée.
- **Envoyer l'horloge** : GOLEM devient le maître et envoie son horloge, Start, Stop et la position à l'appareil choisi pour les pistes MIDI — un séquenceur, une boîte à rythmes, un **FM-1**… suivent son tempo. Dans un logiciel hôte, l'horloge part par la sortie MIDI du greffon.
- **Zéro latence en plus** : la synchro est **coupée par défaut**. Coupée, GOLEM ne fait aucun calcul de plus : ceux qui jouent sans synchro gardent exactement la même réactivité.
- Le **FM Player** suit le tempo de GOLEM : avec la synchro externe, ses firmwares suivent aussi votre séquenceur.
- Tout le détail (messages, retard, arrêt sans horloge) au § 9 de l'**Implémentation MIDI** (PDF ci-dessous).

### 🎹 Depuis la 1.5 : pianos, guitares, le Cercle et les basses acides

- **Deux pianos et deux guitares modélisés** (aucun échantillon), joués comme par un musicien.
- **L'Orbitorium mélodique revu : le Cercle** — la fondamentale et ses écarts, une ligne de vie par note, 94 figures, 59 préréglages.
- **Les basses acides refaites** : l'**Acid Lover** et l'**Acid Crunch** sur un moteur recalculé à partir de la vraie basse à séquenceur ; distorsion façon pédale, écho et réverbération sur l'Acid Lover.
- **Téléphones modestes** : sortie audio **Stable**.

<table>
<tr>
<td align="center"><img src="https://raw.githubusercontent.com/cookhenri-art/ofad-golem-groovebox/main/docs/img/v150/pc-piano.jpg" alt="Le piano de concert"><br><b>Piano de concert</b></td>
<td align="center"><img src="https://raw.githubusercontent.com/cookhenri-art/ofad-golem-groovebox/main/docs/img/v150/pc-cercle.jpg" alt="Le Cercle de l'Orbitorium"><br><b>Le Cercle</b></td>
</tr>
<tr>
<td align="center"><img src="https://raw.githubusercontent.com/cookhenri-art/ofad-golem-groovebox/main/docs/img/v150/pc-acid.jpg" alt="L'Acid Lover refait"><br><b>Acid Lover</b></td>
<td align="center"><img src="https://raw.githubusercontent.com/cookhenri-art/ofad-golem-groovebox/main/docs/img/v150/pc-crunch.jpg" alt="Acid Crunch"><br><b>Acid Crunch</b></td>
</tr>
</table>

### ⬇️ Télécharger (en bas de cette page, « Assets »)
| Fichier | Pour quoi |
|---|---|
| **`OFAD-GOLEM-1.6.0-Windows-installateur.exe`** | **Windows** : application, plugin VST3 (au choix), notice, catalogue et sources |
| **`OFAD-GOLEM-1.6.0-Android.apk`** | **Android** : téléphones et tablettes |
| **`Notice-OFAD-GOLEM.pdf`** | Notice de prise en main et **raccourcis**, avec captures annotées (pianos et guitares, Acid Crunch, le Cercle, Mycélium, l'Orbitorium, Gamer Lover, Croc Glacé, Kick Forge, Good Doctor 2 et Micro Tonnerre compris) |
| **`Notice-OFAD-GOLEM-EN.pdf`** | **Manual in English** |
| **`Catalogue-OFAD-GOLEM.pdf`** | Les 49 instruments et les 54 effets, avec leurs façades |
| **`Implementation-MIDI-OFAD-GOLEM.pdf`** | Tout le MIDI de GOLEM : notes, CC, banques et changements de programme, horloge |
| **`OFAD-GOLEM-1.6.0-sources.tar.gz`** | Les sources de cette version (AGPL-3.0) |
| **`OFAD-GOLEM-1.6.0-firmwares-sources.tar.gz`** | Les sources des 15 firmwares fournis avec le FM Player (GPL-3.0 / MPL-2.0) |
| **`SHA256SUMS.txt`** | Les empreintes de tous les fichiers, pour vérifier vos téléchargements |

> **Windows** : le programme n'est pas encore signé. Si Windows affiche « Windows a protégé votre ordinateur », cliquer sur « Informations complémentaires » puis « Exécuter quand même ».

> **Android** : cette APK s'installe **par-dessus la 1.4.0 ou la 1.3.0 du 27 novembre** (même clé), vos projets restent. Si vous aviez une version plus ancienne (avant le 27 novembre), exportez d'abord vos projets (Réglages › **Exporter une copie…**), désinstallez GOLEM une fois, puis installez cette APK. Pour la télécommande par câble, choisir « MIDI » dans la notification USB du téléphone.

### 🍎 Version Mac et iPhone / iPad (essai)

| Fichier | Pour quoi |
|---|---|
| **`OFAD-GOLEM-1.6.0-Mac-app.zip`** | **Mac** : l'application seule, sans logiciel de musique |
| **`OFAD-GOLEM-1.6.0-Mac-AU.zip`** | **Mac** : plugin AU (Logic Pro, GarageBand, Ableton Live…) |
| **`OFAD-GOLEM-1.6.0-Mac-VST3.zip`** | **Mac** : plugin VST3 (Ableton Live, Reaper, Bitwig, Studio One…) |
| **`OFAD-GOLEM-1.6.0-iOS-non-signe.ipa`** | **iPhone / iPad** (essai) : application non signée, à installer avec AltStore ou Sideloadly |

> **Version d'essai** : compilée pour les Mac à puce Apple et Intel (macOS 11 ou plus récent), pas encore testée sur un vrai Mac. Sur Mac, la piste MIDI joue aussi en **Bluetooth MIDI** (appairage dans « Configuration audio et MIDI »), et macOS demande l'accès au **réseau local** pour la télécommande Wi-Fi. Vos retours sont les bienvenus dans l'onglet [Issues](https://github.com/cookhenri-art/ofad-golem-groovebox/issues).
>
> **Installation** — **Application** : décompresser, glisser `Groovebox.app` dans **Applications**. **AU** : `Groovebox.component` dans `~/Bibliothèque/Audio/Plug-Ins/Components`. **VST3** : `Groovebox.vst3` dans `~/Bibliothèque/Audio/Plug-Ins/VST3`.
>
> **Premier lancement** : l'appli n'est pas encore signée par Apple. **Clic droit › Ouvrir**, ou **Réglages Système › Confidentialité et sécurité › Ouvrir quand même**. Si macOS dit que l'appli est « endommagée » : `xattr -cr /Applications/Groovebox.app` dans le Terminal.

### 🎹 Les 49 instruments et 🎚️ les 54 effets

<p align="center">
  <img src="https://raw.githubusercontent.com/cookhenri-art/ofad-golem-groovebox/main/docs/img/galerie/instruments-1.jpg" alt="Instruments : batteries et basses">
  <img src="https://raw.githubusercontent.com/cookhenri-art/ofad-golem-groovebox/main/docs/img/galerie/instruments-2.jpg" alt="Instruments : polys, nappes, sampler">
  <img src="https://raw.githubusercontent.com/cookhenri-art/ofad-golem-groovebox/main/docs/img/galerie/instruments-3.jpg" alt="Instruments : synthés FM et drones">
  <img src="https://raw.githubusercontent.com/cookhenri-art/ofad-golem-groovebox/main/docs/img/galerie/instruments-4.jpg" alt="Instruments : vocodeurs, Pieuvre 8, entrée audio, Glutamake, Good Doctor">
  <img src="https://raw.githubusercontent.com/cookhenri-art/ofad-golem-groovebox/main/docs/img/galerie/instruments-5.jpg" alt="Instruments : FM Player et Piste MIDI">
  <img src="https://raw.githubusercontent.com/cookhenri-art/ofad-golem-groovebox/main/docs/img/galerie/instruments-6.jpg" alt="Instruments : Good Doctor 2, Micro Tonnerre, Kick Forge, Gamer Lover">
  <img src="https://raw.githubusercontent.com/cookhenri-art/ofad-golem-groovebox/main/docs/img/galerie/instruments-7.jpg" alt="Croc Glacé : Son, ORB, SEQ, Effets">
  <img src="https://raw.githubusercontent.com/cookhenri-art/ofad-golem-groovebox/main/docs/img/galerie/instruments-8.jpg" alt="1.5 : piano de concert, piano électrique, guitares nylon et électrique, Acid Crunch">
</p>

<p align="center">
  <img src="https://raw.githubusercontent.com/cookhenri-art/ofad-golem-groovebox/main/docs/img/galerie/effets-1.jpg" alt="Effets : égaliseurs et compresseurs">
  <img src="https://raw.githubusercontent.com/cookhenri-art/ofad-golem-groovebox/main/docs/img/galerie/effets-2.jpg" alt="Effets : saturations, échos, réverbérations">
  <img src="https://raw.githubusercontent.com/cookhenri-art/ofad-golem-groovebox/main/docs/img/galerie/effets-3.jpg" alt="Effets : modulations et filtres">
  <img src="https://raw.githubusercontent.com/cookhenri-art/ofad-golem-groovebox/main/docs/img/galerie/effets-4.jpg" alt="Effets : multi-effet et boucleur">
  <img src="https://raw.githubusercontent.com/cookhenri-art/ofad-golem-groovebox/main/docs/img/galerie/effets-5.jpg" alt="Effets : Golem Titan FX et Restauration">
</p>

Les nouveautés de la 1.4 (Orbitorium, Mycélium) : voir la [page de la 1.4.0](https://github.com/cookhenri-art/ofad-golem-groovebox/releases/tag/v1.4.0). Celles de la 1.3 (Gamer Lover, Croc Glacé) : voir la [page de la 1.3.0](https://github.com/cookhenri-art/ofad-golem-groovebox/releases/tag/v1.3.0). Celles de la 1.2 : [page de la 1.2.0](https://github.com/cookhenri-art/ofad-golem-groovebox/releases/tag/v1.2.0). Celles de la 1.1 : [page de la 1.1.0](https://github.com/cookhenri-art/ofad-golem-groovebox/releases/tag/v1.1.0). Celles de la 1.0 (FM Player et ses 15 firmwares libres, workflow à une seule vue, écran Jeu, mode Grand…) : [page de la 1.0.0](https://github.com/cookhenri-art/ofad-golem-groovebox/releases/tag/v1.0.0).

🔔 **Abonnez-vous / suivez le dépôt** (bouton **Watch › Releases** en haut de la page GitHub) pour les dernières mises à jour.

🧪 **Vos retours de test sont précieux** : vos sons préférés des pianos, des guitares et de l'Acid Crunch, les lignes du Cercle que vous aimez, les styles qui vous manquent, comment GOLEM tourne sur votre téléphone, ce qui coince, dans l'onglet **[Issues](https://github.com/cookhenri-art/ofad-golem-groovebox/issues)**.

<sub>OFAD GOLEM est un projet indépendant. Ses instruments et ses effets reprennent des principes de synthèse et de traitement connus, sans utiliser les noms, logos, façades ni sons d'usine d'aucun fabricant. M-VAVE et FM-1 sont des marques de leurs propriétaires respectifs ; OFAD GOLEM n'est ni affilié, ni approuvé, ni sponsorisé par M-VAVE.</sub>

---


<a id="english-version"></a>

<p align="center">
  <img src="https://raw.githubusercontent.com/cookhenri-art/ofad-golem-groovebox/main/ui/public/golem/golem-512.png" width="120" alt="OFAD GOLEM">
</p>

<h2 align="center">OFAD GOLEM — Groovebox 1.6.0 (English)</h2>

<p align="center"><a href="https://ko-fi.com/ofadgolem"><img src="https://img.shields.io/badge/☕_Buy_me_a_coffee-Ko--fi-FF5E5B?style=for-the-badge" alt="Buy me a coffee on Ko-fi"></a><br>☕ If you like GOLEM, a coffee on <a href="https://ko-fi.com/ofadgolem"><b>Ko-fi</b></a> helps keep it free.</p>

<p align="center"><b>⏱️ 1.6 is all about MIDI clock sync</b>: GOLEM follows your external sequencer, or gives the tempo to your gear. Requested by a user, made for people who play with hardware.</p>

<p align="center">🔔 <b>Follow the project, try it and share it widely</b> so everyone can enjoy it.</p>

<p align="center"><img src="https://raw.githubusercontent.com/cookhenri-art/ofad-golem-groovebox/main/docs/img/v160/en/pc-sync.jpg" width="820" alt="Settings › MIDI controller › MIDI sync: internal tempo, external MIDI clock, send clock"></p>

### ⏱️ Spotlight: MIDI clock sync

Settings › **MIDI controller** › **MIDI sync**.

- **External MIDI clock**: GOLEM follows a sequencer, drum machine or software sending MIDI clock — **tempo**, **Start**, **Stop**, **Continue** and **song position** (SPP). The indicator shows the received tempo.
- **Locked without jumps**: clock pulses never arrive exactly on time (cables, drivers, Bluetooth). GOLEM **smoothly** corrects its tempo to stay locked: no jumps, no retriggered notes.
- **Send clock**: GOLEM becomes the master and sends its clock, Start, Stop and song position to the device chosen for MIDI tracks — a sequencer, drum machine, **FM-1**… follow its tempo. In host software, the clock goes out through the plugin's MIDI output.
- **Zero added latency**: sync is **off by default**. When off, GOLEM does no extra work: people playing without sync keep exactly the same responsiveness.
- The **FM Player** follows GOLEM's tempo: with external sync, its firmwares follow your sequencer too.
- All the details (messages, delay, stopping without clock) in § 9 of the **MIDI implementation** (PDF below).

### 🎹 Since 1.5: pianos, guitars, the Circle and the acid basses

- **Two pianos and two guitars, physically modelled** (no samples), played like a musician would.
- **The melodic Orbitorium, reworked: the Circle** — the root and its intervals, a life line per note, 94 figures, 59 presets.
- **The acid basses rebuilt**: **Acid Lover** and **Acid Crunch** on an engine rebuilt from the original sequencer bass; pedal-style distortion, echo and reverb on Acid Lover.
- **Modest phones**: **Stable** audio output.

<table>
<tr>
<td align="center"><img src="https://raw.githubusercontent.com/cookhenri-art/ofad-golem-groovebox/main/docs/img/v150/en/pc-piano.jpg" alt="The concert piano"><br><b>Concert piano</b></td>
<td align="center"><img src="https://raw.githubusercontent.com/cookhenri-art/ofad-golem-groovebox/main/docs/img/v150/en/pc-cercle.jpg" alt="The Orbitorium's Circle"><br><b>The Circle</b></td>
</tr>
<tr>
<td align="center"><img src="https://raw.githubusercontent.com/cookhenri-art/ofad-golem-groovebox/main/docs/img/v150/en/pc-acid.jpg" alt="The rebuilt Acid Lover"><br><b>Acid Lover</b></td>
<td align="center"><img src="https://raw.githubusercontent.com/cookhenri-art/ofad-golem-groovebox/main/docs/img/v150/en/pc-crunch.jpg" alt="Acid Crunch"><br><b>Acid Crunch</b></td>
</tr>
</table>

### ⬇️ Download (at the bottom of this page, "Assets")
| File | What for |
|---|---|
| **`OFAD-GOLEM-1.6.0-Windows-installateur.exe`** | **Windows**: application, VST3 plugin (optional), manual, catalogue and sources |
| **`OFAD-GOLEM-1.6.0-Android.apk`** | **Android**: phones and tablets |
| **`Notice-OFAD-GOLEM-EN.pdf`** | **Manual in English**: getting started and **shortcuts**, with annotated screenshots (pianos and guitars, Acid Crunch, the Circle, Mycelium, the Orbitorium, Gamer Lover, Frost Fang, Kick Forge, Good Doctor 2 and Micro Tonnerre included) |
| **`Notice-OFAD-GOLEM.pdf`** | The same manual in French |
| **`Catalogue-OFAD-GOLEM.pdf`** | The 49 instruments and 54 effects, with their panels |
| **`Implementation-MIDI-OFAD-GOLEM.pdf`** | All of GOLEM's MIDI: notes, CC, banks and program changes, clock |
| **`OFAD-GOLEM-1.6.0-sources.tar.gz`** | Source code of this release (AGPL-3.0) |
| **`OFAD-GOLEM-1.6.0-firmwares-sources.tar.gz`** | Sources of the 15 firmwares bundled with the FM Player (GPL-3.0 / MPL-2.0) |
| **`SHA256SUMS.txt`** | Checksums of every file, to verify your downloads |

> **Windows**: the program is not signed yet. If Windows shows "Windows protected your PC", click "More info" then "Run anyway".

> **Android**: this APK installs **over the 1.4.0 or the 1.3.0 of 27 November** (same key), your projects stay. If you had an older version (before 27 November), export your projects first (Settings › **Export a copy…**), uninstall GOLEM once, then install this APK. For the cable remote, choose "MIDI" in the phone's USB notification.

### 🍎 Mac and iPhone / iPad (preview)

| File | What for |
|---|---|
| **`OFAD-GOLEM-1.6.0-Mac-app.zip`** | **Mac**: the standalone app, no music software needed |
| **`OFAD-GOLEM-1.6.0-Mac-AU.zip`** | **Mac**: AU plugin (Logic Pro, GarageBand, Ableton Live…) |
| **`OFAD-GOLEM-1.6.0-Mac-VST3.zip`** | **Mac**: VST3 plugin (Ableton Live, Reaper, Bitwig, Studio One…) |
| **`OFAD-GOLEM-1.6.0-iOS-non-signe.ipa`** | **iPhone / iPad** (preview): unsigned app, install with AltStore or Sideloadly |

> **Preview build**: compiled for Apple silicon and Intel Macs (macOS 11 or later), not yet tested on a real Mac. On Mac the MIDI track also plays over **Bluetooth MIDI** (pair in "Audio MIDI Setup"), and macOS asks for **local network** access for the Wi-Fi remote. Feedback is welcome in [Issues](https://github.com/cookhenri-art/ofad-golem-groovebox/issues).
>
> **Install** — **App**: unzip, drag `Groovebox.app` to **Applications**. **AU**: `Groovebox.component` into `~/Library/Audio/Plug-Ins/Components`. **VST3**: `Groovebox.vst3` into `~/Library/Audio/Plug-Ins/VST3`.
>
> **First launch**: the app is not signed by Apple yet. **Right-click › Open**, or **System Settings › Privacy & Security › Open Anyway**. If macOS says the app is "damaged": `xattr -cr /Applications/Groovebox.app` in Terminal.

Everything new in 1.4 (Orbitorium, Mycelium): see the [1.4.0 page](https://github.com/cookhenri-art/ofad-golem-groovebox/releases/tag/v1.4.0). In 1.3 (Gamer Lover, Frost Fang): see the [1.3.0 page](https://github.com/cookhenri-art/ofad-golem-groovebox/releases/tag/v1.3.0). In 1.2: [1.2.0 page](https://github.com/cookhenri-art/ofad-golem-groovebox/releases/tag/v1.2.0). In 1.1: [1.1.0 page](https://github.com/cookhenri-art/ofad-golem-groovebox/releases/tag/v1.1.0). In 1.0 (FM Player and its 15 free firmwares, single-view workflow, Play view, Big mode…): [1.0.0 page](https://github.com/cookhenri-art/ofad-golem-groovebox/releases/tag/v1.0.0).

🧪 **Your test feedback matters**: your favourite piano, guitar and Acid Crunch sounds, the Circle lines you like, the styles you miss, how GOLEM runs on your phone, what gets in the way, in the **[Issues](https://github.com/cookhenri-art/ofad-golem-groovebox/issues)** tab.

<sub>OFAD GOLEM is an independent project. Its instruments and effects follow well-known synthesis and processing principles, without using any manufacturer's names, logos, panels or factory sounds. M-VAVE and FM-1 are trademarks of their respective owners; OFAD GOLEM is not affiliated with, endorsed or sponsored by M-VAVE.</sub>

