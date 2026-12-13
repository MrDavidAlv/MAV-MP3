/* THE cpu0 MESSENGER (MP3): code that runs on the firmware's processor, called from box_work (fw.h) every
 * 100 ms: player control (with "stop" before switching songs), Bluetooth (stack log + classic PIN), settings in the PSMP,
 * backlight, the tuner's microphone, and its installation into the firmware timer MainTaskTimer.
 * (Included only from platform/fw.h, at this point: it relies on what fw.h defined before.) */
#ifndef MAV_CPU0_H
#define MAV_CPU0_H
/* PLAY AN INDEX = 0xD46624 with ONE change of order. The firmware sends "play" to the audio task (0xD45B78) and THEN
 * sets state 5 (PlayWait); the audio task answers "play ok" to MgrTask and 0xD46750 moves 5 → 2. In the stock firmware
 * this runs in MgrTask (priority 3), so the answer waits in its queue. We run in the timer task (priority 1): once we
 * send, the audio task and MgrTask (priority 3) run first, the answer is consumed while the state is still 2/0, and
 * then the 5 is set → it stays in 5 FOREVER (seen on the player: state 5 with the song at second 60) and 0xD46624
 * drops everything else → "I can only pick one song". So here the 5 is set BEFORE sending. The rest is identical:
 * path via 0xD43390, "favourite" via 0xD69F48 (+0x4C), a copy of the path in malloc (MgrTask frees it when it answers),
 * a 24-byte message {1, +2 length, +6 path, +0xA position} passed by value. */
typedef struct { uint32_t w[6]; } as_msg_t;
#define AUD16(o) ((uint32_t)AUD[o] | (uint32_t)AUD[(o) + 1] << 8)
#define fw0_malloc ((void *(*)(uint32_t))0x81B491)
#define fw0_free   ((void (*)(void *))0x81B509)
static XIP void lo_play_idx(uint32_t idx, uint32_t pos) {
	if (AUD[0x28] == FW_WAIT) { aud32w(0x58, idx); return; }   /* like the firmware: only records the index */
	char *path = (char *)fw0_malloc(0xFF);
	if (!path) return;
	for (int k = 0; k < 0xFF; k++) path[k] = 0;
	if (((int (*)(int, int, char *))0xD43391)(AUD[0x32], (int)idx, path) != 1) { fw0_free(path); return; }
	uint32_t like = 0;
	if (((int (*)(const char *, uint32_t *))0xD69F49)(path, &like) == 0) AUD[0x4C] = (uint8_t)(like & 1);
	uint32_t len = 0; while (path[len]) len++;
	len++;
	char *cp = (char *)fw0_malloc(len);
	if (!cp) { fw0_free(path); return; }
	for (uint32_t k = 0; k < len; k++) cp[k] = path[k];
	as_msg_t m; uint8_t *b = (uint8_t *)&m;
	for (int k = 0; k < 24; k++) b[k] = 0;
	b[0] = 1;                                                  /* play */
	b[2] = (uint8_t)len; b[3] = (uint8_t)(len >> 8);
	uint32_t pc = (uint32_t)cp;
	for (int k = 0; k < 4; k++) { b[6 + k] = (uint8_t)(pc >> (8 * k)); b[10 + k] = (uint8_t)(pos >> (8 * k)); }
	uint8_t prev = AUD[0x28];
	AUD[0x28] = FW_WAIT;                                       /* BEFORE sending (see above) */
	DMB();
	if (((int (*)(as_msg_t))0xD45B79)(m) != 0) { AUD[0x28] = prev; fw0_free(cp); }
	else BOX->nplay = BOX->nplay + 1;
	fw0_free(path);
}
static XIP void lo_play_pause(void) {                              /* = 0xD46E0C */
	switch (AUD[0x28]) {
	case FW_STOP: lo_play_idx(AUD16(0x58), aud32(0x38)); break;
	case FW_PAUSE: F0(0xD46D74); break;                        /* resume (only sends; MgrTask sets the state) */
	case FW_PLAY: F0(0xD46D46); break;                         /* pause (same) */
	default: break;                                            /* 5: waiting for the audio task */
	}
}
static XIP void lo_next(void) {                                    /* = 0xD46F00: 0xD436D0 computes the next song for the current mode */
	F0(0xD436D0);
	lo_play_idx(AUD16(0x58), aud32(0x38));
}
static XIP void lo_prev(void) {                                    /* = 0xD46EA0 */
	uint32_t total = aud32(0x5C), idx;
	if (!total) return;
	if (AUD[0x33] == 1) idx = (uint32_t)(aud32(0x48) * 0x425D4u) % total;   /* shuffle */
	else idx = (aud32(0x58) + total - 1) % total;
	aud32w(0x58, idx);
	F0(0xD436BC);
	aud32w(0x40, 0); aud32w(0x38, 0);
	lo_play_idx(AUD16(0x58), 0);
}
static XIP void lo_play(int list, int sel, int j, int count) {      /* like "select" (0xD46DA6) on the stock music page */
	AUD[0x32] = (uint8_t)list;
	if (list == FWL_ARTIST) aud32w(0x70, (uint32_t)sel);
	if (list == FWL_ALBUM) aud32w(0x78, (uint32_t)sel);
	aud32w(0x5C, (uint32_t)count);
	aud32w(0x58, (uint32_t)j); aud32w(0x68, (uint32_t)j);
	aud32w(0x38, 0);
	F0(0xD436BC);
	aud32w(0x40, 0);
	lo_play_idx(AUD16(0x58), 0);
}
/* Safety net: if the state stays at 5 for more than 4 s while the song advances (audio is playing), the answer was
 * lost → do what "PlayWait to Play" does (state 2, +0x60 = 0). */
