/* GAMES (menu app): SNAKE, STACK (falling blocks) and MAZE, plus FLY and BOUNCE (apps/arcade.h) and TOOM (apps/toom.h).
 *   List:   PREV/NEXT choose · CENTRE open · MENU back to the app menu.
 *   Intro:  controls, level 1–5 (PREV/NEXT), best score · CENTRE play · MENU back to the list.
 *   SNAKE:  PREV turns left and NEXT turns right (relative to where the snake faces); edges do not kill (you come
 *           out on the other side); 5 levels with walls, 8 food items per level. CENTRE or MENU = pause.
 *   STACK:  PREV/NEXT move (hold = slide), CENTRE rotate, hold VOL = drop fast, MENU pause. The 7 four-square pieces
 *           (I O T S Z J L) in their own colours. If the stack reaches the top: "stack overflow".
 *   MAZE:   MENU up, VOL down, PREV left, NEXT right (hold = keep walking), CENTRE exit. 5 ever larger levels; 4
 *           and 5 do not fit on screen (the camera follows you) and 5 is "SLAM mode": you only see what the lidar
 *           reaches, and what you have seen stays on the map. A ball chases you along the shortest path.
 * The games stand on their own (no companion): short messages react to your moves, and the best scores are saved to
 * flash (cfg.best, core/config.h).
 *
 * MEMORY ON THE PLAYER: the resident UI fills its own region (0x851000–0x867400). Games live in LVGL's DRAW BUFFER
 * (0x825A50–0x82AA50, 20 KB): with MAV in charge LVGL never paints (its refresh task is our ui_hook and nobody calls
 * lv_refr_now; checked in the firmware). device/mav.ld places the sections below there and they are copied in from
 * flash when the app opens. EVERYTHING in this file is tagged G_CODE / G_ENTRY (called from outside) / G_DATA / G_BSS,
 * and strings use GS("...") (otherwise they would end up in the full resident region). */
#ifndef MAV_GAMES_H
#define MAV_GAMES_H
#include "menu.h"
#include "../core/overlay.h"
/* loadable app (core/overlay.h): everything in this file goes into the .ova_games chunk */
#define G_CODE  OSEC(".ova_games.text")
#define G_ENTRY OSEC(".ova_games.text") __attribute__((noinline))
#define G_DATA  OSEC(".ova_games.rodata")
#define G_BSS   OSEC(".ova_games.data")
#define GS(s) OSTR(".ova_games.rodata", s)

enum { G_SNAKE, G_STACK, G_MAZE, NGAMES };
#define G_3D NGAMES                               /* 4th: toom (3D, a separate app: apps/toom.h) */
#define G_FLY (NGAMES + 1)                      /* 5th and 6th: fly and bounce (a separate app: apps/arcade.h) */
#define G_BOUNCE (NGAMES + 2)
#define NHUB (NGAMES + 3)
#define HUB_ROWS 4                                /* rows that fit; the list scrolls */
enum { GM_HUB, GM_INTRO, GM_PLAY, GM_PAUSE, GM_OVER, GM_CLEAR, GM_WIN };
#define G_LEVELS 5

#define SN_W 21                                   /* snake: 21×24 cells of 6 px */
#define SN_H 24
#define SN_C 6
#define SN_X0 1
#define SN_Y0 14
#define SN_MAX (SN_W * SN_H)
#define SN_GOAL 8                                 /* food per level */
#define ST_W 10                                   /* stack: 10×20 cells of 7 px */
#define ST_H 20
#define ST_C 7
#define ST_X0 3
#define ST_Y0 17
#define MZ_MAXW 22                                /* maze: the largest one (level 5) */
#define MZ_MAXH 26
#define MZ_VX 1                                   /* maze window on screen */
#define MZ_VY 14
#define MZ_VW 126
#define MZ_VH 145
#define MZ_TWEEN 80                               /* ms per step between cells */

static struct {
	int mode, game, sel, level, lvsel[NGAMES], score, newrec;
	uint32_t t0, msg_t0, blink_t0, next_blink, rng, pause_t0;
	char msg[32];
	int held_prev; uint32_t held_t0, held_rep;     /* held key (ui_held): slide / keep walking */
	/* snake */
	uint16_t sn_body[SN_MAX]; uint8_t sn_grid[SN_MAX];   /* body (ring buffer of cells) · 0 free, 1 wall, 2 body */
	int sn_head, sn_len, sn_dir, sn_turn[2], sn_nturn, sn_food, sn_eaten, sn_grow; uint32_t sn_t, sn_eat_t;
	/* stack */
	uint8_t st_b[ST_H][ST_W], st_full[ST_H], st_bag[7];
	int st_p, st_r, st_x, st_y, st_next, st_nbag, st_lines, st_lvl, st_nfull, st_landed, st_resets;
	uint32_t st_fall_t, st_lock_t, st_clear_t;
	/* laberinto: bits 1 N · 2 E · 4 S · 8 O (paredes) · 16 rastro · 32 visto (SLAM) */
	uint8_t mz[MZ_MAXH][MZ_MAXW]; uint16_t mz_stk[MZ_MAXW * MZ_MAXH];
	int mz_w, mz_h, mz_c, mz_x, mz_y, mz_fx, mz_fy, mz_q, camx, camy;
	uint32_t mz_move_t, mz_start, mz_time;
	uint8_t mz_par[MZ_MAXH][MZ_MAXW];                   /* chaser: which way to go from every cell (BFS from the player) */
	int en_x, en_y, en_fx, en_fy, en_on, mz_noenemy;     /* chaser: cell, previous cell, active?, (tests: no chaser) */
	uint32_t en_move_t, en_t0;
} gm G_BSS;

/* ---------- texts and tables ---------- */
static const char g_name[NHUB][14] G_DATA = {"snake", "stack", "laberinto", "toom", "vuela", "rebote"};
static const char g_desc[NHUB][20] G_DATA = {"come y crece ♥", "evita overflow", "5 niveles·SLAM", "3d · caza bugs", "no choques ♥", "rompe el muro"};
static const char g_say[NHUB][20] G_DATA = {"¡ñam ñam! ♥", "¡apila bien! ♥", "¡a explorar! ♥", "¡pew pew! ♥", "¡a volar! ♥", "¡boing! ♥"};
static const char g_lvname[NGAMES][G_LEVELS][12] G_DATA = {
	{"sin muros", "esquinas", "barras", "la caja", "remolino"},
	{"lento", "suave", "medio", "rápido", "turbo"},
	{"mini", "pequeño", "mediano", "grande", "modo SLAM"}};
static const char g_keys[NGAMES][4][2][20] G_DATA = {           /* intro: {key, what it does} ("" = note) */
	{{"ANT", "gira a izq"}, {"SIG", "gira a der"}, {"MENU", "pausa"}, {"", "sin bordes: cruzas"}},
	{{"ANT SIG", "mover"}, {"CENTRO", "girar"}, {"VOL", "baja rápido"}, {"MENU", "pausa"}},
	{{"MENU", "arriba"}, {"VOL", "abajo"}, {"ANT SIG", "izq / der"}, {"CENTRO", "salir"}}};
/* ---------- helpers ---------- */
static uint32_t G_CODE grnd(void) { gm.rng = gm.rng * 1664525u + 1013904223u; return gm.rng >> 8; }
static char *G_CODE gcat(char *d, const char *s) { s = tr(s); while (*s) *d++ = *s++; *d = 0; return d; }   /* (translate the fixed part) */
static char *G_CODE gcatn(char *d, unsigned v) { char t[12]; fmt_u(t, v, 1); return gcat(d, t); }
static char *G_CODE gtime(char *d, uint32_t ms) {                    /* m:ss */
	char t[4]; unsigned s = ms / 1000;
	d = gcatn(d, s / 60); *d++ = ':'; fmt_u(t, s % 60, 2); return gcat(d, t);
}
static void G_CODE gsay(const char *a, uint32_t now) {               /* short message while playing (copied, already translated) */
	int n = 0;
	a = tr(a);
	while (*a && n < 30) gm.msg[n++] = *a++;
	gm.msg[n] = 0; gm.msg_t0 = now;
}
static int G_CODE gmsg_on(uint32_t now, uint32_t ms) { return gm.msg[0] && now - gm.msg_t0 < ms; }

