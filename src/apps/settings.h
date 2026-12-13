/* SETTINGS APP: language, interface colour (10), screen off after…, brightness, default player view, rebuild the
 * music library, and info. Changes are visible at once and saved to flash when leaving (core/config.h, opt[]).
 *   MENU/VOL up/down (MENU on the first row = exit) · ⏮/⏭ change the value · CENTRE = change / rebuild /
 *   on "done", save and exit.
 * Loadable app (core/overlay.h): everything lives in the .ova_settings chunk; its state resets when opened. */
#ifndef MAV_SETTINGS_H
#define MAV_SETTINGS_H
#include "menu.h"
#include "music.h"
#include "../core/overlay.h"
#include "../core/version.h"

#define J_CODE  OSEC(".ova_settings.text")
#define J_ENTRY OSEC(".ova_settings.text") __attribute__((noinline))
#define J_DATA  OSEC(".ova_settings.rodata")
#define J_BSS   OSEC(".ova_settings.data")
#define JS(s) OSTR(".ova_settings.rodata", s)

enum { JR_LANGUAGE, JR_COLOR, JR_SCREEN, JR_BRIGHTNESS, JR_VIEW, JR_LIBRARY, JR_DONE, JR_N };
static const char aj_label[JR_N][14] J_DATA = {"idioma", "color", "apagar tras", "brillo", "vista", "música", "listo ♥"};
static const char aj_lang[LANG_N][12] J_DATA = {"español", "english", "português", "français"};   /* each one written in its own language */
static const char aj_theme[THEME_N][10] J_DATA = {"azul", "verde", "amarillo", "naranja", "rojo", "rosa", "morado", "turquesa",
	"lima", "plata"};
static const char aj_off[SCR_OFF_N][8] J_DATA = {"15 s", "30 s", "1 min", "2 min", "5 min", "nunca"};
static const char aj_view[3][12] J_DATA = {"ecualizador", "fiesta", "ondas"};

static struct { int row; uint32_t t0, msg_t0; const char *msg; } aj J_BSS;

static void J_CODE aj_say(const char *m, uint32_t now) { aj.msg = m; aj.msg_t0 = now; }
static void J_CODE aj_change(int d, uint32_t now) {
	switch (aj.row) {
	case JR_LANGUAGE: { int l = (cfg_lang() + LANG_N + d) % LANG_N; cfg_set_lang(l); ui_lang = (uint8_t)l; break; }
	case JR_COLOR: { int t = (cfg_theme() + THEME_N + d) % THEME_N; cfg_set_theme(t); ui_set_theme(t); break; }
	case JR_SCREEN: cfg_set_scr_off((cfg_scr_off() + SCR_OFF_N + d) % SCR_OFF_N); break;
	case JR_BRIGHTNESS: { int b = imax(1, imin(10, cfg_bright() + d)); cfg_set_bright(b); fw_backlight(b * 10); break; }
	case JR_VIEW: { int v = (cfg_view() + 3 + d) % 3; cfg_set_view(v); mus.view = v; break; }
	case JR_LIBRARY:
		if (!fw_db_ready()) aj_say(JS("ya estoy leyendo la tarjeta..."), now);
		else { fw_db_scan(); music_lib_reset(); aj_say(JS("leyendo la tarjeta... ♥"), now); }
		break;
	}
}

/* ---------- input ---------- */
static void J_ENTRY aj_enter(uint32_t now) { aj.row = 0; aj.t0 = now; aj.msg = 0; }
/* 1 = exit (mav.h saves if anything changed) */
static int J_ENTRY aj_input(int k, uint32_t now) {
	switch (k) {
	case UI_K_UP: if (aj.row == 0) return 1; aj.row--; break;
	case UI_K_DOWN: case UI_K_HOLD: case UI_K_REPEAT: if (aj.row < JR_N - 1) aj.row++; break;
	case UI_K_LEFT: if (aj.row != JR_LIBRARY && aj.row != JR_DONE) aj_change(-1, now); break;
	case UI_K_RIGHT: if (aj.row != JR_DONE) aj_change(1, now); break;
	case UI_K_OK: if (aj.row == JR_DONE) return 1; aj_change(1, now); break;
	}
	return 0;
}

