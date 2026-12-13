/* TUNER: a menu app that listens to the microphone and tells which note is sounding and how far off it is.
 * YIN pitch detection (difference function + cumulative mean normalisation + parabolic interpolation), all in integers,
 * at 8000 samples/s with 1024-sample windows (128 ms): it reaches the bass low E (41 Hz). A = 440 Hz.
 * Instruments: guitar (E A D G B E), chromatic, ukulele (G C E A) and bass (E A D G).
 *   ⏮/⏭ instrument · CENTRE lock a string (auto → 1st … → auto) · VOL notation Do-Re-Mi ↔ C-D-E · MENU exit
 * The cpu0 messenger opens the microphone the same way the firmware's recorder does (platform/cpu0.h, lo_mic) and
 * leaves the samples in a shared ring (BOX->mic_buf); this app requests it and reads them. If nothing arrives within
 * 2.5 s, it says so. Loadable app (core/overlay.h): everything lives in .ova_tuner (~5.5 KB of buffers + code). */
#ifndef MAV_TUNER_H
#define MAV_TUNER_H
#include "../pets/home.h"
#include "../core/overlay.h"

#define F_CODE  OSEC(".ova_tuner.text")
#define F_ENTRY OSEC(".ova_tuner.text") __attribute__((noinline))
#define F_DATA  OSEC(".ova_tuner.rodata")
#define F_BSS   OSEC(".ova_tuner.data")
#define FS_(s) OSTR(".ova_tuner.rodata", s)

#define AF_FS 8000                                 /* samples per second */
#define AF_N 1024                                  /* ventana (128 ms) */
#define AF_TMAX 232                                /* longest period: 34.5 Hz */
#define AF_THR 154                                 /* YIN threshold: 0.15 in 1/1024 */
#define AF_QUIET 90                                /* below this: silence (also 3 × the measured noise floor) */
#define AF_EVERY 640                               /* one detection every 80 ms of new sound */

enum { AI_GUITAR, AI_CHROM, AI_UKE, AI_BASS, AI_N };
static const char af_inst[AI_N][12] F_DATA = {"guitarra", "cromático", "ukelele", "bajo"};
static const uint8_t af_str[AI_N][7] F_DATA = {{6, 40, 45, 50, 55, 59, 64}, {0}, {4, 67, 60, 64, 69}, {4, 28, 33, 38, 43}};   /* [0] = how many, MIDI */
static const uint16_t af_hz[AI_N][2] F_DATA = {{70, 420}, {40, 1000}, {200, 560}, {35, 220}};                              /* search range */
static const char af_sol[12][6] F_DATA = {"Do", "Do#", "Re", "Re#", "Mi", "Fa", "Fa#", "Sol", "Sol#", "La", "La#", "Si"};
static const char af_let[12][3] F_DATA = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
static const uint32_t af_c7[12] F_DATA = {3348800, 3547936, 3758912, 3982432, 4219232, 4470128, 4735936, 5017536, 5315904,
	5632000, 5966896, 6321712};                    /* C7…B7 in hundredths of Hz × 16 */

static struct {
	int16_t ring[AF_N], x[AF_N];                   /* sound (circular) and working copy */
	uint32_t d[AF_TMAX + 2]; uint16_t dn[AF_TMAX + 2];
	int wpos, fresh, nomic, level, floor, inst, lock, letters, clar;
	uint32_t mic_r;                                /* samples already read from cpu0's ring */
	int hist[3], nh;                               /* last periods (median of 3) */
	int midi, c10, tgt, tc10, needle, have;        /* note, deviation (tenths of a cent), target string and its deviation */
	uint32_t f;                                    /* frequency (hundredths of Hz × 16) */
	uint32_t t0, heard_t, tune_t, ok_t, msg_t0; uint8_t done;
	const char *msg;
} af F_BSS;

/* ---------- the microphone: reads up to max new samples (8000/s); -1 = none ---------- */
static int F_CODE af_mic_read(int16_t *d, int max, uint32_t now) {
	volatile box_t *x = BOX;
	x->mic_req = 1; x->mic_alive = x->mic_alive + 1;             /* "still here": if it stops changing, cpu0 closes it */
	if (x->mic_st < 0) return -1;
	const volatile int16_t *b = (const volatile int16_t *)x->mic_buf;
	if (!b) return now - af.t0 > 2500 ? -1 : 0;                 /* opening (the messenger runs once every 100 ms) */
	uint32_t w = x->mic_w; DMB();
	if (w - af.mic_r > MIC_N - 256) af.mic_r = w - 1024;         /* it fell behind: take the most recent */
	int n = 0;
	while (n < max && af.mic_r != w) d[n++] = b[af.mic_r++ & (MIC_N - 1)];
	return n;
}