/* top bar of the games: text on the left, value on the right and the battery (icon only) */
static void G_CODE gm_bar(const char *l, const char *r, uint32_t now) {
	fill(0, 0, UI_W, 12, C_PANEL);
	hline(0, 12, UI_W, C_LINE);
	path_text(3, 2, l, C_ACCENT);
	int bx = UI_W - 15, low = home.battery < 20 && !home.charging;
	rect(bx, 3, 11, 7, C_MUTED); fill(bx + 11, 5, 1, 3, C_MUTED);
	int w = home.charging ? (int)(now / 350 % 8) : (home.battery * 7 + 50) / 100;
	fill(bx + 2, 5, imin(7, w), 3, low ? C_DANGER : C_ACCENT);
	if (r) text(bx - 4 - text_w(r, 1), 2, r, 1, C_TEXT);
}

/* game pieces (the games do not depend on the companion): snake food = an apple, maze goal = a gold coin */
static void G_CODE apple_icon(int x, int y) {
	circle_fill(x, y + 1, 3, K_APPLE); vline(x, y - 3, 2, K_WOOD); hline(x + 1, y - 3, 2, K_LEAF); px(x - 1, y, C_WHITE);
}
static void G_CODE coin_icon(int x, int y) {
	circle_fill(x, y, 3, K_GOLD); hline(x - 1, y - 1, 3, K_CORAL2); vline(x, y - 1, 3, K_CORAL2);
}

/* short notice at the top (score events, levels) */
static void G_CODE gm_toast(uint32_t now) {
	if (!gmsg_on(now, 1400)) return;
	int w = text_w(gm.msg, 1) + 10, y = 16 - (now - gm.msg_t0 < 150 ? (int)(150 - (now - gm.msg_t0)) / 25 : 0);
	rrect_fill(64 - w / 2, y, w, 13, 4, C_PANEL2); rrect(64 - w / 2, y, w, 13, 4, C_ACCENT);
	text_center(64, y + 3, gm.msg, 1, C_TEXT);
}

/* box over the game (pause, game over, level cleared) */
static void G_CODE gm_box(const char *t, int ts, uint16_t tc, const char *l1, const char *l2, const char *h1, const char *h2, uint32_t now) {
	int y0 = 44; (void)now;
	for (int i = 13 * UI_W; i < UI_W * UI_H; i++) fb[i] = mix(fb[i], C_BG, 150);
	rrect_fill(10, y0, 108, 78, 6, C_PANEL); rrect(10, y0, 108, 78, 6, C_ACCENT);
	text_center(64, y0 + 13, t, ts, tc);
	int y = y0 + (ts == 2 ? 33 : 26);
	if (l1) { text_center(64, y, l1, 1, C_TEXT); y += 10; }
	if (l2) text_center(64, y, l2, 1, C_MUTED);
	if (h1) text_center(64, y0 + 56, h1, 1, C_ACCENT2);
	if (h2) text_center(64, y0 + 66, h2, 1, C_DIM);
}

static void G_CODE g_record(int v) {                                 /* best score (snake, stack: points; maze: levels) */
	if (v > 65535) v = 65535;
	gm.newrec = v > cfg.best[gm.game];
	if (gm.newrec) { cfg.best[gm.game] = (uint16_t)v; cfg_dirty = 1; }   /* saved to flash when leaving games */
}

/* ==================================== SNAKE ==================================== */
static const int8_t sn_dx[4] G_DATA = {1, 0, -1, 0}, sn_dy[4] G_DATA = {0, 1, 0, -1};   /* right, down, left, up */
static const uint8_t sn_ms[G_LEVELS] G_DATA = {180, 160, 145, 130, 115};                  /* ms per step */
/* walls per level: segments {x, y, length, vertical}; 255 = end of level. Row 11 (the exit) stays free. */
static const uint8_t sn_lv[] G_DATA = {
	255,                                                                                     /* 1 no walls */
	2, 2, 5, 0, 2, 2, 5, 1, 14, 2, 5, 0, 18, 2, 5, 1, 2, 21, 5, 0, 2, 17, 5, 1, 14, 21, 5, 0, 18, 17, 5, 1, 255,   /* 2 corners */
	3, 5, 15, 0, 3, 17, 15, 0, 10, 0, 3, 1, 10, 21, 3, 1, 255,                               /* 3 bars */
	2, 2, 5, 0, 2, 2, 5, 1, 14, 2, 5, 0, 18, 2, 5, 1, 2, 21, 5, 0, 2, 17, 5, 1, 14, 21, 5, 0, 18, 17, 5, 1,         /* 4 the box */
	5, 7, 4, 0, 12, 7, 4, 0, 5, 15, 4, 0, 12, 15, 4, 0, 5, 7, 3, 1, 5, 13, 3, 1, 15, 7, 3, 1, 15, 13, 3, 1, 255,
	2, 4, 9, 0, 16, 2, 9, 1, 10, 19, 9, 0, 4, 13, 9, 1, 6, 7, 4, 0, 14, 6, 4, 1, 11, 15, 4, 0, 6, 13, 4, 1, 255};  /* 5 swirl */

static void G_CODE sn_food_place(void) {
	int hc = gm.sn_body[gm.sn_head];
	for (int t = 0; t < 400; t++) {
		int c = (int)(grnd() % SN_MAX);
		if (gm.sn_grid[c] || iabs(c % SN_W - hc % SN_W) + iabs(c / SN_W - hc / SN_W) < 4) continue;
		gm.sn_food = c; return;
	}
	for (int c = 0; c < SN_MAX; c++) if (!gm.sn_grid[c]) { gm.sn_food = c; return; }
}
static void G_CODE sn_load(uint32_t now) {
	for (int i = 0; i < SN_MAX; i++) gm.sn_grid[i] = 0;
	const uint8_t *p = sn_lv;
	for (int lv = gm.level; lv; ) if (*p++ == 255) lv--;
	for (; *p != 255; p += 4)
		for (int k = 0; k < p[2]; k++) gm.sn_grid[(p[1] + (p[3] ? k : 0)) * SN_W + p[0] + (p[3] ? 0 : k)] = 1;
	gm.sn_len = 4; gm.sn_head = 3;
	for (int k = 0; k < 4; k++) { int c = 11 * SN_W + 7 + k; gm.sn_body[k] = (uint16_t)c; gm.sn_grid[c] = 2; }
	gm.sn_dir = 0; gm.sn_nturn = 0; gm.sn_grow = 0; gm.sn_eaten = 0;
	sn_food_place();
	gm.sn_t = now + 600;                                            /* a moment to get ready */
}
static void G_CODE g_clear(uint32_t now);
static void G_CODE sn_step(uint32_t now) {
	if (gm.sn_nturn) { gm.sn_dir = (gm.sn_dir + gm.sn_turn[0]) & 3; gm.sn_turn[0] = gm.sn_turn[1]; gm.sn_nturn--; }
	int hc = gm.sn_body[gm.sn_head];
	int x = (hc % SN_W + sn_dx[gm.sn_dir] + SN_W) % SN_W, y = (hc / SN_W + sn_dy[gm.sn_dir] + SN_H) % SN_H;   /* no edges */
	int nc = y * SN_W + x, tail = gm.sn_body[(gm.sn_head - gm.sn_len + 1 + SN_MAX) % SN_MAX], grow = gm.sn_grow > 0;
	if (!grow) gm.sn_grid[tail] = 0;                                 /* the tail moves away: its cell can be entered */
	if (gm.sn_grid[nc]) {                                            /* a wall or its own body */
		if (!grow) gm.sn_grid[tail] = 2;
		gm.mode = GM_OVER; gm.t0 = now; g_record(gm.score); gsay(GS("¡ups!"), now);
		return;
	}
	if (grow) { gm.sn_len++; gm.sn_grow--; }
	gm.sn_head = (gm.sn_head + 1) % SN_MAX; gm.sn_body[gm.sn_head] = (uint16_t)nc; gm.sn_grid[nc] = 2;
	if (nc == gm.sn_food) {
		gm.sn_grow += 2; gm.sn_eaten++; gm.score += 10 * (gm.level + 1); gm.sn_eat_t = now;
		part_add(P_HEART, SN_X0 + x * SN_C, SN_Y0 + y * SN_C - 3, 0, now, 900);
		gsay(g_say[G_SNAKE], now);
		if (gm.sn_eaten >= SN_GOAL) g_clear(now); else sn_food_place();
	}
}
static void G_CODE sn_tick(uint32_t now) {
	if ((int32_t)(now - gm.sn_t) < 0) return;
	if (now - gm.sn_t > 500) gm.sn_t = now;                          /* after a pause: do not catch up on steps */
	gm.sn_t += sn_ms[gm.level];
	sn_step(now);
}
static void G_CODE sn_turn(int t) { if (gm.sn_nturn < 2) gm.sn_turn[gm.sn_nturn++] = t; }   /* 1 = right, 3 = left */