static XIP void lo_watch(void) {
	static uint32_t t5, pos5;
	if (AUD[0x28] != FW_WAIT) { t5 = 0; return; }
	if (!t5) { t5 = BOX->beat; pos5 = aud32(0x38); return; }
	if (BOX->beat - t5 >= 40 && aud32(0x38) > pos5) { AUD[0x28] = FW_PLAY; aud32w(0x60, 0); BOX->nfix = BOX->nfix + 1; t5 = 0; }
}
static int lo_usb(void) { return *(volatile uint8_t *)(0x8201E0 + 0x2C) == 59; }   /* page 59: the SD belongs to the PC */
static void lo_stop(void) { ((void (*)(void *))0xD46CFD)(0); }   /* stop the audio (type 2) with no pending command; MgrTask → 0 */
static void lo_mode(int m) { F1(0xD43384, m); }
static void lo_vol(int up) { F1(up ? 0xD427B4 : 0xD4284C, 5); }
static void lo_bt_on(void) { if (AUD[0x2F] == 0) F0(0xD44820); }
/* "idle" = the firmware's HCI layer in "Work" ([0x820DBC] = 12; 13 = Inquiry = SEARCHING, 14 = closing, 0–11 = starting;
 * table at 0xD49E82) and no busy link (0xD4473C: none > 2). 0xD4473C alone does NOT see an inquiry in progress (with
 * only that, the app considered a search finished after 1.5 s and the connect request went out mid-inquiry). */
#define BT_HCI_WORK 12
static int lo_bt_idle(void) { return *(volatile uint8_t *)0x820DBC == BT_HCI_WORK && F0(0xD4473C) == 1; }
static void lo_bt_disc(int idx) { F1(0xD44C20, idx); }
/* SWITCH BLUETOOTH OFF, like the "OnOff" switch on the stock page (0xD38AF6): if music plays through the headphones
 * (manager 3 = A2dpOk and player 2 = playing, 0xD43164) first move it to the speaker/jack (message 0x0B to the manager,
 * 0xD45B78, 24-byte struct by value), then switch off (0xD44A64 → the BT task closes; with the manager in Ready/A2dp*
 * the "bt_close" notice leaves it at 0 = Closed, 0xD45D4E; only "Reboot" switches it on again). */
typedef struct { uint8_t b[24]; } mgr_msg_t;
static XIP void lo_bt_off(void) {
	if (AUD[0x2F] == 0) return;
	if (AUD[0x2F] == 3 && AUD[0x28] == 2) {
		mgr_msg_t m; for (int i = 0; i < 24; i++) m.b[i] = 0;
		m.b[0] = 0x0B;
		((void (*)(mgr_msg_t))0xD45B79)(m);
	}
	F0(0xD44A64);
}
static void lo_bt_save(void) { F0(0xD4CA6C); }
/* Rebuild the library: mgr_build(0x3FF) = 0xD0762C, the same as the button on the stock music page (0xD3D81E →
 * 0xD07668): creates DbsTask (0xD04460) and sends it "build" with every module (bit 0 audio, 1 album, 2 artist, 3 video,
 * 4 image, 5 ebook, 6 recordings, 7 favourites, 8 tags, 9 folders). Only while DbsTask is idle (0x81F660 = 0). */
static XIP int lo_db_scan(void) { return *(volatile uint8_t *)0x81F660 == 0 ? F1(0xD0762C, 0x3FF) : -100; }
/* SCREEN BACKLIGHT: firmware PWM 0x8141A8(channel 3, period 0xBB80, duty). 0x808720(level) does the same with
 * duty = level × 480 and stores the level at [0x81D3F4] (and posts a notice); 0x808780 = duty 0 (off) and 0x808764 =
 * back to the stored level: that is how the firmware itself switches it. Here: direct duty + stored level. */
