# Unnamed (working title): the synth sibling of CUdGEL

Read docs/BUILDING.md first. Vox will name it; the name is on the boot and LINK screens (ui/vs_draw.h), README and CI.
- Keep it CUdGEL's sibling: same page, same button, same gesture. A new gesture must not mean something else there.
- What CUdGEL sends over the link is fixed by its docs/HOW-TO-PLAY.md; firmware/vs_midi.h takes it.
- Integers only in the audio path; audio code and its tables stay in RAM. Run tools/run_tests.sh for every change.
- Real compiler: CI only. Quote its flash and heap numbers.
