#!/bin/sh
# build_spec.sh: assembles spec.asm (sdasz80 from SDCC, in docker) -> build/SPEC.COM
P="$(cd "$(dirname "$0")/.." && pwd)"; mkdir -p "$P/build"
docker image inspect elwro-sdcc:1 >/dev/null 2>&1 || printf 'FROM debian:12\nRUN apt-get update -qq && apt-get install -y -qq --no-install-recommends sdcc\n' | docker build -q -t elwro-sdcc:1 - || exit 1
docker run --rm -u $(id -u):$(id -g) -v "$P":/w:ro -v "$P/build":/o -w /tmp elwro-sdcc:1 sh -c 'cp /w/junet/spec.asm . && sdasz80 -plosgff spec.asm && sdldz80 -i spec && sdobjcopy -I ihex -O binary spec.ihx /o/SPEC.COM' && ls -la "$P/build/SPEC.COM"
