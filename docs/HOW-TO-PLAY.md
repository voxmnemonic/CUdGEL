# CUdGEL: how to play it

CUdGEL turns the M-VAVE FM-1 into an 8-track industrial drum machine.
The screen is black text on red, and it shows one thing at a time.

When it starts, the title bleeds away, then a small bluebird lands on a branch and says a few words about the Magic Maker as they are typed out. The grid opens after about 12 seconds. Press any key to skip it. The small battery at the top right of every page shows the charge in four bars, and the last bar blinks when it's low.

The boot screen shows which version you have. This guide covers **v1.4.0**. Before that, tracks 3 and 7 were two synths, BASS and 2OSC, and there was no SHATTER.

**On this page:** [First five minutes](#first-five-minutes) · [Controls](#the-controls) · [Grid](#the-grid-seq) · [Making a beat](#making-a-beat) · [A sound for every pattern](#a-sound-for-every-pattern) · [Sounds](#shaping-sounds-env) · [TEETH](#teeth) · [Effects](#effects-fx) · [Song](#global-and-song-glo) · [LFOs](#lfos-tap-lfo) · [Mixer](#mixer-tap-arp) · [Playing live](#playing-live) · [Corrupt](#corrupt-tap-scl) · [Saving](#saving-save) · [Home](#home-home) · [MIDI](#midi) · [Every setting](#every-setting) · [All the combos](#all-the-combos)

## First five minutes

1. Press **PLAY**. The first time you start CUdGEL, a stock project, BLACK MOTOR, is loaded.
2. Hold **HOME** and tap white keys 1–3 to hear its other patterns. Each change waits for the end of the bar. Press **SEQ** to get back to the grid.
3. Hold **black key 9**, **10** or **11** to wreck the beat. Let go and it comes back.
4. Tap **black key 1** for the kick and turn **K1** to drive it harder.
5. To start your own, tap **SAVE**, then press white key **4** twice. That gives you an empty project with a clean kit. It replaces what you're working on, so save that first if you want to keep it.
6. Tap **SEQ**, tap white keys to place kicks, pick another track with a black key, and press **PLAY**.
7. To keep it, tap **SAVE**, pick an empty slot with **K1**, and press white key **2**.

## The controls

| Control | What it does |
|---|---|
| **PLAY** | Start and stop. Stopping also cuts off any ringing echoes and reverb |
| **Black keys 1–8** | Pick a track: KICK, SNAR, PIPE (struck pipe), HATC (closed hat), HATO (open hat), TOM, SLAB (struck sheet metal) and STMP (stomp) |
| **Black keys 9–11** | Performance effects, while held (see [Playing live](#playing-live)) |
| **White keys** | The 16 steps of the selected track. On some pages they do other jobs, written on the screen |
| **OCT− / OCT+** | Steps 1–16, 17–32, 33–48 and 49–64. On the sound, FX and LFO pages they step through the groups |
| **K1–K4** | The four knobs. The screen labels what each one changes. Turn one quickly and it moves further with each click |
| **SELECT** | Picks the track. On the sound and FX pages it turns the pages, and in Files it picks the slot |
| **ALGORITHM** | Tempo, from any page except Files |
| **PRESETS** | Moves through the four groups of 16 steps, like OCT−/OCT+. On the sound and FX pages it turns the pages |
| **MASTER** | Volume |
| **SEQ** | Back to the grid from any page. On the grid, it opens the [punch-in lane](#the-punch-in-lane) |
| **ENV, FX, GLO, LFO, ARP, SCL, EDIT, SAVE, HOME** | Open the pages below. Pressing ENV, FX, GLO or LFO again moves to that button's next page. Tapping ARP, SCL or HOME again goes back to the grid |

Many buttons do two jobs: a quick **tap** opens a page, and **holding** the button while you press a key does something else. Holding EDIT on the grid lists the EDIT combos at the bottom of the screen.

## The grid (SEQ)

<img src="screens/grid.png" width="240" alt="The grid: track 1 KICK, its 16 steps, and the four knob labels at the bottom">

The grid shows one track at a time: its number and name, its length, and 16 steps. Filled boxes are steps that play. A bar above a step is an accent, lines inside a step are ratchets, and a notch is a note. The mark under a step is the playhead. The four boxes at the bottom show which 16 of the 64 steps you're on.

The knobs shape the selected track right from the grid: **K1** drive, **K2** distortion type, **K3** decay and **K4** tune.

## Making a beat

<img src="screens/lock.png" width="240" alt="A held step on the grid, with a card showing LOCK STEP 05, DRIVE 118">

- **Step on or off:** tap its white key.
- **Accent:** hold LFO and tap a step.
- **Ratchet** (2, 3 or 4 fast hits in one step): hold ARP and tap the step. Each tap adds one more.
- **Track length:** hold SCL and tap the last step you want. Every track can have its own length (1–64), so tracks drift against each other. For a length past 16, press OCT+ first to reach the later steps, or set it with K3 on the GLO page.
- **Step note:** hold a step and turn K4. This works on any track, but PIPE and SLAB are made for it. The notes follow the scale on the [Keys page](#playing-live), so changing the scale later changes them too.
- **Lock a sound to one step:** hold a step and turn a knob. On the grid, K1–K3 lock drive, type and decay. On a sound page, K1–K4 lock that page's settings. Each pattern holds 16 locks. To clear a step's locks, hold EDIT and tap it.
- **Copy a step:** hold it and tap other steps. Each one becomes a copy, with its accent, ratchet, note and locks. Press OCT+/− while holding to paste onto another page of steps.
- **Mute a track:** hold EDIT and tap its black key.
- **Solo a track:** hold ARP and tap its black key. Tap more black keys to add them to the solo, and tap a soloed one again to take it out. When none are left, the earlier mutes come back.
- **Clear the track:** hold EDIT and press OCT− twice.
- **Clear the whole pattern:** hold EDIT and press SEQ twice. This clears its punch-in lane too.
- **Copy the pattern to the next slot,** sound and all: EDIT + OCT+. It overwrites what's there, without asking. Locks and the punch-in lane are copied too.
- **Change pattern (1–16):** hold HOME and tap a white key. While playing, the change waits for the end of the bar. Press SEQ afterwards to get back to the grid.

## A sound for every pattern

Each pattern has its own sound: everything on the ENV pages for all eight tracks, their LFOs, the mixer levels, all the FX pages and BLuDGEON. Turn a knob and it changes the pattern you are on, and no other. When the next pattern starts, by hand, in a song or over MIDI, all the tracks and the effects change at once, on its first step.

- **To build a contrast:** make a pattern, copy it with EDIT + OCT+, go to the copy (hold HOME and tap its key) and twist it. A copy starts with the same sound.
- **The same everywhere:** tempo, swing, key, scale and mutes.
- A note still ringing when the pattern changes goes on with the new sound. Echoes and reverb tails ring on, in the new pattern's settings.
- A project from before patterns had their own sounds gives every pattern the one it had, so it plays as it always did.

## Shaping sounds (ENV)

<img src="screens/sound.png" width="240" alt="PIPE's METAL page: TUNE, RING, BEND, B.DEC"> <img src="screens/shell.png" width="240" alt="PIPE's SHELL page: SHAPE, SPREAD, DAMP, RES">

The sound page shows the selected track's settings four at a time, one per knob. A small live picture next to the group's name shows what its four knobs are doing: the hit and its pitch drop, the waveform, the filter, the envelope, the echoes, the crush. It follows the knobs as you turn them, locks included. Press **ENV again** or **OCT+** for the next group, and **OCT−** for the previous one, or turn SELECT to go through them. The number in the banner (3/9) says which group you're on. Tap a black key to hear the track while you turn, even when stopped.

| Track | Groups |
|---|---|
| Drums (KICK, SNAR, HATC, HATO, TOM, STMP) | BODY, SHAPE, FM, NOISE, HIT, DIRT, GRIT, SEND, OUT |
| PIPE and SLAB (struck metal) | METAL, SHELL, HAMMER, NOISE, HIT, DIRT, GRIT, SEND, OUT |

- **BODY** on the drums: TUNE, DECAY, **P.AMT** and P.DEC. P.AMT is the pitch drop: each hit starts higher (up to 6 octaves, shown as OC) and falls to TUNE in the time P.DEC sets. Turn it up for the deep, booming kick; at 0 the hit stays on one pitch.
- **NOISE** has NZ.TYPE: WHITE, METAL or RING. STMP has one more, [TEETH](#teeth).
- **DIRT** is distortion: drive, type (SOFT, HARD, FOLD, RECT, FUZZ, RASP), shape and bias. Its picture is the distortion curve itself.
- **GRIT** crushes the bits and the sample rate.
- **SEND** sets how much of the track goes to the chorus, delay and reverb. Turning a send up switches the track's effects on.
- **OUT** has level, pan, choke group and gate.

### Struck metal (PIPE and SLAB)

These two tracks are a hammer and something for it to hit. The hammer is a short thump, a burst of noise and a click. What it hits is a bank of four tuned resonators, and that is most of what you hear.
- **METAL:** TUNE, **RING** (how long it rings), **BEND** (the metal starts sharp and sags to its pitch) and B.DEC (how fast).
- **SHELL:** **SHAPE** picks what is struck: PIPE, BAR, SHEET, GIRDER or BELL. PIPE is the most in tune, SHEET and GIRDER the least. **SPREAD** warps it further out of tune, **DAMP** takes the brightness out as it rings, and RES sharpens the TONE filter on the GRIT page.
- **HAMMER:** H.PITCH, **HAMMER** (how hard the thump hits), H.DEC (how long it is) and **STRIKE** (how much of the hammer itself you hear).
- **NOISE** and **HIT** are the drums' own pages. Here they scrape and click the metal: turn NOISE up and HAMMER down for a scraped sheet.
- **GATE** on the OUT page is a hand on the metal: it stops the ringing. So does a choke group.

The lowest note is C#1. Below that, TUNE stays there.

[Every setting](#every-setting) explains each knob on each page.

### TEETH

TEETH is a sound for **STMP** that plays its own rhythm. One hit chatters on by itself for about three seconds, in random bursts and gaps, never twice the same.

1. Tap **black key 8** to pick STMP.
2. Press **ENV** until you reach **NOISE**.
3. Turn **K2** (NZ.TYPE) all the way up, past RING, until it says TEETH.
4. Tap **black key 8** to hear it, or put a single step in the pattern.

- A new hit starts it over; muting the track or stopping ends it. So does a pattern where STMP isn't on TEETH. A step with a ratchet takes just 2, 3 or 4 bites.
- TEETH comes with its own sound, which you can change like any other. Turn NZ.TYPE back down and STMP's own sound returns, in each pattern its own. That sound is only kept until you load a project or switch off, so save it first if you want to keep it.
- Parameter locks change the first bite only.

## Effects (FX)

<img src="screens/fx.png" width="240" alt="The FX DELAY page: TIME 1/8D, FDBK, TONE, DIRT">

All tracks share the effects: **CHORUS**, **DELAY** (synced to the tempo), **REVERB**, **M.DIRT** (distortion on the whole mix) and **OUTPUT**. The sixth page, **SHATTER**, sets the performance effect of that name (see [Playing live](#playing-live)). Press FX again, OCT+/−, or turn SELECT to move through them. Each has its own live picture too: the chorus wobble, the delay's echoes, the reverb tail, the M.DIRT curve and the crush.

## Global and song (GLO)

<img src="screens/global.png" width="240" alt="The GLOBAL page: TEMPO, SWING, LENGTH, PATTERN"> <img src="screens/song.png" width="240" alt="The SONG page: a list of patterns and how many bars each plays">

**GLO** shows **K1** tempo, **K2** swing, **K3** the selected track's length and **K4** the pattern. Its top line also shows the battery's raw reading (BATT), which helps set the battery icon up.

Press **GLO again** for **Song mode**, a list of up to 64 patterns played in order.
- K1 picks an entry, K2 its pattern, K3 how many bars it plays, and K4 whether the song loops or stops at the end.
- White key 1 adds an entry, 2 deletes it, 3 turns song mode on or off, and 4 makes PLAY start from that entry.

## LFOs (tap LFO)

<img src="screens/lfo.png" width="240" alt="LFO 1 on PIPE: DEST SPREAD, RATE 4 BARS, DEPTH +36, SHAPE SINE">

Every track has two LFOs. Each one moves one of the track's settings up and down in time with the tempo. Press **LFO again** or **OCT+/−** to switch between LFO 1 and LFO 2.
- **K1 DEST:** the setting it moves, or OFF.
- **K2 RATE:** from 1/16 of a bar to 8 bars. It restarts with the bar when you press PLAY.
- **K3 DEPTH:** how far, and in which direction. 0 turns it off.
- **K4 SHAPE:** sine, triangle, saw, square or random.

The LFO moves the sound without changing your setting, so a save keeps what you set. The small block on the DEPTH bar shows where the LFO is right now.

## Mixer (tap ARP)

<img src="screens/mixer.png" width="240" alt="The MIXER: a level bar for each of the 8 tracks">

**K1** picks a track and **K2** sets its volume.

## Playing live

<img src="screens/keys.png" width="240" alt="The KEYS page for PIPE: E PHRYGIAN, KEY, SCALE, OCTAVE, TRACK">

- **REC** turns on live mode. The black keys play the drums, and while PLAY is running they record into the pattern. The grid follows the playhead through all 64 steps, so you can record a long track in one take. Hold LFO while you play for accents.
- **Tap EDIT** for the **Keys** page. The white keys become a keyboard for the selected track: **K1** sets the key, **K2** the scale (minor, phrygian, locrian, dorian and more), **K3** the octave and **K4** the track. OCT+/− also shift the octave. With REC and PLAY both on, what you play is recorded. The key applies to PIPE and SLAB; on the drums, note 1 is always the track's own TUNE. Tap EDIT again to go back to the grid with the keyboard still on, and once more to turn it off.

<img src="screens/rupture.png" width="240" alt="The grid with RUPTURE across the middle"> <img src="screens/possessed.png" width="240" alt="The grid glitching, with POSSESSED across the middle">

Hold these for as long as you want the effect:
- **Black key 9, SWARM:** every hit ratchets.
- **Black key 10, RELAPSE:** loops the current step.
- **Black key 11, RUPTURE:** slams the distortion.
- **LFO on its own, POSSESSED:** a small piece of the pattern loops and crawls forward, sometimes backwards. Let go and the pattern comes back right on the beat.

<img src="screens/shatter.png" width="240" alt="The grid breaking up, with SHATTER across the middle">

**SHATTER** breaks up single tracks instead of the whole mix. Hold **FX** and press a track's **black key** (1–8). You can let go of FX: it lasts as long as the black key is down. On the next step the track is struck and that hit is caught, then it repeats, falling apart as it goes. The other tracks play on, and when you let go the track is right back in the pattern. Hold several black keys to break several tracks together. It works while stopped, too.

Its page (the last one under FX) has **SIZE** (1/16, 1/32, 1/64, or FALL, which gets shorter and shorter), **CRUSH** (how much coarser each repeat gets), **DROP** (how far it sinks in pitch) and **FADE** (how fast it dies away; at 0 it goes on for ever).

### The punch-in lane

<img src="screens/punch.png" width="240" alt="The punch-in lane: SWARM, RELAPSE and RUPTURE rows of 16 steps">

The punch-in lane plays SWARM, RELAPSE and RUPTURE for you, so you don't have to hold them. Each pattern has its own lane: one bar, 16 steps for each effect, looping for as long as the pattern plays.

1. On the grid, tap **SEQ**.
2. Tap **black key 9**, **10** or **11** to pick the SWARM, RELAPSE or RUPTURE row.
3. Tap **white keys** to set the steps where it fires. Tap again to clear them.
4. Press **PLAY**. A step that's on works just like holding the key, and you can still play the keys on top.
5. Tap **SEQ** to go back to the grid. The lane keeps playing.

Try SWARM on steps 13–16 for a fill at the end of every bar. The lane saves with the project.

## Corrupt (tap SCL)

<img src="screens/corrupt.png" width="240" alt="CORRUPT on HATC: the changed steps marked, STEPS 5, MODE ALL">

Corrupt messes up the selected track on purpose. Every white key is a different random change.
1. Pick the track with **K1** (or a black key).
2. Pick how many steps a key changes with **K2** (STEPS).
3. Pick the kind of change with **K3** (MODE): DRIFT slides hits, SLIP moves notes, STUTTER adds rolls, ERASE removes hits, SPAWN adds hits, ACCENT flips accents, and ALL mixes them.
4. Tap any white key. The changed steps flicker, and the top right says how many changed.
5. Tap the **same key again** to undo it. Tap a different key to keep the change and add another one on top.

## Saving (SAVE)

<img src="screens/files.png" width="240" alt="FILES: the project name at the top and the list of slots">

SAVE opens **Files**, with 16 project slots.
- **K1** picks a slot. **K3** moves along the project name and **K4** changes the letter.
- White key **1** loads, **2** saves, **3** clears the slot and **4** starts a new, empty project with a clean kit: the same eight sounds without the heavy distortion, crush, ducking or effect sends, so you start dry and add the dirt yourself. Pressing SAVE again also saves.
- When an action needs confirming, the screen asks you to press it again.

**Nothing saves by itself.** Changes you haven't saved are gone when you power off. After a save or a load, the FM-1 starts up with that project next time.
The M-VAVE workbench can't upload samples while CUdGEL is installed: its saves are in their place.

Slots 12 to 14 start out with stock projects in them. They stay until you save over them, and come back when you clear the slot. BLACK MOTOR and GRAVE WEIGHT are made to play along with the projects of the same names in the same slots on IKLwA, the synth firmware: same tempo, key and pattern numbers.

## Home (HOME)

<img src="screens/home.png" width="240" alt="The Magic Maker, full screen, with a line of text under him and the BLuDGEON bar along the bottom">

The Magic Maker, full screen. He watches the music and has things to say. Press HOME again to go back.

**BLuDGEON**, along the bottom, distorts the whole mix: **K1** DRV (drive), **K2** CRSH (bit crush) and **K3** SNRL (a harder, nastier clip). The more you push them, the worse he takes it: his face fills with static, the screen tears, and his other faces break through. They're the same settings as DRIVE and SHAPE on the FX page's M.DIRT group and BITS on its OUTPUT group, so each pattern has its own and they save with the project.

## MIDI

CUdGEL listens on every MIDI input (USB, DIN, Bluetooth) and every channel.
- **Notes 36 to 43** play tracks 1 to 8. They play the sounds but aren't recorded into the pattern.
- **Start**, **Continue** and **Stop** run and stop the sequencer. Continue starts from the top of the pattern, like Start.
- **Clock:** send MIDI clock and CUdGEL follows it. Every step waits for its clock pulse, and TEMPO changes to the incoming tempo (the delay and LFOs follow it too). Swing still works. Half a second after the clock stops, CUdGEL goes back to its own TEMPO.
- **Program Change 0 to 15** picks pattern 1 to 16. While playing, the change waits for the end of the bar, like picking a pattern on the panel.

## Playing with a second FM-1 (the link)

<img src="screens/link.png" width="240" alt="The GLOBAL page with LINKED at the top">

CUdGEL can be the main box for a second FM-1 that runs [IKLwA](https://github.com/voxmnemonic/iklwa-fm1), over Bluetooth. No cable.
1. Switch both on, and disconnect IKLwA from any phone or computer: it takes one Bluetooth connection at a time.
2. On CUdGEL hold **EDIT** and press **GLO**. It says LINK: WAITING while it looks, then LINKED. This can take half a minute. The GLOBAL page shows it too.
3. Press PLAY on CUdGEL.

EDIT + GLO again turns it off. The link is off every time CUdGEL starts. While it is on, phones and computers can't find CUdGEL over Bluetooth; its USB port works as always. If the two lose each other, CUdGEL keeps looking, and IKLwA joins again at the next 4-bar line.

What it sends, all on MIDI channel 10 where a channel applies:

| Message | When |
|---|---|
| **Clock**, 24 a beat | All the time, also while stopped. It never swings, and it stays locked to the steps |
| **Start** and **Stop** | With PLAY. A link made while CUdGEL is playing starts the other one at the next 4-bar line |
| **Program Change 0 to 15** | The pattern: right before Start, and as soon as you pick another one. In a song, halfway through the last bar before the change. The other one should change at the end of its bar |
| **Notes 36 to 43** | Every hit of tracks 1 to 8 (KICK is 36), with its velocity: use them to duck. Muted tracks send nothing |
| **CC 102 to 105** | SWARM, RELAPSE, RUPTURE and POSSESSED: 127 on, 0 off |
| **CC 107** | While connecting: "are you IKLwA?". It answers with CC 108. Other FM-1s are let go |
| **CC 106** | Every 4.5 seconds, whose line it is when the characters talk: the line times 2, plus 1 if it is IKLwA's |

<img src="screens/talk.png" width="240" alt="HOME while linked: the Magic Maker says SISTER. I KNOW YOUR REVERB.">

**They talk.** When the other FM-1 runs [IKLwA](https://github.com/voxmnemonic/iklwa-fm1), the Magic Maker and She Who Weeps hold a conversation, a line at a time in turn. Open HOME on both to watch: whoever is listening looks aside and shows three dots.

MIDI that comes into CUdGEL is not passed on. If CUdGEL follows an incoming clock, the link follows it too.

## Secrets

Hold all three performance keys (9, 10 and 11) at the same time. Try pattern 13. Set the tempo to 66. Leave it stopped for two minutes.

## Every setting

Each table lists a page's knobs in order, K1 to K4.

### Drums: KICK, SNAR, HATC, HATO, TOM, STMP

| Group | K1 | K2 | K3 | K4 |
|---|---|---|---|---|
| **BODY** | TUNE: pitch | DECAY: how long the hit rings | P.AMT: how far the pitch drops | P.DEC: how long the drop takes |
| **SHAPE** | HOLD: stays at full level this long before it decays | SUB: a sine an octave below | SNAP: a sharper start to the pitch drop | RES: resonance at the TONE cutoff (on GRIT) |
| **FM** | RATIO: pitch of the modulator against the drum | INDEX: how much FM, from pure to metallic | FM.DEC: how fast the FM fades | FDBK: feedback, towards noise |
| **NOISE** | NOISE: level | NZ.TYPE: WHITE, METAL or RING (and [TEETH](#teeth) on STMP) | NZ.DEC: how long it lasts | NZ.TONE: darker to the left, brighter to the right |
| **HIT** | CLICK: a tick at the start | PUNCH: extra level while the pitch drops | ACCENT: how much harder accented steps hit | VARY: random pitch and level on each hit |
| **DIRT** | DRIVE: how hard it's pushed | TYPE: SOFT, HARD, FOLD, RECT, FUZZ or RASP | SHAPE: changes the curve, differently for each type | BIAS: pushes the wave off centre |
| **GRIT** | BITS: bit crush | RATE: sample-rate crush | TONE: low-pass cutoff | MIX: clean against distorted (DIRT) |
| **SEND** | CHORUS | DELAY | REVERB | DUCK: how much the kick pushes this track down |
| **OUT** | LEVEL | PAN | CHOKE: tracks in the same group (G1–G3) cut each other off | GATE: cuts the hit off after this long |

The two hats start in the same choke group, so a closed hat stops an open one.

### Struck metal: PIPE and SLAB

NOISE, HIT, DIRT, GRIT, SEND and OUT are the same as on the drums. GATE and CHOKE (on OUT) stop the ringing.

| Group | K1 | K2 | K3 | K4 |
|---|---|---|---|---|
| **METAL** | TUNE: pitch, down to C#1 | RING: how long it rings | BEND: how sharp it starts before it sags to its pitch | B.DEC: how long the sag takes |
| **SHELL** | SHAPE: PIPE, BAR, SHEET, GIRDER or BELL | SPREAD: warps it further out of tune | DAMP: takes the brightness out as it rings | RES: resonance at the TONE cutoff (on GRIT) |
| **HAMMER** | H.PITCH: pitch of the thump against the metal | HAMMER: how hard the thump hits | H.DEC: how long the thump is | STRIKE: how much of the hammer itself you hear |

### Effects

| Group | K1 | K2 | K3 | K4 |
|---|---|---|---|---|
| **CHORUS** | RATE | DEPTH | WIDTH: stereo spread | RETURN: level |
| **DELAY** | TIME: 1/32 to 1/2, with triplets (T) and dotted (D) | FDBK: how many echoes | TONE: how bright they stay | DIRT: distorts the echoes |
| **REVERB** | SIZE: length of the tail | DAMP: darker tail | GATE: cuts the tail off for the gated sound, or OFF | RETURN: level |
| **M.DIRT** | DRIVE | TYPE | SHAPE | BIAS |
| **OUTPUT** | BITS: bit crush on the whole mix | TONE: darkens the whole mix | MIX: clean against distorted (M.DIRT) | OUT: final level |
| **SHATTER** | SIZE: 1/16, 1/32, 1/64, or FALL (shorter and shorter) | CRUSH: how much coarser each repeat gets | DROP: how far it sinks in pitch | FADE: how fast it dies away |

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

---

The screenshots come from the firmware's own drawing code. Run `tools/doc_screens.sh` to make them again after a change to the screens.
