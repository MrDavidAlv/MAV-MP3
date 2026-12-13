/* MAV ENTRY POINT: the screen router. HOME ↔ APP MENU ↔ APPS (music, games, companion, Bluetooth, tuner, settings, about),
 * with an iris transition. Driven by the device glue (device/entry.c): ui_init, ui_input, ui_tick.
 * At boot it reads the saved settings (core/config.h, through the cpu0 messenger) while showing the boot image (1.5 s max).
 * Most apps are LOADABLE CHUNKS from flash (core/overlay.h): they are only called through their app_api_t table. */
#ifndef MAV_MAV_H
#define MAV_MAV_H
#include "apps/menu.h"
#include "apps/music.h"
#include "apps/diag.h"
#include "apps/bluetooth.h"
#include "apps/games.h"
#include "apps/companion.h"
#include "apps/settings.h"
#include "apps/toom.h"
#include "apps/arcade.h"
#include "apps/tuner.h"
#include "apps/about.h"

enum { SCR_HOME, SCR_MENU, SCR_MUSIC, SCR_DIAG, SCR_BT, SCR_GAMES, SCR_COMPANION, SCR_SETTINGS, SCR_3D, SCR_ARCADE, SCR_TUNER, SCR_ABOUT };
#define UI_TRANS_MS 280
#define UI_BOOT_MS 1500
static struct {
	int scr, boot; uint32_t t0, boot_t0, seed;
	const app_api_t *app;                                           /* open app (games or companion) */
	cfg_t before;                                                   /* settings when the app was opened (did anything change?) */
	uint32_t key_t, dark_t; int dark;                               /* last key · screen asleep (backlight off) */
} ui;
static int ui_scr_app(int scr) {
	return scr == SCR_GAMES ? APP_ID_GAMES : scr == SCR_COMPANION ? APP_ID_COMPANION : scr == SCR_SETTINGS ? APP_ID_SETTINGS :
	       scr == SCR_DIAG ? APP_ID_DIAG : scr == SCR_3D ? APP_ID_3D : scr == SCR_ARCADE ? APP_ID_ARCADE : scr == SCR_TUNER ? APP_ID_TUNER :
	       scr == SCR_ABOUT ? APP_ID_ABOUT : -1;
}
static int ui_is_app(void) { return ui_scr_app(ui.scr) >= 0 && ui.app; }
/* playing/editing (device/entry.c: holding MENU 4 s does NOT reboot; in the maze and companion MENU = up) */
static int ui_in_game(void) { return ui_is_app() && ui.app->busy(); }

/* ---------- apps cargables (ui/ovl.h) ---------- */
#define OVA_SYMS(n) extern uint8_t __load_start_ova_##n[], __load_stop_ova_##n[];
OVA_SYMS(games) OVA_SYMS(companion) OVA_SYMS(settings) OVA_SYMS(diag) OVA_SYMS(3d) OVA_SYMS(arcade) OVA_SYMS(tuner) OVA_SYMS(about)
extern uint8_t __ova_vma[];
static uint8_t *const app_lo[APP_ID_N] = {__load_start_ova_games, __load_start_ova_companion, __load_start_ova_settings, __load_start_ova_diag, __load_start_ova_3d, __load_start_ova_arcade, __load_start_ova_tuner, __load_start_ova_about};
static uint8_t *const app_hi[APP_ID_N] = {__load_stop_ova_games, __load_stop_ova_companion, __load_stop_ova_settings, __load_stop_ova_diag, __load_stop_ova_3d, __load_stop_ova_arcade, __load_stop_ova_tuner, __load_stop_ova_about};
static int app_cur = -1;
static const app_api_t *app_get(int id) {
	uint8_t *lo = app_lo[id], *hi = app_hi[id];
	if (app_cur != id) {
		app_cur = -1;
		if (!ovl_copy(__ova_vma, lo, (uint32_t)(hi - lo))) return 0;
		app_cur = id;
	}
	const app_api_t *a = (const app_api_t *)__ova_vma;
	return a->magic == APP_MAGIC + (unsigned)id ? a : 0;
}

/* ---------- settings: read at boot, saved when they change (outside the apps) ---------- */
static int ui_cfg_eq(const cfg_t *a, const cfg_t *b) { const uint8_t *x = (const uint8_t *)a, *y = (const uint8_t *)b; for (unsigned i = 0; i < sizeof(cfg_t); i++) if (x[i] != y[i]) return 0; return 1; }
static void ui_cfg_save_tick(void) {
	if (!cfg_dirty || ui_is_app() || BOX->cfg_req) return;
	cfg.sum = cfg_calc(&cfg); cfg_io = cfg; DMB();
	BOX->cfg_req = 2; cfg_dirty = 0;
}
/* SCREEN SLEEP: no key during "screen off after" (settings) → backlight off and no drawing (music keeps playing); the
 * first key only wakes it up. Never while playing a game or on USB. The cpu0 messenger drives the backlight (C_BL). */
