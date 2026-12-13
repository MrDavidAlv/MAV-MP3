/* HOME screen: status bar (prompt + battery) and the virtual companion's world.
 * At power-on: random activity. It talks in a speech bubble (sweet, health, geek and species-specific lines).
 * Keys: MENU = pet it, VOL = feed it, PREVIOUS = play, NEXT = special activity, CENTRE = app menu (mav.h).
 * Claudito: 3 strokes in a row (MENU ×3 within 2 s) = evil mode (a joke). */
#ifndef MAV_HOME_H
#define MAV_HOME_H
#include "../core/input.h"
#include "pets.h"

#define N_(a) (int)(sizeof(a) / sizeof((a)[0]))
#define USER_NAME "~"                       /* "~" in a message = your name (companion settings) */

static const char *const M_HELLO[] = {"¡hola, " USER_NAME "! ♥", "¡llegaste! te extrañé ♥", "¡buenos días, ingeniero!", "¡hey! ¿qué construimos hoy?"};
static const char *const M_SWEET[] = {
	"te quiero mucho ♥", "eres mi humano favorito", "¡qué bueno verte, " USER_NAME "!", "hoy lo vas a hacer genial ♥",
	"abrazo virtual ♥♥♥", "estoy orgulloso de ti", "eres más fuerte de lo que crees", "gracias por cuidarme ♥",
	"sonríe, te queda lindo"};
static const char *const M_HEALTH[] = {
	"¿ya bebiste agua? ♥", "come una fruta, porfi", "hora de estirarse ♥", "¡a moverse! 10 sentadillas",
	"respira hondo 3 veces", "descansa la vista 20 seg", "endereza la espalda ♥", "hoy a dormir temprano, ¿sí?",
	"¿otro tintico? mejor aguita ♥", "sal a caminar un ratito"};
static const char *const M_GEEK[] = {
	"hora de leer un ratito", "un commit al día ♥", "aprende algo nuevo hoy", "mucha IA... ¡pero tú más!",
	"ros2 topic echo /cariño", "nav2: meta alcanzada ♥", "SLAM: mapeando tu día", "/cmd_vel: hacia tus sueños",
	"colcon build de buenos hábitos", "0 warnings, 100% cariño", "always @(posedge cariño)", "git push y a descansar",
	"documenta tu código :)", "pon NCS y a programar ♥"};
static const char *const M_SP[SP_N][4] = {
	{"compilando cariño...", "mis gafas ven tu talento", "¿probamos un test?", "refactor de tu día ♥"},
	{"glu glu... ¡hola!", "nadar es mi cardio", "burbujitas para ti ♥", "el ESP8266 me da de comer"},
	{"F = m·a ♥", "deriva tus sueños, integra tus logros", "la gravedad me ama", "eres mi eigenvalor ♥"},
	{"¡boing boing!", "¿una zanahoria?", "orejitas felices ♥", "salta conmigo"},
	{"beep boop ♥", "scan: eres genial", "batería de amor: 100%", "sistema: feliz ♥"},
	{"nav2: meta alcanzada ♥", "slam_toolbox: mapeando tu día", "amcl: te encontré ♥", "4WD: tracción de cariño"},
	{"miau ♥", "prrrr...", "¿me rascas la panza?", "una siestita y ya"},
	{"¡guau! ¡paseo!", "¿quién es buen humano? ¡tú!", "traigo la pelota ♥", "mueve la colita"},
	{"¿en qué te ayudo hoy?", "leí todo tu repo ♥", "tests en verde ♥", "pensando... en ti ♥"},
	{"¡ajá, compadre! ♥", "un joropo pa' ti ♥", "el llano es mi casa", "¿un bañito en el caño?"},
	{"¡ala, qué más pues! ♥", "¡achichay, qué frío!", "¡ananay, qué bonito! ♥", "vea pues, guambra ♥"}};
