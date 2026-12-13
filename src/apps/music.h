/* MUSIC APP — the SD library and the firmware's own player (platform/fw.h).
 * LIBRARY (~/music): now playing · all songs · folders · artists · albums · shuffle all.
 *   Lists: MENU/VOL = up/down (hold VOL = down one by one) · CENTRE or ⏭ = open/play · ⏮ = back.
 *   A mini player with the current song sits at the bottom.
 * PLAYER (// now_playing): real title and folder/artist, real time and length, visualizer: equalizer, party (the
 *   companion dances) or LiDAR-style waves. CENTRE = play/pause · ⏮/⏭ = previous/next · VOL click = volume (⏮/⏭ change it,
 *   CENTRE = options: mode list/shuffle/one, view) · hold VOL 2 s = shuffle on/off · MENU = back to the list.
 * Queues: "all", artists and albums use the firmware's own lists (it handles the modes). Folders are built from the
 *   paths and MAV keeps playback inside the folder (shuffle included). */
#ifndef MAV_MUSIC_H
#define MAV_MUSIC_H
#include "../pets/home.h"
#include "../platform/fw.h"

#define NBANDS 48
#define RAYS 24
#define TRAIL 3
#define MAX_SONGS 2048
#define MAX_FOLDERS 64
#define FOLDER_LEN 40
#define NAME_LEN 64
#define CACHE_N 24

static const char *const M_MUSIC[] = {"¡temazo! ♥", "esta me encanta ♥", "modo focus: on", "¡a bailar!",
	"a programar con esta ♥", "sube el volumen ♥", "buena elección ♥"};

enum { MS_LIST, MS_PLAYER };
enum { LV_ROOT, LV_ALL, LV_FOLDERS, LV_FOLDER, LV_ARTISTS, LV_ARTIST, LV_ALBUMS, LV_ALBUM };
enum { R_NOW, R_ALL, R_FOLDERS, R_ARTISTS, R_ALBUMS, R_SHUFFLE };
typedef struct { uint8_t lv; uint16_t arg, sel, top, cnt; } lst_t;    /* cnt: songs of the artist/album */

static struct {
	int scr, depth, view, volmode, opts, opt_sel, inited, playing, fq;   /* fq = queue folder (-1 = firmware list) */
	int last_idx, last_list, kick, beatn, last_beat, guard_idx, pos_idx;
	int req_g;                                                          /* last song requested in the folder (-1 = none) */
	uint32_t pos_ms, pos_at, last, vol_t0, toast_t0, opts_t0, sel_t0, frame, rng, req_t;
	uint32_t hold_t0; int hold_done;                                      /* VOL held in the player: shuffle after 2 s */
	const char *toast;
	lst_t stk[4];
	char cur_title[NAME_LEN], cur_sub[NAME_LEN], sub_name[FW_NAME];      /* sub_name: artist/album of the queue */
	uint8_t band[NBANDS], peak[NBANDS], trail[TRAIL][RAYS];
} mus;

/* folders (built from the paths in the background), name cache and artist/album of each level of the stack.
 * On the player (~7 KB) it lives in fixed free RAM (0x868D00, after the cpu0 mailbox): NOT in the firmware's malloc,
 * which belongs to cpu0 (MAV runs on cpu1 and allocating from here corrupts its heap). */
static struct { int n, scanned, total, done; } fold;
typedef struct { uint8_t lv; uint16_t arg, i; char s[NAME_LEN]; uint16_t n; } cache_t;
typedef struct {
	uint8_t fold_of_[MAX_SONGS];
	char fold_name_[MAX_FOLDERS][FOLDER_LEN];
	uint16_t fold_cnt_[MAX_FOLDERS];
	cache_t cache_[CACHE_N];
	char owner_[4][FW_NAME];
} lib_t;
static lib_t *lib;
#define LIB_ADDR 0x868D00u
_Static_assert(LIB_ADDR + sizeof(lib_t) <= 0x86AA00u, "la biblioteca se acerca a la pila de interrupciones (0x86B6E8)");
#define fold_of    (lib->fold_of_)
#define fold_name  (lib->fold_name_)
#define fold_cnt   (lib->fold_cnt_)
#define cache      (lib->cache_)
#define owner_name (lib->owner_)
static int cache_next, cache_misses;
static char tmp_path[FW_NAME], tmp_name[FW_NAME];

/* LIBRARY READS: every name/path is SD I/O by the firmware (f_open + f_read of 0:\DBROOT\db_*.db) and only cpu0 may
 * do it: they are requested from the messenger (fw_q_*, at most one query every 100 ms, see platform/fw.h) and cached.
 * Until the answer arrives the row shows "...". */
#define ALL_BLOCK Q_MAX                                              /* "all": rows per query */
static uint32_t q_ok, q_ok_s, fps_n, fps_s, fps_t0;                  /* answers received per second (diagnostics) */
#define MUS_DEBUG 0                                                  /* 1 = diagnostics line in the Music bar (s k w c p d f r) */
/* copy the path of one answer entry (volatile: written by cpu0) */
static void entry_path(const volatile char *e, char *out) { int n = 0; while (n < FW_NAME - 1 && n < FW_DB_ENT - 1 && e[n]) { out[n] = e[n]; n++; } out[n] = 0; }

static uint32_t mrnd(void) { mus.rng = mus.rng * 1664525u + 1013904223u; return mus.rng >> 9; }
static void music_toast(const char *m, uint32_t now) { mus.toast = m; mus.toast_t0 = now; }
#define SHUFFLE_HOLD_MS 2000                                      /* hold VOL this long in the player to toggle shuffle */
static void music_toggle_shuffle(uint32_t now) {
	int m = fw_mode() == 1 ? 0 : 1;                               /* 0 repeat list · 1 shuffle · (2 repeat one: options panel) */
	fw_set_mode(m);
	music_toast(m ? "aleatorio: sí" : "aleatorio: no", now);
}

/* file name without folder or extension / containing folder */
static void base_name(const char *path, char *out, int n) {
	const char *b = path, *e = 0;
	for (const char *q = path; *q; q++) { if (*q == '\\' || *q == '/') b = q + 1; }
	for (const char *q = b; *q; q++) if (*q == '.') e = q;
	int k = 0; while (b[k] && (!e || b + k < e) && k < n - 1) { out[k] = b[k]; k++; }
	out[k] = 0;
}
static void parent_name(const char *path, char *out, int n) {
	const char *b = 0, *p = 0;
	for (const char *q = path; *q; q++) if (*q == '\\' || *q == '/') { p = b; b = q; }
	if (!b || !p) { fw_copy(out, "raíz", n); return; }
	int k = 0; p++; while (p < b && k < n - 1) out[k++] = *p++;
	out[k] = 0;
}
static int str_eq(const char *a, const char *b) { while (*a && *a == *b) { a++; b++; } return *a == *b; }

