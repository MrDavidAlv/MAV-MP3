/* TOOM: an ORIGINAL first-person raycasting game (no float: 16.16 fixed point and sines ×1024). Roam the lab hunting
 * the bugs that escaped, with your laser "debugger". 3 levels; the portal (ring) takes you to the next one.
 *   ⏮/⏭ turn (hold) · MENU walk forward (hold) · VOL shoot (hold = burst) · CENTRE = pause
 *   (paused and after losing: CENTRE continue / again, MENU exit). Batteries = health, cells = laser ammo.
 * The player's keys work one at a time (resistor ladder): turning and walking alternate.
 * Opened from "games" (4th row) and returns there; it is a separate loadable app (.ova_3d) because the other games
 * already fill most of the LVGL buffer. */
#ifndef MAV_TOOM_H
#define MAV_TOOM_H
#include "../pets/home.h"
#include "music.h"
#include "../core/overlay.h"

#define Q_CODE  OSEC(".ova_3d.text")
#define Q_ENTRY OSEC(".ova_3d.text") __attribute__((noinline))
#define Q_DATA  OSEC(".ova_3d.rodata")
#define Q_BSS   OSEC(".ova_3d.data")
#define QS(s) OSTR(".ova_3d.rodata", s)

#define Q_MAP 16
#define Q_VH 120                                  /* height of the 3D view; the HUD sits below */
#define Q_NO 14                                   /* things: bugs, batteries, cells and the portal */
#define Q_LV 3
#define Q_K 591                                   /* tan(30°) × 1024: 60° field of view */
#define Q_ONE 65536                               /* one cell in 16.16 */
#define Q_R 14418                                 /* player radius (0.22 cells) */

/* levels (checked: closed border and everything reachable): # panel · B brick · S servers · P you · E bug ·
 * H battery · A laser cell · X portal */
static const char q_maps[Q_LV][Q_MAP][Q_MAP + 1] Q_DATA = {
	{"################", "#P....#........#", "#.....#...E....#", "#..##.#..###...#", "#..#......#....#", "#..#..H...#..A.#",
	 "#..####.SSS....#", "#.......S......#", "#..E....S..##..#", "#####.###..#...#", "#.........E#...#", "#..A.......#...#",
	 "#.....BBB......#", "#.....B......X.#", "#..H..B........#", "################"},
	{"################", "#P..#.....S....#", "#...#..E..S..A.#", "#...#.....S....#", "#.###.SSS.S.##.#", "#.....S........#",
	 "#..E..S..BBB...#", "###.###..B..E..#", "#........B.....#", "#.A..#####.###.#", "#....#...#...#.#", "#.E..#.H.#.E.#.#",
	 "#....#...#...#.#", "#.##.##.##.###.#", "#..H.........EX#", "################"},
	{"################", "#P.#.....#.....#", "#..#..E..#..E..#", "#..#.###.#.###.#", "#....#.H...#...#", "####.#.#####.#.#",
	 "#....#..E....#.#", "#.####.###.###.#", "#.#A.....#.....#", "#.#.BBBB.#.SSS.#", "#...B..E.....S.#", "###.B.##.SSS.S.#",
	 "#H..B..#.S.E.S.#", "#.E....#.S.A.S.#", "#......#...E..X#", "################"}};
static const char q_lvname[Q_LV][14] Q_DATA = {"laboratorio", "sala de racks", "el núcleo"};

