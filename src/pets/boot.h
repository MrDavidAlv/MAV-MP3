/* BOOT SCREEN (static image). Replaces the manufacturer's hourglass: the firmware copies it to the display at power-on
 * (0xD474EC → 0x808398, a 128x160 RGB565 image in the flash free zone), before anything else. Then the loader's loading
 * screen (loader/loader.c) repaints THIS same image and only animates the bar (BOOT_BAR_*), so going from firmware to
 * loader to MAV never flickers. The image is stored ready-made in loader/bootimage.bin. */
#ifndef MAV_BOOT_H
#define MAV_BOOT_H
#include "pets.h"

/* progress bar, outline included; the inside (x0+1..x0+w-2, y0+1..y0+h-2) is filled by the loading screen */
#define BOOT_BAR_X 34
#define BOOT_BAR_Y 132
#define BOOT_BAR_W 60
#define BOOT_BAR_H 5

/* Only what matters, and no text to translate (this image is built once, before any language is known):
 * the companion, the system's name, the author and the loading bar. */
static void boot_draw(void) {
	clear(C_BG);
	int cx = UI_W / 2, gy = 70;                                     /* the companion stands on gy */
	for (int r = 30; r >= 20; r -= 2) circle(cx, gy - 14, r, K_ACCENT2, (uint8_t)(34 - r));   /* soft halo */
	pose_t p = {0};
	p.x = cx; p.y = gy; p.act = A_IDLE; p.m.happy = 1;
	pet_draw(SP_GAFITAS, &p);                                       /* with its own colours (not the theme) */
	text_center(cx, 84, "MAV", 3, C_TEXT);
	text_center(cx, 115, "mrdavidalv", 1, C_MUTED);
	rect(BOOT_BAR_X, BOOT_BAR_Y, BOOT_BAR_W, BOOT_BAR_H, C_LINE2);
}

#endif
