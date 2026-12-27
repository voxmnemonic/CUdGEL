# CUdGEL

*by VoXTECH*

**Industrial drum machine firmware for the M-VAVE FM-1.**

Eight overdriven tracks, a 64-step polymetric sequencer, LFOs, song mode,
chorus / delay / gated reverb, and a black-on-red screen that shows one
thing at a time in type big enough to read on the FM-1's little display.
Built on M-VAVE's official open SDK (fm1_open V14).

<img src="docs/screens/grid.png" width="200" alt="The grid: one track and its 16 steps"> <img src="docs/screens/sound.png" width="200" alt="PIPE's METAL page with its live picture"> <img src="docs/screens/punch.png" width="200" alt="The punch-in lane"> <img src="docs/screens/home.png" width="200" alt="The Magic Maker on the HOME screen">

[![Latest release](https://img.shields.io/github/v/release/voxmnemonic/CUdGEL?include_prereleases&label=latest%20firmware&color=eb1e28)](https://github.com/voxmnemonic/CUdGEL/releases/latest)
[![Build firmware](https://github.com/voxmnemonic/CUdGEL/actions/workflows/build.yml/badge.svg)](https://github.com/voxmnemonic/CUdGEL/actions/workflows/build.yml)
[![License: GPL-3.0](https://img.shields.io/badge/license-GPL--3.0-blue)](LICENSE.md)

---

## Get it

| | |
|---|---|
| **Download the firmware** | Go to **[Releases → Latest](https://github.com/voxmnemonic/CUdGEL/releases/latest)** and download the `.fwsc` file under *Assets*. |
| **Try it first, no FM-1 needed** | [Run it in the FM-1 browser emulator](https://joakimeriksson.github.io/fm1-emu/?package=https://raw.githubusercontent.com/voxmnemonic/CUdGEL/firmware/CUdGEL-FM1-v1.fwsc&name=CUdGEL&mhz=200) (latest build from `main`) |
| **Learn to play it** | [How to play CUdGEL](docs/HOW-TO-PLAY.md) |
| **Bleeding edge** | Every push to `main` also lands on the [`firmware` branch](https://github.com/voxmnemonic/CUdGEL/tree/firmware). Untested between releases. |

> [!WARNING]
> CUdGEL runs in the FM-1 emulator but **has not yet been confirmed on
> every FM-1 hardware revision**. Back up your FM-1 before you flash (M-Flasher
> does this in one click, below) and keep M-VAVE's stock firmware handy.
> Flashing custom firmware is at your own risk.

## New since v1.0.0

All of this is in the [latest release](https://github.com/voxmnemonic/CUdGEL/releases/latest). The links go to the instructions.

**v1.4.0**

- **[PIPE and SLAB](docs/HOW-TO-PLAY.md#struck-metal-pipe-and-slab):** struck metal in place of the two synths. Pipes, bars, sheets, girders and bells that ring in the key and scale.
- **[SHATTER](docs/HOW-TO-PLAY.md#playing-live):** hold FX and tap a track's black key, and its next hit breaks into shorter, coarser, lower repeats until you let go.
- **New stock patterns:** IRON LITURGY rewritten at 155 BPM, plus BLACK MOTOR and GRAVE WEIGHT, which also play together with IKLwA.

**v1.3.0**

- **[A sound for every pattern](docs/HOW-TO-PLAY.md#a-sound-for-every-pattern):** all eight tracks, their LFOs, the mixer and the effects belong to the pattern and change with it.
- **[TEETH](docs/HOW-TO-PLAY.md#teeth):** a STMP sound that plays its own rhythm. One hit sets off about three seconds of metallic chattering, never twice the same.

**v1.1.0 and v1.2.0**

- **[Punch-in lane](docs/HOW-TO-PLAY.md#the-punch-in-lane):** tap SEQ on the grid to sequence SWARM, RELAPSE and RUPTURE, one bar per pattern.
- **[MIDI clock](docs/HOW-TO-PLAY.md#midi):** CUdGEL follows incoming clock step for step, and Program Change picks the pattern.
- **[Live pictures](docs/HOW-TO-PLAY.md#shaping-sounds-env):** every sound and effect page draws what its four knobs are doing.
- **Faster page turning:** SELECT goes through the sound and effect pages, and the banner shows where you are (3/9).
- **[A clean start](docs/HOW-TO-PLAY.md#saving-save):** NEW PROJECT gives you a dry kit without the heavy distortion.
- **Its own identity:** the boot screen shows the version, and flashing tools can tell CUdGEL from M-VAVE's firmware.

Already on CUdGEL? See [updating](docs/INSTALL.md#updating-to-a-newer-cudgel). Every change is in the [changelog](CHANGELOG.md).

## Install it with M-Flasher

[M-Flasher](https://jvitkauskas.github.io/m-apps/flasher/) is a free,
community-made flasher for Windows, macOS and Linux. It backs up the FM-1,
checks a firmware file is for your model before writing, and verifies every
write. It's unofficial and not made by M-VAVE.

1. **Get M-Flasher** from its [download page](https://jvitkauskas.github.io/m-apps/flasher/).
   It's unsigned, so the first launch needs one extra OK:
   - Windows: unzip, run `M-Flasher.exe`, and if SmartScreen warns, click **More info → Run anyway**.
   - macOS: drag it to Applications, then **System Settings → Privacy & Security → Open Anyway**.
   - Linux: install the `.deb` / `.rpm` (or unpack the `.tar.gz`) and run it as yourself, not with `sudo`.
2. **Download CUdGEL**: the `.fwsc` from [the latest release](https://github.com/voxmnemonic/CUdGEL/releases/latest).
3. **Connect the FM-1** with a USB **data** cable, straight into the computer (no hub), and switch it on.
4. **Enter download mode:** click **DOWNLOAD MODE** in M-Flasher.
   (If you've installed m-bootloader, you can instead hold **REC** while powering on.)
5. **Back up first:** click **BACKUP FULL FLASH**, then **SAVE FULL BACKUP**.
   Backups go to *Documents → M-Flasher → backups*. Keep this file: it's your way back.
6. **Flash:** click **FLASH FIRMWARE → CHOOSE FILE**, pick the CUdGEL `.fwsc`,
   click **REVIEW & FLASH**, check the summary, then **WRITE … SECTORS**.
   Don't unplug until it says it's done.
7. **Restart:** unplug the FM-1, power it off and on. When the boot title bleeds
   away, you're in. Press **PLAY**, then try the [first five minutes](docs/HOW-TO-PLAY.md#first-five-minutes).

Step-by-step with troubleshooting: **[docs/INSTALL.md](docs/INSTALL.md)**.

### Going back to stock

- **Restore your backup:** M-Flasher → **RESTORE FULL FLASH**, pick the backup, **REVIEW & RESTORE**, **WRITE … SECTORS**.
- **Or flash M-VAVE's firmware:** download the official `.fwsc` from [m-vave.com](https://www.m-vave.com/product?id=fm-1) and flash it the same way as above.

CUdGEL keeps the stock update protocol, so M-Flasher's **DOWNLOAD MODE**
and M-VAVE's own [workbench](https://open.m-vave.com/fm1-workbench) can always
reach it.

## What's in it

- **8 tracks:** KICK, SNAR, PIPE, HATC, HATO, TOM, SLAB, STMP.
  - Drums are FM voices with pitch sweep, noise layer, click, and six distortion types (SOFT, HARD, FOLD, RECT, FUZZ, RASP) plus bitcrush.
  - **PIPE** and **SLAB** are struck metal: a thump or noise burst into a bank of tuned resonators (pipe, bar, sheet, girder, bell).
  - **STMP** can switch to **TEETH**, which chatters on by itself in random bursts.
- **Sequencer:** 16 patterns, each with its own sound and effects that change with it, up to 64 steps per track, every track its own length. Accents, ratchets, step notes in 9 scales, 16 parameter locks per pattern, step copy, mute and solo.
- **Effects:** chorus, ping-pong delay, gated reverb, master distortion.
- **Live pictures** on every sound and effect page that follow the knobs as you turn them.
- **Two tempo-synced LFOs per track**, on any sound setting, five shapes.
- **BLuDGEON** on the HOME screen: three knobs (drive, crush, snarl) that distort the whole mix while the Magic Maker tears apart.
- **Performance:** SWARM, RELAPSE, RUPTURE and POSSESSED (a crawling beat repeat), held by hand or sequenced from a punch-in lane in each pattern; SHATTER, which catches a track's hit and breaks it up while you hold it; a playable KEYS page with recording; CORRUPT, which mangles a track one key at a time and undoes with the same key.
- **Song mode** (up to 64 entries) and **16 named project slots**.
- **MIDI in:** follows MIDI clock; Start / Continue / Stop drive the transport; Program Change 0–15 picks the pattern; notes 36–43 play tracks 1–8.
- **Link:** over Bluetooth, CUdGEL is the main box for a second FM-1 running IKLwA: clock, transport, pattern changes and every hit for ducking.
- **Three stock projects,** hard industrial in locrian. BLACK MOTOR (147 BPM, 3 patterns) and GRAVE WEIGHT (104 BPM, 2 patterns) pair up with the projects of the same names on IKLwA, the synth sibling. IRON LITURGY (155 BPM) has 8 patterns, each with its own sound, that show off locks, ratchets, polymeter, struck metal, the punch-in lane and LFOs (IRON LITURGY, FLESH MACHINE, PISTON, CATHEDRAL OF RUST, SIGIL, HYMN, BLOODLETTING, LAST RITES), plus a song. NEW PROJECT starts empty, with a clean, dry kit.

Full controls: **[docs/HOW-TO-PLAY.md](docs/HOW-TO-PLAY.md)**.

## Good to know

- **Your stock samples and projects:** CUdGEL keeps its saves in the stock sample area, so saving overwrites part of it. The full-flash backup in step 5 brings everything back.
- **The M-VAVE workbench can't upload samples or edit stock projects** while CUdGEL is installed. CUdGEL never plays them, and its saves are in the samples' place.
- **Nothing autosaves.** Press SAVE before you power off.
- **Newer FM-1 units** (M-VAVE logo on the front) use a different flash chip. If yours is one, please [report how it goes](https://github.com/voxmnemonic/CUdGEL/issues).

## Problems, ideas, recordings

Open an [issue](https://github.com/voxmnemonic/CUdGEL/issues). Include
your FM-1 revision, the firmware file name, and what you saw on screen.

## For developers

Building from source, the CI pipeline, tests and how releases are cut:
**[docs/BUILDING.md](docs/BUILDING.md)**.

## License

CUdGEL is Copyright (C) 2026 Vox (VoXTECH), under GPL-3.0-only WITH the FM1
SDK linking exception, matching fm1_open ([LICENSE.md](LICENSE.md)). What
comes from where: [LICENSING.md](LICENSING.md). M-VAVE's binary SDK keeps its own terms (fm1_open's
`THIRD_PARTY.md`, included with every release). Source for every release is
the tagged commit in this repo.

Not affiliated with or endorsed by M-VAVE. M-Flasher is a separate project by
Julius Vitkauskas; the FM-1 emulator is by Joakim Eriksson.
