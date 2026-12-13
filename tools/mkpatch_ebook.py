#!/usr/bin/env python3
"""EBOOK PATCH: firmware sectors 0x11C000 and 0x124000 (4 KB each), built from YOUR flash dump (private/flash_dump.bin).
  - the 7 calls that create the E-book pages (ids 12..18) → the boot stub (0xD8B000)
  - the main-menu icon click (0xD24838) → ebook_filter (0xD8B040), which starts the MAV loader
  - 2 padding bytes per sector are adjusted so the CRC16 of the FIRM partition does not change.
Outputs in private/patches/ (manufacturer code: never published): sector_<addr>_ebook.bin and sector_<addr>_original.bin."""
import sys, struct, binascii, subprocess, os
from capstone import Cs, CS_ARCH_ARM, CS_MODE_THUMB, CS_MODE_MCLASS

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
BACKUP = os.path.join(ROOT, 'private/flash_dump.bin')
IMG = os.path.join(ROOT, 'loader/legacy_games.bin')
BUILD = os.path.join(ROOT, 'build')
FD = os.path.join(ROOT, 'loader')
OUT = os.path.join(ROOT, 'private/patches')   # patched firmware sectors: manufacturer code, never published
os.makedirs(OUT, exist_ok=True)
XIP = 0xC00000
FREE_OFF, FREE_END = 0x18B000, 0x1FC000           # free zone (before the PSMP)
FIRM_OFF, FIRM_LEN, FIRM_CRC_AT = 0x12000, 0x178568, 0x1101C
STUB = XIP + FREE_OFF
EBOOK_FILTER = STUB + 0x40
# (4 KB sector, {call address: original target}, new target, padding used to compensate the CRC)
PATCHES = [
    (0x11C000, {0xD1C358: 0xD20B04, 0xD1C35E: 0xD216F0, 0xD1C364: 0xD21B78, 0xD1C36A: 0xD21FDC,
                0xD1C370: 0xD201F8, 0xD1C376: 0xD20720, 0xD1C37C: 0xD21128}, STUB, 0xD1C29A),  # ebook pages 12..18
    (0x124000, {0xD24838: 0xD1BFFC}, EBOOK_FILTER, 0xD247CE),   # main-menu icon click -> ebook_filter
]

def die(msg): sys.exit('ERROR: ' + msg)
def crc16(b): return binascii.crc_hqx(b, 0xFFFF)   # CRC-16/CCITT-FALSE, as computed by fwhelper (smartlink_flash, Ilya Kurdyukov)
md = Cs(CS_ARCH_ARM, CS_MODE_THUMB | CS_MODE_MCLASS)
def dis1(buf, addr):
    i = next(md.disasm(bytes(buf), addr), None)
    return (i.mnemonic, i.op_str) if i else None

def bl(pc, target):
    off = target - (pc + 4)
    if not -(1 << 24) <= off < (1 << 24) or off & 1: die('BL out of range')
    s = (off >> 24) & 1; i1 = (off >> 23) & 1; i2 = (off >> 22) & 1
    j1 = (~i1 ^ s) & 1; j2 = (~i2 ^ s) & 1
    hw1 = 0xF000 | (s << 10) | ((off >> 12) & 0x3FF)
    hw2 = 0xD000 | (j1 << 13) | (j2 << 11) | ((off >> 1) & 0x7FF)
    return struct.pack('<HH', hw1, hw2)

fl = bytearray(open(BACKUP, 'rb').read())
if len(fl) != 0x200000 or fl[:4] != b'HLKJ': die('private/flash_dump.bin is not a full 2 MB SL6801 dump (make backup)')
orig_crc = struct.unpack_from('<H', fl, FIRM_CRC_AT)[0]
if crc16(fl[FIRM_OFF:FIRM_OFF + FIRM_LEN]) != orig_crc: die('the original FIRM CRC does not match: is private/flash_dump.bin a full, intact dump?')
print(f'original FIRM CRC 0x{orig_crc:04X} (matches the table)')

