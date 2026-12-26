#!/bin/sh
# gen_t80.sh: converts T80 and tzxplayer (VHDL) to Verilog for the simulator
cd "$(dirname "$0")/.." && mkdir -p sim/gen && docker run --rm -u $(id -u):$(id -g) -v $PWD:/w -w /w/sim/gen hdlc/ghdl sh -c 'R=../../rtl/T80; ghdl -a --std=08 -fsynopsys $R/T80_Pack.vhd $R/T80_ALU.vhd $R/T80_MCode.vhd $R/T80_Reg.vhd $R/T80.vhd $R/T80pa.vhd && ghdl synth --latches --std=08 -fsynopsys --out=verilog T80pa' > sim/gen/t80pa.v 2> sim/gen/ghdl.log
docker run --rm -u $(id -u):$(id -g) -v $PWD:/w -w /w/sim/gen hdlc/ghdl sh -c 'ghdl -a --std=08 -fsynopsys ../../rtl/tape/tzxplayer.vhd && ghdl synth --latches --std=08 -fsynopsys --out=verilog -gTZX_MS=3500 tzxplayer' > sim/gen/tzxplayer.v 2>> sim/gen/ghdl.log
sed -i 's/^module tzxplayer$/module tzxplayer #(parameter TZX_MS = 3500)/' sim/gen/tzxplayer.v     # the value set above with -g