static XIP void lo_bl(int pct) {
	if (pct > 100) pct = 100;
	if (pct > 0) *(volatile uint32_t *)0x81D3F4 = (uint32_t)pct;
	((void (*)(int, int, int))0x8141A9)(3, 0xBB80, pct > 0 ? pct * 480 : 0);
}
/* Settings in the firmware's PSMP (key-value store in flash at 0x1FC000; the same one that keeps volume and paired
 * headphones): psmp_get(key, buf, n) = 0xD7862C (>0 = bytes read) · psmp_set(key, buf, n) = 0xD78640 (0 = ok). */
static XIP int lo_cfg_load(void) { return ((int (*)(const char *, void *, uint32_t))0xD7862Du)(CFG_KEY, &cfg_io, sizeof cfg_io); }

/* BLUETOOTH: FIRMWARE STACK LOG + CLASSIC PIN. The firmware picks SSP or PIN with a GLOBAL setting ([0x820DBC+0x28] = 1,
 * SSP on, 0xD4903C), so every connection goes to "SsPair" (state 7 at link+4, 0xD49546). SsPair handles events 0x05/
 * 0x06/0x0E/0x0F/0x17/0x18/0x31… but the PIN REQUEST (HCI event 0x16) ends in "rcv unknown evt" (0xD4959C) and the
 * firmware never answers it (HCI 0x040D) → a device using classic PIN pairing cannot pair.
 * - LOG: the ROM printf (0x2B0) calls [0x800830] (the firmware's lock, 0x815671) before every message, with its frame
 *   on the stack (format at sp+0x40, arguments after it). btl_pre goes there: it calls the lock, stores format and
 *   arguments in btl (byte dumps "-%02x" are merged) and empties the format (no time wasted on the UART). It only acts
 *   when called from that point of printf (lr = 0x2C3). Byte 0x82AB59 ("disp_K", debug message selector, 0xD0638E) =
 *   '0' enables the Bluetooth stack messages. Cleared on every search; tools/device_status.sh turns it into text.
 *   Our own marks: "#ui ...".
 * - PIN: if the log shows "rcv unknown evt = 0x16" (or "rcv event code 0x16") right after the link's BD_ADDR, the
 *   messenger answers 0x040D with "0000" (if the same device asks again: "1234", "8888", "1111"). The command sender
 *   (0x80EF72) takes its own mutex: it is called from the messenger, never from inside printf. */
