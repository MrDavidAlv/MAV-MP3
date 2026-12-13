#!/usr/bin/env python3
"""BOOT LOGO PATCH: firmware sector 0x147000 shows MAV's boot screen instead of the manufacturer's hourglass.
Right after initialising the LCD and clearing it to black (init in RAM 0x805242), the FIRM calls 0xD474EC, which does
    0x808398(x=0, y=0x3C, w=0x80, h=0x28, buf=0xCB1D36, 0)   → 128x40 RGB565 LE hourglass (flash 0xB1D36)
Patch (only 3 changes inside that function; none of our code runs this early):
    0xD474F6 movs r3,#0x28 → movs r3,#0xA0   (height 160)
    0xD474FA movs r1,#0x3C → movs r1,#0      (y = 0)
    0xD47508 literal 0xCB1D36 → 0xD93000      (the 128x160 boot image in the free zone, flash 0x193000)
    0xD47506 (padding nop before the literal, never executed) = compensation so the FIRM CRC16 stays the same.
Outputs in private/patches/: sector_147000_logo.bin and sector_147000_original.bin (to undo it)."""
import os, sys, struct, binascii
from capstone import Cs, CS_ARCH_ARM, CS_MODE_THUMB, CS_MODE_MCLASS
R = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
OUT = os.path.join(R, 'private/patches')   # patched firmware sectors: manufacturer code, never published
XIP, FIRM_OFF, FIRM_LEN, FIRM_CRC_AT = 0xC00000, 0x12000, 0x178568, 0x1101C
SECTOR, PAD, LIT = 0x147000, 0xD47506, 0xD47508
IMG_XIP = 0xD93000
PATCH = {0xD474F6: (('movs', 'r3, #0x28'), struct.pack('<H', 0x23A0), ('movs', 'r3, #0xa0')),
         0xD474FA: (('movs', 'r1, #0x3c'), struct.pack('<H', 0x2100), ('movs', 'r1, #0'))}
def die(m): sys.exit('ERROR: ' + m)
def crc16(b): return binascii.crc_hqx(b, 0xFFFF)
md = Cs(CS_ARCH_ARM, CS_MODE_THUMB | CS_MODE_MCLASS)
def dis1(buf, a): i = next(md.disasm(bytes(buf), a), None); return (i.mnemonic, i.op_str) if i else None

fl = bytearray(open(os.path.join(R, 'private/flash_dump.bin'), 'rb').read())
orig_crc = struct.unpack_from('<H', fl, FIRM_CRC_AT)[0]
def firm_crc(b): return crc16(b[FIRM_OFF:FIRM_OFF + FIRM_LEN])
if firm_crc(fl) != orig_crc: die('the original FIRM CRC does not match: is private/flash_dump.bin a full, intact dump?')
# what the player will hold: the other two patched sectors (autostart and Ebook filter)
dev = bytearray(fl)
dev[0x11C000:0x11D000] = open(os.path.join(OUT, 'sector_11C000_autostart.bin'), 'rb').read()
dev[0x124000:0x125000] = open(os.path.join(OUT, 'sector_124000_ebook.bin'), 'rb').read()
if firm_crc(dev) != orig_crc: die('the other patched sectors do not keep the CRC')
# check that the function is the expected one
f = 0xD474EC - XIP
if fl[f:f + 0x20].hex() != '07b5064b009300200190282380223c21c0f64cf703b05df804fb00bf361dcb00': die('0xD474EC is not the expected function: unsupported firmware')
if dis1(fl[0xD474FC - XIP:0xD474FC - XIP + 4], 0xD474FC) != ('bl', '#0x808398'): die('the call to 0x808398 is missing')
pat = bytearray(dev)
for pc, (old, new, new_dis) in PATCH.items():
    o = pc - XIP
    if dis1(fl[o:o + 2], pc) != old: die(f'unexpected instruction at 0x{pc:x}')
    pat[o:o + 2] = new
    if dis1(pat[o:o + 2], pc) != new_dis: die(f'wrong encoding at 0x{pc:x}')
lo = LIT - XIP
if struct.unpack_from('<I', fl, lo)[0] != 0xCB1D36: die('unexpected image literal')
struct.pack_into('<I', pat, lo, IMG_XIP)
po = PAD - XIP
if fl[po:po + 2] != b'\x00\xbf': die('the padding at 0xD47506 is not a nop')
# CRC16 compensation with the 16 padding bits (Gaussian elimination over GF(2), as in mkpatch_autostart.py)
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
changed = [i for i in range(len(fl)) if dev[i] != pat[i]]
if any(not SECTOR <= i < SECTOR + 0x1000 for i in changed): die('changes outside sector 0x147000')
# the CRC also holds starting from factory firmware (the compensations are independent)
solo = bytearray(fl); solo[SECTOR:SECTOR + 0x1000] = pat[SECTOR:SECTOR + 0x1000]
if firm_crc(solo) != orig_crc: die('the sector is not independent from the others')
img = os.path.join(R, 'loader/bootimage.bin')
if os.path.getsize(img) != 128 * 160 * 2: die('loader/bootimage.bin is not 128x160x2 bytes')
open(os.path.join(OUT, 'sector_147000_logo.bin'), 'wb').write(pat[SECTOR:SECTOR + 0x1000])
open(os.path.join(OUT, 'sector_147000_original.bin'), 'wb').write(fl[SECTOR:SECTOR + 0x1000])
print(f'sector_147000_logo.bin ready: {len(changed)} bytes changed ({", ".join(hex(XIP + i) for i in changed)}), '
      f'FIRM CRC 0x{firm_crc(pat):04X} (= original), padding = {pat[po:po + 2].hex()}')
for a in range(0xD474EC, 0xD4750C, 2):
    if a in PATCH or a == 0xD474FC:
        print(f'  0x{a:X}: {" ".join(dis1(pat[a - XIP:a - XIP + 4], a))}')
print(f'  0x{LIT:X}: .word 0x{struct.unpack_from("<I", pat, lo)[0]:08X}  (image in the free zone)')
