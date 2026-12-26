#!/bin/bash
# Runs junetd (folders of the card as disks A: and B: of the Elwro) while the Elwro800 core is loaded.
# Tapes for SPEC.COM: Siec/Tasmy and the collection of the ZX Spectrum core.
DIR=/media/fat/games/Elwro800/Siec
PID=
while :; do
	if [ "$(cat /tmp/CORENAME 2>/dev/null)" = Elwro800 ]; then
		if [ -z "$PID" ] || ! kill -0 "$PID" 2>/dev/null; then
			"$DIR/junetd" /dev/ttyS1 "$DIR/Dysk A" "$DIR/Dysk B" "$DIR/system224.net" "$DIR/system223.net" "$DIR/Tasmy" /media/fat/games/Spectrum >/tmp/junetd.log 2>&1 &
			PID=$!
		fi
	elif [ -n "$PID" ]; then
		kill "$PID" 2>/dev/null
		wait "$PID" 2>/dev/null
		PID=
	fi
	sleep 1
done