#define BT_LINKS (*(volatile uint32_t *)(0x820DBC + 0x40))
#define hci_cmd ((int (*)(uint32_t, uint32_t, const void *))0x80EF73)
#define PF_PRE (*(volatile uint32_t *)0x800830)
#define PF_LOCK 0x815671u
#define BT_DISPK (*(volatile uint8_t *)0x82AB59)
#define BTL_WORDS 200
#define BTL_BD_FMT 0xCB5DCCu                                    /* "-BD_ADDR[%02X:...]" (from link+0x25 down to +0x20) */
static struct { uint32_t n, lost, run, beat, words; uint32_t w[BTL_WORDS]; } btl;
__attribute__((used)) static const char btl_empty[1] = "";
static uint8_t btl_bd[6], btl_pin_addr[6]; static uint32_t btl_bd_age = 99, btl_pin_req, btl_quiet, btl_t_reset;
#define BTL_REBOOT_ON 0xCB5C45u                                /* "-BT Reboot time on!! restart bt" … */
#define BTL_REBOOT_OK 0xCB5262u                                /* … "-BT Reboot ok!": what comes in between (HCI start-up) is not logged */
static const char bt_pins[4][5] = {"0000", "1234", "8888", "1111"};
static struct { uint8_t addr[6]; int tries; } btp;
static struct { int paired, idx, mgr, l1, l2, node; } btw = {-1, -1, -1, -1, -1, -1};
static uint32_t btl_irq_off(void) { uint32_t p; __asm volatile("mrs %0, primask\n\tcpsid i" : "=r"(p) :: "memory"); return p; }
static void btl_irq_on(uint32_t p) { __asm volatile("msr primask, %0" :: "r"(p) : "memory"); }
static int btl_has(const char *s, const char *w) {
	for (int i = 0; i < 120 && s[i]; i++) { int k = 0; while (w[k] && s[i + k] == w[k]) k++; if (!w[k]) return 1; }
	return 0;
}
static void btl_put(uint32_t fmt, int na, const uint32_t *a) {
	uint32_t n = btl.n;
	btl.run = 0;
	if (n + 2 + (uint32_t)na > BTL_WORDS) { btl.lost++; return; }
	btl.w[n] = fmt; btl.w[n + 1] = (btl.beat & 0xFFFF) | (uint32_t)na << 16;
	for (int i = 0; i < na; i++) btl.w[n + 2 + i] = a[i];
	btl.n = n + 2 + (uint32_t)na;
}
static void btl_mark(const char *fmt, uint32_t a0, uint32_t a1, uint32_t a2, uint32_t a3, int na) {
	uint32_t a[4] = {a0, a1, a2, a3}, p = btl_irq_off();
	btl_put((uint32_t)fmt, na, a);
	btl_irq_on(p);
}
__attribute__((used)) static void btl_capture(const uint32_t *sp) {
	uint32_t f = sp[16];
	if (!((f >= 0xC00000 && f < 0xE00000) || (f >= 0x800000 && f < 0x880000))) return;
	const char *s = (const char *)f; const uint32_t *a = sp + 17;
	int na = 0, len = 0;
	for (; len < 120 && s[len]; len++) if (s[len] == '%') { if (s[len + 1] == '%') { len++; continue; } na++; }
	if (na > 6) na = 6;
	if ((s[0] == 'u' && s[1] == 's' && s[2] == 'b') || (s[0] == 's' && s[1] == 'd')) return;   /* USB and SD card: noise */
	uint32_t p = btl_irq_off();
	if (f == BTL_REBOOT_ON) btl_quiet = 1;
	else if (f == BTL_REBOOT_OK) btl_quiet = 0;
	else if (btl_quiet) { btl_irq_on(p); return; }
	if (btl_bd_age < 99) btl_bd_age++;
	if (f == BTL_BD_FMT && na == 6) { for (int i = 0; i < 6; i++) btl_bd[i] = (uint8_t)a[5 - i]; btl_bd_age = 0; }
	else if (na >= 1 && (a[0] & 0xFF) == 0x16 && btl_bd_age <= 1 && (btl_has(s, "unknown evt") || btl_has(s, "rcv event code"))) {
		for (int i = 0; i < 6; i++) btl_pin_addr[i] = btl_bd[i];
		btl_pin_req = 1;
	}
	if (na == 1 && len <= 6 && (btl_has(s, "02x") || btl_has(s, "02X"))) {   /* volcado byte a byte: juntos */
		uint32_t r = btl.run;                                   /* header of the open byte-dump entry (+1 = 0 if none) */
		if (r && btl.w[r - 2] == f && btl.w[r - 1] >> 24 < 255) {
			uint32_t h = btl.w[r - 1], nb = h >> 24, nw = h >> 16 & 0xFF;
			if (nb % 4 == 0) {
				if (btl.n >= BTL_WORDS) { btl.lost++; btl_irq_on(p); return; }
				btl.w[btl.n++] = 0; nw++;
			}
			btl.w[r + nb / 4] |= (a[0] & 0xFF) << 8 * (nb % 4);
			btl.w[r - 1] = (h & 0xFFFF) | nw << 16 | (nb + 1) << 24;
		} else if (btl.n + 3 <= BTL_WORDS) {
			uint32_t n = btl.n;
			btl.w[n] = f; btl.w[n + 1] = (btl.beat & 0xFFFF) | 1u << 16 | 1u << 24; btl.w[n + 2] = a[0] & 0xFF;
			btl.n = n + 3; btl.run = n + 2;
		} else btl.lost++;
	} else btl_put(f, na, a);
	btl_irq_on(p);
}
/* called by the ROM printf (blx r3 at 0x2C0) with its frame on the stack: format at [sp+0x40] when entering here */
__attribute__((naked, used)) static void btl_pre(void) {
	__asm volatile(
		"push {r0-r3, r12, lr}\n\t"
		"ldr r3, =0x815671\n\t"                               /* the original lock, always */
		"blx r3\n\t"
		"ldr r0, [sp, #20]\n\t"
		"ldr r1, =0x2C3\n\t"
		"cmp r0, r1\n\t"
		"bne 1f\n\t"
		"add r0, sp, #24\n\t"
		"bl btl_capture\n\t"
		"pop {r0-r3, r12, lr}\n\t"
		"ldr r5, =btl_empty\n\t"                              /* printf no longer writes anything to the UART */
		"bx lr\n\t"
		"1:\n\t"
		"pop {r0-r3, r12, lr}\n\t"
		"bx lr\n\t"
		".ltorg\n\t");
}
static void btl_reset(void) { uint32_t p = btl_irq_off(); btl.n = 0; btl.lost = 0; btl.run = 0; btl_irq_on(p); }
static int bt_link_ok(uint32_t l) { return l >= 0x800000 && l < 0x880000 && !(l & 3); }
static XIP int bt_node_state(int paired, int idx) {                 /* state (@6) of node idx in the paired/found list */
	uint32_t q = *(volatile uint32_t *)(0x820B78 + (paired ? 0x104 : 0xFC));
	for (int g = 0; bt_link_ok(q) && g < 16; g++, q = *(volatile uint32_t *)q)
		if (*(volatile uint16_t *)(q + 4) == (uint16_t)idx) return *(volatile uint8_t *)(q + 6);
	return 0xFF;
}
static const char BTL_S_CONN[] = "#ui connect: paired=%d idx=%d (manager %d, free %d; not requested unless 1 and 1)";
static const char BTL_S_ST4[] = "#ui manager frozen in 4 with no timer for %d s: arming the restart (like bt_close)";
static uint32_t bt_st4_beat;
static const char BTL_S_STATE[] = "#ui manager %d · link1 %d · link2 %d · node %d";
static const char BTL_S_PIN[] = "#ui PIN \"%s\" sent to %02X:..:%02X (send %d)";
static const char BTL_S_SCAN[] = "#ui scan (manager %d)";
static const char BTL_S_STOP[] = "#ui stop scan (manager %d)";
static XIP void bt_conn_tick(void);
__attribute__((noinline)) static XIP void lo_bt_tick(volatile box_t *x) {
	uint32_t mine = (uint32_t)&btl_pre | 1;
	if (PF_PRE != mine && PF_PRE == PF_LOCK) PF_PRE = mine;        /* (only while the lock is the one we know) */
	if (BT_DISPK != '0') BT_DISPK = '0';
	btl.beat = x->beat; btl.words = BTL_WORDS; x->btl_addr = (uint32_t)&btl;
	/* state changes: manager (+0x2F), the first two HCI links and the node being connected */
	int l1 = 0xFF, l2 = 0xFF; uint32_t l = BT_LINKS;
	if (bt_link_ok(l)) { l1 = *(volatile uint8_t *)(l + 4); l = *(volatile uint32_t *)l; if (bt_link_ok(l)) l2 = *(volatile uint8_t *)(l + 4); }
	int mgr = AUD[0x2F], node = btw.idx >= 0 ? bt_node_state(btw.paired, btw.idx) : 0xFF;
	/* RESCUE: state 4 = "restart Bluetooth"; the manager (0xD44A70, every 200 ms) only counts down [+0x108] and switches it
	 * on (0xD44820) when it reaches 0. That counter is set by the "bt_close" notice (0xD463A0: state 4 + 2 = 400 ms). If
	 * state 4 is entered through a "connect timeout" and that notice never comes, it stays in 4 forever (seen on the player). */
	volatile uint32_t *reboot = (volatile uint32_t *)(0x820B78 + 0x108);
	if (mgr == 4 && *reboot == 0) {
		if (!bt_st4_beat) bt_st4_beat = x->beat | 1;
		else if ((int32_t)(x->beat - bt_st4_beat) >= 30) { *reboot = 2; btl_mark(BTL_S_ST4, 3, 0, 0, 0, 1); bt_st4_beat = 0; }
	} else bt_st4_beat = 0;
	if (mgr != btw.mgr || l1 != btw.l1 || l2 != btw.l2 || node != btw.node) {
		btw.mgr = mgr; btw.l1 = l1; btw.l2 = l2; btw.node = node;
		btl_mark(BTL_S_STATE, (uint32_t)mgr, (uint32_t)l1, (uint32_t)l2, (uint32_t)node, 4);
	}
	bt_conn_tick();
	if (btl_pin_req) {                                         /* a device asked for a PIN (seen in the log) */
		uint32_t p = btl_irq_off(); uint8_t a[6];
		for (int i = 0; i < 6; i++) a[i] = btl_pin_addr[i];
		btl_pin_req = 0; btl_irq_on(p);
		int same = 1;
		for (int i = 0; i < 6; i++) if (btp.addr[i] != a[i]) same = 0;
		if (same) btp.tries++; else { for (int i = 0; i < 6; i++) btp.addr[i] = a[i]; btp.tries = 0; }
		uint8_t q[23];
		for (int i = 0; i < 23; i++) q[i] = 0;
		for (int i = 0; i < 6; i++) q[i] = a[i];
		q[6] = 4;
		const char *pin = bt_pins[btp.tries & 3];
		for (int i = 0; i < 4; i++) q[7 + i] = (uint8_t)pin[i];
		x->pin_n = x->pin_n + 1;
		int r = hci_cmd(0x040D, 23, q);                                /* PIN Code Request Reply */
		x->pin_sent = x->pin_sent + 1; x->pin_last = (uint32_t)r;
		btl_mark(BTL_S_PIN, (uint32_t)pin, a[5], a[0], (uint32_t)r, 4);
	}
}
/* the log is cleared on SEARCH (and on connect only if older than 60 s): it keeps every attempt after a search */
static XIP void lo_bt_scan(void) { btl_reset(); btl_t_reset = BOX->beat; btl_mark(BTL_S_SCAN, AUD[0x2F], 0, 0, 0, 1); if (AUD[0x2F] == 1 && lo_bt_idle()) { F0(0xD447E0); F0(0xD44B8C); } }
/* 0xD44A64 is NOT "stop searching": it SWITCHES BLUETOOTH OFF (OnOff switch on the stock page, 0xD38B34; the
 * manager also uses it before a restart, 0xD44ABA). The UI no longer asks for it; if the command arrives, it is only logged. */
