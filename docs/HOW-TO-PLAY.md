# CUdGEL: how to play it

CUdGEL is a drum machine and synth firmware for the M-VAVE FM-1.
The screen is black text on red, and it shows one thing at a time.

## The basics

- **PLAY** starts and stops. Pressing it again while stopped silences everything.
- **Black keys 1–8** pick a track: KICK, SNAR, BASS, HATC (closed hat), HATO (open hat), TOM, 2OSC (a two-oscillator synth) and STMP (stomp).
- **White keys** are 16 steps for the selected track. Tap one to turn the step on or off.
- **OCT+ / OCT−** move between steps 1–16, 17–32, 33–48 and 49–64.
- **K1–K4** are the four knobs. What they change is written on the screen. Turn a knob quickly and it moves further with each click.
- **The main encoder** also picks the track.

The first project, IRON LITURGY, has 8 demo patterns loaded. Press PLAY, then hold HOME and tap white keys 1–8 to hear them. A new project (SAVE, then white key 4 twice) starts empty, with the default sounds and no LFOs.

### The demo project

IRON LITURGY is industrial EBM at 90 BPM in E phrygian. Each pattern shows off something:

| Key | Pattern | Listen for |
|---|---|---|
| 1 | IRON LITURGY | A two-bar galloping bass whose filter opens on locked steps, 2OSC stabs every 6 steps against the 4/4, a reverb throw on the last snare |
| 2 | FLESH MACHINE | Running sixteenths with accents opening the filter, ratcheted hats, a 7-step 2OSC arpeggio, a pitched kick pickup |
| 3 | PISTON | Half time: long bass notes (LENGTH locks), hard-clipped toms playing a melody, a held 2OSC drone the fold LFO keeps moving |
| 4 | CATHEDRAL OF RUST | Doom: every track a different length (9 to 16 steps), so it never lines up the same way twice |
| 5 | SIGIL | A broken beat, ghost snares climbing in pitch through TUNE locks |
| 6 | HYMN | A two-bar folded 2OSC melody with a delay throw over a pedal bass |
| 7 | BLOODLETTING | Everything at once: the bass switches to fuzz on one step, the stomp gets crushed, kick and snare rolls |
| 8 | LAST RITES | The breakdown: the bass filter climbs step by step through locks |

The project also has LFOs running: BASS cutoff over 4 bars, 2OSC fold every bar and its pan every 2 bars, HATC decay and STMP tune at random. Its song (GLO twice) runs LAST RITES in, through all eight, and IRON LITURGY out; switch it on there.

## The pages

| Button | Page | What you do there |
|---|---|---|
| SEQ | Grid | The steps of one track. K1 drive, K2 distortion type, K3 decay, K4 tune |
| ENV | Sound | The selected track's sound, 4 settings at a time. Press ENV again (or OCT+) for the next group, OCT− for the previous one |
| FX | Effects | Chorus, delay, reverb, master distortion and output. FX again for the next group |
| GLO | Global | K1 tempo, K2 swing, K3 track length, K4 pattern |
| GLO twice | Song | Chain patterns into a song (see below) |
| LFO (tap) | LFO | Two LFOs for the selected track (see below). LFO again (or OCT+/−) switches between LFO 1 and LFO 2 |
| ARP (tap) | Mixer | K1 picks a track, K2 sets its volume |
| SCL (tap) | Corrupt | Mangles the track (see below) |
| EDIT (tap) | Keys | Play the track like a keyboard (see below) |
| SAVE | Files | Save and load projects (see below) |
| HOME | Home | The Magic Maker, full screen, with BLuDGEON along the bottom: K1 DRV, K2 CRSH (bit crush) and K3 SNRL (a harder clip) distort the whole mix, and he takes it badly. HOME again goes back |

Tap the same button again to go back to the grid.

On the sound, LFO and mixer pages, a black key also plays that track, so you can hear what you're changing even when stopped.

## Making a beat

