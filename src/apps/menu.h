/* APP MENU: a carousel of big animated icons, all in cyan (the web player's style).
 * The home companion peeks from the bottom-left corner and comments on each app in a speech bubble.
 * Keys: PREVIOUS/NEXT = move, CENTRE = open, MENU = back to home (decided by mav.h), VOL = reminds the controls. */
#ifndef MAV_MENU_H
#define MAV_MENU_H
#include "../pets/home.h"

/* Menu apps: the first MENU_N appear in the carousel. Diagnostics stay hidden: hold VOL in the menu.
 * The rest (icons already drawn) are not shown. */
enum { APP_MUSIC, APP_GAMES, APP_COMPANION, APP_BLUETOOTH, APP_TUNER, APP_SETTINGS, APP_ABOUT, APP_VIDEOS, APP_PHOTOS, APP_BOOKS, APP_FOLDERS, APP_RECORDER,
       APP_ALARM, APP_N };
#define MENU_N 7
/* texts of each app (only the MENU_N visible ones are read: on the player the texts of apps that do not exist yet are
 * left out, to save resident RAM) */
#define APP_TXT_N MENU_N
#define APP_TXT_MAS(...)
static const char *const app_title[APP_TXT_N] = {"música", "juegos", "mi amigo", "bluetooth", "afinador", "ajustes", "acerca de"
	APP_TXT_MAS("videos", "fotos", "libros", "carpetas", "grabadora", "alarma")};
static const char *const app_desc[APP_TXT_N] = {"tu sd · lidar · eq", "snake · toom · +4", "nombre · color · ropa", "audífonos y más",
	"guitarra · bajo · uke", "color · pantalla", "por mrdavidalv"
	APP_TXT_MAS("pelis y clips", "tus recuerdos ♥", "leer un ratito ♥", "ls -la ~/sd", "graba tus ideas", "despiértame ♥")};
static const char *const app_say[APP_TXT_N] = {"¿pongo música? ♥", "¡a jugar! ♥", "¡ponme guapo! ♥", "¿audífonos? ♥", "¿afinamos? ♥", "sudo config ♥", "¿quién me hizo? ♥"
	APP_TXT_MAS("¿palomitas? ♥", "¡sonríe! ♥", "¿leemos? ♥", "cd ~/sd && ls", "¿grabamos? ♥", "te despierto ♥")};

enum { MENU_STAY = 0, MENU_BACK = 1, MENU_OPEN = 2, MENU_DIAG = 3 };
static int app_ready(int id) { return id == APP_MUSIC || id == APP_GAMES || id == APP_COMPANION || id == APP_BLUETOOTH || id == APP_TUNER || id == APP_SETTINGS ||
                                    id == APP_ABOUT; }

static struct {
	int sel, pos;                                   /* pos = animated carousel position (×256) */
	uint32_t last, msg_t0, open_t0, enter_t0, blink_t0, next_blink;
	int opening;                                    /* app being opened (-1 = none) */
	const char *msg;
} menu;

#define M_SPACING 64
#define M_CY 54
#define M_OPEN_MS 2400

/* ---------- icons (s = half size; coordinates on a ±16 grid) ---------- */
#define U(v) ((v) * s / 16)

