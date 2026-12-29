# CUdGEL

*by VoXTECH*

**CUdGEL turns the M-VAVE FM-1 into an industrial drum machine, and
[IKLwA](https://github.com/voxmnemonic/iklwa) turns a second one into the synth
that plays with it.** Both are free firmware you install over USB.

<a href="https://github.com/voxmnemonic/iklwa"><img src="docs/companions.png" width="720" alt="The Magic Maker of CUdGEL, the drums, and She Who Weeps of IKLwA, the synth, linked over Bluetooth"></a>

[![Latest release](https://img.shields.io/github/v/release/voxmnemonic/CUdGEL?include_prereleases&label=latest%20firmware&color=eb1e28)](https://github.com/voxmnemonic/CUdGEL/releases/latest)
[![Build firmware](https://github.com/voxmnemonic/CUdGEL/actions/workflows/build.yml/badge.svg)](https://github.com/voxmnemonic/CUdGEL/actions/workflows/build.yml)
[![License: GPL-3.0](https://img.shields.io/badge/license-GPL--3.0-blue)](LICENSE.md)

## Two FM-1s, one band

Put CUdGEL on one FM-1 and [IKLwA](https://github.com/voxmnemonic/iklwa) on
another. They link over Bluetooth, with no cable between them, and CUdGEL leads:

- **In time.** Press PLAY on CUdGEL and both start. IKLwA follows the tempo and changes pattern on the same bar.
- **The drums push the synth.** CUdGEL's kick can duck IKLwA's sound.
- **Punch-ins on one box or both.** Each IKLwA project chooses.
- **Two songs made for the pair.** BLACK MOTOR and GRAVE WEIGHT are built into both.
- **The characters talk.** Open HOME on both, and the Magic Maker and She Who Weeps answer each other.
- **One set of habits.** The same buttons open the same kind of page on both.

<img src="docs/screens/talk.png" width="240" alt="CUdGEL's HOME while linked: the Magic Maker says SISTER. I KNOW YOUR REVERB."> <img src="https://raw.githubusercontent.com/voxmnemonic/iklwa/main/docs/screens/talk.png" width="240" alt="IKLwA's HOME while linked: She Who Weeps says I CAN HEAR YOU THROUGH THE WATER.">

**To link them:** put the latest release on both and switch them on, with no phone or
computer connected to IKLwA over Bluetooth. Hold **EDIT** and press **GLO** on CUdGEL, and
wait for LINKED. [More about the link](docs/HOW-TO-PLAY.md#play-with-a-second-fm-1).

**Only one FM-1?** CUdGEL is a complete drum machine by itself.

## Start here

1. **[Try it in your browser](https://joakimeriksson.github.io/fm1-emu/?package=https://raw.githubusercontent.com/voxmnemonic/CUdGEL/firmware/CUdGEL-FM1-v1.fwsc&name=CUdGEL&mhz=200).** You don't need an FM-1.
2. **[Download the firmware](https://github.com/voxmnemonic/CUdGEL/releases/latest).** Get the `.fwsc` file under *Assets*.
3. **[Install it](#install-it).** It takes about ten minutes.
4. **[Learn to play it](docs/HOW-TO-PLAY.md#first-five-minutes).** You'll have a beat going in five.

> [!WARNING]
> CUdGEL **has not been confirmed on every FM-1 hardware revision**, and you
> install it at your own risk. Make the full backup in step 4 below first. It's
> your way back.

## Install it

You need an FM-1, a USB **data** cable (some cables only charge) and a Windows,
macOS or Linux computer.

1. Get **[M-Flasher](https://jvitkauskas.github.io/m-apps/flasher/)**, a free app that puts firmware on the FM-1. It's made by the community, not by M-VAVE. Your computer may ask you to confirm the first time you open it; the [install guide](docs/INSTALL.md#2-install-and-open-m-flasher) shows how.
2. Plug the FM-1 straight into the computer, without a hub, and switch it on.
3. In M-Flasher, click **DOWNLOAD MODE**.
4. **Back up:** click **BACKUP FULL FLASH**, then **SAVE FULL BACKUP**. Keep that file.
5. **Install:** click **FLASH FIRMWARE → CHOOSE FILE** and pick the CUdGEL `.fwsc`. Click **REVIEW & FLASH**, then **WRITE … SECTORS**. Don't unplug until it's done.
6. Unplug the FM-1 and switch it off and on. When the grid appears, press **PLAY**.

Stuck? The **[install guide](docs/INSTALL.md)** has every step in detail, and [fixes for common problems](docs/INSTALL.md#troubleshooting).

**Want the original firmware back?** Restore your backup in M-Flasher, or install M-VAVE's own firmware. [Here's how](docs/INSTALL.md#going-back-to-stock).

## Before you install

- **Installing replaces M-VAVE's firmware.** CUdGEL also saves its projects where your stock samples are kept, so it overwrites some of them. Your full backup brings everything back.
- **Nothing saves by itself.** Save your project before you switch off.
- **Newer FM-1s**, with the M-VAVE logo on the front, use a different memory chip. If you have one, please [tell us how it goes](https://github.com/voxmnemonic/CUdGEL/issues).

## What you can do with it

<img src="docs/screens/grid.png" width="200" alt="The grid: one track and its 16 steps"> <img src="docs/screens/sound.png" width="200" alt="PIPE's METAL page with its live picture"> <img src="docs/screens/mixer.png" width="200" alt="The mixer: a row of cudgels, one a track"> <img src="docs/screens/punch.png" width="200" alt="The punch-in lane">

- **Build beats** on eight tracks: kick, snare, two hats, tom, stomp, and two tracks of struck metal that play notes.
- **Give every pattern its own sound.** Each project has 16 patterns of up to 64 steps, and a song mode to chain them.
- **Shape everything:** six kinds of distortion, chorus, delay, gated reverb, and two LFOs on every track.
- **Wreck it live.** Hold a key to stutter, distort or shatter the beat. Let go and it comes back in time.
- **Start from something.** Three stock projects are built in.
- **Sync it** to other gear with MIDI clock.

**[How to play CUdGEL](docs/HOW-TO-PLAY.md)** explains it all.

## Need help?

Open an [issue](https://github.com/voxmnemonic/CUdGEL/issues) and say which FM-1
you have, the name of the firmware file, and what you saw on the screen.

Already using CUdGEL? See [how to update](docs/INSTALL.md#updating-to-a-newer-cudgel) and the [changelog](CHANGELOG.md). To build it yourself, see [docs/BUILDING.md](docs/BUILDING.md).

## License

CUdGEL is Copyright (C) 2026 Vox (VoXTECH), under GPL-3.0-only WITH the FM1
SDK linking exception, matching fm1_open ([LICENSE.md](LICENSE.md)). What
comes from where: [LICENSING.md](LICENSING.md). M-VAVE's binary SDK keeps its own terms (fm1_open's
`THIRD_PARTY.md`, included with every release). Source for every release is
the tagged commit in this repo.

Not affiliated with or endorsed by M-VAVE. M-Flasher is a separate project by
Julius Vitkauskas; the FM-1 emulator is by Joakim Eriksson.
