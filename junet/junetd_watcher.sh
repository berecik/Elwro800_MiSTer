#!/bin/bash
# Runs junetd (folders of the card as disks A: and B: of the Elwro) while the Elwro800 core is loaded.
# It also runs the FujiNet program, if it is installed in Siec/FujiNet: CP/M programs reach it through junetd (port 1985), its web page is on port 8000.
# Tapes for SPEC.COM: Siec/Tasmy and the collection of the ZX Spectrum core.
DIR=/media/fat/games/Elwro800/Siec
PID=
FUJI=
while :; do
	if [ "$(cat /tmp/CORENAME 2>/dev/null)" = Elwro800 ]; then
		if [ -z "$PID" ] || ! kill -0 "$PID" 2>/dev/null; then
			"$DIR/junetd" /dev/ttyS1 "$DIR/Dysk A" "$DIR/Dysk B" "$DIR/system224.net" "$DIR/system223.net" "$DIR/Tasmy" /media/fat/games/Spectrum >/tmp/junetd.log 2>&1 &
			PID=$!
		fi
		if [ -x "$DIR/FujiNet/fujinet" ] && { [ -z "$FUJI" ] || ! kill -0 "$FUJI" 2>/dev/null; }; then
			(cd "$DIR/FujiNet" && exec ./fujinet -c fnconfig.ini -s SD -u http://0.0.0.0:8000 >/tmp/elwro-fujinet.log 2>&1) &    # exec: kill must reach fujinet itself
			FUJI=$!
			sleep 5    # a program that ends at once is not started again and again
		fi
	elif [ -n "$PID" ]; then
		kill "$PID" 2>/dev/null
		wait "$PID" 2>/dev/null
		PID=
		[ -n "$FUJI" ] && kill "$FUJI" 2>/dev/null && wait "$FUJI" 2>/dev/null
		FUJI=
	fi
	sleep 1
done
