# Changelog

Each release's section here becomes its GitHub Release notes. Add each
change under `## Unreleased` as it is merged; when cutting a release, rename
that heading to the version (`## v1.0.1`) and start a new empty one above it
(see docs/BUILDING.md).

## Unreleased

- **Link:** hold EDIT and press GLO to make CUdGEL's USB-C port drive a second FM-1 (or another USB-MIDI instrument that has its own power) with one USB-C cable. It sends MIDI clock, Start and Stop, the pattern number ahead of each change (Program Change, so the other one changes on the same bar), every drum hit as a note for sidechain ducking, and the performance moves. It is off at every start-up; to use the port with a computer again, switch the FM-1 off and on.
- While linked to an FM-1 with IKLwA, the Magic Maker and IKLwA's She Who Weeps talk to each other, taking turns.
- The FM-1 now refuses M-VAVE's project-editor messages (stock projects and DX7 voices). They only ever edited the stock instrument, which CUdGEL doesn't play. Updating and going back to stock work as before.

## v1.2.0

- Every sound (ENV) and FX page has a small live picture next to its name, drawn from its four knobs: hits, pitch drops, waveforms, the filter, envelopes, echoes, reverb tails and crush. DIRT and M.DIRT keep their curves.
- The sound (ENV) and FX banners show which page you are on as a number (4/9) instead of dots, so long names like FILTER and REVERB no longer run into them.

## v1.1.0

- The FM-1 now identifies itself as CUdGEL (update identity `FM-1_8410100`) instead of as M-VAVE's stock open firmware, so flashing tools can tell them apart. The boot screen shows the version.
- NEW PROJECT starts from a clean kit: no effect sends, ducking, crush or master dirt, light soft drive, a plain two-saw 2OSC and a gentler BASS.
- The main encoder turns the pages on the sound (ENV) and FX screens, alongside ENV/FX and OCT+/−.
- MIDI clock: the sequencer follows incoming clock, step for step, and TEMPO takes its rate. Swing still applies.
- MIDI Program Change 0–15 picks pattern 1–16 (at the end of the bar while playing).
- Punch-in lane: tap SEQ on the grid for a bar of SWARM, RELAPSE and RUPTURE steps per pattern. A punch key picks the row, white keys set its steps. Saves are v12; older ones load with an empty lane.

## v1.0.0

The first public release.

- 8 tracks: FM drums (KICK, SNAR, HATC, HATO, TOM, STMP) with six distortion types and bitcrush, a subtractive BASS synth, and 2OSC, a two-oscillator synth with a wavefolder.
- 16 patterns, up to 64 steps per track with independent lengths; accents, ratchets, step notes in 9 scales, 16 parameter locks per pattern.
- Step copy (hold a step, tap others), mute (EDIT + black key), solo (ARP + black key), clear track with undo.
- Two tempo-synced LFOs per track on any sound setting.
- Chorus, ping-pong delay, gated reverb and master distortion.
- Performance moves: SWARM, RELAPSE, RUPTURE, POSSESSED. A KEYS page to play and record in a scale. CORRUPT to mangle a track one key at a time.
- Song mode (64 entries), 16 named project slots, MIDI note and Start/Stop input.
- Black-on-red screens, one thing at a time, in big type.
- BLuDGEON on the HOME screen: drive, crush and snarl for the whole mix, and the Magic Maker reacts as they rise.
- A battery icon on every page.
- The boot: CUdGEL bleeds away, then types out the creed.
- Demo project IRON LITURGY: industrial EBM at 90 BPM in E phrygian, 8 patterns, LFOs and a song. NEW PROJECT starts empty.

Known limits: no external MIDI clock sync yet. Uploading samples with the
M-VAVE workbench overwrites CUdGEL's saves.
