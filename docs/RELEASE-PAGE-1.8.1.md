<p align="center">
  <img src="https://raw.githubusercontent.com/cookhenri-art/ofad-golem-groovebox/main/ui/public/golem/golem-512.png" width="200" alt="OFAD GOLEM">
</p>

<p align="center"><b>🇬🇧 English speakers: <a href="#english-version">full English version below ↓</a></b></p>

<h2 align="center">OFAD GOLEM — Groovebox 1.8.1</h2>

<p align="center"><a href="https://ko-fi.com/ofadgolem"><img src="https://img.shields.io/badge/☕_Offrir_un_café-Ko--fi-FF5E5B?style=for-the-badge" alt="M'offrir un café sur Ko-fi"></a><br>☕ Si GOLEM vous plaît, un café sur <a href="https://ko-fi.com/ofadgolem"><b>Ko-fi</b></a> aide à le garder libre et gratuit.</p>

<p align="center"><b>✂️ La 1.8, c'est l'Orbitorium sur tous les samplers</b> : les orbites jouent vos découpes en rythme, chaque découpe a sa carte (hauteur, vitesse, sens, répétitions, chance, durée…), et un bouton remet les 16 découpes à la suite, au tempo.</p>

<p align="center">🔔 <b>Suivez le projet, testez-le et partagez-le un max</b> pour que tout le monde puisse en profiter.</p>

<p align="center">OFAD GOLEM, c'est une groovebox complète dans l'ordinateur, la tablette ou le téléphone, pensée pour <b>toutes les musiques électroniques</b> : techno, house, acid, psytrance, hardtek et tribe, hardcore, drum & bass, électro, ambient, beatmaking, chiptune… 51 instruments, 54 effets, les séquenceurs qu'on connaît tous (pas à pas, verrous, acide, conditions, orbites), 16 pistes, 16 pads, scènes, morceau et montage audio. Logiciel libre (AGPL-3.0).</p>

<table>
<tr>
<td align="center"><img src="https://raw.githubusercontent.com/cookhenri-art/ofad-golem-groovebox/main/docs/img/v180/pc-cartes.jpg" alt="Cutsample, page Orbitorium : l'anneau des 16 découpes et la carte de la découpe choisie"><br><b>Les cartes des découpes</b></td>
<td align="center"><img src="https://raw.githubusercontent.com/cookhenri-art/ofad-golem-groovebox/main/docs/img/v180/pc-seq-duree.jpg" alt="Séquenceur : un pas allongé sur plusieurs cases"><br><b>La durée des pas</b></td>
</tr>
</table>

### 🆕 Nouveau dans la 1.8.1

- **Nouveau tirage, à la carte** : une rangée « Le tirage touche » choisit ce qu'il a le droit de changer : hauteur, vitesse, sens, répétitions, chance, début au hasard, durée, mode, effets, ordre. Par défaut, il ne touche ni la chance, ni la durée, ni le mode, ni les effets : plus de trous ni de durées inattendues.
- **Pour les 16 découpes d'un coup** : le **mode** (coup unique, porte, boucle) et la **durée de la note** se règlent pour toutes en un seul choix ; « (différents) » s'affiche quand elles ne sont pas pareilles.

Le reste de la 1.8, rappelé ci-dessous.

### ✂️ Les orbites jouent vos découpes (Cutsample, Poussière de Vinyle)

