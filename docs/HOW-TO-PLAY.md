# How to play CUdGEL

CUdGEL turns the M-VAVE FM-1 into an 8-track industrial drum machine. New here? Do the first five minutes, then come back for the rest when you need it. Not installed yet? Start with the [install guide](INSTALL.md).

This guide covers **v1.9.2**. The version is on the startup screen.

**Start here:** [First five minutes](#first-five-minutes) · [Controls](#the-controls) · [Make a beat](#make-a-beat) · [Save](#save-your-work) · [Tips](#tips)

**Go further:** [Shape the sounds](#shape-the-sounds-env) · [Effects](#effects-fx) · [Play live](#play-live) · [Patterns and songs](#patterns-and-songs) · [LFOs](#lfos-lfo) · [Mixer](#mixer-arp) · [Corrupt](#corrupt-scl) · [Home](#home-home) · [MIDI](#midi)

**Look it up:** [All the combos](#all-the-combos) · [Every setting](#every-setting)

## First five minutes

1. Switch on and wait for the grid, or press any key to skip the intro.
2. Press **PLAY**. A beat is already loaded.
3. Hold **HOME** and tap white key **1**, **2** or **3** to hear its other patterns. The change comes at the end of the bar. Press **SEQ** to get back to the grid.
4. Hold **black key 9**, **10** or **11** to wreck the beat. Let go and it comes back.
5. Tap **black key 1** to pick the kick, then turn **K1** to drive it harder.

Now make your own:

1. Hold **EDIT** and press **SAVE** twice. You get an empty project with a clean kit and a name of its own, open on the grid.
2. Press **PLAY**.
3. Tap white keys to place kicks. Try 1, 5, 9 and 13.
4. Tap **black key 2** for the snare and place it on 5 and 13.
5. To keep it, tap **SAVE** twice. It goes to your first empty slot.

## The controls

| Control | What it does |
|---|---|
| **PLAY** | Starts and stops |
| **White keys** | The 16 steps of the selected track. Some pages give them other jobs, written on the screen |
| **Black keys 1–8** | Pick a track: KICK, SNAR (snare), PIPE (struck pipe), HATC (closed hat), HATO (open hat), TOM, SLAB (struck sheet metal), STMP (stomp) |
| **Black keys 9–11** | Performance effects, while held |
| **K1–K4** | Change the four settings named on the screen |
| **MASTER** | Volume |
| **ALGORITHM** | Tempo (on every page except Files) |
| **SELECT** | Picks the track. Turns the pages under ENV and FX, and picks the slot in Files |
| **OCT− / OCT+** | Move between steps 1–16, 17–32, 33–48 and 49–64. Turn the pages under ENV and FX |
| **PRESETS** | Another way to move between those steps and turn those pages |
| **SEQ** | Takes you back to the grid from any page |

The other buttons each open a page when you **tap** them. Most also do something when you **hold** them and press a key; see [all the combos](#all-the-combos).

**The lights:** every button is lit, so you can find them in the dark, and the one in use goes dark. That is the page you are on, and **EDIT** while the keys play notes. **PLAY** and **REC** are the other way round: dark until you press them, lit while they are on. The white keys light for the steps that play, and a black key for the track you picked.

## Make a beat

<img src="screens/grid.png" width="240" alt="The grid: track 1 KICK, its 16 steps, and the four knob labels at the bottom">

The grid shows one track and 16 of its steps. Filled boxes play. K1 to K4 change the track's drive, distortion type, decay and tuning.

- **Turn a step on or off:** tap its white key.
- **Accent, a harder hit:** hold **LFO** and tap the step.
- **Ratchet, 2 to 4 fast hits in one step:** hold **ARP** and tap the step. Each tap adds a hit; after four it goes back to one.
- **Give a step its own note:** hold the step and turn **K4**. PIPE and SLAB are made for this.
- **Give a step its own sound:** hold the step and turn **K1**, **K2** or **K3**. This is called a lock, and it works on the sound pages too. A pattern holds up to 16. To remove a step's locks, hold **EDIT** and tap it.
- **Copy a step:** hold it and tap where the copies should go.
- **Change a track's length:** hold **SCL** and tap its last step. Each track can have its own length, from 1 to 64 steps. For steps past 16, press **OCT+** first.
- **Mute a track:** hold **EDIT** and tap its black key.
- **Solo a track:** hold **ARP** and tap its black key. Do it again to end the solo.
- **Clear a track:** hold **EDIT** and press **OCT−** twice.
- **Clear the whole pattern:** hold **EDIT** and press **SEQ** twice.

<img src="screens/lock.png" width="240" alt="A held step on the grid, with a card showing LOCK STEP 05, DRIVE 118">

A mark above a step is an accent, lines inside it are ratchets, and a notch is a note.

## Save your work

<img src="screens/files.png" width="240" alt="FILES: the project name at the top and the list of slots">

**Nothing saves by itself.** Save before you switch off.

Tap **SAVE** to open Files: the stock projects, **S1** to **S5**, then your 16 project slots.

- **K1** picks a slot. **K3** moves along the name and **K4** changes the letter.
- **White key 1** loads, **2** saves, **3** clears the slot and **4** starts a new project.
- If the screen asks, press the same key again to confirm.

**A fresh project, fast:** on any page, hold **EDIT** and press **SAVE** twice. The music stops, the grid is empty, and the project gets
a random name, like VOX LITANY or ASHEN PSALM. When you want to keep it, tap **SAVE** twice: it goes to your first empty slot. For
another name before you've played anything, make another new project. You can still change the letters with K3 and K4.

Loading or starting a project replaces the one you're working on. The project you last saved or loaded opens the next time you switch on.

| | Stock project | What it is | Speed | Patterns |
|---|---|---|---|---|
| S1 | **BLACK MOTOR** | Hard industrial | 147 BPM | 3 |
| S2 | **SLOW HAMMER** | Dark ambient, muted drums | 112 BPM | 3 |
| S3 | **TAR ENGINE** | Dark ambient, darker | 100 BPM | 3 |
| S4 | **COLD FURNACE** | Slow industrial | 92 BPM | 2 |
| S5 | **DEAD WEIGHT** | Slow industrial, heavier | 80 BPM | 2 |

S1 to S5 are always there to play with, and nothing can save over them. If you change one and press SAVE on it, Files moves to your first empty slot; press SAVE again to keep your version there.

## Shape the sounds (ENV)

<img src="screens/sound.png" width="240" alt="PIPE's METAL page: TUNE, RING, BEND, B.DEC"> <img src="screens/shell.png" width="240" alt="PIPE's SHELL page: SHAPE, SPREAD, DAMP, RES">

Tap **ENV** for the selected track's sound. Each track has nine pages of four settings, one for each knob. Tap **ENV** again for the next page. The small picture shows what the knobs are doing, and tapping the track's black key plays the sound.

Good pages to start with:

- **BODY:** tuning, length, and how far the pitch drops. Turn up P.AMT for a kick that drops harder.
- **DIRT:** how hard the sound is distorted, and which of six distortions it uses.
- **SEND:** how much goes to the chorus, delay and reverb. On the kick, DUCK and RUMBLE make it [massive](#a-massive-kick).
- **OUT:** level and left-right position.

[Every setting](#every-setting) lists the rest.

### Struck metal: PIPE and SLAB

These two tracks sound like a hammer hitting metal, and they play notes. They have three pages of their own:

- **METAL:** the pitch, and how long it rings.
- **SHELL:** what gets hit: PIPE, BAR, SHEET, GIRDER or BELL. PIPE is the most in tune.
- **HAMMER:** how it gets hit.

### TEETH

TEETH is a sound for STMP that plays its own rhythm. One hit chatters for about three seconds, never twice the same.

1. Tap **black key 8** to pick STMP.
2. Tap **ENV** until you reach **NOISE**.
3. Turn **K2** all the way up, until it says TEETH.
4. Tap **black key 8** to hear it, or place a single step on the grid.

Turn K2 back down and STMP's own sound returns. Save first if you've changed that sound: it's only kept until you load a project or switch off.

### A massive kick

The kick is an 808: a deep sine with a short drop in pitch and a long tail. It starts clean. New projects and the stock projects have it.

- **DECAY** (**BODY** page) sets how long it booms.
- **DRIVE** (**DIRT** page) distorts it, last of all. At 0 it is clean. The low end stays whatever you do to it, and **LOW** (**OUT** page) sets how much of it you hear.
- **BOOM** (**SHAPE** page) adds a tone an octave up, for small speakers.
- **DUCK** (**SEND** page) sets how far the rest of the mix dips under each kick.
- **RUMBLE** (**SEND** page) adds a dark tail that fills the gaps between kicks.

<img src="screens/kick_send.png" width="240" alt="The SEND page of the kick: RUMBLE, DELAY, REVERB and DUCK">

At DUCK 0 the kick is a drum like the others: it goes through the master distortion, and BOOM, RUMBLE and LOW are SUB, CHORUS and PAN again.

## Effects (FX)

<img src="screens/fx.png" width="240" alt="The FX DELAY page: the echoes across the top, then TIME, FDBK, TONE, DIRT"> <img src="screens/reverb.png" width="240" alt="The FX REVERB page: a long hall with teeth, then SIZE, DAMP, GATE, RETURN">
<img src="screens/mdirt.png" width="240" alt="The FX M.DIRT page: the distortion's curve and a wave pushed through it"> <img src="screens/shatter_page.png" width="240" alt="The FX SHATTER page: eight steps of a track, breaking up">

All eight tracks share the effects. Tap **FX** to open them, and again for the next page: **CHORUS**, **DELAY**, **REVERB**, **M.DIRT** (distortion on the whole mix), **OUTPUT** and **SHATTER**.

Each page has a picture that follows its four knobs and the beat:

| Page | What the picture shows |
|---|---|
| **CHORUS** | Its voices, as far apart as WIDTH |
| **DELAY** | The sound in the delay, moving away to the right. The posts are where the echoes fall |
| **REVERB** | A hall as deep as SIZE. The tail darkens its walls as it runs away. GATE's teeth close in as the gate gets shorter |
| **M.DIRT** | The distortion's curve, and a wave pushed through it. The dots are the clean wave |
| **OUTPUT** | How loud the mix has been, newest on the right |
| **SHATTER** | How a held track breaks up over eight steps |

To hear chorus, delay or reverb on a track, turn it up on that track's **SEND** page under ENV.

## Play live

<img src="screens/rupture.png" width="240" alt="The grid with RUPTURE across the middle"> <img src="screens/shatter.png" width="240" alt="The grid breaking up, with SHATTER across the middle">

Hold a key for as long as you want its effect. Let go and the beat comes back in time.

| Hold | Effect |
|---|---|
| **Black key 9** | **SWARM:** every hit becomes a fast burst |
| **Black key 10** | **RELAPSE:** the current step loops |
| **Black key 11** | **RUPTURE:** heavy distortion |
| **LFO** | **POSSESSED:** a small piece of the pattern loops and crawls forward |
| **FX**, then a track's **black key** | **SHATTER:** that track's next hit repeats and falls apart. You can let go of FX and keep holding the black key |

### Record by playing

- **Drums:** tap **REC**. The black keys now play the drums. While PLAY is running, they record into the pattern.
- **Notes:** tap **EDIT** for the Keys page. The white keys now play notes on the selected track. **K1** sets the key (for PIPE and SLAB), **K2** the scale, **K3** the octave and **K4** the track. With REC and PLAY both on, what you play is recorded. Tap **EDIT** twice more to turn the keyboard off.

<img src="screens/keys.png" width="240" alt="The KEYS page for PIPE: E PHRYGIAN, KEY, SCALE, OCTAVE, TRACK">

### The punch-in lane

<img src="screens/punch.png" width="240" alt="The punch-in lane: SWARM, RELAPSE and RUPTURE rows of 16 steps">

The punch-in lane plays SWARM, RELAPSE and RUPTURE for you. It's one bar long and loops with the pattern.

1. On the grid, tap **SEQ**.
2. Tap **black key 9**, **10** or **11** to pick an effect.
3. Tap white keys to choose the steps where it fires.
4. Tap **SEQ** to go back to the grid. The lane keeps playing.

## Patterns and songs

A project has 16 patterns. Each has its own steps, sounds, effects and mix. Tempo, swing, key, scale and mutes are the same in all of them.

- **Change pattern:** hold **HOME** and tap a white key.
- **Copy the pattern to the next one:** hold **EDIT** and press **OCT+**. This replaces the next pattern without asking. Pattern 16 has no next one.

<img src="screens/global.png" width="240" alt="The GLOBAL page: TEMPO, SWING, LENGTH, PATTERN"> <img src="screens/song.png" width="240" alt="The SONG page: a list of patterns and how many bars each plays">

Tap **GLO** for tempo, swing, track length and pattern. Tap it again for **Song mode**, which plays a list of patterns in order:

- **White key 1** adds an entry and **2** deletes it. **3** turns song mode on or off. **4** makes PLAY start from the selected entry.
- **K1** picks an entry, **K2** its pattern and **K3** how many bars it plays. **K4** sets whether the song loops or stops at the end.

## LFOs (LFO)

<img src="screens/lfo.png" width="240" alt="LFO 1 on PIPE: DEST SPREAD, RATE 4 BARS, DEPTH +36, SHAPE SINE">

An LFO moves a setting up and down in time with the beat. Every track has two. Tap **LFO** to open the first, and again for the second.

**K1** picks the setting to move, **K2** how fast, **K3** how far (0 is off) and **K4** the shape of the movement.

## Mixer (ARP)

<img src="screens/mixer.png" width="240" alt="The MIXER: a studded cudgel for each of the 8 tracks, PIPE picked">

Tap **ARP**. **K1** picks a track and **K2** sets its volume, shown at the top. The taller the cudgel, the louder the track. It
fills up with the track's sound, jumps on every hit, and is only a dotted outline while the track is muted.

## Corrupt (SCL)

<img src="screens/corrupt.png" width="240" alt="CORRUPT on HATC: the changed steps marked, STEPS 5, MODE ALL">

Corrupt makes random changes to a track's steps. Tap **SCL** to open it.

1. Pick the track with **K1**, how many steps to change with **K2**, and the kind of change with **K3**.
2. Tap any white key. Each one makes a different change.
3. Tap the **same key again** to undo it, or a different key to add another change on top.

## Home (HOME)

<img src="screens/home.png" width="240" alt="The Magic Maker, full screen, with a line of text under him and the BLuDGEON bar along the bottom">

Tap **HOME** to meet the Magic Maker. His page also has **BLuDGEON**, which distorts the whole mix: **K1** is drive, **K2** is bit crush and **K3** is a harsher clip. The settings belong to the pattern you're on.

## MIDI

CUdGEL listens on USB, DIN and Bluetooth MIDI, on every channel.

- **Notes 36 to 43** play tracks 1 to 8. They aren't recorded.
- **Clock, Start, Continue and Stop:** CUdGEL follows them.
- **Program Change 0 to 15** picks pattern 1 to 16.

### Play with a second FM-1

<img src="screens/link.png" width="240" alt="The GLOBAL page with LINKED at the top">

CUdGEL can lead a second FM-1 that runs [IKLwA](https://github.com/voxmnemonic/iklwa), CUdGEL's synth sibling. It works over Bluetooth, without a cable. Put the latest release on both.

1. Switch both on. Disconnect IKLwA from any phone or computer.
2. On CUdGEL, hold **EDIT** and press **GLO**. It says LINK: WAITING, then LINKED. This can take half a minute.
3. Press **PLAY** on CUdGEL.

IKLwA follows the tempo, start and stop, and changes pattern on the same bar. CUdGEL's drums can duck its sound. The five stock projects are on both, made to play together: load the same one on each.

**Your punch-ins can stay on the drums or play on IKLwA too.** That is **PUNCH-IN** on IKLwA's LINK page (press GLO twice there, then K4), and each IKLwA project keeps its own choice.

EDIT + GLO again turns the link off. It's always off when you switch on. While it's on, phones and computers can't find CUdGEL over Bluetooth.

<img src="screens/talk.png" width="240" alt="HOME while linked: the Magic Maker says SISTER. WHAT DID THE WORLD BRING?">

Open **HOME** on both and the two characters talk to each other.

## All the combos

| Hold | And press | What happens |
|---|---|---|
| **A step** | another step | Copies the held step there |
| **A step** | K1–K3 on the grid, K1–K4 on a sound page | Locks that sound to the step |
| **A step** | K4 on the grid | Sets the step's note |
| **LFO** | a step | Accent |
| **LFO** | nothing else | POSSESSED |
| **ARP** | a step | Ratchet: 1, 2, 3 or 4 hits |
| **ARP** | black key 1–8 | Solo |
| **FX** | black key 1–8 | SHATTER that track, until you let go of the black key |
| **SCL** | a step | Track length |
| **HOME** | a white key | Pattern 1–16 |
| **EDIT** | a step | Clears the step's locks |
| **EDIT** | black key 1–8 | Mute |
| **EDIT** | OCT− twice | Clears the track |
| **EDIT** | OCT+ | Copies the pattern to the next slot |
| **EDIT** | SEQ twice | Clears the whole pattern |
| **EDIT** | SAVE twice | Starts a new project with a random name |
| **EDIT** | GLO | Turns the link to a second FM-1 on or off |

| Tap | Opens | Tap again |
|---|---|---|
| **SEQ** | Grid | Punch-in lane |
| **ENV** | Sound | Next group |
| **FX** | Effects | Next group |
| **GLO** | Global | Song |
| **LFO** | LFO 1 | LFO 2 |
| **ARP** | Mixer | Grid |
| **SCL** | Corrupt | Grid |
| **EDIT** | Keys | Grid with the keyboard still on, then keyboard off |
| **SAVE** | Files | Saves to the slot |
| **HOME** | The Magic Maker | Grid |

## Every setting

You don't need this to get started. Open a table to see what each knob does, from K1 to K4.

<details>
<summary><b>Drums: KICK, SNAR, HATC, HATO, TOM, STMP</b></summary>

| Group | K1 | K2 | K3 | K4 |
|---|---|---|---|---|
| **BODY** | TUNE: pitch | DECAY: how long the hit rings | P.AMT: how far the pitch drops | P.DEC: how long the drop takes |
| **SHAPE** | HOLD: stays at full level this long before it decays | SUB: a sine an octave below (BOOM on the [kick](#a-massive-kick)) | SNAP: a sharper start to the pitch drop | RES: resonance at the TONE cutoff (on GRIT) |
| **FM** | RATIO: pitch of the modulator against the drum | INDEX: how much FM, from pure to metallic | FM.DEC: how fast the FM fades | FDBK: feedback, towards noise |
| **NOISE** | NOISE: level | NZ.TYPE: WHITE, METAL or RING (and [TEETH](#teeth) on STMP) | NZ.DEC: how long it lasts | NZ.TONE: darker to the left, brighter to the right |
| **HIT** | CLICK: a tick at the start | PUNCH: extra level while the pitch drops | ACCENT: how much harder accented steps hit | VARY: random pitch and level on each hit |
| **DIRT** | DRIVE: how hard it's pushed | TYPE: SOFT, HARD, FOLD, RECT, FUZZ or RASP | SHAPE: changes the curve, differently for each type | BIAS: pushes the wave off centre |
| **GRIT** | BITS: bit crush | RATE: sample-rate crush | TONE: low-pass cutoff | MIX: clean against distorted (DIRT) |
| **SEND** | CHORUS (RUMBLE on the kick) | DELAY | REVERB | DUCK: how much the kick pushes this track down. On the kick: the whole mix |
| **OUT** | LEVEL | PAN (LOW on the kick) | CHOKE: tracks in the same group (G1–G3) cut each other off | GATE: cuts the hit off after this long |

The two hats start in the same choke group, so a closed hat stops an open one.

</details>

<details>
<summary><b>PIPE and SLAB</b></summary>

NOISE, HIT, DIRT, GRIT, SEND and OUT are the same as on the drums. GATE and CHOKE (on OUT) stop the ringing.

| Group | K1 | K2 | K3 | K4 |
|---|---|---|---|---|
| **METAL** | TUNE: pitch, down to C#1 | RING: how long it rings | BEND: how sharp it starts before it sags to its pitch | B.DEC: how long the sag takes |
| **SHELL** | SHAPE: PIPE, BAR, SHEET, GIRDER or BELL | SPREAD: warps it further out of tune | DAMP: takes the brightness out as it rings | RES: resonance at the TONE cutoff (on GRIT) |
| **HAMMER** | H.PITCH: pitch of the thump against the metal | HAMMER: how hard the thump hits | H.DEC: how long the thump is | STRIKE: how much of the hammer itself you hear |

</details>

<details>
<summary><b>Effects</b></summary>

| Group | K1 | K2 | K3 | K4 |
|---|---|---|---|---|
| **CHORUS** | RATE | DEPTH | WIDTH: stereo spread | RETURN: level |
| **DELAY** | TIME: 1/32 to 1/2, with triplets (T) and dotted (D) | FDBK: how many echoes | TONE: how bright they stay | DIRT: distorts the echoes |
| **REVERB** | SIZE: length of the tail | DAMP: darker tail | GATE: cuts the tail off for the gated sound, or OFF | RETURN: level |
| **M.DIRT** | DRIVE | TYPE | SHAPE | BIAS |
| **OUTPUT** | BITS: bit crush on the whole mix | TONE: darkens the whole mix | MIX: clean against distorted (M.DIRT) | OUT: final level |
| **SHATTER** | SIZE: 1/16, 1/32, 1/64, or FALL (shorter and shorter) | CRUSH: how much coarser each repeat gets | DROP: how far it sinks in pitch | FADE: how fast it dies away |

</details>

## Tips

- **Lost? Press SEQ.** It takes you back to the grid from any page.
- **Can't hear a track?** Look for MUTED on the grid. Hold **EDIT** and tap the track's black key to bring it back.
- **Give the kick room.** On another track's **SEND** page, turn up **DUCK**. That track dips each time the kick hits.
- **Make a short loop feel longer.** Set the closed hat to 12 steps and leave the kick at 16. They drift apart and meet again.
- **Make a variation.** Copy the pattern with **EDIT + OCT+**, switch to the copy and change its sounds. The original stays as it was.
- **Add a quick fill.** Put SWARM on steps 13 to 16 of the punch-in lane.
- **Save before you experiment.** Then save the new version to another slot, and you have both.
- **Hold black keys 9, 10 and 11 together.** See what happens.