static XIP void lo_bt_stop(void) { btl_mark(BTL_S_STOP, AUD[0x2F], 0, 0, 0, 1); }
/* Connect like the stock page: only with the manager ready (1) and no other device connecting (0xD447A8 = 1; the stock
 * UI requires it for new devices, 0xD39006, and state ≤ 1 for paired ones, 0xD39B50). And with NO SEARCH IN PROGRESS: with
 * the HCI layer in "Inquiry" the firmware drops the request ("-yp3 bt hci Inquiry process type = 0x25 err!!", seen on
 * the player) and 10 s later restarts Bluetooth on "new dev connect timeout". So the request is kept (by ADDRESS: the
 * index may change) and lo_bt_tick sends it as soon as the search ends (max. 20 s). */
static XIP int bt_node(int paired, int idx, const uint8_t *addr) {   /* node by index (addr = 0) or by address → node or 0 */
	uint32_t q = *(volatile uint32_t *)(0x820B78 + (paired ? 0x104 : 0xFC));
	for (int g = 0; q >= 0x800000 && q < 0x880000 && !(q & 3) && g < 16; g++, q = *(volatile uint32_t *)q) {
		volatile uint8_t *n = (volatile uint8_t *)q;
		int hit = 1;
		if (addr) { for (int i = 0; i < 6; i++) if (n[0xC + i] != addr[i]) hit = 0; }
		else hit = *(volatile uint16_t *)(q + 4) == (uint16_t)idx;
		if (hit) return (int)q;
	}
	return 0;
}
static struct { int pending, paired; uint8_t addr[6]; uint32_t t0; } btc;
static const char BTL_S_CWAIT[] = "#ui connect: waiting (manager %d, scan free %d, link free %d)";
static const char BTL_S_CGO[] = "#ui connect NOW: idx=%d (waited %d × 100 ms)";
static const char BTL_S_CGIVE[] = "#ui connect: giving up (%d = 1 no longer in the list, 2 = 20 s without success)";
static XIP void lo_bt_conn(int paired, int idx) {                     /* the Bluetooth log starts here (diagnostics) */
	if ((int32_t)(BOX->beat - btl_t_reset) > 600) { btl_reset(); btl_t_reset = BOX->beat; }
	btw.paired = paired; btw.idx = idx; btw.node = -1;
	int mgr = AUD[0x2F], free_slot = F0(0xD447A8);
	btl_mark(BTL_S_CONN, (uint32_t)paired, (uint32_t)idx, (uint32_t)mgr, (uint32_t)free_slot, 4);
	int n = bt_node(paired, idx, 0);
	if (!n) { btl_mark(BTL_S_CGIVE, 1, 0, 0, 0, 1); return; }
	for (int i = 0; i < 6; i++) btc.addr[i] = ((volatile uint8_t *)n)[0xC + i];
	btc.paired = paired; btc.t0 = BOX->beat; btc.pending = 1;
}
static XIP void bt_conn_tick(void) {                                  /* from lo_bt_tick, every 100 ms */
	if (!btc.pending) return;
	int mgr = AUD[0x2F], idle = lo_bt_idle(), free_slot = F0(0xD447A8), waited = (int)(BOX->beat - btc.t0);
	if (mgr == 1 && idle && free_slot == 1) {
		int n = bt_node(btc.paired, 0, btc.addr);
		btc.pending = 0;
		if (!n) { btl_mark(BTL_S_CGIVE, 1, 0, 0, 0, 1); return; }
		int idx = *(volatile uint16_t *)(n + 4);
		btw.idx = idx;
		btl_mark(BTL_S_CGO, (uint32_t)idx, (uint32_t)waited, 0, 0, 2);
		F1(btc.paired ? 0xD44BDC : 0xD44B98, idx);
	} else if (waited >= 200) { btc.pending = 0; btl_mark(BTL_S_CGIVE, 2, 0, 0, 0, 1); }
	else if (waited == 1) btl_mark(BTL_S_CWAIT, (uint32_t)mgr, (uint32_t)idle, (uint32_t)free_slot, 0, 3);
}
/* forget: 0xD44C4C sends "forget this address" (message 6) to the Bluetooth task, which deletes the key (HCI 0x0C12),
 * the link and the device and saves the list to flash (0xD4AE7A → 0xD4CA6C), only if the link is not busy (≤ 2;
 * otherwise "unpair failed"). With Bluetooth off or frozen the message is lost → only with the manager ready (1). */