enum { QK_BUG, QK_BAT, QK_CELL, QK_PORTAL };
/* 16×16 sprites: . empty · k ink · w white · m bug · g green · y gold · a/b interface colour · r red */
static const char q_art[4][16][17] Q_DATA = {
	{"................", "...k........k...", "....k......k....", ".....kmmmmk.....", "....mmmmmmmm....", "...mmwwmmwwmm...",
	 "..mmmwkmmwkmmm..", "..mmmmmmmmmmmm..", ".mmmmmmmmmmmmmm.", ".mmmmmmkkmmmmmm.", ".mmmmmkmmkmmmmm.", "..mmmmmmmmmmmm..",
	 "...mmmmmmmmmm...", "..k.k.k..k.k.k..", ".k..k.k..k.k..k.", "................"},
	{"................", "......kkkk......", "......kyyk......", "....kkkkkkkk....", "....kggggggk....", "....kggwwggk....",
	 "....kgwwwwgk....", "....kggwwggk....", "....kggggggk....", "....kggggggk....", "....kggggggk....", "....kggggggk....",
	 "....kggggggk....", "....kkkkkkkk....", "................", "................"},
	{"................", "................", ".....kkkkkk.....", "....kbbbbbbk....", "....kbbbyabk....", "....kbbyabbk....",
	 "....kbyyyybk....", "....kbbbyabk....", "....kbbyabbk....", "....kbyabbbk....", "....kbbbbbbk....", "....kkkkkkkk....",
	 "................", "................", "................", "................"},
	{"................", ".....aaaaaa.....", "...aab....baa...", "..ab........ba..", ".ab....yy....ba.", ".a....y..y....a.",
	 "ab...y....y...ba", "a...y......y...a", "a...y......y...a", "ab...y....y...ba", ".a....y..y....a.", ".ab....yy....ba.",
	 "..ab........ba..", "...aab....baa...", ".....aaaaaa.....", "................"}};

enum { QM_INTRO, QM_PLAY, QM_PAUSE, QM_DEAD, QM_CLEAR, QM_WIN };
typedef struct { int32_t x, y; int8_t kind, hp, on; uint32_t hit_t; } q_obj_t;
static struct {
	int mode, level, hp, ammo, kills, left, a16, bob, no;     /* a16 = angle in 1/16 of a degree */
	int32_t px, py;                                            /* your position (16.16, in cells) */
	char map[Q_MAP][Q_MAP];
	q_obj_t o[Q_NO];
	int32_t zb[UI_W];                                          /* wall distance for every column */
	uint32_t last, shot_t, hurt_t, bite_t, kill_t, msg_t0, walk;
	const char *msg;
} q Q_BSS;

static int Q_CODE q_wall(int x, int y) {
	if (x < 0 || y < 0 || x >= Q_MAP || y >= Q_MAP) return 1;
	char c = q.map[y][x];
	return c == '#' || c == 'B' || c == 'S';
}
static int Q_CODE q_free(int32_t x, int32_t y, int32_t r) {
	return !q_wall((x - r) >> 16, (y - r) >> 16) && !q_wall((x + r) >> 16, (y - r) >> 16) &&
	       !q_wall((x - r) >> 16, (y + r) >> 16) && !q_wall((x + r) >> 16, (y + r) >> 16);
}
static void Q_CODE q_say(const char *m, uint32_t now) { q.msg = m; q.msg_t0 = now; }
static void Q_CODE q_load(uint32_t now) {
	q.no = 0; q.left = 0;
	for (int y = 0; y < Q_MAP; y++) for (int x = 0; x < Q_MAP; x++) {
		char c = q_maps[q.level][y][x];
		int32_t cx = x * Q_ONE + Q_ONE / 2, cy = y * Q_ONE + Q_ONE / 2;
		int k = c == 'E' ? QK_BUG : c == 'H' ? QK_BAT : c == 'A' ? QK_CELL : c == 'X' ? QK_PORTAL : -1;
		if (c == 'P') { q.px = cx; q.py = cy; }
		if (k >= 0 && q.no < Q_NO) {
			q_obj_t *o = &q.o[q.no++];
			o->x = cx; o->y = cy; o->kind = (int8_t)k; o->hp = (int8_t)(k == QK_BUG ? 2 + (q.level == Q_LV - 1) : 1); o->on = 1; o->hit_t = 0;
			if (k == QK_BUG) q.left++;
		}
		q.map[y][x] = c == '#' || c == 'B' || c == 'S' ? c : '.';
	}
	q.a16 = 0; q.mode = QM_PLAY; q.last = now; q.shot_t = q.hurt_t = q.bite_t = q.kill_t = 0; q.walk = 0; q.bob = 0;
	q_say(q.level ? QS("¡más bugs! ojo") : QS("¡a cazar bugs!"), now);
}

