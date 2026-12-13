#!/bin/sh
# Flash MAV to a Smartlink SL6801 MP3 player over USB.
#
#   tools/flash.sh check     which mode the player is in (2801 = normal/USB disk, 2800 = bootloader, or not connected)
#   tools/flash.sh backup    save the WHOLE 2 MB flash to private/backups/ (do this first, once)        [bootloader]
#   tools/flash.sh install   write MAV (build/zone.bin) and the three firmware patches (private/patches/),
#                            backing up every region it touches and reading everything back to verify     [bootloader]
#   tools/flash.sh restore   put the three patched firmware blocks back as they came from the factory    [bootloader]
#
# Bootloader mode: switch the player OFF, hold its bootloader key (on the author's unit: NEXT ⏭), plug the USB cable in
# and keep holding the key until this script says it is done. The boot ROM (0x000000-0x012000) is never written, so the
# bootloader is always there to recover from.
#
# Flash map touched:  0x124000 Ebook menu filter (patch) · 0x11C000 autostart hooks (patch) · 0x147000 boot logo (patch)
#                     0x18B000.. free zone: loader, boot image, MAV, tail, languages (build/zone.bin)
set -e
D=$(cd "$(dirname "$0")/.." && pwd)                       # repository root
T="$D/third_party/smartlink_flash/smtlink_dump"           # https://github.com/ilyakurdyukov/smartlink_flash
P="$D/private/patches"; Z="$D/build/zone.bin"; BK="$D/private/backups"

