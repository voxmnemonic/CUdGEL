# Building, testing and releasing CUdGEL

## Layout

```
engine/     vs_engine.[ch]       sound, sequencer, effects, project state (fixed-point C)
            vs_tables.h          lookup tables (tools/gen_tables.py)
ui/         vs_ui.[ch]           panel logic: buttons, keys, knobs, pages
            vs_draw.h            every screen
            vs_gfx.[ch]          240x240 framebuffer, font, palette
firmware/   screen.c             FM-1 glue: flash storage, LCD, LEDs, MIDI
            fm1_ble_link.h       the link: finds a second FM-1 over Bluetooth MIDI
host/                            tests that run on a PC
web/                             browser preview (same C code, WebAssembly)
tools/      assemble_firmware.sh fm1_open (pinned) + these sources + patches
            run_tests.sh         all host checks
            build_web.sh         browser preview
            doc_screens.sh       the pictures in the player's guide, README and hub card
            gen_tables.py        lookup tables
docs/       HOW-TO-PLAY.md       the player's guide
            INSTALL.md           flashing with M-Flasher
VERSION                          the version number, set only here
CHANGELOG.md                     player-facing changes, used as release notes
fmhub.json                       the listing for the FM-1 firmware hub; its picture is docs/hub-card.png, from tools/doc_screens.sh
```

## CI (`.github/workflows/build.yml`)

The firmware is built on GitHub's Windows runners with JieLi's 2.5.3
compiler, downloaded from JieLi's own server, checked against a fixed
SHA-256 and unpacked with innoextract (the installer never runs).

| Trigger | What gets published |
|---|---|
| Pull request | Nothing. Runs the host tests (`test` job, Linux) and a full firmware build, so a change that breaks a test or no longer fits in flash shows up red before it is merged. The build's summary shows the image size and bytes of flash left |
| Push to `main` | `CUdGEL-FM1-v1.fwsc` force-pushed to the `firmware` branch (with an emulator link in its README), and GitHub Pages if enabled (*Settings → Pages → Source: GitHub Actions*) |
| Manual run (*Actions → Build firmware → Run workflow*) on another branch | The same file on the `firmware-preview` branch, to try a branch before merging |
| Push a tag `v*` | A **GitHub Release** with `CUdGEL-FM1-<tag>.fwsc`, `SHA256SUMS.txt`, `LICENSE.md`, fm1_open's `THIRD_PARTY.md`, and install notes. Tags with a hyphen (`v1.1.0-beta1`) become pre-releases |

Every run also uploads a `diag-<sha>` artifact (link map, symbol sizes,
audio-path disassembly) and the raw build as `cudgel-<sha>`.

## Cutting a release

Versions follow `vMAJOR.MINOR.PATCH`: a bug fix bumps PATCH (v1.0.1), a small
new feature bumps MINOR (v1.1.0). A change that makes old saves unloadable
would be MAJOR; avoid it (see "Saves" below). Each part is a single digit
(0-9), because the version also has to fit fm1_open's `V01`..`V999` format.

The version lives in one place, the [`VERSION`](../VERSION) file. From it,
`tools/assemble_firmware.sh` sets:

| | Format | 1.1.0 gives |
|---|---|---|
| Version shown on the boot screen | `X.Y.Z` | `1.1.0` |
| fm1_open release version | `V` + `XYZ` | `V110` |
| Update identity (what the FM-1 reports to M-Flasher, the M-VAVE workbench and other installers) | `FM-1_84XYYZZ` | `FM-1_8410100` |

fm1_open's build only accepts identities of the form `FM-1_8` plus six
digits. M-VAVE's own open builds use `FM-1_80000NN` (V14 is `FM-1_8000014`)
and several community firmwares use `FM-1_8XXYYZZ` (`FM-1_801....` for their
1.x), so CUdGEL uses the `84` band. That way an installer can tell CUdGEL
from stock fm1_open (before v1.1.0 it reported `FM-1_8000014` too, so M-VAVE's
workbench took it for stock V14) and see which CUdGEL version is installed.
The release job refuses a tag that doesn't match `VERSION`.

