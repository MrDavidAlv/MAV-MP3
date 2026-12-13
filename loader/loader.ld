/* Loader in flash (XIP 0xD8F000 = flash 0x18F000). No writable data. */
ENTRY(mav_load)
SECTIONS {
	. = 0xD8F000;
	.text : { *(.text.entry) *(.text) *(.rodata .rodata.*) }
	ASSERT(. <= 0xD8F400, "loader overlaps the autostart entry")
	. = 0xD8F400;
	.auto : { KEEP(*(.text.auto)) KEEP(*(.text.auto2)) }
	ASSERT(. <= 0xD8F600, "autostart overlaps the take_screen entry")
	. = 0xD8F600;
	.auto3 : { KEEP(*(.text.auto3)) KEEP(*(.text.auto4)) }   /* take_screen fixed at 0xD8F600; then deferred_refresh/keys_blocked/start_waiting */
	ASSERT(. <= 0xD93000, "loader overlaps the boot image (zone +0x8000, XIP 0xD93000)")
	.data : { *(.data .data.*) }
	.bss : { *(.bss .bss.* COMMON) }
	ASSERT(SIZEOF(.data) == 0 && SIZEOF(.bss) == 0, "the loader cannot have writable data")
	/DISCARD/ : { *(.ARM.exidx*) *(.comment) *(.ARM.attributes) }
}
