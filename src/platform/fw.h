/* Access to the player, the music library and Bluetooth of the live stock firmware, which keeps running underneath MAV.
 *
 * TWO PROCESSORS. The SL6801 has two cores: LVGL (GuiVTask), and therefore MAV, runs on cpu1; the music database
 * (DbsTask), the SD card (FatFs), the player (MgrTask/AsTask), Bluetooth and the firmware's malloc belong to cpu0.
 * Calling those functions from cpu1 breaks their locks and queues (hangs, white screen, no sound). So the UI ONLY READS
 * memory directly; everything else is requested from a MESSENGER running on cpu0 (cpu0_tick, hooked into the 100 ms
 * MainTaskTimer) through a MAILBOX in shared RAM (0x868000):
 *   - commands (play/pause, next, pick a song, mode, volume, Bluetooth, save pairing): a queue of 8;
 *   - database queries (paths of several songs, current path, artist/album): one at a time, asynchronous
 *     (fw_q_*: they return 0 until the answer arrives; call them again on the next frame).
 * Firmware lists (fw_list): 0 = all, 1 = artist (+0x70 = index), 2 = album (+0x78).
 * Modes (fw_mode): 0 = repeat list, 1 = shuffle, 2 = repeat one. */
#ifndef MAV_FW_H
#define MAV_FW_H
#include "../core/config.h"
#include <stdint.h>

#define FW_NAME 160                                   /* size of the strings we return */
#define FW_DB_ENT 0x15F                               /* an entry of 0:\DBROOT\db_audio.db (starts with the path) */
/* Player state (0x820B78+0x28), per the tables of 0xD46E0C (play/pause) and 0xD46750 (audio manager):
 * 0 stopped, 1 PAUSED, 2 playing, 5 PlayWait = "play" was sent to the audio task and its reply is pending. In state 5,
 * 0xD46624 (play index; used by select, next and previous) ONLY records the index and does not play: a command that
 * arrives then is lost → the messenger holds it until the state leaves 5. */
enum { FW_STOP = 0, FW_PAUSE = 1, FW_PLAY = 2, FW_WAIT = 5 };
enum { FWL_ALL = 0, FWL_ARTIST = 1, FWL_ALBUM = 2 };

static uint32_t fw_now;                               /* ms; set by ui_tick every frame */
static struct { uint32_t frames, recov, keys; } fwd;  /* counters for diagnostics (filled in by device/entry.c) */
static void fw_copy(char *dst, const char *src, int n) { int i = 0; while (src[i] && i < n - 1) { dst[i] = src[i]; i++; } dst[i] = 0; }
static void fw_copy_v(char *dst, const volatile char *src, int n) { int i = 0; while (src[i] && i < n - 1) { dst[i] = src[i]; i++; } dst[i] = 0; }

/* ============================================== MAILBOX cpu1 → cpu0 ============================================== */
#define Q_MAX 8                                       /* entries per path query */
enum { C_NONE, C_PLAYPAUSE, C_NEXT, C_PREV, C_PLAY, C_MODE, C_VOLUP, C_VOLDN,
       C_BT_ON, C_BT_SCAN, C_BT_STOP, C_BT_CONN, C_BT_DISC, C_BT_FORGET, C_BT_SAVE, C_DB_SCAN, C_BL, C_BT_OFF };
