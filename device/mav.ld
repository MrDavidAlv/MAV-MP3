/* MAV (MP3UI.BIN), running alongside the stock firmware. The flash loader copies the RESIDENT part (header + code +
 * data) to free RAM (0x851000) and calls mav_entry. Everything (resident, slots and bss) must fit below 0x867400.
 *
 * What is not always needed goes into the TAIL (core/overlay.h), which is not copied at boot: it lives in flash (XIP
 * 0xDB4000, flash 0x1B4000; placed by tools/mkimage.py) and is copied on demand:
 *   - each companion's drawing (.ovp_d*) → the "drawing" slot in MAV's RAM (only the chosen companion)
 *   - each scene (.ovp_s*)             → the "scene" slot (only the chosen background)
 *   - apps (.ova_*)                    → LVGL's draw buffer (0x825A50–0x82AA50, 20 KB; LVGL does not paint)
 * OVERLAY + NOCROSSREFS: chunks that share an address cannot call each other (the linker enforces it). */
ENTRY(mav_entry)
APP_ADDR = 0x825A50;
APP_END  = 0x82AA50;
TAIL     = 0xDB4000;
SECTIONS {
	. = 0x851000;
	.text : { KEEP(*(.header)) *(.text .text.*) *(.rodata .rodata.*) *(.data .data.*) . = ALIGN(4); }
	__img_end = .;
	OVERLAY : NOCROSSREFS AT(TAIL) {
		.ovp_d0 { KEEP(*(.ovp_d0.head)) *(.ovp_d0.*) . = ALIGN(4); }
		.ovp_d1 { KEEP(*(.ovp_d1.head)) *(.ovp_d1.*) . = ALIGN(4); }
		.ovp_d2 { KEEP(*(.ovp_d2.head)) *(.ovp_d2.*) . = ALIGN(4); }
		.ovp_d3 { KEEP(*(.ovp_d3.head)) *(.ovp_d3.*) . = ALIGN(4); }
		.ovp_d4 { KEEP(*(.ovp_d4.head)) *(.ovp_d4.*) . = ALIGN(4); }
		.ovp_d5 { KEEP(*(.ovp_d5.head)) *(.ovp_d5.*) . = ALIGN(4); }
		.ovp_d6 { KEEP(*(.ovp_d6.head)) *(.ovp_d6.*) . = ALIGN(4); }
		.ovp_d7 { KEEP(*(.ovp_d7.head)) *(.ovp_d7.*) . = ALIGN(4); }
		.ovp_d8 { KEEP(*(.ovp_d8.head)) *(.ovp_d8.*) . = ALIGN(4); }
		.ovp_d9 { KEEP(*(.ovp_d9.head)) *(.ovp_d9.*) . = ALIGN(4); }
		.ovp_d10 { KEEP(*(.ovp_d10.head)) *(.ovp_d10.*) . = ALIGN(4); }
	}
	__ovp_d_vma = ADDR(.ovp_d0);
	. = ALIGN(4);
	OVERLAY : NOCROSSREFS AT(LOADADDR(.ovp_d10) + SIZEOF(.ovp_d10)) {
		.ovp_s0 { KEEP(*(.ovp_s0.head)) *(.ovp_s0.*) . = ALIGN(4); }
		.ovp_s1 { KEEP(*(.ovp_s1.head)) *(.ovp_s1.*) . = ALIGN(4); }
		.ovp_s2 { KEEP(*(.ovp_s2.head)) *(.ovp_s2.*) . = ALIGN(4); }
		.ovp_s3 { KEEP(*(.ovp_s3.head)) *(.ovp_s3.*) . = ALIGN(4); }
		.ovp_s4 { KEEP(*(.ovp_s4.head)) *(.ovp_s4.*) . = ALIGN(4); }
		.ovp_s5 { KEEP(*(.ovp_s5.head)) *(.ovp_s5.*) . = ALIGN(4); }
		.ovp_s6 { KEEP(*(.ovp_s6.head)) *(.ovp_s6.*) . = ALIGN(4); }
		.ovp_s7 { KEEP(*(.ovp_s7.head)) *(.ovp_s7.*) . = ALIGN(4); }
		.ovp_s8 { KEEP(*(.ovp_s8.head)) *(.ovp_s8.*) . = ALIGN(4); }
		.ovp_s9 { KEEP(*(.ovp_s9.head)) *(.ovp_s9.*) . = ALIGN(4); }
		.ovp_s10 { KEEP(*(.ovp_s10.head)) *(.ovp_s10.*) . = ALIGN(4); }
	}
	__ovp_s_vma = ADDR(.ovp_s0);
	. = ALIGN(4);
	.bss (NOLOAD) : { __bss_start = .; *(.bss .bss.* COMMON) . = ALIGN(4); __bss_end = .; }
	ASSERT(__bss_end <= 0x867400, "MAV too big (the loading screen and autostart state sit above)")
	OVERLAY APP_ADDR : NOCROSSREFS AT(LOADADDR(.ovp_s10) + SIZEOF(.ovp_s10)) {
		.ova_games { KEEP(*(.ova_games.head)) *(.ova_games.*) . = ALIGN(4); }
		.ova_companion { KEEP(*(.ova_companion.head)) *(.ova_companion.*) . = ALIGN(4); }
		.ova_settings { KEEP(*(.ova_settings.head)) *(.ova_settings.*) . = ALIGN(4); }
		.ova_diag { KEEP(*(.ova_diag.head)) *(.ova_diag.*) . = ALIGN(4); }
		.ova_3d { KEEP(*(.ova_3d.head)) *(.ova_3d.*) . = ALIGN(4); }
		.ova_arcade { KEEP(*(.ova_arcade.head)) *(.ova_arcade.*) . = ALIGN(4); }
		.ova_tuner { KEEP(*(.ova_tuner.head)) *(.ova_tuner.*) . = ALIGN(4); }
		.ova_about { KEEP(*(.ova_about.head)) *(.ova_about.*) . = ALIGN(4); }
	}
	__ova_vma = ADDR(.ova_games);
	ASSERT(ADDR(.ova_games) + SIZEOF(.ova_games) <= APP_END, "games: does not fit in the LVGL buffer (20 KB)")
	ASSERT(ADDR(.ova_companion) + SIZEOF(.ova_companion) <= APP_END, "companion: does not fit in the LVGL buffer (20 KB)")
	ASSERT(ADDR(.ova_settings) + SIZEOF(.ova_settings) <= APP_END, "settings: does not fit in the LVGL buffer (20 KB)")
	ASSERT(ADDR(.ova_diag) + SIZEOF(.ova_diag) <= APP_END, "diagnostics: does not fit in the LVGL buffer (20 KB)")
	ASSERT(ADDR(.ova_3d) + SIZEOF(.ova_3d) <= APP_END, "toom: does not fit in the LVGL buffer (20 KB)")
	ASSERT(ADDR(.ova_arcade) + SIZEOF(.ova_arcade) <= APP_END, "arcade: does not fit in the LVGL buffer (20 KB)")
	ASSERT(ADDR(.ova_tuner) + SIZEOF(.ova_tuner) <= APP_END, "tuner: does not fit in the LVGL buffer (20 KB)")
	ASSERT(ADDR(.ova_about) + SIZEOF(.ova_about) <= APP_END, "about: does not fit in the LVGL buffer (20 KB)")
	/* cpu0 code executed IN PLACE from flash (XIP; run address = load address): always present, never copied
	   (the cpu0 messenger and the tuner microphone, platform/cpu0.h). It goes at the end of the tail, inside its CRC. */
	.xip (LOADADDR(.ova_about) + SIZEOF(.ova_about)) : AT(LOADADDR(.ova_about) + SIZEOF(.ova_about)) { *(.xip.*) . = ALIGN(4); }
	ASSERT(ADDR(.xip) == LOADADDR(.xip), ".xip must run where it sits in flash")
	__tail_end = LOADADDR(.xip) + SIZEOF(.xip);
	ASSERT(__tail_end <= 0xDD0000, "the tail overlaps the language pack (flash 0x1D0000, core/i18n.h)")
	/DISCARD/ : { *(.ARM.exidx*) *(.comment) *(.ARM.attributes) }
}