static void G_CODE sn_draw(uint32_t now) {
	clear(C_BG);
	for (int y = 0; y <= SN_H; y += 2) for (int x = 0; x <= SN_W; x += 2) px(SN_X0 + x * SN_C, SN_Y0 + y * SN_C, C_GRID);
	uint16_t wf = mix(C_BG, C_ACCENT2, 70), wb = mix(C_BG, C_ACCENT2, 170);
	for (int c = 0; c < SN_MAX; c++) if (gm.sn_grid[c] == 1) {
		int x = SN_X0 + c % SN_W * SN_C, y = SN_Y0 + c / SN_W * SN_C;
		fill(x, y, SN_C, SN_C, wf); rect(x, y, SN_C, SN_C, wb);
	}
	int fx = SN_X0 + gm.sn_food % SN_W * SN_C + 3, fy = SN_Y0 + gm.sn_food / SN_W * SN_C + 3;
	if (gm.mode != GM_CLEAR) { circle(fx, fy, 5 + wave(now, 900, 1), C_PINK, 70); apple_icon(fx, fy); }
	uint16_t c1 = K_DIFF_A, c2 = K_LEAF2;                             /* the snake's own green */
	int dead = gm.mode == GM_OVER && (now - gm.t0) / 140 % 2 == 0 && now - gm.t0 < 900;
	for (int k = gm.sn_len - 1; k >= 1; k--) {                       /* from the tail to the head */
		int c = gm.sn_body[(gm.sn_head - k + SN_MAX) % SN_MAX], x = SN_X0 + c % SN_W * SN_C, y = SN_Y0 + c / SN_W * SN_C;
		int in = k == gm.sn_len - 1;                                 /* thinner tail tip */
		rrect_fill(x + in, y + in, SN_C - 2 * in, SN_C - 2 * in, 2, dead ? C_DANGER : mix(c1, c2, k & 1 ? 150 : 40));
	}
	int hc = gm.sn_body[gm.sn_head], hx = SN_X0 + hc % SN_W * SN_C, hy = SN_Y0 + hc / SN_W * SN_C;   /* the head: a block, no face */
	rrect_fill(hx, hy, SN_C, SN_C, 2, dead ? C_DANGER : now - gm.sn_eat_t < 300 ? mix(c1, C_WHITE, 120) : c1);
	px(hx + 1, hy + 1, mix(c1, C_WHITE, 170));
	parts_draw(now);
	char l[24], r[12], *p = gcat(l, GS("nivel "));
	p = gcatn(p, (unsigned)gm.level + 1); p = gcat(p, GS(" · ")); p = gcatn(p, (unsigned)gm.sn_eaten); p = gcat(p, GS("/8"));
	gcatn(r, (unsigned)gm.score);
	gm_bar(l, r, now);
	if (gm.mode == GM_PLAY) gm_toast(now);
}

/* ==================================== STACK ==================================== */
/* the 7 four-square pieces in their n×n box (rotation: (x, y) → (n-1-y, x)); their own palette colours */
static const uint8_t st_n[7] G_DATA = {4, 2, 3, 3, 3, 3, 3};
static const uint8_t st_cells[7][8] G_DATA = {
	{0, 1, 1, 1, 2, 1, 3, 1}, {0, 0, 1, 0, 0, 1, 1, 1}, {1, 0, 0, 1, 1, 1, 2, 1}, {1, 0, 2, 0, 0, 1, 1, 1},
	{0, 0, 1, 0, 1, 1, 2, 1}, {0, 0, 0, 1, 1, 1, 2, 1}, {2, 0, 0, 1, 1, 1, 2, 1}};       /* I O T S Z J L */
static const uint16_t st_col[7] G_DATA = {C_PINK, K_ACCENT, K_DIFF_A, K_GOLD, HEXC(0xb48cff), K_CORAL, K_ACCENT2};
static const uint16_t st_ms[15] G_DATA = {800, 700, 600, 500, 420, 350, 290, 240, 200, 165, 135, 110, 90, 75, 60};
static const uint16_t st_pts[5] G_DATA = {0, 100, 300, 500, 800};
static const char st_msg[5][10] G_DATA = {"", "¡bien!", "¡doble!", "¡triple!", "¡x4! ♥"};
static const int8_t st_kick[12] G_DATA = {0, 0, -1, 0, 1, 0, 0, -1, -2, 0, 2, 0};

