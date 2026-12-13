/* Logical keys (same values as device/keys.h). */
#ifndef MAV_INPUT_H
#define MAV_INPUT_H
enum { UI_K_NONE = 0, UI_K_UP, UI_K_DOWN, UI_K_LEFT, UI_K_RIGHT, UI_K_OK, UI_K_HOLD, UI_K_REPEAT };
/* physical: MENU = UP, VOL = DOWN, PREVIOUS = LEFT, NEXT = RIGHT, CENTRE = OK.
 * VOL is delivered on RELEASE (DOWN, short press) or after 0.7 s held (HOLD), like the stock firmware; while still held,
 * REPEAT every 150 ms (lists move one row at a time; screens that do not use it ignore it). */
#define UI_HOLD_MS 700
#define UI_REPEAT_MS 150
/* physical key HELD right now (UI_K_UP/DOWN/LEFT/RIGHT, 0 = none), set by the platform (device/entry.c from the
 * ADC). Games use it for a held VOL (drop faster, walk down) and for sliding. */
static int ui_held;
#endif
