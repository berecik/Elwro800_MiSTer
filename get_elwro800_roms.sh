#!/bin/bash
# get_elwro800_roms.sh: downloads the Elwro 800 Junior ROMs published by the codepainters/e800j project,
# checks them and builds games/Elwro800/boot.rom. Run it once from the MiSTer Scripts menu.
# Usage: get_elwro800_roms.sh [--force] [target directory]
BASE="https://raw.githubusercontent.com/codepainters/e800j/68c2abdb991119bd6008f8819e0bfc7f2834a718/roms"
FILES="bas0.v3.bin:434aa11e020790b390f5a272c344a9184f66c841c13ad2280741ed1427eee18b
bas1.v3.bin:880e45933ec89638eb5af8565e98367598d8ba3774c4fa340e35c59af59355b7
boot.v3.bin:04eaa16d4e23f023cd7784c4b7c63f26363762966522bc311274098fa146075a"

FORCE=0; [ "$1" = "--force" ] && { FORCE=1; shift; }
DIR="${1:-/media/fat/games/Elwro800}"; OUT="$DIR/boot.rom"
fail() { echo "ERROR: $1"; exit 1; }

if [ -e "$OUT" ] && [ $FORCE = 0 ]; then
	echo "$OUT already exists, nothing changed. Use --force to replace it."
	exit 0
fi
TMP="$(mktemp -d)" || fail "no temporary directory"
trap 'rm -rf "$TMP"' EXIT
CA=""; [ -f /etc/ssl/certs/cacert.pem ] && CA="--cacert /etc/ssl/certs/cacert.pem"

for F in $FILES; do
	NAME="${F%%:*}"
	echo "Downloading $NAME"
	curl $CA -s -S -f -L -m 60 -o "$TMP/$NAME" "$BASE/$NAME" || fail "cannot download $NAME"
	echo "${F##*:}  $TMP/$NAME" | sha256sum -c - >/dev/null 2>&1 || fail "$NAME has a wrong checksum"
	cat "$TMP/$NAME" >> "$TMP/boot.rom"
done
mkdir -p "$DIR" && cp "$TMP/boot.rom" "$OUT.new" && mv "$OUT.new" "$OUT" || fail "cannot write $OUT"
echo "Done: $OUT"