/* ---------- drawing ---------- */
static void J_CODE aj_value(int r, char *v) {
	v[0] = 0;
	switch (r) {
	case JR_LANGUAGE: cfg_copy_str(v, aj_lang[cfg_lang()], 16); break;
	case JR_COLOR: cfg_copy_str(v, aj_theme[cfg_theme()], 16); break;
	case JR_SCREEN: cfg_copy_str(v, aj_off[cfg_scr_off()], 16); break;
	case JR_BRIGHTNESS: { int n = 0, b = cfg_bright() * 10; if (b >= 100) v[n++] = '1'; if (b >= 10) v[n++] = (char)('0' + b / 10 % 10); v[n++] = '0';
		v[n++] = ' '; v[n++] = '%'; v[n] = 0; break; }
	case JR_VIEW: cfg_copy_str(v, aj_view[cfg_view()], 16); break;
	case JR_LIBRARY: cfg_copy_str(v, JS("releer sd"), 16); break;
	}
}
static void J_CODE aj_list(uint32_t now) {
	rrect_fill(3, 15, 122, 91, 5, C_PANEL); rrect(3, 15, 122, 91, 5, C_LINE2);
	for (int r = 0; r < JR_N; r++) {
		int y = 19 + r * 11, on = r == aj.row;
		if (on) { rrect_fill(5, y - 2, 118, 11, 3, C_PANEL2); vline(5, y - 1, 9, C_ACCENT); }
		text(9, y, aj_label[r], 1, on ? C_TEXT : C_MUTED);
		char v[16]; aj_value(r, v);
		int vw = text_w(v, 1), vx = 113 - vw;
		text(vx, y, v, 1, r == JR_DONE ? C_PINK : on ? C_ACCENT : C_DIM);
		if (r == JR_COLOR) { fill(vx - 10, y + 1, 7, 6, C_ACCENT); rect(vx - 11, y, 9, 8, C_LINE2); }
		if (r == JR_BRIGHTNESS) for (int i = 0; i < 10; i++)                     /* brightness bars */
			fill(vx - 32 + i * 3, y + 7 - i * 6 / 9, 2, 1 + i * 6 / 9, i < cfg_bright() ? C_ACCENT2 : C_LINE2);
		if (on && r != JR_DONE && r != JR_LIBRARY) {                       /* < > */
			int nb = (int)(now / 400 % 2), lx = r == JR_COLOR ? vx - 18 : r == JR_BRIGHTNESS ? vx - 40 : vx - 7;
			text(lx - nb, y, "<", 1, C_ACCENT2); text(116 + nb, y, ">", 1, C_ACCENT2);
		}
	}
	const char *h = aj.row == JR_DONE ? JS("CENTRO = guardar") : aj.row == JR_LIBRARY ? JS("CENTRO = releer la sd") :
	                aj.row == JR_SCREEN ? JS("si no la tocas, duerme") : aj.row == JR_VIEW ? JS("vista de música") : JS("< > cambiar");
	text_center(64, 96, h, 1, C_DIM);
}
static void J_CODE aj_preview(uint32_t now) {                      /* the colour in action: equalizer + info */
	for (int i = 0; i < 13; i++) {
		int h = 3 + (isin((int)((now / 5 + (uint32_t)i * 47) % 360)) + 1024) * 14 / 2048;
		int x = 12 + i * 8, y = 128 - h;
		fill(x, y + 2, 5, h - 2, C_ACCENT2); fill(x, y, 5, 2, C_ACCENT);
	}
	hline(8, 129, 112, C_LINE2);
	char t[40]; int n = 0;
	fmt_u(t, (unsigned)fw_db_count(), 1); while (t[n]) n++;
	const char *a = tr(JS(" canciones · ")); while (*a) t[n++] = *a++;
	fmt_u(t + n, (unsigned)home.battery, 1); while (t[n]) n++;
	a = JS(" %"); while (*a) t[n++] = *a++;
	t[n] = 0;
	text_center(64, 133, t, 1, C_MUTED);
	if (aj.msg && now - aj.msg_t0 < 3000) text_center(64, 143, aj.msg, 1, C_ACCENT);
	else {                                                         /* about: version · author · made real with AI */
		int k = (int)(now / 3000 % 3);
		text_center(64, 143, k == 0 ? JS(MAV_NAME_VERSION) : k == 1 ? JS("por mrdavidalv") : JS("hecho realidad con IA"), 1, C_DIM);
	}
}
static void J_ENTRY aj_tick(uint32_t now) {
	clear(C_BG);
	for (int y = 112; y < 128; y += 6) for (int x = 6; x < UI_W - 4; x += 8) px(x, y, C_GRID);
	aj_preview(now);
	aj_list(now);
	draw_status_path(now, JS("~/ajustes"));
}
static int J_ENTRY aj_busy(void) { return 1; }                     /* holding MENU does not reboot here (MENU = up) */

/* entry table (at the start of the loaded chunk: core/overlay.h) */
static const app_api_t OSEC(".ova_settings.head") __attribute__((used)) settings_api = {APP_MAGIC + APP_ID_SETTINGS, aj_enter, aj_input, aj_tick, aj_busy};

#endif