1. Make sure `main` builds green and the firmware has been tried in the
   emulator (and on hardware if you can).
2. Set [`VERSION`](../VERSION) to the new number (e.g. `1.0.1`, no `v`). In
   [CHANGELOG.md](../CHANGELOG.md), rename `## Unreleased` to the version,
   e.g. `## v1.0.1`, and start a fresh empty `## Unreleased` above it. The
   release job uses that section as the release notes.
3. Tag it, either way works:
   - **On GitHub:** *Releases → Draft a new release → Choose a tag →* type
     `v1.0.1` *→ Create new tag on publish*, target `main`, title
     `CUdGEL v1.0.1`, leave the notes empty, **Publish**.
   - **From a terminal:**
     ```sh
     git tag -a v1.0.1 -m "CUdGEL v1.0.1"
     git push origin v1.0.1
     ```
   The tag must start with `v`, or the release job doesn't run.
4. The **release** job attaches the files (and the notes, if they were left
   empty). The README's
   [Releases → Latest](https://github.com/voxmnemonic/CUdGEL/releases/latest)
   link then points at it with no edits needed.

## Building by hand

On Windows with JieLi toolchain 2.5.3 (see fm1_open's README for the
download and checksum):

```powershell
sh tools/assemble_firmware.sh build/fm1-cudgel   # in WSL or Git Bash
cd build/fm1-cudgel
./sdk/Build.ps1 -FirmwareOnly -Toolchain 'C:\JL\pi32'
# -> build/dx7/generated/FM1_OFFICIAL_OPEN.fwsc
```

`assemble_firmware.sh` clones fm1_open at commit `4c7496d` (V14), adds the
engine and UI under `app/velvet/`, replaces `app/screen.c`, routes audio and
MIDI to CUdGEL, replaces the unused DX7 factory bank with one blank voice, and
sets the version and update identity from `VERSION`. The stock update protocol (`transfer.c`)
stays, so M-Flasher and the M-VAVE workbench can always flash the FM-1 back.

## Tests and preview

- Host tests (Linux or macOS, gcc and clang): `tools/run_tests.sh`. ASan/UBSan, golden output checksums, every screen rendered, flash save/load with power-cut and corruption cases, and a type-check of the assembled device tree.
- Browser preview: `tools/build_web.sh`, then open `web/preview.html`.
- The [FM-1 emulator](https://joakimeriksson.github.io/fm1-emu/) runs the real `.fwsc` on an emulated FM-1 chip. Add `&mhz=` to the link to check the CPU budget, and watch for the AUDIO OVERLOAD notice.

## Limits to keep in mind

- **Flash is tight.** The image must stay under 453,921 bytes. Every build's summary shows what is left: check it first, and free some if a feature needs more (shorter strings, a smaller table, dropping a rarely used screen element).
- **RAM:** boot needs about 117 KB of free heap; the build summary shows the heap. (The LCD is sent in 8-row bands, and the reverb and metal delay lines are packed end to end, to stay above it.)
- Integer and fixed-point maths only. A float in the audio interrupt froze the device.
- `vs_render` and its helpers must stay in RAM (`FM1_AUDIO_CODE`); check `ram-check.txt` in the build output.
- **Saves:** projects are a versioned copy of `struct vs_state` (`engine/vs_engine.h`) in flash. If you add or move a saved field, bump `VS_VERSION` in `firmware/screen.c` (14 since PIPE and SLAB replaced the synths), append new fields at the end, and keep loading the older sizes (`record_read`, `vs_state_migrate`), so nobody loses their projects in an update. `host/flash_test.c` covers old-version loading, power cuts and corruption.
  A save is four sectors: three in its slot and a fourth further on (`VS_REST`), so slots from older versions stay where they were.
- **A sound for every pattern:** `param`, `mparam`, `lfo` and `fx_on` in `struct vs_state` are the sound in use, and `kit[]` holds every pattern's. The control loop works out the next pattern's coefficients ahead of time (`vs_lfo_tick`), the audio side takes them on the pattern's first step (`kit_flip`), and the control loop then moves the settings. Tempo, swing, key and scale are the project's.
- **KICK's lane:** with its DUCK above 0, KICK skips the master dirt and is added after it by `lane_run`, over a mix that ducks. SUB (BOOM), CHORUS (RUMBLE) and PAN (LOW: its lows from before the dirt, put back after it) mean something else there; at 0 nothing changes.
- **What the stock firmware loses:** `tools/assemble_firmware.sh` cuts its project editor, project storage, DX7 voice import and sample bank, which never play here. The saved radio settings stay: Bluetooth uses them.
- **The link** (`firmware/fm1_ble_link.h`) runs in the control loop on the SDK's Bluetooth calls. Every FM-1 has the same Bluetooth name, so it asks each one who it is. `host/link_test.c` runs it against a model of those calls (`host/ble_model.h`), which shows the logic, not the radio.
  What it sends, on MIDI channel 10 where a channel applies. Incoming MIDI is not passed on.

  | Message | When |
  |---|---|
  | **Clock**, 24 a beat | All the time, also while stopped. It never swings, and it stays locked to the steps |
  | **Start** and **Stop** | With PLAY. A link made while CUdGEL is playing starts the other one at the next 4-bar line |
  | **Program Change 0 to 15** | The pattern: right before Start, and as soon as you pick another one. In a song, halfway through the last bar before the change. The other one should change at the end of its bar |
  | **Notes 36 to 43** | Every hit of tracks 1 to 8 (KICK is 36), with its velocity: use them to duck. Muted tracks send nothing |
  | **CC 102 to 105** | SWARM, RELAPSE, RUPTURE and POSSESSED: 127 on, 0 off |
  | **CC 107** | While connecting: "are you IKLwA?". It answers with CC 108. Other FM-1s are let go |
  | **CC 106** | Every 4.5 seconds, whose line it is when the characters talk: the line times 2, plus 1 if it is IKLwA's |

- **Update identity:** `FM-1_84XYYZZ`, from `VERSION` (see "Cutting a release"). Don't reuse fm1_open's `FM-1_80000NN`.

## Maintenance workflow

CUdGEL is in maintenance: bug fixes and small features, one at a time.

1. Start a branch from the latest `main`, one fix or feature per branch and pull request.
2. Run `tools/run_tests.sh` before pushing. If a change is meant to alter the
   sound, update the golden checksums in that script in the same commit and say
   why in the PR. If a screen changes, regenerate the guide's pictures with
   `tools/doc_screens.sh` and update [HOW-TO-PLAY.md](HOW-TO-PLAY.md).
3. Add a line under `## Unreleased` in [CHANGELOG.md](../CHANGELOG.md),
   written for players.
4. Open the PR. CI runs the tests and builds the firmware; check the flash
   bytes left in the build summary. To try a branch's firmware in the emulator
   first, run *Actions → Build firmware → Run workflow* on the branch and open
   the file from the `firmware-preview` branch.
5. Squash-merge, then cut a release when there's something worth shipping.

## License obligations when distributing

GPL-3.0-only WITH the FM1 SDK linking exception. Ship `LICENSE.md` and
fm1_open's `THIRD_PARTY.md` with builds (the release job does) and point
to the corresponding source, which is the tagged commit. If you ever build with
`Build.ps1 -Package` (which also makes a web update page), fm1_open requires
`FM1_SOURCE_URL` set to the matching source archive, e.g. the tag's
`https://github.com/voxmnemonic/CUdGEL/archive/refs/tags/<tag>.zip`.