/* ---------- notes ---------- */
static uint32_t F_CODE af_fq(int m) {                  /* frequency of a MIDI note (hundredths of Hz × 16) */
	int sh = 7 - (m / 12 - 1); uint32_t v = af_c7[m % 12];
	return sh > 0 ? (v + (1u << (sh - 1))) >> sh : v;
}
static int F_CODE af_note(uint32_t f, int *c10) {      /* nearest note and deviation in tenths of a cent */
	int m = 24;
	while (m < 100 && (uint64_t)f * f > (uint64_t)af_fq(m) * af_fq(m + 1)) m++;
	int32_t fn = (int32_t)af_fq(m), x = ((int32_t)f - fn) * 32768 / fn;     /* f/fn − 1, in 1/32768 */
	int32_t x2 = x * x >> 15, x3 = x2 * x >> 15, ln = x - x2 / 2 + x3 / 3;  /* ln(1 + x) */
	*c10 = (int)((ln * 17312 + (ln >= 0 ? 16384 : -16384)) / 32768);        /* × 1200/ln 2 × 10 */
	return m;
}
static const char *F_CODE af_name(int m) { return af.letters ? af_let[m % 12] : af_sol[m % 12]; }

/* ---------- YIN: period in 1/256 of a sample (0 = no clear pitch) ---------- */
static int F_CODE af_parab(int t) {                    /* valley of d at t, refined with a parabola (1/256 of a sample) */
	int32_t a = (int32_t)af.d[t - 1], b = (int32_t)af.d[t], c = (int32_t)af.d[t + 1];
	int32_t num = a - c, den = a + c - 2 * b;
	while (num >= (1 << 22) || num <= -(1 << 22) || den >= (1 << 22)) { num /= 2; den /= 2; }
	int off = den > 0 ? num * 128 / den : 0;
	return (t << 8) + imax(-128, imin(128, off));
}
static int F_CODE af_detect(int tmin, int tmax) {
	int32_t sum = 0;
	for (int i = 0; i < AF_N; i++) sum += af.ring[i];
	int mean = sum / AF_N, pk = 0;
	for (int i = 0; i < AF_N; i++) {
		int v = af.ring[(af.wpos + i) & (AF_N - 1)] - mean;
		af.x[i] = (int16_t)v; if (iabs(v) > pk) pk = iabs(v);
	}
	af.level = pk;                                     /* noise floor: drops at once and only rises when there is NO pitch */
	if (pk < imax(AF_QUIET, af.floor * 3)) { af.floor = pk < af.floor ? pk : af.floor + (pk - af.floor) / 16 + 1; return 0; }
	int sh = 0;
	while ((pk >> sh) > 511) sh++;                     /* 10 bits: the sums fit in 32 */
	for (int i = 0; i < AF_N; i++) af.x[i] = (int16_t)(af.x[i] >> sh);
	int tm = imax(tmax, 72) + 1, w = AF_N - tm - 1;   /* d up to tm: also used to measure several periods (below) */
	uint64_t cum = 0;
	for (int t = 1; t <= tm; t++) {
		uint32_t s = 0; const int16_t *a = af.x, *b = af.x + t;
		for (int j = 0; j < w; j++) { int e = a[j] - b[j]; s += (uint32_t)(e * e); }
		af.d[t] = s; cum += s;
		uint64_t c = cum; int k = 0;
		while (c >> 32) { c >>= 1; k++; }
		uint32_t mn = ((uint32_t)c / (uint32_t)t) << k, aa = s;   /* mean of d(1..t) */
		while (aa >= (1u << 21) || mn >= (1u << 21)) { aa >>= 1; mn >>= 1; }
		af.dn[t] = (uint16_t)(!mn ? 1024 : aa >= mn * 8 ? 8191 : (aa << 10) / mn);
	}
	int t0 = 0;
	for (int t = tmin; t <= tmax; t++)                 /* the first valley below the threshold */
		if (af.dn[t] < AF_THR) { while (t < tmax && af.dn[t + 1] < af.dn[t]) t++; t0 = t; break; }
	if (!t0) {                                         /* otherwise the deepest one, if it is clear enough */
		int best = 8192;
		for (int t = tmin; t <= tmax; t++) if (af.dn[t] < best) { best = af.dn[t]; t0 = t; }
		if (best > 300) { af.floor += (pk - af.floor) / 64 + 1; return 0; }   /* noise without pitch (a fan…) */
	}
	af.clar = af.dn[t0];
	if (af.d[t0 + 1] < af.d[t0]) t0++; else if (t0 > 2 && af.d[t0 - 1] < af.d[t0]) t0--;   /* the valley of d, not of d' */
	int tq = af_parab(t0);
	if (t0 < 48) {                                     /* short period (high notes): measure ~64 samples = k periods
	                                                      and divide; the interpolation error is divided by k */
		int k = (64 * 256 + tq / 2) / tq;
		if (k >= 2) {
			int c = (k * tq + 128) >> 8, best = c;
			for (int t = c - 2; t <= c + 2; t++) if (t >= 2 && t < tm && af.d[t] < af.d[best]) best = t;
			if (best >= 2 && best < tm && iabs(best * 256 - k * tq) < 384) tq = (af_parab(best) + k / 2) / k;
		}
	}
	return tq;
}

