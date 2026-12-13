/* ARCADE: two more ORIGINAL games inside "games" (rows 5 and 6), in their own loadable chunk (.ova_arcade) because
 * the other games already fill most of the LVGL buffer (like toom):
 *  - FLY: a ball with a propeller cap flaps between server towers; the ♥ in the gap is worth 3 points.
 *    A "tap to flap" mechanic with an original design (name, character and art are our own).
 *    CENTRE / VOL / ⏮ / ⏭ = flap · MENU = pause.
 *  - BOUNCE: brick breaker: paddle at the bottom, a ball and a ceiling of bricks; bugs (with little eyes) take 2 hits
 *    and sometimes drop a ♥ (= one life). 5 walls. ⏮/⏭ move the paddle (hold) · CENTRE launch · MENU or CENTRE pause.
 *  When paused / after losing: CENTRE = continue / again, MENU = back to games.
 * Which one opens is given by games_ret_sel (the "games" row that launched it, core/overlay.h); leaving returns to games.
 * Best scores in arc_best (RAM: lost at power-off; cfg_t has no room left). No float: positions in 1/4096 px. */
#ifndef MAV_ARCADE_H
#define MAV_ARCADE_H
#include "../pets/home.h"
#include "games.h"
#include "../core/overlay.h"

#define AR_CODE  OSEC(".ova_arcade.text")
#define AR_ENTRY OSEC(".ova_arcade.text") __attribute__((noinline))
#define AR_DATA  OSEC(".ova_arcade.rodata")
#define AR_BSS   OSEC(".ova_arcade.data")
#define ARS(s) OSTR(".ova_arcade.rodata", s)

#define AR_PX 4096                                    /* one pixel */
#define A_TOP 12                                   /* below the status bar */
enum { AM_INTRO, AM_PLAY, AM_PAUSE, AM_OVER, AM_CLEAR, AM_WIN };
enum { AG_FLY, AG_BOUNCE };

/* fly */
#define V_X 36                                     /* the player's x */
#define V_R 6                                      /* its collision radius */
#define V_FLOOR 150                                /* ground */
#define V_NT 3                                     /* towers at once */
#define V_TW 16                                    /* tower width */
#define V_SPACE 72                                 /* distance between towers */
#define V_G 4                                      /* gravedad: px/ms² × 4096 (≈ 0,001) */
#define V_FLAP (-880)                              /* flap impulse: px/ms × 4096 */
#define V_VMAX 1500
/* bounce */
#define R_COLS 8
#define R_ROWS 6
#define R_BW 15                                    /* brick 14 + 1 px gap */
#define R_BH 6
#define R_X0 4
#define R_Y0 26
#define R_CEIL 23                                  /* ceiling (below the score) */
#define R_PY 146                                   /* the paddle's y */
#define R_PW 24                                    /* paddle width */
#define R_LV 5
#define R_LIVES 3

static struct {
	int game, mode, score, newbest, level, lives;
	uint32_t t0, last, rng, msg_t0, happy_t, hurt_t, flap_t;
	const char *msg;
	/* fly */
	int32_t py, vy, wx;                            /* player (y) and world scroll (×4096) */
	int tx[V_NT], tgap[V_NT], tgh[V_NT], tpass[V_NT], theart[V_NT];
	/* bounce */
	int32_t bx, by, bvx, bvy, padx, hx, hy;        /* ball, paddle and the falling ♥ (×4096) */
	int stuck, left, heart_on, speed;
	uint8_t br[R_ROWS][R_COLS];                    /* 0 empty · 1 brick · 2 bug · 3 bug already hit */
} ar AR_BSS;

