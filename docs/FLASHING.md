<div align="center">

# MAV · Flashing guide

**Install, update, back up and restore** · version 1.0.0

**English** · [Español](FLASHING.es.md)

<img src="media/flashing.gif" width="92%" alt="Flashing MAV step by step"/>

</div>

---

## Contents

- [Before you start](#before-you-start)
- [One-time setup](#one-time-setup)
- [Bootloader mode](#bootloader-mode)
- [First install](#first-install)
- [Updating MAV](#updating-mav)
- [Going back to the factory firmware](#going-back-to-the-factory-firmware)
- [What gets written](#what-gets-written)
- [Messages and what to do](#messages-and-what-to-do)
- [Your private folder](#your-private-folder)

---

## Before you start

- **A Linux computer.** Tested on Ubuntu 22.04. `pkexec` (PolicyKit) is used for USB access, so you need an account
  that can authenticate as administrator.
- **A data USB cable.** Some cheap cables only charge.
- **The right player.** Smartlink SL6801 with the factory firmware `K177_yp3_1.6.23`. You do not have to check this by
  hand: `make patches` stops if anything in your firmware is not exactly as expected.
- **Five quiet minutes.** You will hold a key during the whole process.

> ⚠️ Writing flash memory always carries some risk. MAV never writes the bootloader, makes backups before every write
> and verifies everything after it, but you use it at your own risk.

---

## One-time setup

MAV talks to the player's USB bootloader through **[smartlink_flash](https://github.com/ilyakurdyukov/smartlink_flash)**
by Ilya Kurdyukov: you clone and build it once into `third_party/` (it is not included in MAV).

```bash
sudo apt install gcc-arm-none-eabi python3-venv libusb-1.0-0-dev make git

git clone https://github.com/MrDavidAlv/MAV-MP3.git && cd MAV-MP3
git clone https://github.com/ilyakurdyukov/smartlink_flash.git third_party/smartlink_flash
make -C third_party/smartlink_flash                 # builds third_party/smartlink_flash/smtlink_dump
python3 -m venv .venv && .venv/bin/pip install -r tools/requirements.txt

make image                                          # builds build/zone.bin (no player needed)
```

---

## Bootloader mode

The SL6801 has a bootloader in its ROM that can read and write the flash over USB. To enter it:

1. **Switch the player OFF** with its power switch.
2. **Press and hold the bootloader key.** On the author's unit it is **⏭ NEXT**. It can differ between units: if
   step 4 does not say `301a:2800`, try again with another key.
3. **Plug the USB cable** into the computer while you keep holding the key. The screen stays dark.
4. **Check it**, still holding the key:

```console
$ make check
bootloader mode (301a:2800): ready to flash
```

<div align="center">

| `make check` says | Meaning |
|:--|:--|
| `bootloader mode (301a:2800): ready to flash` | ✅ go on |
| `normal mode (301a:2801): the player is on, as a USB disk` | the player was on: unplug, switch it off, start again |
| `no SL6801 player connected` | cable, port, or the key was released |

</div>

**Keep holding the key until the very end.** Releasing it ends bootloader mode.

---

## First install

All of this happens with the player in bootloader mode and the key held.

**1. Back up the whole flash** (first time only):

```console
$ make backup
Reading the whole flash (2 MB). The password prompt is for USB access...
Saved: private/backups/flash_20261213_150102.bin (and private/flash_dump.bin, used to build the patches).
```

**2. Build the firmware patches from your backup.** This does not touch the player. The tools check your firmware
byte by byte and refuse to continue if it is not the supported one:

```console
$ make patches                                  # (output shortened)
sector 0x124000: 6 bytes changed, padding 0xD247CE = 4750, FIRM CRC 0x9142
sector_11C000_autostart.bin ready: FIRM CRC 0x9142 (= original), padding 0xD1C29A = cc06
sector_147000_logo.bin ready: 7 bytes changed (...), FIRM CRC 0x9142 (= original)
```

**3. Flash.** It backs up every region it is about to write, writes, reads everything back and compares:

```console
$ make flash
Writing MAV (311865 bytes at 0x18B000) and the firmware patches (0x124000, 0x11C000, 0x147000)...
(backup of what was there: private/backups/before_*_20261213_150131.bin; psmp = your saved settings)
VERIFIED: everything was written correctly.
Done. Unplug the USB cable, release the key and switch the player ON.
```

**4. Unplug the cable, release the key and switch the player ON.** You will see the MAV boot screen, then the
companion on the home screen.

---

## Updating MAV

The firmware patches do not change between MAV versions, so an update only rewrites the MAV zone:

```bash
git pull
make image
# bootloader mode, key held
make flash
```

Your settings, companion and names are kept: they live in the firmware's settings store, which `make flash` never
writes (it only backs it up).

---

## Going back to the factory firmware

In bootloader mode, with the key held:

```console
$ make restore
Restoring the three firmware blocks as they came from the factory...
VERIFIED: factory firmware restored (MAV no longer starts).
```

The player boots into its original interface again. The MAV zone stays in flash, unused and harmless (it is space the
factory firmware never uses). Your complete backup in `private/backups/` is the last resort: keep it somewhere safe.

---

## What gets written

<div align="center">

| Flash | Size | What | When |
|:--|:--:|:--|:--|
| `0x000000–0x012000` | 72 KB | boot ROM and bootloader | **never** |
| `0x11C000` | 4 KB | firmware patch: autostart MAV | `make flash` · `make restore` |
| `0x124000` | 4 KB | firmware patch: menu filter | `make flash` · `make restore` |
| `0x147000` | 4 KB | firmware patch: boot logo | `make flash` · `make restore` |
| `0x18B000–0x1FC000` | up to 452 KB | MAV zone (free space in the factory layout) | `make flash` |
| `0x1FC000` | 16 KB | settings store | read for the backup, never written by the tools |

</div>

Each patched sector keeps the firmware's own CRC (`0x9142`) intact: two padding bytes inside the sector compensate the
change, so the firmware's integrity check still passes.

---

## Messages and what to do

<div align="center">

| Message | What to do |
|:--|:--|
| `ERROR: .../smtlink_dump not found` | Build the flasher: see [One-time setup](#one-time-setup). |
| `ERROR: the player must be in BOOTLOADER mode` | Follow [Bootloader mode](#bootloader-mode) again. |
| `NOTHING WAS READ` / `NOTHING WAS WRITTEN` | The password prompt was cancelled or the player was not ready. Nothing changed; try again. |
| `ERROR: missing ... Run: make image && make patches` | Run them, then `make flash`. |
| `... is not a full 2 MB SL6801 dump (make backup)` | The backup is incomplete: run `make backup` again. |
| `the original FIRM CRC does not match` | The dump is damaged or incomplete: `make backup` again. |
| `unexpected instruction ... this firmware is not the supported one` | Your firmware is different. **Stop here**: MAV does not support it. |
| `MISMATCH! Keep the player connected and run install again (or restore).` | Keep holding the key and run `make flash` again. |
| The screen stays black after switching on | Enter bootloader mode and run `make flash` again, or `make restore`. |

</div>

---

## Your private folder

Everything specific to your player stays in `private/`, which `.gitignore` keeps out of git. Never publish it: it
contains the manufacturer's code and your own settings.

```
private/
├── flash_dump.bin            your first full backup (input for make patches)
├── backups/
│   ├── flash_<date>.bin      every full backup
│   └── before_*_<date>.bin   what was in each region before every make flash
└── patches/
    ├── sector_*_original.bin the three sectors as they came from the factory (for make restore)
    └── sector_*_<name>.bin   the three patched sectors (for make flash)
```