static const char *const M_FOOD[SP_N] = {"¡agüita! tú también bebe ♥", "ñam ñam escamitas ♥", "una manzana al día ♥",
	"¡zanahoria! ¿y tú comiste?", "cargando... ¿y tu comida?", "en el dock... ¿y tú comiste?", "¡pescadito! prrr ♥", "¡hueso! ¡gracias! ♥", "ñam ñam tokens ♥",
	"¡pastico fresco! ¿y tú?", "¡alfalfita! ¡ananay! ♥"};
static const char *const M_SPECIAL[SP_N] = {"compilando... ¡0 errores! ♥", "te mando una burbuja ♥", "¡eureka! F = m·a ♥",
	"¡boing! ¡boing! ¡boing!", "lidar: escaneando... ♥", "SLAM: mapeando... ♥", "prrrr... te quiero", "¡guau guau! ♥", "* cavilando... maquinando...",
	"¡zapateo de joropo! ♥", "¡cui cui! saltos de alegría"};
static const char *const M_PLAY[SP_N] = {"malabares con llaves { }", "¡a nadar rápido!", "hora de leer un ratito ♥",
	"¡a saltar!", "modo fiesta: on", "nav2: rumbo a la meta", "¡ovillo! ¡ovillo!", "¡atrapa la pelota!", "escribiendo un diff ♥",
	"¡a chapotear en el caño!", "¡a corretear, ñañito!"};
static const char *const M_EVIL[] = {"jejeje... activando modo malvado", "hackeando a " USER_NAME "...",
	"acceso root concedido >:)", "¡controlaré el mundo! muajaja", "...es broma ♥ te quiero mucho"};
static const uint16_t EVIL_MS[] = {0, 800, 2800, 4600, 6400};
#define EVIL_END 8200
static const char *const M_TIPS[] = {"tip: MENU = mimos ♥", "tip: VOL = comidita", "tip: < > juega conmigo", "tip: apps > mi amigo"};
static const char *const M_WELCOME_BACK[] = {"¡volviste! ♥", "te extrañé ♥", "¿qué hacemos ahora?", "¡hola otra vez!"};
static const uint16_t SPECIAL_MS[SP_N] = {4000, 2800, 3800, 2800, 3000, 3400, 3200, 2600, 3600, 3400, 3000};

static struct {
	int sp, act, f, battery, charging, launch, tips, low_warned, evil_step, strokes;
	int x16, y16, tx, ty;                     /* position in 1/16 px, and destination */
	uint32_t act_t0, act_len, last, next_blink, blink_t0, next_msg, msg_t0, msg_len, poof_t0, next_part, next_turn, strokes_t0;
	const char *msg;
	char msgbuf[64], msgx[72];
	uint32_t rng;
} home;

static uint32_t hrnd(void) { home.rng = home.rng * 1664525u + 1013904223u; return home.rng >> 8; }
static const char *pick(const char *const *a, int n) { return a[hrnd() % (uint32_t)n]; }

static void say(const char *m, uint32_t now) {
	m = tr(m);                                                        /* language (before inserting your name) */
	const char *t = m;
	while (*t && *t != '~') t++;
	if (*t) {                                                         /* "~" = your name, exactly as you wrote it */
		int n = 0;
		for (t = m; *t && n < 70; t++) {
			if (*t != '~') { home.msgx[n++] = *t; continue; }
			for (const char *u = cfg.user; *u && n < 70; u++) home.msgx[n++] = *u;
		}
		home.msgx[n] = 0; m = home.msgx;
	}
	home.msg = m; home.msg_t0 = now;
	home.msg_len = (uint32_t)text_len(m) * 45 + 3800;
	home.next_msg = now + home.msg_len + 6000 + hrnd() % 7000;
}
static void say2(const char *a, const char *b, uint32_t now) {            /* a + b, without libc */
	int n = 0;
	a = tr(a);
	while (*a && n < 62) home.msgbuf[n++] = *a++;
	while (*b && n < 62) home.msgbuf[n++] = *b++;
	home.msgbuf[n] = 0;
	say(home.msgbuf, now);
}