# 1) boot stub
os.makedirs(OUT, exist_ok=True)
subprocess.run(['arm-none-eabi-gcc', '-mcpu=cortex-m4', '-mthumb', '-nostdlib', f'-Wl,-Ttext=0x{STUB:X}',
                '-Wl,-e,stub', os.path.join(FD, 'stub.S'), '-o', os.path.join(BUILD, 'stub.elf')], check=True)
subprocess.run(['arm-none-eabi-objcopy', '-O', 'binary', os.path.join(BUILD, 'stub.elf'),
                os.path.join(BUILD, 'stub.bin')], check=True)
stub = open(os.path.join(BUILD, 'stub.bin'), 'rb').read()
if len(stub) > 0xF0: die('stub + filter too big')
img = open(IMG, 'rb').read()
img += b'\0' * (-len(img) % 4)
blob = bytearray(stub + b'\xff' * (0xF0 - len(stub)))
blob += b'JUEG' + struct.pack('<III', 1, len(img), crc16(img)) + img
if FREE_OFF + len(blob) > FREE_END: die('does not fit in the free zone')
if any(b != 0xFF for b in fl[FREE_OFF:FREE_OFF + len(blob)]): die('the free zone is not empty in your dump: was another mod installed?')
print(f'free zone check OK: stub {len(stub)} B, legacy games {len(img)} B')

# 2) patched sectors (each with its own CRC compensation)
syms = subprocess.run(['arm-none-eabi-nm', os.path.join(BUILD, 'stub.elf')], capture_output=True, text=True).stdout
if f'{EBOOK_FILTER:08x} T ebook_filter' not in syms: die('ebook_filter is not at 0x%X' % EBOOK_FILTER)
def firm_crc(buf): return crc16(buf[FIRM_OFF:FIRM_OFF + FIRM_LEN])
pat = bytearray(fl)
for sector, calls, target, pad in PATCHES:
    for pc, old in calls.items():
        o = pc - XIP
        if dis1(fl[o:o + 4], pc) != ('bl', f'#0x{old:x}'): die(f'unexpected instruction at 0x{pc:x}: this firmware is not the supported one')
        pat[o:o + 4] = bl(pc, target)
        if dis1(pat[o:o + 4], pc) != ('bl', f'#0x{target:x}'): die('wrong BL encoding')
    po = pad - XIP
    if fl[po:po + 2] != b'\x00\xbf' or dis1(fl[po - 2:po], pad - 2)[0] != 'pop': die(f'unexpected padding at 0x{pad:x}')
    if not sector <= po < sector + 0x1000: die('padding outside the sector')
    base = firm_crc(pat)
    cols = []
    for bit in range(16):
        t = bytearray(pat); t[po + bit // 8] ^= 1 << (bit % 8)
        cols.append(firm_crc(t) ^ base)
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
    open(os.path.join(OUT, f'sector_{sector:X}_original.bin'), 'wb').write(fl[sector:sector + 0x1000])
    open(os.path.join(OUT, f'sector_{sector:X}_ebook.bin'), 'wb').write(pat[sector:sector + 0x1000])
    nd = sum(1 for i in range(sector, sector + 0x1000) if fl[i] != pat[i])
    print(f'sector 0x{sector:X}: {nd} bytes changed, padding 0x{pad:X} = {pat[po:po+2].hex()}, FIRM CRC 0x{firm_crc(pat):04X}')
    for pc in calls: print(f'  0x{pc:X}: {dis1(fl[pc-XIP:pc-XIP+4], pc)[1]} -> {dis1(pat[pc-XIP:pc-XIP+4], pc)[1]}')
allowed = [range(sec, sec + 0x1000) for sec, *_ in PATCHES]
if any(fl[i] != pat[i] and not any(i in r for r in allowed) for i in range(len(fl))): die('changes outside the allowed sectors')