/* ---------- folders ---------- */
static int folder_id(const char *name) {
	for (int f = 0; f < fold.n; f++) if (str_eq(fold_name[f], name)) return f;
	if (fold.n >= MAX_FOLDERS) return MAX_FOLDERS - 1;
	fw_copy(fold_name[fold.n], name, FOLDER_LEN); fold_cnt[fold.n] = 0;
	return fold.n++;
}
static void folders_scan(void) {                                /* Q_MAX songs per query to cpu0 */
	if (fold.done) return;
	if (!fold.total) { fold.total = fw_db_count(); if (fold.total > MAX_SONGS) fold.total = MAX_SONGS; if (!fold.total) return; }
	int i0 = fold.scanned, want = fold.total - i0, got = 0;
	if (want > Q_MAX) want = Q_MAX;
	const volatile char *res = fw_q_paths(i0, want, &got);
	if (!res) return;                                            /* no answer yet: next frame */
	q_ok++;
	for (int k = 0; k < want; k++) {
		int i = i0 + k;
		if (k < got) {
			entry_path(res + k * FW_DB_ENT, tmp_path);
			if (tmp_path[0]) { parent_name(tmp_path, tmp_name, FOLDER_LEN); int f = folder_id(tmp_name); fold_of[i] = (uint8_t)f; fold_cnt[f]++; continue; }
		}
		fold_of[i] = 0xFF;                                        /* could not read it: left out of the folders */
	}
	fold.scanned = i0 + want;
	if (fold.scanned >= fold.total) fold.done = 1;
}
static int folder_nth(int f, int j) { for (int i = 0; i < fold.scanned; i++) if (fold_of[i] == f && j-- == 0) return i; return -1; }
static int folder_pos(int f, int g) { int j = 0; for (int i = 0; i < fold.scanned && i < g; i++) j += fold_of[i] == f; return j; }

/* ---------- lists ---------- */
static int root_items(uint8_t *out) {
	int n = 0;
	if (fw_total() > 0 && fw_state() != FW_STOP) out[n++] = R_NOW;
	out[n++] = R_ALL; out[n++] = R_FOLDERS; out[n++] = R_ARTISTS; out[n++] = R_ALBUMS; out[n++] = R_SHUFFLE;
	return n;
}
static const char *list_owner(const lst_t *l, char *buf) {          /* name of the list's artist/album */
	(void)buf;
	return owner_name[(l - mus.stk) & 3];
}
static int list_n(const lst_t *l) {
	uint8_t r[6];
	switch (l->lv) {
	case LV_ROOT: return root_items(r);
	case LV_ALL: return fw_db_count();
	case LV_FOLDERS: return fold.n;
	case LV_FOLDER: return fold_cnt[l->arg];
	case LV_ARTISTS: return fw_artist_count();
	case LV_ALBUMS: return fw_album_count();
	default: return l->cnt;
	}
}
static cache_t *cache_put(const lst_t *l, int i, const char *s, uint16_t n) {
	int k = cache_next; cache_next = (cache_next + 1) % CACHE_N;
	cache[k].lv = l->lv; cache[k].arg = l->arg; cache[k].i = (uint16_t)i; cache[k].n = n;
	fw_copy(cache[k].s, s[0] ? s : "?", NAME_LEN);
	return &cache[k];
}
/* text of row i (cached); 0 = no answer from cpu0 yet (requested; the row shows "...") */
static const char *row_text(const lst_t *l, int i, uint16_t *count) {
	for (int k = 0; k < CACHE_N; k++)
		if (cache[k].lv == l->lv && cache[k].arg == l->arg && cache[k].i == i && cache[k].s[0]) { if (count) *count = cache[k].n; return cache[k].s; }
	if (cache_misses >= 1) return 0;                             /* one query per frame */
	cache_misses++;
	const volatile char *r = 0; int got = 0, cnt = 0;
	switch (l->lv) {
	case LV_ALL: {                                               /* a block of ALL_BLOCK rows at once */
		int b0 = i / ALL_BLOCK * ALL_BLOCK;
		if (!(r = fw_q_paths(b0, ALL_BLOCK, &got))) return 0;
		q_ok++;
		cache_t *mine = 0;
		for (int k = 0; k < got; k++) {
			entry_path(r + k * FW_DB_ENT, tmp_path); base_name(tmp_path, tmp_name, NAME_LEN);
			cache_t *c = cache_put(l, b0 + k, tmp_name, 0); if (b0 + k == i) mine = c;
		}
		if (!mine) mine = cache_put(l, i, "?", 0);
		if (count) *count = 0;
		return mine->s;
	}
	case LV_FOLDER: {
		int g = folder_nth(l->arg, i);
		if (g < 0) { tmp_name[0] = 0; break; }
		if (!(r = fw_q_paths(g, 1, &got))) return 0;
		if (got > 0) { entry_path(r, tmp_path); base_name(tmp_path, tmp_name, NAME_LEN); } else tmp_name[0] = 0;
		break;
	}
	case LV_ARTISTS: case LV_ALBUMS:
		if (!(r = fw_q_row(l->lv == LV_ALBUMS, i, &cnt))) return 0;
		fw_copy_v(tmp_name, r, NAME_LEN);
		break;
	case LV_ARTIST: case LV_ALBUM:
		if (!list_owner(l, 0)[0]) return 0;                      /* artist/album name not known yet */
		if (!(r = fw_q_owner_path(l->lv == LV_ALBUM, list_owner(l, 0), i))) return 0;
		entry_path(r, tmp_path); base_name(tmp_path, tmp_name, NAME_LEN);
		break;
	default: return 0;
	}
	q_ok++;
	if (count) *count = (uint16_t)cnt;
	return cache_put(l, i, tmp_name, (uint16_t)cnt)->s;
}

/* ---------- playback ---------- */
static void play_folder_song(int f, int g, uint32_t now) {         /* g = global index */
	mus.fq = f;
	fw_play(FWL_ALL, 0, g, fw_db_count());
	mus.req_g = g; mus.req_t = now;
	music_toast(M_MUSIC[mrnd() % N_(M_MUSIC)], now);
}
/* which song to advance from: the last one requested if the player has not reached it yet (queued commands), else the current one */
static int folder_from(uint32_t now) {
	if (mus.req_g >= 0 && fw_index() != mus.req_g && now - mus.req_t < 4000) return mus.req_g;
	return fw_index();
}
static void folder_step(int dir, uint32_t now) {                    /* next/previous inside the folder */
	int f = mus.fq, n = fold_cnt[f], j = folder_pos(f, folder_from(now));
	if (n <= 0) return;
	if (fw_mode() == 1) j = (int)(mrnd() % (uint32_t)n);
	else j = (j + dir + n) % n;
	int g = folder_nth(f, j);
	if (g >= 0) play_folder_song(f, g, now);
}
static void music_open(const lst_t *l, int sel, uint32_t now) {    /* play row sel of a song list */
	const char *who = list_owner(l, 0);
	switch (l->lv) {
	case LV_ALL: mus.fq = -1; fw_play(FWL_ALL, 0, sel, fw_db_count()); break;
	case LV_FOLDER: { int g = folder_nth(l->arg, sel); if (g >= 0) play_folder_song(l->arg, g, now); return; }
	case LV_ARTIST: mus.fq = -1; fw_copy(mus.sub_name, who, FW_NAME); fw_play(FWL_ARTIST, l->arg, sel, l->cnt); break;
	case LV_ALBUM: mus.fq = -1; fw_copy(mus.sub_name, who, FW_NAME); fw_play(FWL_ALBUM, l->arg, sel, l->cnt); break;
	}
	music_toast(M_MUSIC[mrnd() % N_(M_MUSIC)], now);
}
static void music_next(uint32_t now) { if (mus.fq >= 0) folder_step(1, now); else fw_next(); }
/* the folder rules: if the firmware advanced on its own out of the folder, go back to it */
static void folder_guard(uint32_t now) {
	int g = fw_index();
	if (g == mus.guard_idx) return;
	mus.guard_idx = g;
	if (mus.fq < 0 || fw_list() != FWL_ALL || !fold.scanned) return;
	if (g < fold.scanned && fold_of[g] != mus.fq) {
		int n = fold_cnt[mus.fq];
		if (n <= 0) return;
		int j = fw_mode() == 1 ? (int)(mrnd() % (uint32_t)n) : 0;
		int t = folder_nth(mus.fq, j);
		if (t >= 0) fw_play(FWL_ALL, 0, t, fw_db_count());
		(void)now;
	}
}

