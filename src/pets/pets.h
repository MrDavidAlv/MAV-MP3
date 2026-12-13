/* The companions (original designs) and their scenes.
 * Each species: background scene, drawing for every activity (pose), favourite food and special activity. */
#ifndef MAV_PETS_H
#define MAV_PETS_H
#include "kawaii.h"
#include "../core/config.h"
#include "../core/overlay.h"

enum { A_IDLE, A_WALK, A_PLAY, A_SPECIAL, A_EAT, A_NAP, A_HAPPY, A_N };
enum { SP_GAFITAS, SP_BURBU, SP_ISAAC, SP_MOCHI, SP_AXI, SP_AXIOMA, SP_MISO, SP_TOBY, SP_CLAUDITO, SP_CHIGUIRO, SP_CUY, SP_N };
static const char *const sp_name[SP_N] = {"gafitas", "burbu", "isaac", "mochi", "axi", "axioma", "miso", "toby", "claudito",
	"chigüiro", "cuy"};

#define WORLD_Y0 13

/* companion colours (cool tones, matching the web player's palette) */
#define K_SLIME  HEXC(0x9fe7ff)
#define K_SLIME2 HEXC(0x49b8ec)
#define K_WHITE  HEXC(0xf4f6f8)
#define K_SHADE  HEXC(0xc9d1db)
#define K_EAR    HEXC(0xffb3c7)
#define K_CAT    HEXC(0xc9d6e3)
#define K_CAT2   HEXC(0x93a8bf)
#define K_DOG    HEXC(0xf1dcc0)
#define K_DOG2   HEXC(0xc89f7a)
#define K_SKIN   HEXC(0xffd9c2)
#define K_COAT   HEXC(0x2f5d9a)
#define K_GOLD   HEXC(0xffd166)
#define K_LEAF   HEXC(0x3fae7a)
#define K_LEAF2  HEXC(0x2a7d58)
#define K_WOOD   HEXC(0x5b4433)
#define K_APPLE  HEXC(0xff5a5f)
#define K_CARROT HEXC(0xff9f43)
#define K_BELLY  HEXC(0xa8e6ff)
#define K_GRASS  HEXC(0x142219)
#define K_GRASS2 HEXC(0x24412d)
#define K_CORAL  HEXC(0xd97757)   /* claudito: terminal-style coral */
#define K_CORAL2 HEXC(0xb35d3f)
#define K_DIFF_A HEXC(0x55c27a)
#define K_DIFF_D HEXC(0xe0555a)
#define K_EVIL   HEXC(0xa8372e)   /* claudito in evil mode */
#define K_EVIL2  HEXC(0x6e1f1a)
#define K_RED    HEXC(0xff4d4d)
#define K_CHIG   HEXC(0xb98457)   /* chigüiro (capybara): chestnut */
#define K_CHIG2  HEXC(0x8c5f3b)
#define K_SNOUT  HEXC(0x4a3122)
#define K_CUY    HEXC(0xf6ead8)   /* cuy (guinea pig): cream with orange and brown patches */
#define K_CUY2   HEXC(0xd98a45)
#define K_CUY3   HEXC(0x6b4329)

/* claudito's evil mode (driven by the home engine): 0 = no, 1 = evil, 2 = "just kidding" */
static int evil_on;
static uint32_t evil_t0;

typedef struct { int x, y, f, act, tx; uint32_t dt, now; mood_t m; } pose_t;   /* tx = destination while moving */

/* Body colour (pk1) and its shade (pk2): the companion's own or the tint chosen in the companion app (set by pet_draw). */
static uint16_t pk1, pk2;
/* Anchors for the ACCESSORIES, filled in by each drawing: head (x, top), eyes (centre, line, spacing; 0 = in
 * profile, one eye), neck (centre, line, half width) and which way it faces when in profile. */
typedef struct { int16_t x, top, ex, ey, es, nx, ny, nw; int8_t prof, ok; } anc_t;
static anc_t anc;
#define ANC(X, TOP, EX, EY, ES, NX, NY, NW, PROF) (anc = (anc_t){(int16_t)(X), (int16_t)(TOP), (int16_t)(EX), (int16_t)(EY), \
	(int16_t)(ES), (int16_t)(NX), (int16_t)(NY), (int16_t)(NW), (int8_t)(PROF), 1})
/* chunks loaded from flash (core/overlay.h): each companion's drawing and each scene */
#define PD(n) OSEC(".ovp_d" #n ".text")
#define PS(n) OSEC(".ovp_s" #n ".text")

/* special activities data */
static uint8_t lidar_dist[40];
static uint32_t pets_rng = 77;
static uint32_t prnd(void) { pets_rng = pets_rng * 1103515245u + 12345u; return pets_rng >> 16; }

/* each species' ground line; the fish swims freely */
static const uint8_t sp_ground[SP_N] = {132, 0, 144, 144, 142, 140, 142, 144, 140, 142, 144};

/* ---------------------------------------------------------------- scenes */

static void ground(int y, uint16_t top, uint16_t body) { fill(0, y, UI_W, UI_H - y, body); hline(0, y, UI_W, top); }
static void stars(uint32_t now, int n) {
	static const uint8_t st[][2] = {{8, 24}, {40, 20}, {70, 30}, {100, 19}, {58, 46}, {118, 52}, {24, 56}, {88, 40}};
	for (int i = 0; i < n; i++) star_px(st[i][0], st[i][1], C_TEXT, 120 + wave(now + i * 377, 1900 + i * 230, 100), i % 3 == 0);
}
static void moon(int x, int y, int r, uint16_t bg) { circle_fill(x, y, r, HEXC(0xe9e4c9)); circle_fill(x + r / 2, y - r / 3, r - 1, bg); }
static void tufts(int y, uint16_t c) { for (int i = 3; i < UI_W; i += 11) { px(i, y - 1, c); px(i + 2, y - 1, c); px(i + 1, y - 2, c); } }

static void PS(0) scene_desk(uint32_t now) {                        /* GAFITAS: an engineer's desk */
	fill(0, WORLD_Y0, UI_W, UI_H - WORLD_Y0, C_BG);
	rrect_fill(84, 22, 34, 26, 3, HEXC(0x101a2a)); rrect(84, 22, 34, 26, 3, C_LINE2);
	vline(101, 23, 24, C_LINE2); hline(85, 35, 32, C_LINE2);
	moon(111, 29, 4, HEXC(0x101a2a)); star_px(91, 29, C_TEXT, 150 + wave(now, 1700, 90), 0); star_px(94, 42, C_TEXT, 150 + wave(now + 600, 2300, 90), 0);
	hline(6, 50, 36, C_LINE2);                                       /* bookshelf */
	fill(8, 37, 4, 13, K_ACCENT2); fill(13, 40, 3, 10, C_DANGER); fill(17, 36, 4, 14, K_ACCENT); fill(22, 41, 5, 9, C_MUTED);
	text(30, 41, "{}", 1, C_DIM);
	ground(132, C_LINE2, C_PANEL);                                    /* table */
	fill(10, 124, 9, 8, HEXC(0x8a5a44));                              /* plant */
	ellipse_fill(12, 119, 2, 5, K_LEAF); ellipse_fill(17, 118, 2, 6, K_LEAF2); ellipse_fill(14, 116, 2, 5, K_LEAF);
	rrect_fill(104, 123, 10, 9, 2, C_TEXT); circle(115, 127, 2, C_TEXT, 256); /* mug */
	for (int k = 0; k < 2; k++) for (int y = 0; y < 7; y++) pxa(107 + k * 4 + wave(now + y * 90 + k * 400, 1200, 1), 120 - y, C_MUTED, 150 - y * 18);
}

static void PS(1) seaweed(int x, int base, int n, uint32_t now, int off) {
	for (int i = 0; i < n; i++) circle_fill(x + wave(now + off + i * 180, 2400, 1 + i / 3), base - 3 - i * 5, 2, i % 2 ? K_LEAF : K_LEAF2);
}
static void PS(1) scene_tank(uint32_t now) {                         /* BURBU: fish tank */
	for (int y = WORLD_Y0; y < UI_H; y++) hline(0, y, UI_W, mix(HEXC(0x0d2740), HEXC(0x08121c), (y - WORLD_Y0) * 256 / (UI_H - WORLD_Y0)));
	for (int k = 0; k < 3; k++) {                                  /* light rays */
		int x0 = 14 + k * 42 + wave(now + k * 900, 6000, 5);
		for (int y = WORLD_Y0; y < 112; y++) { pxa(x0 + (y - WORLD_Y0) / 3, y, K_ACCENT, 22); pxa(x0 + 1 + (y - WORLD_Y0) / 3, y, K_ACCENT, 14); }
	}
	ground(148, HEXC(0x4a4231), HEXC(0x3b3426));
	for (int i = 0; i < 24; i++) px((i * 37) % UI_W, 150 + (i * 7) % 9, HEXC(0x524936));
	seaweed(12, 148, 8, now, 0); seaweed(22, 148, 5, now, 400); seaweed(116, 148, 9, now, 900);
	rrect_fill(86, 139, 18, 9, 2, HEXC(0x6b4f3a)); hline(86, 142, 18, K_GOLD); px(95, 144, K_GOLD); /* chest */
	for (int k = 0; k < 4; k++) {                                  /* bubbles from the treasure chest */
		int by = 140 - (int)((now / 26 + (uint32_t)k * 31) % 110);
		circle(95 + wave(now + k * 300, 1000, 2), by, 1, K_BELLY, 110);
	}
}

static void PS(2) scene_garden(uint32_t now) {                       /* ISAAC: garden with an apple tree */
	fill(0, WORLD_Y0, UI_W, UI_H - WORLD_Y0, C_BG);
	stars(now, 5);
	rrect_fill(84, 54, 38, 27, 2, K_WOOD); fill(86, 56, 34, 23, HEXC(0x1b2a24));   /* blackboard */
	text(90, 59, "F=ma", 1, C_TEXT); text(90, 69, "\xe2\x99\xa5" "=t\xc3\xba", 1, C_TEXT);
	fill(13, 84, 8, 60, K_WOOD);                                       /* tree */
	circle_fill(17, 66, 15, K_LEAF2); circle_fill(5, 76, 10, K_LEAF2); circle_fill(31, 76, 11, K_LEAF2); circle_fill(18, 52, 11, K_LEAF2);
	circle_fill(13, 60, 6, K_LEAF); circle_fill(27, 70, 5, K_LEAF); circle_fill(6, 72, 4, K_LEAF);
	static const uint8_t ap[][2] = {{9, 63}, {25, 56}, {33, 79}, {15, 78}, {21, 69}};
	for (int i = 0; i < 5; i++) { circle_fill(ap[i][0], ap[i][1], 2, K_APPLE); px(ap[i][0], ap[i][1] - 3, K_LEAF); }
	ground(144, K_GRASS2, K_GRASS); tufts(144, K_GRASS2);
}

