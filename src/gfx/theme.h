/* Palette taken from the author's web music player (mrdavidalv.github.io/player, style.css), in RGB565. */
#ifndef MAV_THEME_H
#define MAV_THEME_H
#include <stdint.h>

#define RGB565(r, g, b) (uint16_t)((((r) & 0xF8) << 8) | (((g) & 0xFC) << 3) | ((b) >> 3))
#define HEXC(h)         RGB565(((h) >> 16) & 255, ((h) >> 8) & 255, (h) & 255)

#define C_BG      HEXC(0x0e1013)   /* --bg       */
#define C_PANEL   HEXC(0x14171b)   /* --panel    */
#define C_PANEL2  HEXC(0x191d22)   /* --panel-2  */
#define C_LINE    HEXC(0x252a31)   /* --line     */
#define C_LINE2   HEXC(0x323842)   /* --line-2   */
#define C_TEXT    HEXC(0xd3d7dd)   /* --text     */
#define C_MUTED   HEXC(0x7c838d)   /* --muted    */
#define C_DIM     HEXC(0x545b65)   /* --dim      */
#define K_ACCENT  HEXC(0x38c2ff)   /* --accent   (cyan): FIXED (companions' and game pieces' own colours) */
#define K_ACCENT2 HEXC(0x2f8cff)   /* --accent-2 (blue): fixed */
/* INTERFACE COLOUR: 10 themes; C_ACCENT / C_ACCENT2 are variables (ui_set_theme, stored in cfg). */
#define THEME_N 10
static const uint16_t theme_c[THEME_N][2] = {
	{K_ACCENT, K_ACCENT2}, {HEXC(0x3ddc84), HEXC(0x22a95b)}, {HEXC(0xffd23f), HEXC(0xd9a300)}, {HEXC(0xff9f43), HEXC(0xe86a1c)},
	{HEXC(0xff6464), HEXC(0xd63b3b)}, {HEXC(0xff8fb1), HEXC(0xe0568a)}, {HEXC(0xb48cff), HEXC(0x8a5cf6)}, {HEXC(0x2ee6c8), HEXC(0x13a893)},
	{HEXC(0xb8f34a), HEXC(0x78c22a)}, {HEXC(0xe8ecf2), HEXC(0x9aa4b2)}};
static uint16_t ui_acc = K_ACCENT, ui_acc2 = K_ACCENT2;
static uint8_t ui_theme;
#define C_ACCENT  ui_acc
#define C_ACCENT2 ui_acc2
static inline void ui_set_theme(int t) { if (t < 0 || t >= THEME_N) t = 0; ui_theme = (uint8_t)t; ui_acc = theme_c[t][0]; ui_acc2 = theme_c[t][1]; }
static inline int ui_theme_warm(void) { return ui_theme == 3 || ui_theme == 4 || ui_theme == 5; }   /* orange, red, pink */
#define C_DANGER  HEXC(0xc97064)   /* --danger   */
#define C_GRID    HEXC(0x1a1e24)   /* polar grid, between --bg and --line */
#define C_WHITE   HEXC(0xffffff)
#define C_PINK    HEXC(0xff8fb1)   /* cheeks and hearts */
#define C_INK     HEXC(0x23262d)   /* eyes and mouth */

#endif