static void G_CODE st_cell(int p, int r, int k, int *x, int *y) {
	int cx = st_cells[p][k * 2], cy = st_cells[p][k * 2 + 1], n = st_n[p];
	for (int i = 0; i < r; i++) { int t = cx; cx = n - 1 - cy; cy = t; }
	*x = cx; *y = cy;
}
static int G_CODE st_fits(int p, int r, int x, int y) {
	for (int k = 0; k < 4; k++) {
		int cx, cy; st_cell(p, r, k, &cx, &cy); cx += x; cy += y;
		if (cx < 0 || cx >= ST_W || cy >= ST_H || (cy >= 0 && gm.st_b[cy][cx])) return 0;
	}
	return 1;
}
static int G_CODE st_take(void) {                                    /* bag of the 7 shuffled pieces */
	if (!gm.st_nbag) {
		for (int i = 0; i < 7; i++) gm.st_bag[i] = (uint8_t)i;
		for (int i = 6; i > 0; i--) { int j = (int)(grnd() % (uint32_t)(i + 1)); uint8_t t = gm.st_bag[i]; gm.st_bag[i] = gm.st_bag[j]; gm.st_bag[j] = t; }
		gm.st_nbag = 7;
	}
	return gm.st_bag[--gm.st_nbag];
}
static void G_CODE st_over(uint32_t now) {
	gm.mode = GM_OVER; gm.t0 = now; g_record(gm.score); gsay(GS("core dump"), now);
}
static void G_CODE st_spawn(uint32_t now) {
	gm.st_p = gm.st_next; gm.st_next = st_take();
	gm.st_r = 0; gm.st_x = (ST_W - st_n[gm.st_p]) / 2; gm.st_y = gm.st_p == 0 ? -1 : 0;
	gm.st_landed = 0; gm.st_resets = 0; gm.st_fall_t = now;
	if (!st_fits(gm.st_p, 0, gm.st_x, gm.st_y)) st_over(now);
}
static void G_CODE st_start(uint32_t now) {
	for (int y = 0; y < ST_H; y++) { gm.st_full[y] = 0; for (int x = 0; x < ST_W; x++) gm.st_b[y][x] = 0; }
	gm.st_nbag = 0; gm.st_next = st_take(); gm.st_lines = 0; gm.st_lvl = gm.level; gm.st_nfull = 0;
	st_spawn(now);
}
static void G_CODE st_lock(uint32_t now) {
	for (int k = 0; k < 4; k++) {
		int cx, cy; st_cell(gm.st_p, gm.st_r, k, &cx, &cy); cx += gm.st_x; cy += gm.st_y;
		if (cy < 0) { st_over(now); return; }                         /* it sticks out at the top */
		gm.st_b[cy][cx] = (uint8_t)(gm.st_p + 1);
	}
	int n = 0;
	for (int y = 0; y < ST_H; y++) {
		int f = 1;
		for (int x = 0; x < ST_W; x++) if (!gm.st_b[y][x]) f = 0;
		gm.st_full[y] = (uint8_t)f; n += f;
	}
	if (!n) { st_spawn(now); return; }
	gm.st_nfull = n; gm.st_clear_t = now;
	gm.score += st_pts[n] * (gm.st_lvl + 1);
	int before = gm.st_lines / 10;
	gm.st_lines += n;
	if (gm.st_lines / 10 > before) { gm.st_lvl++; gsay(GS("¡nivel! ♥"), now); } else gsay(st_msg[n], now);
	for (int k = 0; k < n + 1; k++) part_add(P_HEART, 92 + (int)(grnd() % 18), 128, 0, now + (uint32_t)k * 120, 1000);
}
static void G_CODE st_collapse(uint32_t now) {
	int dst = ST_H - 1;
	for (int y = ST_H - 1; y >= 0; y--) if (!gm.st_full[y]) {
		if (dst != y) for (int x = 0; x < ST_W; x++) gm.st_b[dst][x] = gm.st_b[y][x];
		dst--;
	}
	for (; dst >= 0; dst--) for (int x = 0; x < ST_W; x++) gm.st_b[dst][x] = 0;
	for (int y = 0; y < ST_H; y++) gm.st_full[y] = 0;
	gm.st_nfull = 0;
	st_spawn(now);
}
static void G_CODE st_touch(uint32_t now) { if (gm.st_landed && gm.st_resets < 12) { gm.st_resets++; gm.st_lock_t = now; } }
static void G_CODE st_move(int dx, uint32_t now) {
	if (gm.st_nfull || !st_fits(gm.st_p, gm.st_r, gm.st_x + dx, gm.st_y)) return;
	gm.st_x += dx; st_touch(now);
}
static void G_CODE st_rotate(uint32_t now) {
	if (gm.st_nfull || gm.st_p == 1) return;                          /* the O does not rotate */
	int r = (gm.st_r + 1) & 3;
	for (int k = 0; k < 6; k++) {
		int x = gm.st_x + st_kick[k * 2], y = gm.st_y + st_kick[k * 2 + 1];
		if (st_fits(gm.st_p, r, x, y)) { gm.st_r = r; gm.st_x = x; gm.st_y = y; st_touch(now); return; }
	}
}
static void G_CODE st_tick(uint32_t now) {
	if (gm.mode != GM_PLAY) return;
	if (gm.st_nfull) { if (now - gm.st_clear_t >= 280) st_collapse(now); return; }
	int h = ui_held;                                                  /* held PREV/NEXT: slide */
	if (h != UI_K_LEFT && h != UI_K_RIGHT) gm.held_prev = 0;
	else if (h != gm.held_prev) { gm.held_prev = h; gm.held_t0 = gm.held_rep = now; }   /* the key press already made the first step */
	else if (now - gm.held_t0 > 230 && now - gm.held_rep >= 70) { gm.held_rep = now; st_move(h == UI_K_LEFT ? -1 : 1, now); }
	int soft = ui_held == UI_K_DOWN;                                  /* hold VOL: drop fast */
	uint32_t iv = soft ? 40 : st_ms[imin(gm.st_lvl, 14)];
	if (st_fits(gm.st_p, gm.st_r, gm.st_x, gm.st_y + 1)) {
		gm.st_landed = 0;
		if (now - gm.st_fall_t >= iv) { gm.st_fall_t = now; gm.st_y++; if (soft) gm.score++; }
	} else {
		if (!gm.st_landed) { gm.st_landed = 1; gm.st_lock_t = now; }
		if (now - gm.st_lock_t >= (soft ? 150u : 500u)) st_lock(now);
	}
}

static void G_CODE st_block(int x, int y, int s, uint16_t c) {
	fill(x, y, s, s, c);
	hline(x, y, s, mix(c, C_WHITE, 120)); vline(x, y + 1, s - 1, mix(c, C_WHITE, 60));
	hline(x + 1, y + s - 1, s - 1, mix(c, C_BG, 120)); vline(x + s - 1, y + 1, s - 2, mix(c, C_BG, 90));
}
static void G_CODE st_label(int y, const char *k, unsigned v) {
	char t[12];
	text(80, y, k, 1, C_DIM); fmt_u(t, v, 1); text(80, y + 9, t, 1, C_TEXT);
}
static void G_CODE st_draw(uint32_t now) {
	clear(C_BG);
	int bw = ST_W * ST_C, bh = ST_H * ST_C;
	fill(ST_X0, ST_Y0, bw, bh, C_PANEL);
	rect(ST_X0 - 1, ST_Y0 - 1, bw + 2, bh + 2, C_LINE2);
	for (int x = 1; x < ST_W; x++) for (int y = 1; y < ST_H; y++) px(ST_X0 + x * ST_C - 1, ST_Y0 + y * ST_C - 1, C_LINE);
	int flash = (now - gm.st_clear_t) / 70 % 2;
	for (int y = 0; y < ST_H; y++) for (int x = 0; x < ST_W; x++) {
		int v = gm.st_b[y][x];
		if (!v) continue;
		uint16_t c = st_col[v - 1];
		if (gm.st_full[y]) c = flash ? C_WHITE : mix(c, C_WHITE, 128);
		if (gm.mode == GM_OVER) c = mix(c, C_BG, 120);
		st_block(ST_X0 + x * ST_C, ST_Y0 + y * ST_C, ST_C - 1, c);
	}
	if (!gm.st_nfull && gm.mode != GM_OVER) {
		int gy = gm.st_y, cx, cy;
		uint16_t c = st_col[gm.st_p];
		while (st_fits(gm.st_p, gm.st_r, gm.st_x, gy + 1)) gy++;
		for (int k = 0; k < 4; k++) {                                /* ghost: where it will land */
			st_cell(gm.st_p, gm.st_r, k, &cx, &cy);
			if (gy + cy >= 0) rect(ST_X0 + (gm.st_x + cx) * ST_C, ST_Y0 + (gy + cy) * ST_C, ST_C - 1, ST_C - 1, mix(C_PANEL, c, 110));
		}
		for (int k = 0; k < 4; k++) {
			st_cell(gm.st_p, gm.st_r, k, &cx, &cy);
			if (gm.st_y + cy >= 0) st_block(ST_X0 + (gm.st_x + cx) * ST_C, ST_Y0 + (gm.st_y + cy) * ST_C, ST_C - 1, c);
		}
	}
	/* side panel: next piece, points, lines and level */
	text(80, 17, GS("sig."), 1, C_DIM);
	rrect(78, 26, 46, 22, 4, C_LINE2);
	{
		int p = gm.st_next, x0 = 9, x1 = 0, y0 = 9, y1 = 0, cx, cy;
		for (int k = 0; k < 4; k++) { st_cell(p, 0, k, &cx, &cy); x0 = imin(x0, cx); x1 = imax(x1, cx); y0 = imin(y0, cy); y1 = imax(y1, cy); }
		int ox = 101 - (x1 - x0 + 1) * 5 / 2 - x0 * 5, oy = 37 - (y1 - y0 + 1) * 5 / 2 - y0 * 5;
		for (int k = 0; k < 4; k++) { st_cell(p, 0, k, &cx, &cy); st_block(ox + cx * 5, oy + cy * 5, 4, st_col[p]); }
	}
	st_label(53, GS("puntos"), (unsigned)gm.score);
	st_label(75, GS("líneas"), (unsigned)gm.st_lines);
	st_label(97, GS("nivel"), (unsigned)gm.st_lvl + 1);
	if (gm.mode == GM_PLAY && gmsg_on(now, 1500)) text_center(101, 118, gm.msg, 1, C_PINK);
	parts_draw(now);
	gm_bar(GS("~/stack"), 0, now);
}

