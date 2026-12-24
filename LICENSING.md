# CUdGEL licensing

CUdGEL is free software under the **GNU General Public License, version 3
only, with the FM1 SDK linking exception** (`GPL-3.0-only WITH
GPL-3.0-linking-exception`), the same terms as the M-VAVE fm1_open project it
is built on. The full text and the exception are in [LICENSE.md](LICENSE.md).
If you distribute CUdGEL, or firmware made from it, give your recipients its
complete corresponding source under the same terms.

## Copyright

| What | Copyright | Licence |
| --- | --- | --- |
| CUdGEL's own code and docs: `engine/`, `ui/`, `firmware/`, `host/`, `web/`, `tools/`, `docs/`, the README and changelog | Copyright (C) 2026 Vox (VoXTECH) | GPL-3.0-only WITH the FM1 SDK linking exception |
| `firmware/fm1_usb_host.h`, the USB host for the link: cut down from [felucca-bsp](https://github.com/hugelton/felucca-bsp) (commit c29b169, `chip/usb_host.c`, `chip/usb_host_desc.h`, `chip/fm1_usb.h`) | Copyright (C) 2026 Leo Kuroshita (@kurogedelic), Hügelton Instruments; Adrien Tibi (Recursive Field Instruments); Kerem Kilic (Ellic Studio); changes by Vox (VoXTECH) | [MPL-2.0](https://mozilla.org/MPL/2.0/). It carries no "Incompatible With Secondary Licenses" notice, so it can be combined with the GPL code here; this file itself stays under MPL-2.0 |
| fm1_open, the application code CUdGEL builds on. Not in this repository: `tools/assemble_firmware.sh` downloads it at a fixed commit and patches four of its files (`app/board/audio.c`, `app/midi_router.c`, `app/transfer.c`, `app/version.h`) and its factory voice bank | Copyright (C) 2026 珠海笙科智能科技有限公司 (M-VAVE) | GPL-3.0-only WITH the FM1 SDK linking exception ([LICENSE.md](LICENSE.md)) |
| The FM1 binary SDK (sound engine library, boot and update files) that every build links with | M-VAVE and its suppliers | Their own terms, in fm1_open's `THIRD_PARTY.md`, which ships with every release. CUdGEL does not include or redistribute the SDK source |

[LICENSE.md](LICENSE.md) is fm1_open's licence file, kept word for word as its
terms require. Its copyright line names M-VAVE because it is M-VAVE's file;
CUdGEL's own copyright is the line in the table above.

## Trademarks

"M-VAVE" and "FM-1" are trademarks of their owners. CUdGEL is independent
firmware by Vox. It is not made, endorsed or supported by M-VAVE. M-Flasher
(Julius Vitkauskas) and the FM-1 emulator (Joakim Eriksson) are separate
projects.