- **Les orbites donnent le rythme et choisissent la découpe** : toujours la même (**Fixe**), **à la suite** (1, 2, 3… 16), au **hasard figé** (le même à chaque tour) ou en **ordre mélangé**.
- **Chaque découpe a sa carte** : ce sont les réglages de la zone eux-mêmes (hauteur, début, fin, niveau, pan, inversé, mode, fondus, effet, envois A et B), plus le jeu : **durée de la note**, vitesse (×0,5 à ×2, freinage), sens à chaque coup, répétitions, chance, hauteur et début au hasard, effets de piste, groupe de coupure, cadenas.
- **Classique : les 16 à la suite** : un bouton remet l'échantillon dans l'ordre, au tempo. On part de là, puis on joue avec l'ordre et les cartes. **Réinitialiser la découpe** remet une seule carte d'origine. Tout s'annule.
- **Boucle au tempo** (Cutsample) : l'échantillon dure ½, 1, 2, 4 ou 8 mesures ; une boucle d'une mesure en 16 découpes = 16 doubles croches justes.
- **Durée de la note** : Auto (en coup unique jusqu'au bout ; en porte ou en boucle jusqu'au coup suivant), ou une valeur de note de 1/32 à 1 mesure. Fini les boucles qui tournent sans fin.
- **Un à la fois** (échantillon rythmique) avec sa **priorité** (dernière jouée, première, plus basse, plus haute), ou **indépendants** (échantillon musical) avec des **groupes de coupure**, comme un charley ouvert et un fermé.
- **Nouveau tirage** : redistribue les cartes au hasard, sauf celles au cadenas.
- **La découpe qui joue s'allume** sur l'anneau.
- Orbitorium éteint : les zones jouent leurs réglages d'échantillon, tels quels.

### 🐙 Pieuvre 8 et Cutsample

- **Pieuvre 8** a l'Orbitorium : chaque orbite lance une piste interne (T1 à T8), avec la **durée de la note** de chaque piste.
- **Cutsample** : un **effet** et des **envois A et B** par zone, et la **rangée de pas** sous les pads, comme les batteries.

### 🎚️ Séquenceur : la durée des pas sur les samplers