static const char BTL_S_FORGET[] = "#ui forget idx=%d (manager %d; not requested unless 1)";
static XIP void lo_bt_forget(int idx) { btl_mark(BTL_S_FORGET, (uint32_t)idx, AUD[0x2F], 0, 0, 2); if (AUD[0x2F] == 1) F1(0xD44C4C, idx); }
static XIP int lo_cfg_save(void) { return ((int (*)(const char *, const void *, uint32_t))0xD78641u)(CFG_KEY, &cfg_io, sizeof cfg_io); }
static int lo_volume(void) { return F0(0xD429E0); }
static int lo_db_ok(void) { return fw_db_ready(); }
static int lo_state(void) { return AUD[0x28]; }
static XIP int lo_paths(int i, char *buf, int n) { return ((int (*)(int, char *, int))0xD69575)(i, buf, n); }   /* one file open */
static XIP int lo_cur(int list, int idx, char *buf) { return ((int (*)(int, int, char *))0xD43391)(list, idx, buf); }
static XIP int lo_row(int album, int i, char *buf, int *count) {
	int r = ((int (*)(int, char *, int))(album ? 0xD695FD : 0xD69641))(i, buf, 1);
	if (r == 1 && buf[0]) *count = ((int (*)(const char *))(album ? 0xD69685 : 0xD696B5))(buf);
	return r;
}
static XIP int lo_owner_path(int album, const char *name, int j, char *buf) {
	return ((int (*)(const char *, int, char *, int))(album ? 0xD69785 : 0xD697D5))(name, j, buf, 1);
}