static int is_fish(void) { return home.sp == SP_BURBU; }
static int roams(void) { return is_fish() || home.sp == SP_TOBY || home.sp == SP_AXIOMA; }   /* they move around while playing */

static void set_act(int a, uint32_t now, uint32_t len) {
	home.act = a; home.act_t0 = now; home.act_len = len;
	evil_on = 0;
	if (a == A_WALK || (a == A_PLAY && roams())) {
		home.tx = 24 + (int)(hrnd() % 81);
		if (is_fish()) home.ty = 36 + (int)(hrnd() % 84);
	}
	if (is_fish()) {
		if (a == A_NAP) { home.ty = 132; }
		if (a == A_EAT) { home.ty = 44; }
	}
	if (a == A_SPECIAL) pet_special_start(home.sp);
}

/* claudito's evil mode (it's a joke ♥) */
static void start_evil(uint32_t now) {
	set_act(A_SPECIAL, now, EVIL_END);
	evil_on = 1; evil_t0 = now; home.evil_step = 1;
	say(M_EVIL[0], now);
}

/* pick the next activity at random (sometimes it comments on it) */
static void pick_act(uint32_t now) {
	static const uint8_t w[A_N] = {3, 3, 2, 3, 1, 1, 0};                     /* weights: idle walk play special eat nap */
	int sum = 0, r;
	for (int i = 0; i < A_N; i++) sum += w[i];
	r = (int)(hrnd() % (uint32_t)sum);
	int a = 0;
	while (r >= w[a]) r -= w[a++];
	uint32_t len = a == A_IDLE ? 3500 + hrnd() % 3000 : a == A_WALK ? 9000 : a == A_PLAY ? 4500 :
	               a == A_SPECIAL ? SPECIAL_MS[home.sp] : a == A_EAT ? 3200 : 9000 + hrnd() % 5000;
	if (a == A_SPECIAL && home.sp == SP_CLAUDITO && hrnd() % 100 < 35) { start_evil(now); return; }
	set_act(a, now, len);
	if (hrnd() % 2 && now - home.msg_t0 > home.msg_len) {
		if (a == A_SPECIAL) say(M_SPECIAL[home.sp], now);
		else if (a == A_PLAY) say(M_PLAY[home.sp], now);
		else if (a == A_NAP) say("una siestita... zzz", now);
		else if (a == A_EAT) say(M_FOOD[home.sp], now);
	}
}

static void home_set_battery(int pct, int charging) {
	pct = pct < 0 ? 0 : pct > 100 ? 100 : pct;
	if (charging && !home.charging) say("¡qué rico, energía! ♥", home.last);
	home.battery = pct; home.charging = charging;
}

/* apply the companion from the settings (at boot and after leaving the companion app) */
static void change_pet(int sp, uint32_t now) {
	home.sp = sp; home.poof_t0 = now;
	home.x16 = 64 * 16; home.y16 = 84 * 16; home.f = 1;
	for (int i = 0; i < NPART; i++) parts[i].kind = P_NONE;
	set_act(A_HAPPY, now, 1800);
	say2("¡hola! soy ", cfg.pet, now);
}

static void home_init(uint32_t now, uint32_t seed) {
	home.rng = seed * 2654435761u + 1;
	pets_rng = seed ^ 0x9e37u;
	home.last = now; home.launch = -1;
	home.battery = 87; home.charging = 0;
	hrnd(); home.sp = cfg.sp < SP_N ? cfg.sp : 0;                   /* ONE companion: the one chosen in the companion app */
	home.x16 = (40 + (int)(hrnd() % 48)) * 16; home.y16 = 84 * 16; home.f = hrnd() % 2 ? 1 : -1;
	home.next_blink = now + 1200;
	/* at power-on it is already doing something */
	static const uint8_t start[] = {A_WALK, A_PLAY, A_SPECIAL, A_EAT};
	int a = start[hrnd() % 4];
	set_act(a, now, a == A_SPECIAL ? SPECIAL_MS[home.sp] : a == A_WALK ? 9000 : 4000);
	say(pick(M_HELLO, N_(M_HELLO)), now);
}