/* ===================================== MAZE ==================================== */
static const uint8_t mz_dim[G_LEVELS][2] G_DATA = {{6, 7}, {8, 9}, {11, 13}, {16, 20}, {22, 26}};
static const int8_t mz_dx[4] G_DATA = {0, 1, 0, -1}, mz_dy[4] G_DATA = {-1, 0, 1, 0};   /* N E S O */
static const int8_t mz_key[8] G_DATA = {-1, 0, 2, 3, 1, -1, -1, -1};                    /* key → direction */

/* SEVERAL PATHS: after the perfect maze is built, dead ends are opened up ("braid"), so there are alternative routes
 * to escape from the ball chasing you. Percentage of dead ends opened per level: */
static const uint8_t mz_braid[G_LEVELS] G_DATA = {45, 50, 55, 55, 50};
static void G_CODE mz_gen(void) {                                    /* perfect maze (DFS with its own stack) + extra routes */
	int w = gm.mz_w, h = gm.mz_h, n = 0;
	for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) gm.mz[y][x] = 15;
	gm.mz_stk[n++] = 0; gm.mz[0][0] |= 16;
	while (n) {
		int c = gm.mz_stk[n - 1], x = c % MZ_MAXW, y = c / MZ_MAXW, opt[4], k = 0;
		for (int d = 0; d < 4; d++) {
			int nx = x + mz_dx[d], ny = y + mz_dy[d];
			if (nx >= 0 && ny >= 0 && nx < w && ny < h && !(gm.mz[ny][nx] & 16)) opt[k++] = d;
		}
		if (!k) { n--; continue; }
		int d = opt[grnd() % (uint32_t)k], nx = x + mz_dx[d], ny = y + mz_dy[d];
		gm.mz[y][x] &= (uint8_t)~(1 << d); gm.mz[ny][nx] &= (uint8_t)~(1 << ((d + 2) & 3));
		gm.mz[ny][nx] |= 16;
		gm.mz_stk[n++] = (uint16_t)(ny * MZ_MAXW + nx);
	}
	int added = 0, want = 2 + w * h / 20;                              /* minimum extra openings (small mazes too) */
	for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) {
		int v = gm.mz[y][x] & 15;
		if ((v & 1) + (v >> 1 & 1) + (v >> 2 & 1) + (v >> 3 & 1) < 3 || (int)(grnd() % 100) >= mz_braid[gm.level]) continue;
		int opt[4], k = 0;                                            /* dead end: open one of its inner walls */
		for (int d = 0; d < 4; d++) {
			int nx = x + mz_dx[d], ny = y + mz_dy[d];
			if ((v & (1 << d)) && nx >= 0 && ny >= 0 && nx < w && ny < h) opt[k++] = d;
		}
		if (!k) continue;
		int d = opt[grnd() % (uint32_t)k], nx = x + mz_dx[d], ny = y + mz_dy[d];
		gm.mz[y][x] &= (uint8_t)~(1 << d); gm.mz[ny][nx] &= (uint8_t)~(1 << ((d + 2) & 3)); added++;
	}
	for (int tries = 0; added < want && tries < 4000; tries++) {        /* if still short: random inner walls */
		int x = (int)(grnd() % (uint32_t)w), y = (int)(grnd() % (uint32_t)h), d = (int)(grnd() % 4), nx = x + mz_dx[d], ny = y + mz_dy[d];
		if (nx < 0 || ny < 0 || nx >= w || ny >= h || !(gm.mz[y][x] & (1 << d))) continue;
		gm.mz[y][x] &= (uint8_t)~(1 << d); gm.mz[ny][nx] &= (uint8_t)~(1 << ((d + 2) & 3)); added++;
	}
	for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) gm.mz[y][x] &= 15;
}
static void G_CODE mz_seen(void) {                                   /* SLAM mode: what the lidar reaches */
	if (gm.level != G_LEVELS - 1) return;
	for (int y = gm.mz_y - 3; y <= gm.mz_y + 3; y++) for (int x = gm.mz_x - 3; x <= gm.mz_x + 3; x++)
		if (x >= 0 && y >= 0 && x < gm.mz_w && y < gm.mz_h && (x - gm.mz_x) * (x - gm.mz_x) + (y - gm.mz_y) * (y - gm.mz_y) <= 10)
			gm.mz[y][x] |= 32;
}
/* THE BALL THAT CHASES YOU: it comes in through the SAME ENTRANCE as you (cell 0,0) once you are 3 cells away (or after
 * 6 s, if you are still at the entrance). BFS from you along the corridors; mz_par = the direction that gets closer */
static const uint16_t en_ms[G_LEVELS] G_DATA = {650, 560, 480, 420, 360};          /* ms per cell */
static void G_CODE en_bfs(void) {
	int w = gm.mz_w, h = gm.mz_h, qh = 0, qt = 0;
	for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) gm.mz_par[y][x] = 0xFF;
	gm.mz_par[gm.mz_y][gm.mz_x] = 4;                                          /* the player */
	gm.mz_stk[qt++] = (uint16_t)(gm.mz_y * MZ_MAXW + gm.mz_x);
	while (qh < qt) {
		int c = gm.mz_stk[qh++], x = c % MZ_MAXW, y = c / MZ_MAXW;
		for (int d = 0; d < 4; d++) {
			if (gm.mz[y][x] & (1 << d)) continue;
			int nx = x + mz_dx[d], ny = y + mz_dy[d];
			if (gm.mz_par[ny][nx] != 0xFF) continue;
			gm.mz_par[ny][nx] = (uint8_t)((d + 2) & 3);                       /* from there, come back here */
			gm.mz_stk[qt++] = (uint16_t)(ny * MZ_MAXW + nx);
		}
	}
}
static void G_CODE en_tick(uint32_t now) {
	if (gm.mz_noenemy) return;
	if (!gm.en_on) {
		if (now - gm.en_t0 < 3000 || (gm.mz_x + gm.mz_y < 3 && now - gm.en_t0 < 6000)) return;
		gm.en_on = 1; gm.en_move_t = now; gsay(GS("¡ahí viene! corre"), now);
	}
	if (gm.en_x == gm.mz_x && gm.en_y == gm.mz_y) goto caught;
	if (now - gm.en_move_t < en_ms[gm.level]) return;
	en_bfs();
	int d = gm.mz_par[gm.en_y][gm.en_x];
	if (d > 3) return;
	gm.en_fx = gm.en_x; gm.en_fy = gm.en_y;
	gm.en_x += mz_dx[d]; gm.en_y += mz_dy[d]; gm.en_move_t = now;
	if (gm.en_x != gm.mz_x || gm.en_y != gm.mz_y) return;
caught:
	gm.mode = GM_OVER; gm.t0 = now; gm.newrec = 0; gsay(GS("¡ay!"), now);
}
/* balls: you (interface colour) and the chaser (red; purple if the interface is red, orange or pink) */
static void G_CODE mz_ball(int cx, int cy, int r, uint16_t c) {
	circle_fill(cx + 1, cy + 1, r, mix(C_BG, c, 60));                     /* shadow */
	circle_fill(cx, cy, r, c);
	circle_fill(cx - r / 3, cy - r / 3, imax(1, r / 3), mix(c, C_WHITE, 170));   /* shine */
}
static uint16_t G_CODE en_col(void) { return ui_theme_warm() ? HEXC(0xb48cff) : K_RED; }
static void G_CODE en_draw(int cx, int cy, int c, uint32_t now) {
	int r = imax(3, c / 2 - 2);
	circle(cx, cy, r + 2 + (int)(now / 150 % 2), en_col(), 90);          /* pulsing aura */
	mz_ball(cx, cy, r, en_col());
}