/* ---------- EMPTY LIBRARY → ask the firmware to scan the SD ----------
 * The firmware only re-indexes when its stock music page asks (never opened now) or in some cases at boot. After
 * changing the SD in a PC card reader (or if the boot scan fails) the library was left with 0 songs. (Resident: runs
 * all the time, in the background.) With 0 songs and DbsTask idle a scan is requested (fw_db_scan → messenger →
 * mgr_build(0x3FF)) 6 s after boot and again when entering Music (max. 3 per power-on, 15 s apart). When any rebuild
 * finishes, folders and names are rebuilt. */
static struct { uint32_t t0, sent_t; int n, busy; } dbs;
static void music_lib_reset(void) {
	fold.n = fold.scanned = fold.total = fold.done = 0;
	if (lib) { uint8_t *p = (uint8_t *)lib; for (uint32_t k = 0; k < sizeof(lib_t); k++) p[k] = 0; }
	mus.fq = -1; mus.req_g = -1;
}
static void db_autoscan(uint32_t now, int entering) {
	if (!fw_cpu0_alive()) return;
	if (!fw_db_ready()) { dbs.busy = 1; return; }                    /* rebuilding (ours or the firmware's) */
	if (dbs.busy) { dbs.busy = 0; music_lib_reset(); }               /* just finished */
	if (fw_db_count() > 0) { dbs.t0 = 0; return; }
	if (!dbs.t0) dbs.t0 = now | 1;
	if (dbs.n >= 3 || (!entering && (int32_t)(now - dbs.t0) < 6000) || (dbs.sent_t && (int32_t)(now - dbs.sent_t) < 15000)) return;   /* (t0 = now|1 may be 1 ms ahead: signed subtraction) */
	dbs.n++; dbs.sent_t = now | 1;
	fw_db_scan();
}

/* ---------- init and entry ---------- */
static void music_init(uint32_t seed) { mus.rng = seed | 1; mus.fq = -1; mus.last_idx = -1; mus.last_list = -1; mus.guard_idx = -1; mus.pos_idx = -1; mus.req_g = -1; }

static void music_enter(uint32_t now) {
	mus.last = now; mus.volmode = 0; mus.opts = 0; mus.sel_t0 = now;
	if (!lib) {
		lib = (lib_t *)LIB_ADDR;
		uint8_t *p = (uint8_t *)lib; for (uint32_t k = 0; k < sizeof(lib_t); k++) p[k] = 0;
	}
	mus.inited = 1;
	db_autoscan(now, 1);
	mus.scr = fw_state() == FW_PLAY ? MS_PLAYER : MS_LIST;
}

static void list_open(uint32_t now) {
	lst_t *l = &mus.stk[mus.depth];
	int push = -1, arg = 0;
	if (l->lv == LV_ROOT) {
		uint8_t r[6]; root_items(r);
		switch (r[l->sel]) {
		case R_NOW: mus.scr = MS_PLAYER; return;
		case R_ALL: push = LV_ALL; break;
		case R_FOLDERS: push = LV_FOLDERS; break;
		case R_ARTISTS: push = LV_ARTISTS; break;
		case R_ALBUMS: push = LV_ALBUMS; break;
		default: {                                             /* shuffle all */
			int n = fw_db_count(); if (!n) return;
			fw_set_mode(1); mus.fq = -1;
			fw_play(FWL_ALL, 0, (int)(mrnd() % (uint32_t)n), n);
			music_toast("aleatorio total ♥", now); mus.scr = MS_PLAYER; return;
		}
		}
	} else if (l->lv == LV_FOLDERS) { push = LV_FOLDER; arg = l->sel; }
	else if (l->lv == LV_ARTISTS) { push = LV_ARTIST; arg = l->sel; }
	else if (l->lv == LV_ALBUMS) { push = LV_ALBUM; arg = l->sel; }
	else { if (list_n(l) > 0) { music_open(l, l->sel, now); mus.scr = MS_PLAYER; } return; }
	if (mus.depth < 3) {
		mus.depth++;
		lst_t *nl = &mus.stk[mus.depth];
		*nl = (lst_t){(uint8_t)push, (uint16_t)arg, 0, 0, 0};
		owner_name[mus.depth & 3][0] = 0;                      /* name and number of songs: brought by owner_fetch */
	}
}

/* returns 1 to go back to the app menu */
static int music_input(int k, uint32_t now) {
	if (!fw_db_ready()) return k == UI_K_LEFT || k == UI_K_UP;   /* busy: only leaving is allowed */
	if (mus.scr == MS_LIST) {
		lst_t *l = &mus.stk[mus.depth];
		int n = list_n(l);
		if (n <= 0 && k != UI_K_LEFT) return 0;
		switch (k) {
		case UI_K_UP: l->sel = (uint16_t)((l->sel + n - 1) % n); break;
		case UI_K_DOWN: l->sel = (uint16_t)((l->sel + 1) % n); break;
		case UI_K_HOLD: case UI_K_REPEAT: l->sel = (uint16_t)imin(n - 1, l->sel + 1); break;   /* hold VOL: one row at a time */
		case UI_K_OK: case UI_K_RIGHT: list_open(now); break;
		case UI_K_LEFT: if (mus.depth == 0) return 1; mus.depth--; break;
		}
		mus.sel_t0 = now;
		return 0;
	}
	if (mus.opts) {                                              /* options: like a list */
		switch (k) {
		case UI_K_UP: case UI_K_DOWN: case UI_K_HOLD: mus.opt_sel ^= 1; break;
		case UI_K_OK: case UI_K_RIGHT:
			if (mus.opt_sel == 0) {
				int m = (fw_mode() + 1) % 3; fw_set_mode(m);
				music_toast(m == 0 ? "modo: repetir lista" : m == 1 ? "modo: aleatorio" : "modo: repetir una", now);
			} else mus.view = (mus.view + 1) % 3;
			break;
		case UI_K_LEFT: mus.opts = 0; break;
		}
		mus.opts_t0 = now;
		return 0;
	}
	if (mus.volmode && (k == UI_K_LEFT || k == UI_K_RIGHT)) {
		if (k == UI_K_RIGHT) fw_vol_up(); else fw_vol_down();
		mus.vol_t0 = now; return 0;
	}
	if (mus.volmode && k == UI_K_OK) { mus.volmode = 0; mus.opts = 1; mus.opts_t0 = now; return 0; }   /* CENTRO: options */
	switch (k) {
	case UI_K_UP: mus.volmode = 0; mus.scr = MS_LIST; mus.sel_t0 = now; break;
	case UI_K_OK: fw_play_pause(); break;
	case UI_K_LEFT:
		if (mus.fq >= 0 && fw_pos() <= 3) folder_step(-1, now); else fw_prev();
		break;
	case UI_K_RIGHT: music_next(now); break;
	case UI_K_DOWN: mus.volmode = !mus.volmode; mus.vol_t0 = now; break;            /* one click: volume on/off */
	case UI_K_HOLD: mus.volmode = 0; mus.hold_t0 = now; mus.hold_done = 0; break;   /* held: count towards shuffle */
	case UI_K_REPEAT:
		if (mus.hold_t0 && !mus.hold_done && now - mus.hold_t0 + UI_HOLD_MS >= SHUFFLE_HOLD_MS) { mus.hold_done = 1; music_toggle_shuffle(now); }
		break;
	}
	return 0;
}