static void home_input(int k, uint32_t now) {
	if (home.act == A_NAP) { set_act(A_HAPPY, now, 1500); say("¡hola! ya desperté ♥", now); return; }
	switch (k) {
	case UI_K_UP:
		if (now - home.strokes_t0 > 2000) { home.strokes = 0; home.strokes_t0 = now; }
		if (home.sp == SP_CLAUDITO && ++home.strokes >= 3 && !evil_on) { home.strokes = 0; start_evil(now); break; }
		set_act(A_HAPPY, now, 2200); say(pick(M_SWEET, N_(M_SWEET)), now); home.next_part = now; break;
	case UI_K_DOWN:  set_act(A_EAT, now, 3200); say(M_FOOD[home.sp], now); break;
	case UI_K_LEFT:  set_act(A_PLAY, now, 4500); say(M_PLAY[home.sp], now); break;          /* ⏮ play with it */
	case UI_K_RIGHT:                                                                          /* ⏭ its special move */
		if (home.sp == SP_CLAUDITO && hrnd() % 100 < 35) { start_evil(now); break; }
		set_act(A_SPECIAL, now, SPECIAL_MS[home.sp]); say(M_SPECIAL[home.sp], now); break;
	}
}
/* back from the app menu */
static void home_resume(uint32_t now) {
	home.last = now;
	if (home.act == A_NAP) set_act(A_HAPPY, now, 1500);
	say(pick(M_WELCOME_BACK, N_(M_WELCOME_BACK)), now);
}

/* ---------- update ---------- */

static void move_towards(uint32_t dms, int speed) {               /* speed in px/s */
	int x = home.x16, step = (int)dms * speed * 16 / 1000;
	int dx = home.tx * 16 - x;
	if (iabs(dx) <= step) home.x16 = home.tx * 16; else home.x16 += dx > 0 ? step : -step;
	if (dx > 16) home.f = 1; else if (dx < -16) home.f = -1;
	if (is_fish()) {
		int dy = home.ty * 16 - home.y16, sy = imax(1, step / 2);
		if (iabs(dy) <= sy) home.y16 = home.ty * 16; else home.y16 += dy > 0 ? sy : -sy;
	}
}

static void home_update(uint32_t now) {
	uint32_t dms = now - home.last; if (dms > 100) dms = 100;
	home.last = now;
	uint32_t dt = now - home.act_t0;
	int at = home.x16 == home.tx * 16 && (!is_fish() || home.y16 == home.ty * 16);

	switch (home.act) {
	case A_WALK:
		move_towards(dms, is_fish() ? 18 : 22);
		if (at || dt > home.act_len) pick_act(now);
		break;
	case A_PLAY:
		if (roams()) {
			move_towards(dms, is_fish() ? 45 : home.sp == SP_AXIOMA ? 26 : 40);
			if (at) { home.tx = home.tx < 64 ? 96 + (int)(hrnd() % 12) : 22 + (int)(hrnd() % 12); if (is_fish()) home.ty = 36 + (int)(hrnd() % 84); }
		}
		if (dt > home.act_len) pick_act(now);
		break;
	case A_EAT: case A_NAP:
		if (is_fish()) move_towards(dms, 20);
		if (dt > home.act_len) pick_act(now);
		break;
	default:
		if (is_fish() && home.act == A_IDLE && (int32_t)(now - home.next_turn) >= 0) { home.f = -home.f; home.next_turn = now + 2500 + hrnd() % 3000; }
		if (dt > home.act_len) pick_act(now);
	}
	if (evil_on) {                                                        /* evil mode script */
		uint32_t e = now - evil_t0;
		while (home.evil_step < N_(EVIL_MS) && e >= EVIL_MS[home.evil_step]) {
			say(M_EVIL[home.evil_step], now);
			if (home.evil_step == N_(EVIL_MS) - 1) { evil_on = 2; home.next_part = now; }
			home.evil_step++;
		}
	}
	if ((int32_t)(now - home.next_blink) >= 0) { home.blink_t0 = now; home.next_blink = now + 2000 + hrnd() % 3000; }

	/* chatting */
	if ((int32_t)(now - home.next_msg) >= 0 && home.act != A_NAP) {
		if (home.tips < N_(M_TIPS)) say(M_TIPS[home.tips++], now);
		else if (home.battery < 15 && !home.charging && !home.low_warned) { home.low_warned = 1; say("batería baja... ¿me cargas? ♥", now); }
		else {
			uint32_t r = hrnd() % 100;
			if (r < 30) say(M_SP[home.sp][hrnd() % 4], now);
			else if (r < 55) say(pick(M_SWEET, N_(M_SWEET)), now);
			else if (r < 78) say(pick(M_HEALTH, N_(M_HEALTH)), now);
			else say(pick(M_GEEK, N_(M_GEEK)), now);
		}
	}
	if (home.battery >= 20 || home.charging) home.low_warned = 0;
}