static void G_CODE mz_load(uint32_t now) {
	gm.mz_w = mz_dim[gm.level][0]; gm.mz_h = mz_dim[gm.level][1];
	gm.mz_c = imax(10, imin(16, imin(MZ_VW / gm.mz_w, MZ_VH / gm.mz_h)));
	mz_gen();
	gm.mz_x = gm.mz_y = gm.mz_fx = gm.mz_fy = 0; gm.mz_q = -1; gm.camx = gm.camy = 0;
	gm.mz[0][0] |= 16;
	gm.mz_move_t = now - 1000; gm.mz_start = now;
	mz_seen();
	gm.en_x = gm.en_fx = 0; gm.en_y = gm.en_fy = 0; gm.en_on = 0; gm.en_t0 = now; gm.en_move_t = now;   /* it comes out of your entrance */
}
static void G_CODE mz_try(int d, uint32_t now) {
	if (gm.mz[gm.mz_y][gm.mz_x] & (1 << d)) return;                  /* wall */
	gm.mz_fx = gm.mz_x; gm.mz_fy = gm.mz_y;
	gm.mz_x += mz_dx[d]; gm.mz_y += mz_dy[d]; gm.mz_move_t = now;
	gm.mz[gm.mz_y][gm.mz_x] |= 16;
	mz_seen();
	if (gm.mz_x == gm.mz_w - 1 && gm.mz_y == gm.mz_h - 1) {
		gm.mz_time = now - gm.mz_start;
		g_record(gm.level + 1);
		g_clear(now);
	}
}
static void G_CODE mz_tick(uint32_t now) {
	int h = ui_held, d = h > 0 && h < 8 ? mz_key[h] : -1;            /* the 4 directions from the held key */
	if (d < 0) gm.held_prev = 0;
	else if (h != gm.held_prev) { gm.held_prev = h; gm.held_t0 = gm.held_rep = now; gm.mz_q = d; }
	else if (now - gm.held_t0 >= 230 && now - gm.held_rep >= 110) { gm.held_rep = now; gm.mz_q = d; }
	if (gm.mz_q >= 0 && now - gm.mz_move_t >= MZ_TWEEN) { int q = gm.mz_q; gm.mz_q = -1; mz_try(q, now); }
	if (gm.mode == GM_PLAY) en_tick(now);
}
static int G_CODE mz_cam(int *cv, int target, int size, int view) {  /* on-screen offset (smooth camera) */
	if (size <= view) return (view - size) / 2;
	int t = imax(0, imin(size - view, target - view / 2)), d = t - *cv;
	*cv += d / 3 + (d > 0) - (d < 0);
	return -*cv;
}
static void G_CODE mz_draw(uint32_t now) {
	clear(C_BG);
	int c = gm.mz_c, slam = gm.level == G_LEVELS - 1;
	uint32_t a = now - gm.mz_move_t;
	int k = a >= MZ_TWEEN ? 256 : (int)a * 256 / MZ_TWEEN;
	int ppx = (gm.mz_fx * 256 + (gm.mz_x - gm.mz_fx) * k) * c / 256 + c / 2;
	int ppy = (gm.mz_fy * 256 + (gm.mz_y - gm.mz_fy) * k) * c / 256 + c / 2;
	int ox = MZ_VX + mz_cam(&gm.camx, ppx, gm.mz_w * c, MZ_VW), oy = MZ_VY + mz_cam(&gm.camy, ppy, gm.mz_h * c, MZ_VH);
	int rl = 3 * c + c / 2;                                            /* lidar range (px) */
	uint16_t wl = slam ? C_ACCENT : C_ACCENT2, wd = mix(C_BG, C_ACCENT2, 100), tr = mix(C_BG, C_ACCENT, 80);
	for (int y = 0; y < gm.mz_h; y++) {
		int sy = oy + y * c;
		if (sy > UI_H || sy + c < MZ_VY) continue;
		for (int x = 0; x < gm.mz_w; x++) {
			int sx = ox + x * c;
			if (sx > UI_W || sx + c < 0) continue;
			int v = gm.mz[y][x];
			uint16_t col = wl;
			if (slam) {
				int dx = sx + c / 2 - (ox + ppx), dy = sy + c / 2 - (oy + ppy);
				if (dx * dx + dy * dy > rl * rl) { if (!(v & 32)) continue; col = wd; }
			}
			if (v & 16) fill(sx + c / 2 - 1, sy + c / 2 - 1, 2, 2, tr);   /* trail */
			if (v & 1) hline(sx, sy, c + 1, col);
			if (v & 4) hline(sx, sy + c, c + 1, col);
			if (v & 8) vline(sx, sy, c + 1, col);
			if (v & 2) vline(sx + c, sy, c + 1, col);
			if (c >= 14) {                                           /* thick walls in the small mazes */
				if (v & 1) hline(sx, sy + 1, c + 1, col);
				if (v & 8) vline(sx + 1, sy, c + 1, col);
			}
		}
	}
	int gx = ox + (gm.mz_w - 1) * c + c / 2, gy = oy + (gm.mz_h - 1) * c + c / 2;
	if (!slam || (gm.mz[gm.mz_h - 1][gm.mz_w - 1] & 32)) {             /* goal: a gold coin */
		circle(gx, gy, c / 2 - 1 + wave(now, 900, 1), C_PINK, 110);
		coin_icon(gx, gy);
	}
	if (slam) {                                                       /* the lidar: ring and sweep */
		circle(ox + ppx, oy + ppy, rl, C_ACCENT, 45);
		int ang = (int)(now / 4 % 360);
		for (int r = 5; r < rl; r += 2) pxa(ox + ppx + icos(ang) * r / 1024, oy + ppy + isin(ang) * r / 1024, C_ACCENT, 170 - r * 130 / rl);
	}
	if (!gm.en_on && gm.mode == GM_PLAY && now - gm.en_t0 > 1500)        /* the entrance glows: it will come out from there */
		circle(ox + c / 2, oy + c / 2, c / 2 - 1 + (int)(now / 200 % 2), en_col(), 120);
	if (gm.en_on || gm.mode == GM_OVER) {                               /* the chaser (in SLAM mode, only if the lidar sees it) */
		uint32_t b = now - gm.en_move_t;
		int kb = b >= 160 ? 256 : (int)b * 256 / 160;
		int ex = (gm.en_fx * 256 + (gm.en_x - gm.en_fx) * kb) * c / 256 + c / 2, ey = (gm.en_fy * 256 + (gm.en_y - gm.en_fy) * kb) * c / 256 + c / 2;
		int dx = ex - ppx, dy = ey - ppy;
		if (!slam || dx * dx + dy * dy <= rl * rl) en_draw(ox + ex, oy + ey, c, now);
	}
	int happy = gm.mode == GM_CLEAR || gm.mode == GM_WIN;              /* you: a ball in the interface colour */
	mz_ball(ox + ppx, oy + ppy - (happy ? iabs(wave(now, 500, 2)) : 0), imax(3, c / 2 - 2), C_ACCENT);
	parts_draw(now);
	char l[20], r[8];
	gcat(gcatn(gcat(l, GS("nivel ")), (unsigned)gm.level + 1), GS("/5"));
	gtime(r, gm.mode == GM_PLAY ? now - gm.mz_start : gm.mode == GM_PAUSE ? gm.pause_t0 - gm.mz_start : gm.mz_time);
	gm_bar(l, r, now);
	if (gm.mode == GM_PLAY) gm_toast(now);
}