/* ---------- visualizer (the audio cannot be read: it follows the real player's beat and state) ---------- */
static void music_spectrum(void) {
	uint32_t beat = 500, ph = mus.pos_ms % beat;                   /* 120 bpm */
	int nb = (int)(mus.pos_ms / beat);
	int kick = 255 - (int)(ph * 255 * 3 / beat); if (kick < 0) kick = 0;
	mus.kick = mus.playing ? kick : 0; mus.beatn = nb;
	int snare = (nb & 1) ? 230 - (int)(ph * 230 * 2 / beat) : 0; if (snare < 0) snare = 0;
	int hat = 170 - (int)((mus.pos_ms % (beat / 2)) * 170 * 4 / beat); if (hat < 0) hat = 0;
	int energy = ((nb / 16) % 4 == 3) ? 140 : 256;
	if (mus.pos_ms < 3000) energy = (int)(mus.pos_ms * 256 / 3000);
	int mel = 16 + isin((int)(mus.pos_ms / 23 % 360)) * 7 / 1024 + ((nb / 4) % 3) * 4;
	for (int b = 0; b < NBANDS; b++) {
		int v = 30;
		if (b < 7) v += kick * (8 - b) / 8;
		else if (b < 13) v += kick / 4;
		int dm = iabs(b - mel); if (dm < 6) v += (6 - dm) * 34;
		if (b >= 9 && b < 28) v += snare * (28 - b) / 22;
		if (b >= 26) v += hat * (b - 22) / 28;
		v += (int)(mrnd() % 36) - b;
		v = v * energy / 256;
		int target = mus.playing ? (v < 0 ? 0 : v > 255 ? 255 : v) : 0;
		int cur = mus.band[b];
		mus.band[b] = (uint8_t)(target > cur ? (cur + target * 3) / 4 : (cur * 3 + target) / 4);
	}
}
static int band_avg(int a, int b) { int s = 0; for (int j = a; j < b; j++) s += mus.band[j]; return s / (b - a); }
static int level_db(int v) {
	if (v < 2) return -99;
	int n = 0; while ((v >> (n + 1)) > 0) n++;
	int frac = ((v << 8) >> n) - 256;
	return (602 * ((n << 8) + frac - 2046) / 256) / 100;
}

/* ---------- drawing: helpers ---------- */
static void fmt_time(char *b, uint32_t s) {
	b[0] = '0' + (char)(s / 600 % 10); b[1] = '0' + (char)(s / 60 % 10); b[2] = ':';
	b[3] = '0' + (char)(s % 60 / 10); b[4] = '0' + (char)(s % 10); b[5] = 0;
}
static void text_clip(int x, int y, const char *t, uint16_t c, int x0, int x1) {
	t = tr(t);
	while (*t) {
		int g = glyph_next(&t);
		const uint8_t *col = g < 95 ? font[g] : font_x[g - 95];
		uint16_t cc = g == G_HEART ? C_PINK : c;
		for (int i = 0; i < 5; i++) {
			int xx = x + i;
			if (xx < x0 || xx >= x1) continue;
			for (int r = 0; r < 8; r++) if (col[i] >> r & 1) px(xx, y + r, cc);
		}
		x += 6;
	}
}
static void marquee_at(const char *s, int x0, int x1, int y, uint16_t c, uint32_t t) {
	s = tr(s);
	int tw = text_w(s, 1), area = x1 - x0;
	if (tw <= area) { text(x0, y, s, 1, c); return; }
	int span = tw - area + 2, cyc = span * 45 + 3200, ph = (int)(t % (uint32_t)cyc);
	int off = ph < 1600 ? 0 : ph < 1600 + span * 45 ? (ph - 1600) / 45 : span;
	text_clip(x0 - off, y, s, c, x0, x1);
}
static void mini_eq(int x, int y, uint16_t c) {
	for (int i = 0; i < 3; i++) {
		int h = mus.playing ? 1 + band_avg(i * 12, i * 12 + 8) * 6 / 255 : 2;
		fill(x + i * 3, y + 7 - h, 2, h, c);
	}
}
static void tiny_icon(int kind, int x, int y, uint16_t c) {
	switch (kind) {
	case R_ALL:     vline(x + 6, y, 6, c); fill(x + 6, y, 2, 1, c); fill(x + 7, y + 1, 1, 1, c); fill(x + 3, y + 4, 3, 3, c); break;
	case R_FOLDERS: fill(x, y + 1, 3, 1, c); fill(x, y + 2, 8, 5, c); break;
	case R_ARTISTS: fill(x + 2, y, 3, 3, c); fill(x + 1, y + 4, 5, 3, c); break;
	case R_ALBUMS:  circle(x + 3, y + 3, 3, c, 256); px(x + 3, y + 3, c); break;
	case R_SHUFFLE: line(x, y + 1, x + 6, y + 6, c); line(x, y + 6, x + 6, y + 1, c);
	                px(x + 5, y + 1, c); px(x + 6, y + 2, c); px(x + 5, y + 6, c); px(x + 6, y + 5, c); break;
	default:        mini_eq(x, y, c);
	}
}
static void cur_song(void) {                                       /* title and subtitle of the current song */
	int idx = fw_index(), lst = fw_list();
	if (idx == mus.last_idx && lst == mus.last_list && mus.cur_title[0]) return;
	if (!fw_total()) {
		mus.last_idx = idx; mus.last_list = lst;
		fw_copy(mus.cur_title, fw_db_count() ? "elige una canción ♥" : "no hay música en la SD", NAME_LEN); mus.cur_sub[0] = 0; return;
	}
	const volatile char *r = fw_q_cur(lst, idx);                 /* cpu0 reads the path */
	if (!r) { if (!mus.cur_title[0]) fw_copy(mus.cur_title, "...", NAME_LEN); return; }
	mus.last_idx = idx; mus.last_list = lst; q_ok++;
	fw_copy_v(tmp_path, r, FW_NAME);
	if (!tmp_path[0]) { fw_copy(mus.cur_title, "?", NAME_LEN); mus.cur_sub[0] = 0; return; }
	base_name(tmp_path, mus.cur_title, NAME_LEN);
	if ((lst == FWL_ARTIST || lst == FWL_ALBUM) && mus.sub_name[0]) fw_copy(mus.cur_sub, mus.sub_name, NAME_LEN);
	else parent_name(tmp_path, mus.cur_sub, NAME_LEN);
}

