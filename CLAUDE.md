# CUdGEL: notes for working on this repo

CUdGEL is custom drum machine / synth firmware for the M-VAVE FM-1, built on
fm1_open. v1.0.0 has shipped; the project is in **maintenance**: bug fixes and
small features, one per branch and pull request. Read docs/BUILDING.md first.

## Hard limits
- **Flash is nearly full** (85 bytes left at v1.0.0; limit 453,921). Check the
  latest CI build summary for bytes left. Before adding anything, free flash: shorten strings, shrink a table, drop a rarely used
  screen element. CI's build summary reports bytes left; quote it in the PR.
- Integer / fixed-point only. No floats anywhere in the audio path (froze the device).
- `vs_render` and its helpers stay in RAM (`FM1_AUDIO_CODE`). Boot needs ~117 KB free heap.
- Saves: `struct vs_state` is stored in flash. Changing it means bumping
  `VS_VERSION` (firmware/screen.c), appending fields, and still loading older saves.

## Every change
- `tools/run_tests.sh` (Linux, ~30 s; clones fm1_open on first run). The bench
  golden checksums catch any change to the sound; only update them on purpose.
- Screen or control changed: update docs/HOW-TO-PLAY.md and regenerate its
  pictures with `tools/doc_screens.sh`.
- Add a player-facing line under `## Unreleased` in CHANGELOG.md.
- The version is the `VERSION` file only; it sets the boot screen text and the
  update identity `FM-1_84XYYZZ` (docs/BUILDING.md). Bump it when releasing.
- Keep the name spelled **CUdGEL** and the tagline **by VoXTECH**.

## Builds
- The real compiler is JieLi's (Windows, CI only). Pull requests get tests plus
  a full build; pushes to `main` publish to the `firmware` branch; a manual
  workflow run on a branch publishes to `firmware-preview`; a `v*` tag makes a
  release. Actions artifacts can't be downloaded from Claude sessions: use the
  raw `firmware` / `firmware-preview` branch files instead.
- Emulator: https://joakimeriksson.github.io/fm1-emu/?package=<raw .fwsc URL>&name=CUdGEL&mhz=200
