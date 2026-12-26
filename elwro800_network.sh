#!/bin/bash
# elwro800_network.sh: installs the JUNET network of the Elwro 800 Junior core: SD card folders as the CP/J disks A: and B:,
# and the SPEC command, which starts ZX Spectrum tapes and snapshots. Run it from the MiSTer Scripts menu; run it again to update.
# The junetd program comes from the core repository, the CP/J system files from berecik/Elwro800_Software (see the legal notice there).
# Usage: elwro800_network.sh [target directory]
SOFT="https://raw.githubusercontent.com/berecik/Elwro800_Software/83f1e7c0b42cc306b36ac963cb9816619e2ed406"
CORE="https://raw.githubusercontent.com/berecik/Elwro800_MiSTer/main/junet"
SFILES="c4892355325a50e1a9385f8407caca1c6fac0e0ce084538bb6993ee40bcd8d72|siec/system223.net|Siec/system223.net
315385f463284c22f173cca6fff6c8d06c25a7a7fe344f2abb6fee5712c3df17|siec/system224.net|Siec/system224.net
d15eafb4a15f541dfd4ff6fa06876068de00d2e1eeb6e435d721a0326ebbbf92|dyski/Siec - start CP-J 2.23.dsk|Dyski/Siec - start CP-J 2.23.dsk
a6db90708a92a806622cc1b32d07c87504aaa36a6e028973c6ea2ae4a2b1353a|dyski/Siec - start CP-J 2.24.dsk|Dyski/Siec - start CP-J 2.24.dsk
7fa04c2bb75a537d457dd39af69087d73ab3278b68c48eb244b6f7bf1ae66897|siec/GSJ.COM|Siec/Dysk A/GSJ.COM
65e42d7e498ef9d410621c9e5893ad5bcaba3b982f4ad09672d6b6416683feba|siec/NOGSJ.COM|Siec/Dysk A/NOGSJ.COM"
# files of older versions, replaced if nobody has changed them (GSJ graphics hung in CP/J 2.24)
OLD="b0411602214c9aad60c091f50fb37eb994a3e20b2ea78b1ee433f1e52fb6ae2f 959721c2da5c3d18177df83a511d2573b410b36a19b047fdf49e49e73a488bd6 3475e836ed963bbbd281200dece178b32acc99a8a3be7ce0d256ff78b6486c48 810abc6a8972b77f1a71550d19477e5c26281a680811aea86e69c8a0a913703c a0983f7248eec2126f3fafc2761cb7d617f66a42ec7b5b6c96b5e807745997b2 aa8fff57cd76c9d24579839fb2beab13f46b636c88c8135484d30db0df4f7b70"
CFILES="724b6357594a4fca1934721ddf74e53afff0a3549c70b802c3b363acea885a60|bin/junetd|Siec/junetd
12e4ed1dc3ac4133faf542df45a8d8d6bcd8912bd65828298cc4846b1bc55582|junetd_watcher.sh|Siec/junetd_watcher.sh
65f6b4c0986be10024a2174e7ee42a209898cbdf38ba0a0834bd13c9d37550ad|bin/SPEC.COM|Siec/Dysk A/SPEC.COM"
DIR="${1:-/media/fat/games/Elwro800}"
CA=""; [ -f /etc/ssl/certs/cacert.pem ] && CA="--cacert /etc/ssl/certs/cacert.pem"
TMP="$(mktemp -d)" || { echo "BLAD: brak katalogu tymczasowego"; exit 1; }
trap 'rm -rf "$TMP"' EXIT
fail() { echo "BLAD: $1"; exit 1; }
# fetch BASE "checksum|source|target" lines: only missing files, checked before they are put in place
fetch() {
	while IFS='|' read -r SUM SRC DST; do
		[ -n "$SUM" ] || continue
		if [ -e "$DIR/$DST" ]; then
			NOW="$(sha256sum "$DIR/$DST" | cut -d' ' -f1)"
			case " $OLD " in
				*" $NOW "*) echo "$DST: stara wersja, wymieniam" ;;
				*) echo "$DST: juz jest, bez zmian"; continue ;;
			esac
		fi
		echo "$DST: pobieram"
		curl $CA -s -S -f -L -m 120 -o "$TMP/f" "$1/${SRC// /%20}" || fail "nie moge pobrac $SRC"
		echo "$SUM  $TMP/f" | sha256sum -c - >/dev/null 2>&1 || fail "zla suma kontrolna: $SRC"
		mkdir -p "$(dirname "$DIR/$DST")" && cp "$TMP/f" "$DIR/$DST.new" && mv "$DIR/$DST.new" "$DIR/$DST" || fail "nie moge zapisac $DIR/$DST"
	done <<< "$2"
}
mkdir -p "$DIR/Siec/Dysk A" "$DIR/Siec/Dysk B" "$DIR/Siec/Tasmy" || fail "nie moge utworzyc $DIR/Siec"
# programs of an older version are replaced, but only after the new ones have been downloaded and checked
N="$DIR/Siec/.new"; mkdir -p "$N"; REAL="$DIR"; DIR="$N"; rm -rf "$N/Siec"
fetch "$CORE" "$CFILES"
DIR="$REAL"; fetch "$SOFT" "$SFILES"
for P in $(ps | grep -E "[E]lwro800/Siec/(straznik|junetd_watcher).sh" | awk '{print $1}'); do kill "$P" 2>/dev/null; done
if [ "$DIR" = /media/fat/games/Elwro800 ]; then killall junetd 2>/dev/null; fi
mv -f "$N/Siec/junetd" "$N/Siec/junetd_watcher.sh" "$DIR/Siec/" && mv -f "$N/Siec/Dysk A/SPEC.COM" "$DIR/Siec/Dysk A/" || fail "nie moge zainstalowac programow"
rm -rf "$N"; chmod +x "$DIR/Siec/junetd" "$DIR/Siec/junetd_watcher.sh"
[ "$DIR" = /media/fat/games/Elwro800 ] || { echo "Pliki sa w $DIR"; exit 0; }
U=/media/fat/linux/user-startup.sh; W="$DIR/Siec/junetd_watcher.sh"
# the watcher had another name in the first version
if grep -q "Elwro800/Siec/straznik.sh" "$U" 2>/dev/null; then cp "$U" "$U.before-elwro" && sed -i "s#Elwro800/Siec/straznik.sh#Elwro800/Siec/junetd_watcher.sh#g" "$U" && rm -f "$DIR/Siec/straznik.sh"; fi
if ! grep -q "Elwro800/Siec/junetd_watcher.sh" "$U" 2>/dev/null; then
	if [ -f "$U" ]; then cp "$U" "$U.before-elwro"; else printf '#!/bin/sh\n' > "$U"; fi
	# placed right after the first line, so that a later "exit" cannot skip it
	sed -i "1a [ \"\$1\" = stop ] || ($W >/dev/null 2>\&1 \&)   # Elwro 800 Junior network" "$U"
	echo "Dopisano do $U (stara wersja: user-startup.sh.before-elwro)"
fi
setsid "$W" >/dev/null 2>&1 < /dev/null &
echo "Gotowe. Wybierz dysk \"Siec - start CP-J 2.23.dsk\" w menu rdzenia i uruchom CP/J."