/* ---------- textures (16×16, computed) ---------- */
static uint16_t Q_CODE q_tex(char w, int u, int v, uint32_t now) {
	if (w == 'B') {                                                    /* brick */
		int row = v >> 2, off = (row & 1) ? 4 : 0;
		if ((v & 3) == 0 || ((u + off) & 7) == 0) return HEXC(0x2a1d18);
		return ((row + ((u + off) >> 3)) & 1) ? HEXC(0x8a4632) : HEXC(0x75392a);
	}
	if (w == 'S') {                                                    /* server rack with LEDs */
		if (u == 0 || u == 15 || v == 0 || v == 15) return HEXC(0x3a414d);
		if ((u & 3) == 1 && v % 3 == 1) {
			int on = (u * 7 + v * 13 + (int)(now / 300)) % 5 != 0;
			return on ? ((u + v) & 4 ? K_DIFF_A : C_ACCENT) : HEXC(0x1a1f26);
		}
		return (v % 3 == 0) ? HEXC(0x232933) : HEXC(0x151a21);
	}
	if (u == 0 || v == 0) return HEXC(0x1c2129);                       /* lab panel */
	if (u == 15 || v == 15) return HEXC(0x4a5361);
	if ((u == 2 || u == 13) && (v == 2 || v == 13)) return HEXC(0x8a94a6);
	if (v == 7 || v == 8) return C_ACCENT2;
	return HEXC(0x343b46);
}
static uint16_t Q_CODE q_pal(char ch, const q_obj_t *o, uint32_t now) {
	switch (ch) {
	case 'k': return C_INK;
	case 'w': return C_WHITE;
	case 'm': return now - o->hit_t < 120 ? C_WHITE : HEXC(0xff4d6d);
	case 'g': return K_DIFF_A;
	case 'y': return K_GOLD;
	case 'a': return (now / 200) % 2 ? C_ACCENT : C_ACCENT2;
	case 'b': return (now / 200) % 2 ? C_ACCENT2 : C_ACCENT;
	default: return K_RED;
	}
}
static int Q_CODE q_fog(int32_t d16) { return d16 >= 10 * Q_ONE ? 40 : 256 - (int)(d16 / 3034); }   /* 10 cells → 40/256 */

