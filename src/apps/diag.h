/* SETTINGS → DIAGNOSTICS: firmware state and a one-by-one test of the firmware functions MAV uses.
 * CENTRE/⏭ = run the next test (shows the result and how many thousand cycles it took) · ⏮/MENU = back.
 * If a test freezes the player, the last line on screen tells which one it was. */
#ifndef MAV_DIAG_H
#define MAV_DIAG_H
#include "../pets/home.h"
#include "../platform/fw.h"
#include "../core/overlay.h"
/* Loadable app (.ova_diag), to leave resident RAM to the others. */
#define D_CODE  OSEC(".ova_diag.text")
#define D_ENTRY OSEC(".ova_diag.text") __attribute__((noinline))
#define D_DATA  OSEC(".ova_diag.rodata")
#define D_BSS   OSEC(".ova_diag.data")
#define DS(s) OSTR(".ova_diag.rodata", s)

/* RESIDENT (no D_CODE): also used by the Bluetooth screen (apps/bluetooth.h), which is not a flash chunk */
static void text_clip_d(int x, int y, const char *t, uint16_t c, int x0, int x1) {
	t = tr(t);
	while (*t) {
		int g = glyph_next(&t);
		const uint8_t *col = g < 95 ? font[g] : font_x[g - 95];
		for (int i = 0; i < 5; i++) { int xx = x + i; if (xx < x0 || xx >= x1) continue; for (int r = 0; r < 8; r++) if (col[i] >> r & 1) px(xx, y + r, c); }
		x += 6;
	}
}

#define DG_N 9
/* tests: database ones are requested from the cpu0 messenger (platform/fw.h) and the result shows up when it arrives */
static struct { int step, pending; uint32_t t0; char res[DG_N][24]; } dg D_BSS;
static char dg_t[FW_NAME] D_BSS;
static const char dg_name[DG_N][12] D_DATA = {"canciones", "artistas", "álbumes", "ruta 0", "artista 0", "álbum 0", "ruta actual", "volumen", "cpu0"};