/* ---------- drawing ---------- */

/* Bluetooth icon in the bar: 0 = off (hidden), 1 = on (grey), 2 = headphones connected (colour); set by
 * bt_background (apps/bluetooth.h) every half second */
static uint8_t status_bt;
/* status bar: prompt (yourname@companion, or yourname:path) + [Bluetooth] + battery; drops your name if it does not fit */
static void draw_status_path(uint32_t now, const char *path) {
	fill(0, 0, UI_W, 12, C_PANEL);
	hline(0, 12, UI_W, C_LINE);
	int bx = UI_W - 17, by = 3, low = home.battery < 20 && !home.charging;
	char buf[8]; fmt_u(buf, (unsigned)home.battery, 1);
	int n = 0; while (buf[n]) n++; buf[n] = '%'; buf[n + 1] = 0;
	int tx = bx - 3 - text_w(buf, 1), ix = tx - (home.charging ? 10 : 2) - 7;
	int room = (status_bt ? ix - 1 : tx - (home.charging ? 10 : 4)) - 3;
	const char *b2 = path ? path : cfg.pet;
	int x = 3, wu = text_w(cfg.user, 1) + 6, w2 = path_w(b2);
	if (wu + w2 <= room) { x = text(x, 2, cfg.user, 1, C_ACCENT); x = text(x, 2, path ? ":" : "@", 1, C_DIM); }
	else if (!path) x = text(x, 2, "@", 1, C_DIM);
	path_text(x, 2, b2, path ? C_ACCENT2 : C_MUTED);
	fill(status_bt ? ix - 1 : tx - (home.charging ? 9 : 2), 0, UI_W, 12, C_PANEL);   /* whatever did not fit, under the battery */
	if (status_bt) {                                                  /* Bluetooth rune (5×9) */
		uint16_t c = status_bt == 2 ? C_ACCENT : C_MUTED;
		vline(ix + 2, 1, 9, c); line(ix + 2, 1, ix + 4, 3, c); line(ix + 4, 3, ix, 7, c);
		line(ix + 2, 9, ix + 4, 7, c); line(ix + 4, 7, ix, 3, c);
	}
	rect(bx, by, 13, 7, C_MUTED);
	fill(bx + 13, by + 2, 1, 3, C_MUTED);
	int w = (home.battery * 9 + 50) / 100;
	if (home.charging) w = (int)((now / 350) % 10);
	fill(bx + 2, by + 2, imin(9, w), 3, low ? C_DANGER : C_ACCENT);
	text(tx, 2, buf, 1, low ? C_DANGER : C_TEXT);
	if (home.charging) { int lx = tx - 7; line(lx + 3, 2, lx + 1, 6, C_ACCENT2); hline(lx + 1, 6, 4, C_ACCENT2); line(lx + 4, 6, lx + 2, 10, C_ACCENT2); }
}
static void draw_status(uint32_t now) { draw_status_path(now, 0); }