static void app_icon(int id, int cx, int cy, int s, uint16_t c, uint16_t c2, uint16_t bg, uint32_t t, int anim) {
	int one = imax(1, U(2));
	switch (id) {
	case APP_MUSIC: {                                          /* equalizer, like the web player's */
		int bw = imax(2, U(4)), gap = imax(1, U(2)), x0 = cx - (5 * bw + 4 * gap) / 2, yb = cy + U(12);
		static const uint8_t still[5] = {9, 16, 22, 13, 18};
		for (int i = 0; i < 5; i++) {
			int h = anim ? U(7) + U(17) * (1024 + isin((int)(t / 4) + i * 77) * ((i & 1) ? -1 : 1)) / 2048 : U(still[i]);
			int x = x0 + i * (bw + gap);
			fill(x, yb - h, bw, h, i & 1 ? c2 : c);
			hline(x, yb - h - one - 1, bw, c);                     /* floating peak */
		}
		hline(cx - U(14), yb + 1, U(28) + 1, c2);
		break;
	}
	case APP_GAMES: {                                          /* gamepad */
		rrect_fill(cx - U(16), cy - U(9), U(32) + 1, U(18) + 1, imax(2, U(7)), c);
		int dx = cx - U(8), dw = imax(1, U(3));
		fill(dx - U(5), cy - dw / 2, U(10) + 1, dw, bg); fill(dx - dw / 2, cy - U(5), dw, U(10) + 1, bg);
		int blink = anim && (t / 400) % 2, r = imax(1, U(2));
		circle_fill(cx + U(6), cy + U(3), r, blink ? C_PINK : bg);
		circle_fill(cx + U(11), cy - U(2), r, blink ? bg : C_PINK);
		break;
	}
	case APP_COMPANION: {                                           /* paw print with a beating heart */
		int bob = anim ? wave(t, 1400, imax(1, U(1))) : 0, tap = anim ? (int)(t / 300 % 6) : -1;
		ellipse_fill(cx, cy + U(6) + bob, U(9), U(8), c);                          /* paw pad */
		static const int8_t tx[4] = {-12, -5, 5, 12}, ty[4] = {-3, -11, -11, -3};
		for (int k = 0; k < 4; k++)                                                /* toes (moving in turns) */
			ellipse_fill(cx + U(tx[k]), cy + U(ty[k]) + bob - (tap == k ? imax(1, U(1)) : 0), imax(1, U(3)), imax(1, U(4)), c);
		int hs = anim && (t % 900) < 160 ? 1 : 0, hy = cy + U(6) + bob, hw = U(3) + hs;   /* heart inside */
		uint16_t hc = anim ? C_PINK : mix(bg, C_PINK, 140);
		circle_fill(cx - hw / 2 - 1, hy - 1, imax(1, hw / 2 + 1), hc); circle_fill(cx + hw / 2 + 1, hy - 1, imax(1, hw / 2 + 1), hc);
		tri_fill(cx - hw - 1, hy, cx + hw + 1, hy, cx, hy + hw + 2, hc);
		break;
	}
	case APP_BLUETOOTH: {                                       /* Bluetooth rune and waves */
		int h = U(15), w = U(7);
		line2(cx - 1, cy - h, cx - 1, cy + h, c);
		line2(cx, cy - h, cx + w, cy - h / 2, c); line2(cx + w, cy - h / 2, cx - w, cy + h / 2, c);
		line2(cx, cy + h, cx + w, cy + h / 2, c); line2(cx + w, cy + h / 2, cx - w, cy - h / 2, c);
		if (anim) for (int k = 0; k < 2; k++) {
			int ph = (int)((t / 7 + k * 180) % 360), r = U(10) + ph * U(7) / 360, a = 256 - ph * 256 / 360;
			arc(cx, cy, r, -40, 40, c2, a); arc(cx, cy, r, 140, 220, c2, a);
		}
		break;
	}
	case APP_TUNER: {                                        /* tuner: gauge with a needle looking for the centre */
		int gy = cy + U(7), r = U(16);
		arc(cx, gy, r, 205, 335, c2, 256); arc(cx, gy, r - 1, 205, 335, c2, 256);
		arc(cx, gy, r, 263, 277, C_PINK, 256); arc(cx, gy, r - 1, 263, 277, C_PINK, 256);
		for (int k = -2; k <= 2; k++) { int a = 270 + k * 24; line(cx + icos(a) * (r - U(4)) / 1024, gy + isin(a) * (r - U(4)) / 1024, cx + icos(a) * (r - 2) / 1024, gy + isin(a) * (r - 2) / 1024, c2); }
		int a = 270 + (anim ? isin((int)(t / 6 % 360)) * 30 / 1024 * (int)(1024 - (t % 2400) * 1024 / 2400) / 1024 : 12);
		line2(cx, gy, cx + icos(a) * (r - U(3)) / 1024, gy + isin(a) * (r - U(3)) / 1024, c);
		circle_fill(cx, gy, imax(1, U(3)), c);
		break;
	}
	case APP_ABOUT: {                                           /* ID card: a portrait, lines of text and a beating heart */
		rrect_fill(cx - U(16), cy - U(11), U(32) + 1, U(23), imax(1, U(3)), c);
		circle_fill(cx - U(8), cy - U(4), imax(1, U(4)), bg);                      /* head and shoulders */
		rrect_fill(cx - U(13), cy + U(2), U(11), U(6), imax(1, U(2)), bg);
		int ln = anim ? (int)(t / 450 % 4) : 3;                                    /* the lines write themselves */
		for (int k = 0; k < 3; k++) {
			int w = k == 0 ? U(11) : k == 1 ? U(9) : U(7);
			if (k < ln) fill(cx + U(1), cy - U(7) + k * U(6), w, imax(1, U(2)), bg);
		}
		int hs = anim && (t % 900) < 160 ? 1 : 0, hx = cx + U(16), hy = cy - U(12), hw = imax(1, U(3)) + hs;
		uint16_t hc = anim ? C_PINK : mix(bg, C_PINK, 140);
		circle_fill(hx - hw / 2 - 1, hy - 1, imax(1, hw / 2 + 1), hc); circle_fill(hx + hw / 2 + 1, hy - 1, imax(1, hw / 2 + 1), hc);
		tri_fill(hx - hw - 1, hy, hx + hw + 1, hy, hx, hy + hw + 2, hc);
		break;
	}
	default: {                                                  /* SETTINGS: spinning gear */
		int rot = anim ? (int)(t / 25 % 45) : 10;
		for (int a = 0; a < 360; a += 45) {
			int ang = a + rot;
			circle_fill(cx + icos(ang) * U(13) / 1024, cy + isin(ang) * U(13) / 1024, imax(1, U(3)), c);
		}
		circle_fill(cx, cy, U(11), c); circle_fill(cx, cy, U(5), bg);
		circle(cx, cy, U(5), c2, 256);
	}
	}
}
#undef U

