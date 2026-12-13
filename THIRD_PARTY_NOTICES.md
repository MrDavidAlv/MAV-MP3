# Third-party notices

MAV is original work by Mario David Alvarez Vallejo, released under the Apache License 2.0 ([LICENSE](LICENSE)).
It stands on the work of the people below. This file says, honestly and precisely, what MAV takes from each one.

---

## smartlink_flash · Ilya Kurdyukov

**Repository:** [github.com/ilyakurdyukov/smartlink_flash](https://github.com/ilyakurdyukov/smartlink_flash)

The tool that talks to the SL6801's USB bootloader. **It is not included in this repository:** you clone and build it
yourself into `third_party/` ([docs/FLASHING.md](docs/FLASHING.md)), and it keeps its own terms. MAV uses:

| What | Where in MAV |
|:--|:--|
| `smtlink_dump` in bootloader mode: chip check, reading the flash, writing it and reading it back to verify | `make check`, `make backup`, `make flash`, `make restore` ([tools/flash.sh](tools/flash.sh)) |
| `smtlink_dump` in card-reader mode: reading the player's memory while it runs | [tools/device_status.sh](tools/device_status.sh) and the reverse engineering behind MAV |
| Its notes on the chip: bootloader mode (hold a key while plugging USB) and the USB IDs `301a:2800` / `301a:2801` | [docs/FLASHING.md](docs/FLASHING.md) |
| Its `fwhelper`: how the firmware checksums (CRC-16/CCITT) are computed | the patch tools keep them valid ([tools/mkpatch_ebook.py](tools/mkpatch_ebook.py)) |
| Its `simple_exec` command and example payload, to run test code on the player | the research before MAV (not part of this repository) |

None of its source code is copied into MAV.

---

## Adafruit GFX Library · the classic 5×7 font

**Repository:** [github.com/adafruit/Adafruit-GFX-Library](https://github.com/adafruit/Adafruit-GFX-Library) (`src/glcdfont.c`)

MAV's text font ([src/gfx/font.h](src/gfx/font.h)) starts from this font: 77 of its 95 ASCII characters are unchanged,
some lowercase letters and symbols were redrawn, and the accented letters, `ñ`, `ç`, `♥` and `·` were drawn for MAV.
Its license:

```text
Software License Agreement (BSD License)

Copyright (c) 2012 Adafruit Industries.  All rights reserved.

Redistribution and use in source and binary forms, with or without
modification, are permitted provided that the following conditions are met:

- Redistributions of source code must retain the above copyright notice,
  this list of conditions and the following disclaimer.
- Redistributions in binary form must reproduce the above copyright notice,
  this list of conditions and the following disclaimer in the documentation
  and/or other materials provided with the distribution.

THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE
ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE
LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF
SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS
INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN
CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE
POSSIBILITY OF SUCH DAMAGE.
```