static void PS(3) scene_meadow(uint32_t now) {                       /* MOCHI: meadow at night */
	fill(0, WORLD_Y0, UI_W, UI_H - WORLD_Y0, C_BG);
	stars(now, 8);
	moon(104, 32, 8, C_BG);
	ellipse_fill(30, 152, 40, 12, HEXC(0x112018)); ellipse_fill(100, 154, 46, 13, HEXC(0x112018));   /* hills */
	ground(144, K_GRASS2, K_GRASS); tufts(144, K_GRASS2);
	for (int k = 0; k < 2; k++) {                                       /* planted carrots */
		int cx = 14 + k * 98;
		fill(cx, 141, 3, 3, K_CARROT); px(cx, 139, K_LEAF); px(cx + 2, 139, K_LEAF); px(cx + 1, 138, K_LEAF);
	}
}

static void PS(4) scene_lab(uint32_t now) {                          /* AXI: lidar grid */
	(void)now;
	fill(0, WORLD_Y0, UI_W, UI_H - WORLD_Y0, C_BG);
	int cx = 64, cy = 142;
	for (int k = 1; k <= 4; k++) arc(cx, cy, 24 * k, 180, 360, C_LINE, 110);
	for (int a = 180; a <= 360; a += 30)
		for (int r = 24; r <= 96; r += 2) pxa(cx + icos(a) * r / 1024, cy + isin(a) * r / 1024, C_LINE, 110);
	ground(142, C_LINE2, C_PANEL);
}

static void PS(5) scene_rviz(uint32_t now) {                         /* AXIOMA: RViz-style view */
	(void)now;
	fill(0, WORLD_Y0, UI_W, UI_H - WORLD_Y0, C_BG);
	for (int x = 0; x < UI_W; x += 16) for (int y = WORLD_Y0 + 3; y < 140; y++) pxa(x, y, C_LINE, 80);
	for (int y = WORLD_Y0 + 11; y < 140; y += 16) for (int x = 0; x < UI_W; x++) pxa(x, y, C_LINE, 80);
	int ox = 10, oy = 134;                                            /* TF axes: x red, y green */
	hline(ox, oy, 11, HEXC(0xe0555a)); px(ox + 9, oy - 1, HEXC(0xe0555a)); px(ox + 9, oy + 1, HEXC(0xe0555a));
	vline(ox, oy - 11, 11, HEXC(0x55c27a)); px(ox - 1, oy - 9, HEXC(0x55c27a)); px(ox + 1, oy - 9, HEXC(0x55c27a));
	text(ox + 3, oy - 10, "map", 1, C_DIM);
	rect(104, 126, 14, 14, C_LINE2); line(104, 126, 117, 139, C_LINE2); line(117, 126, 104, 139, C_LINE2);   /* box */
	fill(2, 127, 5, 13, C_LINE2); px(4, 130, K_ACCENT); px(4, 133, K_ACCENT2);                               /* charging dock */
	ground(140, C_LINE2, C_PANEL);
}

static void PS(6) scene_room(uint32_t now) {                         /* MISO: cosy room */
	fill(0, WORLD_Y0, UI_W, UI_H - WORLD_Y0, C_BG);
	rrect_fill(10, 24, 34, 30, 3, HEXC(0x101a2a)); rrect(10, 24, 34, 30, 3, C_LINE2);   /* window */
	vline(27, 25, 28, C_LINE2); hline(11, 39, 32, C_LINE2);
	moon(20, 31, 4, HEXC(0x101a2a)); star_px(38, 46, C_TEXT, 150 + wave(now, 2000, 90), 0);
	fill(8, 22, 4, 36, HEXC(0x3a3256)); fill(42, 22, 4, 36, HEXC(0x3a3256));                 /* curtains */
	rrect_fill(92, 30, 26, 18, 2, C_LINE2); fill(94, 32, 22, 14, HEXC(0x1b2230));             /* picture */
	heart_px(102, 36, C_PINK, 200);
	ground(142, HEXC(0x2b2436), HEXC(0x1d1924));
	ellipse_fill(64, 150, 44, 6, HEXC(0x2a2340));                                             /* rug */
	ellipse_fill(104, 141, 16, 4, HEXC(0x4b3f72));                                            /* cushion */
}

static void PS(7) scene_park(uint32_t now) {                         /* TOBY: park */
	fill(0, WORLD_Y0, UI_W, UI_H - WORLD_Y0, C_BG);
	stars(now, 6);
	for (int x = 2; x < UI_W; x += 14) { fill(x, 118, 3, 26, HEXC(0x3a3026)); }                 /* fence */
	hline(0, 124, UI_W, HEXC(0x3a3026)); hline(0, 134, UI_W, HEXC(0x3a3026));
	fill(92, 112, 28, 32, HEXC(0x6b4f3a));                                                     /* kennel */
	tri_fill(88, 113, 124, 113, 106, 98, HEXC(0x9c5a4d));
	rrect_fill(100, 124, 12, 20, 5, HEXC(0x2a2018));
	{ char nm[NAME_BYTES]; int n = 0, g = 0; while (cfg.pet[n] && g < 4) { n++; while ((cfg.pet[n] & 0xC0) == 0x80) n++; g++; }
	  for (int k = 0; k < n; k++) { nm[k] = cfg.pet[k]; }
	  nm[n] = 0; text_center(106, 115, nm, 1, K_GOLD); }
	ground(144, K_GRASS2, K_GRASS); tufts(144, K_GRASS2);
}

/* ---------------------------------------------------------------- companions */

static void shadow(int x, int y, int w) { hline(x - w, y, 2 * w + 1, C_PANEL2); hline(x - w + 3, y + 1, 2 * w - 5, C_PANEL2); }

static void PD(0) draw_gafitas(pose_t *p) {
	int x = p->x, gy = p->y; uint32_t now = p->now, dt = p->dt;
	int hop = 0;
	if (p->act == A_WALK) hop = -iabs(wave(now, 600, 6));
	if (p->act == A_HAPPY && dt < 1600) hop = -iabs(wave(dt, 500, 7));
	int sq = wave(now, 1400, 2), w = 32 + sq, h = 26 - sq;
	if (p->act == A_NAP) { w = 36; h = 20; }
	int top = gy - h + hop, r = imin(12, h / 2);
	shadow(x, gy + 1, 14 + hop / 2);
	rrect_fill(x - w / 2, top, w, h, r, pk1);
	rrect(x - w / 2, top, w, h, r, pk2);
	filla(x - w / 2 + 5, top + 4, 5, 3, C_WHITE, 170);
	px(x, top - 1, pk2); px(x + 1, top - 2, pk2); px(x + 2, top - 3, pk2); px(x + 1, top - 4, pk2);
	int ey = top + h / 2 - 3;
	ANC(x, top - 1, x, ey, 6, x, ey + 9, w / 2 - 3, 0);
	kface(x, ey, 6, 2, p->m, now, C_INK, 1);
	for (int s = -1; s <= 1; s += 2) {                              /* round glasses */
		circle(x + s * 6, ey, 5, C_INK, 256);
		circle(x + s * 6, ey, 4, C_INK, 90);
		px(x + s * 6 + 2, ey - 3, C_WHITE); px(x + s * 6 + 3, ey - 2, C_WHITE);
	}
	hline(x - 1, ey - 1, 3, C_INK);
	if (p->act == A_SPECIAL) {                                      /* coding on its laptop */
		fill(x - 13, gy - 3, 26, 3, C_LINE2);
		fill(x - 11, gy - 13, 22, 10, C_PANEL); rect(x - 11, gy - 13, 22, 10, C_DIM);
		for (int k = 0; k < 2; k++) hline(x - 9, gy - 11 + k * 3, 3 + (int)((now / 140 + (uint32_t)k * 5) % 13), k ? K_ACCENT2 : K_ACCENT);
		fill(x - 7 + (int)((now / 110) % 2) * 2, gy - 4, 2, 1, pk2); fill(x + 5 - (int)((now / 130) % 2) * 2, gy - 4, 2, 1, pk2);
	} else if (p->act == A_EAT) {                                   /* glass of water */
		int lvl = 7 - (int)imin(7, (int)dt / 400);
		rect(x + 15, gy - 15, 7, 10, C_TEXT);
		fill(x + 16, gy - 6 - lvl, 5, lvl, pk2);
	} else if (p->act == A_PLAY) {                                  /* juggling braces */
		for (int k = 0; k < 2; k++) {
			int ph = phase(now + (uint32_t)k * 350, 700);
			int jx = x - 6 + k * 12, jy = top - 6 - iabs(isin(ph) * 10 / 1024);
			text_char(jx, jy, k ? '}' : '{', 1, k ? K_ACCENT : K_ACCENT2);
		}
	}
}

static void PD(1) draw_burbu(pose_t *p) {
	int x = p->x, cy = p->y, f = p->f; uint32_t now = p->now, dt = p->dt;
	int tw = wave(now, p->act == A_WALK || p->act == A_PLAY ? 300 : 700, 3);
	tri_fill(x - f * 11, cy, x - f * 20, cy - 7 + tw, x - f * 20, cy + 7 + tw, pk2);          /* tail */
	tri_fill(x - f * 5, cy - 7, x + f * 4, cy - 8, x - f * 3, cy - 14, pk2);                  /* fin */
	ellipse_fill(x, cy, 13, 9, pk1);
	ellipse_fill(x + f * 1, cy + 4, 9, 4, K_BELLY);
	filla(x - 5, cy - 6, 6, 2, C_WHITE, 110);
	for (int k = -1; k <= 1; k++) pxa(x - f * 3 + k * 3, cy - 1 + (k & 1), K_BELLY, 140);          /* little scales */
	ellipse_fill(x - f * 2, cy + 3, 3, 2 + wave(now, 400, 1), pk2);                         /* side fin */
	keye(x + f * 6, cy - 2, 2, p->m, C_INK);
	ANC(x + f * 2, cy - 9, x + f * 6, cy - 2, 0, x + f * 9, cy + 5, 3, f);
	filla(x + f * 6 - 2, cy + 2, 4, 2, C_PINK, 210);
	int mx = x + f * 12;
	if (p->m.eat && (now / 160) % 2) circle_fill(mx, cy + 1, 1, C_INK);
	else if (p->m.talk || p->act == A_SPECIAL) circle(mx, cy + 1, 1, C_INK, 256);
	else { px(mx, cy, C_INK); px(mx - f, cy + 1, C_INK); }
	if (p->act == A_SPECIAL && dt < 2600) {                              /* bubble with a heart */
		int by = cy - (int)dt * 22 / 1000, bx = mx + f * 3 + wave(dt, 900, 2), r = 4 + (int)imin(3, (int)dt / 500);
		circle(bx, by, r, K_BELLY, 220); pxa(bx - r / 2, by - r / 2, C_WHITE, 200);
		heart_px(bx - 2, by - 2, C_PINK, 255);
	}
	if (p->act == A_EAT)                                                  /* food flakes falling */
		for (int k = 0; k < 4; k++) { int fy = WORLD_Y0 + 4 + (int)((dt / 18 + (uint32_t)k * 23) % 60); fill(x + f * 14 + k * 3 - 4, fy, 2, 1, K_CARROT); }
}