/* ---------- state ---------- */

static void menu_say(const char *m, uint32_t now) { menu.msg = m; menu.msg_t0 = now; }

static void menu_init(uint32_t now) {
	menu.sel = 0; menu.pos = 0; menu.last = now; menu.opening = -1;
	menu.next_blink = now + 1500;
}
static void menu_enter(uint32_t now) {
	menu.last = now; menu.enter_t0 = now; menu.opening = -1; menu.pos = menu.sel * 256;
	menu_say(app_say[menu.sel], now + 250);
}

static int menu_input(int k, uint32_t now) {
	if (menu.opening >= 0 && now - menu.open_t0 < 600) return MENU_STAY;
	menu.opening = -1;
	switch (k) {
	case UI_K_UP: return MENU_BACK;
	case UI_K_LEFT:  menu.sel = (menu.sel + MENU_N - 1) % MENU_N; menu_say(app_say[menu.sel], now); break;
	case UI_K_RIGHT: menu.sel = (menu.sel + 1) % MENU_N; menu_say(app_say[menu.sel], now); break;
	case UI_K_OK:
		if (app_ready(menu.sel)) { menu_say("¡vamos! ♥", now); return MENU_OPEN; }
		menu.opening = menu.sel; menu.open_t0 = now; menu_say("¡pronto! ♥", now); break;
	case UI_K_DOWN: menu_say("MENU = volver ♥", now); break;
	case UI_K_HOLD: return MENU_DIAG;                               /* hidden: diagnostics */
	}
	return MENU_STAY;
}

static void menu_update(uint32_t now) {
	uint32_t dms = now - menu.last; if (dms > 100) dms = 100;
	menu.last = now;
	int full = MENU_N * 256, d = menu.sel * 256 - menu.pos;
	d = ((d % full) + full + full / 2) % full - full / 2;           /* shortest way (circular) */
	int step = d * (int)dms / 80;
	if (!step && d) step = d > 0 ? 1 : -1;
	if (iabs(step) > iabs(d)) step = d;
	menu.pos = ((menu.pos + step) % full + full) % full;
	if ((int32_t)(now - menu.next_blink) >= 0) { menu.blink_t0 = now; menu.next_blink = now + 2200 + (now * 7) % 2500; }
	if (menu.opening >= 0 && now - menu.open_t0 > M_OPEN_MS) menu.opening = -1;
}

/* ---------- drawing ---------- */

static void menu_tile(int i, int dx, uint32_t now) {
	int ad = iabs(dx), center = ad < 6;
	int h = 29 - ad * 12 / M_SPACING; if (h < 12) h = 12;
	if (center && menu.opening == i && now - menu.open_t0 < 360)         /* pulse when opening */
		h += isin((int)(now - menu.open_t0) / 2) * 4 / 1024;
	int cx = 64 + dx, t = 256 - ad * 150 / M_SPACING; if (t < 50) t = 50;
	uint16_t tile = center ? C_PANEL2 : mix(C_BG, C_PANEL2, t);
	if (center) {                                                   /* cyan glow around it */
		rrect(cx - h - 2, M_CY - h - 2, 2 * h + 4, 2 * h + 4, h / 3 + 2, mix(C_BG, C_ACCENT, 50));
		rrect(cx - h - 1, M_CY - h - 1, 2 * h + 2, 2 * h + 2, h / 3 + 1, mix(C_BG, C_ACCENT, 100));
	}
	rrect_fill(cx - h, M_CY - h, 2 * h, 2 * h, h / 3, tile);
	rrect(cx - h, M_CY - h, 2 * h, 2 * h, h / 3, center ? C_ACCENT : mix(C_BG, C_LINE2, t));
	uint16_t c = center ? C_ACCENT : mix(C_BG, C_ACCENT, t * 2 / 3), c2 = center ? C_ACCENT2 : mix(C_BG, C_ACCENT2, t * 2 / 3);
	app_icon(i, cx, M_CY, h * 18 / 29, c, c2, tile, now, center);
}

