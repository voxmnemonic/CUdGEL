# The two-box page

CUdGEL and this synth in one browser page, joined by a virtual cable.
Live copy: https://claude.ai/artifact/P1tvKvycnTCDkkXVUtuubi

- `python3 mk.py` (run here) puts both .wasm files into page.html and writes index.html, the page to publish.
- `synth.wasm` is ../vs_wasm.c plus the engine and UI at dc23e6e.
- `cudgel.wasm` is cudgel_wasm.c plus CUdGEL's engine and UI at d676b02 (branch claude/usb-host-link).
  Compile it with that checkout on the include path.
- `t.js` is the Playwright check of index.html.