static uint32_t AR_CODE a_rand(void) { ar.rng = ar.rng * 1664525u + 1013904223u; return ar.rng >> 8; }
static void AR_CODE a_say(const char *m, uint32_t now) { ar.msg = m; ar.msg_t0 = now; }
static void AR_CODE a_record(void) {
	if (ar.score > arc_best[ar.game]) { arc_best[ar.game] = (uint16_t)imin(ar.score, 65535); ar.newbest = 1; }
}
static void AR_CODE a_box(const char *t1, uint16_t c1, const char *t2, const char *t3, const char *t4) {
	rrect_fill(10, 40, 108, 66, 6, C_PANEL); rrect(10, 40, 108, 66, 6, c1);
	int big = text_w(t1, 2) <= 104;                                     /* (a long translation: smaller) */
	text_center(64, big ? 46 : 50, t1, big ? 2 : 1, c1);
	if (t2) text_center(64, 66, t2, 1, C_TEXT);
	if (t3) text_center(64, 78, t3, 1, C_MUTED);
	if (t4) text_center(64, 90, t4, 1, C_MUTED);
}
static void AR_CODE a_score_line(char *t, const char *pre, int v) {   /* "score 12" (translated) */
	const char *a = tr(pre); int n = 0; while (*a) t[n++] = *a++;
	fmt_u(t + n, (unsigned)v, 1);
}
/* ================================= FLY ================================= */
static void AR_CODE v_tower(int i, int x) {                  /* new tower at x (world): the gap gets tighter as you climb */
	int gh = imax(38, 54 - ar.score / 2);
	ar.tx[i] = x; ar.tgh[i] = gh;
	ar.tgap[i] = A_TOP + 10 + gh / 2 + (int)(a_rand() % (unsigned)(V_FLOOR - A_TOP - 20 - gh));
	ar.tpass[i] = 0; ar.theart[i] = a_rand() % 3 == 0;
}
static void AR_CODE v_start(uint32_t now) {
	ar.mode = AM_INTRO; ar.score = 0; ar.newbest = 0; ar.t0 = ar.last = now;
	ar.py = 80 * AR_PX; ar.vy = 0; ar.wx = 0;
	for (int i = 0; i < V_NT; i++) v_tower(i, 150 + i * V_SPACE);
}
static void AR_CODE v_flap(uint32_t now) { ar.vy = V_FLAP; ar.flap_t = now; }
static int AR_CODE v_hit_rect(int cx, int cy, int x0, int y0, int x1, int y1) {   /* the player's circle against a rectangle */
	int nx = imax(x0, imin(cx, x1)), ny = imax(y0, imin(cy, y1)), dx = cx - nx, dy = cy - ny;
	return dx * dx + dy * dy < V_R * V_R;
}
static void AR_CODE v_crash(uint32_t now) {
	ar.mode = AM_OVER; ar.t0 = now; ar.hurt_t = now; a_record();
	a_say(ar.newbest ? ARS("¡récord nuevo! ♥") : ARS("¡plaf! otra vez"), now);
}
static void AR_CODE v_update(uint32_t now) {
	uint32_t dt = now - ar.last; ar.last = now;
	if (dt > 60) dt = 60;
	int spd = imin(300, 190 + ar.score * 4);                           /* px/ms × 4096: 0,046 → 0,073 */
	for (uint32_t s = 0; s < dt; s += 4) {                            /* fixed 4 ms steps: frame-rate independent */
		int st = (int)imin(4, (int)(dt - s));
		ar.vy = imin(V_VMAX, ar.vy + V_G * st);
		ar.py += ar.vy * st;
		ar.wx += spd * st;
	}
	int cam = ar.wx / AR_PX, y = ar.py / AR_PX;
	if (y - V_R < A_TOP) { ar.py = (A_TOP + V_R) * AR_PX; if (ar.vy < 0) ar.vy = 0; y = A_TOP + V_R; }
	if (y + V_R >= V_FLOOR) { ar.py = (V_FLOOR - V_R) * AR_PX; v_crash(now); return; }
	int far = 0;
	for (int i = 0; i < V_NT; i++) far = imax(far, ar.tx[i]);
	for (int i = 0; i < V_NT; i++) {
		int x = ar.tx[i] - cam, g0 = ar.tgap[i] - ar.tgh[i] / 2, g1 = ar.tgap[i] + ar.tgh[i] / 2;
		if (x + V_TW < -4) { v_tower(i, far + V_SPACE); far = ar.tx[i]; continue; }
		if (v_hit_rect(V_X, y, x, A_TOP, x + V_TW - 1, g0 - 1) || v_hit_rect(V_X, y, x, g1, x + V_TW - 1, V_FLOOR)) { v_crash(now); return; }
		if (ar.theart[i]) {                                           /* ♥ in the gap */
			int hx = x + V_TW / 2, dx = hx - V_X, dy = ar.tgap[i] - y;
			if (dx * dx + dy * dy < 81) { ar.theart[i] = 0; ar.score += 3; ar.happy_t = now; a_say(ARS("+3 ♥"), now); }
		}
		if (!ar.tpass[i] && x + V_TW < V_X - V_R) {
			ar.tpass[i] = 1; ar.score++;
			if (ar.score % 10 == 0) { ar.happy_t = now; a_say(ar.score >= 30 ? ARS("¡imparable! ♥") : ARS("¡vamos bien! ♥"), now); }
		}
	}
}
static void AR_CODE v_draw(uint32_t now) {
	int cam = ar.wx / AR_PX;
	clear(C_BG);
	for (int i = 0; i < 18; i++) {                                     /* stars (far away: they barely move) */
		int x = ((i * 37 - cam / 6) % UI_W + UI_W) % UI_W, y = A_TOP + 4 + (i * 53) % 78;
		px(x, y, (i + (int)(now / 700)) % 5 ? C_LINE2 : C_MUTED);
	}
	for (int j = 0; j < 12; j++) {                                     /* distant city (half speed) */
		int col = cam / 2 / 12 + j, x = col * 12 - cam / 2, h = 12 + (int)((uint32_t)col * 2654435761u >> 27);
		fill(x, V_FLOOR - h, 11, h, C_GRID);
		if (col % 3 == 0) { vline(x + 5, V_FLOOR - h - 4, 4, C_GRID); px(x + 5, V_FLOOR - h - 5, (now / 500 + (uint32_t)col) % 2 ? C_DANGER : C_LINE); }
		for (int k = 4; k < h - 2; k += 5) px(x + 3 + (k * 7 + col) % 5, V_FLOOR - h + k, (k + col) % 3 ? C_LINE : C_PANEL2);
	}
	for (int i = 0; i < V_NT; i++) {                                   /* server towers */
		int x = ar.tx[i] - cam, g0 = ar.tgap[i] - ar.tgh[i] / 2, g1 = ar.tgap[i] + ar.tgh[i] / 2;
		if (x > UI_W || x + V_TW < 0) continue;
		for (int part = 0; part < 2; part++) {
			int y0 = part ? g1 : A_TOP, y1 = part ? V_FLOOR : g0;
			fill(x, y0, V_TW, y1 - y0, C_PANEL2); vline(x, y0, y1 - y0, C_LINE2); vline(x + V_TW - 1, y0, y1 - y0, C_LINE);
			for (int y = part ? y0 + 7 : y1 - 10; part ? y < y1 - 2 : y > y0; y += part ? 6 : -6) {   /* bays with their LED */
				hline(x + 2, y, V_TW - 4, C_LINE);
				uint32_t h = (uint32_t)(ar.tx[i] * 31 + y * 7) + now / (260 + (uint32_t)((y * 13) & 255));
				px(x + V_TW - 4, y + 2, h % 4 == 0 ? C_LINE2 : h % 4 == 1 ? K_DIFF_A : C_ACCENT2);
			}
			int ly = part ? g1 : g0 - 4;                               /* the tower's edge, in the interface colour */
			fill(x - 2, ly, V_TW + 4, 4, C_LINE2); hline(x - 2, part ? ly : ly + 3, V_TW + 4, C_ACCENT);
		}
		if (ar.theart[i]) heart_px(x + V_TW / 2 - 2, ar.tgap[i] - 2 + wave(now + (uint32_t)i * 300, 900, 2), C_PINK, 255);
	}
	fill(0, V_FLOOR, UI_W, UI_H - V_FLOOR, C_PANEL); hline(0, V_FLOOR, UI_W, C_LINE2);   /* scrolling ground */
	for (int x = -(cam % 12); x < UI_W; x += 12) hline(x, V_FLOOR + 3, 6, C_LINE);
	int y = ar.py / AR_PX;
	if (ar.mode == AM_INTRO) y = 80 + wave(now, 1100, 5);
	uint16_t bc = K_ACCENT;                                            /* the player: a ball with a propeller */
	circle_fill(V_X, y, V_R, ar.mode == AM_OVER ? C_DANGER : bc);
	circle_fill(V_X - 2, y - 2, 1, mix(bc, C_WHITE, 170));
	int fast = ar.mode == AM_PLAY && now - ar.flap_t < 300, w = iabs(icos((int)(now / (fast ? 1 : 3) % 360))) * 6 / 1024;   /* propeller */
	if (ar.mode == AM_OVER) w = 4;
	vline(V_X, y - 10, 3, C_MUTED); hline(V_X - w, y - 11, 2 * w + 1, C_ACCENT); px(V_X, y - 11, C_PINK);
	char t[24];
	if (ar.mode != AM_INTRO) { fmt_u(t, (unsigned)ar.score, 1); text_center(65, A_TOP + 3, t, 2, C_BG); text_center(64, A_TOP + 2, t, 2, C_TEXT); }
	if (ar.msg && now - ar.msg_t0 < 1500) text_center(64, V_FLOOR + 2, ar.msg, 1, C_ACCENT);
	switch (ar.mode) {
	case AM_INTRO:
		rrect_fill(14, 26, 100, 42, 6, C_PANEL); rrect(14, 26, 100, 42, 6, C_ACCENT);
		text_center(64, 30, ARS("vuela"), 2, C_ACCENT);
		text_center(64, 48, ARS("CENTRO = aletear"), 1, C_TEXT);
		if (arc_best[AG_FLY]) { a_score_line(t, ARS("récord "), arc_best[AG_FLY]); text_center(64, 58, t, 1, C_DIM); }
		else text_center(64, 58, ARS("MENU = pausa"), 1, C_DIM);
		if ((now / 500) % 2) text_center(64, 124, ARS("¡toca para volar!"), 1, C_PINK);
		break;
	case AM_PAUSE: a_box(ARS("pausa"), C_ACCENT, 0, ARS("CENTRO = seguir"), ARS("MENU = a juegos")); break;
	case AM_OVER:
		a_score_line(t, ARS("puntos "), ar.score);
		a_box(ar.newbest ? ARS("¡récord!") : ARS("¡plaf!"), ar.newbest ? K_GOLD : C_DANGER, t, ARS("CENTRO = otra vez"), ARS("MENU = a juegos"));
		break;
	}
	draw_status_path(now, ARS("~/vuela"));
}

