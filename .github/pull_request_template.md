## What changed

<!-- One fix or feature. What a player will notice. -->

## Checks

- [ ] `tools/run_tests.sh` passes (golden checksums updated only if the sound is meant to change, and why)
- [ ] Flash bytes left (from the CI build summary):
- [ ] Line added under `## Unreleased` in CHANGELOG.md
- [ ] HOW-TO-PLAY.md and `tools/doc_screens.sh` screenshots updated if a screen or control changed
- [ ] Saves: no change to `struct vs_state`, or `VS_VERSION` bumped and older saves still load
- [ ] Tried in the emulator (`firmware-preview`) / on hardware