/* ---------- the world ---------- */
static void Q_CODE q_render(uint32_t now) {
	int ang = q.a16 / 16, dX = icos(ang), dY = isin(ang), plX = -dY * Q_K / 1024, plY = dX * Q_K / 1024;
	for (int y = 0; y < Q_VH; y++) {                                   /* ceiling and floor */
		uint16_t c = y < Q_VH / 2 ? mix(HEXC(0x1b212a), HEXC(0x07090c), y * 256 / (Q_VH / 2))
		                          : mix(HEXC(0x0d1014), HEXC(0x2a313b), (y - Q_VH / 2) * 256 / (Q_VH / 2));
		uint16_t *row = fb + y * UI_W;
		for (int x = 0; x < UI_W; x++) row[x] = c;
	}
	for (int c = 0; c < UI_W; c++) {                                   /* walls: one ray per column (DDA) */
		int cam = (2 * c - UI_W) * 1024 / UI_W, rx = dX + plX * cam / 1024, ry = dY + plY * cam / 1024;
		int mx = q.px >> 16, my = q.py >> 16, sx = rx < 0 ? -1 : 1, sy = ry < 0 ? -1 : 1;
		int32_t ddx = rx ? (int32_t)((1 << 26) / (rx < 0 ? -rx : rx)) : 0x7FFFFFFF;
		int32_t ddy = ry ? (int32_t)((1 << 26) / (ry < 0 ? -ry : ry)) : 0x7FFFFFFF;
		int32_t fx = q.px & 0xFFFF, fy = q.py & 0xFFFF;
		int64_t sdx = rx < 0 ? ((int64_t)fx * ddx) >> 16 : ((int64_t)(Q_ONE - fx) * ddx) >> 16;
		int64_t sdy = ry < 0 ? ((int64_t)fy * ddy) >> 16 : ((int64_t)(Q_ONE - fy) * ddy) >> 16;
		int side = 0, hit = 0;
		for (int i = 0; i < 48 && !hit; i++) {
			if (sdx < sdy) { sdx += ddx; mx += sx; side = 0; } else { sdy += ddy; my += sy; side = 1; }
			hit = q_wall(mx, my);
		}
		int64_t p64 = side == 0 ? sdx - ddx : sdy - ddy;
		int32_t perp = p64 < 0x1000 ? 0x1000 : p64 > 0x7FFFFFFF ? 0x7FFFFFFF : (int32_t)p64;
		q.zb[c] = perp;
		int lh = (int)(((int32_t)Q_VH << 16) / perp), top = Q_VH / 2 - lh / 2;
		int32_t wx = side == 0 ? q.py + (int32_t)(((int64_t)perp * ry) >> 10) : q.px + (int32_t)(((int64_t)perp * rx) >> 10);
		int u = (wx >> 12) & 15;
		if ((side == 0 && rx > 0) || (side == 1 && ry < 0)) u = 15 - u;
		char w = (mx >= 0 && my >= 0 && mx < Q_MAP && my < Q_MAP) ? q.map[my][mx] : '#';
		int fog = q_fog(perp); if (side) fog = fog * 3 / 4;
		int y0 = top < 0 ? 0 : top, y1 = top + lh > Q_VH ? Q_VH : top + lh;
		int32_t vstep = (16 << 16) / (lh ? lh : 1), vpos = (y0 - top) * vstep;
		for (int y = y0; y < y1; y++, vpos += vstep) fb[y * UI_W + c] = mix(C_BG, q_tex(w, u, (vpos >> 16) & 15, now), fog);
	}
	int ord[Q_NO], dep[Q_NO], n = 0;                                   /* things: from the farthest to the nearest */
	for (int i = 0; i < q.no; i++) {
		if (!q.o[i].on) continue;
		int rx = (q.o[i].x - q.px) >> 8, ry = (q.o[i].y - q.py) >> 8, d = (dX * rx + dY * ry) >> 10;
		if (d < 40) continue;
		int k = n++;
		while (k > 0 && dep[k - 1] < d) { ord[k] = ord[k - 1]; dep[k] = dep[k - 1]; k--; }
		ord[k] = i; dep[k] = d;
	}
	for (int k = 0; k < n; k++) {
		const q_obj_t *o = &q.o[ord[k]];
		int d = dep[k], rx = (o->x - q.px) >> 8, ry = (o->y - q.py) >> 8;
		int lat = (dX * ry - dY * rx) / Q_K, scx = UI_W / 2 + (UI_W / 2) * lat / d, lh = Q_VH * 256 / d;
		int sz = o->kind == QK_BUG ? lh * 5 / 8 : o->kind == QK_PORTAL ? lh * 7 / 8 : lh * 3 / 8;
		if (sz < 2) continue;
		int hov = o->kind == QK_BUG ? lh / 10 + wave(now + (uint32_t)ord[k] * 300, 600, imax(1, lh / 24)) :
		          o->kind == QK_PORTAL ? lh / 16 : iabs(wave(now + (uint32_t)ord[k] * 500, 1200, imax(1, lh / 30)));
		int top = Q_VH / 2 + lh / 2 - sz - hov, left = scx - sz / 2, fog = q_fog((int32_t)d << 8);
		int x0 = imax(0, left), x1 = imin(UI_W, left + sz), y0 = imax(0, top), y1 = imin(Q_VH, top + sz);
		for (int x = x0; x < x1; x++) {
			if (((int32_t)d << 8) >= q.zb[x]) continue;
			int u = (x - left) * 16 / sz;
			for (int y = y0; y < y1; y++) {
				char ch = q_art[o->kind][(y - top) * 16 / sz][u];
				if (ch != '.') fb[y * UI_W + x] = mix(C_BG, q_pal(ch, o, now), fog);
			}
		}
	}
}

