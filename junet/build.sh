#!/bin/sh
# build.sh: compiles junetd for the MiSTer (ARM, static program) in docker -> build/junetd
P="$(cd "$(dirname "$0")/.." && pwd)"; mkdir -p "$P/build"
docker image inspect elwro-arm:1 >/dev/null 2>&1 || printf 'FROM debian:12\nRUN apt-get update -qq && apt-get install -y -qq --no-install-recommends g++-arm-linux-gnueabihf libc6-dev-armhf-cross\n' | docker build -q -t elwro-arm:1 - || exit 1
docker run --rm -u $(id -u):$(id -g) -v "$P":/w -w /w elwro-arm:1 arm-linux-gnueabihf-g++ -std=c++20 -O2 -static -s -pthread -march=armv7-a -mfpu=neon -Wall -Wextra -o build/junetd junet/junetd.cpp && ls -la "$P/build/junetd"