static void PD(2) draw_isaac(pose_t *p) {
	int x = p->x, gy = p->y, f = p->f; uint32_t now = p->now, dt = p->dt;
	int step = p->act == A_WALK ? (int)((now / 180) % 2) : 0;
	mood_t m = p->m;
	shadow(x, gy + 1, 12);
	fill(x - 5, gy - 7 + step, 3, 6 - step, HEXC(0x3a3f4a)); fill(x + 2, gy - 7 + !step * (p->act == A_WALK), 3, 6, HEXC(0x3a3f4a));
	fill(x - 6, gy - 2, 5, 2, C_INK); fill(x + 1, gy - 2, 5, 2, C_INK);
	rrect_fill(x - 9, gy - 21, 18, 15, 5, pk1);                                        /* blue coat */
	px(x, gy - 13, K_GOLD); px(x, gy - 10, K_GOLD);
	tri_fill(x - 3, gy - 21, x + 3, gy - 21, x, gy - 16, C_WHITE);                         /* scarf */
	rrect_fill(x - 12, gy - 19, 4, 9, 2, pk1); rrect_fill(x + 8, gy - 19, 4, 9, 2, pk1);
	for (int s = -1; s <= 1; s += 2)                                                      /* wig: side curls */
		for (int k = 0; k < 3; k++) { circle_fill(x + s * 11, gy - 36 + k * 6, 4, K_WHITE); circle(x + s * 11, gy - 36 + k * 6, 4, K_SHADE, 160); }
	circle_fill(x, gy - 31, 10, K_SKIN);
	for (int k = -1; k <= 1; k++) { circle_fill(x + k * 6, gy - 41 + iabs(k), 5, K_WHITE); circle(x + k * 6, gy - 41 + iabs(k), 5, K_SHADE, 140); }
	if (p->act == A_SPECIAL && dt >= 900 && dt < 1500) m.wow = 1;
	if (p->act == A_SPECIAL && dt >= 1500) m.happy = 1;
	if (p->act == A_PLAY) { m.happy = 0; }
	kface(x + f, gy - 30, 4, 2, m, now, C_INK, 1);
	ANC(x, gy - 46, x + f, gy - 30, 4, x, gy - 20, 7, 0);
	if (p->act == A_PLAY) {                                                                /* reading a book */
		fill(x - 7, gy - 19, 14, 9, K_ACCENT2); vline(x, gy - 19, 9, C_TEXT); hline(x - 6, gy - 18, 5, C_TEXT); hline(x + 1, gy - 18, 5, C_TEXT);
	} else if (p->act == A_EAT) {                                                          /* eating an apple */
		int r = 3 - (int)imin(2, (int)dt / 1000);
		circle_fill(x + f * 8, gy - 16, r, K_APPLE); px(x + f * 8, gy - 16 - r - 1, K_LEAF);
	} else if (p->act == A_SPECIAL) {                                                      /* eureka! */
		int ay = dt < 900 ? gy - 82 + (int)dt * 36 / 900 : gy - 46 + (int)imin(14, (int)(dt - 900) / 40);
		int ax = dt < 900 ? x : x + f * (int)imin(16, (int)(dt - 900) / 25);
		circle_fill(ax, ay, 3, K_APPLE); px(ax, ay - 4, K_LEAF); px(ax + 1, ay - 4, K_LEAF);
		if (dt >= 900 && dt < 2200)
			for (int k = 0; k < 3; k++) { int a = phase(now, 900) + k * 120; star_px(x + icos(a) * 13 / 1024, gy - 46 + isin(a) * 4 / 1024, K_GOLD, 255, 1); }
		if (dt >= 1500) {                                                                  /* light bulb */
			int by = gy - 60;
			circle_fill(x, by, 4, K_GOLD); fill(x - 2, by + 4, 5, 3, C_LINE2);
			if ((now / 200) % 2) for (int a = 200; a <= 340; a += 35) pxa(x + icos(a) * 8 / 1024, by + isin(a) * 8 / 1024, K_GOLD, 255);
		}
	}
}

static void PD(3) draw_mochi(pose_t *p) {
	int x = p->x, gy = p->y, f = p->f; uint32_t now = p->now, dt = p->dt;
	int bob = 0;
	if (p->act == A_WALK) bob = -iabs(wave(now, 520, 7));
	if (p->act == A_SPECIAL) bob = -iabs(wave(dt, 700, 18));
	if (p->act == A_PLAY) bob = -iabs(wave(dt, 560, 10));
	if (p->act == A_HAPPY && dt < 1600) bob = -iabs(wave(dt, 450, 6));
	int squish = (bob == 0 && p->act != A_NAP) ? wave(now, 1500, 1) : 0;
	shadow(x, gy + 1, 11 + bob / 3);
	ellipse_fill(x - 6, gy - 1, 4, 2, pk2); ellipse_fill(x + 6, gy - 1, 4, 2, pk2);
	circle_fill(x - f * 11, gy - 9 + bob, 4, pk1);                                   /* little tail */
	ellipse_fill(x, gy - 10 + bob, 11, 9 + squish, pk1);
	int hy = gy - 27 + bob;
	if (p->act == A_NAP) {                                                                /* floppy ears */
		rrect_fill(x - 17, hy - 6, 11, 5, 2, pk1); rrect_fill(x - 16, hy - 5, 8, 3, 1, K_EAR);
		rrect_fill(x + 6, hy - 6, 11, 5, 2, pk1); rrect_fill(x + 8, hy - 5, 8, 3, 1, K_EAR);
	} else {
		int w = wave(now, 1900, 1), w2 = (p->act == A_HAPPY || p->m.talk) ? wave(now, 300, 1) : 0;
		rrect_fill(x - 9 + w, hy - 24, 6, 18, 3, pk1); rrect_fill(x - 8 + w, hy - 21, 4, 12, 2, K_EAR);
		rrect_fill(x + 3 - w + w2, hy - 24 + iabs(w2), 6, 18, 3, pk1); rrect_fill(x + 4 - w + w2, hy - 21 + iabs(w2), 4, 12, 2, K_EAR);
	}
	circle_fill(x, hy, 11, pk1);
	ellipse_fill(x - 4, gy - 6 + bob, 2, 2, pk2); ellipse_fill(x + 4, gy - 6 + bob, 2, 2, pk2);
	kface(x + f, hy, 5, 2, p->m, now, C_INK, 1);
	ANC(x, hy - 11, x + f, hy, 5, x, hy + 10, 7, 0);
	px(x + f, hy + 3, K_EAR);                                                             /* little nose */
	if (p->act == A_EAT) {                                                                /* carrot */
		int len = 9 - (int)imin(6, (int)dt / 450);
		tri_fill(x + f * 6, gy - 16 + bob, x + f * 6, gy - 12 + bob, x + f * (6 + len), gy - 14 + bob, K_CARROT);
		px(x + f * 5, gy - 16 + bob, K_LEAF); px(x + f * 4, gy - 17 + bob, K_LEAF);
	}
	if (p->act == A_SPECIAL && bob < -14) star_px(x + f * 14, hy - 8, K_GOLD, 255, 1);
}

static void PD(4) draw_axi(pose_t *p) {
	int x = p->x, gy = p->y; uint32_t now = p->now, dt = p->dt;
	int bob = p->act == A_NAP ? wave(now, 2600, 1) : wave(now, 1700, 2);
	if (p->act == A_HAPPY && dt < 1500) bob = -iabs(wave(dt, 500, 5));
	int cy = gy - 24 + bob;
	if (p->act == A_SPECIAL) {                                            /* lidar sweep */
		int sweep = 180 + (int)imin(180, (int)dt * 180 / 1300), px0 = 0, py0 = 0, ox = 64, oy = 142;
		if (sweep < 360) for (int r = 18; r < 70; r += 2) pxa(ox + icos(sweep) * r / 1024, oy + isin(sweep) * r / 1024, K_ACCENT, 150 - r);
		for (int i = 0; i < 40; i++) {
			int a = 180 + (i * 2 + 1) * 180 / 80;
			if (a > sweep) break;
			int age = (int)dt - (a - 180) * 1300 / 180, fade = 255 - age / 7;
			if (fade < 40) fade = 40;
			if (dt > 2400) fade = fade * imax(0, 2900 - (int)dt) / 500;
			if (fade <= 0) continue;
			int lx = ox + icos(a) * lidar_dist[i] / 1024, ly = oy + isin(a) * lidar_dist[i] / 1024;
			if (i) for (int k = 1; k < 4; k++) pxa(px0 + (lx - px0) * k / 4, py0 + (ly - py0) * k / 4, K_ACCENT, fade / 4);
			filla(lx - 1, ly - 1, 2, 2, K_ACCENT, fade);
			px0 = lx; py0 = ly;
		}
	}
	shadow(x, gy + 1, 15 - iabs(bob));
	rrect_fill(x - 16, cy + 15, 11, 7, 3, pk2); rrect_fill(x + 5, cy + 15, 11, 7, 3, pk2);
	int wv = (p->act == A_HAPPY || p->act == A_PLAY) ? ((now / 150) % 2 ? -3 : 0) : 0;
	rrect_fill(x - 25, cy - 3 + wv, 5, 11, 2, pk2); rrect_fill(x + 20, cy - 3 - wv, 5, 11, 2, pk2);
	vline(x, cy - 23, 6, pk2);
	circle_fill(x, cy - 25, 2, p->act == A_NAP ? C_DIM : ((now / 700) % 2 ? K_ACCENT : pk1));
	if (p->act == A_SPECIAL && dt < 2400) for (int k = 0; k < 3; k++) { int r = (int)((dt + (uint32_t)k * 260) % 780) / 26 + 3; circle(x, cy - 25, r, K_ACCENT, 200 - r * 6); }
	rrect_fill(x - 21, cy - 17, 42, 34, 9, C_PANEL2);
	rrect(x - 21, cy - 17, 42, 34, 9, p->act == A_NAP ? pk2 : pk1);
	rrect_fill(x - 15, cy - 12, 30, 19, 5, C_BG); rrect(x - 15, cy - 12, 30, 19, 5, C_LINE);
	mood_t m = p->m;
	kface(x, cy - 4, 7, 2, m, now, K_ACCENT, 1);
	ANC(x, cy - 17, x, cy - 4, 7, x, cy + 13, 15, 0);                       /* cyan eyes on the visor */
	uint16_t led = p->act == A_EAT ? ((now / 300) % 2 ? K_ACCENT : C_PANEL2) : pk1;
	fill(x - 4, cy + 10, 2, 2, led); fill(x + 3, cy + 10, 2, 2, C_DIM);
	if (p->act == A_EAT) {                                              /* charging: a battery filling up */
		int lv = (int)imin(8, (int)dt / 300);
		rect(x + 24, cy - 14, 6, 11, C_TEXT); fill(x + 26, cy - 15, 2, 1, C_TEXT); fill(x + 25, cy - 4 - lv, 4, lv, K_ACCENT);
	}
	if (p->act == A_PLAY && (now / 250) % 2) { px(x - 8, cy - 30, K_ACCENT); px(x + 9, cy - 32, pk1); px(x + 2, cy - 34, K_ACCENT); }
}