/* ---------- drawing: library ---------- */
#define ROW_H 11
static const char *const root_label[] = {"reproduciendo", "todas las canciones", "carpetas", "artistas", "álbumes", "aleatorio total"};

static void draw_miniplayer(void) {
	fill(0, 146, UI_W, 14, C_PANEL); hline(0, 146, UI_W, C_LINE);
	if (mus.playing) { fill(4, 149, 2, 7, C_ACCENT); fill(8, 149, 2, 7, C_ACCENT); }
	else tri_fill(4, 149, 4, 155, 9, 152, C_ACCENT);
	marquee_at(mus.cur_title, 15, UI_W - 3, 149, C_TEXT, mus.pos_ms);
	int d = fw_dur(); if (d > 0) hline(0, 159, imin(UI_W, fw_pos() * UI_W / d), C_ACCENT);
}

/* artist/album list just opened: cpu0 brings its name and number of songs */
static void owner_fetch(lst_t *l) {
	if (l->lv != LV_ARTIST && l->lv != LV_ALBUM) return;
	char *who = owner_name[(l - mus.stk) & 3];
	if (who[0]) return;
	int cnt = 0; const volatile char *r = fw_q_row(l->lv == LV_ALBUM, l->arg, &cnt);
	if (!r) return;
	q_ok++;
	fw_copy_v(who, r, FW_NAME); if (!who[0]) fw_copy(who, "?", FW_NAME);
	l->cnt = (uint16_t)cnt;
}
static void draw_list(uint32_t now) {
	lst_t *l = &mus.stk[mus.depth];
	owner_fetch(l);
	int n = list_n(l);
	clear(C_BG);
	const char *name = l->lv == LV_ROOT ? "música" : l->lv == LV_ALL ? "todas" : l->lv == LV_FOLDERS ? "carpetas" :
	                   l->lv == LV_ARTISTS ? "artistas" : l->lv == LV_ALBUMS ? "álbumes" : l->lv == LV_FOLDER ? fold_name[l->arg] :
	                   list_owner(l, 0);
	char cb[8]; fmt_u(cb, (unsigned)(l->lv == LV_ROOT ? (unsigned)fw_db_count() : (unsigned)n), 1);
	int cw = text_w(cb, 1);
	text(3, 15, "//", 1, C_DIM);
	marquee_at(name, 18, UI_W - 8 - cw, 15, C_MUTED, now - mus.sel_t0 + 2000);
	text(UI_W - 3 - cw, 15, cb, 1, C_DIM);
	hline(0, 24, UI_W, C_LINE);
	int playing_any = fw_total() > 0 && fw_state() != FW_STOP;
	int bottom = playing_any ? 146 : UI_H, rows = (bottom - 26) / ROW_H;
	if (n == 0) {
		text_center(64, 60, l->lv == LV_FOLDERS && !fold.done ? "leyendo la SD..." :
		            (l->lv == LV_ARTIST || l->lv == LV_ALBUM) && !list_owner(l, 0)[0] ? "cargando..." : "vacío", 1, C_MUTED);
		if (l->lv == LV_FOLDERS && !fold.done && fold.total) {
			int p = fold.scanned * 100 / fold.total; fill(24, 74, 80, 3, C_LINE2); fill(24, 74, p * 80 / 100, 3, C_ACCENT);
		}
	}
	if (l->sel >= n && n) l->sel = (uint16_t)(n - 1);
	if (l->sel < l->top) l->top = l->sel;
	if (l->sel >= l->top + rows) l->top = (uint16_t)(l->sel - rows + 1);
	uint8_t ri[6]; if (l->lv == LV_ROOT) root_items(ri);
	int cur_g = fw_index(), cur_list = fw_list();
	for (int r = 0; r < rows; r++) {
		int i = l->top + r;
		if (i >= n) break;
		int y = 26 + r * ROW_H, sel = i == l->sel;
		uint16_t tc = sel ? C_ACCENT : C_TEXT;
		if (sel) { fill(0, y, UI_W - 3, ROW_H, C_PANEL2); vline(0, y, ROW_H, C_ACCENT); }
		char rb[10]; rb[0] = 0;
		const char *label; int x0 = 4, eq = 0; uint16_t cnt = 0;
		if (l->lv == LV_ROOT) {
			int it = ri[i];
			label = root_label[it];
			tiny_icon(it, 4, y + 2, sel ? C_ACCENT : C_MUTED); x0 = 15;
			if (it == R_ALL) fmt_u(rb, (unsigned)fw_db_count(), 1);
			else if (it == R_FOLDERS) { if (fold.done) fmt_u(rb, (unsigned)fold.n, 1); else if (fold.total) { fmt_u(rb, (unsigned)(fold.scanned * 100 / fold.total), 1); int k = 0; while (rb[k]) k++; rb[k] = '%'; rb[k + 1] = 0; } }
			else if (it == R_ARTISTS) fmt_u(rb, (unsigned)fw_artist_count(), 1);
			else if (it == R_ALBUMS) fmt_u(rb, (unsigned)fw_album_count(), 1);
		} else if (l->lv == LV_FOLDERS) {
			label = fold_name[i]; tiny_icon(R_FOLDERS, 4, y + 2, sel ? C_ACCENT : C_MUTED); x0 = 15; fmt_u(rb, fold_cnt[i], 1);
		} else {
			label = row_text(l, i, &cnt);
			if (!label) label = "...";
			if (l->lv == LV_ARTISTS || l->lv == LV_ALBUMS) {
				tiny_icon(l->lv == LV_ARTISTS ? R_ARTISTS : R_ALBUMS, 4, y + 2, sel ? C_ACCENT : C_MUTED); x0 = 15;
				if (cnt) fmt_u(rb, cnt, 1);
			} else {
				int is_cur = 0;
				if (l->lv == LV_ALL) is_cur = cur_list == FWL_ALL && cur_g == i;
				else if (l->lv == LV_FOLDER) is_cur = mus.fq == l->arg && cur_list == FWL_ALL && cur_g < fold.scanned && fold_of[cur_g] == l->arg && folder_pos(l->arg, cur_g) == i;
				else is_cur = cur_list == (l->lv == LV_ARTIST ? FWL_ARTIST : FWL_ALBUM) && cur_g == i;
				eq = is_cur && playing_any;
			}
		}
		int rw = eq ? 9 : text_w(rb, 1), x1 = UI_W - 6 - rw - 3;
		if (eq) mini_eq(UI_W - 6 - 8, y + 2, C_ACCENT);
		else if (rb[0]) text(UI_W - 6 - rw, y + 2, rb, 1, sel ? C_MUTED : C_DIM);
		if (sel) marquee_at(label, x0, x1, y + 2, tc, now - mus.sel_t0);
		else text_clip(x0, y + 2, label, tc, x0, x1);
	}
	if (n > rows) {
		int h = bottom - 26, th = imax(6, h * rows / n), ty = 26 + (h - th) * l->top / imax(1, n - rows);
		vline(UI_W - 2, 26, h, C_LINE); fill(UI_W - 2, ty, 2, th, C_ACCENT2);
	}
	if (playing_any) draw_miniplayer();
	draw_status_path(now, "~/música");
}