/* ---------- the game ---------- */
static int Q_CODE q_los(int32_t ox, int32_t oy) {                   /* can the bug see you? (no walls in between) */
	int32_t dx = q.px - ox, dy = q.py - oy;
	int n = (iabs(dx) + iabs(dy)) >> 14;
	if (n > 64) return 0;
	for (int i = 1; i < n; i++) if (q_wall((ox + dx / n * i) >> 16, (oy + dy / n * i) >> 16)) return 0;
	return 1;
}
static void Q_CODE q_shoot(uint32_t now) {
	if (!q.ammo) { q_say(QS("¡sin láser!"), now); q.shot_t = now - 100; return; }   /* (no muzzle flash) */
	q.ammo--; q.shot_t = now;
	int ang = q.a16 / 16, dX = icos(ang), dY = isin(ang), best = -1, bd = 0x7FFFFFFF;
	for (int i = 0; i < q.no; i++) {
		q_obj_t *o = &q.o[i];
		if (!o->on || o->kind != QK_BUG) continue;
		int rx = (o->x - q.px) >> 8, ry = (o->y - q.py) >> 8, d = (dX * rx + dY * ry) >> 10;
		if (d < 40 || ((int32_t)d << 8) >= q.zb[UI_W / 2]) continue;   /* behind you or behind a wall */
		int lat = (dX * ry - dY * rx) / Q_K, scx = UI_W / 2 + (UI_W / 2) * lat / d, sz = (Q_VH * 256 / d) * 5 / 8;
		if (iabs(scx - UI_W / 2) > sz / 2 + 3) continue;
		if (d < bd) { bd = d; best = i; }
	}
	if (best < 0) return;
	q_obj_t *o = &q.o[best];
	o->hit_t = now;
	if (--o->hp > 0) return;
	o->on = 0; q.left--; q.kills++; q.kill_t = now;
	q_say(q.left ? QS("¡bug eliminado!") : QS("¡ve al portal!"), now);
}
static void Q_CODE q_update(uint32_t now) {
	uint32_t dt = now - q.last; if (dt > 60) dt = 60;
	q.last = now;
	int h = ui_held;
	if (h == UI_K_LEFT) q.a16 -= (int)dt * 150 * 16 / 1000;            /* 150°/s */
	if (h == UI_K_RIGHT) q.a16 += (int)dt * 150 * 16 / 1000;
	q.a16 = ((q.a16 % 5760) + 5760) % 5760;
	if (h == UI_K_UP) {                                                 /* walk: 2.3 cells/s, sliding along the walls */
		int ang = q.a16 / 16;
		int32_t sp = (int32_t)dt * 150, mx = icos(ang) * sp / 1024, my = isin(ang) * sp / 1024;
		if (q_free(q.px + mx, q.py, Q_R)) q.px += mx;
		if (q_free(q.px, q.py + my, Q_R)) q.py += my;
		q.walk += dt;
	}
	q.bob = h == UI_K_UP ? wave(q.walk, 520, 3) : 0;
	if (h == UI_K_DOWN && now - q.shot_t >= 320) q_shoot(now);
	int spd = 60 + q.level * 12;                                        /* bugs: 0,9–1,3 casillas/s */
	for (int i = 0; i < q.no; i++) {
		q_obj_t *o = &q.o[i];
		if (!o->on) continue;
		int32_t dx = q.px - o->x, dy = q.py - o->y;
		int ax = iabs(dx) >> 8, ay = iabs(dy) >> 8, dist = imax(ax, ay) + imin(ax, ay) / 2;   /* 8.8 */
		if (o->kind != QK_BUG) {                                        /* pick-ups */
			if (ax > 115 || ay > 115) continue;
			if (o->kind == QK_PORTAL) { q.mode = q.level == Q_LV - 1 ? QM_WIN : QM_CLEAR; q.kill_t = now; return; }
			if (o->kind == QK_BAT) { if (q.hp >= 100) continue; q.hp = imin(100, q.hp + 35); q_say(QS("¡batería! +35 ♥"), now); }
			else { q.ammo += 12; q_say(QS("¡láser +12!"), now); }
			o->on = 0;
			continue;
		}
		if (dist < 180) {                                               /* it bites you */
			if (now - q.bite_t > 800) {
				q.bite_t = q.hurt_t = now; q.hp -= 8 + q.level * 3;
				q_say(QS("¡auch! un bug"), now);
				if (q.hp <= 0) { q.hp = 0; q.mode = QM_DEAD; return; }
			}
			continue;
		}
		if (dist > 9 * 256 || !q_los(o->x, o->y)) continue;
		int32_t mv = spd * (int32_t)dt, mx = mv * (dx >> 8) / dist, my = mv * (dy >> 8) / dist;
		if (q_free(o->x + mx, o->y, 19660)) o->x += mx;
		if (q_free(o->x, o->y + my, 19660)) o->y += my;
	}
}