usb_mode() { for d in /sys/bus/usb/devices/*; do [ "$(cat "$d/idVendor" 2>/dev/null)" = "301a" ] && { cat "$d/idProduct"; return 0; }; done; return 0; }
need_tool() { [ -x "$T" ] || { echo "ERROR: $T not found. See docs/FLASHING.md (build smartlink_flash into third_party/)."; exit 1; }; }
need_bootloader() {
	need_tool
	m=$(usb_mode)
	[ "$m" = 2800 ] && return 0
	echo "ERROR: the player must be in BOOTLOADER mode (USB id 301a:2800); now: ${m:-not connected}."
	echo "       Switch it OFF, hold the bootloader key (NEXT on the author's unit), plug the USB cable, keep holding."
	exit 1
}
TMP=$(mktemp -d); chmod 777 "$TMP"; trap 'rm -rf "$TMP"' EXIT
STAMP=$(date +%Y%m%d_%H%M%S)

case "$1" in
check)
	m=$(usb_mode)
	case "$m" in
	2800) echo "bootloader mode (301a:2800): ready to flash" ;;
	2801) echo "normal mode (301a:2801): the player is on, as a USB disk" ;;
	*)    echo "no SL6801 player connected" ;;
	esac ;;

backup)
	need_bootloader; mkdir -p "$BK"
	echo "Reading the whole flash (2 MB). The password prompt is for USB access..."
	pkexec "$T" --id 301a:2800 chip 6801 timeout 5000 init read_flash 0 0x200000 "$TMP/flash.bin" 2>&1 | grep -v "^dump" || true
	[ "$(stat -c %s "$TMP/flash.bin" 2>/dev/null)" = 2097152 ] || { echo "NOTHING WAS READ (password cancelled or player not ready)."; exit 1; }
	cp "$TMP/flash.bin" "$BK/flash_$STAMP.bin"
	[ -e "$D/private/flash_dump.bin" ] || cp "$TMP/flash.bin" "$D/private/flash_dump.bin"
	echo "Saved: private/backups/flash_$STAMP.bin (and private/flash_dump.bin, used to build the patches)." ;;

install)
	need_bootloader
	for f in "$Z" "$P/sector_124000_ebook.bin" "$P/sector_11C000_autostart.bin" "$P/sector_147000_logo.bin"; do
		[ -s "$f" ] || { echo "ERROR: missing $f. Run: make image && make patches"; exit 1; }
	done
	NZ=$(stat -c %s "$Z"); NB=$(( (NZ + 4095) / 4096 * 4096 ))
	[ "$(dd if="$Z" bs=1 skip=$((0x12000)) count=4 2>/dev/null)" = "MP3U" ] || { echo "ERROR: build/zone.bin has no MAV inside"; exit 1; }
	echo "Writing MAV ($NZ bytes at 0x18B000) and the firmware patches (0x124000, 0x11C000, 0x147000)..."
	pkexec "$T" --id 301a:2800 chip 6801 timeout 5000 init \
		read_flash 0x18B000 $NB "$TMP/old_zone.bin" read_flash 0x124000 0x1000 "$TMP/old_124.bin" \
		read_flash 0x11C000 0x1000 "$TMP/old_11C.bin" read_flash 0x147000 0x1000 "$TMP/old_147.bin" \
		read_flash 0x1FC000 0x4000 "$TMP/old_psmp.bin" \
		write_flash 0x124000 0 0 "$P/sector_124000_ebook.bin" write_flash 0x11C000 0 0 "$P/sector_11C000_autostart.bin" \
		write_flash 0x147000 0 0 "$P/sector_147000_logo.bin" write_flash 0x18B000 0 0 "$Z" \
		read_flash 0x124000 0x1000 "$TMP/new_124.bin" read_flash 0x11C000 0x1000 "$TMP/new_11C.bin" \
		read_flash 0x147000 0x1000 "$TMP/new_147.bin" read_flash 0x18B000 "$NZ" "$TMP/new_zone.bin" 2>&1 | grep -v "^dump" || true
	[ -s "$TMP/old_zone.bin" ] || { echo "NOTHING WAS WRITTEN (password cancelled or player not ready): the flash is unchanged."; exit 1; }
	mkdir -p "$BK"
	for r in zone 124 11C 147 psmp; do cp "$TMP/old_$r.bin" "$BK/before_${r}_$STAMP.bin"; done
	echo "(backup of what was there: private/backups/before_*_$STAMP.bin; psmp = your saved settings)"
	cmp -s "$TMP/new_zone.bin" "$Z" && cmp -s "$TMP/new_124.bin" "$P/sector_124000_ebook.bin" \
		&& cmp -s "$TMP/new_11C.bin" "$P/sector_11C000_autostart.bin" && cmp -s "$TMP/new_147.bin" "$P/sector_147000_logo.bin" \
		&& echo "VERIFIED: everything was written correctly." \
		|| { echo "MISMATCH! Keep the player connected and run install again (or restore)."; exit 1; }
	echo "Done. Unplug the USB cable, release the key and switch the player ON." ;;

restore)
	need_bootloader
	for s in 124000 11C000 147000; do [ -s "$P/sector_${s}_original.bin" ] || { echo "ERROR: missing $P/sector_${s}_original.bin (make patches)"; exit 1; }; done
	echo "Restoring the three firmware blocks as they came from the factory..."
	pkexec "$T" --id 301a:2800 chip 6801 timeout 5000 init \
		write_flash 0x124000 0 0 "$P/sector_124000_original.bin" write_flash 0x11C000 0 0 "$P/sector_11C000_original.bin" \
		write_flash 0x147000 0 0 "$P/sector_147000_original.bin" \
		read_flash 0x124000 0x1000 "$TMP/a.bin" read_flash 0x11C000 0x1000 "$TMP/b.bin" read_flash 0x147000 0x1000 "$TMP/c.bin" 2>&1 | grep -v "^dump" || true
	cmp -s "$TMP/a.bin" "$P/sector_124000_original.bin" && cmp -s "$TMP/b.bin" "$P/sector_11C000_original.bin" \
		&& cmp -s "$TMP/c.bin" "$P/sector_147000_original.bin" && echo "VERIFIED: factory firmware restored (MAV no longer starts)." \
		|| { echo "MISMATCH or nothing written (password cancelled?)."; exit 1; } ;;

*)
	sed -n '2,15p' "$0" | sed 's/^# \{0,1\}//'; exit 1 ;;
esac
