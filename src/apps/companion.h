/* COMPANION APP: pick ONE companion, its name, your name, colour, accessories (glasses, scarf, hat) and background.
 * Shown live (scene and companion behind the list) and saved to flash when leaving (core/config.h).
 *   List (companion, name, human = your name, colour, glasses, scarf, hat, background, done):
 *          MENU/VOL up/down (MENU on the first row = exit) · ⏮/⏭ change the value · CENTRE = edit the name
 *          or, on "done", save and exit.
 *   Name: an on-screen keyboard under the name. ⏮/⏭/MENU/VOL move over the keys (they wrap; holding one repeats),
 *          CENTRE presses the key. Three pages of 30 keys (abc · ABC · 123 with accents and ♥; a capital goes back
 *          to abc by itself, like a phone's shift) and an action row: page · space · ◀ ▶ (move the cursor) · ⌫ (erase
 *          the letter before the cursor) · OK (save and hide the keyboard; an empty name keeps the old one).
 *          Up to 10 letters, inserted at the cursor.
 * Loadable app (core/overlay.h): everything lives in the .ova_companion chunk; its state resets when opened. */
#ifndef MAV_COMPANION_H
#define MAV_COMPANION_H
#include "menu.h"
#include "../core/overlay.h"

#define A_CODE  OSEC(".ova_companion.text")
#define A_ENTRY OSEC(".ova_companion.text") __attribute__((noinline))
#define A_DATA  OSEC(".ova_companion.rodata")
#define A_BSS   OSEC(".ova_companion.data")
#define AS(s) OSTR(".ova_companion.rodata", s)

enum { AR_PET, AR_NAME, AR_OWNER, AR_COLOR, AR_GLASSES, AR_SCARF, AR_HAT, AR_BG, AR_DONE, AR_N };
#define AM_ROWS 5                                 /* visible rows */
static const char am_label[AR_N][12] A_DATA = {"amigo", "nombre", "humano", "color", "gafas", "bufanda", "sombrero", "fondo", "listo ♥"};
static const char am_tint[TINT_N][10] A_DATA = {"original", "cian", "rosa", "lila", "menta", "amarillo", "coral", "nieve", "grafito"};
static const char am_bg[BG_N][13] A_DATA = {"escritorio", "pecera", "jardín", "prado", "laboratorio", "rviz", "cuarto", "parque", "terminal", "liso",
	"llano", "nariño"};
/* the keyboard's letters (UTF-8), in key order: glyph 0 = space, then 3 pages × 3 rows × 10 keys */
static const char am_cs[] A_DATA = " "
	"abcdefghijklmnopqrstuvwxyz\xc3\xb1-_."                                                  /* abc */
	"ABCDEFGHIJKLMNOPQRSTUVWXYZ\xc3\x91-_."                                                  /* ABC */
	"0123456789\xc3\xa1\xc3\xa9\xc3\xad\xc3\xb3\xc3\xba\xc3\xbc\xc3\xa0\xc3\xa2\xc3\xa3\xc3\xa7"   /* 123: digits, á é í ó ú ü à â ã ç */
	"\xc3\xa8\xc3\xaa\xc3\xab\xc3\xae\xc3\xaf\xc3\xb4\xc3\xb5\xc3\xb9\xc3\xbb\xe2\x99\xa5";      /*      è ê ë î ï ô õ ù û ♥ */
#define AM_CS_MAX 96
#define KB_COLS 10                                /* letter keys: 3 rows of 10 per page */
#define KB_ROWS 3
#define KB_PAGE (KB_COLS * KB_ROWS)
#define KB_PAGES 3
#define KB_X 10                                   /* key grid: 10 px keys every 11 px (x 10..118) */
#define KB_Y 51
#define KB_ACT_Y (KB_Y + KB_ROWS * 11 + 2)       /* action row */
enum { KA_PAGE, KA_SPACE, KA_LEFT, KA_RIGHT, KA_DEL, KA_OK, KA_N };
static const uint8_t kb_aw[KA_N] A_DATA = {21, 21, 14, 14, 16, 18};      /* action key widths (+ 1 px gaps = 109 px) */

static struct {
	int row, top, edit, cs_n, held_prev;          /* edit: 0 list, 1 its name, 2 your name */
	int len, cur, page, kr, kc;                   /* the name being written, its cursor, the keyboard page and the key
	                                                 selected (kr = KB_ROWS: the action row) */
	uint8_t nm[NAME_GLYPHS];
	uint8_t cs_off[AM_CS_MAX + 1];
	uint32_t t0, chg_t0, blink_t0, next_blink, held_t0, held_rep, key_t0, full_t0;
} am A_BSS;