/* 360° SLAM: rays from the LiDAR to the walls of the room and the box */
static int PD(5) ray_len(int cx, int cy, int a) {
	int c = icos(a), s = isin(a), t = 4000;
	if (c > 8) t = imin(t, (124 - cx) * 1024 / c); else if (c < -8) t = imin(t, (3 - cx) * 1024 / c);
	if (s > 8) t = imin(t, (140 - cy) * 1024 / s); else if (s < -8) t = imin(t, (WORLD_Y0 + 4 - cy) * 1024 / s);
	if (iabs(c) > 8 && iabs(s) > 8) {                                    /* caja [104,118]x[126,140] */
		int tx1 = (104 - cx) * 1024 / c, tx2 = (118 - cx) * 1024 / c, ty1 = (126 - cy) * 1024 / s, ty2 = (140 - cy) * 1024 / s;
		int tmin = imax(imin(tx1, tx2), imin(ty1, ty2)), tmax = imin(imax(tx1, tx2), imax(ty1, ty2));
		if (tmax >= tmin && tmin > 0) t = imin(t, tmin);
	}
	return t;
}
static void PD(5) slam_draw(int cx, int cy, uint32_t dt) {
	int sweep = (int)dt * 360 / 1500, px0 = 0, py0 = 0;
	for (int a = 0; a < 360; a += 5) {
		if (a > sweep) break;
		int age = (int)dt - a * 1500 / 360, fade = 255 - age / 9;
		if (fade < 70) fade = 70;
		if (dt > 2900) fade = fade * imax(0, 3400 - (int)dt) / 500;
		if (fade <= 0) continue;
		int t = ray_len(cx, cy, a), x = cx + icos(a) * t / 1024, y = cy + isin(a) * t / 1024;
		if (a && iabs(x - px0) + iabs(y - py0) < 24)
			for (int k = 1; k < 4; k++) pxa(px0 + (x - px0) * k / 4, py0 + (y - py0) * k / 4, K_ACCENT, fade / 3);
		filla(x - 1, y - 1, 2, 2, K_ACCENT, fade);
		px0 = x; py0 = y;
	}
	if (sweep < 360) {                                                    /* rotating beam */
		int t = ray_len(cx, cy, sweep);
		for (int r = 6; r < t; r += 3) pxa(cx + icos(sweep) * r / 1024, cy + isin(sweep) * r / 1024, K_ACCENT, 120);
	}
}

static void PD(5) wheel(int cx, int cy, int r, int rot, uint16_t tire) {
	circle_fill(cx, cy, r, tire);
	circle(cx, cy, r, C_LINE2, 256);
	for (int k = 0; k < 2; k++) {
		int a = rot + k * 90, dx = icos(a) * (r - 2) / 1024, dy = isin(a) * (r - 2) / 1024;
		line(cx - dx, cy - dy, cx + dx, cy + dy, C_LINE2);
	}
	circle_fill(cx, cy, 1, C_DIM);
}

static void PD(5) draw_axioma(pose_t *p) {                           /* mini Axioma: 4WD rover with a LiDAR */
	int x = p->x, gy = p->y, f = p->f; uint32_t now = p->now, dt = p->dt;
	int moving = p->act == A_WALK || p->act == A_PLAY;
	int rot = moving ? phase(now, 700) * f : 0;
	int bob = moving ? (int)((now / 120) % 2) : 0;
	if (p->act == A_HAPPY && dt < 1500) bob = -iabs(wave(dt, 450, 4));
	int cy = gy - 15 + bob, lx = x - f * 2, ly = cy - 15;
	if (p->act == A_PLAY && p->tx != x) {                                 /* Nav2: path and goal */
		for (int xx = x + f * 22; f > 0 ? xx < p->tx : xx > p->tx; xx += f * 4) fill(xx, gy - 2, 2, 1, K_ACCENT);
		vline(p->tx, gy - 15, 15, C_TEXT); tri_fill(p->tx, gy - 15, p->tx + 7, gy - 12, p->tx, gy - 9, K_ACCENT);
	}
	if (p->act == A_SPECIAL) slam_draw(lx, ly + 3, dt);
	shadow(x, gy + 1, 20);
	wheel(x - 10, gy - 8, 6, rot, HEXC(0x17191e)); wheel(x + 16, gy - 8, 6, rot, HEXC(0x17191e));   /* wheels on the far side */
	rrect_fill(x - 21, cy - 7, 42, 13, 4, C_PANEL2);                       /* chassis */
	rrect(x - 21, cy - 7, 42, 13, 4, pk1);
	hline(x - 17, cy + 2, 34, pk2);
	for (int k = 0; k < 3; k++) for (int j = 0; j < 3; j++) px(x - f * 14 + k * 2 - 2, cy - 4 + j * 2, pk1);   /* 3x3 dots */
	wheel(x - 13, gy - 6, 6, rot, HEXC(0x2a2d33)); wheel(x + 13, gy - 6, 6, rot, HEXC(0x2a2d33));
	rrect_fill(x - 15, cy - 10, 30, 4, 2, C_LINE2);                        /* platform */
	rrect_fill(lx - 5, ly, 11, 6, 2, HEXC(0x2a2d33)); hline(lx - 4, ly, 9, C_LINE2);   /* LiDAR */
	if (p->act != A_NAP) {
		int a = phase(now, p->act == A_SPECIAL ? 300 : 900), dx = icos(a) * 4 / 1024;
		px(lx + dx, ly + 3, K_ACCENT); pxa(lx + dx - 1, ly + 3, K_ACCENT, 120); pxa(lx + dx + 1, ly + 3, K_ACCENT, 120);
	}
	int fx = x + f * 12, fy = cy - 2;                                       /* little screen with a face */
	rrect_fill(fx - 6, fy - 4, 12, 9, 2, C_BG); rrect(fx - 6, fy - 4, 12, 9, 2, C_LINE);
	kface(fx, fy - 1, 3, 1, p->m, now, K_ACCENT, 1);
	ANC(lx, ly, fx, fy - 1, 3, x, cy - 8, 14, 0);
	px(x + f * 20, cy - 3, K_GOLD); px(x + f * 20, cy - 2, K_GOLD);       /* headlight */
	if (p->act == A_EAT) {                                                  /* charging */
		int lv = (int)imin(9, (int)dt / 300), bx = x - 5, by = ly - 16;
		rect(bx, by, 11, 7, C_TEXT); fill(bx + 11, by + 2, 1, 3, C_TEXT); fill(bx + 1, by + 1, lv, 5, K_ACCENT);
		if ((now / 300) % 2) { line(bx + 6, by - 4, bx + 4, by - 1, K_GOLD); line(bx + 4, by - 1, bx + 7, by - 1, K_GOLD); }
	}
}

static void PD(6) draw_miso(pose_t *p) {
	int x = p->x, gy = p->y, f = p->f; uint32_t now = p->now, dt = p->dt;
	int nap = p->act == A_NAP, bob = p->act == A_WALK ? -iabs(wave(now, 400, 2)) : 0;
	if (p->act == A_HAPPY && dt < 1600) bob = -iabs(wave(dt, 500, 4));
	shadow(x, gy + 1, 13);
	for (int k = 0; k < 10; k++) {                                       /* wagging tail */
		int tx = x - f * (10 + k), ty = gy - 5 - k * 2 + wave(now + (uint32_t)k * 70, nap ? 3000 : 1500, 2);
		if (nap) { tx = x - f * 10 + f * (k * 2) - f * 4; ty = gy - 2 - (k > 6 ? k - 6 : 0); }
		circle_fill(tx, ty + bob, 2, k > 7 ? pk2 : pk1);
	}
	ellipse_fill(x, gy - 8 + bob + nap * 2, 12 + nap * 2, 8 - nap * 2, pk1);
	hline(x - 3, gy - 15 + bob, 3, pk2); hline(x + 1, gy - 14 + bob, 3, pk2);           /* stripes */
	if (!nap) { ellipse_fill(x - 6, gy - 1, 3, 2, pk1); ellipse_fill(x + 6, gy - 1, 3, 2, pk1); }
	int hx = x + f * (nap ? 7 : 2), hy = gy - (nap ? 15 : 24) + bob;
	tri_fill(hx - 11, hy - 4, hx - 9, hy - 16, hx - 3, hy - 9, pk1); tri_fill(hx - 9, hy - 6, hx - 8, hy - 13, hx - 5, hy - 9, K_EAR);
	tri_fill(hx + 11, hy - 4, hx + 9, hy - 16, hx + 3, hy - 9, pk1); tri_fill(hx + 9, hy - 6, hx + 8, hy - 13, hx + 5, hy - 9, K_EAR);
	ellipse_fill(hx, hy, 12, 10, pk1);
	hline(hx - 1, hy - 9, 3, pk2); hline(hx - 1, hy - 7, 3, pk2);
	kface(hx, hy - 1, 5, 2, p->m, now, C_INK, 1);
	ANC(hx, hy - 10, hx, hy - 1, 5, hx, hy + 9, 8, 0);
	for (int s = -1; s <= 1; s += 2) {                                   /* whiskers */
		line(hx + s * 8, hy + 2, hx + s * 14, hy + 1, pk2); line(hx + s * 8, hy + 4, hx + s * 14, hy + 5, pk2);
	}
	if (p->act == A_PLAY) {                                              /* ball of yarn */
		int bx = x + f * (18 + wave(now, 900, 5)), by = gy - 4;
		circle_fill(bx, by, 4, C_PINK); line(bx - 3, by - 1, bx + 3, by + 1, HEXC(0xd9668c)); line(bx - 1, by - 3, bx + 1, by + 3, HEXC(0xd9668c));
	} else if (p->act == A_EAT) {                                        /* fish biscuit */
		int n = 3 - (int)imin(2, (int)dt / 1000);
		for (int k = 0; k < n; k++) { ellipse_fill(x + f * (14 + k * 6), gy - 2, 2, 1, K_GOLD); px(x + f * (16 + k * 6), gy - 2, K_GOLD); }
	} else if (p->act == A_SPECIAL && (now / 120) % 2) {                 /* purring */
		text(hx + f * 13 - 6, hy - 18, "prr", 1, C_MUTED);
	}
}