/* ---------- drawing on top of the world ---------- */
static void Q_CODE q_gun(uint32_t now) {
	int fl = now - q.shot_t < 90, cx = UI_W / 2, cy = Q_VH / 2, x = cx + q.bob, y = Q_VH - 24 + iabs(q.bob) + (fl ? 3 : 0);
	hline(cx - 6, cy, 4, C_ACCENT); hline(cx + 3, cy, 4, C_ACCENT); vline(cx, cy - 6, 4, C_ACCENT); vline(cx, cy + 3, 4, C_ACCENT);
	if (fl) { line(x, y - 5, cx, cy, C_ACCENT); line(x + 1, y - 5, cx + 1, cy, mix(C_ACCENT, C_WHITE, 160)); circle_fill(x, y - 5, 5, mix(C_ACCENT, C_WHITE, 160)); }
	rrect_fill(x - 4, y - 3, 9, 12, 2, HEXC(0x3a414d));                 /* barrel */
	fill(x - 3, y - 5, 7, 3, C_ACCENT);                                   /* emitter */
	rrect_fill(x - 12, y + 8, 25, 18, 5, HEXC(0x2b313b));                /* the debugger's body */
	hline(x - 9, y + 12, 19, C_ACCENT2); hline(x - 9, y + 15, 19, C_ACCENT2);
	px(x + 8, y + 19, (now / 400) % 2 ? K_DIFF_A : C_LINE2);
}
static void Q_CODE q_hud(uint32_t now) {
	int y = Q_VH;
	fill(0, y, UI_W, UI_H - y, C_PANEL); hline(0, y, UI_W, C_LINE2);
	text(4, y + 4, QS("♥"), 1, C_PINK);
	rect(12, y + 4, 44, 8, C_LINE2); fill(13, y + 5, q.hp * 42 / 100, 6, q.hp > 30 ? K_DIFF_A : K_RED);
	char t[12]; int x;
	x = text(60, y + 4, QS("n"), 1, C_MUTED); fmt_u(t, (unsigned)q.level + 1, 1); x = text(x, y + 4, t, 1, C_TEXT); text(x, y + 4, QS("/3"), 1, C_MUTED);
	x = text(4, y + 15, QS("láser "), 1, C_MUTED); fmt_u(t, (unsigned)q.ammo, 1); x = text(x, y + 15, t, 1, q.ammo ? C_ACCENT : K_RED);
	x = text(58, y + 15, QS("bugs "), 1, C_MUTED); fmt_u(t, (unsigned)q.left, 1); text(x, y + 15, t, 1, q.left ? C_TEXT : K_DIFF_A);
	if (q.msg && now - q.msg_t0 < 2400) text_clip(4, y + 27, q.msg, C_ACCENT, 2, 96);
}
static void Q_CODE q_box(const char *t1, uint16_t c1, const char *t2, const char *t3, const char *t4) {
	rrect_fill(8, 26, 112, 70, 6, C_PANEL); rrect(8, 26, 112, 70, 6, c1);
	text_center(64, 33, t1, 2, c1);
	if (t2) text_center(64, 55, t2, 1, C_TEXT);
	if (t3) text_center(64, 67, t3, 1, C_MUTED);
	if (t4) text_center(64, 79, t4, 1, C_MUTED);
}