static void F_CODE af_say(const char *m, uint32_t now) { af.msg = m; af.msg_t0 = now; }
static void F_CODE af_listen(uint32_t now) {
	for (int guard = 0; guard < 8; guard++) {          /* whatever arrived since the last frame */
		int n = af_mic_read(af.ring + af.wpos, AF_N - af.wpos, now);
		if (n < 0) { af.nomic = 1; return; }
		af.nomic = 0;
		if (!n) break;
		af.wpos = (af.wpos + n) & (AF_N - 1); af.fresh += n;
	}
	if (af.fresh < AF_EVERY) return;
	af.fresh = 0;
	int tq = af_detect(AF_FS / af_hz[af.inst][1], imin(AF_TMAX, AF_FS / af_hz[af.inst][0]));
	if (!tq) { af.nh = 0; return; }
	af.hist[af.nh % 3] = tq; af.nh++;
	if (af.nh < 2) return;
	int p = tq;
	if (af.nh >= 3) {                                  /* median of the last 3: drops stray octave jumps */
		int x = af.hist[0], y = af.hist[1], z = af.hist[2];
		p = x > y ? (y > z ? y : x > z ? z : x) : (x > z ? x : y > z ? z : y);
	}
	uint32_t f = 3276800000u / (uint32_t)p;            /* 8000 × 100 × 16 × 256 / period */
	af.f = f; af.midi = af_note(f, &af.c10); af.have = 1; af.heard_t = now;
	int n = af_str[af.inst][0];
	if (!n) { af.tgt = af.midi; af.tc10 = af.c10; return; }
	int best = 1 << 30, bs = 0;                        /* target string: the locked one or the nearest */
	for (int s = 0; s < n; s++) {
		int dd = (af.midi - af_str[af.inst][1 + s]) * 1000 + af.c10;
		if ((af.lock ? s == af.lock - 1 : 1) && iabs(dd) < best) { best = iabs(dd); bs = s; }
	}
	af.tgt = bs; af.tc10 = (af.midi - af_str[af.inst][1 + bs]) * 1000 + af.c10;
}

