# Building, testing and releasing CUdGEL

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
            INSTALL.md           flashing with M-Flasher
```

## CI (`.github/workflows/build.yml`)

The firmware is built on GitHub's Windows runners with JieLi's 2.5.3
compiler, downloaded from JieLi's own server, checked against a fixed
SHA-256 and unpacked with innoextract (the installer never runs).

| Trigger | What gets published |
|---|---|
| Push to `main` | `CUdGEL-FM1-v1.fwsc` force-pushed to the `firmware` branch (with an emulator link in its README), and GitHub Pages if enabled (*Settings → Pages → Source: GitHub Actions*) |
| Manual run (*Actions → Build firmware → Run workflow*) on another branch | The same file on the `firmware-preview` branch, to try a branch before merging |
| Push a tag `v*` | A **GitHub Release** with `CUdGEL-FM1-<tag>.fwsc`, `SHA256SUMS.txt`, `LICENSE.md`, fm1_open's `THIRD_PARTY.md`, and install notes. Tags with a hyphen (`v1.1.0-beta1`) become pre-releases |

Every run also uploads a `diag-<sha>` artifact (link map, symbol sizes,
audio-path disassembly) and the raw build as `velvet-static-<sha>`.

## Cutting a release

1. Make sure `main` builds green and the firmware has been tried in the
   emulator (and on hardware if you can).
2. Add a section to [CHANGELOG.md](../CHANGELOG.md) headed with the version,
   e.g. `## v1.0.0`. The release job uses that section as the release notes.
3. Tag and push:
   ```sh
   git tag -a v1.0.0 -m "CUdGEL v1.0.0"
   git push origin v1.0.0
   ```
4. The **release** job attaches the files. The README's
   [Releases → Latest](https://github.com/voxmnemonic/velvet-static/releases/latest)
   link then points at it with no edits needed.

## Building by hand

On Windows with JieLi toolchain 2.5.3 (see fm1_open's README for the
download and checksum):

```powershell
sh tools/assemble_firmware.sh build/fm1-velvet-static   # in WSL or Git Bash
cd build/fm1-velvet-static
./sdk/Build.ps1 -FirmwareOnly -Toolchain 'C:\JL\pi32'
# -> build/dx7/generated/FM1_OFFICIAL_OPEN.fwsc
```

`assemble_firmware.sh` clones fm1_open at commit `4c7496d` (V14), adds the
engine and UI under `app/velvet/`, replaces `app/screen.c`, routes audio and
MIDI to CUdGEL, trims the unused DX7 factory bank to one voice, and
sets the version string to `V01`. The stock update protocol (`transfer.c`)
stays, so M-Flasher and the M-VAVE workbench can always flash the FM-1 back.

## Tests and preview

- Host tests (Linux or macOS, gcc and clang): `tools/run_tests.sh`. ASan/UBSan, golden output checksums, every screen rendered, flash save/load with power-cut and corruption cases, and a type-check of the assembled device tree.
- Browser preview: `tools/build_web.sh`, then open `web/preview.html`.
- The [FM-1 emulator](https://joakimeriksson.github.io/fm1-emu/) runs the real `.fwsc` on an emulated FM-1 chip. Add `&mhz=` to the link to check the CPU budget, and watch for the AUDIO OVERLOAD notice.

## Limits to keep in mind

- Flash is nearly full: the image must stay under 453,921 bytes, with about 1 KB left (452,940 bytes as of the IRON LITURGY demo). Free something before adding a big feature.
- Integer and fixed-point maths only. A float in the audio interrupt froze the device.
- `vs_render` and its helpers must stay in RAM (`FM1_AUDIO_CODE`); check `ram-check.txt` in the build output.
- No external MIDI clock sync yet.
- The update identity is still fm1_open's `FM-1_8000014`. Pick a distinct one before wide distribution so installers can tell CUdGEL apart from stock fm1_open builds.

## License obligations when distributing

GPL-3.0-only WITH the FM1 SDK linking exception. Ship `LICENSE.md` and
fm1_open's `THIRD_PARTY.md` with builds (the release job does) and point
to the corresponding source, which is the tagged commit. If you ever build with
`Build.ps1 -Package` (which also makes a web update page), fm1_open requires
`FM1_SOURCE_URL` set to the matching source archive, e.g. the tag's
`https://github.com/voxmnemonic/velvet-static/archive/refs/tags/<tag>.zip`.
