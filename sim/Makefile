RTL = ../rtl/pamiec2p.sv ../rtl/mapa.sv ../rtl/obraz.sv ../rtl/klawiatura.sv ../rtl/pomoc.sv ../rtl/u765.sv ../rtl/tasma/tape.sv ../rtl/tasma/tasma.sv ../rtl/junet.sv ../rtl/elwro800.sv
obj_dir/test_start: $(RTL) gen/t80pa.v gen/tzxplayer.v test_start.cpp ../junet/siec.h ../junet/dysk.h
	verilator --cc --exe --savable --build -j 8 -O3 --x-assign fast --x-initial fast -Wno-fatal -Wno-lint -Wno-style -CFLAGS "-O3 -march=native -std=c++20" --top-module elwro800 -GUART=61 -Mdir obj_dir -o test_start $(RTL) gen/t80pa.v gen/tzxplayer.v test_start.cpp
clean:
	rm -rf obj_dir
obj_mapa/test_mapa: ../rtl/mapa.sv test_mapa.cpp
	verilator --cc --exe --build -j 4 -Wno-fatal -Wno-lint --top-module mapa_pamieci -Mdir obj_mapa -o test_mapa ../rtl/mapa.sv test_mapa.cpp
obj_slad/test_slad: $(RTL) gen/t80pa.v gen/tzxplayer.v test_start.cpp ../junet/siec.h ../junet/dysk.h
	verilator --cc --exe --build -j 8 -O3 +define+SLAD=1 --x-assign fast --x-initial fast -Wno-fatal -Wno-lint -Wno-style -CFLAGS "-O3 -march=native -std=c++20" --top-module elwro800 -GUART=61 -Mdir obj_slad -o test_slad $(RTL) gen/t80pa.v gen/tzxplayer.v test_start.cpp
