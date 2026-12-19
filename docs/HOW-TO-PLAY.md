# Velvet Static: how to play it

Velvet Static is a drum machine and synth firmware for the M-VAVE FM-1.
The screen is black text on red, and it shows one thing at a time.

## The basics

- **PLAY** starts and stops. Pressing it again while stopped silences everything.
- **Black keys 1–8** pick a track: KICK, SNAR, BASS, HATC (closed hat), HATO (open hat), TOM, 2OSC (a two-oscillator synth) and STMP (stomp).
- **White keys** are 16 steps for the selected track. Tap one to turn the step on or off.
- **OCT+ / OCT−** move between steps 1–16, 17–32, 33–48 and 49–64.
- **K1–K4** are the four knobs. What they change is written on the screen. Turn slowly for single steps; spin faster and they move up to 8 times as far per click.
- **The main encoder** also picks the track.

The first time it starts, the project is STATIC MASS, with 8 demo patterns. Press PLAY, then hold HOME and tap white keys 1–8 to hear them. A new project (SAVE, then key 4 twice) is called DEAD AIR: default sounds, empty patterns.

## The pages

| Button | Page | What you do there |
|---|---|---|
| SEQ | Grid | The steps of one track. K1 drive, K2 distortion type, K3 decay, K4 tune |
| ENV | Sound | The selected track's sound, 4 settings at a time. Press ENV again (or OCT+) for the next group, OCT− for the previous one |
| FX | Effects | Chorus, delay, reverb, master distortion and output. FX again for the next group |
| GLO | Global | K1 tempo, K2 swing, K3 track length, K4 pattern |
| GLO twice | Song | Chain patterns into a song (see below) |
| LFO (tap) | LFO | Two LFOs for the selected track (see below). LFO again for the other one |
| ARP (tap) | Mixer | K1 picks a track, K2 sets its volume |
| SCL (tap) | Corrupt | Mangles the track (see below) |
| EDIT (tap) | Keys | Play the track like a keyboard (see below) |
| SAVE | Files | Save and load projects (see below) |
| HOME | Home | The Magic Maker, full screen. HOME again goes back |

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
- **Mute a track:** hold EDIT and tap its black key.
- **Solo a track:** hold ARP and tap its black key. Only soloed tracks play from the sequencer (you can solo more than one); do it again to unsolo. The grid shows SOLO on a soloed track and MUTED on the others. Solo is not saved.
- **Clear the track:** EDIT + OCT−. Steps and locks go; press EDIT + OCT− again within 4 seconds to bring them back. Holding EDIT on the grid shows this at the bottom of the screen.
- **Clear the whole pattern:** EDIT + SEQ, pressed twice.
- **Copy the pattern to the next slot:** EDIT + OCT+.
- **Change pattern (1–16):** hold HOME and tap a white key. While playing, the change waits for the end of the bar. Press SEQ afterwards to get back to the grid.

## Playing live

- **REC** turns on live mode. The black keys then play the drums, and while PLAY is running they record into the pattern. The grid turns its page with the playhead (1–16, 17–32 ...), so with a long track (hold SCL and tap a step on page 4 for 64) you can record all the way through without touching the page knob. Paging by hand pauses that for 3 seconds.
- **EDIT (tap)** opens the Keys page and turns the white keys into a keyboard for the selected track. K1 sets the key, K2 the scale (minor, phrygian, locrian, dorian and more), K3 the octave and K4 the track. OCT+/− also shift the octave. Hold a key and the synth note keeps sounding. With REC and PLAY both on, what you play gets recorded. Tap EDIT again to go back to the grid with the keyboard still on, and once more to turn it off.
- **Hold black key 9:** SWARM (every hit ratchets)
- **Hold black key 10:** RELAPSE (loops the current step)
- **Hold black key 11:** RUPTURE (slams the distortion)
- **Hold LFO on its own:** POSSESSED. A small piece of the pattern loops and crawls forward, sometimes backwards. Let go and the pattern comes back right on the beat.

## Corrupt (tap SCL)

Corrupt rots the selected track a little at a time.

1. Pick the track with K1 (or its black key).
2. K3 picks the kind of rot, and the screen says what it does: DRIFT (hits slide a step), SLIP (notes move up or down), STUTTER (hits turn into rolls), ERASE (hits disappear), SPAWN (new hits appear), ACCENT (accents flip), or ALL (a mix).
3. K2 sets how many steps each tap changes.
4. Tap any of white keys 1–15. Each tap rots it some more. The screen shows the whole track; steps that changed are hatched, and ROT says how much of it has changed.
5. Tap the same key again straight away to undo that one tap. Key 16 puts the track back how it was before the first tap.

Leave the page and what you have is kept.

## LFO (tap LFO)

Each track has two LFOs. The page shows one at a time; tap LFO again (or OCT+/OCT−) for the other.

- **K1 TARGET:** the sound setting it moves (any of the track's settings, OFF to switch it off). Picking a target starts it at half depth.
- **K2 SHAPE:** SINE, TRI, RAMP (up), SAW (down), SQUARE or RANDOM (a new value each cycle).
- **K3 RATE:** synced to the tempo, from 8 bars to 1/8. 7, 5 and 3 STEP cycles drift against the bar.
- **K4 DEPTH:** how far it moves, minus to go the other way.

The box at the top right draws the shape and where it is now. On the sound pages a setting an LFO moves shows LFO and a small mark under its bar where it is. Each step plays with the value at its start, and a held synth note follows it continuously. LFOs are saved with the project.

## Song mode (press GLO twice)

- K1 picks an entry, K2 its pattern, K3 how many bars it plays, and K4 whether the song loops or stops at the end.
- White key 1 adds an entry, 2 deletes it, 3 turns song mode on or off, and 4 makes PLAY start from that entry.

## Saving (SAVE)

SAVE opens Files, which has 16 project slots.
- K1 picks a slot. K3 moves along the name and K4 changes the letter.
- White key 1 loads, 2 saves, 3 clears the slot, 4 starts a new empty project (DEAD AIR) and 5 loads the demo project (STATIC MASS). Pressing SAVE again also saves. Neither 4 nor 5 touches your saved slots.
- If an action needs confirming, the screen asks you to press it again.

Nothing saves by itself: changes you haven't saved are gone when you power off. After a save or a load, the FM-1 starts up with that project next time.
Note: uploading samples with the M-VAVE workbench overwrites Velvet Static's saves.

## Secrets

Hold all three performance keys (9, 10 and 11) at the same time. Try pattern 13. Set the tempo to 66. Leave it stopped for two minutes.
