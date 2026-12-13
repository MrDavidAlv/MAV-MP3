@ Boot stub installed in the flash free zone (XIP 0xD8B000 = flash 0x18B000; XIP = 0xC00000 + offset).
@ stub: launcher of the LEGACY GAMES (takes over the chip): freezes the firmware, copies the games image (linked at
@ RAM 0x851000) from stub+0x100 and jumps to it. Never returns.
@ home_hook (0xD8B080): replaces the firmware's HOME page creation (0xD249A4) called at 0xD1C302. It creates the
@ original home page (so the firmware stays consistent) and then calls autostart (loader.c), which starts MAV.
@ ebook_filter (0xD8B040): click on a main-menu icon. Tab 1 (Ebook) → first the LOADER (0xD8F000, loader.c): if MAV
@ starts (MP3UI.BIN, alongside the firmware) it returns 1 and we go back to the firmware's menu, which keeps running
@ underneath; without a valid image, the legacy games as before.
	.syntax unified
	.thumb
	.text
	.global stub
stub_base:                         @ data label (no Thumb bit) = start of the stub
	.thumb_func
stub:
	cpsid i
	ldr   r0, =0x00868000      @ new stack in free RAM (above the image)
	mov   sp, r0
	ldr   r0, =stub_base + 0x100    @ source: image in flash (right after the header)
	ldr   r1, =0x00851000      @ destination in RAM
	ldr   r2, =stub_base + 0xF8    @ header: size in bytes (multiple of 4)
	ldr   r2, [r2]
1:	ldr   r3, [r0], #4
	str   r3, [r1], #4
	subs  r2, r2, #4
	bgt   1b
	dsb
	isb
	ldr   r0, =0x00851001
	bx    r0
	.ltorg

	.equ  open_app_original, 0xD1BFFC
	.equ  mav_load, 0xD8F001        @ loader.c (linked at 0xD8F000)
	.org  0x40
	.global ebook_filter
	.thumb_func
ebook_filter:
	cmp   r2, #1
	bne   3f
	push  {r0-r4, lr}          @ 6 registers: 8-byte aligned stack
	ldr   r4, =mav_load
	blx   r4                   @ r0 = 1 if MAV started
	cmp   r0, #0
	pop   {r0-r4, lr}
	beq   2f
	movs  r0, #0
	bx    lr                   @ back to the menu (MAV now runs alongside the firmware)
2:	b.w   stub                 @ no valid MP3UI.BIN: legacy games (never returns)
3:	b.w   open_app_original    @ other icons: original call
	.ltorg

	.equ  home_page_orig, 0xD249A5
	.equ  autostart, 0xD8F401    @ loader.c, section .text.auto (fixed at 0xD8F400)
	.org  0x80
	.global home_hook
	.thumb_func
home_hook:
	push  {r4, lr}
	ldr   r4, =home_page_orig
	blx   r4                   @ original home page
	mov   r4, r0               @ its result
	ldr   r0, =autostart
	blx   r0                   @ MAV (when appropriate)
	mov   r0, r4
	pop   {r4, pc}
	.ltorg

@ page_hook (0xD8B0A0): replaces the `bl 0xD1C038` call (at 0xD1C2B0) that the firmware's page creator (0xD1C2AC,
@ r0 = page id) makes for EVERY new page. It makes that call and then take_screen(id): on the first boot page (home 0,
@ database 53/54) we put up our loading screen and block the stock UI's keys, so none of it is ever seen.
	.equ  create_page_orig, 0xD1C039
	.equ  take_screen, 0xD8F601  @ loader.c, section .text.auto3 (fixed at 0xD8F600)
	.org  0xA0
	.global page_hook
	.thumb_func
page_hook:
	push  {r4, lr}
	mov   r4, r0               @ page id
	ldr   r1, =create_page_orig
	blx   r1
	mov   r0, r4
	ldr   r1, =take_screen
	blx   r1
	pop   {r4, pc}
	.ltorg
