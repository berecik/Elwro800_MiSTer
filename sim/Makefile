RTL = ../rtl/dpram2.sv ../rtl/maps.sv ../rtl/video.sv ../rtl/keyboard.sv ../rtl/help_screen.sv ../rtl/u765.sv ../rtl/tape/tape.sv ../rtl/tape/tape_deck.sv ../rtl/textscreen.sv ../rtl/pipe.sv ../rtl/junet.sv ../rtl/elwro800.sv
obj_dir/test_start: $(RTL) gen/t80pa.v gen/tzxplayer.v test_start.cpp ../junet/network.h ../junet/disk.h ../junet/tapes.h ../junet/fuji.h ../junet/tnfs.h ../junet/pipes.h ../junet/screen.h
	verilator --cc --exe --savable --build -j 8 -O3 --x-assign fast --x-initial fast -Wno-fatal -Wno-lint -Wno-style -CFLAGS "-O3 -march=native -std=c++20" --top-module elwro800 -GUART=61 -Mdir obj_dir -o test_start $(RTL) gen/t80pa.v gen/tzxplayer.v test_start.cpp
clean:
	rm -rf obj_dir
obj_maps/test_maps: ../rtl/maps.sv test_maps.cpp
	verilator --cc --exe --build -j 4 -Wno-fatal -Wno-lint --top-module memory_map -Mdir obj_maps -o test_maps ../rtl/maps.sv test_maps.cpp
obj_trace/test_trace: $(RTL) gen/t80pa.v gen/tzxplayer.v test_start.cpp ../junet/network.h ../junet/disk.h ../junet/tapes.h ../junet/fuji.h ../junet/tnfs.h ../junet/pipes.h ../junet/screen.h
	verilator --cc --exe --savable --build -j 8 -O3 +define+TRACE=1 --x-assign fast --x-initial fast -Wno-fatal -Wno-lint -Wno-style -CFLAGS "-O3 -march=native -std=c++20" --top-module elwro800 -GUART=61 -Mdir obj_trace -o test_trace $(RTL) gen/t80pa.v gen/tzxplayer.v test_start.cpp
obj_text/test_textscreen: ../rtl/textscreen.sv ../rtl/term_font.hex test_textscreen.cpp ../junet/screen.h ../junet/term_font.h
	verilator --cc --exe --build -j 4 -O3 --x-assign fast --x-initial fast -Wno-fatal -Wno-lint -Wno-style --public-flat-rw -CFLAGS "-O2 -std=c++20" --top-module textscreen -Mdir obj_text -o test_textscreen ../rtl/textscreen.sv test_textscreen.cpp
