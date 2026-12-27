#!/bin/sh
# build_spec.sh: assembles spec.asm and term.asm (sdasz80 from SDCC, in docker) -> build/SPEC.COM, FUJI.COM, TERM.COM
P="$(cd "$(dirname "$0")/.." && pwd)"; mkdir -p "$P/build"
docker image inspect elwro-sdcc:1 >/dev/null 2>&1 || printf 'FROM debian:12\nRUN apt-get update -qq && apt-get install -y -qq --no-install-recommends sdcc\n' | docker build -q -t elwro-sdcc:1 - || exit 1
docker run --rm -u $(id -u):$(id -g) -v "$P":/w:ro -v "$P/build":/o -w /tmp elwro-sdcc:1 sh -c '
# FUJI.COM is longer, so two of its jumps must be JP
sed "s/^FUJI.*=.*0$/FUJI = 1/; s/jr\tc,no_link/jp\tc,no_link/" /w/junet/spec.asm > fuji.asm && cp /w/junet/spec.asm /w/junet/term.asm . || exit 1
for n in spec fuji term; do sdasz80 -plosgff $n.asm && sdldz80 -i $n && sdobjcopy -I ihex -O binary $n.ihx /o/$(echo $n | tr a-z A-Z).COM || exit 1; done' && ls -la "$P/build/SPEC.COM" "$P/build/FUJI.COM" "$P/build/TERM.COM"
