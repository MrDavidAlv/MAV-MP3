#!/usr/bin/env python3
"""AUTOSTART PATCH: firmware sector 0x11C000 so MAV starts by itself at power-on (built from private/flash_dump.bin):
  - the 7 Ebook page calls (0xD1C358..0xD1C37C) → boot stub (0xD8B000), as in the Ebook patch
  - 0xD1C302 `bl 0xD249A4` (create the HOME page) → home_hook (0xD8B080)
  - 0xD1C2B0 `bl 0xD1C038` (every new page) → page_hook (0xD8B0A0): takes over the screen during boot
  - 2 bytes at 0xD1C29A compensate the CRC16 so the FIRM partition keeps its original CRC.
Output in private/patches/: sector_11C000_autostart.bin (run after mkpatch_ebook.py)."""
import os, sys, struct, binascii
from capstone import Cs, CS_ARCH_ARM, CS_MODE_THUMB, CS_MODE_MCLASS
R = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
OUT = os.path.join(R, 'private/patches')   # patched firmware sectors: manufacturer code, never published
XIP, FIRM_OFF, FIRM_LEN, FIRM_CRC_AT = 0xC00000, 0x12000, 0x178568, 0x1101C
SECTOR, PAD = 0x11C000, 0xD1C29A
CALLS = {0xD1C358: (0xD20B04, 0xD8B000), 0xD1C35E: (0xD216F0, 0xD8B000), 0xD1C364: (0xD21B78, 0xD8B000),
         0xD1C36A: (0xD21FDC, 0xD8B000), 0xD1C370: (0xD201F8, 0xD8B000), 0xD1C376: (0xD20720, 0xD8B000),
         0xD1C37C: (0xD21128, 0xD8B000), 0xD1C302: (0xD249A4, 0xD8B080),
         0xD1C2B0: (0xD1C038, 0xD8B0A0)}   # every new page → page_hook (take the screen at boot)
def die(m): sys.exit('ERROR: ' + m)
def crc16(b): return binascii.crc_hqx(b, 0xFFFF)
md = Cs(CS_ARCH_ARM, CS_MODE_THUMB | CS_MODE_MCLASS)
def dis1(buf, a): i = next(md.disasm(bytes(buf), a), None); return (i.mnemonic, i.op_str) if i else None
def bl(pc, target):
    off = target - (pc + 4)
    if not -(1 << 24) <= off < (1 << 24) or off & 1: die('BL out of range')
    s = (off >> 24) & 1; i1 = (off >> 23) & 1; i2 = (off >> 22) & 1
    j1 = (~i1 ^ s) & 1; j2 = (~i2 ^ s) & 1
    return struct.pack('<HH', 0xF000 | (s << 10) | ((off >> 12) & 0x3FF), 0xD000 | (j1 << 13) | (j2 << 11) | ((off >> 1) & 0x7FF))
fl = bytearray(open(os.path.join(R, 'private/flash_dump.bin'), 'rb').read())
orig_crc = struct.unpack_from('<H', fl, FIRM_CRC_AT)[0]
if crc16(fl[FIRM_OFF:FIRM_OFF + FIRM_LEN]) != orig_crc: die('the original FIRM CRC does not match: is private/flash_dump.bin a full, intact dump?')
pat = bytearray(fl)
# start from the patched 0x124000 sector (ebook_filter) so the global CRC is computed over what the player will hold
p124 = open(os.path.join(OUT, 'sector_124000_ebook.bin'), 'rb').read()
pat[0x124000:0x125000] = p124
for pc, (old, new) in CALLS.items():
    o = pc - XIP
    if dis1(fl[o:o + 4], pc) != ('bl', f'#0x{old:x}'): die(f'unexpected instruction at 0x{pc:x}: this firmware is not the supported one')
    pat[o:o + 4] = bl(pc, new)
    if dis1(pat[o:o + 4], pc) != ('bl', f'#0x{new:x}'): die('wrong BL encoding')
po = PAD - XIP
pat[po:po + 2] = fl[po:po + 2]
def firm_crc(b): return crc16(b[FIRM_OFF:FIRM_OFF + FIRM_LEN])
base = firm_crc(pat); cols = []
for bit in range(16):
    t = bytearray(pat); t[po + bit // 8] ^= 1 << (bit % 8); cols.append(firm_crc(t) ^ base)
basis = {}
for i, c in enumerate(cols):
    v, m = c, 1 << i
    for hb in sorted(basis, reverse=True):
        if v >> hb & 1: v ^= basis[hb][0]; m ^= basis[hb][1]
    if v: basis[v.bit_length() - 1] = (v, m)
v, m = base ^ orig_crc, 0
for hb in sorted(basis, reverse=True):
    if v >> hb & 1: v ^= basis[hb][0]; m ^= basis[hb][1]
if v: die('no CRC compensation possible')
for bit in range(16):
    if m >> bit & 1: pat[po + bit // 8] ^= 1 << (bit % 8)
if firm_crc(pat) != orig_crc: die('CRC compensation failed')
changed = [i for i in range(len(fl)) if fl[i] != pat[i]]
if any(not (SECTOR <= i < SECTOR + 0x1000 or 0x124000 <= i < 0x125000) for i in changed): die('changes outside the allowed sectors')
open(os.path.join(OUT, 'sector_11C000_autostart.bin'), 'wb').write(pat[SECTOR:SECTOR + 0x1000])
prev = open(os.path.join(OUT, 'sector_11C000_ebook.bin'), 'rb').read()
d = sum(1 for i in range(0x1000) if prev[i] != pat[SECTOR + i])
print(f'sector_11C000_autostart.bin ready: FIRM CRC 0x{firm_crc(pat):04X} (= original), padding 0x{PAD:X} = {pat[po:po+2].hex()}')
print(f'  differences from the Ebook-only sector: {d} bytes')
for pc, (old, new) in sorted(CALLS.items()): print(f'  0x{pc:X}: {dis1(fl[pc-XIP:pc-XIP+4], pc)[1]} -> {dis1(pat[pc-XIP:pc-XIP+4], pc)[1]}')