/* ---------- drawing: player ---------- */
#define VZ_X 3
#define VZ_Y 57
#define VZ_W 122
#define VZ_H 60

static void ray_point(int i, int side, int dist, int *x, int *y) {
	int cx = VZ_X + VZ_W / 2, cy = VZ_Y + VZ_H - 4;
	int ang = 270 + side * (2 * i + 1) * 90 / (2 * RAYS);
	*x = cx + icos(ang) * dist / 1024; *y = cy + isin(ang) * dist / 1024;
}
static void draw_scan(void) {
	int cx = VZ_X + VZ_W / 2, cy = VZ_Y + VZ_H - 4, R = VZ_H - 7, r0 = 8;
	for (int k = 1; k <= 3; k++) arc(cx, cy, r0 + (R - r0) * k / 3, 180, 360, C_LINE2, 200);
	for (int k = 0; k <= 6; k++) {
		int a = 180 + k * 30;
		line(cx + icos(a) * r0 / 1024, cy + isin(a) * r0 / 1024, cx + icos(a) * R / 1024, cy + isin(a) * R / 1024, C_LINE);
	}
	rect(cx - 4, cy - 2, 9, 7, C_DIM);
	line(cx - 2, cy - 4, cx, cy - 7, C_DIM); line(cx + 2, cy - 4, cx, cy - 7, C_DIM);
	uint8_t dist[RAYS];
	for (int i = 0; i < RAYS; i++) {
		int a = NBANDS * i * i / (RAYS * RAYS), b = imax(a + 1, NBANDS * (i + 1) * (i + 1) / (RAYS * RAYS));
		int v = band_avg(a, b), v2 = (v * v / 255 + v) / 2;
		dist[i] = (uint8_t)(r0 + 3 + v2 * (R - r0 - 3) / 255);
	}
	uint16_t on = mus.playing ? C_ACCENT : C_DIM;
	for (int k = TRAIL - 1; k >= 0; k--)
		for (int i = 0; i < RAYS; i++) for (int side = -1; side <= 1; side += 2) {
			int x, y; ray_point(i, side, mus.trail[k][i], &x, &y);
			pxa(x, y, on, 150 - k * 45);
		}
	int px0 = -1, py0 = -1;
	for (int s = 0; s < 2 * RAYS; s++) {
		int i = s < RAYS ? RAYS - 1 - s : s - RAYS, side = s < RAYS ? -1 : 1, x, y;
		ray_point(i, side, dist[i], &x, &y);
		if (px0 >= 0) line(px0, py0, x, y, mix(C_PANEL, on, 80));
		px0 = x; py0 = y;
	}
	for (int i = 0; i < RAYS; i++) for (int side = -1; side <= 1; side += 2) {
		int x, y; ray_point(i, side, dist[i], &x, &y);
		fill(x, y, 2, 2, on);
	}
	if ((mus.frame & 1) == 0) {
		for (int k = TRAIL - 1; k > 0; k--) for (int i = 0; i < RAYS; i++) mus.trail[k][i] = mus.trail[k - 1][i];
		for (int i = 0; i < RAYS; i++) mus.trail[0][i] = dist[i];
	}
}
static void draw_fft(void) {
	for (int k = 1; k < 4; k++) for (int x = VZ_X; x < VZ_X + VZ_W; x += 2) px(x, VZ_Y + VZ_H * k / 4, C_LINE);
	int nbars = 30, x0 = VZ_X + (VZ_W - nbars * 4 + 1) / 2;
	for (int i = 0; i < nbars; i++) {
		int a = i * NBANDS / nbars, b = imax(a + 1, (i + 1) * NBANDS / nbars);
		int v = band_avg(a, b), h = imax(1, v * (VZ_H - 4) / 255), x = x0 + i * 4;
		fill(x, VZ_Y + VZ_H - h, 3, h, mus.playing ? mix(C_PANEL, C_ACCENT, 218) : mix(C_PANEL, C_DIM, 128));
		int pk = mus.peak[i]; pk = mus.playing ? imax(h, pk - 1) : 0; mus.peak[i] = (uint8_t)pk;
		if (pk > 2) hline(x, VZ_Y + VZ_H - pk - 2, 3, C_TEXT);
	}
}
static void line_a(int x0, int y0, int x1, int y1, uint16_t c, int t) {
	int dx = iabs(x1 - x0), sx = x0 < x1 ? 1 : -1, dy = -iabs(y1 - y0), sy = y0 < y1 ? 1 : -1, e = dx + dy;
	for (;;) {
		if (x0 >= VZ_X && x0 < VZ_X + VZ_W && y0 >= VZ_Y && y0 < VZ_Y + VZ_H) pxa(x0, y0, c, t);
		if (x0 == x1 && y0 == y1) break;
		int e2 = 2 * e;
		if (e2 >= dy) { e += dy; x0 += sx; }
		if (e2 <= dx) { e += dx; y0 += sy; }
	}
}
static void draw_party(uint32_t now) {
	int on = mus.playing, fy = VZ_Y + VZ_H - 7;
	for (int b = 0; b < 2 && on; b++) {
		int sx = b ? VZ_X + 10 : VZ_X + VZ_W - 10, sy = VZ_Y;
		int ang = 90 + (b ? -1 : 1) * (28 + isin((int)(now / 7 % 360) + b * 140) * 22 / 1024);
		for (int d = -4; d <= 4; d += 2)
			line_a(sx, sy, sx + icos(ang + d) * 80 / 1024, sy + isin(ang + d) * 80 / 1024, b ? C_PINK : C_ACCENT, 70 + mus.kick / 6);
	}
	for (int i = 0; i < 10; i++) {
		int lv = band_avg(i * 4, i * 4 + 4), x = VZ_X + 1 + i * 12;
		uint16_t c = lv > 120 && on ? mix(C_PANEL2, (i + mus.beatn) & 1 ? C_ACCENT : C_PINK, imin(256, (lv - 120) * 2)) : C_PANEL2;
		fill(x, fy + 1, 11, 5, c);
	}
	int bx = VZ_X + VZ_W / 2 + 26, by = VZ_Y + 9;
	vline(bx, VZ_Y, 4, C_LINE2);
	circle_fill(bx, by, 5, C_LINE2);
	for (int j = -4; j <= 4; j += 2) for (int i = -4; i <= 4; i += 2)
		if (i * i + j * j <= 20 && (((i + j) / 2 + (int)(now / 150)) & 1)) px(bx + i, by + j, C_TEXT);
	if (on) for (int k = 0; k < 4; k++) {
		int a = (int)(now / 6 % 360) + k * 90;
		star_px(bx + icos(a) * 11 / 1024, by + isin(a) * 7 / 1024, k & 1 ? C_PINK : C_ACCENT, 120 + mus.kick / 3, (now / 200 + k) & 1);
	}
	int hx, hy;
	pet_head(home.sp, 0, 0, &hx, &hy);
	pose_t p = {0};
	p.act = A_IDLE; p.now = now; p.dt = now;
	int ph = (int)(mus.pos_ms % 1000 * 360 / 1000);
	p.x = VZ_X + VZ_W / 2 - 8 + (on ? isin(ph) * 6 / 1024 : 0);
	int jump = on ? mus.kick * 5 / 255 : 0;
	p.y = home.sp == SP_BURBU ? fy - 16 - jump : fy - jump;
	p.f = on && (mus.beatn & 1) ? -1 : 1;
	p.m.happy = on && mus.kick > 100;
	p.m.sleep = !on;
	pet_draw(home.sp, &p);
	if (on && mus.beatn != mus.last_beat) {
		mus.last_beat = mus.beatn;
		if (mus.beatn % 2 == 0) part_add(mus.beatn % 8 == 0 ? P_HEART : P_NOTE, p.x - 12 + (int)(mrnd() % 24), p.y + hy - 2, 0, now, 1300);
	}
	parts_draw(now);
}
static void draw_options(void) {
	static const char *const lab[2] = {"modo", "vista"};
	int m = fw_mode();
	const char *val[2] = {m == 1 ? "aleatorio" : m == 2 ? "repetir una" : "repetir lista", mus.view == 0 ? "ecualizador" : mus.view == 1 ? "fiesta" : "ondas"};
	rrect_fill(8, 66, 112, 37, 5, C_PANEL2);
	rrect(8, 66, 112, 37, 5, C_ACCENT);
	text(14, 70, "// opciones", 1, C_DIM);
	for (int i = 0; i < 2; i++) {
		int y = 81 + i * 10, sel = i == mus.opt_sel;
		if (sel) { fill(11, y - 1, 106, 10, C_PANEL); vline(11, y - 1, 10, C_ACCENT); }
		text(15, y, lab[i], 1, sel ? C_TEXT : C_MUTED);
		text(114 - text_w(val[i], 1), y, val[i], 1, C_ACCENT);
	}
}

