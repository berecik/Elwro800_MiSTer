#!/bin/sh
# fujinet_arm.sh: builds the FujiNet program (RS232 version, GPL-3) for the MiSTer in docker -> build/fujinet/{fujinet,data}
P="$(cd "$(dirname "$0")/.." && pwd)"; mkdir -p "$P/build/fujinet"
docker build -t elwro-fujinet-arm "$P/tools/fujinet" || exit 1
C=$(docker create elwro-fujinet-arm) || exit 1
docker cp "$C:/b/fujinet" "$P/build/fujinet/" && docker cp "$C:/b/data" "$P/build/fujinet/"; W=$?
docker rm "$C" >/dev/null; exit $W
