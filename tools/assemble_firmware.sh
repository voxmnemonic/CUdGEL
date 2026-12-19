#!/bin/sh
# Assemble a buildable FM-1 firmware tree: M-VAVE's fm1_open (pinned) with the
# Velvet Static engine, UI and device glue dropped in.
#
#   tools/assemble_firmware.sh [output-dir]
#
# Then build that tree with M-VAVE's documented toolchain (Windows, JieLi
# 2.5.3): sdk/Build.ps1 -FirmwareOnly -Toolchain C:\JL\pi32
# or in CI with the community workflow (see README.md).
set -eu
HERE=$(cd "$(dirname "$0")/.." && pwd)
OUT=${1:-"$HERE/build/fm1-velvet-static"}
VARIANT=${2:-normal}        # clean (readability look); diagnostics: noaudio (silent), fullram (silent, buffers kept), lowmem (8 KB delay)
FM1_OPEN_URL=https://github.com/m-vave/fm1_open.git
FM1_OPEN_COMMIT=4c7496d   # "Fix Quick Edit display and support JieLi 2.5.3" (V14)
# python3 on Linux/macOS; plain "python" on Windows runners
PY=${PYTHON:-$(command -v python3 || command -v python)}
GIT_CLONE_FLAGS="-c core.autocrlf=false"

rm -rf "$OUT"
git $GIT_CLONE_FLAGS clone --quiet "$FM1_OPEN_URL" "$OUT"
git -C "$OUT" checkout --quiet "$FM1_OPEN_COMMIT"

# 1. Engine + UI sources (shared with the host tests and the browser preview)
mkdir -p "$OUT/app/velvet"
cp "$HERE"/engine/vs_engine.c "$HERE"/engine/vs_engine.h "$HERE"/engine/vs_tables.h "$OUT/app/velvet/"
cp "$HERE"/ui/vs_gfx.c "$HERE"/ui/vs_gfx.h "$HERE"/ui/vs_ui.h "$HERE"/ui/vs_ui_clean.h "$OUT/app/velvet/"
# The panel UI runs only in the control loop, so it is compiled inside
# app/screen.c, the unit Build.ps1 builds with -Oz (size) instead of -O2.
# A non-.c name keeps Build.ps1 from also compiling it on its own.
cp "$HERE"/ui/vs_ui.c "$OUT/app/velvet/vs_ui_unit.h"
sed -i 's|#include "../engine/vs_engine.h"|#include "vs_engine.h"|' "$OUT/app/velvet/vs_ui_unit.h"
if [ "$VARIANT" = noaudio ]; then
  echo '#define VS_NO_AUDIO 1' > "$OUT/app/velvet/vs_config.h"
elif [ "$VARIANT" = fullram ]; then
  printf '#define VS_NO_AUDIO 1\n#define VS_KEEP_RAM 1\n' > "$OUT/app/velvet/vs_config.h"
elif [ "$VARIANT" = clean ]; then
  echo '#define VS_UI_CLEAN 1' > "$OUT/app/velvet/vs_config.h"
elif [ "$VARIANT" = lowmem ]; then
  echo '#define VS_LOWMEM 1' > "$OUT/app/velvet/vs_config.h"
else
  echo '/* default build */' > "$OUT/app/velvet/vs_config.h"
fi

# 2. Device glue replaces the stock screen (keeps its -fno-lto entry-unit flags)
cp "$HERE/firmware/screen.c" "$OUT/app/screen.c"
printf '\n/* Panel UI, compiled here for -Oz (see assemble_firmware.sh) */\n#include "velvet/vs_ui_unit.h"\n' >> "$OUT/app/screen.c"

# 3. Audio: render Velvet Static instead of the stock instrument
"$PY" - "$OUT" <<'PY'
import sys, pathlib
root = pathlib.Path(sys.argv[1])

