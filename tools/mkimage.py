#!/usr/bin/env python3
"""Build the MAV flash ZONE (flash 0x18B000 = XIP 0xD8B000), written by `make flash`:
  +0x00000 boot stub + Ebook filter (0x40) · +0x000F0 'JUEG' header + legacy games (0x100)
  +0x04000 LOADER (XIP 0xD8F000, loader/loader.c)
  +0x08000 BOOT IMAGE loader/bootimage.bin (128x160 RGB565 LE, flash 0x193000 = XIP 0xD93000): the firmware shows it at
           power-on once sector 0x147000 carries the tools/mklogo.py patch; the loader's loading screen reuses it
  +0x12000 MAV, resident part build/MP3UI.BIN (flash 0x19D000 = XIP 0xD9D000): the loader copies it to RAM at boot
  +0x29000 the TAIL build/tail.bin (flash 0x1B4000 = XIP 0xDB4000): companions, scenes and apps that MAV copies on
           demand (src/core/overlay.h); its size and CRC live in the MP3UI.BIN header
  +0x45000 the LANGUAGE PACK build/i18n.bin (flash 0x1D0000 = XIP 0xDD0000, src/core/i18n.h)
The firmware sectors 0x11C000/0x124000 never change with a new build: the filter stays at 0xD8B040, the stub at 0xD8B000.
Output: build/zone.bin"""
import os, struct, binascii, subprocess, sys
R = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
LD = os.path.join(R, 'loader'); OUT = os.path.join(R, 'build')
ZONE, PSMP = 0x18B000, 0x1FC000
def die(m): sys.exit('ERROR: ' + m)
def run(*a): subprocess.run(a, check=True)
def nm(elf): return subprocess.run(['arm-none-eabi-nm', elf], capture_output=True, text=True).stdout
def pad_to(blob, off, what):
    if len(blob) > off: die(f'{what} overflows into +0x{off:X}')
    blob += b'\xff' * (off - len(blob))

cc = ['arm-none-eabi-gcc', '-mcpu=cortex-m4', '-mthumb', '-mfloat-abi=soft', '-nostdlib']
run(*cc, '-Wl,-Ttext=0xD8B000', '-Wl,-e,stub', os.path.join(LD, 'stub.S'), '-o', os.path.join(OUT, 'stub.elf'))
run('arm-none-eabi-objcopy', '-O', 'binary', os.path.join(OUT, 'stub.elf'), os.path.join(OUT, 'stub.bin'))
run(*cc, '-Os', '-ffreestanding', '-fno-builtin', '-I', LD, '-T', os.path.join(LD, 'loader.ld'), os.path.join(LD, 'loader.c'),
    '-o', os.path.join(OUT, 'loader.elf'))
run('arm-none-eabi-objcopy', '-O', 'binary', os.path.join(OUT, 'loader.elf'), os.path.join(OUT, 'loader.bin'))
syms = nm(os.path.join(OUT, 'stub.elf'))
if '00d8b040 T ebook_filter' not in syms or '00d8b000 T stub' not in syms: die('stub/ebook_filter at the wrong address')
if '00d8f000 T mav_load' not in nm(os.path.join(OUT, 'loader.elf')): die('loader entry at the wrong address')

stub = open(os.path.join(OUT, 'stub.bin'), 'rb').read()
loader = open(os.path.join(OUT, 'loader.bin'), 'rb').read()
games = open(os.path.join(LD, 'legacy_games.bin'), 'rb').read(); games += b'\0' * (-len(games) % 4)
boot = open(os.path.join(LD, 'bootimage.bin'), 'rb').read()
ui = open(os.path.join(OUT, 'MP3UI.BIN'), 'rb').read()
tail = open(os.path.join(OUT, 'tail.bin'), 'rb').read()
lang = open(os.path.join(OUT, 'i18n.bin'), 'rb').read()

if len(stub) > 0xF0: die('stub too big')
if len(boot) != 128 * 160 * 2: die('loader/bootimage.bin is not 128x160x2 bytes')
magic, entry, size, crc, bss_end, ver = struct.unpack_from('<6I', ui)
if magic != 0x5533504D or size != len(ui) or binascii.crc32(ui[24:]) & 0xFFFFFFFF != crc: die('build/MP3UI.BIN is not valid (make device)')
tsz, tcrc = struct.unpack_from('<II', ui, 24)
if tsz != len(tail) or binascii.crc32(tail) & 0xFFFFFFFF != tcrc: die('build/tail.bin does not match MP3UI.BIN (make device)')
if lang[:4] != b'LANG': die('build/i18n.bin is not a language pack (make i18n)')

blob = bytearray(stub)
pad_to(blob, 0xF0, 'stub')
blob += b'JUEG' + struct.pack('<III', 1, len(games), binascii.crc_hqx(games, 0xFFFF)) + games
pad_to(blob, 0x4000, 'legacy games'); blob += loader
pad_to(blob, 0x8000, 'loader'); blob += boot
pad_to(blob, 0x12000, 'boot image'); blob += ui
pad_to(blob, 0x29000, 'MAV resident image'); blob += tail
pad_to(blob, 0x45000, 'tail'); blob += lang
if ZONE + len(blob) > PSMP: die('the zone overflows into the PSMP settings store (0x1FC000)')
open(os.path.join(OUT, 'zone.bin'), 'wb').write(blob)
print(f'build/zone.bin: {len(blob)} bytes -> flash 0x{ZONE:X}..0x{ZONE + len(blob):X}  (stub {len(stub)} B, legacy games {len(games)} B, '
      f'loader {len(loader)} B, boot image {len(boot)} B, MAV {len(ui)} B, tail {len(tail)} B, languages {len(lang)} B)')
