#!/bin/sh
# build.sh: builds the example CP/M programs for FujiNet -> build/WEBGET.COM. Needs docker (image z88dk/z88dk) and git.
P="$(cd "$(dirname "$0")/../.." && pwd)"; L="${FUJINET_LIB:-$P/build/fujinet-lib}"; mkdir -p "$P/build"
[ -d "$L" ] || git clone -q --depth 1 https://github.com/FujiNetWIFI/fujinet-lib "$L" || exit 1
docker run --rm -u $(id -u):$(id -g) -v "$L":/src -v "$P/junet/examples":/ex:ro -v "$P/build":/o -w /src z88dk/z88dk sh -c '
make s100-cpm > /tmp/lib.log 2>&1; ls r2r/s100-cpm/*.lib > /dev/null || { tail /tmp/lib.log; exit 1; }
cp r2r/s100-cpm/*.lib /tmp/fujinet.lib && cp /ex/webget.c /tmp && zcc +cpm -clib=8080 -D__S100__ -DBUILD_S100_CPM -Iinclude -Ibus/s100 -Ibus/fujiversal -Ibus/portslip /tmp/webget.c -L/tmp -lfujinet -o /tmp/webget -create-app && cp /tmp/[Ww][Ee][Bb][Gg][Ee][Tt].[Cc][Oo][Mm] /o/WEBGET.COM || { ls -la /tmp; exit 1; }'
ls -la "$P/build/WEBGET.COM"
