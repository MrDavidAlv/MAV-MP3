#!/usr/bin/env python3
"""Fill in and check the MP3UI.BIN header. Usage: mkheader.py resident.bin tail.bin output.bin
Header (8 words): {'MP3U', entry, size, crc32 (of the rest), bss_end, version, tail size, tail crc32}.
The loader checks the first 6; mav_entry compares the tail in flash with the last two (src/core/overlay.h)."""
import sys, struct, zlib
d = bytearray(open(sys.argv[1], 'rb').read())
d += b'\0' * (-len(d) % 4)
t = bytearray(open(sys.argv[2], 'rb').read())
t += b'\0' * (-len(t) % 4)
open(sys.argv[2], 'wb').write(t)
magic, entry, size, crc, bss_end, ver, tsz, tcrc = struct.unpack_from('<8I', d, 0)
assert magic == 0x5533504D, 'missing MP3U header'
assert 0x851020 <= entry < 0x851000 + len(d), 'entry point outside the image'
assert 0x851000 + len(d) <= bss_end <= 0x867400, 'bss outside the free RAM region'
assert 64 <= len(t) <= 0x48000, f'unexpected tail size: {len(t)}'
struct.pack_into('<II', d, 24, len(t), zlib.crc32(bytes(t)) & 0xFFFFFFFF)
struct.pack_into('<I', d, 8, len(d))
struct.pack_into('<I', d, 12, zlib.crc32(bytes(d[24:])) & 0xFFFFFFFF)
open(sys.argv[3], 'wb').write(d)
print(f'{sys.argv[3]}: {len(d)} bytes, entry {entry:#x}, bss up to {bss_end:#x}, crc {zlib.crc32(bytes(d[24:])) & 0xFFFFFFFF:08x} · '
      f'tail {len(t)} bytes, crc {zlib.crc32(bytes(t)) & 0xFFFFFFFF:08x}')