static void draw_player(uint32_t now) {
	clear(C_BG);
	text(3, 16, "// now_playing", 1, C_DIM);
	char ib[16]; int n = 0;
	if (mus.fq >= 0) { fmt_u(ib, (unsigned)folder_pos(mus.fq, fw_index()) + 1, 1); while (ib[n]) n++; ib[n++] = '/'; fmt_u(ib + n, fold_cnt[mus.fq], 1); }
	else { fmt_u(ib, (unsigned)fw_index() + 1, 1); while (ib[n]) n++; ib[n++] = '/'; fmt_u(ib + n, (unsigned)fw_total(), 1); }
	text(3, 27, ib, 1, C_DIM);
	const char *st = mus.playing ? "playing" : fw_state() == FW_PAUSE ? "paused" : "stopped";
	int sx = UI_W - 3 - text_w(st, 1);
	text(sx, 27, st, 1, mus.playing ? C_ACCENT : C_MUTED);
	if (!mus.playing || (now / 500) % 2) fill(sx - 5, 29, 3, 3, mus.playing ? C_ACCENT : C_MUTED);
	marquee_at(mus.cur_title, 3, UI_W - 3, 37, C_TEXT, mus.pos_ms);
	marquee_at(mus.cur_sub, 3, UI_W - 3, 47, C_MUTED, mus.pos_ms);
	rrect_fill(VZ_X - 1, VZ_Y - 2, VZ_W + 2, VZ_H + 3, 3, C_PANEL);
	rrect(VZ_X - 1, VZ_Y - 2, VZ_W + 2, VZ_H + 3, 3, C_LINE);
	if (mus.view == 0) draw_fft(); else if (mus.view == 1) draw_party(now); else draw_scan();   /* equalizer → party → waves */
	if (mus.toast && (int32_t)(now - mus.toast_t0) >= 0 && now - mus.toast_t0 < 2600) {
		int x = text(VZ_X + 3, VZ_Y + 2, "@", 1, C_DIM);
		text(x, VZ_Y + 2, cfg.pet, 1, C_MUTED);
		text_clip(VZ_X + 3, VZ_Y + 11, mus.toast, C_TEXT, VZ_X, VZ_X + VZ_W - 2);
	}
	int sum = 0, pk = 0;
	for (int b = 0; b < NBANDS; b++) { sum += mus.band[b]; if (mus.band[b] > pk) pk = mus.band[b]; }
	char rb[24];
	if (mus.playing) {
		int r = level_db(sum / NBANDS), p = level_db(pk); n = 0;
		const char *a = r ? "rms -" : "rms "; while (*a) rb[n++] = *a++;
		fmt_u(rb + n, (unsigned)(-r), 1); while (rb[n]) n++;
		a = p ? " · pk -" : " · pk "; while (*a) rb[n++] = *a++;
		fmt_u(rb + n, (unsigned)(-p), 1);
	} else { const char *a = "rms -- · pk --"; n = 0; while ((rb[n] = a[n])) n++; }
	const char *vn = mus.view == 0 ? "ecualizador" : mus.view == 1 ? "fiesta" : "ondas";
	int vw = text_w(vn, 1);
	text_clip(3, 121, rb, C_DIM, 3, UI_W - 6 - vw);
	text(UI_W - 3 - vw, 121, vn, 1, C_ACCENT);
	char tb[8]; int pos = fw_pos(), dur = fw_dur();
	fmt_time(tb, (uint32_t)pos); text(2, 132, tb, 1, C_MUTED);
	fmt_time(tb, (uint32_t)(dur > 0 ? dur : 0)); text(UI_W - 2 - text_w(tb, 1), 132, tb, 1, C_MUTED);
	int bx = 35, bw = 58, p = dur > 0 ? imin(bw, pos * bw / dur) : 0;
	fill(bx, 135, bw, 2, C_LINE2); fill(bx, 135, p, 2, C_ACCENT);
	fill(bx + p - 1, 133, 3, 6, C_TEXT);
	int cy = 150, m = fw_mode();
	text(3, cy - 3, "SHF", 1, m == 1 ? C_ACCENT : C_DIM);
	const char *rp = m == 2 ? "RP1" : "RPT";
	text(UI_W - 3 - text_w(rp, 1), cy - 3, rp, 1, m != 1 ? C_ACCENT : C_DIM);
	vline(33, cy - 4, 9, C_TEXT); tri_fill(42, cy - 4, 42, cy + 4, 35, cy, C_TEXT);
	vline(95, cy - 4, 9, C_TEXT); tri_fill(86, cy - 4, 86, cy + 4, 93, cy, C_TEXT);
	circle_fill(64, cy, 9, C_ACCENT);
	if (mus.playing) { fill(60, cy - 4, 3, 9, C_BG); fill(66, cy - 4, 3, 9, C_BG); }
	else tri_fill(61, cy - 5, 61, cy + 5, 69, cy, C_BG);
	if (mus.opts) draw_options();
	if (mus.volmode) {
		int v = fw_volume(); if (v < 0) v = 0; if (v > 100) v = 100;
		rrect_fill(12, 89, 104, 27, 4, C_PANEL2);                         /* volume, and how to reach the options */
		rrect(12, 89, 104, 27, 4, C_ACCENT);
		text(18, 94, "vol", 1, C_MUTED);
		fill(40, 97, 52, 2, C_LINE2); fill(40, 97, v * 52 / 100, 2, C_ACCENT);
		fill(40 + v * 52 / 100 - 1, 94, 3, 7, C_TEXT);
		char vb[6]; fmt_u(vb, (unsigned)v, 1); text(97, 94, vb, 1, C_TEXT);
		text_center(64, 105, "CENTRO: opciones", 1, C_DIM);
	}
	if (mus.hold_t0 && !mus.hold_done) {                                /* holding VOL: shuffle is coming */
		uint32_t a = now - mus.hold_t0 + UI_HOLD_MS, need = SHUFFLE_HOLD_MS;
		rrect_fill(12, 96, 104, 18, 4, C_PANEL2); rrect(12, 96, 104, 18, 4, C_ACCENT2);
		text(18, 101, fw_mode() == 1 ? "quitar aleatorio" : "aleatorio", 1, C_TEXT);
		fill(18, 110, 92, 2, C_LINE2); fill(18, 110, (int)(imin((int)a, (int)need) * 92 / (int)need), 2, C_ACCENT2);
	}
	draw_status_path(now, "~/música");
}

