/* The player's buttons.
 * - NEXT, PREVIOUS, MENU and VOL: a resistor ladder on ADC channel 1. Measured over USB: idle 0xFEC; with a firm
 *   contact NEXT ~0x000, PREVIOUS ~0x3F0, MENU ~0x80C, VOL ~0xAB7 (matches the stock firmware's table). With a loose
 *   contact the value RISES towards idle (PREVIOUS reaches 0x7D3, VOL 0xC23; MENU 0x922 and VOL 0xE01 were also seen)
 *   → the key is decided by the MINIMUM of the press.
 * - CENTRE is not on the ADC: it is the PMU "power key". Register 0x31: bit6 = pressed, bit4 = released
 *   (they stay set until 1 is written to them).
 * key_poll() is called every ~1–2 ms; key_event() returns the key that was just pressed. */
#ifndef SL6801_KEYS_H
#define SL6801_KEYS_H
#include "sys.h"

enum { K_NONE = 0, K_UP, K_DOWN, K_LEFT, K_RIGHT, K_OK };

#define KEY_IDLE_MIN 0xF00   /* above this: nothing pressed */
#ifndef KEY_DECIDE           /* (MAV reads every 20 ms and defines its own values: device/entry.c) */
#define KEY_DECIDE   20      /* pressed readings before deciding the key (~20–40 ms) */
#endif
#ifndef KEY_RELEASE
#define KEY_RELEASE  4       /* idle readings before considering it released */
#endif

/* ADC key for a value (meant for the minimum of the press) */
static int key_class(uint32_t v) {
	if (v < 0x200) return K_RIGHT;   /* NEXT     ~0x000 */
	if (v < 0x600) return K_LEFT;    /* PREVIOUS ~0x3F0 */
	if (v < 0x960) return K_UP;      /* MENU     ~0x80C */
	if (v < KEY_IDLE_MIN) return K_DOWN;   /* VOL ~0xAB7 */
	return K_NONE;
}
/* compatibility: class of the instantaneous value */
static int key_raw(void) { return key_class(adc_read(1) & 0xFFF); }

static int key_state = K_NONE, key_prev = K_NONE;
static int kadc = K_NONE, kcnt = 0, krel = 0, kdiv = 0, kpwr = 0, kpwr_up = 0;
static uint32_t kmin = 0xFFF;

static void key_pmu(void) {
	if (kpwr_up) { kpwr = 0; kpwr_up = 0; }          /* short tap seen in the previous reading */
	uint8_t s = pmu_rd(0x31) & 0x50;
	if (!s) return;
	pmu_wr(0x31, s);
	if (s & 0x40) kpwr = 1;
	if (s & 0x10) { if (s & 0x40) kpwr_up = 1; else kpwr = 0; }
}

static int key_poll(void) {
#ifndef KEYS_NO_PMU                 /* no PMU while the firmware is alive (it uses it at the same time) */
	if ((kdiv++ & 3) == 0) key_pmu();
#else
	(void)kdiv; (void)key_pmu;
#endif
	uint32_t v = adc_read(1) & 0xFFF;
	if (v < KEY_IDLE_MIN) {
		krel = 0;
		if (kcnt == 0 || v < kmin) kmin = v;
		if (kcnt < 255) kcnt++;
		if (kadc == K_NONE && kcnt >= KEY_DECIDE) kadc = key_class(kmin);
	} else if (++krel >= KEY_RELEASE) {
		kcnt = 0; kadc = K_NONE;
	}
	key_state = kadc != K_NONE ? kadc : (kpwr ? K_OK : K_NONE);
	return key_state;
}

/* Returns the key that was just pressed (edge), or K_NONE. */
static int key_event(void) {
	int k = key_poll();
	int ev = (k != key_prev && k != K_NONE) ? k : K_NONE;
	key_prev = k;
	return ev;
}

#endif