static void PD(7) draw_toby(pose_t *p) {
	int x = p->x, gy = p->y, f = p->f; uint32_t now = p->now, dt = p->dt;
	int nap = p->act == A_NAP, run = p->act == A_WALK || p->act == A_PLAY;
	int bob = run ? -iabs(wave(now, 360, 3)) : 0;
	if (p->act == A_HAPPY && dt < 1600) bob = -iabs(wave(dt, 450, 5));
	shadow(x, gy + 1, 13);
	int wag = nap ? 0 : wave(now, (p->act == A_HAPPY || p->act == A_SPECIAL) ? 160 : 420, 40);   /* little tail */
	int ta = 60 + wag, tx0 = x - f * 11, ty0 = gy - 12 + bob;
	line2(tx0, ty0, tx0 - f * icos(ta) * 8 / 1024, ty0 - isin(ta) * 8 / 1024, pk2);
	ellipse_fill(x, gy - 10 + bob + nap * 3, 12 + nap * 2, 8 - nap * 2, pk1);
	ellipse_fill(x - f * 4, gy - 12 + bob + nap * 3, 4, 3, pk2);
	if (!nap) {
		int l = run ? (int)((now / 140) % 2) : 0;
		fill(x - 8, gy - 5 + bob, 3, 5 - bob - l, pk1); fill(x - 3, gy - 5 + bob, 3, 5 - bob, pk1);
		fill(x + 3, gy - 5 + bob, 3, 5 - bob - !l * run, pk1); fill(x + 7, gy - 5 + bob, 3, 5 - bob, pk1);
	}
	int hx = x + f * (nap ? 9 : 4), hy = gy - (nap ? 12 : 24) + bob;
	int ew = (p->act == A_HAPPY || run) ? wave(now, 300, 2) : 0;
	ellipse_fill(hx - 10, hy + 1 + ew, 3, 6, pk2); ellipse_fill(hx + 10, hy + 1 - ew, 3, 6, pk2);   /* ears */
	circle_fill(hx, hy, 10, pk1);
	hline(hx - 7, hy + 9, 15, K_ACCENT2); hline(hx - 6, hy + 10, 13, K_ACCENT2); px(hx, hy + 11, K_GOLD);   /* blue collar */
	ellipse_fill(hx + f * 2, hy + 4, 5, 3, HEXC(0xfaeedd));                                              /* snout */
	ellipse_fill(hx + f * 3, hy + 2, 2, 1, C_INK);
	kface(hx, hy - 2, 4, 2, p->m, now, C_INK, 0);
	ANC(hx, hy - 10, hx, hy - 2, 4, hx, hy + 9, 8, 0);
	if (p->m.happy || p->act == A_PLAY || p->m.talk) fill(hx + f * 2, hy + 7, 3, 3, C_PINK);           /* little tongue */
	if (p->act == A_EAT) {                                                                              /* bone */
		int bx = hx + f * 8, by = hy + 6;
		fill(bx - 4, by, 9, 2, K_WHITE); circle_fill(bx - 4, by, 1, K_WHITE); circle_fill(bx - 4, by + 2, 1, K_WHITE); circle_fill(bx + 4, by, 1, K_WHITE); circle_fill(bx + 4, by + 2, 1, K_WHITE);
	}
	if (p->act == A_PLAY) {                                                                             /* ball */
		int bx = x + f * 22, by = gy - 4 - iabs(wave(now, 700, 14));
		circle_fill(bx, by, 3, HEXC(0xb5e36b)); px(bx - 1, by - 1, C_WHITE);
	}
	if (p->act == A_SPECIAL && (now / 300) % 2) text(hx + f * 12 - 10, hy - 16, "guau!", 1, C_TEXT);
}

static void PS(8) scene_term(uint32_t now) {                         /* CLAUDITO: terminal window */
	fill(0, WORLD_Y0, UI_W, UI_H - WORLD_Y0, C_BG);
	rrect_fill(6, 52, 116, 60, 4, C_PANEL); rrect(6, 52, 116, 60, 4, C_LINE2);
	fill(7, 53, 114, 7, C_PANEL2);
	circle_fill(12, 56, 1, K_DIFF_D); circle_fill(17, 56, 1, K_GOLD); circle_fill(22, 56, 1, K_DIFF_A);
	if (evil_on == 1) {                                              /* hacked terminal */
		text(30, 53, "root@axioma#", 1, K_RED);
		static const char glyphs[] = "01{}<>#$%&*";
		for (int k = 0; k < 16; k++) {
			int cx = 10 + (k * 37) % 106, cy = 62 + (int)((now / 110 + (uint32_t)k * 13) % 40);
			text_char(cx, cy, glyphs[(k + now / 200) % 11], 1, k % 3 ? K_DIFF_A : K_RED);
		}
		int pct = (int)imin(100, imax(0, (int)(now - evil_t0) - 800) / 38);
		text(10, 103, "hack", 1, K_RED);
		rect(36, 103, 54, 7, K_RED); fill(38, 105, pct / 2, 3, K_RED);
		char b[6]; fmt_u(b, (unsigned)pct, 1); int n = 0; while (b[n]) n++; b[n] = '%'; b[n + 1] = 0;
		text(94, 103, b, 1, K_RED);
		ground(140, K_EVIL2, C_PANEL);
		return;
	}
	text(30, 53, "~/axioma", 1, C_DIM);
	static const uint8_t ind[6] = {0, 6, 12, 12, 6, 0}, len[6] = {40, 52, 30, 46, 22, 14};
	int scroll = (int)((now / 900) % 6);
	for (int k = 0; k < 5; k++) {
		int i = (k + scroll) % 6, y = 64 + k * 8;
		uint16_t c = i == 2 ? K_DIFF_A : i == 3 ? K_DIFF_D : C_DIM;
		text_char(10, y - 2, i == 2 ? '+' : i == 3 ? '-' : ' ', 1, c);
		hline(18 + ind[i], y + 1, len[i], c); hline(18 + ind[i] + len[i] + 4, y + 1, 10, i < 2 ? K_ACCENT2 : C_LINE2);
	}
	text(10, 103, ">", 1, K_CORAL);
	if ((now / 450) % 2) fill(18, 103, 5, 8, C_TEXT);
	ground(140, C_LINE2, C_PANEL);
}

static void PD(8) twinkle(int x, int y, int r, uint16_t c) {               /* 4-point sparkle */
	vline(x, y - r, 2 * r + 1, c); hline(x - r, y, 2 * r + 1, c);
	if (r > 2) { px(x - 1, y - 1, c); px(x + 1, y - 1, c); px(x - 1, y + 1, c); px(x + 1, y + 1, c); }
}

static void PD(8) draw_claudito(pose_t *p) {                         /* original design: a tiny terminal-window buddy */
	int x = p->x, gy = p->y, f = p->f; uint32_t now = p->now, dt = p->dt;
	int hop = 0;
	if (p->act == A_WALK) hop = -iabs(wave(now, 560, 5));
	if (p->act == A_HAPPY && dt < 1600) hop = -iabs(wave(dt, 480, 7));
	int sq = p->act == A_NAP ? 3 : wave(now, 1500, 1), w = 30 + sq, h = 26 - sq, top = gy - 4 - h + hop;
	shadow(x, gy + 1, 14);
	fill(x - 9, gy - 5 + hop / 2, 5, 5, pk2); fill(x + 4, gy - 5 + hop / 2, 5, 5, pk2);       /* little feet */
	int arm = (p->act == A_HAPPY || p->act == A_PLAY) ? ((now / 150) % 2 ? -2 : 1) : 0;
	rrect_fill(x - w / 2 - 4, top + 11 + arm, 5, 7, 2, pk2); rrect_fill(x + w / 2 - 1, top + 11 - arm, 5, 7, 2, pk2);
	int evil = evil_on == 1 && now - evil_t0 > 450;
	ANC(x, top, x + f, top + 10, 6, x, top + h - 7, w / 2 - 3, 0);
	if (evil) {                                                        /* muahaha! */
		rrect_fill(x - w / 2, top, w, h, 8, K_EVIL);
		rrect(x - w / 2, top, w, h, 8, K_EVIL2);
		tri_fill(x - 10, top + 2, x - 13, top - 6, x - 5, top, K_EVIL2);     /* little horns */
		tri_fill(x + 10, top + 2, x + 13, top - 6, x + 5, top, K_EVIL2);
		int ey = top + 9;
		for (int sd = -1; sd <= 1; sd += 2) {
			int ex = x + f + sd * 6;
			line(ex - 3 * sd, ey - 4, ex + 2 * sd, ey - 2, C_INK);          /* angry eyebrows */
			fill(ex - 1, ey - 1, 3, 3, K_RED); px(ex, ey - 1, C_WHITE);
			if ((now / 120) % 2) { pxa(ex - 2, ey, K_RED, 140); pxa(ex + 2, ey, K_RED, 140); }
		}
		int my = top + 15;                                               /* toothy grin */
		hline(x + f - 5, my, 11, C_INK); hline(x + f - 4, my + 3, 9, C_INK);
		vline(x + f - 5, my, 3, C_INK); vline(x + f + 5, my, 3, C_INK);
		for (int k = -3; k <= 3; k += 2) { px(x + f + k, my + 1, C_WHITE); px(x + f + k, my + 2, C_WHITE); }
		text_char(x + f * 16, top - 10, (now / 140) % 2 ? 'x' : '+', 1, K_RED);
		return;
	}
	rrect_fill(x - w / 2, top, w, h, 8, pk1);
	rrect(x - w / 2, top, w, h, 8, pk2);
	filla(x - w / 2 + 4, top + 3, 6, 3, C_WHITE, 120);
	int tw = p->act == A_NAP ? 1 : 2 + (int)((now / 300) % 3) % 2;               /* spark on top */
	twinkle(x, top - 5, tw, p->act == A_NAP ? C_DIM : ((now / 600) % 2 ? K_GOLD : C_WHITE));
	kface(x + f, top + 10, 6, 2, p->m, now, C_INK, 1);
	if (p->act == A_SPECIAL) {                                         /* thinking: spinner */
		static const char spin[4] = {'*', '+', 'x', '+'};
		text_char(x + f * 16, top - 10, spin[(now / 160) % 4], 1, pk1);
		for (int k = 0; k < 3; k++) if ((int)((now / 250) % 4) > k) px(x + f * 22 + k * 3, top - 4, C_MUTED);
	} else if (p->act == A_PLAY) {                                     /* writing a diff */
		fill(x - 12, gy - 4, 24, 4, C_LINE2);
		for (int k = 0; k < 6; k++) if ((now / 90 + (uint32_t)k * 3) % 5 == 0) fill(x - 11 + k * 4, gy - 3, 3, 2, C_DIM);
		for (int k = 0; k < 2; k++) {
			uint32_t a = (now + (uint32_t)k * 600) % 1200;
			int y = top - 4 - (int)a / 60, t = 255 - (int)a / 5;
			text_char(x - 14 + k * 22, y, k ? '-' : '+', 1, mix(C_BG, k ? K_DIFF_D : K_DIFF_A, t));
		}
	} else if (p->act == A_EAT) {                                      /* tokens */
		for (int k = 0; k < 3; k++) {
			int tx = x + f * (26 - (int)((dt / 15 + (uint32_t)k * 20) % 60) / 4), ty = top + 14 + k % 2;
			if (iabs(tx - x) > 6) { circle_fill(tx, ty, 2, K_GOLD); px(tx, ty, pk2); }
		}
	}
}

