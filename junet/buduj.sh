#!/bin/sh
# buduj.sh: kompilacja junetd dla MiSTera (ARM, program statyczny) w dockerze -> wydania/junetd
P="$(cd "$(dirname "$0")/.." && pwd)"; mkdir -p "$P/wydania"
docker image inspect elwro-arm:1 >/dev/null 2>&1 || printf 'FROM debian:12\nRUN apt-get update -qq && apt-get install -y -qq --no-install-recommends g++-arm-linux-gnueabihf libc6-dev-armhf-cross\n' | docker build -q -t elwro-arm:1 - || exit 1
docker run --rm -u $(id -u):$(id -g) -v "$P":/w -w /w elwro-arm:1 arm-linux-gnueabihf-g++ -std=c++20 -O2 -static -s -march=armv7-a -mfpu=neon -Wall -Wextra -o wydania/junetd junet/junetd.cpp && ls -la "$P/wydania/junetd"
