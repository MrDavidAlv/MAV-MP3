#!/usr/bin/env python3
"""MAV languages: Spanish (the language of the source code) + English, Portuguese and French.

The UI translates WHILE DRAWING: text()/text_len() look the Spanish string up (FNV-1a hash) in a language pack stored
in flash (src/core/i18n.h). This tool:
  extract  -> reads the visible strings of src/**/*.h and updates src/core/strings.tsv (es, en, pt, fr)
  check    -> no missing translation, none wider than the Spanish original, every glyph exists in the font
  pack     -> builds the language pack build/i18n.bin (it goes into flash, see tools/mkimage.py)
  all      -> extract + check + pack
Usage: tools/i18n.py [extract|check|pack|all] [--c-header FILE]   (--c-header also writes the pack as a C array)"""
import os, re, sys, struct, zlib
R = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
UI = os.path.join(R, 'src')
TSV = os.path.join(UI, 'core', 'strings.tsv')
LANGS = ['en', 'pt', 'fr']
FILES = ['pets/home.h', 'apps/menu.h', 'apps/music.h', 'apps/companion.h', 'apps/settings.h', 'apps/games.h',
         'apps/toom.h', 'apps/arcade.h', 'apps/tuner.h', 'apps/bluetooth.h', 'apps/about.h', 'mav.h', 'pets/pets.h', 'pets/kawaii.h']   # relative to src/
NAMES = {'gafitas', 'burbu', 'isaac', 'mochi', 'axi', 'axioma', 'miso', 'toby', 'claudito', 'chigüiro', 'cuy', 'mario', 'toom',
           'snake', 'stack', 'bluetooth', 'mp3ui', 'TOOM', 'BUGPOCALIPSIS', 'español', 'english', 'português', 'français',
         'MAV', 'Música', 'Amigo', 'Videojuegos', 'Mario David', 'Alvarez Vallejo', '@mrdavidalv', 'mrdavidalv', 'MrDavidAlv/MAV-MP3',
         'GitHub', 'Instagram', 'Facebook'}   # names: never translated
GLYPHS = set(" !\"#$%&'()*+,-./0123456789:;<=>?@ABCDEFGHIJKLMNOPQRSTUVWXYZ[\\]^_`abcdefghijklmnopqrstuvwxyz{|}~") | set('áéíóúñ¡¿♥·üÁÉÍÓÚÑÜ') | set('àâãçèêëîïôõùû')

def literals(src):
    """string literals of C code: a small lexer that skips comments and char literals; joins "a" USER_NAME "b" → "a~b"."""
    src = re.sub(r'_Static_assert\([^;]*;', '', src)
    toks, i, n = [], 0, len(src)
    while i < n:
        c = src[i]
        if src.startswith('//', i): i = src.find('\n', i); i = n if i < 0 else i; continue
        if src.startswith('/*', i): i = src.find('*/', i + 2); i = n if i < 0 else i + 2; continue
        if c == "'":
            j = i + 1
            while j < n and src[j] != "'": j += 2 if src[j] == '\\' else 1
            i = j + 1; toks.append(('x', None)); continue
        if c == '"':
            j, buf = i + 1, []
            while j < n and src[j] != '"':
                if src[j] == '\\': buf.append(src[j:j + 2]); j += 2
                else: buf.append(src[j]); j += 1
            toks.append(('s', ''.join(buf))); i = j + 1; continue
        if src.startswith('USER_NAME', i) and not (src[i - 1].isalnum() or src[i - 1] == '_'): toks.append(('s', '~')); i += len('USER_NAME'); continue
        if c.isspace(): i += 1; continue
        toks.append(('x', None)); i += 1
    out, cur = [], None
    for k, v in toks:
        if k == 's': cur = v if cur is None else cur + v
        else:
            if cur is not None: out.append(cur); cur = None
    if cur is not None: out.append(cur)
    def unesc(t):
        if '\\' not in t: return t
        b = t.encode('utf-8').decode('unicode_escape').encode('latin1')
        try: return b.decode('utf-8')
        except UnicodeDecodeError: return t
    return [unesc(t) for t in out]

def visible(t):
    if not re.search(r'[a-zA-ZáéíóúñÁÉÍÓÚÑ]{2}', t): return False
    if '\n' in t or re.fullmatch(r'[#.PEHAXBS]{16}|[.kmwygabr]{16}|[.oB]{8}', t) or len(t) > 90: return False   # maps, sprites
    if t in ('0123456789ABCDEF', 'ABC', 'abc', 'OK', '.text', 'root@axioma#', 'hack', 'F=ma', 'map', 'mp3ui_amigo') or 'abcdefghijklm' in t: return False
    if t.startswith(('.ova', '.ovp', '//')) or t.endswith(('.rodata', '.data', '.head')): return False
    if t.startswith(('.ov', '~/', '#ui', '-')) or '%' in t or t in NAMES: return False
    if t.startswith('mp3ui_') or t.endswith(('.h', '.bin')): return False
    if re.fullmatch(r'[a-z_]+\.[a-z]+', t): return False
    return True

def extract_strings():
    seen = []
    for f in FILES:
        for t in literals(open(os.path.join(UI, f), encoding='utf-8').read()):
            if visible(t) and t not in seen: seen.append(t)
    return seen

def read_tsv():
    d = {}
    if os.path.exists(TSV):
        for l in open(TSV, encoding='utf-8').read().split('\n')[1:]:
            if not l.strip(): continue
            c = l.split('\t'); c += [''] * (4 - len(c))
            d[c[0]] = c[1:4]
    return d

