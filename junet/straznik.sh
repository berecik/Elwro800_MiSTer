#!/bin/bash
# Uruchamia junetd (katalogi z karty jako dyski A: i B: Elwro), gdy wczytany jest rdzen Elwro800.
D=/media/fat/games/Elwro800/Siec; P=
while :; do
	C=$(cat /tmp/CORENAME 2>/dev/null)
	if [ "$C" = Elwro800 ]; then
		if [ -z "$P" ] || ! kill -0 "$P" 2>/dev/null; then "$D/junetd" /dev/ttyS1 "$D/Dysk A" "$D/Dysk B" "$D/system224.net" "$D/system223.net" >/tmp/junetd.log 2>&1 & P=$!; fi
	elif [ -n "$P" ]; then kill "$P" 2>/dev/null; wait "$P" 2>/dev/null; P=; fi
	sleep 1
done