/* The messenger's PRIVATE STACK. cpu0's timer task ("Tmr Svc") has a 2048-byte stack with the IDLE task's TCB right
 * below; playing (0xD46624 → path from db_audio.db → FatFs) needs ~1.1–1.7 KB (the stock firmware does it in MgrTask,
 * 3 KB, using up to 2 KB). So box_work runs on its own stack: the loader's loading-screen buffer (0x867400–0x867EFF),
 * free as soon as MAV starts (above it, at 0x867F00, the loader's state; MAV ends before 0x867400). It is filled with 0xA5
 * to measure on the device how much is used (fw_stack_used). FreeRTOS's overflow check does not complain: the new stack
 * lies above pxStack and its original area is untouched. */
#define CPU0_STK_LO 0x867400u
#define CPU0_STK_HI 0x867F00u
__attribute__((naked, noinline)) static void cpu0_on_stack(void (*fn)(void), uint32_t top) {
	(void)fn; (void)top;
	__asm volatile("push {r4, lr}\n\t"
	               "mov r4, sp\n\t"                    /* the task's stack */
	               "mov sp, r1\n\t"                    /* → private stack */
	               "blx r0\n\t"
	               "mov sp, r4\n\t"                    /* ← back (r4 is preserved by the callee) */
	               "pop {r4, pc}\n\t");
}
/* The messenger: replaces MainTaskTimer's function (cpu0 FreeRTOS, timer task, every 100 ms); it first does the usual
 * work (0xD04EC5, on its own stack) and then serves the mailbox (on the private stack). */
static void cpu0_tick(void *tmr) {
	((void (*)(void *))BOX->orig)(tmr);
	cpu0_on_stack(box_work, CPU0_STK_HI);
}
/* bytes of the private stack ever used (-1 if none) */
static int fw_stack_used(void) {
	uint32_t lo = BOX->stk_lo, hi = BOX->stk_hi, i = 0;
	if (!lo || hi <= lo) return -1;
	volatile const uint8_t *p = (volatile const uint8_t *)lo;
	while (i < hi - lo && p[i] == 0xA5) i++;
	return (int)(hi - lo - i);
}
/* Install (from cpu1, when MAV starts): find the Timer_t of "MainTaskTimer" (name 0xC2E620, +0x10 = itself,
 * +0x18 period 100, +0x24 function = 0xD04EC5) and replace its function with cpu0_tick. Returns 1 on success. */
