# Changelog

Each release's section here becomes its GitHub Release notes. Add each
change under `## Unreleased` as it is merged; when cutting a release, rename
that heading to the version (`## v1.0.1`) and start a new empty one above it
(see docs/BUILDING.md).

## Unreleased

- **A massive 808 kick.** A deep, clean thump with a long tail, loud enough to lead the mix: it no longer goes through the master distortion
  with everything else, and the rest of the mix dips under it. DUCK on its SEND page sets how far.
- **Distort it if you like:** DRIVE on its DIRT page comes last and starts at 0. The low end stays clean underneath, and LOW (PAN before) sets how much of it you hear.
- BOOM (SUB before) adds a tone an octave up for small speakers, and RUMBLE (CHORUS before) a dark tail that fills the gaps between hits.
- The stock projects and new projects have the new kick. **Your own projects sound the same** until you turn up the kick's DUCK; if you had
  turned it up before, when it did nothing, that kick changes now. Turn it back to 0 for the old sound.
- **Four new stock projects, ten patterns, 64 steps long on every track.** SLOW HAMMER (112 BPM) and TAR ENGINE (100) are dark ambient:
  muted drums far away, bowls, gongs and breath, with most tracks silent. COLD FURNACE (92) and DEAD WEIGHT (80) are BLACK MOTOR, slower
  and sparser. They take the place of GRAVE WEIGHT and IRON LITURGY. BLACK MOTOR's patterns stay as they were.
  IKLwA has the other half of each, under the same name. If you want to keep one of the old ones, save it to a slot before you update.
- Projects are saved as in v1.4.0 to v1.9.2. Projects from test builds older than v1.0.0 no longer load.

## v1.9.2

- **A fresh project in two presses:** hold EDIT and press SAVE twice, on any page. It opens on an empty grid with a random brooding name,
  like VOX LITANY. Tap SAVE twice to keep it in your first empty slot. NEW on the FILES page names it too.
- **Heavy moments click less:** with POSSESSED or several punch-ins held, short pieces of sound could be thrown away although they were
  ready in time.
- **A power cut while you save can't lose a project any more.** Before, one at the wrong moment could take the slot's old project and the
  new one with it.
- **Fixed: a project that would not load again.** With a long song open, loading another project and adding a song entry could spoil
  the new project's save.
- **Loading a project ends SOLO.** The last project's mutes no longer come back with it.
- **A pattern change under your fingers is safe:** a step you hold, or CORRUPT's undo, no longer changes the pattern that comes in.
- **EDIT + OCT+ on pattern 16** says LAST PATTERN. It used to copy over pattern 1.
- Projects are saved as in v1.4.0 to v1.9.1, so you can go back and forth.

## v1.9.1

- **The Magic Maker has a new story:** he is a keeper of time with dark secrets. His talk with IKLwA's She Who Weeps is rewritten, and so are
  a few of his own lines. Update both boxes together, or their answers won't match.
- Nothing sounds different. Projects are saved as in v1.4.0 to v1.9.0, so you can go back and forth.

## v1.9.0

- **The mixer is a row of cudgels:** one a track, as tall as it is loud. They fill with the sound, jump on every hit, and a muted track is only an outline. The knobs are the same.
- **The sigil cut into the Magic Maker's face** is now Vox's own.
- **HOME says AWAITING DESCENT** when the box has been stopped for two minutes, where it used to say Z Z Z.
- **The Magic Maker's other faces stay up longer** on HOME: three seconds each, where it was one.
- Projects are saved as in v1.4.0 to v1.8.0, so you can go back and forth.

## v1.8.0

- **The FX pages show what they do:** a big moving picture across each page, as on IKLwA, with the four knobs under it. The delay shows its echoes, the reverb is a hall that darkens as it rings, and M.DIRT draws what it does to a wave.
- **The Magic Maker is redrawn:** a hood and a face engraved in fine lines, lit from the side. The kick lights him from below and ripples through him, he turns to the light when She Who Weeps talks, and his other faces are redrawn too. His new eyes watch from the sound, effect and CORRUPT pages.
- **REC now lights like PLAY:** dark until you press it, lit while it is on.
- When linked to IKLwA, your punch-ins can stay on the drums. The switch is on IKLwA v1.4.0: LINK page, K4.
- Projects are saved as in v1.4.0 to v1.7.0, so you can go back and forth.

## v1.7.0

- **Easier to find your way in the dark:** every button is now lit, and the one in use goes dark: the page you are on, REC while it records, EDIT while the keys play notes. PLAY is the other way round: dark until you press it, lit while it runs. The white and black keys light as before.
- IKLwA v1.3.0 lights its buttons the same way.
- Projects are saved as in v1.4.0 to v1.6.0, so you can go back and forth.

## v1.6.0