static void ui_light(int on, uint32_t now) { ui.dark = !on; ui.dark_t = now; fw_backlight(on ? cfg_bright() * 10 : 0); }
static int ui_sleep_tick(uint32_t now) {                            /* 1 = screen asleep: do not draw */
	if (ui.dark) {
		if (now - ui.dark_t > 2000) ui_light(0, now);              /* in case the firmware turned it back on */
		return 1;
	}
	int s = scr_off_s[cfg_scr_off()];
	if (!s || ui_in_game() || (int32_t)(now - ui.key_t) < s * 1000) return 0;
	ui_light(0, now);
	return ui_sleep_tick(now);
}
static void ui_boot_end(uint32_t now) {
	if (cfg_ok(&cfg_io, SP_N)) cfg = cfg_io;
	{   /* the old default owner name "mario" becomes the new default (once; it is saved) */
		const char *o = CFG_USER_OLD, *u = cfg.user;
		while (*o && *o == *u) { o++; u++; }
		if (!*o && !*u) { cfg_copy_str(cfg.user, CFG_USER_DEFAULT, NAME_BYTES); cfg_dirty = 1; }
	}
	ui.boot = 0;
	ui_set_theme(cfg_theme()); mus.view = cfg_view();                /* interface colour and default player view */
	ui_lang = (uint8_t)cfg_lang();                                    /* language */
	ui_light(1, now); ui.key_t = now;
	home_init(now, ui.seed);                                        /* with your companion */
	ui.scr = SCR_HOME; ui.t0 = now - UI_TRANS_MS;
}

static void ui_init(uint32_t now, uint32_t seed) {
	cfg_defaults(&cfg, SP_GAFITAS, sp_name[SP_GAFITAS]);
	cfg_io.magic = 0;
	ui.seed = seed; ui.boot = 1; ui.boot_t0 = now; ui.app = 0;
	BOX->cfg_req = 1;                                               /* the cpu0 messenger reads the PSMP */
	home_init(now, seed);
	menu_init(now);
	music_init(seed);
	ui.scr = SCR_HOME; ui.t0 = now - UI_TRANS_MS;
}

static void ui_go(int scr, uint32_t now) {
	if (ui_scr_app(scr) >= 0) {
		const app_api_t *a = app_get(ui_scr_app(scr));
		if (!a) { menu_say("¡no pude abrirla! :(", now); return; }  /* (the flash tail is not valid) */
		ui.app = a; ui.before = cfg;
	} else ui.app = 0;
	ui.scr = scr; ui.t0 = now;
	if (scr == SCR_MENU) { if (evil_on) set_act(A_HAPPY, now, 1500); menu_enter(now); }
	else if (scr == SCR_MUSIC) music_enter(now);
	else if (scr == SCR_BT) bt_enter(now);
	else if (ui.app) ui.app->enter(now);
	else home_resume(now);
}
static void ui_app_exit(uint32_t now) {
	int changed = !ui_cfg_eq(&cfg, &ui.before);
	if (changed) cfg_dirty = 1;
	int pet_changed = ui.before.sp != cfg.sp, from = ui.scr;
	ui.app = 0;
	if (app_next >= 0) {                                             /* games → toom / fly / bounce (other overlays) */
		int to = app_next == APP_ID_3D ? SCR_3D : SCR_ARCADE;
		app_next = -1; ui_go(to, now);
		if (ui.scr == to) return;
	} else if (from == SCR_3D || from == SCR_ARCADE) { ui_go(SCR_GAMES, now); if (ui.scr == SCR_GAMES) return; }   /* … and back */
	ui_go(SCR_MENU, now);
	if (pet_changed) change_pet(cfg.sp, now);
	if (changed && ui.before.best[0] == cfg.best[0] && ui.before.best[1] == cfg.best[1] && ui.before.best[2] == cfg.best[2])
		menu_say("¡me encanta! ♥", now + 250);
}

static int usb_connected(void);
static void ui_input(int k, uint32_t now) {
	ui.key_t = now;
	if (ui.dark) { ui_light(1, now); return; }                          /* screen asleep: the first key only wakes it up */
	if (usb_connected() || ui.boot) return;                             /* USB screen / booting: ignore keys */
	if (now - ui.t0 < UI_TRANS_MS / 2) return;                          /* no encadenar transiciones */
	if (ui.scr == SCR_HOME) {
		if (k == UI_K_OK || k == UI_K_HOLD) ui_go(SCR_MENU, now); else home_input(k, now);   /* held VOL = fallback */
	} else if (ui.scr == SCR_MENU) {
		int r = menu_input(k, now);
		if (r == MENU_BACK) ui_go(SCR_HOME, now);
		else if (r == MENU_DIAG) ui_go(SCR_DIAG, now);
		else if (r == MENU_OPEN && menu.sel == APP_MUSIC) ui_go(SCR_MUSIC, now);
		else if (r == MENU_OPEN && menu.sel == APP_SETTINGS) ui_go(SCR_SETTINGS, now);   /* (diagnostics: hold VOL) */
		else if (r == MENU_OPEN && menu.sel == APP_BLUETOOTH) ui_go(SCR_BT, now);
		else if (r == MENU_OPEN && menu.sel == APP_GAMES) ui_go(SCR_GAMES, now);
		else if (r == MENU_OPEN && menu.sel == APP_COMPANION) ui_go(SCR_COMPANION, now);
		else if (r == MENU_OPEN && menu.sel == APP_TUNER) ui_go(SCR_TUNER, now);
		else if (r == MENU_OPEN && menu.sel == APP_ABOUT) ui_go(SCR_ABOUT, now);
	} else if (ui.scr == SCR_BT) { if (bt_input(k, now)) ui_go(SCR_MENU, now); }
	else if (ui_is_app()) { if (ui.app->input(k, now)) ui_app_exit(now); }
	else if (music_input(k, now)) ui_go(SCR_MENU, now);
}

