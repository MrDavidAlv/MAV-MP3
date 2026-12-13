/* BLUETOOTH APP — connect headphones and speakers with the firmware's own Bluetooth (platform/fw.h).
 * List: [Bluetooth on/off] · [search devices] · paired (connected / connecting / paired) · found.
 * The on/off switch ("it also drains the battery: sometimes I use wired headphones") is stored in the settings; if the
 * firmware switches it on by itself (at boot, when there are paired devices), bt_background switches it off again.
 * MENU/VOL = up/down · CENTRE or ⏭ = search / connect / disconnect · hold VOL = forget (paired) · ⏮ = back (stops
 * searching). Audio moves to the headphones as soon as they connect (the firmware's A2DP). */
#ifndef MAV_BLUETOOTH_H
#define MAV_BLUETOOTH_H
#include "../pets/home.h"
#include "../platform/fw.h"

#define BT_MAX 12
static struct {
	int sel, top, n, scanning, confirm;
	uint32_t scan_t0, toast_t0, enter_t0, confirm_t0, conn_t0;
	const char *toast;
	bt_dev_t dev[BT_MAX];
} bt;

static void bt_say(const char *m, uint32_t now) { bt.toast = m; bt.toast_t0 = now; }
static void bt_name(const bt_dev_t *d, char *out) {                 /* name or, if it has none, its address */
	if (d->name[0]) { fw_copy(out, d->name, 32); return; }
	static const char hx[] = "0123456789ABCDEF";
	int k = 0;
	for (int i = 0; i < 6; i++) { out[k++] = hx[d->addr[i] >> 4]; out[k++] = hx[d->addr[i] & 15]; if (i < 5) out[k++] = ':'; }
	out[k] = 0;
}
static const bt_dev_t *bt_connected(void) {
	for (int i = 0; i < bt.n; i++) if (bt.dev[i].paired && bt.dev[i].state == 2) return &bt.dev[i];
	return 0;
}

static int bt_same(const uint8_t *a, const uint8_t *b) { for (int i = 0; i < 6; i++) if (a[i] != b[i]) return 0; return 1; }
/* read the firmware lists; a device that is already paired is not listed again as "new" while searching (pairing
 * it again as new is what left its key unsaved) */
static void bt_refresh(void) {
	int n = fw_bt_list(bt.dev, BT_MAX), m = 0;
	for (int i = 0; i < n; i++) {
		int dup = 0;
		if (!bt.dev[i].paired) for (int j = 0; j < n; j++) if (bt.dev[j].paired && bt_same(bt.dev[j].addr, bt.dev[i].addr)) dup = 1;
		if (!dup) bt.dev[m++] = bt.dev[i];
	}
	bt.n = m;
}
/* in the background (any screen): the status-bar icon, keep it off if you switched it off (or on, if you switched it
 * on and it was closing), and once headphones have been connected for 4 s, save the paired list with their current key
 * (fw_bt_save), once per connection → next time they reconnect without pairing */
static struct { uint8_t addr[6]; int on, saved, want_on; uint32_t t0, last, cmd_t; } bts;
static void bt_background(uint32_t now) {
	if (now - bts.last < 500) return;
	bts.last = now;
	int st = fw_bt_state();
	if (cfg_bt_off()) {                                               /* you switched it off: keep it off */
		bts.want_on = 0;
		if (st != 0 && st != 4 && now - bts.cmd_t > 3000) { bts.cmd_t = now; fw_bt_off(); }
	} else if (bts.want_on) {                                         /* you switched it on: until it is on */
		if (st != 0) bts.want_on = 0;
		else if (now - bts.cmd_t > 3000) { bts.cmd_t = now; fw_bt_on(); }
	}
	if (st == 0) { bts.on = 0; status_bt = 0; return; }
	bt_refresh();
	const bt_dev_t *c = bt_connected();
	status_bt = c ? 2 : 1;
	if (!c) { bts.on = 0; return; }
	if (!bts.on || !bt_same(bts.addr, c->addr)) { for (int i = 0; i < 6; i++) bts.addr[i] = c->addr[i]; bts.on = 1; bts.saved = 0; bts.t0 = now; }
	else if (!bts.saved && now - bts.t0 >= 4000) { fw_bt_save(); bts.saved = 1; }
}

static void bt_enter(uint32_t now) {
	bt.enter_t0 = now; bt.sel = 0; bt.top = 0; bt.confirm = 0;
	if (fw_bt_state() == 0 && !cfg_bt_off()) { fw_bt_on(); bt_say("encendiendo bluetooth...", now); }
}
/* The search ends by itself (the firmware has no "stop searching": it never sends HCI 0x0402). 0xD44A64, once used to
 * "stop", actually SWITCHES BLUETOOTH OFF (the "OnOff" switch on the stock page, 0xD38B34): calling it on connect froze
 * the manager in state 4 (see docs). */