- **The stock projects are at the top of Files,** as S1 to S3, above your 16 slots. They are always there: a save can no longer hide one. Saving on one moves you to your first empty slot, and SAVE again saves there. Your own projects stay in the slots they are in.
- IKLwA v1.2.0 lists its stock projects the same way: BLACK MOTOR and GRAVE WEIGHT, made to play together, are S1 and S2 on both.
- Projects are saved as in v1.4.0 and v1.5.0, so you can go back and forth.

## v1.5.0

- **Play with a second FM-1:** hold EDIT and press GLO to lead an FM-1 running IKLwA over Bluetooth. It follows CUdGEL's tempo, start, stop and patterns, and the drums can duck its sound. Use [IKLwA v1.1.0](https://github.com/voxmnemonic/iklwa-fm1/releases) or newer: it finds its place again after Bluetooth drops out for a moment.
- While linked to an FM-1 with IKLwA, the Magic Maker and IKLwA's She Who Weeps talk to each other, taking turns.
- A shorter, simpler guide for first-time players, with tips at the end.
- Projects are saved as in v1.4.0, so you can go back and forth between the two.

## v1.4.0

- **PIPE and SLAB: struck metal** in place of the two synths (BASS and 2OSC). A thump, a noise burst or a click hits a bank of tuned resonators: pipe, bar, sheet, girder or bell. They play step notes in the key and scale, and long RING times really ring.
- **SHATTER:** hold FX and tap a track's black key. The track's next hit is caught and repeated, shorter, coarser and lower each time, until you let go of the key. Hold several to break them together. Its settings are the new sixth FX page, and like the other effects each pattern has its own.
- Fixed: a locked step's sound could change while it was still ringing, when another track's locked step came along.
- Projects from v1.3.0 and older load: drums, patterns and mix are unchanged, and the two synth tracks keep their notes, tuning, level, pan and sends but become metal. **Projects saved with this version don't open in v1.3.0 or older**, so back up first if you may go back.
- The words at startup are spoken by a small bluebird, the same one as in IKLwA. It lands on a branch once the title has bled away, and its beak moves as the words are typed. The startup is 3 seconds longer; any key still skips it.
- The KEYS page no longer holds notes open (there is nothing left to hold): a key strikes.
- **New stock patterns: faster, harder, heavier.** All of them are rewritten for struck metal: clipped kicks, folded bass on TOM, girders and sheet metal instead of tunes, and noise. IRON LITURGY goes from 90 to 155 BPM, still with eight patterns, and each now has its own sound. The old IRON LITURGY is gone from the firmware; a copy you saved in a slot stays as it is, and plays as metal like any older project.
- **Two stock projects to play with IKLwA,** the synth: **BLACK MOTOR** at 147 BPM with three patterns and **GRAVE WEIGHT** at 104 BPM with two. IKLwA has projects of the same names in the same slots, with the same tempo, key and pattern numbers. They also stand on their own.
- The stock projects have slots of their own in Files: BLACK MOTOR in 12, GRAVE WEIGHT in 13 and IRON LITURGY in 14. Save over one if you like; clear the slot and it comes back. Anything you have already saved in those slots stays yours.
- A new FM-1 starts with BLACK MOTOR instead of IRON LITURGY.

## v1.3.0

- **TEETH**, a new sound for STMP that plays its own rhythm: one hit sets off about three seconds of metallic chattering in random bursts and gaps, never twice the same. Turn NZ.TYPE on STMP's NOISE page all the way up. It brings its own sound, and turning back down brings yours back.
- The unused FM voice from M-VAVE's fm1_open is gone from the firmware: no outside sounds are left in it.
- Every pattern has its own sound: all eight tracks, their LFOs, the mixer and the effects. Everything changes at once on the pattern's first step, and EDIT + OCT+ copies the sound along with the pattern. Tempo, swing, key, scale and mutes stay with the project. Your projects still load and sound the same: each pattern starts with the project's sound. Saves are v13; an older CUdGEL can't load projects saved from this one on.
- The FM-1 no longer takes sample uploads, stock projects or DX7 voices from the M-VAVE workbench. CUdGEL never played them, and a sample upload would have erased your saves. Installing firmware works as before.
- LFOs and sound locks keep running while the FILES page is open.
- The guides cover every feature: a first five minutes, every knob on every page, all the button combos, the SELECT, ALGORITHM and PRESETS knobs, and what to expect when updating.

## v1.2.0

- Every sound (ENV) and FX page has a small live picture next to its name, drawn from its four knobs: hits, pitch drops, waveforms, the filter, envelopes, echoes, reverb tails and crush. DIRT and M.DIRT keep their curves.
- The sound (ENV) and FX banners show which page you are on as a number (4/9) instead of dots, so long names like FILTER and REVERB no longer run into them.

## v1.1.0

Not released on its own: v1.2.0 includes all of this.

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