enum { Q_NONE, Q_PATHS, Q_CUR, Q_ARTIST_ROW, Q_ALBUM_ROW, Q_ARTIST_PATH, Q_ALBUM_PATH };
typedef struct {
	uint32_t magic, beat, orig, timer;                /* orig = original MainTaskTimer function, timer = its Timer_t */
	uint32_t cw, cr;                                  /* commands: written by cpu1 (cw), consumed by cpu0 (cr) */
	struct { uint32_t op, a, b, c, d; } cmd[8];
	uint32_t qreq, qdone, qtaken, qop, qa, qb;        /* query (one at a time): qreq != qdone = pending */
	int32_t qres, qres2;
	char qname[FW_NAME];                              /* query input (artist/album name) */
	char qbuf[Q_MAX * FW_DB_ENT + 16];                /* reply */
	int32_t vol, bt_idle;                             /* cpu0 refreshes them every round */
	uint32_t ncmd, nq, nskip;                         /* statistics: commands, queries, rounds unable to query */
	uint32_t hold_beat, nwait, ndrop;                 /* command held since (heartbeat), turns held, dropped */
	uint32_t stk_lo, stk_hi;                          /* the messenger's private stack (to measure its use) */
	uint32_t nplay, nfix;                             /* "play" sent to the audio task, state-5 rescues (lo_watch) */
	uint32_t stop_sent, nstop;                        /* stop sent for the held command, stops sent */
	uint32_t nscan, scan_ret, dbseen;                 /* scans requested · mgr_build result (0 = sent) ·
	                                                     DbsTask states seen (bit 1 = it was rebuilding) */
	uint32_t cfg_req, cfg_ret;                        /* companion settings in the PSMP: 1 read / 2 save (set by
	                                                     cpu1; cpu0 clears it when done) · result (>0 bytes read, 0 ok) */
	uint32_t pin_n, pin_sent, pin_last;               /* Bluetooth with a classic PIN: PIN requests seen · PINs sent ·
	                                                     result of the last one (what the HCI send returned) */
	uint32_t btl_addr;                                /* address of the Bluetooth log (btl, below) */
	/* MICROPHONE for the tuner (apps/tuner.h): cpu1 asks for it (mic_req = 1) and keeps signalling it is alive (mic_alive
	 * changes every frame); cpu0 (lo_mic) opens the capture the same way the firmware's recorder does and leaves the samples
	 * (8000/s, mono) in a ring of MIC_N samples taken from the firmware's malloc: mic_buf, mic_w = samples so far. With no
	 * sign of life for 300 ms (or mic_req = 0) it closes and frees everything. mic_st: 0 stopped · 1 open · 2 sound
	 * arriving · −1 could not open · −2 out of memory. */
	uint32_t mic_req, mic_alive, mic_buf, mic_w;
	int32_t mic_st;
	uint32_t mic_h, mic_seen, mic_idle;               /* (cpu0 only) the open PCM · last sign of life · rounds without one */
} box_t;
#define MIC_N 2048                                        /* samples in the shared ring (256 ms at 8000/s) */
/* XIP = cpu0 code that executes IN PLACE from flash (section .xip, at the end of the tail), like the firmware's own code:
 * the whole messenger (box_work and the lo_* functions of cpu0.h). It costs no resident RAM; only what may run inside an
 * interrupt (the Bluetooth log hook) and the stack switch stay in RAM. */
#define XIP __attribute__((section(".xip.text"), noinline))
#define DMB() __asm volatile("dmb" ::: "memory")          /* memory ordering between the two cores */

#define BOX ((volatile box_t *)0x868000)              /* free RAM (zero even while music plays), below the IRQ stack */
_Static_assert(sizeof(box_t) <= 0xD00, "el buzón invade la biblioteca (0x868D00)");
_Static_assert(__builtin_offsetof(box_t, pin_n) == 0xCCC && __builtin_offsetof(box_t, btl_addr) == 0xCD8,
               "tools/estado_mp3.sh lee pin_n en +0xCCC y btl_addr en +0xCD8");
_Static_assert(__builtin_offsetof(box_t, mic_req) == 0xCDC && __builtin_offsetof(box_t, mic_idle) == 0xCF8,
               "tools/estado_mp3.sh lee el micrófono en +0xCDC…+0xCF8");
#define FW_CFG_MUTE 0

