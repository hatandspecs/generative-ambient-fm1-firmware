# Generative ambient firmware for the M-VAVE FM-1

<p align="center"><img src="docs/card.png" width="360" alt="A night scene in indigo, blue and violet: an aurora above dark hills, and an amber moon with a ring around it reflected in still water. The word AMBIENT is at the bottom."></p>

Custom firmware that turns the M-VAVE FM-1 into an instrument for slow, generative ambient sound. It plays by itself and is steered
by hand while it plays. On the FM-1's screen it is called AMBIENT.

**[Read the article, with sound samples](https://hatandspecs.github.io/hamradio/articles/fm1-ambient-firmware-2026-12/).** It has six
recorded clips and more details on how the firmware was made and how it works.

**[Play it in a browser](https://hatandspecs.github.io/generative-ambient-fm1-firmware/)**, without an FM-1.

**[See it on The Firmware Hub](https://thefirmwarehub.com/firmware/ambient/)**, which can also install it from Chrome or Edge.

![The FM-1's panel, with this firmware's name for each control and the printed label in brackets](docs/manual/panel.svg)

- **Mood** selects the musical scale: 23 modes, and notes of the scale that can be hidden.
- **Generator** is a flexible arpeggiator with 13 patterns, from a held drone to random walks, chimes and bells.
- **Space** is an ambient effects section: echo, six reverbs with tails up to about a minute, and binaural beats.
- **Tone and Filter** shape 48 patches with seven macros and two filters.
- **Sound goes to** the speaker, the headphone jack, USB or Bluetooth headphones.

![Six screens on the patch CHROME 8: Space, Mood and Tone above; Generator, Filter page 1 and Filter page 2 below](docs/manual/screens.png)

*The five views, with both pages of Filter. A view's name shows at the top for a moment, then the patch's. Each view has its own button, and Knobs 1 to 4 set the four values at the bottom of the screen. Dots are the
voices, placed by octave. In Filter, the curve shows which frequencies pass.*

**[Read the user manual](docs/manual.md).** It starts with a two-minute quick start and describes every control and patch.
It is also a [PDF for letter paper](https://github.com/hatandspecs/generative-ambient-fm1-firmware/releases/latest/download/ambient-manual-letter.pdf).

This replaces the factory firmware, FM engine included. A backup made first brings the factory firmware back.

## Before loading it

- **It is unofficial and used at your own risk.** It is not affiliated with M-VAVE.
- **Tested on one FM-1**, with factory firmware 015 and the older flash chip (`0x856014`). The newer chip (`0xB36014`) is supported by
  the base this is built on, but has not been tried with this firmware. It is not for the SMK-37.
- **Turn the FM-1's volume all the way down and take headphones off** before any step below. The test FM-1 once screeched loudly in
  download mode; switching it off and on stopped it.
- **Use a USB cable that carries data**, straight into the computer, with the battery charged.

## Load it with M-Flasher (recommended)

[M-Flasher](https://github.com/tidelands/m-flasher) is a free, open-source app for Windows, macOS and Linux that backs up and loads FM-1
firmware. Its [step-by-step guide](https://jvitkauskas.github.io/m-apps/flasher/guide/) has more detail on each step.

1. **Get the firmware.** Download the `.fwsc` file from this repository's
   [latest release](https://github.com/hatandspecs/generative-ambient-fm1-firmware/releases/latest), or build it (below).
2. **Install M-Flasher** from its [download page](https://jvitkauskas.github.io/m-apps/flasher/).
3. **Connect.** Switch the FM-1 on, connect it, start M-Flasher and click **DOWNLOAD MODE**. If it offers to install m-bootloader now,
   answer **No** until the backup is made.
4. **Back up.** Click **BACKUP FULL FLASH**, then **SAVE FULL BACKUP…**. Keep the `.bin` and `.json` files together, in a safe and private
   place. They hold M-VAVE's firmware and keys that belong to that one FM-1, so do not share them.
5. **Install m-bootloader.** Click **FLASH BOOTLOADER**, **REVIEW & FLASH**, then **WRITE … SECTORS**. With it, holding **REC** while
   switching on opens download mode even when a firmware does not start. Try that once before going on.
6. **Load the firmware.** Click **FLASH FIRMWARE**, **CHOOSE FILE** and pick the `.fwsc` file. Then **REVIEW & FLASH** and
   **WRITE … SECTORS**. Leave the cable in and the power on until it says it is done. A warning that the two firmwares keep their data in
   different places is expected.
7. **Start it.** Unplug the FM-1 and switch it off and on. The screen shows AMBIENT, then the name of a patch.

**To load a newer version later,** hold REC while switching on, then repeat step 6. With AMBIENT running, M-Flasher can also reach it through
**CHOOSE ITS MIDI PORT**: pick `AMBIENT FM-1`.

**To go back to the factory firmware,** hold REC while switching on, click **RESTORE FULL FLASH** and pick the backup from step 4. Tick
**Keep this unit's bootloader** to keep the REC start.

### If something goes wrong

| What happens | What to do |
| --- | --- |
| M-Flasher does not find the FM-1 | Try another data cable or port, without a hub. Or hold REC while switching on |
| The write did not finish | Leave it on and connected, and write again. What is already right is skipped |
| A dark screen, or it restarts over and over | Switch it off, hold REC, switch it on, then restore the backup |
| Loud noise in download mode, with nothing being written | Volume down, then switch it off and on |

## Load it from The Firmware Hub

[Ambient's page on The Firmware Hub](https://thefirmwarehub.com/firmware/ambient/) installs the released file from Chrome or Edge, with no
app to install. Make the full backup with M-Flasher first (steps 1 to 4 above). This installer has been used with the test FM-1 to load
another firmware over AMBIENT, but not to load AMBIENT itself.

## Load it with the scripts (Linux)

`tools/fm1.sh` runs M-Flasher from the command line and adds checks around it. It is how this firmware is loaded during development, after
the first setup above. It is written for Fedora on x86-64 and M-Flasher 0.13.0.

What it adds:

- It reads the flash twice for a backup and accepts it only when both copies are whole and equal.
- It loads nothing until such a backup exists, and refuses when the connected FM-1 is not the one in the backup.
- It tests the firmware package before loading it: right model, whole, and safe to install.
- M-Flasher still shows its plan, and nothing is written until the full word `yes` is typed.

Get the repository:

```
git clone https://github.com/hatandspecs/generative-ambient-fm1-firmware.git
```

The other commands run inside it. Install M-Flasher, and the compilers for building. It asks for the sudo password, and every line of its final list
says `ok`:

```
tools/install_tools.sh
```

Back up, into `~/fm1-backups`. It ends with `Saved:` and a directory. The scripts need their own backup, even with one from the M-Flasher
window, and it is best made while the factory firmware is on:

```
tools/fm1.sh --backup
```

Load a firmware. It ends with `Installed and verified`:

```
tools/fm1.sh --load FILE.fwsc
```

Go back to the backup, and keep the REC start. It ends with `Restored and verified`:

```
tools/fm1.sh --restore --keep-bootloader
```

| Command | What it does | Writes to the FM-1 |
| --- | --- | --- |
| `tools/fm1.sh --backup` | Saves the whole flash twice and compares the copies | No |
| `tools/fm1.sh --list` | Lists the backups, and whether each is whole | No |
| `tools/fm1.sh --check FILE.fwsc` | Tests a package, without an FM-1 | No |
| `tools/fm1.sh --load FILE.fwsc` | Tests a package, then loads it. Without a file name it takes the build in `app/build` | Yes, after `yes` |
| `tools/fm1.sh --restore` | Puts a backup back | Yes, after `yes` |

## Build it

On Linux x86-64, with Python 3, Pillow and FriBiDi (`libfribidi0` on Debian and Ubuntu). `tools/install_tools.sh` fetches the rest on Fedora. On other distributions, this fetches the same
base and compilers:

```
tools/setup.sh && tools/device_setup.sh
```

Build the package, `app/build/ambient.fwsc`:

```
tools/device.sh
```

Or run the browser version from this source, at <http://127.0.0.1:8096/>:

```
tools/play.sh
```

From version 0.1.1 on, GitHub builds the released package from the tagged source and signs a record of it. With GitHub's `gh` tool, this checks
that a downloaded package is that build:

```
gh attestation verify ambient-0.1.1.fwsc --repo hatandspecs/generative-ambient-fm1-firmware --signer-repo zvenson/fm1-build
```

| Directory | Holds |
| --- | --- |
| `app/dsp/` | The sound: voices and filters, patches, scales, generator, echo and reverb |
| `app/` | The panel, the screen, MIDI, outputs and settings |
| `tools/` | Building and loading |
| `docs/` | The manual and its drawings |

![How the sound is made: notes, one voice, and what all voices share](docs/engine.svg)

## Credits and license

Copyright (C) 2026 Donald Natale. Written with Claude Code. Licensed under [GPL-3.0-only](LICENSE): it may be used, changed and shared, and
anyone who shares a changed version shares its source under the same license.

- Built on [fm1-base](https://github.com/tidelands/fm1-base) and [felucca-bsp](https://github.com/hugelton/felucca-bsp), which handle the
  FM-1's hardware. Their licenses and sources are in fm1-base's
  [LICENSING.md](https://github.com/tidelands/fm1-base/blob/main/LICENSING.md). `tools/setup.sh` fetches the exact version used.
- A built package also carries three small files from JieLi's AC79 SDK (Apache-2.0), fetched when it is built. They are not in this repository.
  Every license that applies to a package is in `THIRD-PARTY-LICENSES.txt` beside it on the release.
- [M-Flasher](https://github.com/tidelands/m-flasher) and m-bootloader are by Julius Vitkauskas.