def patch(rel, pairs):
    p = root / rel
    s = p.read_text(encoding='utf-8')
    for old, new in pairs:
        if old not in s:
            sys.exit(f"patch failed: {rel}: {old!r} not found (fm1_open changed?)")
        s = s.replace(old, new, 1)
    p.write_text(s, encoding='utf-8', newline='')

patch("app/board/audio.c", [
    ('#include "audio_output.h"\n', '#include "audio_output.h"\n#include "velvet/vs_engine.h"\n'
     'volatile unsigned vs_stock_engine;   /* never set: keeps fm1_engine_render linked */\n'),
    ("    /* The library renders the instrument; APP mixes external audio. */\n"
     "    if (fm1_engine_render(rendered, FM1_BLOCK_FRAMES) != 0) {\n"
     "        ++statistics.overruns;\n"
     "        return;\n"
     "    }\n",
     "    /* Velvet Static renders the instrument; APP mixes external audio.\n"
     "     * The stock engine stays linked (Build.ps1 requires it in SRAM) but\n"
     "     * never runs: vs_stock_engine is always 0. */\n"
     "    if (vs_stock_engine) { if (fm1_engine_render(rendered, FM1_BLOCK_FRAMES) != 0) return; }\n"
     "    else vs_render(rendered, FM1_BLOCK_FRAMES);\n"),
])
patch("app/midi_router.c", [
    ("void fm1_app_midi_received(unsigned source, const uint8_t *m, size_t n)\n{",
     "void vs_device_midi(const uint8_t *m, size_t n);\n"
     "void fm1_app_midi_received(unsigned source, const uint8_t *m, size_t n)\n{"),
    ("    (void)fm1_midi_post(m, n);\n", "    vs_device_midi(m, n);\n"),
])
patch("app/version.h", [
    ('#define FM1_RELEASE_VERSION "V14"', '#define FM1_RELEASE_VERSION "V01"'),  # Build.ps1 accepts V01..V999
])
print("patched audio.c, midi_router.c, version.h")
PY

# 4. Clean build: the stock DX7 factory bank (128 voices, ~10 KB of flash and a
# 16 KB RAM copy) is never played, since Velvet Static renders the audio. Keep
# one voice, served for every program, to make room for the clean look.
if [ "$VARIANT" = clean ]; then
"$PY" - "$OUT" <<'PY'
import sys, pathlib, re
root = pathlib.Path(sys.argv[1]) / "app"
inc = (root / "fm_factory.inc").read_text(encoding="utf-8")
data = [int(x) for x in re.search(r"factory_packed\[\] = \{(.*?)\};", inc, re.S).group(1).replace("\n", " ").split(",") if x.strip()]
out, at = [], 0
while len(out) < 128:                      # the same decoder as fm_factory.c
    t = data[at]; at += 1
    if t < 128: out.append(t); continue
    low = data[at]; at += 1; dist = low & 127
    if low & 128: dist |= data[at] << 7; at += 1
    for _ in range(t - 128 + 3): out.append(out[-dist])
voice = out[:128]
assert all(v < 128 for v in voice)
(root / "fm_factory.inc").write_text(
    "/* Clean build: the first factory voice only (see assemble_firmware.sh). */\n"
    "static const uint8_t factory_packed[] = {\n    " + ",".join(map(str, voice)) + "\n};\n", encoding="utf-8")
c = (root / "fm_factory.c").read_text(encoding="utf-8")
for old, new in [("static uint8_t factory_raw[FM1_FM_PROGRAMS*128];", "static uint8_t factory_raw[128];"),
                 ("return factory_raw+(program%FM1_FM_PROGRAMS)*128;", "(void)program; return factory_raw;")]:
    if old not in c: sys.exit(f"patch failed: fm_factory.c: {old!r}")
    c = c.replace(old, new, 1)
(root / "fm_factory.c").write_text(c, encoding="utf-8", newline="")
print("clean: factory bank cut to one voice")
PY
fi

echo "assembled: $OUT"