static void bt_leave(void) { bt.scanning = 0; }
static int bt_rows(void) { return cfg_bt_off() ? 1 : bt.n + 2; }      /* switch · search · devices */
static void bt_toggle(uint32_t now) {
	cfg_dirty = 1; bt.scanning = 0; bt.confirm = 0;
	if (cfg_bt_off()) { cfg_set_bt_off(0); bts.want_on = 1; bts.cmd_t = now; fw_bt_on(); bt_say("encendiendo bluetooth...", now); }
	else { cfg_set_bt_off(1); bts.cmd_t = now; fw_bt_off(); bt.sel = 0; bt.top = 0; bt_say("bluetooth apagado", now); }
}
/* like the firmware's 0xD447A8: is any device connecting (3) or in state 1? → no other connection can be requested */
static int bt_busy(void) { for (int i = 0; i < bt.n; i++) if ((bt.dev[i].state & 0xFD) == 1) return 1; return 0; }

/* returns 1 to go back to the menu */
static int bt_input(int k, uint32_t now) {
	int rows = bt_rows();                                         /* row 0 = switch, 1 = search */
	if (k == UI_K_REPEAT) return 0;                               /* held VOL: only HOLD counts (forget) */
	if (bt.confirm && k != UI_K_OK && k != UI_K_RIGHT) bt.confirm = 0;
	switch (k) {
	case UI_K_LEFT: bt_leave(); return 1;
	case UI_K_UP: bt.sel = (bt.sel + rows - 1) % rows; break;
	case UI_K_DOWN: bt.sel = (bt.sel + 1) % rows; break;
	case UI_K_HOLD:                                               /* forget a paired device (asks for confirmation) */
		if (bt.sel > 1 && bt.dev[bt.sel - 2].paired) { bt.confirm = 1; bt.confirm_t0 = now; bt_say("CENTRO = olvidar", now); }
		break;
	case UI_K_OK: case UI_K_RIGHT:
		if (bt.sel == 0) bt_toggle(now);
		else if (cfg_bt_off()) break;
		else if (bt.sel == 1) {
			if (fw_bt_state() == 0) { fw_bt_on(); bt_say("encendiendo bluetooth...", now); }
			else if (fw_bt_state() != 1 || !fw_bt_idle()) bt_say("bluetooth ocupado, espera", now);
			else { fw_bt_scan(); bt.scanning = 1; bt.scan_t0 = now; bt_say("buscando... pon tus audífonos en modo emparejar", now); }
		} else {
			const bt_dev_t *d = &bt.dev[bt.sel - 2];
			if (bt.confirm) {                                     /* the Bluetooth task deletes it (and saves the list to flash) */
				bt.confirm = 0;
				if (fw_bt_state() != 1) bt_say("bluetooth ocupado, espera", now);
				else { fw_bt_forget(d); bt_say("olvidando...", now); }
			}
			else if (d->paired && d->state == 2) { fw_bt_disconnect(d); bt_say("desconectando...", now); }
			else if (fw_bt_state() == 0) { fw_bt_on(); bt_say("encendiendo bluetooth...", now); }
			else if (fw_bt_state() != 1) bt_say("reiniciando bluetooth, espera", now);
			else if (bt_busy() || (bt.conn_t0 && (int32_t)(now - bt.conn_t0) < 15000)) bt_say("conectando, espera ♥", now);
			else if (bt.scanning || !fw_bt_idle()) { fw_bt_connect(d); bt.conn_t0 = now | 1; bt_say("conecto al terminar la búsqueda... ♥", now); }
			else { fw_bt_connect(d); bt.conn_t0 = now | 1; bt_say("conectando... ♥", now); }
		}
		break;
	}
	return 0;
}

static void bt_icon(int x, int y, uint16_t c) {                    /* small Bluetooth rune (7×9) */
	vline(x + 3, y, 9, c); line(x + 3, y, x + 6, y + 2, c); line(x + 6, y + 2, x, y + 6, c);
	line(x + 3, y + 8, x + 6, y + 6, c); line(x + 6, y + 6, x, y + 2, c);
}

