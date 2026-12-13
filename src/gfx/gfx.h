/* Drawing primitives on a 128x160 RGB565 framebuffer (no float, no libc). */
#ifndef MAV_GFX_H
#define MAV_GFX_H
#include <stdint.h>
#include "theme.h"

#define UI_W 128
#define UI_H 160
static uint16_t fb[UI_W * UI_H];

static inline int iabs(int v) { return v < 0 ? -v : v; }
static inline int imin(int a, int b) { return a < b ? a : b; }
static inline int imax(int a, int b) { return a > b ? a : b; }

static int isqrt(int n) {                 /* integer square root (n >= 0) */
	int r = 0, b = 1 << 14;
	if (n <= 0) return 0;
	while (b > n) b >>= 2;
	while (b) { if (n >= r + b) { n -= r + b; r = (r >> 1) + b; } else r >>= 1; b >>= 2; }
	return r;
}

/* sine in degrees, scaled by 1024 */
static const uint16_t sin_q[91] = {
	0,18,36,54,71,89,107,125,143,160,178,195,213,230,248,265,282,299,316,333,350,367,384,400,416,
	433,449,465,481,496,512,527,543,558,573,587,602,616,630,644,658,672,685,698,711,724,737,749,761,773,
	784,796,807,818,828,839,849,859,868,878,887,896,904,912,920,928,935,943,949,956,962,968,974,979,984,
	989,994,998,1002,1005,1008,1011,1014,1016,1018,1020,1022,1023,1023,1024,1024 };
static int isin(int deg) {
	deg %= 360; if (deg < 0) deg += 360;
	if (deg <= 90) return sin_q[deg];
	if (deg <= 180) return sin_q[180 - deg];
	if (deg <= 270) return -sin_q[deg - 180];
	return -sin_q[360 - deg];
}
static inline int icos(int deg) { return isin(deg + 90); }

/* mezcla a->b, t = 0..256 */
static inline uint16_t mix(uint16_t a, uint16_t b, int t) {
	int ar = a >> 11, ag = (a >> 5) & 63, ab = a & 31;
	int br = b >> 11, bg = (b >> 5) & 63, bb = b & 31;
	return (uint16_t)(((ar + ((br - ar) * t >> 8)) << 11) | ((ag + ((bg - ag) * t >> 8)) << 5) | (ab + ((bb - ab) * t >> 8)));
}

static inline void px(int x, int y, uint16_t c) {
	if ((unsigned)x < UI_W && (unsigned)y < UI_H) fb[y * UI_W + x] = c;
}
static inline void pxa(int x, int y, uint16_t c, int t) {   /* pixel with transparency */
	if ((unsigned)x < UI_W && (unsigned)y < UI_H) fb[y * UI_W + x] = mix(fb[y * UI_W + x], c, t);
}

static void fill(int x, int y, int w, int h, uint16_t c) {
	int x1 = imin(x + w, UI_W), y1 = imin(y + h, UI_H);
	for (int j = imax(y, 0); j < y1; j++)
		for (int i = imax(x, 0); i < x1; i++) fb[j * UI_W + i] = c;
}
static void filla(int x, int y, int w, int h, uint16_t c, int t) {
	for (int j = y; j < y + h; j++) for (int i = x; i < x + w; i++) pxa(i, j, c, t);
}
static inline void clear(uint16_t c) { fill(0, 0, UI_W, UI_H, c); }
static inline void hline(int x, int y, int w, uint16_t c) { fill(x, y, w, 1, c); }
static inline void vline(int x, int y, int h, uint16_t c) { fill(x, y, 1, h, c); }
static void rect(int x, int y, int w, int h, uint16_t c) {
	hline(x, y, w, c); hline(x, y + h - 1, w, c); vline(x, y, h, c); vline(x + w - 1, y, h, c);
}

static void line(int x0, int y0, int x1, int y1, uint16_t c) {
	int dx = iabs(x1 - x0), sx = x0 < x1 ? 1 : -1, dy = -iabs(y1 - y0), sy = y0 < y1 ? 1 : -1, e = dx + dy;
	for (;;) {
		px(x0, y0, c);
		if (x0 == x1 && y0 == y1) break;
		int e2 = 2 * e;
		if (e2 >= dy) { e += dy; x0 += sx; }
		if (e2 <= dx) { e += dx; y0 += sy; }
	}
}

