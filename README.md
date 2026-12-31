# CUdGEL

*by VoXTECH*

**An industrial drum machine for the M-VAVE FM-1. Eight tracks of distortion and struck metal, black on red, and
something in a hood that keeps the time.**

<a href="https://github.com/voxmnemonic/iklwa"><img src="docs/companions.png" width="720" alt="The Magic Maker of CUdGEL, the drums, and She Who Weeps of IKLwA, the synth, linked over Bluetooth"></a>

He is the Magic Maker, the keeper of time. He has counted every hour there is, and he will not say what he buried in some of them.
Somewhere under the water is his sister, She Who Weeps: [IKLwA](https://github.com/voxmnemonic/iklwa), the synth, for a second FM-1.
She drinks in the world's pain and makes beautiful, deranged art of it. Put them in the same room and they find each other.

[![Latest release](https://img.shields.io/github/v/release/voxmnemonic/CUdGEL?include_prereleases&label=latest%20firmware&color=eb1e28)](https://github.com/voxmnemonic/CUdGEL/releases/latest)
[![Build firmware](https://github.com/voxmnemonic/CUdGEL/actions/workflows/build.yml/badge.svg)](https://github.com/voxmnemonic/CUdGEL/actions/workflows/build.yml)
[![License: GPL-3.0](https://img.shields.io/badge/license-GPL--3.0-blue)](LICENSE.md)

<img src="docs/art/door.png" width="100%" alt="EVERY LOOP IS A DOOR. SOME OPEN INWARD.">

## Cosmically intertwined

Two FM-1s. CUdGEL on one, [IKLwA](https://github.com/voxmnemonic/iklwa) on the other. They link over Bluetooth, with no
cable between them. He keeps the time. She fills it.

- **One clock.** Press PLAY on CUdGEL and they wake together: same tempo, new patterns on the same bar.
- **His pulse, her tide.** CUdGEL's kick can duck IKLwA, so the synth ebbs and swells around the beat.
- **One gesture, or two.** Your punch-ins stay on the drums, or play on both boxes. Each IKLwA project chooses.
- **Five songs were written for them both.** BLACK MOTOR and four slower ones are already inside.
- **They talk.** Leave HOME open on both and watch. You are not part of the conversation.

<img src="docs/screens/talk.png" width="240" alt="CUdGEL's HOME while linked: the Magic Maker says SISTER. WHAT DID THE WORLD BRING?"> <img src="https://raw.githubusercontent.com/voxmnemonic/iklwa/main/docs/screens/talk.png" width="240" alt="IKLwA's HOME while linked: She Who Weeps says I CAN HEAR YOUR CLOCKS UNDER WATER.">

> **HIM:** SISTER. WHAT DID THE WORLD BRING?<br>
> **HER:** ALL OF ITS PAIN. I MADE IT SING.<br>
> **HER:** I CAN HEAR YOUR CLOCKS UNDER WATER.<br>
> **HIM:** GOOD. I LEFT THEM ON FOR YOU.

**To join them:** put the latest release on both and switch them on, with no phone or computer connected to IKLwA over
Bluetooth. Hold **EDIT** and press **GLO** on CUdGEL, and wait for LINKED. [More about the link](docs/HOW-TO-PLAY.md#play-with-a-second-fm-1).

**Only one FM-1?** He has kept time alone before. CUdGEL is a complete drum machine by itself.

<img src="docs/art/wake.png" width="100%" alt="WAKE THE MACHINE.">

## Wake the machine

1. **[Try it in your browser](https://joakimeriksson.github.io/fm1-emu/?package=https://raw.githubusercontent.com/voxmnemonic/CUdGEL/firmware/CUdGEL-FM1-v1.fwsc&name=CUdGEL&mhz=200).** You don't need an FM-1.
2. **[Download the firmware](https://github.com/voxmnemonic/CUdGEL/releases/latest).** Get the `.fwsc` file under *Assets*.
3. **[Install it](#install-it).** It takes about ten minutes.
4. **[Learn to play it](docs/HOW-TO-PLAY.md#first-five-minutes).** You'll have a beat going in five.

> [!WARNING]
> CUdGEL **has not been confirmed on every FM-1 hardware revision**, and you
> install it at your own risk. Make the full backup in step 4 below first. It's
> your way back.

<img src="docs/art/answers.png" width="100%" alt="TURN IT UP UNTIL THE ROOM ANSWERS.">

## What's under the hood

<img src="docs/screens/grid.png" width="200" alt="The grid: one track and its 16 steps"> <img src="docs/screens/sound.png" width="200" alt="PIPE's METAL page with its live picture"> <img src="docs/screens/mixer.png" width="200" alt="The mixer: a row of cudgels, one a track"> <img src="docs/screens/possessed.png" width="200" alt="POSSESSED: the screen torn apart while the beat is">

- **Eight things to hit:** kick, snare, two hats, tom, stomp, and two tracks of struck metal, a pipe and a slab, that play notes.
- **A different kit for every pattern.** 16 patterns of up to 64 steps in a project, and a song mode to chain them until morning.
- **Six kinds of distortion.** Then chorus, delay, a gated reverb, and two LFOs crawling under every track.
- **Hold a key and it comes apart.** Stutter it, shatter it, let something else play it. Let go and it comes back in time.
- **Leave it to rot.** CORRUPT eats a track one key at a time. Touch the key again and it forgets.
- **Five stock projects,** already loud: BLACK MOTOR at 147 BPM, then slower and slower, down to DEAD WEIGHT at 80.
- **MIDI clock,** for the rest of the congregation.

**[How to play CUdGEL](docs/HOW-TO-PLAY.md)** tells you everything. Almost everything.

<img src="docs/art/keep.png" width="100%" alt="KEEP TIME. TIME WILL NOT KEEP YOU.">

## Install it

This part is plain, because it matters.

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

<img src="docs/art/remember.png" width="100%" alt="IT WILL REMEMBER.">

## Before you let him in

- **He takes the place of M-VAVE's firmware.** CUdGEL also saves its projects where your stock samples are kept, so it overwrites some of them. Your full backup brings everything back.
- **Nothing saves by itself.** Save your project before you switch off, or it is gone.
- **Newer FM-1s**, with the M-VAVE logo on the front, use a different memory chip. If you have one, please [tell us how it goes](https://github.com/voxmnemonic/CUdGEL/issues).

<img src="docs/art/listening.png" width="100%" alt="SOMETHING IN THE REVERB IS LISTENING.">

## If something goes wrong

Say it out loud in an [issue](https://github.com/voxmnemonic/CUdGEL/issues): which FM-1 you have, the name of the firmware
file, and what you saw on the screen.

Already his? See [how to update](docs/INSTALL.md#updating-to-a-newer-cudgel) and the [changelog](CHANGELOG.md). To build him yourself, see [docs/BUILDING.md](docs/BUILDING.md).

## License

CUdGEL is Copyright (C) 2026 Vox (VoXTECH), under GPL-3.0-only WITH the FM1
SDK linking exception, matching fm1_open ([LICENSE.md](LICENSE.md)). What
comes from where: [LICENSING.md](LICENSING.md). M-VAVE's binary SDK keeps its own terms (fm1_open's
`THIRD_PARTY.md`, included with every release). Source for every release is
the tagged commit in this repo.

Not affiliated with or endorsed by M-VAVE. M-Flasher is a separate project by
Julius Vitkauskas; the FM-1 emulator is by Joakim Eriksson.