def write_tsv(es_list, d):
    with open(TSV, 'w', encoding='utf-8') as f:
        f.write('es\ten\tpt\tfr\n')
        for es in es_list: f.write('\t'.join([es] + d.get(es, ['', '', ''])) + '\n')

def glyphs(t): return len(t)   # (every Unicode character = one 6 px glyph)

# strings that MAY be wider than the Spanish original (reviewed: big centred title, short value on the right, or a label
# with room to spare): {Spanish string: extra glyphs allowed}
ALLOW = {'música': 1, 'mi amigo': 1, 'ajustes': 1, 'videos': 1, 'fotos': 1, 'libros': 1, 'carpetas': 1, 'grabadora': 2, 'alarma': 1,
         'pelis y clips': 2, 'despiértame ♥': 1, 'raíz': 2, 'gafas': 3, 'bufanda': 1, 'menta': 1, 'coral': 1, 'pecera': 3, 'prado': 1,
         'cuarto': 1, 'llano': 1, 'rojo': 4, 'turquesa': 1, 'lima': 2, 'plata': 1, 'nunca': 1, 'mover': 1, 'girar': 2, 'salir': 1,
         'nivel': 1, 'récord ': 1, 'listo': 1, 'laberinto': 0, 'idioma': 2,
         'afinador': 1, 'cromático': 2, 'sígueme': 2, 'escanéame ♥': 1,
         'MAV empezó con un MP3 barato y una idea: hacerlo de verdad mío.': 12,   # paragraphs: wrapped to the screen
         'La idea es mía; la hice realidad con ayuda de la IA.': 12}   # (afinador: menu title, 'bluetooth' fits; cromático: between the arrows, plenty of room)

def check_strings(es_list, d, quiet=False):
    bad = 0
    for es in es_list:
        tr = d.get(es, ['', '', ''])
        for i, L in enumerate(LANGS):
            t = tr[i]
            if not t: bad += 1; (quiet or print(f'  MISSING {L}: {es!r}')); continue
            if glyphs(t) > glyphs(es) + max(1 if glyphs(es) <= 4 else 0, ALLOW.get(es, 0)):
                bad += 1; (quiet or print(f'  TOO LONG {L} ({glyphs(t)} > {glyphs(es)}): {es!r} → {t!r}'))
            miss = [ch for ch in t if ch not in GLYPHS]
            if miss: bad += 1; (quiet or print(f'  NO GLYPH {L} {miss}: {t!r}'))
            if es.count('~') != t.count('~'): bad += 1; (quiet or print(f'  NAME "~" {L}: {es!r} → {t!r}'))
    return bad

def fnv(b):
    h = 0x811C9DC5
    for x in b: h = ((h ^ x) * 0x01000193) & 0xFFFFFFFF
    return h

def build_pack(es_list, d, header=None):
    """format: 'LANG' · version · string count · 3 tables {hash u32, offset u32} sorted by hash · UTF-8 strings\\0
       · crc32 at the end of the header (word 3 = crc of everything after the header)"""
    n = len(es_list)
    hs = [fnv(es.encode()) for es in es_list]
    assert len(set(hs)) == n, 'hash collision between two strings'
    order = sorted(range(n), key=lambda i: hs[i])
    blob = bytearray(); offs = {}
    tables = []
    hdr_size, tab_size = 16, n * 8
    base = hdr_size + 3 * tab_size
    for li in range(3):
        tab = bytearray()
        for i in order:
            t = d[es_list[i]][li].encode() + b'\0'
            if t not in offs: offs[t] = base + len(blob); blob += t
            tab += struct.pack('<II', hs[i], offs[t])
        tables.append(tab)
    body = b''.join(tables) + bytes(blob)
    hdr = struct.pack('<4sHHII', b'LANG', 1, n, len(body), zlib.crc32(body))
    pack = hdr + body
    os.makedirs(os.path.join(R, 'build'), exist_ok=True)
    open(os.path.join(R, 'build', 'i18n.bin'), 'wb').write(pack)
    if header:
        with open(header, 'w') as f:
            f.write('/* GENERATED by tools/i18n.py (do not edit): the language pack as a C array */\n')
            f.write('static const uint8_t lang_pack_data[%d] = {\n' % len(pack))
            for i in range(0, len(pack), 24): f.write('\t' + ','.join(str(x) for x in pack[i:i + 24]) + ',\n')
            f.write('};\n')
    return len(pack)

if __name__ == '__main__':
    args = sys.argv[1:]
    header = None
    if '--c-header' in args:
        k = args.index('--c-header'); header = args[k + 1]; del args[k:k + 2]
    cmd = args[0] if args else 'all'
    if cmd not in ('extract', 'check', 'pack', 'all'): sys.exit('usage: tools/i18n.py [extract|check|pack|all] [--c-header FILE]')
    es_list = extract_strings(); d = read_tsv()
    if cmd in ('extract', 'all'):
        write_tsv(es_list, d); print(f'{len(es_list)} strings in {os.path.relpath(TSV, R)}')
    if cmd in ('check', 'all', 'pack'):
        bad = check_strings(es_list, d, quiet=cmd == 'pack')
        print(f'check: {"OK" if not bad else f"{bad} problems"}')
        if bad and cmd == 'pack': sys.exit(1)
    if cmd in ('pack', 'all') and not check_strings(es_list, d, quiet=True):
        print(f'pack: {build_pack(es_list, d, header)} bytes -> build/i18n.bin' + (f' and {header}' if header else ''))