static void bt_tick(uint32_t now) {
	bt_refresh();
	if (bt.scanning && (fw_bt_idle() || now - bt.scan_t0 > 20000) && now - bt.scan_t0 > 1500) bt.scanning = 0;
	if (bt.confirm && now - bt.confirm_t0 > 3000) bt.confirm = 0;
	if (bt.sel >= bt_rows()) bt.sel = bt_rows() - 1;
	clear(C_BG);
	/* header: Bluetooth state */
	int st = fw_bt_state();
	const char *sl = st == 0 ? "apagado" : st == 4 ? "reiniciando" : bt.scanning ? "buscando" : st == 1 ? "listo" : "ocupado";
	text(3, 15, "// bluetooth", 1, C_DIM);
	text(UI_W - 3 - text_w(sl, 1), 15, sl, 1, st == 0 ? C_DANGER : C_ACCENT);
	/* "connected to…" card with waves */
	const bt_dev_t *c = bt_connected();
	rrect_fill(3, 26, UI_W - 6, 24, 4, C_PANEL2);
	rrect(3, 26, UI_W - 6, 24, 4, c ? C_ACCENT : C_LINE2);
	bt_icon(9, 33, c ? C_ACCENT : C_DIM);
	if (c) {
		for (int k = 0; k < 2; k++) {
			int ph = (int)((now / 6 + k * 180) % 360), r = 7 + ph * 6 / 360, a = 256 - ph * 256 / 360;
			arc(12, 37, r, -40, 40, C_ACCENT, a);
		}
		char nm[32]; bt_name(c, nm);
		text(24, 29, "conectado a", 1, C_MUTED);
		text_clip_d(24, 39, nm, C_TEXT, 24, UI_W - 6);
	} else text(24, 34, st == 0 ? "bluetooth apagado" : "sin audífonos", 1, C_MUTED);
	/* list */
	int rows = (UI_H - 56) / 11, n = bt_rows();
	if (bt.sel < bt.top) bt.top = bt.sel;
	if (bt.sel >= bt.top + rows) bt.top = bt.sel - rows + 1;
	for (int r = 0; r < rows; r++) {
		int i = bt.top + r;
		if (i >= n) break;
		int y = 55 + r * 11, sel = i == bt.sel;
		if (sel) { fill(0, y, UI_W - 3, 11, C_PANEL2); vline(0, y, 11, C_ACCENT); }
		if (i == 0) {                                             /* interruptor: bluetooth encendido / apagado */
			int on = !cfg_bt_off(), px = UI_W - 26;
			bt_icon(4, y + 1, on ? (sel ? C_ACCENT : C_TEXT) : C_DIM);
			text(15, y + 2, "bluetooth", 1, sel ? C_ACCENT : C_TEXT);
			rrect_fill(px, y + 1, 18, 9, 4, on ? C_ACCENT2 : C_PANEL); rrect(px, y + 1, 18, 9, 4, on ? C_ACCENT : C_LINE2);
			circle_fill(on ? px + 13 : px + 4, y + 5, 3, on ? C_WHITE : C_DIM);
			continue;
		}
		if (i == 1) {                                             /* action: search (with a radar while searching) */
			int cx = 8, cy = y + 5;
			if (bt.scanning) for (int k = 0; k < 3; k++) { int ph = (int)((now / 4 + k * 120) % 360); circle(cx, cy, 1 + ph * 4 / 360, C_ACCENT, 256 - ph * 200 / 360); }
			else { circle(cx, cy, 3, sel ? C_ACCENT : C_MUTED, 256); line(cx + 2, cy + 2, cx + 4, cy + 4, sel ? C_ACCENT : C_MUTED); }
			text(15, y + 2, bt.scanning ? "buscando..." : "buscar dispositivos", 1, sel ? C_ACCENT : C_TEXT);
			continue;
		}
		const bt_dev_t *d = &bt.dev[i - 2];
		char nm[32]; bt_name(d, nm);
		const char *rs = d->paired ? (d->state == 2 ? "on" : d->state == 3 ? "..." : "") : (d->state == 3 ? "..." : "nuevo");
		uint16_t ic = d->paired && d->state == 2 ? C_ACCENT : sel ? C_ACCENT : C_MUTED;
		bt_icon(4, y + 1, ic);
		int rw = text_w(rs, 1);
		if (rs[0]) text(UI_W - 6 - rw, y + 2, rs, 1, d->state == 2 ? C_ACCENT : C_DIM);
		text_clip_d(15, y + 2, nm, sel ? C_ACCENT : C_TEXT, 15, UI_W - 9 - rw);
	}
	if (cfg_bt_off()) text_center(64, 85, "ahorrando batería ♥", 1, C_DIM);
	else if (bt.n == 0 && !bt.scanning) text_center(64, 96, "busca tus audífonos ♥", 1, C_DIM);
	if (bt.toast && now - bt.toast_t0 < 2600) {                  /* notice at the bottom */
		fill(0, UI_H - 12, UI_W, 12, C_PANEL); hline(0, UI_H - 12, UI_W, C_LINE);
		text_clip_d(3, UI_H - 10, bt.toast, C_TEXT, 3, UI_W - 3);
	}
	draw_status_path(now, "~/bt");
}
#endif
