# Installing CUdGEL on the M-VAVE FM-1

This guide uses **[M-Flasher](https://jvitkauskas.github.io/m-apps/flasher/)**,
a free community flasher for Windows, macOS and Linux by Julius Vitkauskas.
It is unofficial: not made or supported by M-VAVE, and not part of this
project. Button names below are M-Flasher's own; if a newer version renames
something, its [guide](https://jvitkauskas.github.io/m-apps/flasher/guide/)
is the reference.

## What you need

- An M-VAVE FM-1 (or Fame MiniFM).
- A USB **data** cable. Many charge-only cables look identical; if the FM-1 isn't found, swap cables first.
- A Windows 10/11, macOS 11+ or Linux computer.
- About ten minutes.

## 1. Download

1. **CUdGEL:** open [Releases → Latest](https://github.com/voxmnemonic/CUdGEL/releases/latest)
   and download `CUdGEL-FM1-<version>.fwsc` from *Assets*.
   `SHA256SUMS.txt` is there too if you want to check the file:
   - macOS / Linux: `shasum -a 256 CUdGEL-FM1-*.fwsc`
   - Windows (PowerShell): `Get-FileHash .\CUdGEL-FM1-*.fwsc`
2. **M-Flasher:** from its [download page](https://jvitkauskas.github.io/m-apps/flasher/), which picks the right file for your system.
3. **Optional, M-VAVE's stock firmware:** the official `.fwsc` from [m-vave.com](https://www.m-vave.com/product?id=fm-1). Handy to have before you need it.

## 2. Install and open M-Flasher

M-Flasher isn't code-signed, so your system asks once:

- **Windows:** extract the `.zip`, run `M-Flasher.exe`, accept the admin prompt. If SmartScreen warns, click **More info → Run anyway**. If Windows Security quarantines it, that's a known false alarm for unsigned builds: allow it under *Protection history*.
- **macOS:** drag M-Flasher into Applications. On first launch go to **System Settings → Privacy & Security → Open Anyway**. When it finds the FM-1, enter your password and choose **Allow** for removable-volume access.
- **Linux:** `sudo apt install ./m-flasher_…_amd64.deb` (or the `.rpm`, or the `.tar.gz` and its `README.txt`). Run `m-flasher` as yourself, **not** with `sudo`. If there's no `/dev/sg*`, run `sudo modprobe sg`.

## 3. Connect and enter download mode

1. Plug the FM-1 **directly** into the computer (no hub) and switch it on.
2. In M-Flasher click **DOWNLOAD MODE**.
   - On macOS, open M-Flasher soon after connecting: the FM-1 can leave download mode after about half a minute.
   - With m-bootloader installed you can also hold **REC** while powering on.

## 4. Back up (don't skip this)

Click **BACKUP FULL FLASH**, then **SAVE FULL BACKUP**. That saves the whole
1 MiB flash (firmware, bootloader, samples, projects, calibration) to
*Documents → M-Flasher → backups*. M-Flasher also takes an automatic backup
before each write, but keep your own named copy somewhere safe.

## 5. Flash CUdGEL

1. Click **FLASH FIRMWARE**, then **CHOOSE FILE**, and pick the CUdGEL `.fwsc`.
2. Click **REVIEW & FLASH**. M-Flasher checks the file is for your model and shows what will change.
3. Click **WRITE … SECTORS**. Leave the cable alone until it finishes.
4. Unplug the FM-1, then power it off and on.

You should see the CUdGEL title with the version under it, then a few lines of
text, then the grid (any key skips ahead). Press **PLAY** to hear the first
pattern, then follow the [first five minutes](HOW-TO-PLAY.md#first-five-minutes).

## Updating to a newer CUdGEL

Same as step 5 with the new `.fwsc`. CUdGEL's own saves live outside
the firmware area, so your projects usually survive an update; saves from
older versions are loaded and upgraded. Release notes say when that isn't
the case. Saving a fresh backup first never hurts.

- **Save your project first.** Nothing autosaves, so press SAVE, check the right slot is picked, and press SAVE again before you flash. If it asks SAVE HERE?, press SAVE once more.
- **Check it worked:** the boot screen shows the version, e.g. `v1.9.0`. (v1.0.0 didn't show one.)
- **Older projects still load.** The drums, patterns and mix sound the same. Since v1.4.0 tracks 3 and 7 (BASS and 2OSC before) are struck metal, PIPE and SLAB: they keep their notes, tuning, level, pan and sends, but not their synth sounds, locks and LFOs. What they didn't have yet starts empty (the punch-in lane) or the same everywhere (each pattern starts with the project's one sound).
- **Going back to an older version:** it can't read projects saved by a newer one and shows those slots as empty. v1.3.0 can't read v1.4.0 projects, v1.2.0 can't read either, and so on. A project stays readable by the old version until you save it again. Make a full backup before you update if you might want to go back.

## Going back to stock

Pick one:

- **Restore your backup** (everything exactly as it was, samples included):
  **RESTORE FULL FLASH** → pick the backup → **REVIEW & RESTORE** → **WRITE … SECTORS**.
  Tick *Keep this unit's bootloader* if you've installed a newer m-bootloader and want to keep it.
- **Install M-VAVE's firmware:** flash the official `.fwsc` exactly like step 5.
  To also put back M-VAVE's bootloader: **FLASH BOOTLOADER → STOCK (FROM .FWSC)** with that official file.
- **No computer handy:** M-VAVE's [workbench](https://open.m-vave.com/fm1-workbench) can restore the original V15 from a browser.

## Troubleshooting

| Problem | Try |
|---|---|
| M-Flasher doesn't find the FM-1 | A different cable (data, not charge-only) and a different port, no hub, one unit connected at a time, then **DOWNLOAD MODE** again |
| macOS shows no **DOWNLOAD MODE** button | Open *Audio MIDI Setup → Window → Show MIDI Studio*, remove the stale FM-1 entry, reconnect |
| Transfers are slow or drop | A rear USB port on a desktop |
| **BAD CONFIG** on the FM-1 screen | Choose **Boot app**, then reinstall the m-bootloader that ships with M-Flasher |
| Flash failed half way | Power-cycle the FM-1 and reconnect: download mode is still reachable. Restore your backup or flash again |
| CUdGEL boots but has no sound, or shows *AUDIO OVERLOAD* | [Open an issue](https://github.com/voxmnemonic/CUdGEL/issues) with your FM-1 revision and the firmware file name |
| My saved projects are gone | Did you go back to an older CUdGEL? An older version can't load projects saved by a newer one; install the newer one again. On v1.2.0 and older, uploading samples with the M-VAVE workbench also erases the saves. Otherwise, open an issue |

## Other ways to flash

CUdGEL is a standard `.fwsc` package, so other community FM-1 tools
should take it too, for example [FirmWave](https://github.com/wellingtonsaam/firmwave-mflasher-plus)
(an M-Flasher fork with an Android app) or the [FM-1 Hub](https://apps.apple.com/app/id6827025925)
iOS app if it is listed there. They're not tested by this project; M-Flasher is.