- **Turn a step on:** tap its white key.
- **Accent:** hold LFO and tap a step.
- **Ratchet** (2, 3 or 4 fast hits in one step): hold ARP and tap the step. Each tap adds one more.
- **Track length:** hold SCL and tap a step. The track loops at that step. Tracks can have different lengths, so they drift against each other.
- **Step note:** hold a step and turn K4. This works on any track, but BASS and 2OSC are made for it.
- **Change one step's sound (a "lock"):** hold a step and turn a knob. On the grid, K1–K3 lock drive, type and decay. On a sound page, K1–K4 lock that page's settings. You get 16 locks per pattern.
- **Clear a step's locks:** hold EDIT and tap the step.
- **Copy a step:** hold it and tap other steps. Each one becomes a copy, with its accent, ratchet, note and locks. Use OCT+/− while holding to paste onto another page.
- **Mute a track:** hold EDIT and tap its black key.
- **Solo a track:** hold ARP and tap its black key. Tap more black keys to add them to the solo, and tap a soloed one again to take it out. When none are left, the earlier mutes come back.
- **Clear the track:** hold EDIT and press OCT− twice.
- **Clear the whole pattern:** EDIT + SEQ, pressed twice.
- **Copy the pattern to the next slot:** EDIT + OCT+.
- Holding EDIT on the grid lists these combos at the bottom of the screen.
- **Change pattern (1–16):** hold HOME and tap a white key. While playing, the change waits for the end of the bar. Press SEQ afterwards to get back to the grid.

## Playing live

- **REC** turns on live mode. The black keys then play the drums, and while PLAY is running they record into the pattern. The grid follows the playhead through steps 1–64, so you can record a whole long track in one take (set its length with GLO K3 or SCL + step).
- **EDIT (tap)** opens the Keys page and turns the white keys into a keyboard for the selected track. K1 sets the key, K2 the scale (minor, phrygian, locrian, dorian and more), K3 the octave and K4 the track. OCT+/− also shift the octave. Hold a key and the synth note keeps sounding. With REC and PLAY both on, what you play gets recorded. Tap EDIT again to go back to the grid with the keyboard still on, and once more to turn it off.
- **Hold black key 9:** SWARM (every hit ratchets)
- **Hold black key 10:** RELAPSE (loops the current step)
- **Hold black key 11:** RUPTURE (slams the distortion)
- **Hold LFO on its own:** POSSESSED. A small piece of the pattern loops and crawls forward, sometimes backwards. Let go and the pattern comes back right on the beat.

## LFOs (tap LFO)

Every track has two LFOs. Each one moves one of the track's sound settings up and down in time with the tempo.
- **K1 DEST:** which setting it moves (any of the track's sound settings, or OFF).
- **K2 RATE:** how fast, from 1/16 to 8 bars. It restarts with the bar when you press PLAY.
- **K3 DEPTH:** how far, and in which direction. 0 turns it off.
- **K4 SHAPE:** sine, triangle, saw, square or random.

The LFO moves the sound without changing your setting, so a save keeps what you set. The small block on the DEPTH bar shows where the LFO is now. Hold LFO on its own for POSSESSED, as before.

## Corrupt (tap SCL)

Corrupt messes up the selected track on purpose. Every white key is a different random change.
1. Pick the track with K1 (or a black key).
2. Pick how many steps a key changes with K2 (STEPS).
3. Pick what kind of change with K3 (MODE). The bottom line says what the mode does: DRIFT slides hits, SLIP moves notes, STUTTER adds rolls, ERASE removes hits, SPAWN adds hits, ACCENT flips accents, and ALL mixes them.
4. Tap any white key. The changed steps flicker, and the top right says how many changed.
5. Tap the same key again to undo it. Tap a different key to keep the change and add another one on top.

## Song mode (press GLO twice)

- K1 picks an entry, K2 its pattern, K3 how many bars it plays, and K4 whether the song loops or stops at the end.
- White key 1 adds an entry, 2 deletes it, 3 turns song mode on or off, and 4 makes PLAY start from that entry.

## Saving (SAVE)

SAVE opens Files, which has 16 project slots.
- K1 picks a slot. K3 moves along the name and K4 changes the letter.
- White key 1 loads, 2 saves, 3 clears the slot and 4 starts a new project. Pressing SAVE again also saves.
- If an action needs confirming, the screen asks you to press it again.

Nothing saves by itself: changes you haven't saved are gone when you power off. After a save or a load, the FM-1 starts up with that project next time.
Note: uploading samples with the M-VAVE workbench overwrites CUdGEL's saves.

## Secrets

Hold all three performance keys (9, 10 and 11) at the same time. Try pattern 13. Set the tempo to 66. Leave it stopped for two minutes.
