<div align="center">

<img src="docs/media/cover.gif" width="88%" alt="MAV running on the MP3 player"/>

# MAV

### Música · Amigo · Videojuegos

**A custom operating system for a cheap Chinese MP3 player.**<br>
Music, a virtual companion and six games, on a 128 × 160 screen and five keys.

[![Version](https://img.shields.io/badge/version-1.0.0-2f8cff)](CHANGELOG.md)
[![Chip](https://img.shields.io/badge/chip-Smartlink%20SL6801-555)](#the-player)
[![CPU](https://img.shields.io/badge/CPU-ARM%20Cortex--M4-0091BD?logo=arm&logoColor=white)](#how-it-works)
[![Language](https://img.shields.io/badge/C-freestanding%2C%20no%20libc-A8B9CC?logo=c&logoColor=white)](src)
[![Screen](https://img.shields.io/badge/screen-128%C3%97160%20ST7735S-ff9f43)](#the-player)
[![i18n](https://img.shields.io/badge/languages-ES%20%C2%B7%20EN%20%C2%B7%20PT%20%C2%B7%20FR-3ddc84)](src/core/strings.tsv)
[![License](https://img.shields.io/badge/License-Apache%202.0-green.svg)](LICENSE)
![Visitors](https://komarev.com/ghpvc/?username=MrDavidAlv&repo=MAV-MP3&label=Visitors&color=brightgreen)

**English** · [Español](README.es.md)

</div>

---

## Table of Contents

- [What is MAV?](#what-is-mav)
- [Features](#features)
- [How to play the games](#how-to-play-the-games)
- [MAV in real life](#mav-in-real-life)
- [The player](#the-player)
- [Quick Start](#quick-start)
- [Flashing, step by step](#flashing-step-by-step)
- [How it works](#how-it-works)
- [Project structure](#project-structure)
- [Documentation](#documentation)
- [Safety and recovery](#safety-and-recovery)
- [Known limitations](#known-limitations)
- [About me](#about-me)
- [Credits](#credits)
- [License](#license)

---

## What is MAV?

MAV is a complete user interface, written from scratch in C, for a no-name MP3 player that costs a few dollars online.
It replaces everything you see on the screen, while the factory firmware keeps running underneath as an invisible
engine: it still reads the SD card, decodes the audio and drives Bluetooth. MAV does everything else.

<div align="center">

| | |
|:--|:--|
| 🎵 **Música** | Your SD library by song, folder, artist and album, with a live visualizer, shuffle and repeat modes. |
| 🐾 **Amigo** | A virtual companion on the home screen. It eats, naps and plays, and you can dress it up. Eleven to choose from. |
| 🎮 **Videojuegos** | Six original games made for five keys, including a tiny 3D shooter. |
| 🎸 **And more** | A guitar tuner that listens through the built-in microphone, Bluetooth audio, 4 languages and 10 colours. |

</div>

> Nothing is removed from the player: MAV lives in flash space the factory firmware never used, and the firmware
> patches can be undone with one command.

---

## Features

<div align="center">

**The five keys:** <kbd>MENU</kbd> top · <kbd>VOL</kbd> bottom · <kbd>⏮</kbd> left · <kbd>⏭</kbd> right · <kbd>CENTRE</kbd> middle<br>
<sub>Almost everywhere, <kbd>MENU</kbd> goes back.</sub>

</div>

<table>
<tr>
<td align="center" valign="top" width="33%">
<img src="docs/media/boot.gif" width="230" alt="Power on"/><br>
<b>⚡ Power on</b><br>
<sub>The boot screen, then your companion says hi.</sub><br><br>
switch ON: boots from flash<br>
hold <kbd>MENU</kbd> 4 s: restart
</td>
<td align="center" valign="top" width="33%">
<img src="docs/media/home.gif" width="230" alt="Home screen"/><br>
<b>🏠 Home</b><br>
<sub>Your companion walks, talks, eats and naps.</sub><br><br>
<kbd>MENU</kbd> pet it · <kbd>VOL</kbd> feed it<br>
<kbd>⏮</kbd> play · <kbd>⏭</kbd> special move<br>
<kbd>CENTRE</kbd> open the apps
</td>
<td align="center" valign="top" width="33%">
<img src="docs/media/pets.gif" width="230" alt="Eleven companions"/><br>
<b>🐾 11 companions</b><br>
<sub>Each one with its own world, food and special move.</sub><br><br>
choose yours in <i>my buddy</i><br>
it greets you on the home screen
</td>
</tr>
<tr>
<td align="center" valign="top" width="33%">
<img src="docs/media/menu.gif" width="230" alt="Apps carousel"/><br>
<b>📱 Apps</b><br>
<sub>Your apps in an animated carousel.</sub><br><br>
<kbd>⏮</kbd> <kbd>⏭</kbd> browse<br>
<kbd>CENTRE</kbd> open<br>
<kbd>MENU</kbd> back home
</td>
<td align="center" valign="top" width="33%">
<img src="docs/media/music.gif" width="230" alt="Music player"/><br>
<b>🎵 Music</b><br>
<sub>Songs, folders, artists, albums, visualizer.</sub><br><br>
<kbd>CENTRE</kbd> play / pause<br>
<kbd>⏮</kbd> <kbd>⏭</kbd> previous / next<br>
<kbd>VOL</kbd> click: volume<br>
hold <kbd>VOL</kbd> 2 s: shuffle
</td>
<td align="center" valign="top" width="33%">
<img src="docs/media/games.gif" width="230" alt="Games"/><br>
<b>🎮 Games</b><br>
<sub>snake · stack · maze · toom · fly · bounce</sub><br><br>
<kbd>⏮</kbd> <kbd>⏭</kbd> choose · <kbd>CENTRE</kbd> play<br>
<a href="#how-to-play-the-games">controls of every game ↓</a>
</td>
</tr>
<tr>
<td align="center" valign="top" width="33%">
<img src="docs/media/companion.gif" width="230" alt="My buddy"/><br>
<b>🎨 My buddy</b><br>
<sub>Name, colour, glasses, scarf, hat and world.</sub><br><br>
<kbd>MENU</kbd> <kbd>VOL</kbd> row<br>
<kbd>⏮</kbd> <kbd>⏭</kbd> change<br>
<kbd>CENTRE</kbd> write · save
</td>
<td align="center" valign="top" width="33%">
<img src="docs/media/keyboard.gif" width="230" alt="Name keyboard"/><br>
<b>⌨️ Keyboard</b><br>
<sub>Write names: abc · ABC · 123, accents and ♥.</sub><br><br>
<kbd>⏮</kbd> <kbd>⏭</kbd> <kbd>MENU</kbd> <kbd>VOL</kbd> move<br>
<kbd>CENTRE</kbd> press the key<br>
⌫ erase · ◀ ▶ cursor · OK save
</td>
<td align="center" valign="top" width="33%">
<img src="docs/media/bluetooth.gif" width="230" alt="Bluetooth"/><br>
<b>🎧 Bluetooth</b><br>
<sub>Search, connect and auto-reconnect your earbuds.</sub><br><br>
<kbd>MENU</kbd> <kbd>VOL</kbd> move<br>
<kbd>CENTRE</kbd> on/off · search · connect<br>
hold <kbd>VOL</kbd> forget
</td>
</tr>
<tr>
<td align="center" valign="top" width="33%">
<img src="docs/media/tuner.gif" width="230" alt="Tuner"/><br>
<b>🎸 Tuner</b><br>
<sub>Listens through the built-in mic.</sub><br><br>
<kbd>⏮</kbd> <kbd>⏭</kbd> guitar · chromatic · uke · bass<br>
<kbd>VOL</kbd> Do Re Mi ↔ C D E<br>
<kbd>CENTRE</kbd> lock the string
</td>
<td align="center" valign="top" width="33%">
<img src="docs/media/settings.gif" width="230" alt="Settings"/><br>
<b>⚙️ Settings</b><br>
<sub>4 languages, 10 colours, sleep, brightness.</sub><br><br>
<kbd>MENU</kbd> <kbd>VOL</kbd> row<br>
<kbd>⏮</kbd> <kbd>⏭</kbd> change<br>
<kbd>CENTRE</kbd> on <i>done</i>: save
</td>
<td align="center" valign="top" width="33%">
<img src="docs/media/usb.gif" width="230" alt="USB"/><br>
<b>🔌 USB</b><br>
<sub>Plug it into a computer: the SD shows up as a drive.</sub><br><br>
copy your music, unplug<br>
the library updates itself
</td>
</tr>
</table>

<div align="center">
<sub>Every screen and every key in detail: <a href="docs/USER_GUIDE.md">user guide</a>.</sub>
</div>

---

## How to play the games

<div align="center">

| Game | <kbd>⏮</kbd> | <kbd>⏭</kbd> | <kbd>MENU</kbd> | <kbd>VOL</kbd> | <kbd>CENTRE</kbd> | Goal |
|:--|:--:|:--:|:--:|:--:|:--:|:--|
| 🐍 **snake** | turn left | turn right | pause | — | pause | Eat the apples and grow. There are no edges: you wrap around. 5 speeds; walls from level 2. |
| 🧱 **stack** | move left | move right | pause | drop fast | rotate | Complete rows. If the pile reaches the top: *stack overflow*. |
| 🌀 **maze** | left | right | up | down | exit | Reach the coin before the red ball catches you. Level 5 is SLAM mode: you only see what your lidar reaches. |
| 👾 **toom** | turn left | turn right | forward | laser | pause | Hunt every bug in 3 levels, then reach the portal. Pick up batteries (+35 ♥) and laser ammo. |
| 🛸 **fly** | flap | flap | pause | flap | flap | Fly through the gaps between the towers. A ♥ in a gap is worth 3 points. |
| 🏓 **bounce** | paddle left | paddle right | pause | — | launch | Break the 5 walls. Bugs take two hits. |

</div>

---

## MAV in real life

<div align="center">

<img src="docs/media/photos/bus-day.jpg" width="31%" alt="MAV on the bus, daytime"/>
<img src="docs/media/photos/bus-night.jpg" width="31%" alt="MAV on the bus at night"/>
<img src="docs/media/photos/bus-night-2.jpg" width="31%" alt="Music visualizer at night"/>

<img src="docs/media/photos/desk-companion.jpg" width="31%" alt="My buddy app"/>
<img src="docs/media/photos/desk-music.jpg" width="31%" alt="Now playing"/>
<img src="docs/media/photos/desk-games.jpg" width="31%" alt="Games app"/>

<sub>My everyday player on public transport. The photos were taken during development, so some screens show earlier
versions of the interface.</sub>

</div>

---

## The player

<div align="center">

| | |
|:--|:--|
| **Sold as** | "Portable MP3/MP4 player with screen" (generic, online marketplaces) |
| **SoC** | Smartlink **SL6801** (marked "Jointbees MP3"), dual-core ARM Cortex-M4 |
| **Flash** | 2 MB SPI NOR (the music lives on the microSD card) |
| **Screen** | 1.8" ST7735S, 128 × 160, RGB565 |
| **Keys** | 5: a click wheel with MENU, VOL, ⏮, ⏭ and a centre button |
| **Audio** | 3.5 mm jack, Bluetooth A2DP, built-in microphone |
| **Size** | 92 × 43 × 9 mm |
| **Factory firmware** | `K177_yp3_1.6.23` (the only one MAV supports) |

</div>

> **Is my player the same?** Plug it in while it is on. If `lsusb` shows `301a:2801`, it has the same chip family. MAV's
> tools then check, byte by byte, that your firmware is the supported one before they build anything.

---

## Quick Start

```bash
# 1. Tools (Ubuntu / Debian)
sudo apt install gcc-arm-none-eabi python3-venv libusb-1.0-0-dev make git

# 2. MAV and the USB flasher
git clone https://github.com/MrDavidAlv/MAV-MP3.git && cd MAV-MP3
git clone https://github.com/ilyakurdyukov/smartlink_flash.git third_party/smartlink_flash
make -C third_party/smartlink_flash
python3 -m venv .venv && .venv/bin/pip install -r tools/requirements.txt

# 3. Build
make image            # → build/zone.bin

# 4. With the player in bootloader mode (next section)
make check            # "bootloader mode (301a:2800): ready to flash"
make backup           # your whole 2 MB flash → private/backups/   (first time)
make patches          # the 3 firmware patches, made from YOUR backup
make flash            # write, read back, verify
```

---

## Flashing, step by step

<div align="center">
<img src="docs/media/flashing.gif" width="92%" alt="Flashing MAV: switch off, hold NEXT, plug the USB cable, run make, unplug, switch on"/>
</div>

<br>

<div align="center">

| # | Step | Details |
|:--:|:--|:--|
| 1 | **Switch OFF** | Slide the power switch to OFF. |
| 2 | **Hold ⏭** | Press and keep holding the bootloader key. On my unit it is **⏭ NEXT**; other units may use another key. |
| 3 | **Plug the USB cable** | Still holding the key, connect the player to the computer. `make check` must say `301a:2800`. |
| 4 | **Run the commands** | Keep holding. Run `make backup` (first time only), `make patches` and `make flash`. You are asked for your password once, for USB access (`pkexec`). |
| 5 | **Wait for VERIFIED** | The script reads everything back and prints `VERIFIED: everything was written correctly.` |
| 6 | **Unplug, release, switch ON** | Unplug the cable, release the key and switch the player on. MAV boots. |

</div>

The full guide, with updates, restoring and troubleshooting, is in **[docs/FLASHING.md](docs/FLASHING.md)**.

---

## How it works

MAV does not replace the factory firmware: it runs **inside** it. Three tiny patches (one 4 KB sector each, with the
firmware's CRC kept intact) make the firmware hand the screen and the keys over to MAV at power-on.

```mermaid
flowchart LR
    A([Power on]) --> B[Boot ROM<br/>never touched]
    B --> C[Factory firmware<br/>FreeRTOS · LVGL · FatFs · BT]
    C -->|patched hook<br/>sector 0x11C000| D[MAV loader<br/>flash 0x18F000]
    D -->|checks the CRC32,<br/>copies to RAM| E[MAV<br/>RAM 0x851000]
    E -->|draws every frame,<br/>reads the keys| F([Screen and keys])
```

The SL6801 has two cores. MAV runs on **cpu1**, inside the firmware's graphics task. Everything that touches the SD
card, the audio player, Bluetooth, the microphone or the settings store belongs to **cpu0**, so MAV never calls those
functions directly: it leaves a request in a mailbox, and a small messenger on cpu0 carries it out.

```mermaid
flowchart LR
    subgraph C1 [cpu1 · graphics task]
        UI[MAV<br/>apps · companion · games]
    end
    subgraph SH [shared RAM]
        BOX[(mailbox<br/>0x868000)]
    end
    subgraph C0 [cpu0 · firmware tasks]
        MSG[MAV messenger<br/>runs from flash]
        FW[firmware services<br/>SD library · player · BT · mic · settings]
    end
    UI -- request --> BOX
    BOX -- request --> MSG
    MSG --> FW
    FW -- result --> MSG
    MSG -- reply --> BOX
    BOX -- reply --> UI
```

RAM is the scarcest resource (MAV's resident part gets about 89 KB). Whatever is not always needed stays in flash and
is copied on demand: only the chosen companion and its scene, and only the app or game that is open.

<div align="center">

| Flash | Contents |
|:--|:--|
| `0x000000` | boot ROM and bootloader (**never written**) |
| `0x012000` | factory firmware, with 3 patched sectors: `0x11C000` autostart · `0x124000` menu filter · `0x147000` boot logo |
| `0x18B000` | **MAV zone**: stub · loader · boot image · MAV · overlays (companions, scenes, apps) · language pack |
| `0x1FC000` | the firmware's settings store (MAV keeps your settings there too) |

</div>

Everything else (the big picture, the boot chain, what happens in every frame, how apps are loaded, how drawing,
the mailbox and your settings work, the memory and flash maps, the build pipeline and **how MAV was built**) is
explained in **[docs/ARCHITECTURE.md](docs/ARCHITECTURE.md)**.

---

## Project structure

```
MAV-MP3/
├── src/                  MAV itself (header-only C, no libc, no floating point)
│   ├── mav.h             main loop, screens, app switching
│   ├── apps/             music · games · arcade · toom · companion · bluetooth · tuner · settings · menu
│   ├── pets/             the 11 companions, their scenes and the home screen
│   ├── gfx/              drawing, UTF-8 font, colour themes
│   ├── core/             settings, overlays, translations (strings.tsv), version
│   └── platform/         firmware interface (cpu1) and the cpu0 messenger
├── device/               entry point, linker script and key driver for the player
├── loader/               flash loader, boot stub and boot image
├── tools/                build, patch and flash tools
├── docs/                 guides, manuals, GIFs and photos
└── Makefile
```

---

## Documentation

<div align="center">

| Guide | What is inside |
|:--|:--|
| **[User guide](docs/USER_GUIDE.md)** | every screen and every key |
| **[Flashing guide](docs/FLASHING.md)** | install, update, back up, restore, troubleshooting |
| **[Architecture](docs/ARCHITECTURE.md)** | how it works and how it was built: boot, every frame, apps, drawing, two cores, memory and flash, build |
| **[Manual (PDF)](docs/manual/MAV-manual-en.pdf)** | the user manual, ready to print |
| **[Changelog](CHANGELOG.md)** | versions |
| **[Third-party notices](THIRD_PARTY_NOTICES.md)** | what MAV uses from other projects, and their licenses |

</div>

---

## Safety and recovery

- **The bootloader is never written.** The boot ROM area (`0x000000–0x012000`) is outside every write MAV makes, so
  bootloader mode is always there to recover from.
- **Backups first.** `make backup` saves your whole flash, and `make flash` saves every region before it writes it.
- **Verified writes.** After writing, everything is read back and compared byte by byte.
- **Your firmware stays yours.** The patches are generated from *your* dump and stay in `private/`, which is never
  committed. No vendor code is published in this repository.
- **Undo.** `make restore` puts the three firmware sectors back exactly as they came from the factory.

> ⚠️ This project writes to your device's flash memory. It has been tested many times on real hardware, with one
> firmware version, but you use it at your own risk.

---

## Known limitations

- Only the firmware `K177_yp3_1.6.23` is supported; the tools refuse anything else.
- Bluetooth is tested with earbuds and headphones. Some speakers are found but do not connect yet.
- The bootloader key differs between units. ⏭ NEXT works on mine; try the other keys if it does not on yours.
- The factory video, photo and e-book viewers are not part of MAV.

---

## About me

<div align="center">

<img src="https://github.com/MrDavidAlv.png" width="110" alt="mrdavidalv"/>

### Mario David Alvarez Vallejo · `mrdavidalv`

MAV started as a cheap MP3 player and an idea: make it truly mine.<br>
The idea is mine; I brought it to life with the help of AI.

[![GitHub](https://img.shields.io/badge/GitHub-mrdavidalv-181717?logo=github)](https://github.com/MrDavidAlv)
[![Instagram](https://img.shields.io/badge/Instagram-mrdavidalv-E4405F?logo=instagram&logoColor=white)](https://instagram.com/mrdavidalv)
[![Facebook](https://img.shields.io/badge/Facebook-mrdavidalv-1877F2?logo=facebook&logoColor=white)](https://facebook.com/mrdavidalv)
[![X](https://img.shields.io/badge/X-mrdavidalv-000000?logo=x)](https://x.com/mrdavidalv)

**If MAV made you smile, give it a ⭐ and share it with someone who has a forgotten MP3 player in a drawer.**

</div>

---

## Credits

MAV would not exist without these two projects. What exactly MAV uses from each, and their licenses, is in
[THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).

<div align="center">

| Project | Author | What MAV uses |
|:--|:--|:--|
| **[smartlink_flash](https://github.com/ilyakurdyukov/smartlink_flash)** | Ilya Kurdyukov | `smtlink_dump`, the tool behind every USB operation (backup, flash, verify, restore) and the reads of the player's memory that made the reverse engineering possible; its notes on bootloader mode and the firmware checksums. Downloaded and built separately, not included here. |
| **[Adafruit GFX Library](https://github.com/adafruit/Adafruit-GFX-Library)** | Adafruit Industries | the classic 5×7 font that MAV's text font starts from (BSD license). |

</div>

Thank you. ♥

---

## License

**Author**: Mario David Alvarez Vallejo<br>
**Repository**: [github.com/MrDavidAlv/MAV-MP3](https://github.com/MrDavidAlv/MAV-MP3)<br>
**Version**: 1.0.0<br>
**License**: Apache 2.0, see [LICENSE](LICENSE)

Third-party parts keep their own licenses: see [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md). MAV is an independent
project, not affiliated with the player's manufacturer or the chip vendor.