static void D_CODE dg_put(int i, const char *a, int num, uint32_t ms) {
	char *o = dg.res[i]; int n = 0;
	while (*a && n < 12) o[n++] = *a++;
	if (num >= 0) { if (n) o[n++] = ' '; char b[12]; fmt_u(b, (unsigned)num, 1); for (int k = 0; b[k] && n < 17; k++) o[n++] = b[k]; }
	if (ms) { o[n++] = ' '; char b[12]; fmt_u(b, ms, 1); for (int k = 0; b[k] && n < 20; k++) o[n++] = b[k]; o[n++] = 'm'; o[n++] = 's'; }
	o[n] = 0;
}
static const char *D_CODE dg_base(const char *a) { const char *b = a; for (const char *q = a; *q; q++) if (*q == '\\') b = q + 1; return b; }
static void D_CODE diag_poll(void) {                                       /* has the answer to the current test arrived? */
	int i = dg.pending; if (i < 0) return;
	char *t = dg_t; const volatile char *r = 0; int got = 0, cnt = 0;
	switch (i) {
	case 3: if ((r = fw_q_paths(0, 1, &got))) { fw_copy_v(t, got > 0 ? r : DS(""), FW_NAME); dg_put(i, t[0] ? dg_base(t) : DS("fallo"), -1, fw_now - dg.t0); } break;
	case 4: if ((r = fw_q_row(0, 0, &cnt))) { fw_copy_v(t, r, FW_NAME); dg_put(i, t[0] ? t : DS("fallo"), cnt, fw_now - dg.t0); } break;
	case 5: if ((r = fw_q_row(1, 0, &cnt))) { fw_copy_v(t, r, FW_NAME); dg_put(i, t[0] ? t : DS("fallo"), cnt, fw_now - dg.t0); } break;
	case 6: if ((r = fw_q_cur(fw_list(), fw_index()))) { fw_copy_v(t, r, FW_NAME); dg_put(i, t[0] ? dg_base(t) : DS("fallo"), -1, fw_now - dg.t0); } break;
	default: return;
	}
	if (r) dg.pending = -1;
	else if (fw_now - dg.t0 > 5000) { dg_put(i, DS("sin respuesta"), -1, 0); dg.pending = -1; }
}
static void D_CODE diag_step(void) {
	int i = dg.step % DG_N;
	dg.res[i][0] = '.'; dg.res[i][1] = '.'; dg.res[i][2] = '.'; dg.res[i][3] = 0;
	dg.pending = -1; dg.t0 = fw_now;
	switch (i) {
	case 0: dg_put(i, DS(""), fw_db_count(), 0); break;
	case 1: dg_put(i, DS(""), fw_artist_count(), 0); break;
	case 2: dg_put(i, DS(""), fw_album_count(), 0); break;
	case 6: if (!fw_total()) { dg_put(i, DS("sin lista"), -1, 0); break; } dg.pending = i; break;
	case 7: dg_put(i, DS(""), fw_volume(), 0); break;
	case 8: dg_put(i, fw_cpu0_alive() ? DS("vivo") : DS("PARADO"), (int)(BOX->beat % 100000), 0); break;
	default: dg.pending = i;
	}
	dg.step++;
}
static void D_ENTRY diag_enter(uint32_t now) { (void)now; dg.step = 0; dg.pending = -1; for (int i = 0; i < DG_N; i++) dg.res[i][0] = 0; }
static int D_ENTRY diag_busy(void) { return 0; }
static int D_ENTRY diag_input(int k, uint32_t now) {
	(void)now;
	if (k == UI_K_LEFT || k == UI_K_UP) return 1;
	if (k == UI_K_OK || k == UI_K_RIGHT) diag_step();
	return 0;
}
static void D_ENTRY diag_tick(uint32_t now) {
	diag_poll();
	clear(C_BG);
	text(3, 15, DS("// diagnóstico"), 1, C_DIM);
	char b[16]; int x;
	x = text(3, 26, DS("fot"), 1, C_MUTED); fmt_u(b, fwd.frames, 1); x = text(x + 4, 26, b, 1, C_TEXT);
	x = text(x + 6, 26, DS("resc"), 1, C_MUTED); fmt_u(b, fwd.recov, 1); text(x + 4, 26, b, 1, fwd.recov ? C_DANGER : C_TEXT);
	x = text(3, 36, DS("db"), 1, C_MUTED); fmt_u(b, *(volatile uint8_t *)0x81F660, 1); x = text(x + 4, 36, b, 1, C_TEXT);
	x = text(x + 6, 36, DS("est"), 1, C_MUTED); fmt_u(b, (unsigned)fw_state(), 1); x = text(x + 4, 36, b, 1, C_TEXT);
	x = text(x + 6, 36, DS("lst"), 1, C_MUTED); fmt_u(b, (unsigned)fw_list(), 1); text(x + 4, 36, b, 1, C_TEXT);
	x = text(3, 46, DS("idx"), 1, C_MUTED); fmt_u(b, (unsigned)fw_index(), 1); x = text(x + 4, 46, b, 1, C_TEXT);
	x = text(x, 46, DS("/"), 1, C_DIM); fmt_u(b, (unsigned)fw_total(), 1); x = text(x, 46, b, 1, C_TEXT);
	x = text(x + 6, 46, DS("modo"), 1, C_MUTED); fmt_u(b, (unsigned)fw_mode(), 1); text(x + 4, 46, b, 1, C_TEXT);
	x = text(3, 16 + 135, DS("c0"), 1, C_MUTED); fmt_u(b, BOX->ncmd, 1); x = text(x + 4, 151, b, 1, C_TEXT);
	x = text(x + 4, 151, DS("q"), 1, C_MUTED); fmt_u(b, BOX->nq, 1); x = text(x + 4, 151, b, 1, C_TEXT);
	x = text(x + 4, 151, DS("esp"), 1, C_MUTED); fmt_u(b, BOX->nskip, 1); text(x + 4, 151, b, 1, BOX->nskip ? C_DANGER : C_TEXT);
	hline(0, 56, UI_W, C_LINE);
	for (int i = 0; i < DG_N; i++) {
		int y = 59 + i * 10, cur = i == dg.step % DG_N;
		text(3, y, dg_name[i], 1, cur ? C_ACCENT : C_DIM);
		if (dg.res[i][0]) {
			int w = text_w(dg.res[i], 1), xx = UI_W - 3 - w; if (xx < 66) xx = 66;
			text_clip_d(xx, y, dg.res[i], C_TEXT, 66, UI_W - 2);
		}
	}

	draw_status_path(now, DS("~/diag"));
}
/* entry table (at the start of the loaded chunk: core/overlay.h) */
static const app_api_t OSEC(".ova_diag.head") __attribute__((used)) diag_api = {APP_MAGIC + APP_ID_DIAG, diag_enter, diag_input, diag_tick, diag_busy};
#endif