/* iris: background outside the rectangle; the rectangle grows with easing */
static void ui_iris(uint32_t now) {
	uint32_t a = now - ui.t0;
	if (a >= UI_TRANS_MS) return;
	int p = (int)a * 256 / UI_TRANS_MS;
	p = 256 - (256 - p) * (256 - p) / 256;
	int cy = ui.scr == SCR_MENU ? M_CY : ui.scr == SCR_MUSIC ? 87 : 84;
	int hw = 8 + (UI_W / 2 + 4) * p / 256, hh = 8 + (UI_H / 2 + 8) * p / 256;
	int x0 = 64 - hw, x1 = 64 + hw, y0 = cy - hh, y1 = cy + hh;
	fill(0, 0, UI_W, y0, C_BG); fill(0, y1, UI_W, UI_H - y1, C_BG);
	fill(0, y0, x0, y1 - y0, C_BG); fill(x1, y0, UI_W - x1, y1 - y0, C_BG);
	rect(x0, y0, x1 - x0, y1 - y0, C_ACCENT);
}

/* ---------- our own "USB connected" screen (the firmware switches to its page 59; the stock one is never shown) ---------- */
static int usb_connected(void) { return *(volatile uint8_t *)(0x8201E0 + 0x2C) == 59; }
static void usb_screen(uint32_t now) {
	clear(C_BG);
	for (int y = 16; y < 150; y += 8) for (int x = 4; x < UI_W; x += 8) px(x, y, C_GRID);
	int cx = 64, cy = 52;                                           /* USB trident */
	uint16_t c = C_ACCENT;
	line2(cx, cy + 26, cx, cy - 20, c);
	tri_fill(cx - 5, cy - 18, cx + 5, cy - 18, cx, cy - 26, c);
	line2(cx, cy + 6, cx - 14, cy - 4, c); line2(cx - 14, cy - 4, cx - 14, cy - 10, c); circle_fill(cx - 14, cy - 12, 3, c);
	line2(cx, cy + 12, cx + 14, cy + 2, c); line2(cx + 14, cy + 2, cx + 14, cy - 6, c); fill(cx + 11, cy - 11, 7, 6, c);
	circle_fill(cx, cy + 28, 4, c);
	for (int k = 0; k < 3; k++) {                                   /* data waves */
		int ph = (int)((now / 5 + k * 120) % 360), r = 30 + ph * 14 / 360, a = 200 - ph * 200 / 360;
		arc(cx, cy, r, 200, 340, C_ACCENT2, a);
	}
	text_center(64, 92, "USB conectado", 1, C_TEXT);
	text_center(64, 104, "tu SD está en el PC", 1, C_MUTED);
	int b = home.battery;                                           /* battery charging */
	rrect(34, 118, 56, 12, 2, C_LINE2); fill(90, 121, 2, 6, C_LINE2);
	int w = home.charging ? (int)((now / 300) % 6) * 10 : b * 52 / 100;
	fill(36, 120, imin(52, w), 8, home.charging ? C_ACCENT : C_ACCENT2);
	char t[8]; fmt_u(t, (unsigned)b, 1); int n = 0; while (t[n]) n++; t[n] = '%'; t[n + 1] = 0;
	text_center(64, 134, t, 1, C_TEXT);
	draw_status_path(now, "~/usb");
}

/* boot screen while the settings arrive (on the player, the same image as the loading screen) */
static void boot_screen(void) {
	const volatile uint16_t *img = (const volatile uint16_t *)0xD93000;
	for (int i = 0; i < UI_W * UI_H; i++) fb[i] = img[i];
}

static void ui_tick(uint32_t now) {
	fw_now = now;
	if (usb_connected()) { if (ui.dark) ui_light(1, now); ui.key_t = now; usb_screen(now); return; }
	if (ui.boot) {
		if (BOX->cfg_req == 0 || now - ui.boot_t0 >= UI_BOOT_MS) ui_boot_end(now);
		else { boot_screen(); return; }
	}
	ui_cfg_save_tick();
	music_background(now);                                          /* keep the folder and the beat up to date on every screen */
	bt_background(now);                                             /* save the headphones pairing after connecting */
	if (ui_sleep_tick(now)) return;
	if (ui.scr == SCR_HOME) home_tick(now); else if (ui.scr == SCR_MENU) menu_tick(now);
	else if (ui.scr == SCR_BT) bt_tick(now);
	else if (ui_is_app()) ui.app->tick(now); else music_tick(now);
	ui_iris(now);
}

#endif
