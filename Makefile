# MAV — build and flash
#
#   make device      build MAV for the player (Cortex-M4, cpu1 of the SL6801)  → build/MP3UI.BIN, build/tail.bin
#   make image       the flash zone: loader + boot image + MAV + languages      → build/zone.bin
#   make patches     the three firmware patches, from YOUR flash dump           → private/patches/
#   make check       is the player connected, and in which mode?
#   make backup      save the whole flash of the player (bootloader mode)       → private/backups/
#   make flash       install MAV on the player (bootloader mode)
#   make restore     back to the factory firmware (bootloader mode)
#   make i18n        check the translations and rebuild the language pack
#   make clean
#
# Generated files go to build/. Your own data (flash dump, backups, patched firmware blocks) lives in private/: it holds
# the manufacturer's code and your settings, and is never committed. See docs/FLASHING.md.

ARM      ?= arm-none-eabi
PY       ?= $(if $(wildcard .venv/bin/python),.venv/bin/python,python3)
B        := build
ARM_CFLAGS := -mcpu=cortex-m4 -mthumb -mfloat-abi=soft -Os -ffreestanding -fno-builtin -nostdlib \
              -Wall -Wextra -Wno-unused-function
SRC      := $(shell find src -name '*.h')

.PHONY: all device image patches check backup flash restore i18n clean
all: image

$(B):
	@mkdir -p $(B)

device: $(B)/MP3UI.BIN
$(B)/MP3UI.BIN: device/entry.c device/mav.ld device/sys.h device/keys.h $(SRC) | $(B)
	$(ARM)-gcc $(ARM_CFLAGS) -Isrc -Idevice -T device/mav.ld -o $(B)/mav.elf device/entry.c -lgcc
	$(ARM)-objcopy -O binary -R '.ovp_*' -R '.ova_*' -R '.xip' $(B)/mav.elf $(B)/mav_raw.bin
	$(ARM)-objcopy -O binary -j '.ovp_*' -j '.ova_*' -j '.xip' $(B)/mav.elf $(B)/tail.bin
	$(PY) tools/check_calls.py $(B)/mav.elf
	$(PY) tools/mkheader.py $(B)/mav_raw.bin $(B)/tail.bin $@

i18n:
	$(PY) tools/i18n.py all

image: $(B)/zone.bin
$(B)/zone.bin: $(B)/MP3UI.BIN loader/loader.c loader/loader.ld loader/stub.S loader/legacy_games.bin loader/bootimage.bin src/core/strings.tsv
	$(PY) tools/i18n.py pack
	$(PY) tools/mkimage.py

patches: image
	$(PY) tools/mkpatch_ebook.py
	$(PY) tools/mkpatch_autostart.py
	$(PY) tools/mklogo.py

check:
	@tools/flash.sh check
backup:
	tools/flash.sh backup
flash: image
	tools/flash.sh install
restore:
	tools/flash.sh restore

clean:
	rm -rf $(B)