/* ---------- letters ---------- */
static void A_CODE am_cs_init(void) {
	int n = 0, i = 0;
	while (am_cs[i] && n < AM_CS_MAX) { am.cs_off[n++] = (uint8_t)i; i++; while ((am_cs[i] & 0xC0) == 0x80) i++; }
	am.cs_off[n] = (uint8_t)i; am.cs_n = n;
}
static int A_CODE am_glen(int g) { return am.cs_off[g + 1] - am.cs_off[g]; }
static void A_CODE am_from(const char *s) {        /* UTF-8 name → editor letters (unknown ones become spaces) */
	int k = 0;
	for (; *s && k < NAME_GLYPHS; k++) {
		int l = 1; while ((s[l] & 0xC0) == 0x80) l++;
		am.nm[k] = 0;
		for (int g = 0; g < am.cs_n; g++) {
			if (am_glen(g) != l) continue;
			int eq = 1; for (int b = 0; b < l; b++) if (am_cs[am.cs_off[g] + b] != s[b]) eq = 0;
			if (eq) { am.nm[k] = (uint8_t)g; break; }
		}
		s += l;
	}
	am.len = k;
}
static int A_CODE am_to(char *d) {                /* letters → UTF-8 without spaces at the ends; returns its letters */
	int a = 0, z = am.len, n = 0;
	while (a < z && !am.nm[a]) a++;
	while (z > a && !am.nm[z - 1]) z--;
	for (int k = a; k < z; k++) for (int b = 0; b < am_glen(am.nm[k]); b++) d[n++] = am_cs[am.cs_off[am.nm[k]] + b];
	d[n] = 0;
	return z - a;
}
static int A_CODE am_bytes(void) { int n = 0; for (int k = 0; k < am.len; k++) n += am_glen(am.nm[k]); return n; }
static void A_CODE am_glyph(char *d, int g) { int n = 0; for (; n < am_glen(g); n++) d[n] = am_cs[am.cs_off[g] + n]; d[n] = 0; }

/* ---------- changes ---------- */
static int A_CODE am_streq(const char *a, const char *b) { while (*a && *a == *b) { a++; b++; } return *a == *b; }
static void A_CODE am_set_sp(int sp, uint32_t now) {
	if (am_streq(cfg.pet, sp_name[cfg.sp])) cfg_copy_str(cfg.pet, sp_name[sp], NAME_BYTES);   /* if you had not named it yet */
	if (cfg.bg == sp_bg(cfg.sp)) cfg.bg = (uint8_t)sp_bg(sp);                                   /* its scene, if the old one was its own */
	cfg.sp = (uint8_t)sp; am.chg_t0 = now;
	for (int i = 0; i < NPART; i++) parts[i].kind = P_NONE;
}
static void A_CODE am_change(int d, uint32_t now) {
	switch (am.row) {
	case AR_PET: am_set_sp((cfg.sp + SP_N + d) % SP_N, now); break;
	case AR_COLOR: cfg.color = (uint8_t)((cfg.color + TINT_N + d) % TINT_N); am.chg_t0 = now; break;
	case AR_GLASSES: cfg.acc ^= ACC_GLASSES; am.chg_t0 = now; break;
	case AR_SCARF: cfg.acc ^= ACC_SCARF; am.chg_t0 = now; break;
	case AR_HAT: cfg.acc ^= ACC_HAT; am.chg_t0 = now; break;
	case AR_BG: cfg.bg = (uint8_t)((cfg.bg + BG_N + d) % BG_N); break;
	}
}
static void A_CODE am_edit(int which, uint32_t now) {
	am.edit = which; am.held_prev = 0; am.page = 0; am.kr = 0; am.kc = 0; am.key_t0 = now; am.full_t0 = 0;
	am_from(which == 1 ? cfg.pet : cfg.user);
	am.cur = am.len;                                                  /* the cursor at the end */
}

