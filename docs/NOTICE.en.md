# OFAD GOLEM — Getting started

This manual covers the basics; the instruments and effects are described in detail in the **Catalogue**.

> **The interface is available in English.** Choose the language when you install on Windows, or at the
> first launch on Android; change it at any time in Settings › Project (**Français / English**). This
> manual uses the English names of the controls; if you use the French interface, the table below gives
> the French label you will see on screen.

| In this manual | On screen (French) |
|---|---|
| Screens TRACKS, CLIPS, SEQUENCE, SOUND, EFFECTS, MIXER, SCENES, SETTINGS | PISTES, CLIPS, SÉQUENCE, SON, EFFETS, MIXEUR, SCÈNES, RÉGLAGES |
| Rail: Track, Clips, Seq., Sound, FX, Mix., Scene, ⚙ · Live · Play view · Rec | Piste, Clips, Séq., Son, FX, Mix., Scène, ⚙ · Live · Jeu · Enr. |
| CLIPS tabs: Grid, Song, Audio | Grille, Morceau, Audio |
| Transport: Rec, Play, Stop, Fill, Break, Shift | Enr., Lecture, Arrêt, Fill, Break, Maj |
| Pad roles: Play, Mute, Solo, Scenes, Steps · Pads (fold-out) | Jouer, Mute, Solo, Scènes, Pas · Pads |
| Open the synth · Photo · Recall · Knob mods · Live view | Ouvrir le synthé · Photo · Rappel · Mod. boutons · Vue live |
| Assign to… · Free the knob · Learn MIDI | Assigner à… · Libérer le bouton · Apprendre MIDI |
| Accent · Slide · Locks · Locks only | Accent · Glissé · Verrous · Verrous seuls |
| Writing: Acid / Locks · Follow · Nudge · Hide / Show | Écriture : Acide / À verrous · Suivre · Décaler · Masquer / Afficher |
| Edit · Done · Pad active / stopped · Corners · Size · Height · Rotation | Éditer · Terminer · Pavé actif / arrêté · Coins · Taille · Hauteur · Rotation |
| Rec performance · Rec motion · Record a take · Arrange mode · Loop | Enr. le jeu · Enr. les mouvements · Enregistrer une prise · Mode montage · Boucle |

## Keyboard and mouse shortcuts

### Everywhere

| Key or gesture | Action |
|---|---|
| **Space bar** | Play / stop |
| **Ctrl + Z** | Undo |
| **Ctrl + Y** (or Ctrl + Shift + Z) | Redo |
| **F11** | Full screen / back to window |
| **Esc** | Close the open window: synth panel, pedalboard, instrument or effect picker, presets, menu, home screen |
| **B** held | Break: the Break scene while the key is held (and Fill at the same time) |
| **N** held | Fill: FILL steps play, NOT FILL steps go silent |
| Right-click (long press with a finger) on an LED button, Photo, Recall, M / S, rows A to P, sequence patterns A to P… | Assign to the MIDI controller |
| Touch the **tempo** (status bar, or the Tempo row of the Play view) | Type the tempo (40 to 240 BPM, to a tenth) |
| **Mouse wheel** on the mixer | Scroll the tracks left and right (over a control: adjust it) |
| **Long press** (right-click) on a track of the TRACKS screen | Sample editor (tracks that play samples) |
| **Long press** on "● Audio" | Start the take right away, with the last settings of the AUDIO screen |
| Drag a **point of a curve** (SOUND screen) | Adjust the envelope, filter or waveform it shows |

<figure class="wide"><img src="img/appareil-reperes.jpg" alt="The main controls, numbered"><figcaption>Where the main controls are</figcaption></figure>

1. **Open the synth**: the track's instrument panel, full size.
2. **Undo / Redo** (Ctrl + Z / Ctrl + Y), **Photo** and **Recall** of all settings (Settings › Photo recall: **put everything back** as on the photo, or **keep added tracks and effects**), **Knob mods**.
3. **Audio**: the AUDIO screen — record the master, tracks, returns or the input, with an effects chain (long press: start right away).
4. **Full screen** (F11).
5. The **rail**: the **8 screens** (Track, Clips, Seq., Sound, FX, Mix., Scene, ⚙ Settings).
6. **Live** (live view: crossfader or vector, 16-track console) and **Play view** ("Jeu": pads, 16 knobs, Fill / Break, crossfader, tempo).
7. **Play** and **Stop** (space bar).
8. **Rec**: record into the pattern.
9. **Pads**: fold out the 16 pads on the right of the screen, on every screen.
10. The **values at the bottom** of the screen: drag ↑↓ to adjust, long press for the menu.

On a phone, undo / redo and **Audio** are in each screen's status bar; Photo, Recall and Knob mods are in the
**Play view**.

### Pads on the computer keyboard (AZERTY)

| Keys (top to bottom, like the pads) | Pads |
|---|---|
| **1 2 3 4** | 13 to 16 (top row) |
| **A Z E R** | 9 to 12 |
| **Q S D F** | 5 to 8 |
| **W X C V** | 1 to 4 (bottom row) |
| **Shift** + key | Accented hit (full velocity) |

The keys follow the chosen pad role (Play, Mute, Solo, Scenes, Steps), whether the pads are folded out or not.

<figure class="pads"><img src="img/pads-clavier.jpg" alt="The computer key on each pad"><figcaption>The keyboard key on each pad (the same small letter is shown in the top right corner of each pad)</figcaption></figure>

### Knobs and values (synth panel knobs, values at the bottom of the screens, assignable knobs)

| Gesture | Action |
|---|---|
| Drag up / down | Adjust |
| **Shift** + drag | Fine adjustment |
| Mouse wheel | One step (**Shift** + wheel: fine step) |
| Double-click (double tap with a finger) | Default value |
| Arrows ↑ ↓ ← → (knob selected) | One step (**Shift**: fine step) |
| Right-click (long press with a finger) | Menu: exact value, modulation, Learn MIDI, assignable knob (and macros, on a synth panel) |
| Mixer: double-click on a fader | Default value; double-click on a group name: rename it |
| Crossfader: double-click | Back to the middle |

**The values at the bottom of the screens** (Swing, Length, Division, X, Y, Crossfader, Scene A…) are
adjusted by dragging on them. A **long press** (right-click on PC) opens their menu, the same
everywhere: exact value (list of choices or a number to type), **Learn MIDI**, **drive with knob 1 to
16**; modulation only appears for a sound, effect or mix setting. The synth **macros** are only offered
on a synth panel.

<figure class="wide"><img src="img/boutons-reperes.jpg" alt="A value at the bottom of the screen, its menu and the 16 assignable knobs"><figcaption>Adjusting a value and handing it to a knob</figcaption></figure>

1. A **value at the bottom of the screen**: drag, double-click.
2. Its **menu** (long press, right-click): exact value, modulation, Learn MIDI, knob 1 to 16.
3. The **16 assignable knobs**.

**The 16 assignable knobs** replace the old encoders: they no longer change with the screen, each one
keeps the value you gave it. On PC and tablet they sit in one row of 16; on a phone, in two rows of 8.
A **blue diamond** marks them: hollow when the knob is free, filled when it drives something (its name is
written under the number). The full travel, from 0 to maximum, takes **a single gesture**.

<figure class="wide"><img src="img/boutons-assignables.jpg" alt="The menu of an assignable knob: Assign to…, Learn MIDI"><figcaption>Long press on an assignable knob</figcaption></figure>

- **Long press** (right-click) on a knob › **Assign to…**: the knob **blinks blue** and everything that
  can be driven is **underlined in dotted blue**. Touch the value you want: a value at the bottom of a
  screen, a synth or effect knob, a macro, the crossfader, the tempo, Play, Fill, an M / S… You can
  change screen or open a synth before touching. **Esc** cancels.
- **Free the knob**: it no longer drives anything.
- **Modulate the knob**: the 16 knobs have **their own modulation sources** (4 sources: LFO, function,
  follower or sequencer), independent from the synths' ones: a setting can be modulated both by the
  synth's LFO and by the knob's. The knob menu offers these 4 sources, the **depth** (−100 to +100 %)
  and "Remove modulation"; a coloured dot shows the source and the knob moves with it. Removing the
  modulation or freeing the knob puts the setting back as it was. Everything the knob drives can be
  modulated (sound, effects, mix, crossfader, vector pad, macros), except the tempo and the commands.
- **Knob mods** (next to Photo / Recall, at the top on PC, under the 16 knobs on phone and tablet) opens
  the panel of these 4 sources, the same as a synth's modulations: shape, tempo sync, speed, phase…;
  **Assign to a knob…** then touch the knobs to modulate.
- **Learn MIDI**: a knob or fader on the controller turns this knob.

<figure class="wide"><img src="img/modulations-boutons.jpg" alt="Knob mods panel: LFO 1, LFO 2, Function 3, Function 4, knob 1 modulated by LFO 1 at +40 %, source settings"><figcaption>Knob mods: the 4 sources of the 16 knobs</figcaption></figure>

<figure class="wide"><img src="img/assignation.jpg" alt="Assign to…: knob 3 blinks, the values to touch are underlined in blue"><figcaption>Knob 3 is waiting: touch the value it should drive</figcaption></figure>

Values that belong to one screen (Length, Division, Family…) follow their knob while the interface is
open; after opening a project, show the screen concerned once. Sound, effects, tempo, swing,
crossfader, scenes, vector pad and macros always respond.

### SEQUENCE screen (notes and steps)

| Key or gesture | Action |
|---|---|
| Click on a cell | Add / remove a step (or a note) |
| **P** | Brush: dragging writes one step per cell crossed |
| **Ctrl** + click | Add to / remove from the selection |
| Drag from an empty cell | Selection rectangle (**Shift**: adds) |
| Drag a selection | Move it; **Ctrl** (or Alt) + drag: copy it |
| **Ctrl + A** | Select all |
| **Ctrl + C / Ctrl + X / Ctrl + V** | Copy / cut / paste under the mouse |
| **Ctrl + D** | Duplicate right after |
| **Delete** (or Backspace) | Clear the selection |
| **Esc** | Empty the selection |
| Arrows ← → | Move by one step (**Shift**: by one bar) |
| Arrows ↑ ↓ | Note: one semitone (**Shift**: one octave); drums: next pad |
| Right-click on a step | Step settings (velocity, duration, condition, locks) |
| Touch an **Accent** / **Slide** cell | Turn the step's accent or slide on / off |
| Long press (right-click) on an **Accent** / **Slide** cell | The step's value: accent strength, slide time |
| ◀ ▶ next to the pattern (or the small dots) | Turn pages (one page = 16 steps) |
| **Shift** + Octave ◀ ▶ (Play view) | Previous / next page |
| **Rec** then play | The notes you play are written into the pattern (quantise: Settings) |
| Touch a **lane name** (drum kit, T1 to T8, T1 to T4) | Select the lane and **hear its sound** while the finger stays down |
| Long press (right-click) on **A … P** under the sequence | Assign that pattern to the MIDI controller (it launches it on the chosen track) |
| **◀ Pads** | Fold out the pads next to the sequence to play while writing |

<figure class="wide"><img src="img/sequence-reperes.jpg" alt="The SEQUENCE screen of a bass: piano roll, Accent and Slide lines, pages"><figcaption>The SEQUENCE screen of a melodic instrument (here the acid bass)</figcaption></figure>

1. The **track** shown (◀ ▶ or the list).
2. The **pattern**: number of bars (1 to 32), division (1/16, triplets…), speed.
3. **Turn pages**: ◀ ▶ and "page / total" (dots up to 4 pages).
4. The **Accent** and **Slide** lines (and "Locks only": the step sets its settings without playing).
   Long press on a cell: its value (see "A step's value").
5. The **piano roll**: each step gets whatever note you want, up to 4 notes per step (chords).
6. **Select**, **Brush**, select all, patterns **A to P** (8 at a time; the small "I–P" / "A–H" chip shows the other page), duplicate, clear.
7. **Notes / Curves**: the knob movements recorded with **REC** in this pattern.
8. The **track settings** when no step is selected (swing, length, speed…) — see "3. Writing a sequence".

### CLIPS screen › Grid

| Key or gesture | Action |
|---|---|
| Touch a cell | Launch and edit the pattern |
| **Shift** (button) + touch | Edit without launching |
| **Ctrl + C** then a cell, **Ctrl + V** | Copy a pattern to another cell (same track or another track) |
| ▶ at the head of a row | Launch the same letter on all tracks (and the scene linked to the row) |

<figure class="wide"><img src="img/lancement-reperes.jpg" alt="CLIPS › Grid"><figcaption>CLIPS › Grid</figcaption></figure>

1. The **Grid**, **Song**, **Audio** tabs.
2. The **grid**: one column per track, one cell per pattern; ▶ launches a row, ■ stops a track. The 16 rows (A to P)
   are shown 8 at a time: **A–H** / **I–P** in the top left corner.
3. Copy, clear or edit the selected pattern or row. After "Copy the row", **Insert above** (1.5) slides the copy
   above the touched row: the following rows move down one letter, with their linked scene.
4. The values at the bottom: track, edited pattern, **launch quantise**, row, **linked scene**.

### CLIPS screen › Song and curves

| Key or gesture | Action |
|---|---|
| **Ctrl** + wheel | Zoom the timeline |
| Curve editor: **Shift** + drag | Draw a straight line |
| Curve editor: right-click + drag | Erase |

<figure class="wide"><img src="img/morceau-reperes.jpg" alt="CLIPS › Song"><figcaption>CLIPS › Song</figcaption></figure>

1. **Song mode** (the rows play one after another) or **Loop** (the grid plays).
2. **● Rec performance** (your playing becomes rows) and **● Rec motion** (knobs, faders, mutes, solos, crossfader as curves).
3. The **rows** played one after the other; the **curves** below.
4. Add what is playing as a row, clear the rows or the curves.

### CLIPS screen › Audio (arrangement)

| Key or gesture | Action |
|---|---|
| Drag a clip | Move it (also to another track) |
| Drag the edge of a clip | Trim it |
| **Ctrl** (or Shift) + click | Select several clips |
| Drag a rectangle in empty space | Select the clips it touches (**Ctrl**: adds) |
| **Ctrl + A** | Select all clips |
| Right-click on a clip | Menu: split here, copy, duplicate, volume to 0 dB, delete |
| Right-click in empty space | Menu: paste here, playhead here, select all |
| ✂ tool, or **S** key | Split (S: at the playhead) |
| **Ctrl + C / Ctrl + V** | Copy / paste at the playhead |
| **Ctrl + D** | Duplicate right after |
| **Delete** (or Backspace) | Delete |
| **Ctrl + Z / Ctrl + Y** | Undo / redo (arrangement) |
| Click on the ruler (drag: move it) | Place the playhead — the next take lands there |
| Right-click (or **Shift**) + drag on the ruler | New loop |
| Drag the orange loop bar | Move the loop; its edges: lengthen or shorten it |
| **Loop** on + "● Record a take" | The take lasts exactly the loop and **stops by itself** at its end |

<figure class="wide"><img src="img/montage-reperes.jpg" alt="CLIPS › Audio: the arrangement"><figcaption>CLIPS › Audio (arrangement)</figcaption></figure>

1. **● Record a take** (it lands at the playhead, or at the start of the loop when Loop is on).
2. **Arrange mode**: playback plays the clips instead of the instruments.
3. A **clip**: drag, trim by the edges, right-click: menu.
4. **WAV / MP3 export** of the finished arrangement.
5. The **ruler**: click = playhead; right-click (or Shift) + drag = loop (orange bar).
6. **Select** / **Scissors** tools and snap (bar, beat, 1/16, free).
7. **Loop**: when it is on during a take, it sets the take's length to the step.