static void circle_fill(int cx, int cy, int r, uint16_t c) {
	for (int dy = -r; dy <= r; dy++) { int dx = isqrt(r * r - dy * dy + r); hline(cx - dx, cy + dy, 2 * dx + 1, c); }
}
static void circle(int cx, int cy, int r, uint16_t c, int t) {   /* outline with transparency t */
	int x = r, y = 0, e = 1 - r;
	while (x >= y) {
		pxa(cx + x, cy + y, c, t); pxa(cx + y, cy + x, c, t); pxa(cx - y, cy + x, c, t); pxa(cx - x, cy + y, c, t);
		pxa(cx - x, cy - y, c, t); pxa(cx - y, cy - x, c, t); pxa(cx + y, cy - x, c, t); pxa(cx + x, cy - y, c, t);
		y++;
		if (e < 0) e += 2 * y + 1; else { x--; e += 2 * (y - x) + 1; }
	}
}
/* arc from deg0 to deg1 (0 = right, 90 = down, 270 = up) */
static void arc(int cx, int cy, int r, int deg0, int deg1, uint16_t c, int t) {
	int step = r > 40 ? 1 : 2;
	for (int d = deg0; d <= deg1; d += step) pxa(cx + (icos(d) * r + 512) / 1024, cy + (isin(d) * r + 512) / 1024, c, t);
}

static int rr_inset(int r, int row) { int k = r - 1 - row; return r - isqrt(r * r - k * k); }
static int rr_row(int h, int r, int j) {                 /* left inset of row j */
	if (j < r) return rr_inset(r, j);
	if (j >= h - r) return rr_inset(r, h - 1 - j);
	return 0;
}
static void rrect_fill(int x, int y, int w, int h, int r, uint16_t c) {
	for (int j = 0; j < h; j++) { int in = rr_row(h, r, j); hline(x + in, y + j, w - 2 * in, c); }
}
static void rrect(int x, int y, int w, int h, int r, uint16_t c) {    /* 1 px outline */
	hline(x + rr_row(h, r, 0), y, w - 2 * rr_row(h, r, 0), c);
	hline(x + rr_row(h, r, h - 1), y + h - 1, w - 2 * rr_row(h, r, h - 1), c);
	for (int j = 1; j < h - 1; j++) {
		int in = rr_row(h, r, j);
		int edge = j < h / 2 ? rr_row(h, r, j - 1) : rr_row(h, r, j + 1);   /* row closest to the edge */
		int len = imax(1, edge - in);
		hline(x + in, y + j, len, c);
		hline(x + w - in - len, y + j, len, c);
	}
}

static void ellipse_fill(int cx, int cy, int rx, int ry, uint16_t c) {
	if (rx <= 0 || ry <= 0) return;
	for (int dy = -ry; dy <= ry; dy++) {
		int dx = isqrt(rx * rx * (ry * ry - dy * dy) / (ry * ry) + rx / 2);
		hline(cx - dx, cy + dy, 2 * dx + 1, c);
	}
}
static void tri_fill(int x0, int y0, int x1, int y1, int x2, int y2, uint16_t c) {
	int t;
	if (y0 > y1) { t = y0; y0 = y1; y1 = t; t = x0; x0 = x1; x1 = t; }
	if (y1 > y2) { t = y1; y1 = y2; y2 = t; t = x1; x1 = x2; x2 = t; }
	if (y0 > y1) { t = y0; y0 = y1; y1 = t; t = x0; x0 = x1; x1 = t; }
	for (int y = y0; y <= y2; y++) {
		int xa = y2 == y0 ? x0 : x0 + (x2 - x0) * (y - y0) / (y2 - y0), xb;
		if (y < y1) xb = y1 == y0 ? x1 : x0 + (x1 - x0) * (y - y0) / (y1 - y0);
		else xb = y2 == y1 ? x1 : x1 + (x2 - x1) * (y - y1) / (y2 - y1);
		if (xa > xb) { t = xa; xa = xb; xb = t; }
		hline(xa, y, xb - xa + 1, c);
	}
}
static void line2(int x0, int y0, int x1, int y1, uint16_t c) {      /* 2 px line */
	line(x0, y0, x1, y1, c); line(x0 + 1, y0, x1 + 1, y1, c); line(x0, y0 + 1, x1, y1 + 1, c);
}

#endif