/* ---------- UI side (cpu1) ---------- */
static void fw_cmd(uint32_t op, uint32_t a, uint32_t b, uint32_t c, uint32_t d) {
	volatile box_t *x = BOX;
	if (x->cw - x->cr >= 8) return;                   /* queue full (rare): dropped */
	uint32_t i = x->cw & 7;
	x->cmd[i].op = op; x->cmd[i].a = a; x->cmd[i].b = b; x->cmd[i].c = c; x->cmd[i].d = d;
	DMB(); x->cw = x->cw + 1;
}
static int fw_qeq(const volatile char *a, const char *b) { while (*a && *a == *b) { a++; b++; } return *a == *b; }
static uint32_t fw_q_t0;
/* 1 = the answer to THIS query is in BOX->qbuf/qres; 0 = not yet (asked if the mailbox is free) */
static int fw_q(uint32_t op, uint32_t a, uint32_t b, const char *name) {
	volatile box_t *x = BOX;
	int idle = x->qdone == x->qreq;
	if (idle && x->qreq && x->qop == op && x->qa == a && x->qb == b && (!name || fw_qeq(x->qname, name))) { x->qtaken = 1; return 1; }
	if (!idle) return 0;
	if (x->qreq && !x->qtaken && fw_now - fw_q_t0 < 400) return 0;   /* another part of the app has not collected its own answer yet */
	x->qop = op; x->qa = a; x->qb = b; x->qtaken = 0;
	if (name) fw_copy((char *)x->qname, name, FW_NAME); else x->qname[0] = 0;
	DMB(); x->qreq = x->qdone + 1; fw_q_t0 = fw_now;
	return 0;
}
/* paths of n consecutive songs from i: pointer to n entries of FW_DB_ENT bytes (path first) and *got */
static const volatile char *fw_q_paths(int i, int n, int *got) {
	if (n > Q_MAX) n = Q_MAX;
	if (!fw_q(Q_PATHS, (uint32_t)i, (uint32_t)n, 0)) return 0;
	*got = BOX->qres < 0 ? 0 : BOX->qres; return BOX->qbuf;
}
static const volatile char *fw_q_cur(int list, int idx) { return fw_q(Q_CUR, (uint32_t)list, (uint32_t)idx, 0) ? (BOX->qres == 1 ? BOX->qbuf : "") : 0; }
/* artist/album row: name (or "") and number of songs */
static const volatile char *fw_q_row(int album, int i, int *count) {
	if (!fw_q(album ? Q_ALBUM_ROW : Q_ARTIST_ROW, (uint32_t)i, 0, 0)) return 0;
	*count = BOX->qres2 < 0 ? 0 : BOX->qres2; return BOX->qres == 1 ? BOX->qbuf : "";
}
static const volatile char *fw_q_owner_path(int album, const char *name, int j) {
	return fw_q(album ? Q_ALBUM_PATH : Q_ARTIST_PATH, (uint32_t)j, 0, name) ? (BOX->qres == 1 ? BOX->qbuf : "") : 0;
}

/* commands */
static void fw_play_pause(void) { fw_cmd(C_PLAYPAUSE, 0, 0, 0, 0); }
static void fw_next(void) { fw_cmd(C_NEXT, 0, 0, 0, 0); }
static void fw_prev(void) { fw_cmd(C_PREV, 0, 0, 0, 0); }
static void fw_play(int list, int sel, int j, int count) { if (count > 0) fw_cmd(C_PLAY, (uint32_t)list, (uint32_t)sel, (uint32_t)j, (uint32_t)count); }
static void fw_set_mode(int m) { fw_cmd(C_MODE, (uint32_t)m, 0, 0, 0); }
static void fw_vol_up(void) { fw_cmd(C_VOLUP, 0, 0, 0, 0); }
static void fw_vol_down(void) { fw_cmd(C_VOLDN, 0, 0, 0, 0); }
static int fw_volume(void) { return BOX->vol; }                   /* 0..100, refreshed every 100 ms */
static int fw_bt_idle(void) { return BOX->bt_idle; }
static int fw_cpu0_alive(void) {                                    /* is the cpu0 messenger running? */
	static uint32_t last_beat, last_t; uint32_t b = BOX->beat;
	if (b != last_beat) { last_beat = b; last_t = fw_now; }
	return b && fw_now - last_t < 600;
}

/* ---------- Bluetooth: list and state (memory reads); actions = commands ---------- */
typedef struct { int idx, state, paired; char name[32]; uint8_t addr[6]; } bt_dev_t;
static void fw_bt_on(void) { fw_cmd(C_BT_ON, 0, 0, 0, 0); }
static void fw_bt_scan(void) { fw_cmd(C_BT_SCAN, 0, 0, 0, 0); }
static void fw_bt_connect(const bt_dev_t *d) { fw_cmd(C_BT_CONN, (uint32_t)d->paired, (uint32_t)d->idx, 0, 0); }
static void fw_bt_disconnect(const bt_dev_t *d) { if (d->paired) fw_cmd(C_BT_DISC, (uint32_t)d->idx, 0, 0, 0); }
static void fw_bt_forget(const bt_dev_t *d) { if (d->paired) fw_cmd(C_BT_FORGET, (uint32_t)d->idx, 0, 0, 0); }
/* Save to flash (PSMP: yp3_bt_num + yp3_bt_devs) the list of paired devices with their CURRENT keys (0xD4CA6C). When
 * RE-PAIRING a known device the stack only changes its key in RAM and does not save → the app asks after every connect. */
