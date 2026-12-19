#!/bin/sh
# Host checks: engine render, per-drum transients, UI screens, flash/MIDI glue
# (all under ASan/UBSan), plus a type-check of the assembled device tree.
set -eu
cd "$(dirname "$0")/.."
mkdir -p build
SAN="-O1 -g -fsanitize=address,undefined -fno-sanitize-recover=undefined"
gcc $SAN -o build/render_demo host/render_demo.c engine/vs_engine.c -lm
gcc $SAN -o build/solo_hits host/solo_hits.c engine/vs_engine.c -lm
gcc $SAN -o build/screens host/screens.c engine/vs_engine.c ui/vs_ui.c ui/vs_gfx.c -lm
./build/render_demo build/demo.wav 24
gcc $SAN -o build/stop_test host/stop_test.c engine/vs_engine.c -lm && ./build/stop_test
gcc $SAN -o build/long_kick host/long_kick.c engine/vs_engine.c -lm && ./build/long_kick
gcc $SAN -o build/tail_test host/tail_test.c engine/vs_engine.c -lm && ./build/tail_test
./build/solo_hits build
./build/screens
# The readability look draws every screen through the same panel script
gcc $SAN -DVS_UI_CLEAN=1 -o build/screens_clean host/screens.c engine/vs_engine.c ui/vs_ui.c ui/vs_gfx.c -lm
./build/screens_clean
# Golden checksums of every output sample: any change to the sound shows up here.
# (Envelopes run at control rate and the reverb at half rate since the CPU work,
# and the reverb loops round toward zero so tails die out;
# tools/ab_diff.py compares renders when a change to the sound is intended.)
gcc $SAN -o build/bench host/bench.c host/bench_core.c engine/vs_engine.c -lm
for want in "0 1 c262bf56" "1 1 5ad0eea8" "2 1 49a5e55b" "3 1 37d2d2e7" "3 2 1daee3e1"; do
  set -- $want
  got=$(./build/bench $1 $2 | awk '{print $3}')
  [ "$got" = "$3" ] || { echo "bench scenario $1 scale $2: checksum $got, want $3"; exit 1; }
done
# The clean build's BASS synth: LENGTH, SUSTAIN, RELEASE, ATTACK, the filter envelope
gcc $SAN -DVS_UI_CLEAN=1 -o build/synth_test host/synth_test.c engine/vs_engine.c -lm
./build/synth_test
T=build/fm1-velvet-static
[ -d "$T" ] || tools/assemble_firmware.sh "$T"
# a tree from an earlier run: bring in today's sources (as assemble_firmware.sh does)
cp engine/vs_engine.c engine/vs_engine.h engine/vs_tables.h ui/vs_gfx.c ui/vs_gfx.h ui/vs_ui.h ui/vs_ui_clean.h "$T/app/velvet/"
sed 's|#include "../engine/vs_engine.h"|#include "vs_engine.h"|' ui/vs_ui.c > "$T/app/velvet/vs_ui_unit.h"
{ cat firmware/screen.c; printf '\n/* Panel UI, compiled here for -Oz (see assemble_firmware.sh) */\n#include "velvet/vs_ui_unit.h"\n'; } > "$T/app/screen.c"
gcc $SAN -DFM1_HOST_TEST -Wno-unused-function -I$T/sdk/include -I$T/app/synth -I$T/sdk/config \
    -I$T/app -I$T/app/board -o build/flash_test host/flash_test.c engine/vs_engine.c ui/vs_ui.c ui/vs_gfx.c -lm
./build/flash_test
# Device sources against the SDK headers (syntax/type only; the real compiler is JieLi's)
RD=$(clang -print-resource-dir)/include
for f in app/screen.c app/velvet/vs_engine.c app/velvet/vs_gfx.c app/board/audio.c app/midi_router.c; do
  clang --target=armv7m-none-eabi -fsyntax-only -nostdinc -isystem "$RD" -ffreestanding -D__GCC_PI32V2__ \
    -fms-extensions -Wall -Wextra -Wno-unused-parameter -Wno-unknown-attributes -Wno-ignored-attributes \
    -I$T/sdk/include -I$T/sdk/include/libc -I$T/app/synth -I$T/sdk/config -I$T/app -I$T/app/board "$T/$f"
done
# ...and the readability look's device sources
for f in app/screen.c app/velvet/vs_engine.c app/velvet/vs_gfx.c; do
  clang --target=armv7m-none-eabi -fsyntax-only -nostdinc -isystem "$RD" -ffreestanding -D__GCC_PI32V2__ -DVS_UI_CLEAN=1 \
    -fms-extensions -Wall -Wextra -Wno-unused-parameter -Wno-unknown-attributes -Wno-ignored-attributes \
    -I$T/sdk/include -I$T/sdk/include/libc -I$T/app/synth -I$T/sdk/config -I$T/app -I$T/app/board "$T/$f"
done
echo "all host checks passed"
