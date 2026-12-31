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
gcc $SAN -o build/kick_test host/kick_test.c engine/vs_engine.c -lm && ./build/kick_test
gcc $SAN -o build/tail_test host/tail_test.c engine/vs_engine.c -lm && ./build/tail_test
gcc $SAN -o build/clock_test host/clock_test.c engine/vs_engine.c -lm && ./build/clock_test
gcc $SAN -o build/talk_test host/talk_test.c engine/vs_engine.c ui/vs_gfx.c -lm && ./build/talk_test
gcc $SAN -o build/teeth_test host/teeth_test.c engine/vs_engine.c -lm && ./build/teeth_test
./build/solo_hits build
./build/screens
# Golden checksums of every output sample: any change to the sound shows up here.
# (Envelopes run at control rate and the reverb at half rate since the CPU work,
# and the reverb loops round toward zero so tails die out.)
# First number: the stock project it boots (0 BLACK MOTOR to 4 DEAD WEIGHT).
for boot in 0 1 2 3 4; do gcc $SAN -DVS_BOOT_STOCK=$boot -o build/bench$boot host/bench.c host/bench_core.c engine/vs_engine.c -lm; done
for want in "0 0 1 5ed54aca" "1 0 1 449b2ab2" "2 0 1 12839142" "3 0 1 9276d6a1" "4 0 1 2f887412" "3 1 1 323e4359" "3 2 1 49a5e55b" "3 3 1 08a4bc09" "3 3 2 e4a9d20f"; do
  set -- $want
  got=$(./build/bench$1 $2 $3 | awk '{print $3}')
  [ "$got" = "$4" ] || { echo "bench project $1 scenario $2 scale $3: checksum $got, want $4"; exit 1; }
done
# Struck metal (PIPE, SLAB): tuning, RING, stability; SHATTER; locked hits that ring on
gcc $SAN -o build/metal_test host/metal_test.c engine/vs_engine.c -lm
./build/metal_test
# Every pattern's own sound: edits stay put, changes land on the first step, no click
gcc $SAN -o build/kit_test host/kit_test.c ui/vs_ui.c ui/vs_gfx.c -lm
./build/kit_test
T=build/fm1-cudgel
[ -d "$T" ] || tools/assemble_firmware.sh "$T"
# a tree from an earlier run: bring in today's sources (as assemble_firmware.sh does)
cp engine/vs_engine.c engine/vs_engine.h engine/vs_tables.h ui/vs_gfx.c ui/vs_gfx.h ui/vs_ui.h ui/vs_draw.h firmware/fm1_ble_link.h "$T/app/velvet/"
sed 's|#include "../engine/vs_engine.h"|#include "vs_engine.h"|' ui/vs_ui.c > "$T/app/velvet/vs_ui_unit.h"
{ cat firmware/screen.c; printf '\n/* Panel UI, compiled here for -Oz (see assemble_firmware.sh) */\n#include "velvet/vs_ui_unit.h"\n'; } > "$T/app/screen.c"
gcc $SAN -DFM1_HOST_TEST -Wno-unused-function -I$T/sdk/include -I$T/app/synth -I$T/sdk/config \
    -I$T/app -I$T/app/board -Ihost -o build/flash_test host/flash_test.c engine/vs_engine.c ui/vs_ui.c ui/vs_gfx.c -lm
./build/flash_test
gcc $SAN -DFM1_HOST_TEST -I$T/sdk/include -Ihost -o build/link_test host/link_test.c engine/vs_engine.c -lm
./build/link_test
# Hours of careless hands, MIDI, saves and power cuts (each seed another night)
gcc $SAN -O2 -DFM1_HOST_TEST -Wno-unused-function -I$T/sdk/include -I$T/app/synth -I$T/sdk/config \
    -I$T/app -I$T/app/board -Ihost -o build/stress_test host/stress_test.c engine/vs_engine.c ui/vs_ui.c ui/vs_gfx.c -lm
./build/stress_test 1 6 & one=$!; ./build/stress_test 2 6 & two=$!; ./build/stress_test 3 6; wait $one; wait $two
# Device sources against the SDK headers (syntax/type only; the real compiler is JieLi's)
RD=$(clang -print-resource-dir)/include
for f in app/screen.c app/velvet/vs_engine.c app/velvet/vs_gfx.c app/board/audio.c app/midi_router.c app/project.c; do
  clang --target=armv7m-none-eabi -fsyntax-only -nostdinc -isystem "$RD" -ffreestanding -D__GCC_PI32V2__ \
    -fms-extensions -Wall -Wextra -Wno-unused-parameter -Wno-unknown-attributes -Wno-ignored-attributes \
    -I$T/sdk/include -I$T/sdk/include/libc -I$T/app/synth -I$T/sdk/config -I$T/app -I$T/app/board "$T/$f"
done
echo "all host checks passed"