/* ---------- keyboard ---------- */
static int A_CODE am_act_x(int i) { int x = KB_X; for (int j = 0; j < i; j++) x += kb_aw[j] + 1; return x; }
static void A_CODE am_kmove(int dr, int dc) {
	if (dr) {                                                         /* up/down: to the key right above/below */
		int from_act = am.kr == KB_ROWS;
		am.kr = (am.kr + dr + KB_ROWS + 1) % (KB_ROWS + 1);
		if (from_act != (am.kr == KB_ROWS)) {
			if (am.kr == KB_ROWS) {
				int cx = KB_X + am.kc * 11 + 5, i = 0;
				while (i < KA_N - 1 && am_act_x(i) + kb_aw[i] < cx) i++;
				am.kc = i;
			} else {
				int c = (am_act_x(am.kc) + kb_aw[am.kc] / 2 - KB_X) / 11;
				am.kc = c < 0 ? 0 : c >= KB_COLS ? KB_COLS - 1 : c;
			}
		}
	}
	if (dc) { int n = am.kr == KB_ROWS ? KA_N : KB_COLS; am.kc = (am.kc + dc + n) % n; }
}
static void A_CODE am_put(int g, uint32_t now) {                    /* insert a letter at the cursor */
	if (am.len >= NAME_GLYPHS || am_bytes() + am_glen(g) > NAME_BYTES - 1) { am.full_t0 = now; return; }
	for (int k = am.len; k > am.cur; k--) am.nm[k] = am.nm[k - 1];
	am.nm[am.cur++] = (uint8_t)g; am.len++;
}
static void A_CODE am_del(void) {                                  /* erase the letter before the cursor */
	if (!am.cur) return;
	for (int k = am.cur - 1; k < am.len - 1; k++) am.nm[k] = am.nm[k + 1];
	am.cur--; am.len--;
}
static void A_CODE am_press(uint32_t now) {
	if (am.kr < KB_ROWS) {
		am_put(1 + am.page * KB_PAGE + am.kr * KB_COLS + am.kc, now);
		if (am.page == 1) am.page = 0;                                 /* a capital: back to abc (shift) */
		return;
	}
	switch (am.kc) {
	case KA_PAGE: am.page = (am.page + 1) % KB_PAGES; break;
	case KA_SPACE: am_put(0, now); break;
	case KA_LEFT: if (am.cur > 0) am.cur--; break;
	case KA_RIGHT: if (am.cur < am.len) am.cur++; break;
	case KA_DEL: am_del(); break;
	case KA_OK: {
		char t[NAME_BYTES];
		if (am_to(t)) cfg_copy_str(am.edit == 1 ? cfg.pet : cfg.user, t, NAME_BYTES);   /* empty: keep the previous one */
		am.edit = 0; am.chg_t0 = now;
		break;
	}
	}
}

/* ---------- input ---------- */
static void A_ENTRY am_enter(uint32_t now) {
	am_cs_init();
	am.row = 0; am.top = 0; am.edit = 0; am.t0 = now; am.chg_t0 = now; am.next_blink = now + 1500;
}
/* 1 = exit (mav.h saves if anything changed) */
static int A_ENTRY am_input(int k, uint32_t now) {
	if (am.edit) {
		am.key_t0 = now;
		switch (k) {
		case UI_K_UP: am_kmove(-1, 0); break;
		case UI_K_DOWN: case UI_K_HOLD: case UI_K_REPEAT: am_kmove(1, 0); break;
		case UI_K_LEFT: am_kmove(0, -1); break;
		case UI_K_RIGHT: am_kmove(0, 1); break;
		case UI_K_OK: am_press(now); break;
		}
		return 0;
	}
	switch (k) {
	case UI_K_UP: if (am.row == 0) return 1; am.row--; break;
	case UI_K_DOWN: case UI_K_HOLD: case UI_K_REPEAT: if (am.row < AR_N - 1) am.row++; break;
	case UI_K_LEFT: case UI_K_RIGHT:
		if (am.row == AR_NAME || am.row == AR_OWNER) am_edit(am.row == AR_NAME ? 1 : 2, now);
		else am_change(k == UI_K_LEFT ? -1 : 1, now);
		break;
	case UI_K_OK:
		if (am.row == AR_DONE) return 1;
		if (am.row == AR_NAME || am.row == AR_OWNER) am_edit(am.row == AR_NAME ? 1 : 2, now); else am_change(1, now);
		break;
	}
	if (am.row < am.top) am.top = am.row;
	if (am.row >= am.top + AM_ROWS) am.top = am.row - AM_ROWS + 1;
	return 0;
}

