#!/usr/bin/env python3
"""Check that MAV's RESIDENT code never branches to or calls code inside the flash CHUNKS directly (apps in the LVGL
buffer, companion drawings and scenes): those slots change content depending on what is loaded, so a direct call would
run whatever happens to be there (a hang). The right way is through app_get()/ovp_get() (pointers from the table).
Usage: tools/check_calls.py [ELF]   (exits with 1 if it finds any)"""
import os, re, sys, subprocess
R = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
ELF = sys.argv[1] if len(sys.argv) > 1 else os.path.join(R, 'build/mav.elf')
secs = {}
for l in subprocess.check_output(['arm-none-eabi-objdump', '-h', ELF], text=True).split('\n'):
    p = l.split()
    if len(p) >= 4 and p[1].startswith('.'): secs[p[1]] = (int(p[3], 16), int(p[2], 16))   # vma, size
ovl = [(n, a, a + s) for n, (a, s) in secs.items() if n.startswith(('.ova_', '.ovp_'))]
lo, hi = secs['.text'][0], secs['.text'][0] + secs['.text'][1]
dis = subprocess.check_output(['arm-none-eabi-objdump', '-d', f'--start-address={lo:#x}', f'--stop-address={hi:#x}', ELF], text=True)
bad = []
for l in dis.split('\n'):
    m = re.match(r'\s*([0-9a-f]+):\s+(?:[0-9a-f]{4} ?){1,2}\s+(b\S*|bl|blx|cbn?z)\s+(?:r\d+,\s*)?([0-9a-f]+)\s*(<[^>]*>)?', l)
    if not m: continue
    t = int(m.group(3), 16)
    for n, a, b in ovl:
        if a <= t < b: bad.append(f'{int(m.group(1), 16):#x}: {m.group(2)} {t:#x} {m.group(4) or ""} → inside {n}')
print(f'resident code {lo:#x}–{hi:#x}: {len(bad)} direct branches into flash chunks')
for b in bad[:20]: print('  ' + b)
sys.exit(1 if bad else 0)