/* CHIGÜIRO (Colombian plains capybara): chestnut barrel body, big wide-snouted head, round little ears and its yellow
 * bird on top. Special: joropo dance steps with music notes; play: splashes in the stream; eats grass. */
static void PD(9) chig_note(int x, int y, uint16_t c) { circle_fill(x, y, 1, c); vline(x + 1, y - 5, 5, c); hline(x + 2, y - 5, 2, c); }
static void PD(9) draw_chiguiro(pose_t *p) {
	int x = p->x, gy = p->y, f = p->f; uint32_t now = p->now, dt = p->dt;
	int nap = p->act == A_NAP, run = p->act == A_WALK || p->act == A_PLAY, jor = p->act == A_SPECIAL;
	int bob = run ? -iabs(wave(now, 440, 2)) : jor ? -iabs(wave(dt, 300, 3)) : 0;
	if (p->act == A_HAPPY && dt < 1600) bob = -iabs(wave(dt, 450, 4));
	shadow(x, gy + 1, 15);
	if (!nap) {                                                          /* little legs (stomping during the joropo) */
		int mv = run || jor, l = mv ? (int)(now / (jor ? 150u : 130u) % 2) : 0;
		fill(x - 11, gy - 5 + bob, 4, 5 - bob - l * 2, pk2); fill(x - 5, gy - 5 + bob, 4, 5 - bob - (!l && mv) * 2, pk2);
		fill(x + 2, gy - 5 + bob, 4, 5 - bob - l * 2, pk2); fill(x + 8, gy - 5 + bob, 4, 5 - bob - (!l && mv) * 2, pk2);
	}
	ellipse_fill(x - f * 2, gy - 11 + bob + nap * 3, 16, 9 - nap * 2, pk1);                          /* little barrel */
	ellipse_fill(x - f * 6, gy - 16 + bob + nap * 3, 6, 2, mix(pk1, C_WHITE, 50));                    /* shine on its back */
	int hx = x + f * (nap ? 11 : 9), hy = gy - (nap ? 13 : 21) + bob;
	circle_fill(hx - 7, hy - 8, 3, pk2); circle_fill(hx + 7, hy - 8, 3, pk2);                         /* little ears */
	rrect_fill(hx - 10, hy - 9, 21, 18, 7, pk1);                                                      /* big head */
	rrect_fill(hx - 8 + f * 2, hy + 1, 17, 8, 4, pk2);                                                /* wide snout */
	fill(hx + f * 2 - 4, hy + 3, 2, 2, K_SNOUT); fill(hx + f * 2 + 3, hy + 3, 2, 2, K_SNOUT);         /* little nose */
	kface(hx, hy - 3, 4, 2, p->m, now, C_INK, 0);
	ANC(hx, hy - 9, hx, hy - 3, 4, hx, hy + 9, 9, 0);
	if (p->m.happy || p->m.talk) hline(hx + f * 2 - 2, hy + 6, 4, K_SNOUT);                           /* smile */
	if (nap || p->act == A_HAPPY || jor || (p->act == A_IDLE && now / 5000 % 3 != 0)) {               /* its little bird */
		int bx = hx - f * 3, by = hy - 12 - ((jor || p->act == A_HAPPY) ? iabs(wave(now, 380, 3)) : 0);
		ellipse_fill(bx, by, 3, 2, K_GOLD); circle_fill(bx + f * 2, by - 2, 2, K_GOLD);
		px(bx + f * 3, by - 3, C_INK); px(bx + f * 4, by - 2, K_CARROT); px(bx - f * 3, by - 1, K_CARROT);
	}
	if (p->act == A_EAT) {                                               /* grass */
		int len = 7 - imin(5, (int)dt / 500);
		for (int k = -1; k <= 1; k++) line(hx + f * 9, hy + 7 + k, hx + f * (9 + len), hy + 4 + k * 2, K_LEAF);
	}
	if (p->act == A_PLAY)                                                /* splashing: droplets */
		for (int k = 0; k < 4; k++) {
			int t = (int)((now + (uint32_t)k * 170) % 680), dx = (k - 2) * 7 + (k % 2 ? 2 : -2), dy = -(t * (680 - t)) / 11560;
			px(x + dx, gy - 2 + dy, K_ACCENT); px(x + dx + 1, gy - 2 + dy, K_BELLY);
		}
	if (jor)                                                             /* notes from the llanera harp */
		for (int k = 0; k < 2; k++) {
			int a = (int)((dt + (uint32_t)k * 500) % 1000);
			chig_note(hx + f * (14 + k * 6), hy - 6 - a / 60, mix(C_BG, K_GOLD, 255 - a / 4));
		}
}
/* CUY (guinea pig from Pasto): cream ball with orange and brown patches, petal ears and whiskers. Special: "popcorn"
 * (happy little hops, cui!); play: scampers around; eats alfalfa. Its Pasto-style phrases are in pets/home.h. */
static void PD(10) draw_cuy(pose_t *p) {
	int x = p->x, gy = p->y, f = p->f; uint32_t now = p->now, dt = p->dt;
	int nap = p->act == A_NAP, run = p->act == A_WALK || p->act == A_PLAY, pop = p->act == A_SPECIAL;
	int bob = run ? -iabs(wave(now, 240, 2)) : pop ? -iabs(wave(dt, 560, 13)) : 0;
	if (p->act == A_HAPPY && dt < 1600) bob = -iabs(wave(dt, 420, 5));
	int sq = nap ? 2 : 0;
	shadow(x, gy + 1, 12 + bob / 4);
	if (!nap) {                                                          /* little feet */
		int l = run ? (int)(now / 110 % 2) : 0, lh = bob < -3 ? 3 : 3 - bob;                 /* in the air: short legs */
		fill(x - 9, gy - 3 + bob, 3, lh - l, K_EAR); fill(x - 3, gy - 3 + bob, 3, lh, K_EAR);
		fill(x + 3, gy - 3 + bob, 3, lh - !l * run, K_EAR); fill(x + 8, gy - 3 + bob, 3, lh, K_EAR);
	}
	ellipse_fill(x - f * 2, gy - 9 + bob + sq, 14, 8 - sq, pk1);                                     /* body */
	ellipse_fill(x - f * 9, gy - 11 + bob + sq, 6, 5 - sq / 2, pk2);                                  /* orange patch */
	ellipse_fill(x - f, gy - 14 + bob + sq, 4, 2, K_CUY3);                                            /* brown patch */
	int hx = x + f * 8, hy = gy - 12 + bob + sq;
	ellipse_fill(hx - 6, hy - 7, 3, 2, K_EAR); ellipse_fill(hx + 6, hy - 7, 3, 2, K_EAR);             /* petal ears */
	circle_fill(hx, hy, 9, pk1);                                                                       /* little head (no neck) */
	ellipse_fill(hx - f * 5, hy - 4, 3, 3, pk2);                                                       /* face patch */
	kface(hx + f, hy - 1, 4, 2, p->m, now, C_INK, 1);
	px(hx + f * 2, hy + 3, K_EAR); px(hx + f * 3, hy + 3, K_EAR);                                     /* little nose */
	int wx = f > 0 ? hx + 6 : hx - 10;                                                                 /* whiskers */
	hline(wx, hy + 2, 5, C_MUTED); hline(wx, hy + 4, 4, C_MUTED);
	ANC(hx, hy - 9, hx + f, hy - 1, 4, hx, hy + 8, 7, 0);
	if (p->act == A_EAT) {                                               /* alfalfa */
		line(hx + f * 7, hy + 5, hx + f * 13, hy - 1, K_LEAF2);
		circle_fill(hx + f * 10, hy + 2, 1, K_LEAF); circle_fill(hx + f * 12, hy, 1, K_LEAF); px(hx + f * 13, hy - 2, HEXC(0xb48cff));
	}
	if (p->act == A_PLAY)                                                /* scampering: speed lines */
		for (int k = 0; k < 3; k++) hline(f > 0 ? x - 22 - k * 2 : x + 17 + k * 2, gy - 13 + k * 4 + bob, 5 - k, C_DIM);
	if (pop && bob < -9) { star_px(hx + f * 10, hy - 10, K_GOLD, 255, 1); text(hx - 12, hy - 22, "¡cui!", 1, C_TEXT); }
}
/* CHIGÜIRO: the plains at sunset, moriche palms, herons and the stream */
static void PS(9) palm_tree(int x, int base, int h, uint16_t c) {
	vline(x, base - h, h, c); vline(x + 1, base - h + 3, h - 3, c);
	for (int k = 0; k < 6; k++) {
		int dx = -9 + k * 18 / 5, dy = iabs(dx) > 6 ? 3 : iabs(dx) > 2 ? -2 : -5;
		line(x, base - h, x + dx, base - h + dy, c); line(x + 1, base - h + 1, x + 1 + dx, base - h + dy + 1, c);
	}
}
static void PS(9) scene_plains(uint32_t now) {
	fill(0, WORLD_Y0, UI_W, UI_H - WORLD_Y0, C_BG);
	stars(now, 4);
	for (int i = 0; i < 5; i++) fill(0, 78 + i * 8, UI_W, 8, mix(C_BG, HEXC(0xff7a3a), 18 + i * 16));   /* glow */
	circle_fill(90, 118, 15, HEXC(0xff8c3a)); circle_fill(90, 118, 11, HEXC(0xffb85a));                 /* the sun */
	fill(0, 118, UI_W, UI_H - 118, HEXC(0x1a2615)); hline(0, 118, UI_W, HEXC(0x3b4a22));                /* savanna */
	for (int x = 4; x < UI_W; x += 9) px(x, 121 + (x * 7) % 5, HEXC(0x2f3d1d));
	palm_tree(20, 119, 32, HEXC(0x0b0f0a)); palm_tree(36, 119, 22, HEXC(0x0b0f0a)); palm_tree(114, 119, 27, HEXC(0x0b0f0a));
	for (int k = 0; k < 2; k++) {                                          /* flying herons */
		int gx = (int)((now / 40 + (uint32_t)k * 70) % 170) - 20, gy = 50 + k * 12 + wave(now + (uint32_t)k * 500, 1400, 2);
		int w = (now / 250 + (uint32_t)k) % 2 ? 2 : 1;
		line(gx - 3, gy - w, gx, gy, K_WHITE); line(gx, gy, gx + 3, gy - w, K_WHITE);
	}
	ground(142, K_GRASS2, K_GRASS); tufts(142, K_GRASS2);
	fill(0, 150, UI_W, 6, HEXC(0x173049));                                 /* the stream */
	for (int k = 0; k < 4; k++) hline((int)((now / 60 + (uint32_t)k * 37) % 140) - 10, 151 + k % 2 * 2, 6, HEXC(0x3f6f99));
}
/* CUY: Pasto — the Galeras volcano and its fumarole, the patchwork fields of Nariño and a tiled-roof house */
static void PS(10) scene_narino(uint32_t now) {
	fill(0, WORLD_Y0, UI_W, UI_H - WORLD_Y0, C_BG);
	stars(now, 6);
	moon(20, 30, 6, C_BG);
	tri_fill(10, 114, 118, 114, 64, 50, HEXC(0x272c37));                    /* Galeras */
	fill(57, 50, 15, 6, C_BG);                                               /* flat top (crater) */
	for (int k = 0; k < 4; k++) {                                           /* fumarole */
		int a = (int)((now / 30 + (uint32_t)k * 25) % 100);
		circle(64 + wave(now + (uint32_t)k * 300, 2000, 2) + a / 14, 54 - a / 3, 2 + a / 30, C_MUTED, 150 - a);
	}
	ellipse_fill(26, 138, 50, 30, HEXC(0x1c3524)); ellipse_fill(106, 142, 52, 32, HEXC(0x22402a));   /* hills */
	for (int i = 0; i < 10; i++) {                                          /* patchwork fields */
		int x0 = 2 + (i % 5) * 25 + (i / 5) * 11, y0 = 118 + (i / 5) * 11 + (i % 2) * 3;
		rrect_fill(x0, y0, 21, 8, 2, mix(HEXC(0x1c3524), (i % 3) ? K_LEAF : K_GOLD, 50 + (i * 37) % 90));
	}
	fill(98, 126, 16, 10, HEXC(0xe8dcc8)); tri_fill(95, 127, 117, 127, 106, 119, HEXC(0xa34a32));   /* tiled-roof house */
	fill(104, 130, 4, 6, K_WOOD);
	ground(144, K_GRASS2, K_GRASS); tufts(144, K_GRASS2);
}