static int cpu0_install(void) {
	volatile box_t *x = BOX;
	{ volatile uint8_t *s = (volatile uint8_t *)CPU0_STK_LO; for (uint32_t k = 0; k < CPU0_STK_HI - CPU0_STK_LO; k++) s[k] = 0xA5; }
	x->stk_lo = CPU0_STK_LO; x->stk_hi = CPU0_STK_HI;
	for (uint32_t p = 0x820000; p < 0x850000; p += 4) {
		volatile uint32_t *t = (volatile uint32_t *)p;
		if (t[0] != 0xC2E620u || t[4] != p || t[6] != 100) continue;
		if (t[9] != 0xD04EC5u) return 0;                         /* not the expected function: leave it alone */
		x->orig = t[9]; x->timer = p; x->magic = 0x30555043u;    /* "CPU0" */
		DMB();
		t[9] = (uint32_t)cpu0_tick;                               /* (Thumb pointer: bit 0 already set) */
		return 1;
	}
	return 0;
}


/* MICROPHONE: the same steps the firmware's recorder takes with its "recopcm" source (0xD05E9C): microphone route
 * 0xD0547C(2) (codec controls 0x60, 0x5F and 0x2F to 1), pcm_open 0xD7474E(card 1, direction 2 = capture,
 * {channels, bytes, Hz, samples per block, blocks}), start 0xD7486A; close 0xD74832 + 0xD054A0(2) (like 0xD05F70).
 * Reading with 0x81132C(h, buffer, samples) WAITS if there is no sound (up to 3 s): here we only read what already
 * arrived, which 0xBFB4(h + 0x2C) reports (bytes in its ring). 8 blocks of 256 = 256 ms: plenty for a 100 ms round.
 * This code lives in FLASH (section .xip, executed in place: always present, costs no resident RAM). */
static void XIP lo_mic_close(volatile box_t *x) {
	uint32_t h = x->mic_h, b = x->mic_buf;
	x->mic_buf = 0; x->mic_h = 0; DMB();
	if (h) { F1(0xD74832, (int)h); F1(0xD054A0, 2); }
	if (b) F1(0x81B508, (int)b);                                   /* the firmware's free */
}
static void XIP lo_mic(volatile box_t *x) {
	if (!x->mic_req && !x->mic_h) { x->mic_st = 0; return; }
	if (x->mic_alive != x->mic_seen) { x->mic_seen = x->mic_alive; x->mic_idle = 0; } else x->mic_idle = x->mic_idle + 1;
	if (!x->mic_req || x->mic_idle > 3 || lo_usb()) {                /* no longer wanted (or the tuner went away) */
		if (x->mic_h || x->mic_buf) lo_mic_close(x);
		if (!x->mic_req) x->mic_st = 0;
		return;
	}
	if (x->mic_st < 0) return;                                     /* it failed: wait until it is requested again */
	if (!x->mic_h) {
		int16_t *buf = (int16_t *)F1(0x81B490, MIC_N * 2);          /* the firmware's malloc */
		if (!buf) { x->mic_st = -2; return; }
		for (int i = 0; i < MIC_N; i++) buf[i] = 0;
		F1(0xD0547C, 2);                                           /* microphone route */
		int p[7];                                                  /* (field by field: nothing in resident .rodata) */
		p[0] = 1; p[1] = 2; p[2] = 8000; p[3] = 256; p[4] = 8; p[5] = 0; p[6] = 0;
		uint32_t h = (uint32_t)((int (*)(int, int, int *))(0xD7474E | 1))(1, 2, p);
		if (!h) { F1(0xD054A0, 2); F1(0x81B508, (int)buf); x->mic_st = -1; return; }
		F1(0xD7486A, (int)h);                                      /* start (state 3): not enough for capture… */
		uint32_t dev = *(volatile uint32_t *)(h + 0x44);           /* …its DMA is started by 0x81132C the first time:
		                                                              device +0x0C (0xD7EAF4) with (1 = capture, 0)
		                                                              if its state +0x22 is not 2 (we do the same here) */
		if (dev && *(volatile uint8_t *)(dev + 0x22) != 2) ((int (*)(uint32_t, int, int))*(volatile uint32_t *)(dev + 0xC))(dev, 1, 0);
		x->mic_h = h; x->mic_w = 0; DMB(); x->mic_buf = (uint32_t)buf; x->mic_st = 1;
		return;
	}
	int16_t *buf = (int16_t *)x->mic_buf;
	int avail = F1(0xBFB4, (int)(x->mic_h + 0x2C)) / 2;            /* samples that already arrived */
	for (int k = 0; avail > 0 && k < 8; k++) {
		uint32_t w = x->mic_w, pos = w & (MIC_N - 1);
		int n = avail;
		if (n > (int)(MIC_N - pos)) n = (int)(MIC_N - pos);
		if (n > 512) n = 512;
		int got = ((int (*)(uint32_t, int16_t *, int))(0x81132C | 1))(x->mic_h, buf + pos, n);
		if (got <= 0) break;
		DMB(); x->mic_w = w + (uint32_t)got; avail -= got; x->mic_st = 2;   /* 2 = sound is arriving */
	}
}

#endif