## Getting started

- At launch, the mascot shows while loading, then the **home screen**: resume the last session, new
  empty project, **Techno demo** or **Tribe demo** (1.1), open a file, or a project from the folder. (Settings › "Home screen at
  startup" to show it or not.)
- **Language**: French or English, chosen when installing (Windows) or at the first launch (Android); change
  it at any time in Settings › Project (**Français / English**).
- Sound card: **Options** (top left of the window) › Audio/MIDI Settings. For the lowest latency: the
  sound card's ASIO driver or "Windows Audio (Low Latency Mode)", buffer of 128 to 256 samples.
- **Android: audio output** (1.5): Settings › **Sound** › **Audio output**. **Fast** (default) gives the shortest
  latency; the phone then computes the sound in very small blocks (often 1 ms, which is what the CPU meter shows: it
  is not the latency). On a **modest phone**, if the sound crackles or distorts, choose **Stable**: 1024-sample
  blocks and a large reserve, no more crackles, the pads respond with a slight delay (about 50 to 100 ms). GOLEM
  suggests it by itself when the processor is overloaded.

> **On Mac**: **⌘** replaces **Ctrl** in the shortcuts (⌘ Z, ⌘ Y…); **right-click** is **Ctrl + click** or a
> **two-finger click** on the trackpad. Install the app by **dragging it to Applications** (the VST3 plugin to
> `~/Library/Audio/Plug-Ins/VST3`, the AU to `~/Library/Audio/Plug-Ins/Components`); at first launch,
> **right-click › Open** (unsigned app). Choose the sound card in Options › Audio/MIDI Settings (**Core Audio**);
> the language is chosen at first launch.

<figure><img src="img/accueil.jpg" alt="The home screen at launch: resume, new project, demo, open, projects in the folder"><figcaption>The home screen at launch: resume, new project, demo, open, projects in the folder</figcaption></figure>

## The device: a single view

Since 1.0, GOLEM has **a single view**, the same on computer, tablet and phone: **the screen takes all the space**
and a **rail** on the right gives everything else.

- **Rail**: the **8 screens** (Track, Clips, Seq., Sound, FX, Mix., Scene, ⚙ Settings), **Live** and **Play view**,
  **Play / Stop**, and **Rec** at the bottom.
- **Fold-out pads**: the yellow **◀ Pads** tab, on its own strip at the right edge of the screen, folds out the 16
  pads next to the chosen screen, on every screen. Edit the sequence, the mixer or the sound on the left and play
  the track on the right. **▶ Pads** folds them back; GOLEM remembers the choice.
- The pad panel: the **played track** (◀ ▶ or list), the **pad role** (Play, Mute, Solo, Scenes, Steps), the 16
  pads, the **scene bank** (1 – 16, 17 – 32) and **Edit A / B**. On a drum kit in Mute or Solo, "Drum sounds /
  16 tracks" chooses what the pads mute.
- **Values at the bottom** of each screen: adjust them with a finger or the mouse (drag ↑↓), long press for the menu.
- **Top bar** (computer): "Open the synth", CPU load, undo / redo, Photo, Recall, Knob mods, Audio recording,
  full screen. On a phone, undo / redo and Audio are in each screen's status bar.
- The **computer keyboard** always plays the pads (even folded): space, B, N and the pad keys.

<figure class="wide"><img src="img/pads-reperes.jpg" alt="The pads folded out next to the Sequence screen"><figcaption>The pads folded out next to the Sequence screen</figcaption></figure>

1. The played track. 2. The pad role. 3. The 16 pads. 4. Scene bank, Edit A / B. 5. Fold the pads back.

<figure><img src="img/appareil.jpg" alt="The Sequence screen with the pads folded out and the rail"><figcaption>Sequence and pads side by side (computer)</figcaption></figure>

<figure><img src="img/v100/pads-telephone.jpg" alt="The mixer with the pads folded out, on a phone"><figcaption>The mixer with the pads folded out (phone)</figcaption></figure>

### The Play view

**Play view** ("Jeu" on the rail) replaces the screen with a full playing surface: the played track (◀ ▶), **rows A
to H**, the 16 pads and their role, the **16 assignable knobs**, **Photo / Recall / Knob mods**, **Fill, Break,
Break 1 bar, Shift**, octave and **crossfader**, the **tempo** (− / value / + / Tap). Touch **Play view** again, or a
screen on the rail, to close it.

In the Play view, **Mute** and **Solo** act on the **16 mixer tracks**; each pad keeps its **track colour** (greyed:
muted; blue frame: solo). Elsewhere, on a drum kit, the FM Player or Pieuvre 8, they can mute the sounds or the
inner tracks.

<figure class="wide"><img src="img/jeu-reperes.jpg" alt="The Play view, numbered"><figcaption>The Play view</figcaption></figure>

1. Played track. 2. Rows A to H. 3. Pad role. 4. The 16 pads (Mute / Solo: the 16 tracks). 5. The 16 assignable
knobs. 6. Photo, Recall, Knob mods. 7. Fill, Break, Break 1 bar, Shift. 8. Octave and crossfader. 9. Tempo.

<figure><img src="img/v100/jeu-telephone.jpg" alt="The Play view on a phone"><figcaption>The Play view on a phone</figcaption></figure>

## Editing basics

### 1. Choosing a sound

TRACKS screen: choose the instrument of each track (or "⇄ Instrument" on the panel, with pictures).
**Presets** are chosen by category.

<figure><img src="img/pistes.jpg" alt="TRACKS screen: the instrument, name and colour of each track"><figcaption>TRACKS screen: the instrument, name and colour of each track</figcaption></figure>

### 2. Playing

The pads, the computer keyboard, the panel's keyboard or a MIDI controller (notes go to the track
shown). "Open the synth" shows the instrument panel full size.

<figure><img src="img/facade.jpg" alt="An instrument panel (here the drum machine kit): all its settings, its pads or its keyboard"><figcaption>An instrument panel (here the drum machine kit): all its settings, its pads or its keyboard</figcaption></figure>

**The header of every panel** always has three lines, on PC as on a phone: 1. the instrument name, the
transport (● ▶ ■), the track selector (◀ ▶, M, S) and ✕ to close; 2. the pages (Sound, Steps, Track
modulations, Macros…), which scroll sideways when there are many; 3. the tools: sample and library (if
the instrument has them), ⇄ Instrument, FX · Effects, Presets.

### 3. Writing a sequence

Each track has **16 patterns** (A to P), from 1 to 32 bars. A sequence can be written in three ways, as
you like — it is **always the same sequence**: a step set on the panel shows up at once in the SEQUENCE
screen, and the other way round.

- **With the mouse**, SEQUENCE screen: one line per pad (drums) or a piano roll (melodic instrument),
  where **each step gets whatever note you want** (up to 4 notes per step for chords).
- **By playing**: **Rec**, then play the pads, the panel's keyboard, the computer keyboard or the MIDI
  controller, in time. The notes are written into the pattern while it loops (quantise from 0 to 100 %
  in Settings; the rest of the timing offset is kept). **REC** also records the **movements** of the
  track's knobs as curves in the pattern (Curves tab).
- **On the synth panel**, in "Sequence steps", with two writing modes to choose from ("Writing"):
  **Acid** or **Locks**. The choice is kept, and the same everywhere. On melodic synths, the chosen row
  is also **above the keyboard**, on every page of the panel: you write your steps without leaving the
  Sound page. **Hide ▾** folds it away (more room for the settings), **Show ▴** brings it back.
- **Step** pad role: the 16 pads set or remove the steps of the page shown, like a drum machine's step
  programming.

<figure class="wide"><img src="img/facade-pas.jpg" alt="Synth panel: the Acid step row above the keyboard, Writing Acid or Locks"><figcaption>The step row above the keyboard: Writing Acid or Locks, Nudge, Hide</figcaption></figure>

**The acid sequencer** (basses and synths): the 80s step row, step by step.

<figure class="wide"><img src="img/facade-acide.jpg" alt="Acid bass panel: the Acid step row"><figcaption>Bass panel: "Acid" writing</figcaption></figure>

1. **Writing**: Acid or Locks.
2. The **pages** of 16 steps (one button per page when the pattern is longer).
3. The step's **note**: touch to set or remove the step; drag up or down (or the wheel) to change the
   note by a semitone.
4. **▲ ▼**: one octave up or down.
5. Step **velocity** and **duration** (drag on the value).
6. **Acc.** (accent: the step plays louder and with more "bite", set by the Accent knob) and **Sl.**
   (slide: the note holds until the next step and glides to it; same note: tied, without
   retriggering). Touch: on / off; **long press**: the step's value (see below).
7. **FX · Effects**: the track's effects as pedals (see 5).
8. **Sound · Track modulations · Macros**: the other pages of the panel.
9. **⇄ Instrument**: change instrument with pictures.

**A step's menu**: a **long press** on the note of a set step opens its menu under the row, in large
buttons (handy on a phone): **Accent** and **Slide** (touch: on / off; "…": their amount), **Octave**
▼ ▲, **note**, velocity, length, offset, condition, probability, repeats. The selected step gets an
**orange frame** and "**Step 3 selected ✕**" lights up above the row: its settings change that step only.
The keyboard does not change its note (use **Note** ◀ ▶, or drag the note up or down); it picks the note of
the steps you place next. ✕, or touching another step, closes the menu.

<figure class="wide"><img src="img/v047/pas-choisi-acide.jpg" alt="Acid writing: step 5 selected, orange frame, 'Step 5 selected' lit above the row"><figcaption>Acid writing: step 5 selected, orange frame, "Step 5 selected ✕" lit</figcaption></figure>

<figure class="wide"><img src="img/menu-pas-acide.jpg" alt="Acid writing: step 3's menu opened by a long press, large Accent and Slide"><figcaption>Long press on a step: its menu, with large Accent and Slide</figcaption></figure>

**The locks sequencer**: each step can keep its own settings (cutoff, resonance, effects…), on top of
its note.

<figure class="wide"><img src="img/facade-verrous.jpg" alt="Bass panel: the Locks step row, one step selected"><figcaption>Bass panel: "Locks" writing, step 5 selected</figcaption></figure>

1. **Pages 1 to 4** (16 steps each): touch a page to show it.
2. **Follow**: the page turns by itself with playback (touching a page stops following).
3. **Bars**: length of the line, 1 to 4 bars (the pattern grows if needed).
4. A **selected step** (long press on the step, or the **Locks** button then touch the step): turn any
   knob on the panel, the pedalboard or the SOUND screen — the value is **locked on that step** only.
   The step gets an orange frame and the **Locks** button lights up with its number ("**Locks · step 5 ✕**",
   visible even on a phone); a banner at the top reminds you too. Touching Locks, Esc or "Done" releases the
   step; so does placing or removing a note on another step. In **Acid** writing, the same "Locks · step 5 ✕"
   button lights up above the row while that step is selected.
5. **Copy / Paste / Clear** the locks of the selected step ("No locks": all those of the line).
6. **Glide** and **Mute** (as soon as the line has locks): **Glide** makes the settings travel smoothly from one
   lock to the next, over the step's length, instead of jumping at the start of the step; **Mute** silences the
   line's locks without deleting them (the steps play the base sound) — touch **Muted** to bring them back. Both
   are saved with the project. A lock only plays on a step that holds a note.

<figure class="wide"><img src="img/v047/pas-choisi-verrous.jpg" alt="Locks writing: step 5 selected, orange frame, Locks · step 5 button lit"><figcaption>"Locks" writing: step 5 selected, "Locks · step 5 ✕" button lit</figcaption></figure>

On synths, the locks row writes **the last note played** (pads, the panel's keyboard, or a MIDI keyboard
while stopped): it is shown ("**Note** F1") and each step set shows its note instead of its number. A
selected step (long press) opens its **menu** under the row: note, velocity, length, offset, condition,
probability, repeats. The keyboard does not change the note of a step already set: **Note** ◀ ▶ in its menu.

<figure class="wide"><img src="img/v047/menu-pas-verrous.jpg" alt="Locks writing: the menu of step 5"><figcaption>"Locks" writing: the selected step's menu</figcaption></figure>

**Note length**: in Acid and Locks writing, a note lasting several steps gets a large frame along its
whole length, filled inside, and the steps it covers show its note in small. You can see a note is
still sounding, and place another note on top. To lengthen or shorten a note: **length** in the step's
menu.

<figure class="wide"><img src="img/v047/duree-notes-acide.jpg" alt="Acid writing: step 3's note lasts three steps, framed along its whole length"><figcaption>Acid writing: a three-step note, framed along its whole length</figcaption></figure>

<figure class="wide"><img src="img/v047/duree-notes-verrous.jpg" alt="Locks writing: step 3's note lasts three steps, framed along its whole length"><figcaption>"Locks" writing: the same frame</figcaption></figure>

**Removing a note** resets its step: length, offset, accent, slide, condition, probability, repeats and
locks. The next note placed there starts from fresh settings.

**Nudge ◀ ▶**: the whole writing slides one step left or right, wrapping around (the step that falls off
comes back on the other side); notes, accents, slides, conditions and locks follow. On the panel: to the
right of "Writing" (drums: **All** or the selected **Pad** only), or in the locks row (that line only);
in the SEQUENCE screen: ◀ ▶ after "Clear pattern" (**Shift**: the selected line only).

**Panel transport**: on the first line of every panel, just left of the track selector, **●** record,
**▶** play (**❚❚** to stop), **■** stop — without leaving the instrument.

**A step's value: accent and slide.** In the SEQUENCE screen (**Accent** and **Slide** lines) as on the
panel (**Acc.** and **Sl.**), a touch turns the step's function on or off; a **long press** (right-click on
PC) opens its value, full size:

- **Accent**: the strength of this step's accent, from 1 to 100 %. With no value, the step takes the
  track's accent (the Accent setting at the bottom of the screen).
- **Slide**: the glide time to the next note, from 1 to 100 % of the step (the higher, the longer the
  glide), on synths that have portamento. With no value: the instrument's portamento.
- **▲ ▼** (held, the value scrolls), **drag** your finger on the value, or **Type…**; **Default** goes back
  to the track's or instrument's value. Every change is heard at once, and the window stays open while you
  adjust. Setting a value turns the step's function on.
- A cell that has its own value shows it (for example "54"). Values follow copy, nudge and undo, and are
  saved in the project.

<figure class="wide"><img src="img/pas-valeur.jpg" alt="Long press on an Accent cell: the accent strength of step 5"><figcaption>The accent strength of a step</figcaption></figure>

In the SEQUENCE screen, right-clicking a step opens the same settings: velocity, duration, offset,
**note**, condition (probability, A:B, Fill…), repeats, flam, and the **Locks** button.

**Turning pages**: a page shows 16 steps (one bar in 1/16). In the SEQUENCE screen, ◀ ▶ at the top (or
the dots), or **Shift** + Octave ◀ ▶ on the transport; on the panel, the page buttons (and **Follow** in
Locks writing); for the pads in Step role, the page shown is the one being written.

#### Track settings (no step selected)

The values at the bottom of the screen set the track's pattern:

| Value | Action |
|---|---|
| **Swing** | Shifts every other step (50 %: straight, up to 75 %) |
| **Length** | Number of bars of the pattern (1 to 32) |
| **Steps (end)** | Length to the step (e.g. 15 steps for an odd loop) |
| **Speed** | ×1/8 to ×2: the pattern plays slower or faster than the tempo |
| **Division** | Length of a step: 1/4, 1/8, 1/16, 1/32, 1/64, or triplets |
| **Direction** (drums: **Pad direction**) | Forward, backward, ping-pong, random |
| **Pad length** (drums) | A line that loops on its own length (polyrhythms) |
| **Accent** | Strength of the steps on the Accent line |
| **Visible octaves** (melodic) | The octaves shown in the piano roll |

