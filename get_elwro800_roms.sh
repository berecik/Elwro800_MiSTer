#!/bin/bash
# get_elwro800_roms.sh: downloads the Elwro 800 Junior ROMs and CP/J disks, checks them and puts them in games/Elwro800.
# They come from https://github.com/berecik/Elwro800_Software (read the legal notice there). Existing files are never replaced.
# Usage: get_elwro800_roms.sh [target directory]        (run it once from the MiSTer Scripts menu)
BASE="https://raw.githubusercontent.com/berecik/Elwro800_Software/78bda0b0ab3c19d3e02e25f09ad4215e75ec0870"
# checksum|path in the repository|path on the card
FILES="3e8220abc86e1e68ca0b951555b4bcd29e61f2129f15a237d789e671566cdd80|roms/boot.rom|boot.rom
7068929a49963c349c67fe74d8fc04b6a74be5f9bad73b76e60b202a96c45b2e|dyski/CP-J 2.23 - system i narzedzia.dsk|Dyski/CP-J 2.23 - system i narzedzia.dsk"
DIR="${1:-/media/fat/games/Elwro800}"
CA=""; [ -f /etc/ssl/certs/cacert.pem ] && CA="--cacert /etc/ssl/certs/cacert.pem"
TMP="$(mktemp -d)" || { echo "BLAD: brak katalogu tymczasowego"; exit 1; }
trap 'rm -rf "$TMP"' EXIT
fail() { echo "BLAD: $1"; exit 1; }
# fetch BASE "checksum|source|target" lines: only missing files, checked before they are put in place
fetch() {
	while IFS='|' read -r SUM SRC DST; do
		[ -n "$SUM" ] || continue
		if [ -e "$DIR/$DST" ]; then echo "$DST: juz jest, bez zmian"; continue; fi
		echo "$DST: pobieram"
		curl $CA -s -S -f -L -m 120 -o "$TMP/f" "$1/${SRC// /%20}" || fail "nie moge pobrac $SRC"
		echo "$SUM  $TMP/f" | sha256sum -c - >/dev/null 2>&1 || fail "zla suma kontrolna: $SRC"
		mkdir -p "$(dirname "$DIR/$DST")" && cp "$TMP/f" "$DIR/$DST.new" && mv "$DIR/$DST.new" "$DIR/$DST" || fail "nie moge zapisac $DIR/$DST"
	done <<< "$2"
}
fetch "$BASE" "$FILES"
echo "Gotowe: $DIR"
