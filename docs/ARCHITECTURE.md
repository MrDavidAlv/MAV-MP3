<div align="center">

# MAV · Architecture

**How a custom interface runs inside a firmware it did not write** · version 1.0.0

**English** · [Español](ARCHITECTURE.es.md)

</div>

---

## Contents

- [Design principles](#design-principles)
- [The big picture](#the-big-picture)
- [Boot chain](#boot-chain)
- [Taking over the screen and the keys](#taking-over-the-screen-and-the-keys)
- [A frame, step by step](#a-frame-step-by-step)
- [Apps and screens](#apps-and-screens)
- [Drawing](#drawing)
- [Two cores, one mailbox](#two-cores-one-mailbox)
- [Saving your settings](#saving-your-settings)
- [Memory map](#memory-map)
- [Flash map](#flash-map)
- [Overlays: more code than RAM](#overlays-more-code-than-ram)
- [Translations](#translations)
- [Build pipeline](#build-pipeline)
- [How MAV was built](#how-mav-was-built)
- [Source map](#source-map)

---

## Design principles

1. **Live inside the firmware, do not replace it.** The factory firmware already knows how to read FAT, decode MP3,
   talk A2DP and charge the battery. MAV keeps it running and takes over only what you see and touch.
2. **Never touch what cannot be recovered.** The bootloader area is never written; every patched firmware sector keeps
   the firmware's CRC; every write is backed up first and verified after.
3. **Freestanding C.** No libc, no floating point (fixed-point maths everywhere, even in the 3D game and the tuner),
   header-only modules compiled as a single translation unit.
4. **RAM is the budget.** About 89 KB for everything that must always be there; the rest is loaded from flash on demand.
5. **Your firmware stays yours.** Patches are generated on your machine from your own dump; no vendor code is published.

---

## The big picture

Think of the factory firmware as an engine and of MAV as a new dashboard. The engine keeps doing what it already does
well: playing MP3s, reading the SD card, talking Bluetooth, charging the battery. MAV replaces only the two tasks that
drew the screen and read the keys, so from then on everything you see and touch is MAV.

```mermaid
flowchart TB
    subgraph L3 [MAV · what you see and touch]
        APPS[apps · companion · games]
        CORE[screen router · drawing · translations · settings]
    end
    subgraph L2 [factory firmware · still running, now invisible]
        LV[LVGL task list<br/>2 tasks replaced by MAV]
        SV[FreeRTOS · FatFs · MP3 decoder · Bluetooth A2DP<br/>microphone · battery · settings store]
    end
    subgraph L1 [hardware]
        HW[SL6801: two Cortex-M4 cores · 2 MB SPI flash<br/>ST7735S 128 × 160 LCD · 5 keys on one ADC · radio · mic]
    end
    APPS --> CORE
    CORE -->|frames, through the firmware's LCD routine| LV
    CORE -->|requests, through the mailbox| SV
    LV --> HW
    SV --> HW
```

<div align="center">

| Layer | Who wrote it | Lives in |
|:--|:--|:--|
| MAV (this repository) | the author of MAV | flash `0x18B000…` (MAV zone), copied to RAM `0x851000` |
| Three small patches | generated on your PC from your firmware | three 4 KB sectors of the firmware |
| Factory firmware | the vendor (not published here) | flash `0x012000…` |
| Boot ROM and bootloader | the chip vendor | flash `0x000000–0x012000`, **never written** |

</div>

---

## Boot chain

```mermaid
sequenceDiagram
    autonumber
    participant ROM as Boot ROM + bootloader
    participant FW as Factory firmware (cpu1 UI task)
    participant ST as Stub · flash 0x18B000
    participant LD as Loader · flash 0x18F000
    participant MAV as MAV · RAM 0x851000
    ROM->>FW: start FreeRTOS, LVGL, FatFs, BT
    FW->>FW: LCD init, draw the boot image (patch 0x147000 → MAV boot screen)
    FW->>ST: create the HOME page (patch 0x11C000 → home_hook)
    ST->>FW: create the original home page (firmware stays consistent)
    ST->>LD: autostart
    LD->>LD: copy MP3UI.BIN from flash 0x19D000 (or the SD card if damaged), check header and CRC32
    LD->>MAV: mav_entry()
    MAV->>FW: replace LVGL's refresh and key tasks, check the overlay tail CRC
    MAV-->>FW: return: the firmware keeps running underneath
```

- **0x147000 (boot logo):** 7 bytes make the firmware draw a full-screen 128 × 160 image from the MAV zone instead of
  its hourglass, right after the LCD is initialised. The loader later reuses the same image for its loading bar.
- **0x11C000 (autostart):** the call that creates the home page goes to `home_hook`, which creates the original page
  and then starts the loader. The calls that create the e-book pages are redirected too.
- **0x124000 (menu filter):** a click on the firmware's e-book icon goes through `ebook_filter`, which starts MAV as
  well. It was MAV's original entry point and remains as a second way in.

Each sector also carries two compensation bytes so that the CRC16 of the whole firmware partition stays `0x9142`.

---

## Taking over the screen and the keys

<div align="center">

| | Firmware | MAV |
|:--|:--|:--|
| **Screen** | LVGL's refresh task | replaced by `ui_hook()`; MAV draws through the firmware's own DMA routine, without touching the LCD configuration |
| **Keys** | LVGL's input task | replaced by `key_hook()`: MAV reads the key ADC every 20 ms and debounces it (minimum of 4 readings, released after 3 idle ones) |
| **Pages** | still created underneath | never shown: MAV covers the screen, including its own USB screen |

</div>

The five keys share one ADC line (a resistor ladder), so only one key can be read at a time. <kbd>VOL</kbd> is
delivered on release; holding it produces a *hold* event at 700 ms and *repeat* events every 150 ms. Games read the
held key directly.

---

## A frame, step by step

After `mav_entry()` returns, the firmware's own LVGL scheduler keeps calling MAV's two hooks on cpu1. Nothing else of
MAV runs on its own: there is no thread, no interrupt and no `malloc`.

<div align="center">

| Every | Hook | What it does |
|:--|:--|:--|
| 20 ms | `key_hook()` | one ADC reading; a key is decided by the minimum of 4 readings (80 ms) and released after 3 idle ones; <kbd>VOL</kbd> becomes *click*, *hold* or *repeat*; events go into an 8-slot queue; holding <kbd>MENU</kbd> 4 s outside a game resets the chip |
| ~33 ms (≈ 30 fps) | `ui_hook()` | waits if the previous LCD transfer is still running (after 0.3 s it rescues the firmware's driver); feeds the watchdog; reads the battery every 2 s; hands the queued keys to the screen router; draws the whole frame; sends it to the LCD |

</div>

```mermaid
sequenceDiagram
    participant ADC as key ADC
    participant K as key_hook · 20 ms
    participant Q as key queue
    participant U as ui_hook · 33 ms
    participant R as screen router · mav.h
    participant A as open app
    participant L as firmware DMA → LCD
    ADC->>K: one reading
    K->>Q: MENU · VOL · ⏮ · ⏭ · CENTRE · hold · repeat
    U->>R: ui_input(key) for every queued key
    R->>A: input(key)
    U->>R: ui_tick(now)
    R->>A: tick(now): draw into the frame buffer
    U->>L: 128 × 160 × 16 bit, bytes swapped to the LCD order
```

When the screen goes to sleep, MAV stops sending frames and cpu0 switches the backlight off; the music keeps playing
and the first key only wakes the screen up.

---

## Apps and screens

`src/mav.h` is a small screen router: **home ↔ app carousel ↔ apps**, with an iris transition of 280 ms. Music and
Bluetooth are always in RAM; every other app is a loadable chunk that starts with the same table:

```c
typedef struct {
	uint32_t magic;                        /* APP_MAGIC + app id, checked after loading */
	void (*enter)(uint32_t now);           /* the app opens: reset its state */
	int  (*input)(int key, uint32_t now);  /* one key; returns 1 to leave */
	void (*tick)(uint32_t now);            /* every frame: update and draw the whole screen */
	int  (*busy)(void);                    /* 1 = MENU belongs to the app (no 4 s reset) and the screen does not sleep */
} app_api_t;
```

Opening an app copies its chunk from the flash tail into LVGL's 20 KB draw buffer, reads it back to verify the copy,
checks the magic number and calls `enter`. When the app returns 1, MAV compares the settings with the copy it took when
the app opened; if anything changed, they are saved (see [Saving your settings](#saving-your-settings)).

---

## Drawing

- **One frame buffer:** `fb[128 × 160]`, RGB565, 40 KB of MAV's RAM. Every frame is drawn from scratch, so there is no
  "dirty rectangle" bookkeeping and no tearing between apps.
- **Primitives** (`src/gfx/gfx.h`): pixels with transparency, rectangles, rounded rectangles, lines, circles,
  ellipses, triangles and arcs, all clipped to the screen.
- **Text** (`src/gfx/font.h`): a 5×8 font with UTF-8 decoding (á é í ó ú ñ ü ç à â ã è ê … ¡ ¿ ♥ ·) at any integer
  scale; every string passes through `tr()` while it is drawn, so changing the language needs no restart.
- **Themes** (`src/gfx/theme.h`): the 10 interface colours change the accent colours (`C_ACCENT`, `C_ACCENT2`).
  Companions use their own fixed palette (`K_*`), so they keep their colours whatever the theme.
- **Companions and scenes are drawn by code** from shapes and small coordinate tables, not stored as images. Every
  pose is a function of the time, so their animations cost no memory.
- **Integers only:** a 91-entry sine table, 16.16 fixed point in the 3D game, and the YIN pitch detector of the tuner
  (de Cheveigné and Kawahara, 2002) written with integers.

---

## Two cores, one mailbox

The SL6801 runs two Cortex-M4 cores. The firmware's graphics task, and therefore MAV, runs on **cpu1**. The database
of the SD card, FatFs, the audio player, Bluetooth, the microphone, the settings store and even the firmware's
`malloc` belong to **cpu0**. Calling them from cpu1 hangs the player, so MAV never does.

```mermaid
flowchart LR
    subgraph C1 [cpu1 · graphics task · every frame]
        UI[MAV apps]
        RD[reads shared memory directly<br/>player state · song position · BT state]
    end
    subgraph SH [shared RAM]
        BOX[(mailbox 0x868000<br/>requests · replies · counters)]
    end
    subgraph C0 [cpu0 · firmware timer task]
        MSG[messenger<br/>runs in place from flash]
        PRV[private stack]
        FW[firmware services]
    end
    UI -- write request --> BOX
    MSG -- poll --> BOX
    MSG --> FW
    MSG --- PRV
    FW -- result --> MSG
    MSG -- write reply --> BOX
    BOX --> UI
    RD -.-> UI
```

- The **messenger** is hooked into a periodic firmware timer callback on cpu0. It runs in place from flash and uses its
  own private stack, because the firmware's timer task has only 2 KB.
- It sequences what the firmware expects: for example it stops the player before a new *play*, holds a Bluetooth
  connect until the inquiry has finished, and opens the microphone capture exactly as the firmware's recorder does.
- MAV's side only **reads** firmware memory directly; anything that changes state goes through the mailbox.

<div align="center">

| Through the mailbox | Examples | How |
|:--|:--|:--|
| **commands** (queue of 8) | play/pause, next, previous, play song *n*, play mode, volume · Bluetooth on/off, search, connect, disconnect, forget · rescan the library · backlight | cpu1 writes them; the messenger runs them in order, in the sequence the firmware expects |
| **queries** (one at a time) | song paths, the current song, artist and album rows | the answer comes back as text in the mailbox |
| **settings** | read at power-on · save after an app | 64 bytes in the firmware's settings store |
| **microphone** | while the tuner is open | samples arrive in a shared ring; capture closes by itself 300 ms after the tuner stops asking |
| **read directly** (no request) | player state, song position, Bluetooth state, battery | cpu1 only reads |

</div>

---

## Saving your settings

- Everything MAV remembers fits in **64 bytes** (`cfg_t`, `src/core/config.h`): the companion, its name and yours,
  colour, accessories and scene, language, interface colour, screen timeout, brightness, player view and the game
  records, plus a checksum.
- At power-on MAV asks cpu0 to read them from the firmware's settings store (PSMP, flash `0x1FC000`) while the boot
  image is on screen (1.5 s at most). Missing or damaged → defaults.
- Changes are saved **when you leave an app**, never while you are still editing, and the write is done by cpu0
  through the firmware's own settings functions.

---

## Memory map

<div align="center">

| RAM | Size | Used by |
|:--|:--:|:--|
| `0x825A50–0x82AA50` | 20 KB | LVGL's draw buffer, unused while MAV runs → **the open app or game** (overlay) |
| `0x851000–0x867400` | ~89 KB | **MAV resident**: header, code, data, companion slots, bss |
| `0x867400–0x867F00` | 2.75 KB | the messenger's private stack |
| `0x868000` | — | **mailbox** between cpu1 and cpu0 |
| `0x868D00–0x86AA00` | ≤ 7.25 KB | the music library index MAV builds (folders, sorted lists) |

</div>

---

## Flash map

The SPI NOR flash is 2 MB. MAV only uses space the factory layout leaves empty, plus three 4 KB patches.

<div align="center">

| Flash | XIP | Contents |
|:--|:--|:--|
| `0x000000` | — | boot ROM area and bootloader · **never written** |
| `0x012000` | `0xC12000` | factory firmware partition (CRC16 `0x9142`) |
| `0x11C000` | `0xD1C000` | ↳ patched sector: autostart |
| `0x124000` | `0xD24000` | ↳ patched sector: menu filter |
| `0x147000` | `0xD47000` | ↳ patched sector: boot logo |
| `0x18B000` | `0xD8B000` | **MAV zone** + `0x00000` stub, hooks, legacy launcher |
| `0x18F000` | `0xD8F000` | ↳ `+0x04000` loader |
| `0x193000` | `0xD93000` | ↳ `+0x08000` boot image (128 × 160 RGB565) |
| `0x19D000` | `0xD9D000` | ↳ `+0x12000` MAV resident image (`MP3UI.BIN`) |
| `0x1B4000` | `0xDB4000` | ↳ `+0x29000` overlay tail: companions, scenes, apps |
| `0x1D0000` | `0xDD0000` | ↳ `+0x45000` language pack |
| `0x1FC000` | `0xDFC000` | the firmware's settings store (PSMP), where MAV also keeps its settings |

</div>

The flash is memory-mapped at `0xC00000` (XIP), so code in the tail and the messenger can run in place.

---

## Overlays: more code than RAM

```mermaid
flowchart TB
    T[(overlay tail in flash<br/>0x1B4000)] -->|chosen companion| D[drawing slot<br/>MAV RAM]
    T -->|chosen background| S[scene slot<br/>MAV RAM]
    T -->|app being opened| A[app area<br/>LVGL buffer, 20 KB]
    A --- G1[games: snake · stack · maze]
    A --- G2[arcade: fly · bounce]
    A --- G3[toom]
    A --- G4[my buddy · settings · tuner · about · diagnostics]
```

- The linker script (`device/mav.ld`) places every companion drawing, scene and app in an `OVERLAY` with
  `NOCROSSREFS`: two chunks that share an address cannot call each other, and the linker enforces it.
- Every app starts with an `app_api_t` table (`enter`, `input`, `tick`, `busy`) and a magic number; MAV checks it after
  copying, and the whole tail is checked against a CRC32 stored in the image header.
- `tools/check_calls.py` fails the build if resident code calls straight into an overlay.

---

## Translations

Spanish is the source language: every string in the code is written in Spanish, and `tr()` translates it **while
drawing**. `tools/i18n.py` turns `src/core/strings.tsv` (about 470 strings × 4 languages) into a pack of FNV-1a hashes
plus text, stored in flash. Looking a string up is a binary search over the hashes. The tool also checks that every
translation fits the space its screen gives it, and that every glyph exists in MAV's font.

---

## Build pipeline

```mermaid
flowchart LR
    SRC[src/**/*.h<br/>device/entry.c] -->|arm-none-eabi-gcc -Os| ELF[mav.elf]
    ELF --> RES[MP3UI.BIN<br/>resident]
    ELF --> TAIL[tail.bin<br/>overlays]
    ELF -->|check_calls.py| OK{{no resident → overlay calls}}
    TSV[strings.tsv] -->|i18n.py| LANG[i18n.bin]
    LDR[loader/*.c *.S<br/>bootimage.bin] --> IMG
    RES --> IMG[mkimage.py]
    TAIL --> IMG
    LANG --> IMG
    IMG --> ZONE[(build/zone.bin)]
    DUMP[(private/flash_dump.bin<br/>your backup)] -->|mkpatch_ebook.py<br/>mkpatch_autostart.py<br/>mklogo.py| PAT[(private/patches/<br/>3 sectors)]
    ZONE --> FL[flash.sh]
    PAT --> FL
    FL -->|USB, bootloader mode| P([player])
```

<div align="center">

| Target | Does |
|:--|:--|
| `make device` | compiles MAV → `build/MP3UI.BIN` + `build/tail.bin` |
| `make image` | adds the loader, boot image and languages → `build/zone.bin` |
| `make i18n` | checks the translations and rebuilds the language pack |
| `make patches` | the three firmware sectors, from your dump → `private/patches/` |
| `make check` · `backup` · `flash` · `restore` | talk to the player (see the [flashing guide](FLASHING.md)) |

</div>

---

## How MAV was built

MAV was built from the outside in, without the vendor's source code or documentation, one verified step at a time.

1. **Back up first.** The whole 2 MB flash was read over USB in bootloader mode with `smtlink_dump`
   ([smartlink_flash](https://github.com/ilyakurdyukov/smartlink_flash), by Ilya Kurdyukov). That copy is the base for
   everything, and for undoing everything.
2. **Read the firmware.** The firmware (Thumb-2 code for the Cortex-M4) was disassembled with small Python scripts
   built on the [Capstone](https://www.capstone-engine.org/) disassembler, following cross-references from strings and
   known values to the pieces MAV needs: LVGL's task list, the page-creation calls, the LCD transfer routine, the key
   ADC, the player and Bluetooth managers, the settings store.
3. **Watch it live.** In card-reader mode, `smtlink_dump` can read the player's RAM while it runs, and RAM survives
   plugging the cable in. So a bug could be reproduced on the player and its whole state read and studied afterwards.
4. **Start small.** Tiny test programs, loaded into RAM over USB, learned to draw on the screen and to return to the
   firmware safely. The first permanent change turned the firmware's e-book icon into a games launcher; the autostart
   hook came later, and with it MAV's own boot screen.
5. **Respect the two cores.** Early hangs showed that the SD database, the player and Bluetooth belong to cpu0. That
   led to the mailbox and to the messenger that runs on cpu0.
6. **Out of RAM, load on demand.** When the resident part reached its ~89 KB limit, companions, scenes and apps moved
   to the flash tail as overlays, checked by CRC32.
7. **Check every step.** Patches are generated from your own dump and refused if the firmware is not the supported one;
   every flash write is read back and compared; the backup restores everything.

---

## Source map

<div align="center">

| Path | What |
|:--|:--|
| `src/mav.h` | main loop: screens, app switching, screen sleep, status bar |
| `src/apps/menu.h` | the app carousel |
| `src/apps/music.h` | library, player, visualizer |
| `src/apps/games.h` | games hub, snake, stack, maze |
| `src/apps/arcade.h` | fly and bounce |
| `src/apps/toom.h` | the 3D game (raycaster, 16.16 fixed point) |
| `src/apps/companion.h` | my buddy |
| `src/apps/bluetooth.h` | Bluetooth screen |
| `src/apps/tuner.h` | tuner (integer pitch detection at 8 kHz) |
| `src/apps/settings.h` | settings |
| `src/apps/about.h` | about |
| `src/apps/diag.h` | hidden diagnostics (hold <kbd>VOL</kbd> on the carousel) |
| `src/pets/` | companions, scenes, home screen, speech bubbles and particles |
| `src/gfx/` | primitives, UTF-8 font, themes |
| `src/core/` | settings, overlays, translations, version |
| `src/platform/fw.h` · `fw_mp3.h` | the firmware interface seen from cpu1 |
| `src/platform/cpu0.h` | the cpu0 messenger |
| `device/` | entry point, key driver, linker script |
| `loader/` | boot stub, loader, boot image |
| `tools/` | image builder, patch generators, translations, flashing |

</div>