#### Step settings

A **first click** on a set step **selects** it (it gets a frame); a second click removes it. With the
step selected, the values at the bottom of the screen set **that step only**:

<figure class="wide"><img src="img/sequence-pas.jpg" alt="SEQUENCE screen of a drum kit: a selected step and its settings at the bottom of the screen"><figcaption>A kick drum step selected: its settings at the bottom</figcaption></figure>

1. The **line** (a pad of the kit): touching its name selects it and all its steps (once more: deselects
   them).
2. **M / S** of the line: mute or solo a line.
3. The **selected step**.
4. The **Accent** lines (here "Total accent": every sound of the step louder) and **Locks only**.
5. The **tools**: Select, Brush, Select all, patterns A to P (right-click: launch it), Duplicate ×2,
   Clear line, Clear pattern, ◀ ▶ Nudge; for the selected step: "Lock settings on this step", "Close
   the step", "Remove condition and locks".
6. The **step settings**:

| Value | Action |
|---|---|
| **Note** (melodic) or **Flam** (drums) | The step's note; or a small hit just before the main one (8 to 60 ms) |
| **Velocity** | The **volume** of the hit (1 to 127) |
| **Duration** | How long the note holds (from 1/8 of a step to several bars) |
| **Offset** | Push the step slightly early or late (± 32/64 of a step): "human" feel |
| **Condition** | When the step plays (see the table below) |
| **Probability** | Chance that the step plays (0 to 100 %), on top of the condition |
| **Repeats** | 2 to 8 hits within the step (rolls), at equal, decreasing ↘ or increasing ↗ strength |
| **Locks** | Turn it right: the knobs of every screen write into this step |

**Step sound (1.1)**: in the **Locks** row under the keyboard, a step's details have a **Sound** list. Pick a
preset of the instrument (numbered as for program change: "Init" = 1, the factory sounds bank by bank, then
yours): **this step plays with that sound**, and the track goes back to its own sound at the next step without
a locked sound. The step shows "S12". Locks on the same step override the chosen sound. "— track's sound —"
removes the step sound. On a **MIDI track**, it is the device's sound (program), and the bank is locked too, with
the **Bank** list of the top bar (see § 14).

<figure><img src="img/v110/pc-son-du-pas.jpg" alt="Locks row under the keyboard: a selected step, the Sound list and the S3 mark on the step"><figcaption>Step sound: step 3 plays the instrument's sound no. 3 ("S3" mark)</figcaption></figure>

#### Conditions: steps that don't play every time

A condition makes a step play only in certain cases: that is what brings a short loop to life, with
variations and small fills without writing other patterns.

| Condition | The step plays… |
|---|---|
| **None** | every time |
| **A:B** (1:2, 2:2, 1:4, 3:4…) | on pass A out of B: 1:2 = every other loop (the 1st), 4:4 = on the 4th loop only |
| **FILL** | only while **Fill** is held (or Break): the fills |
| **NOT FILL** | only while Fill is **not** held (what goes silent during the fill) |
| **PRE** / **NOT PRE** | if the last conditional step on the same line played / did not play |
| **NEIGHBOUR** / **NOT NEIGHBOUR** | if the last conditional step on the line above played / did not play |
| **1ST** / **NOT 1ST** | only on the pattern's first loop / on every loop except the first |

#### Fill and Break: live fills and drops

- **Fill** (Play view, live view, or **N** key held): while it is held, the **FILL** steps play and the
  **NOT FILL** steps go silent. In the same pattern you can prepare a snare fill, a tom roll (with
  **Repeats** ↗), an open hi-hat… which only appear when you press: mini-breaks on demand.
- **Break** (button, or **B** key held): applies the **Break scene** while it is held — it's a scene like
  any other (set in the SCENES screen): for example kick muted, filter closed, echo pushed. Break **also
  triggers Fill**: FILL steps play at the same time.
- **Break · N bars** (timed Break): Break for 1, 2, 4, 8 or 16 beats, then it stops by itself on a beat
  (**Shift** + press: change the length).
- With **Shift** on, Fill and Break latch instead of being held.

#### Selecting, clearing, deleting everything

<figure class="wide"><img src="img/sequence-selection.jpg" alt="SEQUENCE screen: all steps selected, selection bar and bottom values"><figcaption>"Select all": the 20 steps of the pattern selected</figcaption></figure>

1. The **selection**: selected steps are framed.
2. The values at the bottom set **all the selected steps at once**: velocity (average; the differences
   between steps are kept), duration, offset, condition, probability, repeats, locks; on melodic
   instruments, "Transpose".
3. The **selection bar**: ◀ ▶ (nudge one step), Copy, Cut, Paste, Duplicate, Clear, Copy on drag,
   Locks, All.

**A single selected step** (Select mode or rectangle) opens **its menu**, like a chosen step: note,
velocity, length, offset, condition, probability, repeats, locks.

The gestures:

- **Select**: **Ctrl + A** or "Select all" (the whole pattern); the name of a line (all its steps);
  **Ctrl** + click (one step more or less); drag a rectangle from an empty cell; with a finger, the
  **Select** button then touch the steps.
- **Clear the selection**: **Delete** (or "Clear" in the bar).
- **Clear a line**: "Clear line" (the selected line: the pad, on drums).
- **Delete everything**: "**Clear pattern**" empties the whole pattern shown (notes, conditions, locks);
  the other patterns are untouched.
- A step keeps its note but loses its conditions and locks: "Remove condition and locks".
- A mistake? **Ctrl + Z** undoes (50 steps).

<figure><img src="img/sequence.jpg" alt="SEQUENCE screen: one line per pad (drums) or a piano roll (melodic instrument)"><figcaption>SEQUENCE screen: one line per pad (drums) or a piano roll (melodic instrument)</figcaption></figure>

### 4. Launching

CLIPS › Grid screen: each cell launches a pattern (at the start of the next bar); ▶ at the head of a row
launches the same letter on all tracks; ■ stops a track.

**16 rows, on two pages.** Each track has 16 patterns: the rows go from **A to P**. The **Rows** bar
(Mixer, Scenes, live view) shows them on a single line, 8 at a time:

- **◀ / ▶** (labelled "I–P" or "A–H") turn the page. They get a yellow outline when the row that is
  playing is on the other page.
- **−1 / +1** launch the previous or next row and **turn the page by themselves** (from H, +1 goes to I).
  They **skip empty rows**: if I to P are not written, +1 from H goes back to A.
- The page follows the row launched, also from the MIDI controller or the song, and it is the same
  everywhere (rows bar, CLIPS grid).
- From a MIDI controller, each of the 16 rows can be learned (right-click on its button), like −1 / +1 and ■.

### 5. Shaping the sound

**One instrument, three views, the same settings.** A track's sound is set:

- on the **synth panel** ("Open the synth"): all its knobs, like on the machine;
- in the **SOUND screen**: the same settings in tabs, at the bottom of the screen, with the presets;
- as **pedals** ("FX · Effects" on the panel): the track's 4 insert effects as a pedalboard, over the
  instrument (Esc goes back to the instrument); the **EFFECTS screen** shows the same effects in signal
  order.

Everything is linked: turning the cutoff on the panel also turns it in the SOUND screen, an effect
changed as a pedal also changes in the EFFECTS screen. Step locks, scenes, modulations, macros and MIDI
learn work the same way from all three views.

<figure><img src="img/son.jpg" alt="SOUND screen: the instrument settings in tabs, with its presets"><figcaption>SOUND screen: the instrument settings in tabs, with its presets</figcaption></figure>

<figure><img src="img/pedalier.jpg" alt="“FX · Effects” from the panel: the track's effects as pedals, over the instrument"><figcaption>“FX · Effects” from the panel: the track's effects as pedals, over the instrument</figcaption></figure>

<figure><img src="img/effets.jpg" alt="EFFECTS screen: the channel's 4 insert effects, in signal order"><figcaption>EFFECTS screen: the channel's 4 insert effects, in signal order</figcaption></figure>

**The curves of the SOUND screen can be adjusted with a finger (1.1).** Envelopes, filters and waveforms follow
the real values, and **their points can be dragged**: attack, decay, sustain, release (and the rate and level
envelopes of the FM synths), cutoff across and resonance up and down for a filter, pulse width of an oscillator.
A dragged point writes its setting **where the encoders write** (base sound, step lock, scene). While playing, a
**point runs along the envelope**; with a modulation (LFO…), a ghost point and a dotted curve show the sound being
played, and a line shows the whole range. The "M1 +30 %" depth under an encoder is set by dragging it.
**Settings › Display**: animated or still curves; above 90 % audio load for 1.5 s, the animation switches itself
off to leave room for the sound (message, turn it back on by hand).

<figure><img src="img/v110/pc-courbes.jpg" alt="SOUND screen, Envelope tab: the filter envelope with its points to drag"><figcaption>SOUND screen: drag the envelope points, the encoders follow</figcaption></figure>

**Golem Titan FX (1.1)**: nine high-end effects, a compact black-metal face in the pedalboard (with the time
settings, sync and freeze) and a **full interface** through "Open the module" (full screen on a phone):

| Effect | What for |
|---|---|
| **Titan Vintage** | Digital reverbs from the 70s–80s (12 models) and 3 vintage colours |
| **Titan Espace** | Mixing reverb: one "Space" knob (room → large hall), decay per band, output EQ, ducking, freeze |
| **Titan Limiteur** | Mastering limiter: 8 styles, 0–5 ms lookahead (compensated), true peak, oversampling, unity-gain listening |
| **Titan Écho** | Creative echo: two tape lines, ping-pong, "tape" or "stretch" time changes; filters, saturation, lo-fi, diffusion and pitch in the loop |
| **Titan Décapiteur** | Analogue saturation: 5 circuits (tube tape machine, console, germanium, triode, pentode), thump, high cut |
| **Titan Saturne** | Multiband saturation: 1 to 4 bands, 16 styles per band (tubes, tapes, transformer, amps, fuzz…) |
| **Titan Phaseur** | Phaser from 2 to 24 stages, 8 circuit styles; LFO, rhythm, steps, envelope |
| **Titan Flanger-Doubleur** | Two-tape flanger (through-zero) and voice doubler |
| **Titan Filtre** | 2 filters (series, parallel, stereo), 8 types, 6 to 48 dB/oct, self-oscillation, 9 styles; LFO, rhythm, follower |

**Restoration (1.1)**: seven tools to clean up sound, to insert like any effect or, better, in the **sample
editor** and the **AUDIO** screen (offline processing, maximum quality): **Denoiser**, **De-hum** (50 / 60 Hz
mains), **De-click**, **Spectral de-esser**, **De-plosive**, **De-clip** (redraws clipped peaks) and
**De-reverb** (removes room echo). Each tool has a **Listen** to what it removes.

**Latency**: some tools (denoiser, lookahead limiter…) delay the sound. GOLEM **compensates by itself**: the
other tracks, the groups and the returns wait, nothing drifts. The **Latency xx ms** indicator in the top bar
shows it; touch it to see which tools, on which track.

<figure><img src="img/v110/pc-titan-pedalier.jpg" alt="Pedalboard: Titan Vintage, Titan Écho and Titan Décapiteur as compact faces"><figcaption>Golem Titan FX in the pedalboard: adjustable displays, sync and freeze on the face</figcaption></figure>

<figure><img src="img/v110/pc-titan-espace.jpg" alt="Titan Espace, full interface: space, decay per band, times, output EQ"><figcaption>Titan Espace, full interface</figcaption></figure>

<figure><img src="img/v110/pc-restauration.jpg" alt="Pedalboard: Denoiser and De-hum"><figcaption>Restoration: Denoiser and De-hum as pedals</figcaption></figure>

### 6. Mixing

MIXER screen: volume, pan, mute (M), solo (S), sends to returns A to D, 7 groups and the master. The **sends A, B, C, D** are
knobs (tracks: in place of the EQ; groups: EQ and sends), also in the live view; **long press** (right-click):
exact value.
A strip's EQ acts after its insert effects; on the **master** it acts before them: a limiter in the last
insert stays the last stage of the sound and keeps its ceiling.