Sur Cutsample et Poussière de Vinyle, un pas long **se voit** (il remplit les cases qu'il couvre) et **s'allonge au glisser** : on tire son bord droit. Un rappel s'affiche si le pad est en « Coup unique », où la découpe joue toujours jusqu'au bout.

### ⬇️ Télécharger (en bas de cette page, « Assets »)
| Fichier | Pour quoi |
|---|---|
| **`OFAD-GOLEM-1.8.1-Windows-installateur.exe`** | **Windows** : application, plugin VST3 (au choix), notice, catalogue et sources |
| **`OFAD-GOLEM-1.8.1-Android.apk`** | **Android** : téléphones et tablettes |
| **`Notice-OFAD-GOLEM.pdf`** | Notice de prise en main et **raccourcis**, avec captures annotées |
| **`Notice-OFAD-GOLEM-EN.pdf`** | **Manual in English** |
| **`Catalogue-OFAD-GOLEM.pdf`** | Les 51 instruments et les 54 effets, avec leurs façades |
| **`Implementation-MIDI-OFAD-GOLEM.pdf`** | Tout le MIDI de GOLEM : notes, CC, banques et changements de programme, horloge |
| **`OFAD-GOLEM-1.8.1-sources.tar.gz`** | Les sources de cette version (AGPL-3.0) |
| **`OFAD-GOLEM-1.8.1-firmwares-sources.tar.gz`** | Les sources des 15 firmwares fournis avec le FM Player (GPL-3.0 / MPL-2.0) |
| **`SHA256SUMS.txt`** | Les empreintes de tous les fichiers, pour vérifier vos téléchargements |

> **Windows** : le programme n'est pas encore signé. Si Windows affiche « Windows a protégé votre ordinateur », cliquer sur « Informations complémentaires » puis « Exécuter quand même ».

> **Android** : cette APK s'installe **par-dessus la 1.8.0, la 1.7, la 1.6, la 1.5, la 1.4 ou la 1.3.0 du 27 novembre** (même clé), vos projets restent. Si vous aviez une version plus ancienne (avant le 27 novembre), exportez d'abord vos projets (Réglages › **Exporter une copie…**), désinstallez GOLEM une fois, puis installez cette APK.

### 🍎 Version Mac et iPhone / iPad (essai)

| Fichier | Pour quoi |
|---|---|
| **`OFAD-GOLEM-1.8.1-Mac-app.zip`** | **Mac** : l'application seule, sans logiciel de musique |
| **`OFAD-GOLEM-1.8.1-Mac-AU.zip`** | **Mac** : plugin AU (Logic Pro, GarageBand, Ableton Live…) |
| **`OFAD-GOLEM-1.8.1-Mac-VST3.zip`** | **Mac** : plugin VST3 (Ableton Live, Reaper, Bitwig, Studio One…) |
| **`OFAD-GOLEM-1.8.1-iOS-non-signe.ipa`** | **iPhone / iPad** (essai) : application non signée, à installer avec AltStore ou Sideloadly |

> **Version d'essai** : compilée pour les Mac à puce Apple et Intel (macOS 11 ou plus récent), pas encore testée sur un vrai Mac. Vos retours sont les bienvenus dans l'onglet [Issues](https://github.com/cookhenri-art/ofad-golem-groovebox/issues).
>
> **Installation** — **Application** : décompresser, glisser `Groovebox.app` dans **Applications**. **AU** : `Groovebox.component` dans `~/Bibliothèque/Audio/Plug-Ins/Components`. **VST3** : `Groovebox.vst3` dans `~/Bibliothèque/Audio/Plug-Ins/VST3`.
>
> **Premier lancement** : l'appli n'est pas encore signée par Apple. **Clic droit › Ouvrir**, ou **Réglages Système › Confidentialité et sécurité › Ouvrir quand même**. Si macOS dit que l'appli est « endommagée » : `xattr -cr /Applications/Groovebox.app` dans le Terminal.

Toute la 1.8.0 : [page de la 1.8.0](https://github.com/cookhenri-art/ofad-golem-groovebox/releases/tag/v1.8.0). Les nouveautés de la 1.7 (Fièvre Rouge, Titane Noir, préréglages de batterie avec leurs échantillons, horloge MIDI plus stable) : voir la [page de la 1.7.0](https://github.com/cookhenri-art/ofad-golem-groovebox/releases/tag/v1.7.0). Celles de la 1.6 (synchro par horloge MIDI) : [page de la 1.6.0](https://github.com/cookhenri-art/ofad-golem-groovebox/releases/tag/v1.6.0). Celles de la 1.5 (pianos, guitares, le Cercle, basses acides) : [page de la 1.5.0](https://github.com/cookhenri-art/ofad-golem-groovebox/releases/tag/v1.5.0). Celles de la 1.4 (Orbitorium, Mycélium) : [page de la 1.4.0](https://github.com/cookhenri-art/ofad-golem-groovebox/releases/tag/v1.4.0).

🔔 **Abonnez-vous / suivez le dépôt** (bouton **Watch › Releases** en haut de la page GitHub) pour les dernières mises à jour.

🧪 **Vos retours de test sont précieux** : vos jeux de découpes préférés, ce qui manque aux cartes, ce qui coince, dans l'onglet **[Issues](https://github.com/cookhenri-art/ofad-golem-groovebox/issues)**.

<sub>OFAD GOLEM est un projet indépendant. Ses instruments et ses effets reprennent des principes de synthèse et de traitement connus, sans utiliser les noms, logos, façades ni sons d'usine d'aucun fabricant. Akai, Fire, M-VAVE et FM-1 sont des marques de leurs propriétaires respectifs ; OFAD GOLEM n'est ni affilié, ni approuvé, ni sponsorisé par eux.</sub>

---


<a id="english-version"></a>

<p align="center">
  <img src="https://raw.githubusercontent.com/cookhenri-art/ofad-golem-groovebox/main/ui/public/golem/golem-512.png" width="120" alt="OFAD GOLEM">
</p>

<h2 align="center">OFAD GOLEM — Groovebox 1.8.1 (English)</h2>

<p align="center"><a href="https://ko-fi.com/ofadgolem"><img src="https://img.shields.io/badge/☕_Buy_me_a_coffee-Ko--fi-FF5E5B?style=for-the-badge" alt="Buy me a coffee on Ko-fi"></a><br>☕ If you like GOLEM, a coffee on <a href="https://ko-fi.com/ofadgolem"><b>Ko-fi</b></a> helps keep it free.</p>

<p align="center"><b>✂️ 1.8 brings the Orbitorium to every sampler</b>: orbits play your slices in time, each slice has its own card (pitch, speed, direction, repeats, chance, length…), and one button puts the 16 slices back in order, in time.</p>

<p align="center">🔔 <b>Follow the project, try it and share it widely</b> so everyone can enjoy it.</p>

<table>
<tr>
<td align="center"><img src="https://raw.githubusercontent.com/cookhenri-art/ofad-golem-groovebox/main/docs/img/v180/en/pc-cartes.jpg" alt="Cutsample, Orbitorium page: the ring of 16 slices and the card of the chosen slice"><br><b>Slice cards</b></td>
<td align="center"><img src="https://raw.githubusercontent.com/cookhenri-art/ofad-golem-groovebox/main/docs/img/v180/en/pc-seq-duree.jpg" alt="Sequencer: a step stretched over several cells"><br><b>Step length</b></td>
</tr>
</table>

### 🆕 New in 1.8.1

- **New roll, your way**: a "The roll changes" row picks what it may change: pitch, speed, direction, repeats, chance, random start, length, mode, effects, order. By default it leaves chance, length, mode and effects alone: no more gaps or unexpected lengths.
- **All 16 slices at once**: the **mode** (one shot, gate, loop) and the **note length** are set for all of them in one choice; "(mixed)" shows when they differ.

The rest of 1.8, recalled below.

### ✂️ Orbits play your slices (Cutsample, Poussière de Vinyle)

- **Orbits set the rhythm and pick the slice**: always the same one (**Fixed**), **in sequence** (1, 2, 3… 16), **frozen random** (the same every loop) or **shuffled order**.
- **Each slice has its card**: the zone's own settings (pitch, start, end, level, pan, reversed, mode, fades, effect, sends A and B), plus playing: **note length**, speed (×0.5 to ×2, brake), direction on each hit, repeats, chance, random pitch and start, track effects, choke group, lock.
- **Classic: all 16 in order**: one button plays the sample back in order, in time. Start there, then play with the order and the cards. **Reset slice** restores a single card. Everything can be undone.
- **Loop to tempo** (Cutsample): the sample lasts ½, 1, 2, 4 or 8 bars; a one-bar loop in 16 slices = 16 exact sixteenths.
- **Note length**: Auto (one shot to the end; gate or loop until the next hit), or a note value from 1/32 to 1 bar. No more endless loops.
- **One at a time** (rhythmic sample) with its **priority** (last played, first, lowest, highest), or **independent** (musical sample) with **choke groups**, like open and closed hi-hats.
- **New roll**: redeals the cards at random, except the locked ones.
- **The playing slice lights up** on the ring.
- Orbitorium off: zones play their sample settings, as set.

### 🐙 Pieuvre 8 and Cutsample

- **Pieuvre 8** gets the Orbitorium: each orbit fires an inner track (T1 to T8), with each track's **note length**.
- **Cutsample**: an **effect** and **sends A and B** per zone, and the **step row** under the pads, like the drum machines.

### 🎚️ Sequencer: step length on the samplers

On Cutsample and Poussière de Vinyle, a long step **shows** (it fills the cells it covers) and **stretches by dragging** its right edge. A reminder appears if the pad is set to "One shot", where the slice always plays to the end.

### ⬇️ Download (at the bottom of this page, "Assets")
| File | What for |
|---|---|
| **`OFAD-GOLEM-1.8.1-Windows-installateur.exe`** | **Windows**: application, VST3 plugin (optional), manual, catalogue and sources |
| **`OFAD-GOLEM-1.8.1-Android.apk`** | **Android**: phones and tablets |
| **`Notice-OFAD-GOLEM-EN.pdf`** | **Manual in English**: getting started and **shortcuts**, with annotated screenshots |
| **`Notice-OFAD-GOLEM.pdf`** | The same manual in French |
| **`Catalogue-OFAD-GOLEM.pdf`** | The 51 instruments and 54 effects, with their panels |
| **`Implementation-MIDI-OFAD-GOLEM.pdf`** | All of GOLEM's MIDI: notes, CC, banks and program changes, clock |
| **`OFAD-GOLEM-1.8.1-sources.tar.gz`** | Source code of this release (AGPL-3.0) |
| **`OFAD-GOLEM-1.8.1-firmwares-sources.tar.gz`** | Sources of the 15 firmwares bundled with the FM Player (GPL-3.0 / MPL-2.0) |
| **`SHA256SUMS.txt`** | Checksums of every file, to verify your downloads |

> **Windows**: the program is not signed yet. If Windows shows "Windows protected your PC", click "More info" then "Run anyway".

> **Android**: this APK installs **over 1.8.0, 1.7, 1.6, 1.5, 1.4 or the 1.3.0 of 27 November** (same key), your projects stay. If you had an older version (before 27 November), export your projects first (Settings › **Export a copy…**), uninstall GOLEM once, then install this APK.

### 🍎 Mac and iPhone / iPad (preview)

| File | What for |
|---|---|
| **`OFAD-GOLEM-1.8.1-Mac-app.zip`** | **Mac**: the standalone app, no music software needed |
| **`OFAD-GOLEM-1.8.1-Mac-AU.zip`** | **Mac**: AU plugin (Logic Pro, GarageBand, Ableton Live…) |
| **`OFAD-GOLEM-1.8.1-Mac-VST3.zip`** | **Mac**: VST3 plugin (Ableton Live, Reaper, Bitwig, Studio One…) |
| **`OFAD-GOLEM-1.8.1-iOS-non-signe.ipa`** | **iPhone / iPad** (preview): unsigned app, install with AltStore or Sideloadly |

> **Preview build**: compiled for Apple silicon and Intel Macs (macOS 11 or later), not yet tested on a real Mac. Feedback is welcome in [Issues](https://github.com/cookhenri-art/ofad-golem-groovebox/issues).
>
> **Install** — **App**: unzip, drag `Groovebox.app` to **Applications**. **AU**: `Groovebox.component` into `~/Library/Audio/Plug-Ins/Components`. **VST3**: `Groovebox.vst3` into `~/Library/Audio/Plug-Ins/VST3`.
>
> **First launch**: the app is not signed by Apple yet. **Right-click › Open**, or **System Settings › Privacy & Security › Open Anyway**. If macOS says the app is "damaged": `xattr -cr /Applications/Groovebox.app` in Terminal.

All of 1.8.0: [1.8.0 page](https://github.com/cookhenri-art/ofad-golem-groovebox/releases/tag/v1.8.0). Everything new in 1.7 (Fièvre Rouge, Titane Noir, drum presets with their samples, steadier MIDI clock): see the [1.7.0 page](https://github.com/cookhenri-art/ofad-golem-groovebox/releases/tag/v1.7.0). In 1.6 (MIDI clock sync): [1.6.0 page](https://github.com/cookhenri-art/ofad-golem-groovebox/releases/tag/v1.6.0). In 1.5 (pianos, guitars, the Circle, acid basses): [1.5.0 page](https://github.com/cookhenri-art/ofad-golem-groovebox/releases/tag/v1.5.0). In 1.4 (Orbitorium, Mycelium): [1.4.0 page](https://github.com/cookhenri-art/ofad-golem-groovebox/releases/tag/v1.4.0).

🧪 **Your test feedback matters**: your favourite slice games, what the cards are missing, what gets in the way, in the **[Issues](https://github.com/cookhenri-art/ofad-golem-groovebox/issues)** tab.

<sub>OFAD GOLEM is an independent project. Its instruments and effects follow well-known synthesis and processing principles, without using any manufacturer's names, logos, panels or factory sounds. Akai, Fire, M-VAVE and FM-1 are trademarks of their respective owners; OFAD GOLEM is not affiliated with, endorsed or sponsored by them.</sub>