/* PLAIN BACKGROUND (no companion's scene) */
static void scene_plain(uint32_t now) {
	(void)now;
	fill(0, WORLD_Y0, UI_W, UI_H - WORLD_Y0, C_BG);
	for (int y = 20; y < 140; y += 8) for (int x = 4; x < UI_W; x += 8) px(x, y, C_GRID);
	ground(144, C_LINE2, C_PANEL);
}
/* each background's ground: companions stand on the chosen background's ground (the fish swims freely) */
static const uint8_t bg_ground[BG_N] = {132, 148, 144, 144, 142, 140, 142, 144, 140, 144, 142, 144};
static int pet_ground(int sp) { return sp == SP_BURBU ? 0 : bg_ground[cfg.bg < BG_N ? cfg.bg : 0]; }

/* every chunk starts with {magic, function}; see core/overlay.h */
typedef struct { uint32_t magic; void (*fn)(void); } ovp_head_t;
#define OVP_HEAD(sec, magic, f) static const ovp_head_t OSEC(sec) __attribute__((used)) ovp_head_##f = {magic, (void (*)(void))f}
OVP_HEAD(".ovp_d0.head", PET_MAGIC + 0, draw_gafitas); OVP_HEAD(".ovp_d1.head", PET_MAGIC + 1, draw_burbu);
OVP_HEAD(".ovp_d2.head", PET_MAGIC + 2, draw_isaac); OVP_HEAD(".ovp_d3.head", PET_MAGIC + 3, draw_mochi);
OVP_HEAD(".ovp_d4.head", PET_MAGIC + 4, draw_axi); OVP_HEAD(".ovp_d5.head", PET_MAGIC + 5, draw_axioma);
OVP_HEAD(".ovp_d6.head", PET_MAGIC + 6, draw_miso); OVP_HEAD(".ovp_d7.head", PET_MAGIC + 7, draw_toby);
OVP_HEAD(".ovp_d8.head", PET_MAGIC + 8, draw_claudito); OVP_HEAD(".ovp_d9.head", PET_MAGIC + 9, draw_chiguiro);
OVP_HEAD(".ovp_d10.head", PET_MAGIC + 10, draw_cuy);
OVP_HEAD(".ovp_s0.head", PET_MAGIC + 16, scene_desk); OVP_HEAD(".ovp_s1.head", PET_MAGIC + 17, scene_tank);
OVP_HEAD(".ovp_s2.head", PET_MAGIC + 18, scene_garden); OVP_HEAD(".ovp_s3.head", PET_MAGIC + 19, scene_meadow);
OVP_HEAD(".ovp_s4.head", PET_MAGIC + 20, scene_lab); OVP_HEAD(".ovp_s5.head", PET_MAGIC + 21, scene_rviz);
OVP_HEAD(".ovp_s6.head", PET_MAGIC + 22, scene_room); OVP_HEAD(".ovp_s7.head", PET_MAGIC + 23, scene_park);
OVP_HEAD(".ovp_s8.head", PET_MAGIC + 24, scene_term); OVP_HEAD(".ovp_s9.head", PET_MAGIC + 25, scene_plains);
OVP_HEAD(".ovp_s10.head", PET_MAGIC + 26, scene_narino);
#define OVP_SYMS(n) extern uint8_t __load_start_ovp_d##n[], __load_stop_ovp_d##n[], __load_start_ovp_s##n[], __load_stop_ovp_s##n[];
OVP_SYMS(0) OVP_SYMS(1) OVP_SYMS(2) OVP_SYMS(3) OVP_SYMS(4) OVP_SYMS(5) OVP_SYMS(6) OVP_SYMS(7) OVP_SYMS(8) OVP_SYMS(9) OVP_SYMS(10)
extern uint8_t __ovp_d_vma[], __ovp_s_vma[];
static uint8_t *const ovp_lo[2][SP_N] = {
	{__load_start_ovp_d0, __load_start_ovp_d1, __load_start_ovp_d2, __load_start_ovp_d3, __load_start_ovp_d4, __load_start_ovp_d5,
	 __load_start_ovp_d6, __load_start_ovp_d7, __load_start_ovp_d8, __load_start_ovp_d9, __load_start_ovp_d10},
	{__load_start_ovp_s0, __load_start_ovp_s1, __load_start_ovp_s2, __load_start_ovp_s3, __load_start_ovp_s4, __load_start_ovp_s5,
	 __load_start_ovp_s6, __load_start_ovp_s7, __load_start_ovp_s8, __load_start_ovp_s9, __load_start_ovp_s10}};
static uint8_t *const ovp_hi[2][SP_N] = {
	{__load_stop_ovp_d0, __load_stop_ovp_d1, __load_stop_ovp_d2, __load_stop_ovp_d3, __load_stop_ovp_d4, __load_stop_ovp_d5,
	 __load_stop_ovp_d6, __load_stop_ovp_d7, __load_stop_ovp_d8, __load_stop_ovp_d9, __load_stop_ovp_d10},
	{__load_stop_ovp_s0, __load_stop_ovp_s1, __load_stop_ovp_s2, __load_stop_ovp_s3, __load_stop_ovp_s4, __load_stop_ovp_s5,
	 __load_stop_ovp_s6, __load_stop_ovp_s7, __load_stop_ovp_s8, __load_stop_ovp_s9, __load_stop_ovp_s10}};
static int ovp_cur[2] = {-1, -1};
static const ovp_head_t *ovp_get(int kind, int n) {               /* kind 0 = drawing, 1 = scene */
	uint8_t *vma = kind ? __ovp_s_vma : __ovp_d_vma;
	if (ovp_cur[kind] != n) {
		ovp_cur[kind] = -1;
		if (!ovl_copy(vma, ovp_lo[kind][n], (uint32_t)(ovp_hi[kind][n] - ovp_lo[kind][n]))) return 0;
		ovp_cur[kind] = n;
	}
	const ovp_head_t *h = (const ovp_head_t *)vma;
	return h->magic == PET_MAGIC + 16u * (unsigned)kind + (unsigned)n ? h : 0;
}

static void pet_scene(int bg, uint32_t now) {
	int sp = bg >= 0 && bg < BG_N ? bg_sp(bg) : -1;
	if (sp < 0) { scene_plain(now); return; }
	const ovp_head_t *h = ovp_get(1, sp);
	if (h) ((void (*)(uint32_t))h->fn)(now); else scene_plain(now);
}
/* if the flash tail is invalid (should never happen): a simple companion, so the player stays usable */
static void pet_placeholder(pose_t *p) {
	int y = p->y ? p->y : 100, x = p->x;
	circle_fill(x, y - 14, 13, pk1); kface(x, y - 15, 5, 2, p->m, p->now, C_INK, 1);
	ANC(x, y - 27, x, y - 15, 5, x, y - 3, 8, 0);
}
static void pet_draw_raw(int sp, pose_t *p) {
	const ovp_head_t *h = ovp_get(0, sp);
	if (h) ((void (*)(pose_t *))h->fn)(p); else pet_placeholder(p);
}
/* each companion's body colours (pk1, pk2) and the chosen tint */
static const uint16_t sp_col[SP_N][2] = {{K_SLIME, K_SLIME2}, {K_ACCENT, K_ACCENT2}, {K_COAT, K_COAT}, {K_WHITE, K_SHADE},
	{K_ACCENT2, C_LINE2}, {K_ACCENT2, K_ACCENT}, {K_CAT, K_CAT2}, {K_DOG, K_DOG2}, {K_CORAL, K_CORAL2}, {K_CHIG, K_CHIG2}, {K_CUY, K_CUY2}};