/* ---------- drawing ---------- */
static void A_CODE am_value(int r, char *v, uint16_t *sw) {
	*sw = 0; v[0] = 0;
	switch (r) {
	case AR_PET: cfg_copy_str(v, sp_name[cfg.sp], 24); break;
	case AR_NAME: cfg_copy_str(v, cfg.pet, 24); break;
	case AR_OWNER: cfg_copy_str(v, cfg.user, 24); break;
	case AR_COLOR: cfg_copy_str(v, am_tint[cfg.color], 24); { uint16_t a, b; pet_colors(cfg.sp, &a, &b); *sw = a; } break;
	case AR_GLASSES: cfg_copy_str(v, cfg.acc & ACC_GLASSES ? AS("sí") : AS("no"), 24); break;
	case AR_SCARF: cfg_copy_str(v, cfg.acc & ACC_SCARF ? AS("sí") : AS("no"), 24); break;
	case AR_HAT: cfg_copy_str(v, cfg.acc & ACC_HAT ? AS("sí") : AS("no"), 24); break;
	case AR_BG: cfg_copy_str(v, am_bg[cfg.bg], 24); break;
	}
}
static void A_CODE am_list(uint32_t now) {
	rrect_fill(3, 15, 122, 72, 5, C_PANEL); rrect(3, 15, 122, 72, 5, C_LINE2);
	for (int i = 0; i < AM_ROWS; i++) {
		int r = am.top + i, y = 19 + i * 11, on = r == am.row;
		if (r >= AR_N) break;
		if (on) { rrect_fill(5, y - 2, 118, 11, 3, C_PANEL2); vline(5, y - 1, 9, C_ACCENT); }
		text(9, y, am_label[r], 1, on ? C_TEXT : C_MUTED);
		char v[24]; uint16_t sw; am_value(r, v, &sw);
		int vw = text_w(v, 1), vx = 113 - vw;
		uint16_t vc = r == AR_DONE ? C_PINK : on ? C_ACCENT : C_DIM;
		text(vx, y, v, 1, vc);
		if (sw) { fill(vx - 10, y + 1, 7, 6, sw); rect(vx - 11, y, 9, 8, C_LINE2); }
		if (on && r != AR_DONE && r != AR_NAME && r != AR_OWNER) {          /* < > */
			int nb = (int)(now / 400 % 2);
			text((sw ? vx - 18 : vx - 7) - nb, y, "<", 1, C_ACCENT2); text(116 + nb, y, ">", 1, C_ACCENT2);
		}
	}
	if (am.top > 0) tri_fill(118, 17, 122, 17, 120, 15, C_DIM);
	if (am.top + AM_ROWS < AR_N) tri_fill(118, 75, 122, 75, 120, 77, C_DIM);
	const char *h = am.row == AR_DONE ? AS("CENTRO = guardar") : (am.row == AR_NAME || am.row == AR_OWNER) ? AS("CENTRO = escribir") :
	                am.row == AR_PET ? AS("< > elige tu amigo") : AS("< > cambiar");
	text_center(64, 76, h, 1, C_DIM);
}
/* the action keys: page (shows the next one) · space · ◀ · ▶ · ⌫ · OK */
static void A_CODE am_act_draw(int i, int x, int y, int w, uint16_t c) {
	int cx = x + w / 2, cy = y + 5;
	switch (i) {
	case KA_PAGE: text_center(cx + 1, y + 2, am.page == 0 ? AS("ABC") : am.page == 1 ? AS("123") : AS("abc"), 1, c); break;
	case KA_SPACE: hline(x + 5, y + 7, w - 10, c); vline(x + 5, y + 5, 2, c); vline(x + w - 6, y + 5, 2, c); break;
	case KA_LEFT: tri_fill(cx - 3, cy, cx + 2, cy - 4, cx + 2, cy + 4, c); break;
	case KA_RIGHT: tri_fill(cx + 3, cy, cx - 2, cy - 4, cx - 2, cy + 4, c); break;
	case KA_DEL:
		line(x + 3, cy, x + 6, cy - 3, c); line(x + 3, cy, x + 6, cy + 3, c);
		hline(x + 6, cy - 3, 7, c); hline(x + 6, cy + 3, 7, c); vline(x + 12, cy - 3, 7, c);
		line(x + 7, cy - 1, x + 9, cy + 1, c); line(x + 7, cy + 1, x + 9, cy - 1, c);
		break;
	case KA_OK: text_center(cx + 1, y + 2, AS("OK"), 1, c); break;
	}
}
static void A_CODE am_editor(uint32_t now) {
	rrect_fill(3, 15, 122, KB_ACT_Y - 1, 5, C_PANEL); rrect(3, 15, 122, KB_ACT_Y - 1, 5, C_ACCENT);   /* y 15..99 */
	text_center(64, 18, am.edit == 1 ? AS("nombre de tu amigo") : AS("tu nombre, humano"), 1, C_MUTED);
	/* the name, big, with its blinking cursor (the field blinks red when it is full) */
	int full = am.full_t0 && now - am.full_t0 < 450;
	rrect_fill(6, 28, 116, 20, 3, C_BG); rrect(6, 28, 116, 20, 3, full && (now / 75) % 2 ? C_DANGER : C_LINE2);
	int w = am.len ? am.len * 12 - 2 : 0, x0 = 64 - w / 2;
	for (int k = 0; k < am.len; k++) { char g[4]; am_glyph(g, am.nm[k]); text(x0 + k * 12, 31, g, 2, C_ACCENT); }
	if ((now - am.key_t0) % 1000 < 600) fill(x0 + am.cur * 12 - (am.cur ? 2 : 1), 30, 2, 17, C_TEXT);
	/* letter keys (the selected one grows) */
	int sx = 0, sy = 0;
	for (int r = 0; r < KB_ROWS; r++) for (int c = 0; c < KB_COLS; c++) {
		int x = KB_X + c * 11, y = KB_Y + r * 11;
		char g[4]; am_glyph(g, 1 + am.page * KB_PAGE + r * KB_COLS + c);
		if (r == am.kr && c == am.kc) { sx = x; sy = y; continue; }
		rrect_fill(x, y, 10, 10, 2, C_PANEL2);
		text(x + 3, y + 1, g, 1, C_TEXT);
	}
	if (am.kr < KB_ROWS) {
		char g[4]; am_glyph(g, 1 + am.page * KB_PAGE + am.kr * KB_COLS + am.kc);
		rrect_fill(sx - 1, sy - 1, 12, 12, 3, C_ACCENT); text(sx + 3, sy + 1, g, 1, C_BG);
	}
	/* action row */
	for (int i = 0; i < KA_N; i++) {
		int x = am_act_x(i), on = am.kr == KB_ROWS && am.kc == i;
		rrect_fill(x, KB_ACT_Y, kb_aw[i], 11, 2, on ? C_ACCENT : i == KA_OK ? C_LINE2 : C_LINE);
		am_act_draw(i, x, KB_ACT_Y, kb_aw[i], on ? C_BG : i == KA_OK ? C_ACCENT : C_TEXT);
	}
}
static void A_ENTRY am_tick(uint32_t now) {
	if ((int32_t)(now - am.next_blink) >= 0) { am.blink_t0 = now; am.next_blink = now + 2200 + (now * 7) % 2500; }
	if (am.edit) {                                                    /* holding MENU / ⏮ / ⏭: keep moving */
		int h = ui_held == UI_K_UP || ui_held == UI_K_LEFT || ui_held == UI_K_RIGHT ? ui_held : 0;
		if (h != am.held_prev) { am.held_prev = h; am.held_t0 = am.held_rep = now; }
		else if (h && now - am.held_t0 > 400 && now - am.held_rep >= 120) {
			am.held_rep = now; am.key_t0 = now;
			if (h == UI_K_UP) am_kmove(-1, 0); else am_kmove(0, h == UI_K_LEFT ? -1 : 1);
		}
	}
	pet_scene(cfg.bg, now);
	pose_t p = {0};
	uint32_t dt = now - am.chg_t0;
	p.x = 64; p.f = 1; p.now = now; p.dt = dt; p.act = dt < 1500 ? A_HAPPY : A_IDLE;
	p.y = cfg.sp == SP_BURBU ? 118 + wave(now, 2200, 3) : pet_ground(cfg.sp);
	p.m.blink = now - am.blink_t0 < 140; p.m.happy = dt < 1500;
	pet_draw(cfg.sp, &p);
	parts_draw(now);
	if (am.edit) am_editor(now); else am_list(now);
	draw_status_path(now, AS("~/mi amigo"));
}
static int A_ENTRY am_busy(void) { return 1; }                     /* holding MENU does not reboot here (MENU = up) */

/* entry table (at the start of the loaded chunk: core/overlay.h) */
static const app_api_t OSEC(".ova_companion.head") __attribute__((used)) companion_api = {APP_MAGIC + APP_ID_COMPANION, am_enter, am_input, am_tick, am_busy};

#endif