/* ---------- entradas (ui/ovl.h) ---------- */
static void Q_ENTRY q_enter(uint32_t now) {
	q.level = 0; q.hp = 100; q.ammo = 24; q.kills = 0;
	q_load(now); q.mode = QM_INTRO; q.msg = 0;
}
/* 1 = exit */
static int Q_ENTRY q_input(int k, uint32_t now) {
	switch (q.mode) {
	case QM_INTRO:
		if (k == UI_K_OK) { q.level = 0; q.hp = 100; q.ammo = 24; q.kills = 0; q_load(now); }
		else if (k == UI_K_UP || k == UI_K_LEFT) return 1;
		break;
	case QM_PLAY: if (k == UI_K_OK) q.mode = QM_PAUSE; break;
	case QM_PAUSE: if (k == UI_K_OK) { q.mode = QM_PLAY; q.last = now; } else if (k == UI_K_UP) return 1; break;
	case QM_DEAD:
		if (k == UI_K_OK) { q.hp = 100; q.ammo = imax(q.ammo, 16); q_load(now); }
		else if (k == UI_K_UP) return 1;
		break;
	case QM_CLEAR: if (k == UI_K_OK) { q.level++; q_load(now); } break;
	case QM_WIN: if (k == UI_K_OK) q_enter(now); break;
	}
	return 0;
}
static void Q_ENTRY q_tick(uint32_t now) {
	if (q.mode == QM_PLAY) q_update(now); else q.last = now;
	if (q.mode == QM_INTRO) q.a16 = (q.a16 + 4) % 5760;               /* title screen: the camera turns by itself */
	q_render(now);
	if (q.mode != QM_INTRO) q_gun(now);
	if (now - q.hurt_t < 180) { rect(0, 0, UI_W, Q_VH, K_RED); rect(1, 1, UI_W - 2, Q_VH - 2, K_RED); }
	q_hud(now);
	char t[24];
	switch (q.mode) {
	case QM_INTRO:                                                     /* intro: the controls */
		rrect_fill(8, 16, 112, 92, 6, C_PANEL); rrect(8, 16, 112, 92, 6, C_ACCENT);
		text_center(66, 20, QS("TOOM"), 2, HEXC(0x5a1414)); text_center(64, 18, QS("TOOM"), 2, K_RED);
		hline(38, 33, 52, K_RED);
		for (int k = 0; k < 4; k++) vline(42 + k * 14, 34, 1 + (int)((now / 220 + (uint32_t)k * 3) % 4), K_RED);   /* drips */
		text_center(64, 40, QS("¡bugs sueltos!"), 1, C_TEXT);
		text(18, 53, QS("< >"), 1, C_ACCENT); text(48, 53, QS("girar"), 1, C_MUTED);
		text(18, 63, QS("MENU"), 1, C_ACCENT); text(48, 63, QS("avanzar"), 1, C_MUTED);
		text(18, 73, QS("VOL"), 1, C_ACCENT); text(48, 73, QS("láser"), 1, C_MUTED);
		text(18, 83, QS("CENTRO"), 1, C_ACCENT); text(60, 83, QS("pausa"), 1, C_MUTED);
		text_center(64, 96, (now / 500) % 2 ? QS("CENTRO = jugar") : QS(""), 1, C_PINK);
		break;
	case QM_PAUSE: q_box(QS("pausa"), C_ACCENT, q_lvname[q.level], QS("CENTRO = seguir"), QS("MENU = a juegos")); break;
	case QM_DEAD: q_box(QS("¡ay!"), K_RED, QS("los bugs te ganaron"), QS("CENTRO = otra vez"), QS("MENU = a juegos")); break;
	case QM_CLEAR:
		{ const char *a = tr(QS("cazados: ")); int n = 0; while (*a) t[n++] = *a++; fmt_u(t + n, (unsigned)q.kills, 1); }
		q_box(QS("¡portal!"), K_DIFF_A, t, q_lvname[q.level + 1], QS("CENTRO = seguir")); break;
	case QM_WIN:
		{ const char *a = tr(QS("cazados: ")); int n = 0; while (*a) t[n++] = *a++; fmt_u(t + n, (unsigned)q.kills, 1); }
		q_box(QS("¡ganaste!"), K_GOLD, QS("¡lab a salvo! ♥"), t, QS("CENTRO = otra vez")); break;
	}
}
static int Q_ENTRY q_busy(void) { return 1; }                      /* held MENU = walk forward: does not restart */

/* entry table (at the start of the loaded chunk: core/overlay.h) */
static const app_api_t OSEC(".ova_3d.head") __attribute__((used)) toom_api = {APP_MAGIC + APP_ID_3D, q_enter, q_input, q_tick, q_busy};

#endif