/* always called (also outside the app) to keep the folder and the beat up to date */
static void music_background(uint32_t now) {
	uint32_t dms = now - mus.last; if (dms > 200) dms = 200;
	mus.last = now;
	db_autoscan(now, 0);
	if (!mus.inited || !fw_db_ready()) return;                   /* don't touch the firmware until the app is opened / while it is busy */
	mus.playing = fw_state() == FW_PLAY;
	if (mus.playing) mus.pos_ms += dms;
	folder_guard(now);
	if (fw_index() != mus.pos_idx) { mus.pos_idx = fw_index(); mus.pos_ms = (uint32_t)fw_pos() * 1000; }
	folders_scan();
}

#if MUS_DEBUG
/* diagnostics bar (Music only):
 *   s = player (0 stopped, 1 paused, 2 playing, 5 waiting for audio; "!" = more than 3 s in 5)
 *   k = commands run by the cpu0 messenger · w = queued (held) commands · x = dropped (if any)
 *   c = messenger alive (1) · p = messenger private stack used, in hundreds of bytes (of 28) · d = database (0 idle)
 *   f = state-5 rescues by lo_watch (if any; should be 0) · r = screen rescues (if any). Red = something is wrong. */
static int dbg_stk = -1; static uint32_t dbg_t, dbg_s5;
static void dbg_put(char *b, int *n, char key, int v) {
	if (*n) b[(*n)++] = ' ';
	b[(*n)++] = key;
	if (v < 0) { b[(*n)++] = '-'; return; }
	char t[12]; fmt_u(t, (unsigned)v, 1); for (int j = 0; t[j] && *n < 38; j++) b[(*n)++] = t[j];
}
static void music_debug_bar(uint32_t now) {
	if (now - dbg_t >= 1000) { dbg_t = now; dbg_stk = fw_stack_used(); }
	int st = fw_state();
	if (st != FW_WAIT) dbg_s5 = 0; else if (!dbg_s5) dbg_s5 = now | 1;
	int s5_long = dbg_s5 && now - dbg_s5 > 3000;
	volatile box_t *x = BOX;
	char b[40]; int n = 0;
	dbg_put(b, &n, 's', st); if (s5_long) b[n++] = '!';
	dbg_put(b, &n, 'k', (int)x->ncmd);
	dbg_put(b, &n, 'w', (int)(x->cw - x->cr));
	if (x->ndrop) dbg_put(b, &n, 'x', (int)x->ndrop);
	dbg_put(b, &n, 'c', fw_cpu0_alive());
	dbg_put(b, &n, 'p', dbg_stk < 0 ? -1 : (dbg_stk + 99) / 100);
	dbg_put(b, &n, 'd', fw_db_state());
	if (x->nfix) dbg_put(b, &n, 'f', (int)x->nfix);
	if (fwd.recov) dbg_put(b, &n, 'r', (int)fwd.recov);
	b[n] = 0;
	int bad = s5_long || x->ndrop || !fw_cpu0_alive() || fw_db_state() || fwd.recov || dbg_stk > 2500;
	fill(0, 0, UI_W, 12, C_PANEL); hline(0, 12, UI_W, C_LINE);
	text(3, 2, b, 1, bad ? C_DANGER : C_ACCENT2);
}
#endif

static void music_frame(uint32_t now) {
	if (!mus.inited) {                                           /* no memory for the library */
		clear(C_BG); text_center(64, 70, "sin memoria :(", 1, C_DANGER); draw_status_path(now, "~/música"); return;
	}
	if (!fw_db_ready()) {                                        /* the firmware is (re)building the library */
		clear(C_BG);                                             /* (the stock UI said "reading card": after the SD changed) */
		for (int i = 0; i < 5; i++) { int h = 4 + (isin((int)(now / 3 + i * 60)) + 1024) * 10 / 2048; fill(49 + i * 6, 76 - h, 4, h, C_ACCENT); }
		text_center(64, 84, "leyendo tarjeta...", 1, C_TEXT);
		text_center(64, 98, "la SD cambió: el MP3", 1, C_DIM);
		text_center(64, 108, "indexa tus canciones", 1, C_DIM);
		draw_status_path(now, "~/música"); return;
	}
	cache_misses = 0;
	if (mus.volmode && now - mus.vol_t0 > 2500) mus.volmode = 0;
	if (mus.hold_t0 && ui_held != UI_K_DOWN) mus.hold_t0 = 0;          /* VOL released */
	if (mus.opts && now - mus.opts_t0 > 5000) mus.opts = 0;
	cur_song();
	music_spectrum();
	if (mus.scr == MS_LIST) draw_list(now); else draw_player(now);
}
static void music_tick(uint32_t now) {
	mus.frame++;
	fps_n++;
	if (now - fps_t0 >= 1000) { fps_s = fps_n; fps_n = 0; q_ok_s = q_ok; q_ok = 0; fps_t0 = now; }
	music_frame(now);
#if MUS_DEBUG
	music_debug_bar(now);
#endif
}

#endif
