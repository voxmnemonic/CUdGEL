# Velvet Static

Industrial drum machine and synth firmware for the M-VAVE FM-1, built on
M-VAVE's official open SDK (fm1_open V14). Black type on flat red, one thing
per screen, in big letters you can read on the FM-1's small display.

**Download:** the latest firmware is `Velvet-Static-FM1-v1.fwsc` on the
[`firmware` branch](../../tree/firmware). That branch's README also has a
link to try it in the FM-1 emulator first.

**How to play it:** [docs/HOW-TO-PLAY.md](docs/HOW-TO-PLAY.md)

## What's in it

- 8 tracks: KICK, SNAR, BASS, HATC, HATO, TOM, 2OSC, STMP.
  - The drums are FM voices with a pitch sweep, noise layer, click and six distortion types (SOFT, HARD, FOLD, RECT, FUZZ, RASP) plus bitcrush.
  - BASS is a small subtractive synth: wave, resonant filter with its own envelope, and an amp envelope.
  - 2OSC is a two-oscillator synth with a wavefolder.
- 16 patterns, up to 64 steps per track, each track with its own length. Accents, ratchets, step notes in 9 scales, and 16 parameter locks per pattern.
- Chorus, ping-pong delay, gated reverb, master distortion. Each track can be sent to the effects or not.
- Two LFOs per track: any sound setting as the target, six shapes, tempo-synced rates from 8 bars to 1/8 (and 3, 5 and 7-step ones that drift against the bar).
- Performance: SWARM, RELAPSE, RUPTURE and POSSESSED (a crawling beat repeat), a playable KEYS page with recording, and CORRUPT, which mutates a track one key at a time, undoes it with the same key and restores it with key 16. Solo (ARP + track) and mute (EDIT + track).
- Song mode (up to 64 entries) and 16 project slots with names.
- The first start (and FILES key 5) loads STATIC MASS, a project with 8 demo patterns: EBM DRIVE, BLOWOUT, BOOM, FACTORY LINE, PISTON, RIVET GUN, FURNACE and CATHEDRAL OF RUST. A new project (FILES key 4) is DEAD AIR: the default sounds and nothing in it.

## Before you flash

Velvet Static runs in the FM-1 emulator. It has not been confirmed on real hardware yet, so keep a way back:

- Download M-VAVE's stock firmware (V16 from m-vave.com/download; V15 is on the Internet Archive).
- The M-VAVE workbench (open.m-vave.com/fm1-workbench) can restore the original V15.
- Saves live in the stock sample area. Uploading samples with the workbench while Velvet Static is installed wipes them.

## Layout

```
engine/     vs_engine.[ch]       sound, sequencer, effects, project state (fixed-point C)
            vs_tables.h          lookup tables (tools/gen_tables.py)
ui/         vs_ui.[ch]           panel logic: buttons, keys, knobs, pages
            vs_draw.h            every screen
            vs_gfx.[ch]          240x240 framebuffer, font, palette
firmware/   screen.c             FM-1 glue: flash storage, LCD, LEDs, MIDI
host/                            tests that run on a PC
web/                             browser preview (same C code, WebAssembly)
tools/      assemble_firmware.sh fm1_open (pinned) + these sources + patches
            run_tests.sh         all host checks
            build_web.sh         browser preview
docs/       HOW-TO-PLAY.md       the player's guide
```

## Building

GitHub Actions builds the firmware on every push to `main`
(`.github/workflows/build.yml`), using JieLi's 2.5.3 compiler from JieLi's
own server, and publishes it to the `firmware` branch and GitHub Pages. A
manual run on any other branch publishes to `firmware-preview` instead.

By hand, on Windows with the JieLi 2.5.3 toolchain:

```powershell
sh tools/assemble_firmware.sh build/fm1-velvet-static   # in WSL or Git Bash
cd build/fm1-velvet-static
./sdk/Build.ps1 -FirmwareOnly -Toolchain 'C:\JL\pi32'
```

`assemble_firmware.sh` clones fm1_open at commit `4c7496d` (V14), adds the
engine and UI under `app/velvet/`, replaces `app/screen.c`, routes audio
and MIDI to Velvet Static, trims the unused DX7 factory bank to one voice,
and sets the version string to `V01`. The stock update protocol stays, so
the M-VAVE workbench can still flash the FM-1 back.

Host tests (Linux or macOS, gcc and clang): `tools/run_tests.sh`. The
browser preview: `tools/build_web.sh`.

## Limits to keep in mind

- Flash is nearly full: the image must stay under 453,921 bytes, with about 4 KB left. Free something before adding a big feature.
- Integer and fixed-point maths only. A float in the audio interrupt froze the device.
- No external MIDI clock sync yet; MIDI Start/Stop and notes 36–43 (tracks 1–8) work.
- The update identity is still fm1_open's `FM-1_8000014`.

## License

GPL-3.0-only WITH the FM1 SDK linking exception, matching fm1_open.
M-VAVE's binary SDK keeps its own terms. Retain fm1_open's THIRD_PARTY.md
when distributing builds.