/* ---------- drawing ---------- */
static void F_CODE af_gauge(uint32_t now, int live) {
	int cx = 64, cy = 108, r = 42; (void)now;
	int ok = live && iabs(af.tc10) <= 50;
	arc(cx, cy, r, 210, 330, C_LINE2, 256); arc(cx, cy, r - 1, 210, 330, C_LINE2, 256);
	arc(cx, cy, r, 264, 276, K_DIFF_A, 256); arc(cx, cy, r - 1, 264, 276, K_DIFF_A, 256); arc(cx, cy, r - 2, 264, 276, K_DIFF_A, 256);
	for (int c = -50; c <= 50; c += 10) {              /* ticks every 10 cents */
		int a = 270 + c * 6 / 5, big = c == 0 || c == 50 || c == -50, r0 = r - (big ? 8 : 5);
		line(cx + icos(a) * r0 / 1024, cy + isin(a) * r0 / 1024, cx + icos(a) * (r - 3) / 1024, cy + isin(a) * (r - 3) / 1024, c ? C_DIM : K_DIFF_A);
	}
	text(cx - r - 2, cy - 18, FS_("-"), 1, C_MUTED); text(cx + r - 2, cy - 18, FS_("+"), 1, C_MUTED);
	int a = 270 + imax(-600, imin(600, af.needle)) * 6 / 50;             /* needle (tenths of a cent → degrees) */
	uint16_t nc = !live ? C_DIM : ok ? K_DIFF_A : iabs(af.tc10) > 250 ? C_DANGER : C_ACCENT;
	line2(cx, cy, cx + icos(a) * (r - 4) / 1024, cy + isin(a) * (r - 4) / 1024, nc);
	circle_fill(cx, cy, 3, nc); circle_fill(cx, cy, 1, C_BG);
}
static void F_CODE af_draw(uint32_t now) {
	clear(C_BG);
	for (int y = 16; y < 150; y += 8) for (int x = 4; x < UI_W; x += 8) px(x, y, C_GRID);
	int nb = (int)(now / 400 % 2);                                     /* instrument */
	text_center(64, 14, af_inst[af.inst], 1, C_TEXT);
	text(14 - nb, 14, FS_("<"), 1, C_ACCENT2); text(110 + nb, 14, FS_(">"), 1, C_ACCENT2);
	int live = af.have && now - af.heard_t < 1200, recent = af.have && now - af.heard_t < 6000;
	int ok = live && iabs(af.tc10) <= 50;
	{                                                                  /* microphone level */
		int h = af.nomic ? 0 : imin(30, isqrt(af.level) * 30 / 140);
		rect(118, 25, 5, 32, C_LINE2);
		for (int i = 0; i < h; i += 2) fill(119, 55 - i, 3, 1, i > 24 ? C_DANGER : i > 16 ? K_GOLD : K_DIFF_A);
	}
	if (af.nomic) {                                                    /* (no microphone signal) */
		rrect_fill(10, 64, 108, 58, 6, C_PANEL); rrect(10, 64, 108, 58, 6, C_DANGER);
		text_center(64, 70, FS_("micrófono:"), 1, C_TEXT);
		text_center(64, 82, FS_("aún no lo oigo"), 1, C_DANGER);
		text_center(64, 98, FS_("lo estamos"), 1, C_MUTED);
		text_center(64, 108, FS_("conectando ♥"), 1, C_MUTED);
		text_center(64, 30, FS_("--"), 3, C_DIM);
		draw_status_path(now, FS_("~/afinador"));
		return;
	}
	char t[24];
	if (recent) {                                                      /* the note, big */
		const char *nm = tr(af_name(af.midi));
		uint16_t c = !live ? C_DIM : ok ? K_DIFF_A : C_ACCENT;
		int w = text_w(nm, 3), x = 66 - (w + 7) / 2;
		x = text(x, 26, nm, 3, c);
		fmt_u(t, (unsigned)(af.midi / 12 - 1), 1); text(x + 1, 42, t, 1, c);
		uint32_t hz10 = (af.f + 80) / 160; int n = 0;                   /* Hz with one decimal */
		fmt_u(t, hz10 / 10, 1); while (t[n]) n++;
		t[n++] = '.'; t[n++] = (char)('0' + hz10 % 10); t[n++] = ' '; t[n++] = 'H'; t[n++] = 'z'; t[n] = 0;
		text_center(64, 53, t, 1, C_MUTED);
	} else {
		text_center(64, 26, FS_("--"), 3, C_DIM);
		text_center(64, 53, FS_("La = 440 Hz"), 1, C_DIM);
	}
	af_gauge(now, live);
	if (live) {                                                        /* cents and what to do */
		int c = (af.tc10 + (af.tc10 >= 0 ? 5 : -5)) / 10, n = 0;
		if (c > 99) t[n++] = '>'; else if (c < -99) t[n++] = '<';          /* far off (another string locked): only the direction */
		t[n++] = c > 0 ? '+' : c < 0 ? '-' : ' '; fmt_u(t + n, (unsigned)imin(99, iabs(c)), 1);
		text_center(64, 113, t, 1, ok ? K_DIFF_A : C_TEXT);
		const char *h = ok ? FS_("¡afinada! ♥") : af.tc10 < -2500 ? FS_("muy grave: tensa") : af.tc10 > 2500 ? FS_("muy aguda: afloja") :
		                af.tc10 < 0 ? FS_("tensa un poquito") : FS_("afloja un poquito");
		text_center(64, 123, h, 1, ok ? K_DIFF_A : C_ACCENT2);
	} else text_center(64, 123, af.msg && now - af.msg_t0 < 2000 ? af.msg : FS_("toca una cuerda"), 1, C_MUTED);
	int ns = af_str[af.inst][0];
	if (ns) {                                                          /* the strings */
		int bw = 19, x0 = 64 - (ns * (bw + 1) - 1) / 2;
		for (int s = 0; s < ns; s++) {
			int x = x0 + s * (bw + 1), on = live && af.tgt == s, fixed = af.lock == s + 1, d = af.done >> s & 1;
			if (on) rrect_fill(x, 135, bw, 12, 3, C_PANEL2);
			rrect(x, 135, bw, 12, 3, fixed ? C_PINK : on ? (ok ? K_DIFF_A : C_ACCENT) : C_LINE2);
			const char *nm = tr(af_name(af_str[af.inst][1 + s]));
			text(x + bw / 2 - text_w(nm, 1) / 2 + 1, 137, nm, 1, d ? K_DIFF_A : on ? C_TEXT : C_MUTED);
		}
		text_center(64, 150, af.lock ? FS_("CENTRO = auto") : FS_("CENTRO = fijar cuerda"), 1, C_DIM);
	} else text_center(64, 140, FS_("VOL = notación"), 1, C_DIM);
	draw_status_path(now, FS_("~/afinador"));
}