static void fw_bt_save(void) { fw_cmd(C_BT_SAVE, 0, 0, 0, 0); }
/* Ask the firmware to SCAN THE SD and rebuild its library (see lo_db_scan). */
static void fw_db_scan(void) { fw_cmd(C_DB_SCAN, 0, 0, 0, 0); }
static void fw_backlight(int pct) { fw_cmd(C_BL, (uint32_t)pct, 0, 0, 0); }   /* screen backlight: 0 = off, 1–100 % */
static void fw_bt_off(void) { fw_cmd(C_BT_OFF, 0, 0, 0, 0); }                  /* switch Bluetooth off (saves battery) */

/* ---------- messenger side (cpu0): low-level functions per platform ---------- */
static void lo_play_pause(void); static void lo_next(void); static void lo_prev(void);
static void lo_play(int list, int sel, int j, int count); static void lo_mode(int m); static void lo_vol(int up);
static void lo_bt_on(void); static void lo_bt_scan(void); static void lo_bt_stop(void);
static void lo_bt_conn(int paired, int idx); static void lo_bt_disc(int idx); static void lo_bt_forget(int idx); static void lo_bt_save(void);
static int lo_db_scan(void); static uint8_t fw_db_state(void); static void lo_bl(int pct); static void lo_bt_off(void);
static int lo_cfg_load(void); static int lo_cfg_save(void);
static void lo_bt_tick(volatile box_t *x);
static void lo_mic(volatile box_t *x);
static int lo_volume(void); static int lo_bt_idle(void); static int lo_db_ok(void); static int lo_state(void);
static void lo_watch(void); static int lo_usb(void); static void lo_stop(void);
static int lo_paths(int i, char *buf, int n); static int lo_cur(int list, int idx, char *buf);
static int lo_row(int album, int i, char *buf, int *count); static int lo_owner_path(int album, const char *name, int j, char *buf);

/* Player commands go through 0xD46624, which in state 5 (PlayWait) only records the index → they are held while the 5
 * lasts or while the database is busy (they read the path from db_audio.db). One per round, and that round makes no
 * queries: so cpu0's timer task (where the messenger runs) never stays busy for long. */
#define HOLD_MAX 30                                   /* rounds (×100 ms) a command may be held: 3 s */
static int cmd_player(uint32_t op) { return op == C_PLAYPAUSE || op == C_NEXT || op == C_PREV || op == C_PLAY; }
/* SWITCHING SONGS while playing or paused: AsTask in SpkPlay/SpkPause DROPS a "play" ("as_sta SpkPlay rcv invalid
 * cmd", no reply) → the stock UI first STOPS (0xD476AC → 0xD46CFC, type 2), waits for "stop ok" (MgrTask: state → 0)
 * and then plays. Same here: one stop, and the command is held until state 0. */
static int cmd_change(uint32_t op) { return op == C_NEXT || op == C_PREV || op == C_PLAY; }
static int cmd_needs_db(uint32_t op) { return op == C_NEXT || op == C_PREV || op == C_PLAY || (op == C_PLAYPAUSE && lo_state() == FW_STOP); }