/* one-line speech bubble with its tail on the left */
static void mini_bubble(const char *msg, int shown, int x, int y, int tail_x, int tail_y) {
	msg = tr(msg);
	int w = text_len(msg) * 6 + 7, h = 14;
	if (x + w > UI_W - 2) x = UI_W - 2 - w;
	rrect_fill(x, y, w, h, 4, C_PANEL2);
	rrect(x, y, w, h, 4, C_ACCENT);
	tri_fill(x, y + 4, x, y + 10, tail_x, tail_y, C_PANEL2);
	line(x, y + 4, tail_x, tail_y, C_ACCENT); line(x, y + 10, tail_x, tail_y, C_ACCENT);
	vline(x, y + 5, 5, C_PANEL2);
	const char *p = msg;
	for (int k = 0; *p && k < shown; k++) glyph_draw(x + 4 + k * 6, y + 3, glyph_next(&p), 1, C_TEXT);
}

/* the companion peeking from the bottom-left with a speech bubble (app menu) */
static void pet_peek(uint32_t now, const char *msg, uint32_t msg_t0, uint32_t t_enter, uint32_t blink_t0, int happy) {
	int hx, hy;
	pet_head(home.sp, 0, 0, &hx, &hy);                              /* hy = height of the head above the ground */
	pose_t p = {0};
	p.x = 18; p.f = 1; p.act = A_IDLE; p.now = now; p.dt = now - t_enter;
	static const int8_t lift[SP_N] = {0, 0, 0, 12, 15, 3, 0, 0, 0, 0, 0};   /* make sure the tall ones show their face */
	p.y = home.sp == SP_BURBU ? 146 + wave(now, 2200, 2) : 131 - hy - lift[home.sp] + wave(now, 1800, 1);
	p.m.blink = now - blink_t0 < 140;
	p.m.talk = msg && (int32_t)(now - msg_t0) >= 0 && now - msg_t0 < (uint32_t)text_len(msg) * 40;
	p.m.happy = happy;
	pet_draw(home.sp, &p);
	if (msg && (int32_t)(now - msg_t0) >= 0 && now - msg_t0 < 5000)
		mini_bubble(msg, (int)((now - msg_t0) / 40), 40, 133, 31, 141);
}
static void menu_pet(uint32_t now) {
	pet_peek(now, menu.msg, menu.msg_t0, menu.enter_t0, menu.blink_t0, menu.opening >= 0 || now - menu.enter_t0 < 900);
}

static void menu_tick(uint32_t now) {
	menu_update(now);
	clear(C_BG);
	for (int y = 16; y < 128; y += 8) for (int x = 4; x < UI_W; x += 8) px(x, y, C_GRID);   /* dot grid */
	int full = MENU_N * 256, nearest = ((menu.pos + 128) / 256) % MENU_N;
	for (int pass = 0; pass < 2; pass++)                            /* side tiles first, then the centre */
		for (int i = 0; i < MENU_N; i++) {
			int d = i * 256 - menu.pos;
			d = ((d % full) + full + full / 2) % full - full / 2;
			int dx = d * M_SPACING / 256;
			if (iabs(dx) > M_SPACING * 3 / 2 || (iabs(dx) < M_SPACING / 2) != pass) continue;
			menu_tile(i, dx, now);
		}
	/* page dots */
	int x = 64 - (MENU_N * 6 + 5) / 2;
	for (int i = 0; i < MENU_N; i++) {
		if (i == nearest) { rrect_fill(x, 89, 8, 3, 1, C_ACCENT); x += 11; }
		else { fill(x, 89, 3, 3, C_LINE2); x += 6; }
	}
	text_center(64, 96, app_title[nearest], 2, C_TEXT);
	text_center(64, 115, app_desc[nearest], 1, C_MUTED);
	menu_pet(now);
	if (menu.opening >= 0 && now - menu.open_t0 > 350) {           /* notice: app not ready yet */
		int a = (int)(now - menu.open_t0), y = 62 - (a < 500 ? (500 - a) / 25 : 0);
		rrect_fill(12, y - 14, 104, 34, 6, C_PANEL);
		rrect(12, y - 14, 104, 34, 6, C_ACCENT);
		int tx = text(18, y - 9, "~/apps/", 1, C_DIM);
		text(tx, y - 9, app_title[menu.opening], 1, C_ACCENT);
		text_center(64, y + 4, "próximamente ♥", 1, C_TEXT);
	}
	draw_status_path(now, "~/apps");
}

#endif