/* ================================ BOUNCE ================================ */
/* walls: . empty · o brick · B bug (2 hits) */
static const char r_maps[R_LV][R_ROWS][R_COLS + 1] AR_DATA = {
	{"oooooooo", "oooooooo", "oooBBooo", "oooooooo", "........", "........"},
	{"B.oooo.B", "oooooooo", ".oooooo.", "..oBBo..", "...oo...", "........"},
	{".oo..oo.", "oooooooo", "ooBooBoo", ".oooooo.", "..oooo..", "...oo..."},
	{"oBoBoBoB", "o.o.o.o.", ".o.o.o.o", "oBoBoBoB", "oooooooo", "........"},
	{"BBBBBBBB", "oooooooo", "oBBooBBo", "oooooooo", "o.o..o.o", "oooooooo"},
};
static const uint16_t r_rowc[R_ROWS] AR_DATA = {HEXC(0xff4d4d), HEXC(0xffd166), HEXC(0x55c27a), HEXC(0x38c2ff), HEXC(0x2f8cff), HEXC(0xff8fb1)};

#define R_WAIT (R_PY - 15)                         /* the ball waits just above the paddle */
static void AR_CODE r_serve(void) { ar.stuck = 1; ar.bx = ar.padx; ar.by = R_WAIT * AR_PX; ar.bvx = ar.bvy = 0; }
static void AR_CODE r_load(uint32_t now) {
	ar.left = 0;
	for (int r = 0; r < R_ROWS; r++) for (int c = 0; c < R_COLS; c++) {
		char ch = r_maps[ar.level][r][c];
		ar.br[r][c] = ch == 'o' ? 1 : ch == 'B' ? 2 : 0;
		if (ar.br[r][c]) ar.left++;
	}
	ar.padx = 64 * AR_PX; ar.heart_on = 0; ar.speed = 340 + ar.level * 20;   /* px/ms × 4096: 0,083 → 0,10 */
	r_serve(); ar.mode = AM_PLAY; ar.t0 = ar.last = now;
}
static void AR_CODE r_start(uint32_t now) {
	ar.score = 0; ar.newbest = 0; ar.level = 0; ar.lives = R_LIVES;
	r_load(now); ar.mode = AM_INTRO;
}
static void AR_CODE r_launch(void) {
	if (!ar.stuck) return;
	int a = (a_rand() & 1) ? 300 : 240;                               /* 60° upwards, to one side or the other */
	ar.stuck = 0; ar.bvx = ar.speed * icos(a) / 1024; ar.bvy = ar.speed * isin(a) / 1024;
}
static int AR_CODE r_cell(int x, int y, int *rr, int *cc) {           /* is there a brick at that pixel? */
	if (x < R_X0 || y < R_Y0) return 0;
	int c = (x - R_X0) / R_BW, r = (y - R_Y0) / R_BH;
	if (c >= R_COLS || r >= R_ROWS || !ar.br[r][c]) return 0;
	*rr = r; *cc = c; return 1;
}
static void AR_CODE r_break(int r, int c, uint32_t now) {
	if (ar.br[r][c] == 2) { ar.br[r][c] = 3; ar.score += 5; ar.hurt_t = 0; return; }   /* bug: one hit left */
	int bug = ar.br[r][c] == 3;
	ar.br[r][c] = 0; ar.left--; ar.score += bug ? 25 : 10;
	ar.speed = imin(560, ar.speed + 3);
	if (bug) {
		ar.happy_t = now; a_say(ARS("¡bug aplastado!"), now);
		if (!ar.heart_on && a_rand() % 2 == 0) { ar.heart_on = 1; ar.hx = (R_X0 + c * R_BW + 5) * AR_PX; ar.hy = (R_Y0 + r * R_BH) * AR_PX; }
	}
}
static void AR_CODE r_update(uint32_t now) {
	uint32_t dt = now - ar.last; ar.last = now;
	if (dt > 60) dt = 60;
	int h = ui_held, mv = 0;
	if (h == UI_K_LEFT) mv = -1; else if (h == UI_K_RIGHT) mv = 1;
	int half = R_PW / 2 * AR_PX;
	ar.padx = imax(half + 2 * AR_PX, imin((UI_W - 2) * AR_PX - half, ar.padx + mv * 520 * (int)dt));   /* 0,127 px/ms */
	if (ar.heart_on) {                                                  /* the ♥ falls: catch it for one life */
		ar.hy += 170 * (int)dt;
		int hx = ar.hx / AR_PX, hy = ar.hy / AR_PX, p = ar.padx / AR_PX;
		if (hy >= R_PY - 4 && hy <= R_PY + 2 && iabs(hx + 2 - p) < R_PW / 2 + 3) {
			ar.heart_on = 0; ar.lives = imin(5, ar.lives + 1); ar.happy_t = now; a_say(ARS("¡una vida más! ♥"), now);
		} else if (hy > UI_H) ar.heart_on = 0;
	}
	if (ar.stuck) { ar.bx = ar.padx; ar.by = R_WAIT * AR_PX; return; }
	for (uint32_t s = 0; s < dt; s += 4) {                             /* 4 ms steps (≤ 2 px): it never tunnels through bricks */
		int st = (int)imin(4, (int)(dt - s)), r, c;
		int32_t nx = ar.bx + ar.bvx * st, ny = ar.by + ar.bvy * st;
		int ex = nx / AR_PX + (ar.bvx > 0 ? 2 : -2), y = ar.by / AR_PX;
		if (nx / AR_PX < 2 || nx / AR_PX > UI_W - 3) { ar.bvx = -ar.bvx; nx = ar.bx; }
		else if (r_cell(ex, y, &r, &c)) { r_break(r, c, now); ar.bvx = -ar.bvx; nx = ar.bx; }
		ar.bx = nx;
		int x = ar.bx / AR_PX, ey = ny / AR_PX + (ar.bvy > 0 ? 2 : -2);
		if (ny / AR_PX < R_CEIL + 3) { ar.bvy = -ar.bvy; ny = ar.by; }
		else if (r_cell(x, ey, &r, &c)) { r_break(r, c, now); ar.bvy = -ar.bvy; ny = ar.by; }
		else if (ar.bvy > 0 && ey >= R_PY && ey <= R_PY + 3 && iabs(x - ar.padx / AR_PX) <= R_PW / 2 + 1) {   /* paddle: the angle
		                                                                                                    depends on where it hits */
			int off = (x - ar.padx / AR_PX) * 60 / (R_PW / 2 + 1);
			if (iabs(off) < 12) off = off < 0 ? -12 : off > 0 ? 12 : ar.bvx < 0 ? -12 : 12;   /* never fully vertical */
			int a = 270 + imax(-60, imin(60, off));
			ar.bvx = ar.speed * icos(a) / 1024; ar.bvy = ar.speed * isin(a) / 1024; ny = ar.by;
			if (ar.bvy > -40) ar.bvy = -40;
		}
		ar.by = ny;
		if (ar.left == 0) { ar.mode = ar.level + 1 >= R_LV ? AM_WIN : AM_CLEAR; ar.t0 = now; ar.happy_t = now; if (ar.mode == AM_WIN) a_record(); return; }
		if (ar.by / AR_PX > UI_H + 3) {                                   /* it fell */
			ar.hurt_t = now;
			if (--ar.lives <= 0) { ar.lives = 0; ar.mode = AM_OVER; ar.t0 = now; a_record(); return; }
			a_say(ARS("¡uy! otra bola"), now); r_serve(); return;
		}
	}
}
static void AR_CODE r_draw(uint32_t now) {
	clear(C_BG);
	for (int y = A_TOP + 6; y < UI_H; y += 8) for (int x = 4; x < UI_W; x += 8) px(x, y, C_GRID);
	vline(0, A_TOP, UI_H - A_TOP, C_LINE2); vline(UI_W - 1, A_TOP, UI_H - A_TOP, C_LINE2); hline(0, R_CEIL, UI_W, C_LINE2);
	for (int r = 0; r < R_ROWS; r++) for (int c = 0; c < R_COLS; c++) {  /* bricks */
		int v = ar.br[r][c], x = R_X0 + c * R_BW, y = R_Y0 + r * R_BH;
		if (!v) continue;
		if (v == 1) {
			uint16_t k = r_rowc[r];
			fill(x, y, R_BW - 1, R_BH - 1, mix(k, C_BG, 90)); hline(x, y, R_BW - 1, k); px(x + R_BW - 3, y + 2, mix(k, C_BG, 160));
		} else {                                                       /* bug: dark, with little eyes (red once you've hit it) */
			fill(x, y, R_BW - 1, R_BH - 1, HEXC(0x2b2f38)); rect(x, y, R_BW - 1, R_BH - 1, v == 3 ? K_RED : C_LINE2);
			uint16_t e = v == 3 ? K_RED : C_TEXT;
			int blink = (now + (uint32_t)(r * 7 + c) * 300) % 2600 < 120;
			if (!blink) { px(x + 5, y + 2, e); px(x + 8, y + 2, e); }
			if (v == 3) { px(x + 2, y + 4, C_DIM); px(x + 11, y + 1, C_DIM); }   /* cracks */
		}
	}
	if (ar.heart_on) heart_px(ar.hx / AR_PX, ar.hy / AR_PX, C_PINK, 255);
	int p = ar.padx / AR_PX;                                               /* the paddle */
	rrect_fill(p - R_PW / 2, R_PY, R_PW, 4, 2, C_ACCENT2); hline(p - R_PW / 2 + 2, R_PY, R_PW - 4, C_ACCENT);
	circle_fill(ar.bx / AR_PX, ar.by / AR_PX, 2, C_WHITE); px(ar.bx / AR_PX - 1, ar.by / AR_PX - 1, C_ACCENT);
	char t[24];                                                         /* scoreboard: lives · score · wall */
	for (int i = 0; i < ar.lives; i++) heart_px(4 + i * 7, A_TOP + 3, C_PINK, 255);
	fmt_u(t, (unsigned)ar.score, 1); text_center(64, A_TOP + 2, t, 1, C_TEXT);
	{ int n = 0; const char *a = tr(ARS("muro ")); while (*a) t[n++] = *a++; t[n++] = (char)('1' + ar.level); t[n++] = '/'; t[n++] = '0' + R_LV; t[n] = 0;
	  text(UI_W - 3 - text_w(t, 1), A_TOP + 2, t, 1, C_MUTED); }
	if (ar.msg && now - ar.msg_t0 < 1500 && ar.mode == AM_PLAY) text_center(64, 100, ar.msg, 1, C_ACCENT);
	else if (ar.stuck && ar.mode == AM_PLAY && (now / 500) % 2) text_center(64, 100, ARS("CENTRO = lanzar"), 1, C_PINK);
	switch (ar.mode) {
	case AM_INTRO:
		rrect_fill(14, 64, 100, 52, 6, C_PANEL); rrect(14, 64, 100, 52, 6, C_ACCENT);
		text_center(64, 68, ARS("rebote"), 2, C_ACCENT);
		text(20, 86, ARS("< >"), 1, C_ACCENT); text(50, 86, ARS("mover"), 1, C_MUTED);
		text(20, 96, ARS("CENTRO"), 1, C_ACCENT); text(62, 96, ARS("lanzar"), 1, C_MUTED);
		if (arc_best[AG_BOUNCE]) { a_score_line(t, ARS("récord "), arc_best[AG_BOUNCE]); text_center(64, 106, t, 1, C_DIM); }
		else text_center(64, 106, ARS("MENU = pausa"), 1, C_DIM);
		break;
	case AM_PAUSE: a_box(ARS("pausa"), C_ACCENT, 0, ARS("CENTRO = seguir"), ARS("MENU = a juegos")); break;
	case AM_OVER:
		a_score_line(t, ARS("puntos "), ar.score);
		a_box(ar.newbest ? ARS("¡récord!") : ARS("¡ay!"), ar.newbest ? K_GOLD : C_DANGER, t, ARS("CENTRO = otra vez"), ARS("MENU = a juegos"));
		break;
	case AM_CLEAR: a_score_line(t, ARS("puntos "), ar.score); a_box(ARS("¡roto!"), K_DIFF_A, t, ARS("CENTRO = seguir"), 0); break;
	case AM_WIN: a_score_line(t, ARS("puntos "), ar.score); a_box(ARS("¡ganaste!"), K_GOLD, ARS("5 muros rotos ♥"), t, ARS("CENTRO = otra vez")); break;
	}
	draw_status_path(now, ARS("~/rebote"));
}