static XIP void box_work(void) {                          /* one round of the messenger */
	volatile box_t *x = BOX;
	x->beat = x->beat + 1;
	x->dbseen = x->dbseen | 1u << (fw_db_state() & 7);
	lo_bt_tick(x);
	lo_mic(x);                                        /* the tuner microphone (if requested) */
	if (FW_CFG_MUTE) { }
	else if (x->cfg_req == 1) { x->cfg_ret = (uint32_t)lo_cfg_load(); DMB(); x->cfg_req = 0; }   /* ajustes (cfg.h) */
	else if (x->cfg_req == 2) { x->cfg_ret = (uint32_t)lo_cfg_save(); DMB(); x->cfg_req = 0; }
	lo_watch();
	int usb = lo_usb();                               /* with USB connected the SD belongs to the PC: touch nothing that uses it */
	int player_done = 0;
	for (int k = 0; k < 4 && x->cr != x->cw; k++) {   /* commands, in order */
		DMB();
		uint32_t i = x->cr & 7, op = x->cmd[i].op, a = x->cmd[i].a, b = x->cmd[i].b, c = x->cmd[i].c, d = x->cmd[i].d;
		if (usb && cmd_player(op)) { x->ndrop = x->ndrop + 1; x->hold_beat = 0; x->stop_sent = 0; DMB(); x->cr = x->cr + 1; continue; }
		if (cmd_player(op)) {
			if (player_done) break;                   /* one player command per round */
			int st = lo_state();
			int db_busy = cmd_needs_db(op) && !lo_db_ok(), waiting = st == FW_WAIT;
			int must_stop = cmd_change(op) && (st == FW_PLAY || st == FW_PAUSE);
			if (must_stop && !x->stop_sent && !db_busy) { lo_stop(); x->stop_sent = 1; x->nstop = x->nstop + 1; }
			if (db_busy || waiting || must_stop) {
				if (!x->hold_beat) x->hold_beat = x->beat;
				x->nwait = x->nwait + 1;
				if (x->beat - x->hold_beat < HOLD_MAX) break;               /* hold it: it stays in the queue */
				if (db_busy || must_stop) {           /* database busy, or audio did not stop within 3 s: dropped */
					x->ndrop = x->ndrop + 1; x->hold_beat = 0; x->stop_sent = 0;
					DMB(); x->cr = x->cr + 1; continue;
				}
				/* 3 s in PlayWait (audio did not answer): send it anyway */
			}
			x->hold_beat = 0; x->stop_sent = 0;
			player_done = 1;
		}
		switch (op) {
		case C_PLAYPAUSE: lo_play_pause(); break;
		case C_NEXT: lo_next(); break;
		case C_PREV: lo_prev(); break;
		case C_PLAY: lo_play((int)a, (int)b, (int)c, (int)d); break;
		case C_MODE: lo_mode((int)a); break;
		case C_VOLUP: lo_vol(1); break;
		case C_VOLDN: lo_vol(0); break;
		case C_BT_ON: lo_bt_on(); break;
		case C_BT_SCAN: lo_bt_scan(); break;
		case C_BT_STOP: lo_bt_stop(); break;
		case C_BT_CONN: lo_bt_conn((int)a, (int)b); break;
		case C_BT_DISC: lo_bt_disc((int)a); break;
		case C_BT_FORGET: lo_bt_forget((int)a); break;
		case C_BT_SAVE: lo_bt_save(); break;
		case C_DB_SCAN: if (!usb) { x->nscan = x->nscan + 1; x->scan_ret = (uint32_t)lo_db_scan(); } break;
		case C_BL: lo_bl((int)a); break;
		case C_BT_OFF: lo_bt_off(); break;
		}
		x->ncmd = x->ncmd + 1;
		DMB(); x->cr = x->cr + 1;
	}
	if (x->qreq != x->qdone && !player_done) {        /* query (only while the database is free) */
		if (!lo_db_ok() || usb) x->nskip = x->nskip + 1;
		else {
			DMB();
			char *buf = (char *)x->qbuf; int r = -1, r2 = 0;
			buf[0] = 0;
			switch (x->qop) {
			case Q_PATHS: r = lo_paths((int)x->qa, buf, (int)x->qb); break;
			case Q_CUR: r = lo_cur((int)x->qa, (int)x->qb, buf); break;
			case Q_ARTIST_ROW: r = lo_row(0, (int)x->qa, buf, &r2); break;
			case Q_ALBUM_ROW: r = lo_row(1, (int)x->qa, buf, &r2); break;
			case Q_ARTIST_PATH: r = lo_owner_path(0, (const char *)x->qname, (int)x->qa, buf); break;
			case Q_ALBUM_PATH: r = lo_owner_path(1, (const char *)x->qname, (int)x->qa, buf); break;
			}
			x->qres = r; x->qres2 = r2; x->nq = x->nq + 1;
			DMB(); x->qdone = x->qreq;
		}
	}
	x->vol = lo_volume(); x->bt_idle = lo_bt_idle();
}

#include "fw_mp3.h"                                       /* what cpu1 reads from the firmware */
#include "cpu0.h"                                         /* the cpu0 messenger */

#endif