static void pet_colors(int sp, uint16_t *a, uint16_t *b) {
	if (cfg.color && cfg.color < TINT_N) { *a = tint_c[cfg.color][0]; *b = tint_c[cfg.color][1]; }
	else { *a = sp_col[sp][0]; *b = sp_col[sp][1]; }
}
/* ACCESSORIES on the companion, using its anchors: scarf (bow tie in profile), sunglasses, top hat */
#define SCARF  HEXC(0xff5a6e)
#define SCARF2 HEXC(0xffd6dc)
#define HAT    HEXC(0x2b2f3a)
static void pet_accessories(int acc) {
	if (!anc.ok || !acc) return;
	if (acc & ACC_SCARF) {
		int x = anc.nx, y = anc.ny, w = anc.nw;
		if (anc.prof) {                                             /* fish: bow tie */
			tri_fill(x - 4, y - 3, x - 4, y + 3, x, y, SCARF); tri_fill(x + 4, y - 3, x + 4, y + 3, x, y, SCARF);
			circle_fill(x, y, 1, SCARF2);
		} else {
			rrect_fill(x - w, y - 2, 2 * w + 1, 5, 2, SCARF);
			for (int k = x - w + 2; k < x + w - 1; k += 4) vline(k, y - 1, 3, SCARF2);
			rrect_fill(x + w / 2 - 1, y + 1, 4, 8, 1, SCARF);           /* the hanging end */
			hline(x + w / 2 - 1, y + 5, 4, SCARF2);
		}
	}
	if (acc & ACC_GLASSES) {
		int r = anc.es >= 6 ? 4 : anc.es >= 4 ? 3 : 2, y = anc.ey;
		if (!anc.es) {                                              /* in profile: one lens and the temple */
			circle_fill(anc.ex, y, 3, C_INK); line(anc.ex - anc.prof * 3, y - 1, anc.ex - anc.prof * 8, y - 2, C_INK);
			px(anc.ex - 1, y - 1, C_WHITE);
		} else {
			for (int sd = -1; sd <= 1; sd += 2) { circle_fill(anc.ex + sd * anc.es, y, r, C_INK); px(anc.ex + sd * anc.es - 1, y - 1, C_WHITE); }
			hline(anc.ex - anc.es + r, y - 1, 2 * (anc.es - r) + 1, C_INK);
		}
	}
	if (acc & ACC_HAT) {
		int x = anc.x, y = anc.top;
		fill(x - 8, y - 2, 17, 2, HAT); hline(x - 8, y - 2, 17, C_LINE2);
		rrect_fill(x - 5, y - 11, 11, 10, 1, HAT); hline(x - 4, y - 11, 9, C_LINE2);
		fill(x - 5, y - 5, 11, 2, C_PINK);
	}
}
static void pet_draw(int sp, pose_t *p) {
	pet_colors(sp, &pk1, &pk2);
	anc.ok = 0;
	pet_draw_raw(sp, p);
	pet_accessories(cfg.acc);
}
static const uint16_t pet_col0[SP_N][2] = {
	{K_SLIME, K_SLIME2}, {K_ACCENT, K_ACCENT2}, {K_SKIN, K_COAT}, {K_WHITE, K_SHADE}, {K_SHADE, K_ACCENT2},
	{HEXC(0x8a94a6), K_ACCENT}, {K_CAT, K_CAT2}, {K_DOG, K_DOG2}, {K_CORAL, K_CORAL2}, {K_CHIG, K_CHIG2}, {K_CUY, K_CUY2}};

/* portrait colours: the companion's own or the companion-app tint */
static uint16_t gcol(int sp, int k) { return cfg.color && cfg.color < TINT_N ? tint_c[cfg.color][k] : pet_col0[sp][k]; }

/* PORTRAIT of the companion (its head, with its colour and, if r >= 6, its accessories): icon of the companion app in
 * the menu and the tuner. r < 6 = mini version (tiny eyes). */
static void pet_avatar(int sp, int cx, int cy, int r, mood_t m, uint32_t now) {
	uint16_t c = gcol(sp, 0), c2 = gcol(sp, 1), dark = HEXC(0x17191e);
	int big = r >= 6, sq = sp == SP_AXI || sp == SP_AXIOMA || sp == SP_CLAUDITO;
	switch (sp) {                                                   /* what goes behind the head */
	case SP_MOCHI:
		for (int s = -1; s <= 1; s += 2) {
			ellipse_fill(cx + s * (r / 2), cy - r - r / 3, imax(1, r / 4), r / 2 + 1, c);
			if (big) ellipse_fill(cx + s * (r / 2), cy - r - r / 3, 1, r / 3, K_EAR);
		}
		break;
	case SP_MISO:
		for (int s = -1; s <= 1; s += 2) tri_fill(cx + s * (r - 1), cy - r / 2, cx + s * (r / 4), cy - r + 1, cx + s * (r - 1), cy - r - r / 2, c);
		break;
	case SP_BURBU:
		tri_fill(cx - r + 1, cy, cx - r - r / 2 - 1, cy - r / 2 - 1, cx - r - r / 2 - 1, cy + r / 2 + 1, c2);
		tri_fill(cx - r / 3, cy - r + 1, cx + r / 3, cy - r + 1, cx - r / 3, cy - r - r / 3 - 1, c2);
		break;
	case SP_AXI: vline(cx, cy - r - 3, 3, C_MUTED); circle_fill(cx, cy - r - 4, imax(1, r / 5), K_ACCENT); break;
	case SP_AXIOMA:
		fill(cx - r / 3, cy - r - 2, 2 * (r / 3) + 1, 3, K_ACCENT);
		fill(cx - r - 1, cy + r / 3, 3, r / 2 + 2, dark); fill(cx + r - 1, cy + r / 3, 3, r / 2 + 2, dark);
		break;
	case SP_CLAUDITO: fill(cx - r - 2, cy + 1, 3, imax(2, r / 2), c2); fill(cx + r, cy + 1, 3, imax(2, r / 2), c2); break;
	case SP_ISAAC: if (big) { circle_fill(cx - r, cy - r / 4, r / 3 + 1, K_WHITE); circle_fill(cx + r, cy - r / 4, r / 3 + 1, K_WHITE); } break;
	case SP_CHIGUIRO: for (int s = -1; s <= 1; s += 2) circle_fill(cx + s * (r * 2 / 3), cy - r + 1, imax(1, r / 4), c2); break;   /* little ears */
	case SP_CUY: for (int s = -1; s <= 1; s += 2) ellipse_fill(cx + s * (r * 2 / 3), cy - r + 1, imax(1, r / 3), imax(1, r / 4), K_EAR); break;
	}
	if (sq) rrect_fill(cx - r, cy - r, 2 * r + 1, 2 * r + 1, imax(1, r / 2), c); else circle_fill(cx, cy, r, c);
	if (sp == SP_ISAAC) ellipse_fill(cx, cy - r + 1, r - 1, imax(1, r / 4), K_WHITE);          /* wig */
	if (sp == SP_TOBY) {                                                                       /* floppy ears */
		ellipse_fill(cx - r, cy - r / 4, imax(1, r / 4), r / 2, c2); ellipse_fill(cx + r, cy - r / 4, imax(1, r / 4), r / 2, c2);
	}
	uint16_t ink = C_INK;
	if (sp == SP_AXIOMA) { fill(cx - r + 2, cy - r / 2 - 1, 2 * r - 3, r, dark); ink = K_ACCENT; }   /* visor */
	if (!big) {                                                     /* mini: tiny eyes and cheeks */
		int e = r > 3 ? 2 : 1, ey = cy - (r > 3);
		if (m.blink || m.happy) { px(cx - e, ey, ink); px(cx + e, ey, ink); }
		else if (m.wow) { fill(cx - e - 1, ey - 1, 2, 2, ink); fill(cx + e, ey - 1, 2, 2, ink); }
		else { vline(cx - e, ey - 1, 2, ink); vline(cx + e, ey - 1, 2, ink); }
		if (r > 3) { px(cx - e - 1, ey + 2, C_PINK); px(cx + e + 1, ey + 2, C_PINK); }
		return;
	}
	filla(cx - r / 2 - 1, cy - r + 2, r / 2, 2, C_WHITE, 110);      /* shine */
	int sep = r * 2 / 5 + 1, er = imax(1, r / 4);
	kface(cx, cy + 1, sep, er, m, now, ink, 1);
	if (sp == SP_GAFITAS) {                                         /* its glasses */
		circle(cx - sep, cy + 1, er + 2, C_INK, 256); circle(cx + sep, cy + 1, er + 2, C_INK, 256);
		hline(cx - sep + er + 2, cy, 2 * (sep - er - 2) + 1, C_INK);
	}
	if (sp == SP_TOBY) hline(cx - r / 2, cy + r - 1, r + 1, K_ACCENT2);                   /* blue collar */
	if (sp == SP_MISO) { hline(cx - r - 2, cy + 2, 4, C_MUTED); hline(cx + r - 1, cy + 2, 4, C_MUTED); }   /* whiskers */
	if (sp == SP_CHIGUIRO) { ellipse_fill(cx, cy + r / 2, r / 2 + 1, imax(1, r / 4), c2); px(cx - 1, cy + r / 2 - 1, K_SNOUT); px(cx + 1, cy + r / 2 - 1, K_SNOUT); }
	if (sp == SP_CUY) { ellipse_fill(cx - r / 2, cy - r / 2, imax(1, r / 3), imax(1, r / 4), c2); px(cx, cy + r / 3, K_EAR); }
	int acc = cfg.acc;                                              /* its accessories, scaled to the portrait */
	if (acc & ACC_SCARF) {
		int y = cy + r - 2;
		rrect_fill(cx - r + 1, y, 2 * r - 1, 4, 2, SCARF);
		for (int k = cx - r + 3; k < cx + r - 2; k += 4) vline(k, y + 1, 2, SCARF2);
		rrect_fill(cx + r / 3, y + 2, 3, imax(4, r / 2), 1, SCARF);
	}
	if (acc & ACC_GLASSES) {
		int lr = imax(2, r / 3);
		for (int s = -1; s <= 1; s += 2) { circle_fill(cx + s * sep, cy + 1, lr, C_INK); px(cx + s * sep - 1, cy, C_WHITE); }
		hline(cx - sep + lr, cy, 2 * (sep - lr) + 1, C_INK);
	}
	if (acc & ACC_HAT) {
		int top = cy - r + (sp == SP_ISAAC ? 0 : 1), bw = r * 3 / 4, ch = imax(4, r * 3 / 4);
		fill(cx - bw, top - 2, 2 * bw + 1, 2, HAT); hline(cx - bw, top - 2, 2 * bw + 1, C_LINE2);
		rrect_fill(cx - r / 2, top - ch - 1, r + 1, ch, 1, HAT); hline(cx - r / 2 + 1, top - ch - 1, r - 1, C_LINE2);
		fill(cx - r / 2, top - 4, r + 1, imax(1, r / 6), C_PINK);
	}
}

/* head point (for speech bubbles, hearts and zzz) */
static void pet_head(int sp, int x, int y, int *hx, int *hy) {
	static const int8_t top[SP_N] = {-30, -10, -48, -52, -52, -36, -36, -36, -36, -32, -24};
	*hx = x; *hy = y + top[sp];
}
static void pet_special_start(int sp) {
	if (sp == SP_AXI) {
		int ph1 = (int)(prnd() % 360), ph2 = (int)(prnd() % 360);
		for (int i = 0; i < 40; i++) {
			int a = i * 9;
			lidar_dist[i] = (uint8_t)(70 + (isin(a * 2 + ph1) * 14 >> 10) + (isin(a * 5 + ph2) * 7 >> 10) + (int)(prnd() % 4));
		}
	}
}

#endif