/* ---------- entradas (ui/ovl.h) ---------- */
static void F_ENTRY af_enter(uint32_t now) {
	for (int i = 0; i < AF_N; i++) af.ring[i] = 0;
	af.wpos = af.fresh = af.nh = af.have = af.floor = 0; af.mic_r = 0; af.lock = 0; af.done = 0; af.needle = 0; af.msg = 0; af.inst = AI_GUITAR;
	af.letters = cfg_lang() == 1; af.t0 = now; af.ok_t = af.tune_t = 0;
	af_listen(now); af.fresh = 0; af.wpos = 0;
}
/* 1 = exit */
static int F_ENTRY af_input(int k, uint32_t now) {
	switch (k) {
	case UI_K_UP: BOX->mic_req = 0; return 1;                       /* release the microphone (cpu0 closes it) */
	case UI_K_LEFT: case UI_K_RIGHT:
		af.inst = (af.inst + (k == UI_K_LEFT ? AI_N - 1 : 1)) % AI_N; af.lock = 0; af.done = 0; af.have = 0; af.nh = 0;
		break;
	case UI_K_OK:
		if (af_str[af.inst][0]) { af.lock = (af.lock + 1) % (af_str[af.inst][0] + 1); af_say(af.lock ? FS_("cuerda fijada") : FS_("cuerda automática"), now); }
		break;
	case UI_K_DOWN: af.letters ^= 1; break;
	}
	return 0;
}
static void F_ENTRY af_tick(uint32_t now) {
	af_listen(now);
	int live = af.have && now - af.heard_t < 1200;
	int goal = live ? af.tc10 : 0;
	af.needle += (goal - af.needle) / 3;                               /* the needle moves smoothly */
	if (live && iabs(af.tc10) <= 50) {
		if (!af.tune_t) af.tune_t = now;
		if (now - af.tune_t > 400 && now - af.ok_t > 1500) {
			af.ok_t = now;
			if (af_str[af.inst][0]) af.done |= (uint8_t)(1 << af.tgt);
		}
	} else af.tune_t = 0;
	af_draw(now);
}
static int F_ENTRY af_busy(void) { return 0; }

/* entry table (at the start of the loaded chunk: core/overlay.h) */
static const app_api_t OSEC(".ova_tuner.head") __attribute__((used)) tuner_api = {APP_MAGIC + APP_ID_TUNER, af_enter, af_input, af_tick, af_busy};

#endif