**Separate pad outputs (1.5)**: on the drum machines (Micro Tonnerre included) and the pad sampler, each pad has its own
**Output** (the pad's **Effect · sends** tab; pad sampler: the pad's settings):
**Track** (with the other pads, through the track's effects and volume) or **Group 1 to 7**. A pad sent to a group
arrives there after its level, pan and pad effects, bypassing the track's effects and volume: the kick in a
compressed group, the hats in another. On the pad sampler, a pad sent to a group also bypasses the sampler's two effect buses. It follows its track's mute and solo; a soloed group plays the pads sent to it.

<figure><img src="img/mixeur.jpg" alt="MIXER screen: tracks and groups, returns and master"><figcaption>MIXER screen: tracks and groups, returns and master</figcaption></figure>

### 7. Scenes

A **scene** is a list of settings (from any track, effect or mixer) with their values. There are
**32 scenes** (two banks of 16) and a **Break scene**. Two scenes sit on either side of the
**crossfader**: scene **A** on the left, scene **B** on the right. As you push the crossfader, the
settings move **smoothly** from A's values to B's (stepped settings switch in the middle). Only the
settings stored in A or B move: everything else stays as it is.

<figure class="wide"><img src="img/scenes-reperes.jpg" alt="SCENES screen: scene A, scene B, crossfader, scene grid, Break scene"><figcaption>SCENES screen</figcaption></figure>

1. **Scene A**: "Edit", then turn knobs on any screen (SOUND, EFFECTS, MIXER, panel, pedals): each
   setting you touch is added to the scene with its value. "Done" to exit. Values can also be adjusted in
   the list (drag), × removes a setting.
2. **Scene B**: the same, on the other side.
3. The A ↔ B **crossfader** (touch or drag; also in the Play view, the live view and from the MIDI controller).
4. The **scene grid**: touching a scene places it **on the side you hear** (where the crossfader is); with
   **Shift**, it goes **to the other side**, ready to be brought in with the crossfader. Right-click:
   mute scene. The "Scene A" / "Scene B" values at the bottom also choose the scene on each side.
5. The **Break scene**: applied while **Break** (or the **B** key) is held.
6. **Rows A to P**: launching a row also launches its **linked scene** (set in CLIPS).

**Playing several scenes in a chain**: crossfader on the left on scene 1. **Shift** + scene 2: it goes to
B. Push the crossfader to the right: the sound glides from scene 1 to scene 2. **Shift** + scene 3: it
goes to A (the side you no longer hear). Bring the crossfader back to the left: the sound glides to scene
3. And so on, as many scenes as you like, without a gap. Crossfader movements are recorded in the song
("Rec motion"). From a MIDI controller, Program Change 0 to 31 launch scenes 1 to 32 (on a channel no track is set to).

<figure class="wide"><img src="img/scenes-crossfader-pc.jpg" alt="SCENES › Crossfader on PC: scene 1 in A, scene 9 in B, crossfader, grid of 16 scenes, Break scene, 16 assignable knobs"><figcaption>SCENES › Crossfader (PC): scene 1 in A, scene 9 in B, the crossfader between them</figcaption></figure>

**The vector pad** (SCENES screen, **Vector** tab; the **Crossfader** tab keeps the A / B crossfader).
Four scenes, one per corner (**A B C D**, chosen in "Corners"), blend according to the position of the
dot on the pad: in the centre, all four in equal parts; in a corner, that corner's scene.

- **Pad active**: the pad replaces the A / B crossfader. Touching the pad activates it and places the dot;
  double-click: back to the centre. **X** and **Y** are also set at the bottom of the screen.
- **Motion**: the dot moves by itself around its place — Circle, Infinity, Diamond, Square, Triangle,
  Bounce, Random, or **Drawn** ("Draw a shape": draw it with your finger). The chosen shape is shown on
  the pad.
- **One cycle in**: from 1/2 to 128 bars, locked to the tempo. **Size**: the extent of the motion.
  **Height**: flattens or stretches the shape (from 5 % to 200 %): the circle becomes an oval, the square
  a rectangle, the infinity sign squashes or stretches. **Rotation**: turns the shape (0°, 45°, 90°,
  135° in one touch; Infinity turns vertical at 90°). A drawn shape keeps its place and direction.
- **Shaping the motion on the pad**: dragging **moves** it (without jumping). On PC, **right-click drag**
  up or down: size; left or right: rotation; **wheel**: size, **Shift + wheel**: rotation. With fingers,
  **two fingers**: pinch for size, twist for rotation.
- All these values can be handed to an assignable knob or to the MIDI controller.

<figure class="wide"><img src="img/scenes-vecteur-pc.jpg" alt="SCENES › Vector on PC: the pad, the four corners, the Infinity motion shown at 95 % size"><figcaption>SCENES › Vector (PC): the "Infinity" motion travels through the four scenes</figcaption></figure>

**Live** (raspberry button on the rail, or ⛶ Live view next to the Crossfader / Vector tabs): the whole performance on a
single screen, the showcase for playing live. At the top: Back, ● ▶ ■, **Crossfader** or **Vector** mode
(with, in Vector, the motion, cycle length, Draw), the selected track and **Open the instrument**; then
the **16 assignable knobs with the name of their function**; the **rows** (see below).

- **Crossfader mode**: scene A and its settings, a big crossfader (A, B, double-click: middle), scene B;
  next to it, the scene grid (banks 1–16 / 17–32, touch: launch) and the Break scene.
- **Vector mode**: the square pad and all its settings (corners, motion, length, size, height, rotation,
  drawing). **Crossfader** and **Vector** choose the view: switching to Crossfader stops the pad, switching
  to Vector does not start it. You set it up (you can even place the dot with your finger) without the
  sound changing, then **Pad stopped / Pad active** (green while it plays) starts or stops it.
- The live view's **scene cards** are for playing: the scene name and its settings. You edit them
  beforehand, in the SCENES screen.
- **Console** (PC): the 16 tracks with volume fader, peak meter, **FX** (the track's effects, as pedals),
  **M / S**; **Tracks / Groups** shows the mixer groups, and in Tracks view the groups in use take the
  place of tracks with no instrument. Touching a track's name or fader selects it (Open the instrument,
  effects, knobs to assign); ✕ in the instrument or the effects brings you back to the live view.
- At the bottom: the **position** (bar, beat, loop, song row), **Fill, Break, Break 1 bar, Shift** and **Photo / Recall / Knob mods**.
- On a phone, the console becomes the track list (name: select, M / S).

<figure class="wide"><img src="img/vue-live-crossfader.jpg" alt="Live view in Crossfader mode: scene 1 and scene 9, big crossfader, scene grid, console of the 16 tracks with faders, FX, M / S, 16 named knobs"><figcaption>Live view · Crossfader</figcaption></figure>

<figure class="wide"><img src="img/vue-live-vecteur.jpg" alt="Live view in Vector mode: square pad with the Infinity motion turned 45°, pad settings, console of the 16 tracks, position and Photo / Recall / Knob mods"><figcaption>Live view · Vector</figcaption></figure>

<figure><img src="img/vecteur-grand.jpg" alt="Live view on a phone: top bar, 16 knobs, rows A to H, pad and M / S of the 16 tracks"><figcaption>Live view on a phone</figcaption></figure>

### 8. Song

CLIPS › Song screen: **rows** played one after another in song mode. "Rec performance" turns your
playing into rows; **REC** (or "Rec motion") records the movements: knobs, faders, EQs, mutes, solos,
groups, crossfader. In song mode they go to the song; in loop mode, a track's settings go into its
pattern's loop.

<figure><img src="img/morceau.jpg" alt="CLIPS › Song: the rows (pattern of each track) and, below, the recorded curves"><figcaption>CLIPS › Song: the rows (pattern of each track) and, below, the recorded curves</figcaption></figure>

### 9. Audio arrangement

CLIPS › Audio screen: place the playhead, "● Record a take", play (the take starts at the beginning of
the next bar and lands at the playhead); at the end, each track becomes audio clips, to split, move,
duplicate; **Arrange mode** to hear them; WAV or MP3 export of the finished track.

**Recording a loop, right on the bar**: place the loop on the ruler (right-click + drag, "Bar" snap),
turn **Loop** on, then "● Record a take". The take starts at the beginning of the next bar, lasts
**exactly** the length of the loop, **stops by itself** at its end (to the sample) and lands at the start
of the loop: each track played becomes a clip exactly the length of the loop. No more stopping by hand at
the right moment.

**AUDIO screen ("● Audio" button at the top, 1.1)**: a whole screen to record and process. A **long press**
on "● Audio" starts right away with the last settings.

- **What is recorded**: the **Master**, the **Processed master**, ticked **tracks** (one file per track, or "A
  single track" = their sum), returns A to D, the **input** (mic / line, with its meter). While listening, you
  only hear what you record.
- **Start and end**:
  - **Synced**: the take starts with playback (or at the next loop cycle) and stops **exactly**, to the sample:
    end of the song, STOP, or end of the current cycle when you press "■ Audio" again;
  - **Perfect loop**: one run-up cycle plays first (echoes and compression settle), then the take lasts
    **exactly one cycle**, with a crossfaded join: the loop replays **without a click** (prefer WAV);
  - **Bars**: exactly N bars; **Free**: everything, even without playback, until "■ Audio".
- **Format**: 24-bit WAV, 32-bit float WAV, 320 kbit/s MP3 (no silence added at the start).
- **Recording chain**: **4 effects** of your choice (Restoration or any effect), applied **after the take**
  (maximum quality; the raw take is kept) or **during the take** (file processed and realigned as it is
  written). **Listen to the processing** sends the output through the chain, latency shown.
- **Where it goes**: **Recordings**, **Processed sound** (files named "Track – 128 BPM – 4 bars – processed"),
  **Into a pad** (first free slot of the chosen track), or **Replace the original** (can be undone).

<figure><img src="img/v110/pc-audio.jpg" alt="AUDIO screen: tracks 2, 3 and 6 ticked, synced take, chain with the Denoiser"><figcaption>AUDIO screen: sources, start and end, format, destination, 4-effect chain</figcaption></figure>

Takes are stored in **Library › My recordings**.

**Exporting the arrangement**: "Export" offers **the loop** (the ruler area) or **the whole arrangement**,
exactly to length, as 24-bit WAV or 320 kbit/s MP3. **Several clips at once**: tap a lane's name to select
all its clips, **Ctrl+A** selects everything, and dragging the edge of a selected clip adjusts every selected
clip.

<figure><img src="img/montage.jpg" alt="CLIPS › Audio: the clips of each track, the ruler, the playhead; below, the selected clip (volume, fades, split, copy, duplicate)"><figcaption>CLIPS › Audio: the clips of each track, the ruler, the playhead; below, the selected clip (volume, fades, split, copy, duplicate)</figcaption></figure>

### 10. Saving

SETTINGS › Project screen: Save (a .gbx file with sounds, samples, sequences, scenes) or "As template"
(settings and sounds, without the writing). **Techno demo**, **Tribe demo**, **New empty project** and **Open…** light
up yellow when touched, and a message confirms the loading. The Tribe demo (1.1, 180 BPM) has 5 instruments, 4 scenes, the
vector pad on a circle and a short song (intro, build-up, break, drop): just press Play. The Techno demo is deliberately light (7
instruments, 11 effects) to run on every phone. It also shows the vector pad in motion (Circle, one
cycle in 16 bars) and assignable knob 1 linked to the filter cutoff of Kick Killer. The audio arrangement
is stored in the "&lt;project name&gt; - audio" folder next to the file.

<figure><img src="img/reglages.jpg" alt="SETTINGS screen: project (demo, empty, open, save, template), folders, recording, MIDI"><figcaption>SETTINGS screen: project (demo, empty, open, save, template), folders, recording, MIDI</figcaption></figure>

**On tablets and phones**: projects are saved and opened **inside the app** ("Saved projects" list, tap
to open; any name, otherwise the date). **Export a copy…** and **Import a file…** use the system file picker
(Downloads, Drive…) to exchange a project.

**Undo and photo**: ↶ ↷ (Ctrl+Z, Ctrl+Y) undo up to 50 steps. **Photo** freezes all settings; **Recall**
goes back to it in one gesture (and can be undone with Ctrl+Z).

### 11. Samples and Library

**Do this first: tell GOLEM where your sounds are.** The Library (pads, samplers, "Sample…") opens in the
samples folder; set it right and you land straight on your sounds.

- **On a computer (Windows, Mac)**: **SETTINGS** screen (⚙ on the rail) › **Folders** block › **Samples** row ›
  **Choose…**, then pick the folder where you keep your sounds (for example `Documents\My samples`). It is kept
  for every project; **Default** goes back to `Documents\Groovebox`, **Open** shows it in the file explorer. Do
  the same for **Projects** (Open… and Save… start there) and **Presets** (one subfolder per synth or effect,
  then your banks).
- **On a phone or tablet**: the system does not let the app read a folder freely, so the sounds are **copied**
  once. **SETTINGS › Folders › Samples › Personal folder…**: pick your sound folder, everything in it (subfolders
  included) is copied to **Library › Custom**; running "Personal folder…" again only adds the new ones.
  **Import files…** copies a few chosen sounds to **Library › Imported**.

- Formats accepted everywhere (pads, samplers, import, Library): **WAV, AIFF, FLAC, OGG and MP3**.
- **"Sample…"** (a sound taken from outside the Library): the sound is loaded at once on the pad or sampler,
  and **saved inside the project** (.gbx) at the next save — the project stays complete even if the original
  file moves.
  - **On a computer**, the original file stays where it is: nothing is copied. To find it in the Library, put it
    in your samples folder (see above).
  - **On a phone or tablet**, it is also copied to **Library › Imported**, so you can pick it again later without
    the file picker.
- **Settings › Personal folder…**: copies every sound of a folder of the phone or computer (subfolders
  included) into **Library › Custom**; doing it again only adds the new ones.
- **Library › My recordings**: your audio takes ("● Audio" button).
- **Drum presets with their samples (1.7)**: saving a kit preset (or a pad preset) also stores the samples of its
  pads, in a "<name> - échantillons" folder next to the preset. Loading it puts each sample back on its pad (a pad
  that had none is cleared). Older presets leave the pads' samples untouched.
- **Sample on a drum machine pad** (pad's **Sample** tab): **Retrigger** — "Cuts the previous one" (default) or
  "Overlap" (earlier hits ring on, 4 at most); **Playback** — "To the end" (default) or "While the note lasts" (the
  end of the pattern note stops the sound, 15 ms fade; Orbitorium hits play to the end). **Kit** tab: **Preset
  change** — "Tail rings on" (default) or "Cut everything": when a kit or Orbitorium preset is applied, sounding
  notes stop.

**Sample editor (1.1)**: the same everywhere — sampler panels, drum kit pads, TRACKS screen (**long press** or
**right-click** on a track that plays samples), a take sent into a pad. Waveform and selection; **Invert**,
**Normalize**, **Fade in / out**, **Trim**, **Silence**; and **Process…**: a chain of **4 effects** (Restoration
included) computed **offline** (no latency while playing), **previewed**, then applied **in place of** the sample
— the pads and patterns that play it don't change. **Undo** keeps 8 versions.

### 12. Three special instruments

- **Glutamake** (wavetables and physics): two wavetable oscillators (A/B mix, morphs, modifiers); **Physics**
  page: a **ball** rolls on a surface (tilt, friction, bump, edges that absorb or bounce back). **Hold it with a
  finger** and **release it with a flick**, or let each note throw it; its motion (X, Y, distance, angle, hits)
  feeds the matrix. **Motion sequence** page: 4 lanes of 16 steps (loop, direction, division, smoothing,
  probability).
- **Good Doctor** (hybrid wavetables): three oscillators **A, B, C**; for each, the **Table**, the **Position**,
  **two warps in a row** (Warp 1 and 2 with their amount), the start **Phase** and its randomness, and the
  **Output** (both filters, F1 only, F2 only, or **Direct** for a clean low end). Sub oscillator and noise with
  their own output; **two filters** (14 types) in **series** or **parallel**; per-voice distortion; 32-slot
  matrix and 8 macros.
- **Pieuvre 8** (performance sampler with 8 lines T1 to T8): the last note played (keyboard, pads, MIDI while
  stopped) is written to the steps you place; **lengthen a note** by dragging a step's right edge; a selected
  step opens its **menu** (note, velocity, length, offset, condition, probability, repeats, locks).

<figure><img src="img/v047/good-doctor.jpg" alt="Good Doctor: three wavetable oscillators, two warps each, two filters"><figcaption>Good Doctor: three wavetable oscillators, two warps each, two filters</figcaption></figure>

<figure><img src="img/v047/glutamake.jpg" alt="Glutamake: the ball, the wavetables, the filter"><figcaption>Glutamake: the ball, the wavetables, the filter</figcaption></figure>

### 13. FM Player: M-VAVE FM-1 firmwares

The **FM Player** runs inside GOLEM the **firmwares** (`.fwsc` files) written for the M-VAVE **FM-1** synth
box: its processor is **emulated**, and each firmware becomes a GOLEM instrument, played by the sequencer, the
piano, the pads and MIDI, with its screen and controls on the panel. It also works inside music software (VST3 /
AU plugin).

- **15 free firmwares included**, copied once to **Library › Samples › Firmwares** at first launch: B1, FIZZ,
  FM-106, FMini-1, Felucca, Frodhes, GR!MM, JIANT FM, MYCELIUM, Melodee, OberVave, SLOOP, X0X, sloopDX, zp12
  (authors, GPL-3.0 / MPL-2.0 licences and sources in `FIRMWARES-LICENCES.md`). **Firmware…** loads another
  `.fwsc` file (your own, or a community firmware).
- **The machine**: the live screen, KNOB 1 to 4, SELECT, PRESETS, ALGORITHM, the MASTER pot, the 14 function
  keys (FX… REC, OCT − / +) and the 27 small keys with their LEDs (in the firmwares' SEQ mode they act as steps).
  Knobs are set by dragging up or down, or **by turning** around the knob.
- **Tracks T1 to T4** (under the piano, as on Pieuvre 8): each T plays on **its own MIDI channel** — T1's channel
  ("T1 channel", Auto by default), then the next ones. Multi-track firmwares (SLOOP, sloopDX, JIANT…) thus play
  their 4 tracks. The selected T is the one you write (**Acid** and **Locks** rows, **SEQUENCE** screen with 4 lines
  and "T in notes ♪") and the one played by the piano, the pads and MIDI.
- **⤢ Big**: the machine on the whole screen area (phone and tablet), with GOLEM's piano and T1 to T4 at the
  bottom, **M / S** above each T, the chosen T's **step row** (locks, bars, shifting the T or everything; Copy /
  Paste / Clear and **Locks** under the screen) and **Library** to switch firmware. **✕ Close** goes back to the
  panel.
- **Background of your choice**: the dots next to "Big" — **Amber**, **Night**, **Emerald** or **Plain** (kept on
  the device).
- **Settings**: Level, Transpose, **Lead** (how far ahead the emulation runs, 40 ms by default: raise it if the
  sound crackles on a slow device), **MIDI clock** (the firmwares' sequencers follow GOLEM's tempo), **Notes played
  by** (Auto, MIDI, or the box's keys for firmwares that don't read MIDI).
- **The box's 8 controls on your controller**: KNOB 1 to 4, SELECT, PRESETS, ALGORITHM and MASTER are also
  instrument settings. **Long press** (or right-click) a knob: **MIDI learn**, assignable button, modulation, as
  on every synth. On the **SOUND** screen, the **Box** section puts them under the **8 encoders**. The knobs go
  from **0 to 100 %**: by finger, the whole travel in one drag (or by turning).
- **Knob travel** (Firmware panel, folded): how many firmware clicks go from minimum to maximum, knob by knob —
  **128** for KNOB 1 to 4, **4** for ALGORITHM (a quarter turn per algorithm), 256 for SELECT and PRESETS.
  Firmwares don't all count the same: if a setting reaches its end too early, lower its travel. At **0 %** and
  **100 %**, GOLEM re-aligns the firmware on its end stops.
- **The box's 14 keys** (FX, SCL, ENV, LFO, EDIT, GLO, HOME, SAVE, ARP, SEQ, PLAY, REC, OCT − and OCT +):
  **right-click** or **long press** to learn them — a controller button then presses the box key (it lights up
  blue while learning).
- **MIDI controller controls** that GOLEM has not learned go straight to the firmware.
- **Paused** after 20 s without playing (saves battery): a note or a key wakes it up.

<figure><img src="img/v100/fm-player-ambre.jpg" alt="FM Player, Amber background: the machine, the sloopDX screen, T1 to T4 and the Acid row under the piano"><figcaption>FM Player (Amber background): the machine, T1 to T4 and the Acid row under the piano</figcaption></figure>

<figure><img src="img/v100/fm-player-grand-telephone.jpg" alt="Big mode on a phone, Night background"><figcaption>Big mode on a phone (Night background): screen, knobs, piano and T1 to T4</figcaption></figure>

<figure><img src="img/v100/fm-sequence-pads.jpg" alt="FM Player Sequence screen: the 4 lines T1 to T4, pads folded out"><figcaption>Sequence screen: one line per T track (one firmware MIDI channel each), pads folded out to play</figcaption></figure>

<figure><img src="img/v100/fm-sequence-telephone.jpg" alt="FM Player Sequence screen on a phone"><figcaption>The same sequence on a phone</figcaption></figure>

<sub>M-VAVE and FM-1 are trademarks of their respective owners. OFAD GOLEM is not affiliated with, endorsed or
sponsored by M-VAVE; these names are used only to state compatibility with firmware written for the FM-1.
Emulation is based on fm1-emu (Joakim Eriksson, MIT licence). No original M-VAVE software is included: the bundled
firmwares are free community works, with their authors and sources credited.</sub>

### 14. MIDI track: playing an external synth or drum machine (1.1)

The **MIDI track** instrument (**External MIDI** family, TRACKS screen) makes no sound: it **plays the connected
device** (synth, drum machine, module). Everything a track has works on it: sequencer (Acid, Locks, SEQUENCE),
locks, scenes, modulations, launching, song, piano, pads and controller.

- **The top bar** (lists): **Device** (the MIDI output; ↻ reads the list again; the link type — USB, Bluetooth,
  network — is shown when the system reports it), **Send** (channel 1 to 16), **Receive** (the channel that
  plays this track from a keyboard), **Bank** and **Sound** (CC 0, CC 32 = 0, then program change, like the
  remote). On a phone, **Bluetooth…** opens pairing.
- **32 knobs in 4 sections of 8**: each knob sends its value as a **CC**. **Touch a section title to rename it**
  ("Filter", "Envelopes"…): the names are kept in the project. A knob's small **⚙ wheel** opens its settings:
  **Learn** (touch it, turn the synth's knob: its CC number and channel are set), **CC** (0 to 119),
  **Channel**. Nothing is sent on loading: the device's sound is not overwritten; "Send at start" sends the
  values again at playback.
- **CC numbers and channels are fixed**: set them once and for all. A scene, a lock, an LFO or a curve can
  **never** change them (only the knob's value moves), and CC 120 to 127 (device commands: all off, reset)
  are never sent.
- **16 pads**, set up with their ⚙ wheel like those of the remote: **CC held** (127 while pressed), **CC on /
  off**, **CC steps** (each press moves to the next value, 2 to 8 values) or **Note**.
- **Sequencer**: the step row is under the keyboard as on the synths. Long press on a step, then: turning one
  of the 32 knobs sets a **CC lock**; touching a pad **locks** it on that step (pressed for the step's note
  length, every time round); the **Bank** and **Sound** lists set the **step sound** (the program change goes out
  just before the note).
- **MIDI effects**: arpeggiator (20 modes, octaves, rate, length, hold, swing), chord and spread, scale and
  root, note echo (fading repeats, transposition), probability, fixed or random velocity, transposition.
- **Mute and solo**: notes in progress stop, nothing goes out while the track is muted.
- **Output**: in the application (PC, Mac, phone), the output chosen in "Device" (one output shared by all MIDI
  tracks, each on its own channel). In music software, the **plug-in's MIDI output**.
- **Possible links**: **USB** everywhere; **Bluetooth MIDI** on phones and tablets (Bluetooth…) and on Mac (the
  system pairing window); on Windows PC, through a bridge driver that creates a standard MIDI port; **network**
  through a driver such as rtpMIDI, which shows up as a device in the list. What the device sends back to GOLEM
  does not replay the track (no MIDI loop).

<figure><img src="img/v110/pc-midi-piste.jpg" alt="MIDI track: Device, Send, Receive, Bank, Sound bar; 4 renamed sections of 8 knobs; 16 pads"><figcaption>MIDI track: the top bar, the 32 knobs in 4 renamed sections, the 16 pads</figcaption></figure>

<figure><img src="img/v110/pc-midi-reglage-bouton.jpg" alt="Settings of knob 2: Learn, CC 71, channel"><figcaption>A knob's ⚙ wheel: Learn, CC number, channel</figcaption></figure>

<figure><img src="img/v110/pc-midi-son-du-pas.jpg" alt="MIDI track: step 5 plays the device's sound 12"><figcaption>Step sound: step 5 sends sound 12 to the device just before its note</figcaption></figure>

### 15. Kick Forge: build your kick layer by layer (1.2)

**Kick Forge** (**Drum kits** family) builds **the kick drum** the way it is built in the studio: you **stack parts**
(a punch, a click, a body, a rumble, a crunch…) and set each one like a track. The whole kick is **recalculated at
every change, at maximum quality**, then played back as is: what you hear is exactly what the display shows, and it
costs almost nothing to the processor while playing.

- **The library** (☰ Library, or click a layer's name): **680 parts calculated by GOLEM**, all **in the kick's
  key**: Punches (clean, techno, hard, hollow, industrial, oldschool, distorted, zaag), Crunches, Rumbles, Clicks,
  Percs, Punch tops, Punch reverbs, Layers (rumble, schranz, top), Bodies (sub) and Reverse bass. Rumbles, chopped
  crunches and reverse basses **follow the tempo**. **My samples**: drop a sound file on a layer; it is **tuned**
  to the kick's key (its pitch is detected), and "Use this key" does the opposite.
- **Layers** (up to **8**, "+ Add"): each one has its part (◀ ▶ for the next one), its **volume**, **pitch**,
  **stretch** (longer or shorter without changing the pitch) and its buttons **⚄** (another part of the same
  family), **lock**, **M** (mute), **S** (solo), **Ø** (polarity), **⇆** (reversed), **✕** (remove).
- **The big display** (views **Layers**, **Sum**, **After effects**, **Clipping**, sixteenth-note grid):
  everything is set **with the mouse or a finger** on the selected layer — the **circles** are the fade-in and
  fade-out (left-right: length, up-down: curve; **Shift** for fine moves), the **end bar** is the length, and
  **the layer's body moves** in time (**Ctrl**: snaps to sixteenths).
- **Under the layers**, every setting of the selected layer: source (volume, pitch, fine, stretch, offset,
  length, tuned sample), fades, **strip** (high-pass, low-pass, 3-band EQ, attack, sustain, distortion with 10
  types) and play (volume, velocity, **fixed pitch or following the note**, **automatic gain**: the kick comes out
  at the **same perceived level** as the drum machines' kicks, −15 LUFS, with a limiter keeping the peak under
  −1 dB; **auto phase**: each layer's low end is phase-aligned with the others, so the layers add up instead of
  blurring — the attack is left untouched).
- **Kick effects**: a **rack of 9 modules** in the order you choose (▲ ▼, ✕, "+ Add a module"): EQ, M/S EQ,
  distortion, **kick shaper** (8-point volume curve drawn with the mouse), transients (tempo-synced),
  **convolution** (27 calculated responses: clicks, boxes, reverbs, rumble tails, sub drops, textures, tonal bodies;
  3-point wet curve), **finalizer** (bass boost, mono bass, clipping, with a view of what it squashes),
  multiband and resonant filters. Each module has its own mix.
- **Styles and randomize**: 15 styles (Rumble, Reverse bass, Industrial, Psy, Schranz, Clean rumble, Newstyle,
  Rawstyle, Hard techno, Gabber, Frenchcore, Hardstyle, Techno, **Psy · kick + bass**, and **Free build**). **⚄ Randomize** draws a
  complete kick in the chosen style; in **free build**, it keeps your parts and only varies their settings.
  **Keep fades** protects them, a **locked** layer is never touched, **→ Free build** keeps the drawn kick to
  tweak it, **Clear** starts from scratch. **84 factory kicks** (6 per style).
  **1.3**: the **Psy · kick + bass** style sets up the psytrance pair (a short "zap" kick and a rolling bass)
  with the new **psy punch (zap)**, **psy bass body** and **psy FM bass** parts.
- **At the bottom**, one octave of notes from the key: to play the kick (and make it follow the note in
  "Played note: Follows" mode).

<figure><img src="img/v120/en/pc-kickforge.jpg" alt="Kick Forge: style, key, tempo, randomize; the display; the five layers of the Hardstyle 01 kick; the selected layer's settings"><figcaption>Kick Forge: the display, the kick's layers, the selected layer's settings</figcaption></figure>

<figure><img src="img/v120/en/pc-kickforge-bibliotheque.jpg" alt="The library open over the display: families, flavors, parts"><figcaption>The library: families, flavors and parts, all in the kick's key</figcaption></figure>

<figure><img src="img/v120/en/pc-kickforge-effets.jpg" alt="Kick effects: the rack, the finalizer and the Clipping view"><figcaption>Kick effects: the 9-module rack in the chosen order; the finalizer and what it squashes (Clipping view)</figcaption></figure>

### 16. Good Doctor 2: wavetables, grains and spectrum (1.2)

**Good Doctor 2** (**Polys** family) joins Good Doctor (which stays as it is). It is a large hybrid synth made for
today's sounds, from **hard basses** (gabber kick-bass, "suction" reverse bass, off-beat bass) to pads and leads.

- **Three oscillators A, B, C**, each in one of **three modes**: **Tables** (16 calculated tables, two warps in a
  row out of 25), **Grains** (granular: size, density, spray, scan, reversed share…) or **Spectral** (partials,
  stretch, shift, tilt, odd / even, blur, scan). For each: unison up to 7 voices, **inversion**, **delay**
  (0 to 100 ms), output to the filters or **Direct**.
- **Sub-oscillator** and **noise**; **two filters** (18 types) in series or parallel; **4 envelopes** (the 3rd for
  pitch: kicks), **5 LFOs** (including *pump* and *suction*, and two drawable step LFOs), **32-slot matrix**,
  **8 macros** and arpeggiator.
- **Mixer**: A, B, C, sub-oscillator and noise side by side (level, pan, output, inversion, delay).
- **Effects rack** of 10 modules: dimension, distortion (10 types), flanger, phaser, chorus, delay, **single or
  3-band upward and downward compressor**, filter, EQ, reverb.
- **Table editor**: draw your own waves (line, curves, ramps, sine, noise, formula, harmonics), import a wavetable
  WAV, save to **Custom 1 to 3**.
- **Granular** and **spectral** read the **track's sample** (slot 1), otherwise 6 calculated sources (choir, breath,
  bells, voice, strings, rumble).
- **100 factory sounds**: acid, basses (gabber, frenchcore, hardstyle, rawstyle kicks, reverse bass, reese,
  hoover, wobble…), leads, pads, plucks, keys, strings, brass, arpeggios, effects.

<figure><img src="img/v120/en/pc-gooddoc2.jpg" alt="Good Doctor 2: three oscillators, two filters, drawn envelopes and LFOs"><figcaption>Good Doctor 2: oscillators, filters, envelopes and LFOs</figcaption></figure>

<figure><img src="img/v120/en/pc-gooddoc2-editeur.jpg" alt="Good Doctor 2 table editor"><figcaption>The table editor: draw, calculate or import your waves</figcaption></figure>

### 17. Micro Tonnerre: one synthesis for the whole drum kit (1.2)

**Micro Tonnerre** (**Drum kits** family) is a drum machine with **universal synthesis**: its **8 channels** all share
the same simple, quick-to-set architecture, which makes a kick as well as a cymbal, a clap or a metallic
percussion.

- **One channel**: an **oscillator** (sine, triangle, saw; pitch modulation by decay, sine or random; attack and
  decay) and a **noise** (low-pass, band-pass or high-pass filter, resonance, mono or **stereo**; exponential,
  linear or **clapped** envelope for claps), then the **oscillator / noise mix**, an **EQ**, **distortion**, level,
  pan, **choke** (4 groups) and two sends.
- **The channel list**: the **number** plays the channel, the **name** selects it; the **channel shape** shows its
  envelopes and pitch live. **The kit** page: the 8 channels in columns, like a mixing desk.
- **Pads 9 to 16** replay channels 1 to 8 (16-pad controllers). Everything can be locked per step, and
  **morphing** from one kit to another is done with **scenes and the crossfader**.
- **64 factory kits** in 9 banks: Classics, Electro, Techno, House, Hip-hop, Minimal, **Rave 96** (in the spirit of
  late-90s groove boxes), **Hard** (gabber, frenchcore, hardstyle, tekno…) and Experimental.

<figure><img src="img/v120/en/pc-microton.jpg" alt="Micro Tonnerre: the 8 channels, the selected channel's shape, mix, oscillator and noise"><figcaption>Micro Tonnerre: the channels, the selected channel's shape, oscillator and noise</figcaption></figure>

<figure><img src="img/v120/en/pc-microton-kit.jpg" alt="Micro Tonnerre, The kit page: the 8 channels in columns"><figcaption>"The kit" page: the 8 channels in columns</figcaption></figure>

### 18. Gamer Lover: game console chips (1.3)

**Gamer Lover** (**Polys** family) brings together the sounds of **8 and 16-bit** game consoles from the 90s and
2000s in a single instrument. The **Chip** selector changes the whole engine, and the front panel's **CRT TV**
changes with it: it shows the wave, the operator diagram or the drum pads.

- **8-bit**: square with 4 widths (12.5 to 75 %, fixed or animated), **stepped triangle** with 16 levels, long or
  short noise; stepped volume as on the console.
- **Handheld**: the same square, plus a 32-step **4-bit table** (8 waves: sine, saw, organ, voice, bell…).
- **16-bit FM**: **4 operators**, **8 algorithms**, feedback, ratio and level per operator, modulator decay and the
  period converter's **grain**.
- **16-bit samples**: 8 short block-compressed samples (strings, choir, electric piano, brass, flute, bass, guitar,
  organ), soft or hard playback.
- **Drums**: **16 pads** (notes 36 to 51) — kicks, snares, clap, hi-hats, toms, bell, and game sound effects (coin,
  jump, explosion); tap the pads on the TV to hear them.
- **Tables** run at the frame rate (**60 or 50 Hz**): fast **arpeggios** (fake chords), pitch drop, delayed
  vibrato, volume envelope.
- **Console output**: resolution (4 to 16 bits), sample rate (full down to 11 kHz), output filter (Living room,
  Handheld, TV), stereo width, and an **8-tap echo** with its filter.
- **95 factory sounds**: Basses, Leads, Pads, Keys, Arpeggios, Drum kits, Effects (coin, laser, life lost…).

**On the phone (trial)**, Gamer Lover has a pad-machine style screen: **8 menus** on the left (Play, Waves, FM,
FM levels, Tables, Volume, Drums, Console), the TV and the chip pills in the middle, and a row of **8 knobs** that
follows the chosen menu. If you like this trial, other instruments may move to this layout.

<figure><img src="img/v130/en/pc-gamer.jpg" alt="Gamer Lover: the CRT TV, the chip cartridges, the chip, envelope, wave, FM and sample settings"><figcaption>Gamer Lover: the TV follows the chosen chip</figcaption></figure>

<figure><img src="img/v130/en/pc-gamer-tables.jpg" alt="Gamer Lover, Tables and output page: the 16 drum pads, arpeggio, pitch, console output and echo"><figcaption>"Tables and output" page: drums, tables, console output</figcaption></figure>

<figure><img src="img/v130/en/tel-gamer.jpg" alt="Gamer Lover on the phone: 8 menus, the TV, the chip pills and 8 knobs"><figcaption>On the phone: the pad-machine style screen</figcaption></figure>

### 19. Frost Fang: the psy synth with the ORB (1.3)

**Frost Fang** (**Pads** family; *Croc Glacé* in the French interface) makes sounds that keep turning and
changing: psychedelic drones, morphing pads, strange textures, glitches, metallic sounds, sweeps, lasers and a
few squelch sequences.

- **Two wavetable oscillators**: a **carrier** and a **modulator** (two waves A and B mixed), position, PWM,
  **phase distortion**. Its own tables (classic, vowels, FM metal, crystal…), "Resonance" and "Noise" tables, the
  tables from **Glutamake, Good Doctor and Good Doctor 2**, and your **custom tables** (a WAV from the Library,
  2048-point waves or a single cycle).
- **Bite!**: modulator-to-carrier **FM**, **fold**, **bit crushing**, soft saturation, sub-oscillator, noise from
  white to brown.
- **Filter** with 8 types (low-pass 24 and 12, band-pass, high-pass, notch, comb + and −, formant), two stages,
  and three **envelopes** (amp, filter, and a "zap" modulation envelope to FM and pitch).
- **LFO sequencer**: **8 LFOs** played by **4 lanes of 32 steps**; each step plays one of the LFOs or a fixed
  level. **32 classic patterns** to choose from (psy roll, trance gate, Euclidean, squelch, hitech…), per-step
  random, smoothing, fold, swing.
- **The ORB**: load **four sounds into the corners** (factory sounds, **your own sounds** saved in Presets, or the
  current sound, captured), and a
  **point** mixes them. The point can circle on its own on an **orbit** (circle, figure eight, star, spiral,
  Lorenz, Rössler…), with a **sub-orbit in the opposite direction** and an **orb 3**; three **physics** modes
  (rigid, elastic, gravity) and **6 routes** that send the ORB straight to the sound.
- 16-slot modulation **matrix**, **arpeggiator** and 4 macros.
- **Effects**: distortion (tube, clipping, bitcrush, fold), **flanger**, **phaser** with 4 to 12 stages, **echo**
  (simple or ping-pong, tape-style glide, and a **Comb** mode that follows the played note: tuned bell and metal
  sounds), **reverb** with **freeze**, **stereo** (width and Haas offset), and a choice of echo / reverb order.
  These effects are also destinations for the lanes and the ORB.
- **44 factory sounds**: Drones, Pads, Textures, Glitch, Metal, Effects, Sequences, Plucks, Arpeggios and 3 basses.

<figure><img src="img/v130/en/pc-croc-orb.jpg" alt="Frost Fang, ORB page: the pad with four colored corners, the orbiting point, the sub-orbit and orb 3, the four corner sounds"><figcaption>ORB page: the point mixes the four corner sounds</figcaption></figure>

<figure><img src="img/v130/en/pc-croc-seq.jpg" alt="Frost Fang, SEQ page: a 32-step lane, each step plays an LFO, and the settings of the chosen LFO"><figcaption>SEQ page: each step of the lane plays one of the 8 LFOs</figcaption></figure>

<figure><img src="img/v130/en/pc-croc-fx.jpg" alt="Frost Fang, Effects page: distortion, flanger, phaser, echo with comb mode, reverb with freeze, stereo"><figcaption>Effects page: comb that follows the note, phaser, reverb freeze</figcaption></figure>

### 20. Mycelium: the instrument that grows (1.4)

**Mycelium** (**Pads** family) is an instrument invented for GOLEM: not subtractive, not FM, not wavetable. The
sound is born from a **spark** that travels through **three nested chambers** — delays inside delays: chamber 1
sits in the loop of chamber 2, which sits in the loop of chamber 3. A chamber can **sing the played note** (a few
microseconds), **resonate**, or make an **echo** of several seconds, in time with the tempo. And the sound
**mutates on every pass** of the loop: it is never the same twice, while staying under control.

- **Home**: everything on one screen; the network diagram lights up on what you touch.
- **Sound**: **12 sparks** in four families — strikes (click, strike from felt to metal, pluck, drop, zap),
  continuous (breath, bow, grain), showers (crackle, burst in time, Euclidean or drawn on 16 steps), living (spores,
  a sample or the sound of the previous track). Two sparks A and B are mixed. Envelopes, voices and **tuning**.
- **Chambers**: time, feedback, reverb and left / right offset inside the loop, transposition, saturation, long
  phaser, filter, **Stretch** and **Freeze**; **FM between the chambers** (three links, off by default, with
  safeguards); **generations**: on every pass through the loop the sound is transposed, filtered, shortened,
  reversed, saturated or modulated following a **growth law** — **Fern** (grows in a spiral, like living
  things), **Lichen** (never comes back to the same place), **Roots** (mutates while staying in tune), **Storm**
  (from calm to tempest), **Path** (step by step, steady); **memory** (every note leaves a trace the next ones pass through) and
  **entanglement** (in a chord, the notes exchange energy).
- **Network** (Mycelium 2): a **living network**, an echo fed by every note that can **flow back into their
  strings**. Free or tempo-synced time, offset right line, cross-feed, colour, **bite**, transposition and drift;
  **Life** up to 130 %: the network sustains itself without running away and **breathes** over two bars.
  **Auto-rhythm** in time (Euclidean, 16 drawn steps or random, frozen by the seed): it cuts the feedback, the
  return, the input or the whole sound; on the same steps, **stutter freeze**, **stutter** and **glitch** (reverse,
  double or half speed, crushed playback): the sound transforms itself.
- **Gestures**: **16 gestures**, one per Q-Link on the Force — Matter, Tension, Distance, Chaos, Breathing, Stretch,
  Liquid, Electric, Organic, Squelch, Zap, Swirl, Crystal, Rumble, Glitch, Cowbell. Each gesture moves **several
  settings at once** through four links (together, conservation, threshold, cycle), shown and editable on the page.
- **ORB**: like Frost Fang's, with a **gesture in each corner**; orbits, sub-orbit, orb 3 and rigid, elastic or
  gravity physics.
- **Output**: distortion (tube, clipping, fold, grain, fuzz, granular) before, between or after **two filters**
  (series, parallel, stereo or morph), long phaser, a **real reverb** (space, decay, tempo-synced pre-delay,
  brightness, freeze, **ducking** under the sound), **Bite** (attacks stand out) and **Density** (the body of the
  sound rises, note tails hold).
- **Motion**, **Matrix and arpeggio**: LFO lanes, 16 routings (the ORB, each chamber's energy and the current
  generation are sources), 16-step arpeggio — everything GOLEM's synths share.
- **Filter envelope on all three chambers** (1.4): the **Chamber 1, 2, 3** knobs of the Filter envelope open and
  close each chamber's cutoff with the note — a sound that bites on the attack and softens in the echoes. The three
  amounts are also **targets** for the gestures, the ORB and the routings.
- **On the Force** (1.4): chambers **2 and 3 are shared** by all notes (a single chamber 2 and a single chamber 3
  for the whole chord, chamber 1 stays per note): with all three chambers, the plugin costs about as much as with
  one. A chamber that is off is no longer computed. When chamber 2 or 3 sings the note (very short time), it goes
  back to one per note.
- **Tuning**: 16 tunings — 12-tone equal, just, Pythagorean, meantone, Werckmeister III, quarter tones, 19, 22, 31,
  7 and 5 equal, **slendro** and **pelog** (gamelan), maqam Rast, harmonic series, 13 steps of the twelfth — with
  the tonic and the reference pitch (415 to 466 Hz).
- **88 factory sounds**: Acid, Basses, Leads, Pads, Plucks, Keys, Effects, Atmospheres, Glitch, Metal, Sequences,
  Percussion, Organic and **Gamelan** (1.4): Bronze saron, Beating gender (two slightly detuned chambers that beat,
  like the paired instruments of a gamelan), Root bonang, Gong ageng, Misty kempul and Balinese gamelan, tuned to
  slendro or pelog.

<figure><img src="img/v140/en/pc-myc.jpg" alt="Mycelium, Home page: the network diagram, sparks, chambers, gestures and output on one screen"><figcaption>Mycelium: everything on the home screen</figcaption></figure>

<figure><img src="img/v140/en/pc-myc-reseau.jpg" alt="Mycelium, Network page: the living network, its life, the auto-rhythm and its 16 steps, stutter freeze, stutter and glitch"><figcaption>Network page: the echo fed by every note, and its auto-rhythm</figcaption></figure>

### 21. The Orbitorium: orbits that play (1.4)

The **Orbitorium** is on **every synth** and **every drum machine** in GOLEM (the **Orbitorium** page of the
panel). **Orbits** turn around a **centre**; each one plays at its own speed, and their meeting makes the music:
polyrhythms, melodies that never repeat, phrases that evolve. The orbits play during playback, together with the
step sequencer and the keyboard.

**Synths: the Circle** (default mode). A note holds relative to another one: in the middle the **root** (with its
orbit rhythm: cycle, hits, start, grid, accents, phrase end), around it **one ring per interval** — 2nd, 3rd, 4th,
5th, 6th, 7th, octave (further out = higher). Each note has its **life line**: 8 cells (one per bar, per 2 bars or per
half bar) set to **·** (it rests), **A** (it plays its figure) or **B** (its variant); you touch them like sequencer
steps, the current cell lights up. A ring **answers** its mother (the root, or a lower ring to chain 3 → 5 → 8): all
its hits, the first, the last, every other or the strong beats; it is **placed** in note values (with, a 64th, 32nd,
triplet, 16th or 8th after, on the offbeat, a 32nd or a 16th before) and plays its **figure** (the note,
repeated ×3 (3-3-3), ×4, repeated stab (1-1), calls 1-1-3, 1-1-4, 1-1-5, 1-1-8, 1-1-1-2… 1-1-1-8, rise 3-4-5, arpeggio 3-5-8, fall, neighbour, trill, octave bounce, appoggiatura, doubled… **94 figures**:
scales, arpeggios every way, turn, mordent, suspensions, pedals, spiral, steps, thirds, leaps, question / answer,
cascade, rocket, acid, psy, goa, hoover…) in its **value** (8th… 64th), with **glide** (notes overlap: the pitch slides on a monophonic synth) and **accent**. **Variant B**: figure A transformed
(higher or lower landing, octave up or down, inverted, backwards, as a triplet, doubled, glided, accented, slower,
faster, last note an octave up, a third higher or lower, first note +1) or **any other figure** (A B A B = rise /
fall), with its own **value B**. **Chain**: figure A changes by itself (up to 4 figures, each for 1, 2, 3, 4 or 8
cells); each step can have its own answer and its own **value A** (the 1st in eighths, the 2nd in sixteenths…). A figure runs up to the mother's next hit that the note answers. **Motif return**: the first note rises
to the third every other cell, the last one hangs on the fifth then resolves; you choose how each one changes: an interval above or below (2nd…
octave) or a figure (the note becomes a rise, a cascade, an octave bounce…). One harmony for everything (scale,
progression, chord voicing, circle of fifths); chords and keys can change in an **irregular rhythm** (2 + 1 + 1 bars,
1 + 1 + ½ + ½, 1½ + 1½ + 1, 3 + 1…; keys also every bar, every half bar, or speeding up 2 + 1 + ½ + ½). Safeguards: at most 4 notes on the same step, a figure stops before its
mother's next hit (a line may be all B cells). Life models (Rare, Answer, Lively, Question / answer, Phrase end,
Always, Silent), **circle presets** sorted by role (bass, lead, pluck / stab, arpeggio, pad): 303 acid, psytrance, goa,
trance, hardcore, techno, hardtek / tribe (a preset sets everything: scale, tonic, octave, chords, swing, notes), guided random (New, Vary), "Print" into the pattern.

Each line (1.5) also has its **note**: its ring's own by default, or any other note of the scale, shifted by -2 to +3
octaves (the Octave line can play the fifth an octave up, or two octaves up for acid). And its **rhythm**: it answers
its mother, or follows its **own rhythm** (length, hits, grid, start, like the root: two or three times faster,
polyrhythm), always on the root's current note. **Copy / Paste** clones a line onto another (which keeps its note:
change it afterwards for a variation on the third, the fifth…); **Store** keeps a line under a name to recall it
elsewhere.

- **Synths**: the centre and **7 orbits**, each one plays a **note of the scale** (a degree) around the tonic.
  **Drum machines**: the centre and **15 orbits**, each one plays a **sound of the kit**.
- **Each orbit**: cycle (from ¼ beat to 16 bars, or free in seconds), **hits** spread over the turn, **start**,
  **grid** (free, eighths, sixteenths, thirty-seconds, triplets), velocity, probability, length, direction,
  **accents** (first hit, downbeats, offbeats, shaker, goa, gallop, ghost notes…), end-of-phrase **variation**, mute,
  solo, lock. Synths: melodic **pattern** (a fixed note or 33 patterns: rises, arpeggios, pedals, cascades,
  spirals…), range, step (second to fifth), shift (canon between orbits), **follows chord**. Drum machines:
  **rhythm motif** (rolls, flam, gallop, drag, triplet, stutter…) and, for **the whole kit**, the **ensemble
  variation** on the last bar of each phrase and the **downbeat** (accent, crash). **39 ensemble variations**:
    - **breaks**: the groove stops near the end and a roll fills the gap (snare in thirty-seconds, accelerating roll,
      triplets, snare and toms, kick roll);
    - **rolls** over the groove: two beats, accelerating over the bar (eighths → triplets → sixteenths →
      thirty-seconds), triplets, a whole bar, **snare build-up** over the phrase or over the last 2 bars (quarters →
      eighths → sixteenths → thirty-seconds, in crescendo), 3-against-4 fill;
    - **toms**: going down, going up, triplets, snare then toms; **kick**: roll on the last beat or over the bar;
    - **transformed groove**: stutter (beat 1 repeated, or shorter and shorter), half-time, reversed, offbeats only,
      no kick, kick only, hats only, chopped, crescendo, ratchets, shuffle, breath;
    - and the simplest ones: fill of the second half, denser, silence, **gap** on the last beat or the last two,
      final roll.

    The fills play the kit's sounds: the chosen snare ("Roll sound"), the toms and the kick found automatically. Each
    style preset has its own variation (accelerating roll in trance, kick dropping out in psy, stutter in hard techno,
    toms in breakbeat and tribe, kick rolls in hardcore…).
- **Harmony**: **33 scales** — major, minors, modes, pentatonics, blues, whole-tone, chromatic, and **18 world
  scales** (1.4): **slendro** and **pelog** (gamelan), kumoi, iwato, yo, ryūkyū, double harmonic (raga Bhairav),
  raga Todi, Hungarian minor, Persian, Neapolitan minor, melodic minor, Locrian, enigmatic, diminished, bebop
  dominant, Prometheus. **25 chord progressions** (trance, psytrance, Andalusian, goa…), **evolution** (an orbit
  changes a little every 4 to 32 bars, always the same for a given seed).
- **Seed**: the Orbitorium's random number. It picks the hits that drop out when an orbit is below 100 %
  probability, the "frozen / living random" accents, the orbits' evolution, the random patterns and the
  "neighbouring keys" key changes. The same seed always plays the same; another seed, another version.
- **Circle of fifths**: the wheel (majors outside, relative minors inside); touching a box changes the key, the
  orbits follow. Automatic change every 2 to 32 bars (fifths, relative, parallel, dominant, I-IV-V-I turn,
  neighbouring keys…); **key order** (1.4): up to **5 boxes** filled by hand, played in order — the progressions keep
  playing inside each key.
- **On a tuned Mycelium** in slendro, pelog, 19-equal… (1.4): each orbit note is a **degree of the tuning** (a
  real gamelan); the Orbitorium octave is one period and the chosen scale no longer counts (the orbits show
  "d3 o4": degree 3, octave 4).
- **Composition** (synths, 1.4): write like a musician, for all orbits.
    - **Chord voicing**: root position, 1st or 2nd inversion, **voice leading** (each chord takes the inversion
      closest to the previous one: the melody moves little), rotating inversion, **open chord** (pads, pianos);
      **Sevenths** (m7, maj7); **Inversion bass**: the centre plays the bottom note of the chord (Am/C: C). The
      current chord is shown with its name, its inversion and a small keyboard, and the progression scrolls during
      playback.
    - **Play** mode of each orbit: a note, the **block chord** or a **short chord** (stab); **Follows chord**: no (pedal),
      transpose, or **magnet** (the note is pulled to the nearest chord note, on strong beats or on every note).
    - **Ornaments**, at the chosen probability: passing note, appoggiatura, neighbour note, held note, echo, random
      (marked in white on the orbit); **Anticipation**: a hit that falls on a beat arrives a sixteenth early, as in
      trance or house (marked in yellow).
    - **Phrase form** over 4 bars: call / response (the 2nd bar ends on the fifth, the 4th on the root), descending,
      ascending or thirds sequence, A A A′ A; **Borrowed chords**: now and then a chord changes colour (Picardy
      third, major IV and V in minor; ♭VI and ♭VII in major).
    - **Accents you can hear**: **accent strength** widens the gap between weak notes and accents, on velocity,
      length or both — length can be heard even on a synth that ignores velocity. Older projects keep their sound
      (strength at 0 %).
    - **11 more variations** (20 in all), grouped into Melody, Chords, Rhythm and Ornaments: inverted chord, rising
      inversions, anticipations, slow-down, ending triplets, legato, one-step shift, echo, appoggiaturas, neighbour
      notes.
    - **My orbits**, **orbit types** and **Init** keep or reset the composition too; orbits (or a sound with its
      orbits) saved before 1.4 keep their playing (accent strength at 0 %).
- **On MPC / Force**: the **ORBI** key gives the same settings; **Init** at the top of the preset menu; chord
  voicing and accent strength sit with the harmony, play mode, ornament and anticipation with the chosen orbit,
  and a **Composition** screen is added when there is room. The **phrase end** (period, gesture, end pattern, plays)
  is on the 3rd screen of synths and the 1st screen of drum machines; My pattern A / B are written in GOLEM (the
  machine plays them).
- **Orbit notes**: an orbit's **Note** is a **rank in the scale** (0 = the tonic, 1 = the 2nd note… 7 = the
  octave, with « Scale notes only »). The orbits are laid out **in scale order**: centre = 1st note, orbit 1 = 2nd…
  orbit 7 = the octave (in C major: C, D, E, F, G, A, B, C; in A minor: A, B, C…). Change the scale or the tonic:
  the orbits give the notes of the new scale, and inversions, magnet and variations act on top. The Orbitorium
  starts in **C major**, with the centre, the third, the fifth and the octave playing. A note changed by hand keeps
  its rank.
- **Phrase end** (on every orbit, synths and drum machines): **every** 1, 2, 4, 8, 16 or 32 bars (counted from the
  start of the song), an **end gesture** and an **end pattern**.
    - Gestures on the last hit of the bar: **push** (the hit doubled a sixteenth later: « ta-tak »), triplet,
      thirty-seconds, pickup hit (ghost), shifted by a sixteenth, final accent, **gap** (the hit dropped: the
      silence before the 1). On the end of the bar: last beat cut, **roll** in sixteenths, in triplets or
      **accelerating** (eighths then sixteenths), in crescendo.
    - Synths, also: **run up** or **run down** in sixteenths landing on the next chord, **approach** (the note just
      below the next chord, the sixteenth before the 1), octave, end on the tonic (response) or on the fifth (call),
      block chord, note held to the 1.
    - **End pattern**: a rhythmic pattern (gallop, ratchet ×2 or ×3, flam, echo, triplet, stutter, drag, ghost before,
      doubled hits) played **only on the last bar** of the phrase: a steady rhythm, then suddenly a gallop at the end.
    - **Plays**: always, or every other bar, bars 1-2 or 3-4 of each group of 4, the 4th only, 1-4 or 5-8 of 8, the
      8th only. Two orbits set to 1-2 and 3-4 answer each other (call / response).
- **Melodic patterns**: 48, including 12 short **hooks** (repeated note + fifth or octave, 1-1-5-4, 5-4-3-1, 1-3-2-1,
  1-2-3-5, sway, a question ending on the 2nd, psy, techno, song, fifths) and **My pattern A / B**: your own sequence
  of 1 to 16 notes (ranks in the scale, with rests), written note by note under the orbit's settings, played by every
  orbit that picks it (it follows the chords and the phrase ends).
- **The screen** is laid out in the order you compose: presets and guided random, scale and chords, then the chosen
  orbit (the orbit list first, its **rhythm**, its **notes**, its **phrase end**, its ornaments); phrase form,
  borrowed chords, accent strength, evolution and random range fold under « More ».
- **Style presets** (the instrument's sound does not change): 31 for synths, **one role each** (bass, arpeggio,
  pluck, lead, chords or pad): trance (offbeat bass, rolling bass, 1-3-5-8 arpeggio, 3-3-2 pluck, call / response
  lead, call / response on two orbits, gated chords, pad, anthem), psytrance (K-b-b-b bass, rising pedal lead, goa arpeggio, dotted-eighth lead, 7-of-16 hook),
  techno (3-against-4 sequence, my pattern to rewrite, 1-5-8 arpeggio, dub stab, rolled bass, acid 303), house (piano chords, bass), drum
  & bass (reese, liquid pad and arpeggio), dubstep (sub, wobble), hardcore (offbeat lead, eighth-note melody),
  free party (hardtek bass, acid tribe). Each follows a simple progression of its style, with its phrase end (approach, run-up, roll, gap…); its
  notes were checked bar by bar. 58 for drum machines, 16 of them with a phrase end on one sound (clap push, snare
  roll, kick gap…) (trance, psytrance, techno, breakbeat, big beat, electro, drum & bass, dubstep,
  hardcore, free party, build-ups and breaks). **Guided random** in the style (New: on a synth, a preset of the
  style with one touch-up; Vary; the random buttons); the **Random affects** row picks the orbits (C, 1, 2…)
  and the families of settings (notes or sounds, rhythm, pattern, phrase end, accents, scale / chords or the whole
  kit) that random may change: the rest keeps the same base; the general undo (↶, Ctrl+Z) undoes a random draw,
  **Copy / Paste** an orbit (also to another instrument), and **Print**:
  1 to 32 bars of the Orbitorium copied into the track's pattern; **Whole phrase** (default) takes the whole length
  set (phrase ends, breaks, variations, long cycles, up to 32 bars). Printing picks the pattern grid that fits:
  16ths, 16th triplets, 32nds, or the fine grid that mixes 16ths and triplets (within 512 steps); a roll tighter than
  the grid is written as step repeats.
- **M and S on the orbit list**: each row (the centre and orbits 1 to 15) has its **M** (mute) and **S** (solo,
  several at once), to play live without scrolling down the page; recalling a preset resets them. The **Lock**
  stays at the bottom of the selected orbit. On a drum machine, the **Direction** setting is no longer shown (it
  changes nothing on drum hits).
- **Arpeggio**: when the track's arpeggio is on, the orbits play through the arpeggio.
- **Init**: all orbits silent, the centre plays one hit per beat (the tonic, or the kick); no grid, motif,
  variation or accent. On a synth, the orbits are laid out in scale order and chords are open; the song's scale,
  tonic and octave stay. A clean starting point (« Cancel » goes back).
- **My orbits**: **Save**, next to the preset menu, stores all the Orbitorium settings under a name (not the
  sound). They come back **at the top of the menu**, on **any synth** (or any drum machine: on another kit, each
  orbit takes the sound with the same name, otherwise the same role). **×** moves the chosen preset to the bin.
- **Orbit types**: **Store**, next to Copy / Paste, stores the settings of the chosen orbit under a name
  (« Rolling bass », « Goa hi-hat »…); the **Orbit types** menu recalls them on any orbit. The receiving orbit
  keeps its note (or sound), mute, solo and lock.
- **A sound with its orbits**: when the Orbitorium is running, **Save this sound** (Presets) also saves its
  orbits — the sound is marked « with orbits » in the list and brings them back when chosen. A sound without
  orbits (factory sounds, older ones) **leaves the track's orbits in place**: you change the sound without losing
  what you wrote.

<figure><img src="img/v140/en/pc-orbi.jpg" alt="The Orbitorium on a synth: the orbit system, the style presets, guided random, the scale and chords"><figcaption>The Orbitorium on a synth: the orbits, the presets, then the scale and chords (Call / response on two orbits preset)</figcaption></figure>

<figure><img src="img/v140/en/pc-orbi-compo.jpg" alt="Scale and chords: scale, tonic, progression, chord length, chord voicing with voice leading, sevenths, inversion bass, the current chord on a small keyboard and the progression"><figcaption>Scale and chords: chord voicing, the current chord and the progression (Piano chords preset)</figcaption></figure>

<figure><img src="img/v140/en/pc-orbi-fin.jpg" alt="The phrase end of the chosen orbit: every 4 bars, Hold end gesture, end pattern, Plays bars 3-4 of 4, phrase and variation, then the ornaments"><figcaption>The phrase end of the chosen orbit: the response plays bars 3-4 of 4 and holds its last note every 4 bars</figcaption></figure>

<figure><img src="img/v140/en/pc-orbi-batterie.jpg" alt="The Orbitorium on a drum machine: 16 orbits, the ensemble variation, the downbeat, the style presets"><figcaption>On a drum machine: each orbit plays a sound of the kit</figcaption></figure>

### 22. Pianos and guitars: four modelled instruments (1.5)

Four instruments played from the keyboard or the sequencer, built by **physical modelling** (no samples): the string,
the hammer, the pickup and the body are computed in real time.

- **Concert piano** (**Keys** family): stiff strings (1 to 3 per note, slightly detuned against each other), a felt
  hammer whose hardness follows how hard you play, soundboard, dampers. Settings: **Felts**, **Lid** (open: more
  treble), **Soundboard**, **Unison**, **String stiffness**, **Stretch tuning**, **Resonance**, **Dampers**,
  **Action** (noises), **Felt mute**.
- **Electric piano** (**Keys** family): struck tines and tone bars read by a magnetic pickup, or reeds and an
  electrostatic pickup (**Model**). **Metal** (the tine's ring), **Tone bar**, **Click** (the little click of the
  attack), **Pickup distance** (close: more growl), **FM colour**, **Air**, **Preamp**, tremolo and chorus.
- **Acoustic guitar** (**Guitars** family): **nylon or steel (folk) strings** on the same instrument, plucked with
  **flesh**, **nail** or **pick**, **Pluck position**, **Body** and **Body size**, **Palm mute**.
- **Electric guitar** (**Guitars** family): **neck**, **both** or **bridge** pickups, **single** or **humbucker**,
  **Tone**; **clean**, **crunch** or **high-gain** amp (gain, bass, mid, treble), chorus. Each string is distorted on
  its own: chords stay clear, and the distortion dies away with the note.

What both guitars share:

- **Chords like a guitarist**: a chord played on the keyboard is replayed as on a guitar — one note per string, open
  or barre shape, the lowest note you play stays in the bass (inversions). A new note on a string mutes the previous
  one. "As played" keeps the chord exactly as you play it.
- **Strum**: the hand crosses the strings (the setting is the time across the chord), **down**, **up** or
  **alternate**; spacing and force slightly uneven, like a real hand.
- **Playing style**: **Block chords** (each chord strummed once), or the held chord played in rhythm, in time:
  **fingerpicked arpeggio**, **alternating-thumb picking**, **bass + chord**, **rhythm strumming**; **Value**:
  eighths, sixteenths or triplets.
- **Mono legato** play (hammer-ons), bends and vibrato with the pitch bend.
- A built-in **4-band equaliser** (bass, low-mid, high-mid, treble) on top of the other settings.

The acoustic guitar has its **pickup**: a mic in front of the soundhole, a piezo under the bridge (the string with little
of the body, a nasal midrange) or both, **mic distance** (close: more bass and body; far: more room) and the **room**
around the guitar. The faces show the instrument in relief, with an output VU meter.

### 23. Acid Crunch: the deeply tweakable acid bass (1.5)

A second acid bass (**Basses** family), richer than the Acid Lover, built for acid trance and psytrance, with a blue
face. One monophonic voice computed at twice the sample rate (oscillator, filter, distortion).

- **Oscillator**: continuous shape from saw to square, **faithful square** (fixed width, sagging top), **width** and
  **LFO to width**, **sub-oscillator** one octave down, octave, tuning.
- **Diode filter**: cutoff, resonance, modulation, decay, **extended or original range**, **high-pass**, **key
  tracking**, **filter drive**.
- **Accent**: attack, **accented-note decay**, **minimum decay**, filter accent and **volume accent** (coupled or
  separate), **accent shape** spiky or smooth (close accents add up), linked or not to the resonance, threshold.
- **Slide** with constant time or constant speed; **vibrato** made of two alternating notes, smoothed like a slide (on
  held notes, or on all with "Force vibrato").
- **Amp**: decay, smoothing, VCA **clicks**, hiss. **Calibration** (under the hood): base cutoff, input high-pass,
  accent gains, accent time, volts per octave, square width.
- **Distortion**: 6 models (grit pedal, overdrive, fuzz, tube, muffler, reduction), compression before or after,
  drive, colour, tone, high-pass, output. Tempo-synced **echo** (time, feedback, width).
- **Live play**: force accent, slide or vibrato on every note.
- 32 presets: acid trance, psytrance, goa, acid techno, free party, acid house, basses, effects.

### 24. Both acid basses rebuilt (Dec 5, 2026)

The **Acid Lover** and the **Acid Crunch** now share one engine, rebuilt from measurements of the original sequencer
bass: original saw and square, diode filter computed four times faster, decay-only envelope, accent that builds up when
accented notes follow each other, the small VCA click, 60 ms slide. The attack is sharp and the filter "talks" like the
machine. Existing projects open with their settings, but with this new sound.

- **Acid Lover** ("transistor" acid bass): the machine row (waveform, **blend** of the other waveform, tuning, cutoff,
  resonance, modulation, decay, accent, volume) plus extra tweaks: **original square** or free pulse with **width** and
  **LFO**, **high-pass**, **minimum decay** (accented notes), key tracking, **VCA smoothing** (fully left: the
  machine's click), drive, slide, amp decay, accent threshold. **Pulse and pedal** page: a pedal-style **distortion**
  (high-pass, drive, tone, output). **Echo and reverb** page: a tempo-synced stereo **echo** (time, right offset,
  feedback, width, tone) and a **reverb** (space, time, pre-delay, brightness, low cut, high cut, mix). 29 new sounds by
  style (acid, acid house, acid techno, acid trance, psytrance, free party, basses, effects), on top of the bank.
- **Acid Crunch**: same controls as before; the sound now goes through the new engine (calibration directly sets the
  input high-pass, accent gain and time, volts per octave and square width).

### 25. Fièvre Rouge: the virtual poly with saturation between its filters (1.7)

A polyphonic synth (**Polys** family) with a red panel, built on the principle of the big virtual-analog synths of
the late 1990s: two very flexible oscillators, two filters that can be wired four ways, and saturation placed between
the two filters. Everything is computed by GOLEM: the 64 spectral waves are recreated by additive synthesis, and no
machine data is reused.

- **Oscillators**: **Shape** sweeps seamlessly from the **spectral waves** (left, 64 waves to choose from) to the
  **saw** (centre) and on to the **pulse** (right, with its **width**). Oscillator 2: detune, semitones,
  **sync to oscillator 1**, **FM** (four sources: positive triangle, triangle, oscillator 1's wave, noise).
  **Sub-oscillator** (square or triangle), **noise** with its colour.
- **Unison**: off, twin or 4 voices per note, with detune and stereo spread; up to 24 voices in total.
- **Filters**: two 2-pole filters (low-pass, high-pass, band-pass, notch). Four routings: **SER 4** (one after the
  other), **SER 6** (filter 1 becomes a 4-pole), **PAR 4** (in parallel, with a balance) and **SPLIT** (oscillator 1
  into filter 1, oscillator 2 into filter 2, left and right). Cutoff 2 as an offset, resonances, envelopes with
  polarity, key tracking.
- **Saturation** between filter 1 and filter 2: 7 curves (off, light, soft, medium, hard, digital, shaper). Above
  50 %, **volume** drives the saturation.
- **ADSTR envelopes**: a **Time** control makes the sustain slowly fall or rise while the note is held.
- **Three LFOs** (per voice or shared), tempo-syncable: pitches, widths, resonances, shapes, cutoffs, pan; the third
  to a destination of your choice. **Velocity** to shapes, FM and filter envelopes.
- **Effects**: **chorus** (negative feedback: a softer flanger) and tempo-synced ping-pong **delay**.
- **Arpeggiator** and melodic Orbitorium, like the other synths.
- 93 presets: trance and psy leads, hoovers, basses, acid, pads, strings, brass, keys, plucks, arpeggios, effects.

<figure><img src="img/v170/en/pc-fievre.jpg" alt="Fièvre Rouge: red panel, two continuous-shape oscillators, mixer, two filters and saturation"><figcaption>Fièvre Rouge: oscillators, mixer, filters and saturation ("Feverish lead" sound)</figcaption></figure>

### 26. Titane Noir: hyper-saw, wavetables and formants (1.7)

A pad synth (**Pads** family) with an anthracite panel, built on the principle of the next generation of these
virtual synths: more sources, oscillators that change their nature, and a ladder filter. The tables are Fièvre
Rouge's 64 waves, computed by GOLEM.

- **Oscillator 1 with four modes**: **Classic** (Fièvre Rouge's continuous shape), **Hyper-saw** (up to 9 detuned
  saws in one oscillator, with **spread** and **side saw** level), **Table** (a continuous sweep through the waves,
  crossfading neighbours) and **Formants** (the wave replayed 1 to 8 times faster under a window: a timbre bump
  that moves without changing the note).
- **Oscillator 2** (classic or table) with sync and FM from oscillator 1, **oscillator 3**, **ring modulator**
  (osc. 1 × osc. 2), sub-oscillator, noise.
- **Filters**: Fièvre Rouge's four routings; filter 1 also has a 24 or 12 dB **ladder** mode that self-oscillates at
  the top of the resonance.
- **Saturation** between the filters: Fièvre Rouge's seven curves, plus **rectifier**, **bit reduction** and
  **downsampling** (volume above 50 % sets the amount).
- **Modulation**: the filter envelope and LFO 1 move the **table position** and the **formant**; LFO 3 to pitches,
  tables, formant, saw spread, volume or cutoff 2.
- **Effects**: chorus, tempo-synced ping-pong delay, **reverb**. Arpeggiator and melodic Orbitorium.
- 99 presets: pads (hyper-saw, moving tables, talking formants), basses (ladder, reese, sub), acid, leads, plucks,
  keys and bells, strings, brass, arpeggios, effects (sweeps, bits, ring).

<figure><img src="img/v170/en/pc-titane.jpg" alt="Titane Noir: anthracite panel, oscillator 1 in hyper-saw mode, oscillators 2 and 3, mixer"><figcaption>Titane Noir: oscillator 1 in hyper-saw mode ("Titanium hyper-pad" sound)</figcaption></figure>

### 27. The slice Orbitorium: samplers play in time (1.8)

On **Cutsample** and **Poussière de Vinyle**, the **Orbitorium** page lets the orbits play the sample's slices.
**Pieuvre 8** also has the Orbitorium: each orbit fires an inner track (T1 to T8).

- **To start**: **Classic: all 16 in order**. The 16 slices become equal again with no effect, the sample is fitted to
  one bar (**Loop to tempo**), the centre orbit plays 16 hits in order and the other orbits are muted (nothing is
  erased; ↶ undoes). You hear the loop as it is, in time.
- **The order** ("Slice played", for each orbit): **Fixed** (always the same one), **Sequence** (1, 2, 3… 16),
  **Frozen random** (random, the same every loop) or **Shuffled order** (all 16, once each). The **Seed** changes the
  draw.
- **Each slice's card** (tap a star on the ring): the zone's own settings, the same as in the Sample tab (tune, start,
  end, level, pan, reversed, mode, fades, effect, sends A and B). With the Orbitorium on, playing settings are added:
  **note length**, speed (×0.5 to ×2, brake), direction on each hit, repeats, chance, random pitch and start, track
  effects, choke group and lock. **Reset slice** restores a single card.
- **Note length**: **Auto** (one shot plays to the end of the slice; gate or loop until the next hit), until the next
  hit, half the gap, or a value from 1/32 to 1 bar. The end follows the zone's fade-out. On the Pieuvre, each track
  has its own length (heard with "While pressed").
- **Play**: **Independent** (several slices together, for a musical sample; slices in the same **group** cut each
  other, like open and closed hi-hats) or **One at a time** (rhythmic sample), with the **Priority**: last played,
  first played, lowest, highest.
- **New roll** re-rolls, on unlocked cards, only what is lit in the **"The roll changes"** row: pitch, speed,
  direction, repeats, chance, random start, length, mode, effects, order. By default, not chance, length, mode or
  effects (1.8.1).
- **For all 16 slices**: the **mode** (one shot, gate, loop) and the **note length** are set for all of them at once;
  "(mixed)" shows when they differ (1.8.1).
- On the ring, **the playing star lights up**; warm colour = higher, cool = lower; rings around = repeats; faint star =
  low chance to play; ↺ = reversed.
- **Orbitorium off**, zones play their sample settings as they are.
- **Safeguard**: a slice is never empty (start after end: swapped back; at least 30 ms).

<figure><img src="img/v180/en/pc-cartes.jpg" alt="Cutsample, Orbitorium page: Classic and New roll buttons, ring of 16 slices, card of slice 6"><figcaption>Slice cards: the ring of 16 slices and the card of the chosen slice</figcaption></figure>

**Sequencer**: on these samplers, a long step shows (it fills the cells it covers) and stretches by dragging its right
edge. You hear it when the pad's **Mode** is **Gate** or **Loop**; in **One shot**, the slice always plays to the end (a
reminder appears).

<figure><img src="img/v180/en/pc-seq-duree.jpg" alt="Sequencer: step 1 of zone 3 stretched over eight cells"><figcaption>A step stretched over eight cells</figcaption></figure>

## MIDI controller

### Plugging in a controller: plug and play

- **USB**: plug in the keyboard or controller, it is recognised by itself, with nothing to set up — in
  the PC application as on an Android phone or tablet (with a USB-C "OTG" cable or hub). You can plug it
  in or unplug it while the Groovebox is running.
- **Bluetooth (Android)**: Settings › "**Pair a Bluetooth controller…**". The first time, Android asks
  for Bluetooth permission; then choose your wireless MIDI keyboard or controller from the list: it plays
  like a USB controller.
- **On Mac**, pair the device in the system's Bluetooth MIDI window (Audio MIDI Setup).
- **On PC**, a Bluetooth controller only works if Windows presents it as a MIDI port (bridge driver): USB is
  the simplest.
- **In a host application** (VST3): the host receives the controller and sends it to the Groovebox.
- Notes play the selected track (or the tracks set to a channel, Settings › MIDI); on a drum kit, notes 36
  to 51 play the 16 pads. On **Pieuvre 8** and the **FM Player**, the keyboard plays the chosen T **across all its
  octaves**, and each T can have **its own channel** (TRACKS screen, "T1 … T8"): an external keyboard or sequencer
  then plays several Ts at once. The mod wheel, pitch bend and sustain pedal follow the track being played.
- Phone with a single USB-C port: a USB-C hub with charging (PD) lets you plug in the keyboard, the USB
  audio output to the mixing desk and the charger at the same time.

### MIDI clock sync (1.6)

Settings › MIDI controller › **MIDI sync** — off by default: without it, nothing changes in the audio processing
or the latency.

- **External MIDI clock**: GOLEM follows a sequencer, drum machine or software sending MIDI clock: **tempo**,
  **Start**, **Stop**, **Continue** and **song position**. The indicator shows the received tempo. The tempo is
  smoothly corrected to stay locked, without jumps.
- **Smoothing** (1.7): **Fast**, **Normal** (default) or **Stable**. The smoother, the steadier the tempo with a
  jittery clock (USB from a microcontroller), and the longer a tempo change from the sequencer takes to follow
  (half a second, 1 to 2 s, 3 to 4 s).
- **Offset** (1.7): from -50 to +50 ms, to line GOLEM's sound up with the other machine's.
- The note on **step 1** plays right from Start (1.7).
- **Send clock**: GOLEM becomes the master: it sends its clock, Start, Stop and song position to the device chosen
  for MIDI tracks (or the plugin's MIDI output), so a sequencer, drum machine or FM-1 follows its tempo.
- Details (messages, delay, stopping without clock) are in § 9 of the **MIDI implementation**.

### Assigning the controller's controls

- Right-click (long press) on a setting › **Learn MIDI**, then touch the control on the controller. This
  also works for the **values at the bottom of the screens** and the global settings: tempo, swing,
  crossfader, scenes A and B, vector pad (X, Y, motion, size…) and macros.
- The **16 assignable knobs** can be learned too: map a row of knobs on the controller to knobs 1 to 16,
  then hand them whatever you want (Assign to…).
- Right-click on the buttons (M / S, rows, Photo, Recall, transport…): assign them to the controller.
- Settings › MIDI: notes channel, commands channel, a channel for each track.
- **Changing sounds over MIDI**: on a track set to a channel, bank select (CC 0 / CC 32) + program change
  call the sound number shown in front of each preset ("Init" = 1, your sounds after them); CC 102 to
  105 change the sound of the effect in inserts 1 to 4. Details are in the **MIDI implementation**
  document (MIDI-IMPLEMENTATION).
- In the Android app: Settings › "**Pair a Bluetooth controller…**" (wireless MIDI keyboard or
  controller); a USB keyboard is recognised by itself.

<figure><img src="img/menu-bouton.jpg" alt="Long press on a bottom value: exact value, modulation, Learn MIDI, assignable knob"><figcaption>Long press (right-click) on a bottom value: exact value, modulation, Learn MIDI, knob 1 to 16</figcaption></figure>

## Remote: the phone controls GOLEM (1.1)

A phone (or a tablet) running GOLEM becomes the **remote** of GOLEM on the PC, of an FM-1, or of another MIDI
device. Way in: the **Remote** button on the home screen, or Settings › MIDI controller › "Remote mode…";
**‹ GOLEM** goes back to GOLEM without restarting. The phone's sound is paused by default.

- **Connection**:
  - **USB cable** (the safest): connect the phone to the PC, choose "MIDI" in the USB notification, then turn on
    the phone's MIDI input in GOLEM on the PC;
  - **Wi-Fi** (no driver): phone and PC on the same network; on the PC, Settings › "**Accept a Wi-Fi remote**";
    on the phone, touch the PC's name. Local network only, one remote at a time;
  - **Bluetooth**: for a wireless MIDI device (Pair, then touch it).
- **Mix**: the 16 tracks (2 pages of 8), volume, M, S, groups, master; names, colours and levels come from the PC.
- **Knobs**: GOLEM's 16 assignable knobs (name and value sent back by the PC), crossfader, Fill, Break, Shift,
  play, stop, record.
- **Chaos**: the vector pad, with the motion shape chosen on the PC. Each corner drives 4 GOLEM knobs or 4 CCs;
  "Take the current sound", **Spring** (the orb returns to the centre).
- **FM-1** (or any MIDI device): keyboard and wheels, pads (CC held, CC on / off, note), 8 CC knobs, sound − / +,
  bank, channel, firmware profiles, sending a .syx file. For GOLEM on the PC, the sound changes the instrument or
  the effect of insert 1 to 4 of the track.
- **Learn**: with a device connected, the small "Learn" button next to a CC setting; touch it, turn the device's
  knob (or play the note), the number and channel are set.
- **Profiles**: save the setup (knobs, pads, Chaos pad, device tab) under a name ("Bass synth profile"…) and recall
  it with one touch.

<figure><img src="img/v110/tel-telecommande-connexion.jpg" alt="Remote: choosing the USB cable, Wi-Fi or Bluetooth link"><figcaption>Remote · Connection</figcaption></figure>

<figure><img src="img/v110/tel-telecommande-mixage.jpg" alt="Remote: mixing the tracks"><figcaption>Remote · Mix</figcaption></figure>

<figure><img src="img/v110/tel-telecommande-chaos.jpg" alt="Remote: Chaos pad"><figcaption>Remote · Chaos</figcaption></figure>

<figure><img src="img/v110/tel-telecommande-fm1.jpg" alt="Remote: FM-1 tab, keyboard, pads and CC knobs"><figcaption>Remote · FM-1</figcaption></figure>

## Where your files are

- Projects, samples, presets: Documents\Groovebox (folders can be changed in Settings).
- Audio recordings and arrangement exports: Documents\Groovebox\Enregistrements.
- Takes from a project's arrangement: the "&lt;project name&gt; - audio" folder next to the .gbx.
