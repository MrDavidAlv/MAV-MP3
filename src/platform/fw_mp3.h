/* REAL FIRMWARE (MP3), cpu1 side: what the UI may READ straight from the firmware's memory (player, music
 * database, Bluetooth). Never call firmware functions from here: that is the cpu0 messenger's job (cpu0.h).
 * (Included only from platform/fw.h, at this point: it relies on what fw.h defined before.) */
#ifndef MAV_FW_MP3_H
#define MAV_FW_MP3_H
/* ====================================================== real firmware ====================================================== */
#define AUD ((volatile uint8_t *)0x820B78)
static uint32_t aud32(int o) { return (uint32_t)AUD[o] | (uint32_t)AUD[o + 1] << 8 | (uint32_t)AUD[o + 2] << 16 | (uint32_t)AUD[o + 3] << 24; }
static void aud32w(int o, uint32_t v) { AUD[o] = (uint8_t)v; AUD[o + 1] = (uint8_t)(v >> 8); AUD[o + 2] = (uint8_t)(v >> 16); AUD[o + 3] = (uint8_t)(v >> 24); }
#define F0(a)       ((int (*)(void))((a) | 1))()
#define F1(a, x)    ((int (*)(int))((a) | 1))(x)

/* memory reads (safe from cpu1). Database: db = [0x822C9C]; +0x14 songs, +0x18 artists, +0x1C albums.
 * DbsTask state at 0x81F660: 0 idle, 1 rebuilding, 2 pending (meanwhile it holds its lock). */
static uint32_t fw_db(void) { return *(volatile uint32_t *)0x822C9C; }
static int fw_db_ready(void) { return *(volatile uint8_t *)0x81F660 == 0 && fw_db() != 0; }
static uint8_t fw_db_state(void) { return *(volatile uint8_t *)0x81F660; }
static int fw_dbn(int off) { uint32_t d = fw_db(); if (!d) return 0; int n = *(volatile int32_t *)(d + off); return n < 0 ? 0 : n; }
static int fw_db_count(void) { return fw_dbn(0x14); }
static int fw_artist_count(void) { return fw_dbn(0x18); }
static int fw_album_count(void) { return fw_dbn(0x1C); }
static int fw_state(void) { return AUD[0x28]; }
static int fw_list(void) { return AUD[0x32]; }
static int fw_mode(void) { return AUD[0x33]; }
static int fw_index(void) { return (int)aud32(0x58); }
static int fw_total(void) { return (int)aud32(0x5C); }
static int fw_pos(void) { return (int)aud32(0x38); }            /* seconds */
static int fw_dur(void) { return (int)aud32(0x3C); }            /* seconds */
/* Bluetooth (yp3 manager at 0x820B78): +0x2F state (0 off, 1 ready) · +0xFC found · +0x104 paired.
 * Node: {next, u16 index @4, u8 state @6, …, address[6] @0xC, char *name @0x14}. State: 2 connected, 3 connecting. */
static int bt_ptr_ok(uint32_t p) { return p >= 0x800000 && p < 0x880000 && !(p & 3); }
static int fw_bt_state(void) { return AUD[0x2F]; }
static int fw_bt_list(bt_dev_t *out, int max) {                 /* paired devices first; walk the lists carefully */
	int n = 0;
	for (int pass = 0; pass < 2; pass++) {
		uint32_t p = aud32(pass == 0 ? 0x104 : 0xFC);
		for (int guard = 0; bt_ptr_ok(p) && guard < 32 && n < max; guard++) {
			volatile uint8_t *nd = (volatile uint8_t *)p;
			bt_dev_t *d = &out[n++];
			d->idx = nd[4] | nd[5] << 8; d->state = nd[6]; d->paired = pass == 0;
			for (int i = 0; i < 6; i++) d->addr[i] = nd[0xC + i];
			uint32_t np = (uint32_t)nd[0x14] | (uint32_t)nd[0x15] << 8 | (uint32_t)nd[0x16] << 16 | (uint32_t)nd[0x17] << 24;
			int k = 0;
			if (np >= 0x800000 && np < 0x880000) { volatile char *nm = (volatile char *)np; while (k < 31 && nm[k]) { d->name[k] = nm[k]; k++; } }
			d->name[k] = 0;
			p = (uint32_t)nd[0] | (uint32_t)nd[1] << 8 | (uint32_t)nd[2] << 16 | (uint32_t)nd[3] << 24;
		}
	}
	return n;
}

/* ---------- messenger on cpu0 (firmware functions, called from ITS own processor) ---------- */
#endif