/* ============================== GAME (shared) ============================== */
static void G_CODE g_start(uint32_t now) {
	gm.mode = GM_PLAY; gm.t0 = now; gm.score = 0; gm.newrec = 0; gm.msg[0] = 0;
	gm.level = gm.lvsel[gm.game]; gm.held_prev = 0;
	for (int i = 0; i < NPART; i++) parts[i].kind = P_NONE;
	if (gm.game == G_SNAKE) sn_load(now); else if (gm.game == G_STACK) st_start(now); else mz_load(now);
}
static void G_CODE g_clear(uint32_t now) {                           /* level cleared (snake, maze) */
	gm.mode = GM_CLEAR; gm.t0 = now;
	for (int k = 0; k < 6; k++) part_add(P_HEART, 30 + (int)(grnd() % 68), 120, 0, now + (uint32_t)k * 90, 1300);
	if (gm.level == G_LEVELS - 1 && gm.game == G_SNAKE) g_record(gm.score);
}
static void G_CODE g_next(uint32_t now) {
	if (gm.level >= G_LEVELS - 1) { gm.mode = GM_WIN; gm.t0 = now; if (gm.game == G_SNAKE) g_record(gm.score); return; }
	gm.level++; gm.mode = GM_PLAY; gm.t0 = now; gm.msg[0] = 0;
	if (gm.game == G_SNAKE) sn_load(now); else mz_load(now);
}
static void G_CODE g_pause(uint32_t now) { gm.mode = GM_PAUSE; gm.pause_t0 = now; }
static void G_CODE g_resume(uint32_t now) {
	gm.mode = GM_PLAY;
	gm.mz_start += now - gm.pause_t0; gm.st_fall_t = now; gm.st_lock_t = now; gm.sn_t = now + 300;
}
static void G_CODE g_intro(uint32_t now) { gm.mode = GM_INTRO; gm.t0 = now; gsay(GS("¿otra? ♥"), now); }

static void G_CODE g_overlay(uint32_t now) {
	char a[28], b[28], *p;
	switch (gm.mode) {
	case GM_PAUSE: gm_box(GS("pausa"), 2, C_ACCENT, 0, 0, GS("CENTRO = seguir"), GS("MENU = salir"), now); break;
	case GM_OVER:
		gcatn(gcat(a, GS("puntos ")), (unsigned)gm.score);
		if (gm.newrec) gcat(b, GS("¡nuevo récord! ♥")); else gcatn(gcat(b, GS("récord ")), (unsigned)cfg.best[gm.game]);
		if (gm.game == G_STACK) gm_box(GS("stack overflow"), 1, C_DANGER, a, b, GS("CENTRO = otra vez"), GS("MENU = salir"), now);
		else if (gm.game == G_MAZE) gm_box(GS("¡atrapado!"), 2, C_DANGER, GS("te alcanzó"), g_lvname[G_MAZE][gm.level], GS("CENTRO = otra vez"), GS("MENU = salir"), now);
		else gm_box(GS("¡ups!"), 2, C_DANGER, a, b, GS("CENTRO = otra vez"), GS("MENU = salir"), now);
		break;
	case GM_CLEAR:
		p = gcatn(gcat(a, GS("¡nivel ")), (unsigned)gm.level + 1); gcat(p, GS("!"));
		if (gm.level < G_LEVELS - 1) gcat(gcat(b, GS("sigue: ")), g_lvname[gm.game][gm.level + 1]); else gcat(b, GS("¡el último! ♥"));
		if (gm.game == G_MAZE) { char t[24]; gtime(gcat(t, GS("tiempo ")), gm.mz_time); gm_box(a, 2, C_ACCENT, t, b, GS("CENTRO = seguir"), 0, now); }
		else { char t[24]; gcatn(gcat(t, GS("puntos ")), (unsigned)gm.score); gm_box(a, 2, C_ACCENT, t, b, GS("CENTRO = seguir"), 0, now); }
		break;
	case GM_WIN:
		if (gm.game == G_SNAKE) gcatn(gcat(b, GS("puntos ")), (unsigned)gm.score); else gcat(b, GS("¡lo mapeaste todo!"));
		gm_box(GS("¡ganaste!"), 2, C_PINK, GS("los 5 niveles ♥"), b, GS("CENTRO = volver"), 0, now);
		break;
	}
}

/* ============================ LIST AND COVERS ============================ */
static void G_CODE game_icon(int g, int cx, int cy, int on, uint32_t now) {
	uint16_t c = on ? C_ACCENT : C_DIM, c2 = on ? C_ACCENT2 : C_LINE2;
	uint32_t t = on ? now : 0;
	if (g == G_SNAKE) {
		for (int k = 0; k < 5; k++) fill(cx - 10 + k * 4, cy + 1 + wave(t + (uint32_t)(4 - k) * 140, 900, 2), 4, 4, k == 4 ? c : c2);
		px(cx + 8, cy + 2 + wave(t, 900, 2), C_INK);
		circle_fill(cx + 3, cy - 6, 1, C_PINK);
	} else if (g == G_STACK) {
		fill(cx - 8, cy + 6, 16, 3, c2); fill(cx - 8, cy + 3, 6, 3, c2); fill(cx + 3, cy + 3, 5, 3, c2);
		int fy = on ? (int)(t / 110 % 10) - 9 : -4;
		fill(cx - 4, cy + fy, 9, 3, c); fill(cx - 1, cy + fy - 3, 3, 3, c);
	} else if (g == G_3D) {                                             /* spinning crosshair with a bug inside */
		circle(cx, cy, 9, c, 255);
		int rot = on ? (int)(t / 10 % 360) : 45;
		for (int k = 0; k < 4; k++) { int a = rot + k * 90; line(cx + icos(a) * 6 / 1024, cy + isin(a) * 6 / 1024, cx + icos(a) * 11 / 1024, cy + isin(a) * 11 / 1024, c); }
		ellipse_fill(cx, cy + 1, 4, 3, on ? HEXC(0xff4d6d) : c2);
		px(cx - 2, cy - 3, c2); px(cx + 2, cy - 3, c2); px(cx - 1, cy, C_INK); px(cx + 1, cy, C_INK);
	} else if (g == G_FLY) {                                          /* ball with a propeller between two towers */
		fill(cx + 4, cy - 10, 5, 7, c2); fill(cx + 4, cy + 4, 5, 7, c2);
		int y = cy + wave(t, 700, 3), w = on ? iabs(icos((int)(t / 2 % 360))) * 4 / 1024 : 3;
		circle_fill(cx - 4, y, 3, c); px(cx - 3, y - 1, C_INK);
		vline(cx - 4, y - 5, 2, c2); hline(cx - 4 - w, y - 6, 2 * w + 1, c);
	} else if (g == G_BOUNCE) {                                         /* bricks, ball and paddle */
		for (int k = 0; k < 3; k++) fill(cx - 9 + k * 7, cy - 7, 6, 3, k == 1 ? C_PINK : c2);
		int ph = on ? (int)(t / 6 % 360) : 90;
		circle_fill(cx + icos(ph) * 6 / 1024, cy + 1 + iabs(isin(ph)) * 5 / 1024 - 2, 1, c);
		fill(cx - 5, cy + 7, 11, 2, c);
	} else {
		rect(cx - 9, cy - 9, 19, 19, c2);
		vline(cx - 3, cy - 9, 12, c2); vline(cx + 3, cy - 3, 12, c2); hline(cx - 9, cy + 3, 6, c2); hline(cx + 3, cy - 3, 6, c2);
		static const int8_t path[8] G_DATA = {-6, -6, -6, 6, 0, 6, 6, -6};
		int i = on ? (int)(t / 400 % 4) : 0;
		fill(cx + path[i * 2] - 1, cy + path[i * 2 + 1] - 1, 3, 3, C_PINK);
	}
}

