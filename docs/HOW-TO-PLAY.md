# How to play it

If you know CUdGEL you know this: PLAY, SEQ, ENV, FX, GLO, LFO, ARP, SCL, EDIT, SAVE and HOME open the same pages, and
steps, locks, accents, ratchets, LFOs, song mode, CORRUPT and the 16 project slots work the same way. What differs:

<img src="screens/grid_bass.png" width="240" alt="BASS grid"> <img src="screens/grid_drone.png" width="240" alt="DRONE grid">

| Control | Here |
|---|---|
| **Black keys 1-3** | BASS, LEAD, DRONE |
| **Black keys 4-8** | The DRONE's stack: FIFTH, OCTAVE, MINOR, SUS, DREAD. With a DRONE step held, for that note only |
| **Hold a step + main encoder** | The note's length, 1 to 31 steps, or HELD until the next note |
| **Grid knobs** | K1 drive, K2 cutoff, K3 decay (DRONE: release), K4 tune |
| **STOP** | Notes let go and the tail rings out. A second MIDI Stop empties the TANK |

The lane under the grid shows how far the duck pushes the sound down, step by step.

## The tracks (ENV)

- **BASS:** a wave with FM and a sub, a resonant filter, two envelopes, GRIT, DIRT.
- **LEAD:** two oscillators, a wavefolder with its own envelope, filter, DIRT.
- **DRONE:** four FM layers in a stack. SPREAD sets them apart, DRIFT detunes them slowly, MOTION makes them breathe
  (RATE in Hz, DEPTH, BREATH for air, SWAY for movement side to side).
- **DUCK>CUT** on every FILTER page: the duck closes the filter as well.
- **SEND:** chorus, TANK, how much the track ducks, accent.

## Effects (FX)

<img src="screens/tank.png" width="240" alt="TANK"> <img src="screens/node.png" width="240" alt="NODE"> <img src="screens/duck.png" width="240" alt="DUCK">

- **TANK:** DENSE goes from plain echoes to a smear. REGEN is the feedback: past 100% the tail feeds itself and stays in
  bounds. TIME is 7 to 97 ms a pass. TONE makes each pass darker or thinner.
- **NODE:** what happens inside the loop. DRIVE, the kind (CLEAN, GRIT, FOLD, RUST), WANDER, and SINK: below 0 the tail
  falls by octaves, above 0 it climbs.
- **DUCK:** FROM is AUTO (CUdGEL's KICK when it is heard, else every beat), BEAT, one of CUdGEL's tracks, or ANY.

HOME has the TANK's DRIVE, REGEN and SINK on K1-K3 (UNDERTOW).

## Held moves

| Hold | Here | On CUdGEL the same key is |
|---|---|---|
| Black 9 | **BLOOM:** the tail grows | SWARM |
| Black 10 | **ENTOMB:** the tail freezes | RELAPSE |
| Black 11 | **DROWN:** the whole mix goes into the TANK | RUPTURE |
| LFO | **DESCENT:** the tail falls by octaves | POSSESSED |

Tap SEQ on the grid to sequence the first three.

## With CUdGEL (GLO twice: LINK)

<img src="screens/link.png" width="240" alt="LINK">

Connect the two with a USB-C data cable, then on CUdGEL hold EDIT and press GLO. Both run on their batteries.
K1-K4 choose what to follow: its clock and transport, its patterns, which track ducks, its held moves.

The demo here is written to CUdGEL's demo, pattern for pattern. Mute CUdGEL's BASS and 2OSC to leave the room.

It also takes MIDI from anything else: clock, Start, Stop, Program Change, and notes on channels 1-3 for BASS, LEAD, DRONE.