static void draw_poof(int x, int y, uint32_t now) {
	uint32_t a = now - home.poof_t0;
	if (a > 520) return;
	int r = 4 + (int)a / 22, t = 256 - (int)a * 256 / 520;
	circle(x, y, r, C_WHITE, t); circle(x, y, r - 3, K_ACCENT, t);
	for (int k = 0; k < 6; k++) { int ang = k * 60 + (int)a / 4; star_px(x + icos(ang) * (r + 4) / 1024, y + isin(ang) * (r + 4) / 1024, K_GOLD, t, 1); }
}

/* glitch: shifted, red-tinted stripes (evil mode) */
static void glitch(uint32_t now) {
	uint32_t e = now - evil_t0;
	if (e > 700 && (now / 70) % 6 >= 2) return;                         /* at first, continuous glitch */
	for (int b = 0; b < 4; b++) {
		int y0 = 2 + (int)(hrnd() % 150), hh = 2 + (int)(hrnd() % 5), dx = (int)(hrnd() % 13) - 6;
		if (!dx) dx = 3;
		for (int y = y0; y < y0 + hh && y < UI_H; y++) {
			uint16_t *row = &fb[y * UI_W];
			if (dx > 0) for (int x2 = UI_W - 1; x2 >= dx; x2--) row[x2] = row[x2 - dx];
			else for (int x2 = 0; x2 < UI_W + dx; x2++) row[x2] = row[x2 - dx];
			for (int x2 = 0; x2 < UI_W; x2++) row[x2] = mix(row[x2], K_RED, 70);
		}
	}
}

static void home_tick(uint32_t now) {
	home_update(now);
	pet_scene(cfg.bg, now);
	int fish = is_fish();
	pose_t p;
	p.x = home.x16 / 16;
	p.y = fish ? home.y16 / 16 + (home.act == A_IDLE || home.act == A_SPECIAL ? wave(now, 2200, 4) : 0) : pet_ground(home.sp);
	p.f = home.f; p.act = home.act; p.tx = home.tx; p.dt = now - home.act_t0; p.now = now;
	p.m = (mood_t){0};
	p.m.blink = now - home.blink_t0 < 140;
	p.m.happy = home.act == A_HAPPY || evil_on == 2;
	p.m.sleep = home.act == A_NAP;
	p.m.eat = home.act == A_EAT;
	p.m.talk = home.msg && now - home.msg_t0 < (uint32_t)text_len(home.msg) * 40;
	if (now - home.poof_t0 > 200 || now < 200) pet_draw(home.sp, &p);

	int hx, hy;
	pet_head(home.sp, p.x, p.y, &hx, &hy);
	if (((home.act == A_HAPPY && p.dt < 1300) || evil_on == 2) && (int32_t)(now - home.next_part) >= 0) {
		part_add(P_HEART, hx - 12 + (int)(hrnd() % 22), hy, 0, now, 1300); home.next_part = now + 220;
	}
	if (home.act == A_NAP && (int32_t)(now - home.next_part) >= 0) {
		part_add(P_ZZZ, hx + 8, hy + 4, 0, now, 2400); home.next_part = now + 1100;
	}
	if (fish && home.act != A_NAP && (int32_t)(now - home.next_part) >= 0) {
		part_add(P_BUBBLE, p.x + p.f * 14, p.y - 2, 0, now, 2600); home.next_part = now + 1500 + hrnd() % 1200;
	}
	if (home.act == A_PLAY && home.sp == SP_AXI && (int32_t)(now - home.next_part) >= 0) {
		part_add(P_NOTE, hx - 10 + (int)(hrnd() % 20), hy, 0, now, 1400); home.next_part = now + 350;
	}
	parts_draw(now);
	draw_poof(p.x, p.y - (fish ? 0 : 20), now);

	if (home.msg && now - home.msg_t0 < home.msg_len)
		bubble(home.msg, (int)((now - home.msg_t0) / 40), hx, hy - 3, 17);
	draw_status(now);
	if (evil_on == 1) glitch(now);
}

#endif