static void G_CODE hub_draw(uint32_t now) {
	clear(C_BG);
	for (int y = 16; y < 128; y += 8) for (int x = 4; x < UI_W; x += 8) px(x, y, C_GRID);
	int top = gm.sel < HUB_ROWS ? 0 : gm.sel - HUB_ROWS + 1;             /* 6 games, 4 fit: it scrolls */
	for (int i = top; i < top + HUB_ROWS; i++) {
		int y = 16 + (i - top) * 23, on = i == gm.sel, b = i < NGAMES ? cfg.best[i] : i >= G_FLY ? arc_best[i - G_FLY] : 0;
		if (on) { rrect_fill(4, y, 120, 21, 5, C_PANEL2); rrect(4, y, 120, 21, 5, C_ACCENT); }
		else rrect(4, y, 120, 21, 5, C_LINE);
		game_icon(i, 19, y + 10, on, now);
		text(36, y + 3, g_name[i], 1, on ? C_TEXT : C_MUTED);
		text(36, y + 12, g_desc[i], 1, C_DIM);
		if (b) {
			char t[12];
			if (i == G_MAZE) gcat(gcatn(t, (unsigned)b), GS("/5")); else gcatn(t, (unsigned)b);
			text(119 - text_w(t, 1), y + 3, t, 1, on ? C_ACCENT2 : C_DIM);
		}
	}
	vline(126, 16, HUB_ROWS * 23 - 2, C_LINE);                         /* scroll bar */
	vline(126, 16 + top * (HUB_ROWS * 23 - 2) / NHUB, HUB_ROWS * (HUB_ROWS * 23 - 2) / NHUB, C_ACCENT2);
	text(UI_W - 4 - text_w(tr(GS("tus récords")), 1), 109, tr(GS("tus récords")), 1, C_DIM);
	draw_status_path(now, GS("~/juegos"));                            /* status bar with the games path */
}

static void G_CODE intro_draw(uint32_t now) {
	int g = gm.game, lv = gm.lvsel[g];
	clear(C_BG);
	for (int y = 16; y < 160; y += 8) for (int x = 4; x < UI_W; x += 8) px(x, y, C_GRID);
	text_center(64, 17, g_name[g], 2, C_ACCENT);
	for (int i = 0; i < 4; i++) {                                     /* controls */
		int y = 38 + i * 12;
		const char *k = g_keys[g][i][0], *a = g_keys[g][i][1];
		if (*k) {
			int w = text_w(k, 1) + 6;
			rrect_fill(8, y, w, 11, 3, C_PANEL2); rrect(8, y, w, 11, 3, C_LINE2);
			text(11, y + 2, k, 1, C_ACCENT2); text(58, y + 2, a, 1, C_TEXT);
		} else text(8, y + 2, a, 1, C_DIM);
	}
	text(8, 90, GS("nivel"), 1, C_MUTED);                             /* level 1–5 */
	for (int i = 0; i < G_LEVELS; i++) {
		int x = 46 + i * 15, on = i == lv;
		char d[2] = {(char)('1' + i), 0};
		if (on) rrect_fill(x, 88, 12, 12, 3, C_ACCENT); else rrect(x, 88, 12, 12, 3, C_LINE2);
		text(x + 4, 90, d, 1, on ? C_BG : C_DIM);
	}
	text_center(64, 104, g_lvname[g][lv], 1, C_ACCENT2);
	char t[28]; int b = cfg.best[g];
	if (!b) gcat(t, GS("aún sin récord"));
	else if (g == G_MAZE) gcat(gcatn(gcat(t, GS("récord: nivel ")), (unsigned)b), GS("/5"));
	else gcatn(gcat(t, GS("récord ")), (unsigned)b);
	text_center(64, 116, t, 1, C_DIM);
	if ((now - gm.t0) / 500 % 2 == 0) text_center(64, 140, GS("CENTRO = ¡va!"), 1, C_PINK);
	gm_bar(GS("~/juegos"), g_name[g], now);
}

/* ============================== ENTRADAS (ui.h) ============================== */
static void G_ENTRY games_enter(uint32_t now) {
	gm.rng ^= now * 2654435761u;
	gm.mode = GM_HUB; gm.t0 = now;
	gm.sel = games_ret_sel >= 0 ? games_ret_sel : 0; games_ret_sel = -1;   /* 1st row (or toom, when coming back from it): the app
	                                                                           reloads every time it opens */
	gsay(g_say[gm.sel], now + 250);
}
/* 1 = back to the app menu */
static int G_ENTRY games_input(int k, uint32_t now) {
	switch (gm.mode) {
	case GM_HUB:
		if (k == UI_K_UP) return 1;
		if (k == UI_K_LEFT || k == UI_K_RIGHT) { gm.sel = (gm.sel + (k == UI_K_LEFT ? NHUB - 1 : 1)) % NHUB; gsay(g_say[gm.sel], now); }
		else if (k == UI_K_OK && gm.sel == G_3D) { app_next = APP_ID_3D; games_ret_sel = G_3D; return 1; }   /* its own app */
		else if (k == UI_K_OK && gm.sel > G_3D) { app_next = APP_ID_ARCADE; games_ret_sel = gm.sel; return 1; }   /* fly, bounce */
		else if (k == UI_K_OK) { gm.game = gm.sel; gm.mode = GM_INTRO; gm.t0 = now; gm.msg[0] = 0; }
		break;
	case GM_INTRO:
		if (k == UI_K_UP) { gm.mode = GM_HUB; gm.t0 = now; gsay(g_say[gm.sel], now); }
		else if (k == UI_K_LEFT && gm.lvsel[gm.game] > 0) { gm.lvsel[gm.game]--; gsay(GS("."), now); }
		else if (k == UI_K_RIGHT && gm.lvsel[gm.game] < G_LEVELS - 1) { gm.lvsel[gm.game]++; gsay(GS("."), now); }
		else if (k == UI_K_OK) g_start(now);
		break;
	case GM_PLAY:
		if (gm.game == G_SNAKE) {
			if (k == UI_K_LEFT) sn_turn(3); else if (k == UI_K_RIGHT) sn_turn(1);
			else if (k == UI_K_OK || k == UI_K_UP) g_pause(now);
		} else if (gm.game == G_STACK) {
			if (k == UI_K_LEFT) st_move(-1, now); else if (k == UI_K_RIGHT) st_move(1, now);
			else if (k == UI_K_OK) st_rotate(now); else if (k == UI_K_UP) g_pause(now);
		} else if (k == UI_K_OK) { gm.mode = GM_HUB; gm.t0 = now; gsay(GS("¡otro día! ♥"), now); }   /* maze: CENTRE exits */
		break;                                                        /* (a VOL click is ignored: it is used held) */
	case GM_PAUSE: if (k == UI_K_OK) g_resume(now); else if (k == UI_K_UP) g_intro(now); break;
	case GM_OVER:                                                      /* maze: the same level again */
		if (k == UI_K_OK) { if (gm.game == G_MAZE) { gm.mode = GM_PLAY; gm.t0 = now; gm.msg[0] = 0; mz_load(now); } else g_start(now); }
		else if (k == UI_K_UP) g_intro(now);
		break;
	case GM_CLEAR: if (k == UI_K_OK) g_next(now); else if (k == UI_K_UP) g_intro(now); break;
	case GM_WIN: if (k == UI_K_OK || k == UI_K_UP) g_intro(now); break;
	}
	return 0;
}
static void G_ENTRY games_tick(uint32_t now) {
	if ((int32_t)(now - gm.next_blink) >= 0) { gm.blink_t0 = now; gm.next_blink = now + 2200 + grnd() % 2500; }
	if (gm.mode == GM_HUB) { hub_draw(now); return; }
	if (gm.mode == GM_INTRO) { intro_draw(now); return; }
	if (gm.mode == GM_CLEAR && now - gm.t0 > 2800) g_next(now);
	if (gm.game == G_SNAKE) { if (gm.mode == GM_PLAY) sn_tick(now); sn_draw(now); }
	else if (gm.game == G_STACK) { st_tick(now); st_draw(now); }
	else { if (gm.mode == GM_PLAY) mz_tick(now); mz_draw(now); }
	g_overlay(now);
}
static int G_ENTRY games_playing(void) { return gm.mode == GM_PLAY; }

/* entry table (at the start of the loaded chunk: core/overlay.h) */
static const app_api_t OSEC(".ova_games.head") __attribute__((used)) games_api = {APP_MAGIC + APP_ID_GAMES, games_enter, games_input, games_tick, games_playing};

#endif