/* ============================== ENTRADAS (ui/ovl.h) ============================== */
static void AR_ENTRY ar_enter(uint32_t now) {
	ar.rng = now * 2654435761u + 7;                                    /* only the clock: on the player the chunk reloads (zeroed) */
	ar.game = games_ret_sel == G_BOUNCE ? AG_BOUNCE : AG_FLY;
	ar.msg = 0; ar.happy_t = ar.hurt_t = 0;
	if (ar.game == AG_FLY) v_start(now); else r_start(now);
}
/* 1 = back to games */
static int AR_ENTRY ar_input(int k, uint32_t now) {
	int flap = k == UI_K_OK || k == UI_K_DOWN || k == UI_K_LEFT || k == UI_K_RIGHT;
	switch (ar.mode) {
	case AM_INTRO:
		if (k == UI_K_UP) return 1;
		if (ar.game == AG_FLY && flap) { ar.mode = AM_PLAY; ar.last = now; v_flap(now); }
		else if (ar.game == AG_BOUNCE && k == UI_K_OK) { ar.mode = AM_PLAY; ar.last = now; r_launch(); }
		break;
	case AM_PLAY:
		if (k == UI_K_UP) { ar.mode = AM_PAUSE; break; }
		if (ar.game == AG_FLY) { if (flap) v_flap(now); }
		else if (k == UI_K_OK) { if (ar.stuck) r_launch(); else ar.mode = AM_PAUSE; }
		break;
	case AM_PAUSE:
		if (k == UI_K_OK) { ar.mode = AM_PLAY; ar.last = now; } else if (k == UI_K_UP) return 1;
		break;
	case AM_OVER:
		if (k == UI_K_UP) return 1;
		if (k == UI_K_OK && now - ar.t0 > 500) {                       /* (half a second: so it does not restart by accident) */
			if (ar.game == AG_FLY) { v_start(now); ar.mode = AM_PLAY; v_flap(now); } else { r_start(now); ar.mode = AM_PLAY; }
		}
		break;
	case AM_CLEAR: if (k == UI_K_OK) { ar.level++; r_load(now); } break;
	case AM_WIN: if (k == UI_K_OK) r_start(now); else if (k == UI_K_UP) return 1; break;
	}
	return 0;
}
static void AR_ENTRY ar_tick(uint32_t now) {
	if (ar.game == AG_FLY) { if (ar.mode == AM_PLAY) v_update(now); else ar.last = now; v_draw(now); }
	else { if (ar.mode == AM_PLAY) r_update(now); else ar.last = now; r_draw(now); }
}
static int AR_ENTRY ar_busy(void) { return 1; }                     /* MENU = pausa: mantenerlo no reinicia */

/* entry table (at the start of the loaded chunk: core/overlay.h) */
static const app_api_t OSEC(".ova_arcade.head") __attribute__((used)) arcade_api = {APP_MAGIC + APP_ID_ARCADE, ar_enter, ar_input, ar_tick, ar_busy};

#endif
