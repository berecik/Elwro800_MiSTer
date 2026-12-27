// test_start: runs the core with the original ROM and saves the picture as PPM.
// Usage: test_start boot.rom result.ppm frames [text]   ('text' = keys: a-z 0-9 space, | = Enter, ^ = Ctrl, @ = left Alt+next, ~ = Shift+next, % = Ctrl+next, ? = F1, {hex} = PS/2 code, _ = 2 s pause; IBM PC layout)
// Variables: OWNVECTORS=1 = IM 2 vectors from the Elwro ROM; DISKA, DISKB = floppy images; NUMBER = JUNET number; TAPE = .tap/.tzx file, FAST=1; DUMPB = file for floppy 2 after the run; JOY1, JOY2, JOYMODE1, JOYMODE2 (joysticks pressed from frame JOYFROM); START = TAP/TZX/SNA/Z80 file started through the network, TAPES = tape folder for SPEC.COM.
#include "Velwro800.h"
#include "Velwro800___024root.h"
#include "verilated.h"
#include "verilated_save.h"
#include "../junet/network.h"
#include "../junet/pipes.h"
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>
static Velwro800 *t;
static unsigned long tick;
static std::vector<unsigned char> floppy[2];
static int sdStep = -1, sdDrive;
static bool sdWrite;
static void sdCard() { // SD card: one byte in 2 clocks
	t->sd_buff_wr = 0;
	if (sdStep < 0) {
		t->sd_ack = 0;
		int q = t->sd_rd | t->sd_wr;
		if (!q) return;
		sdDrive = q & 1 ? 0 : 1;
		sdWrite = t->sd_wr != 0;
		sdStep = 0;
		return;
	}
	t->sd_ack = 1;
	int i = sdStep >> 1;
	size_t p = (size_t)t->sd_lba * 512 + i;
	if (i < 512) {
		t->sd_buff_addr = i;
		if (!sdWrite) {
			t->sd_buff_dout = p < floppy[sdDrive].size() ? floppy[sdDrive][p] : 0;
			t->sd_buff_wr = sdStep & 1;
		} else if ((sdStep & 1) && p < floppy[sdDrive].size())
			floppy[sdDrive][p] = t->sd_buff_din;
		sdStep++;
	} else if (++sdStep > 1100) {
		sdStep = -1;
		t->sd_ack = 0;
	}
}
// UART to junetd: 61 clocks per bit, without the delays of Linux
static Network *net;
static std::vector<unsigned char> toBridge;
static Pipes pipes; // FUJIPORT = TCP port of a FujiNet program, TERMPORT = port of the terminal
static size_t toBridgePos;
static void uart() {
	static int rb = 0, rl, tb = 0, tl;
	static unsigned rr, tr;
	if (!rb) {
		if (!t->net_tx) {
			rb = 1;
			rl = 91;
			rr = 0;
		}
	} else if (--rl == 0) {
		if (rb <= 8) {
			rr |= (unsigned)t->net_tx << (rb - 1);
			rb++;
			rl = 61;
		} else {
			pipes.receive(rr);
			rb = 0;
		}
	}
	if (tb) {
		if (--tl == 0) {
			tr >>= 1;
			tl = 61;
			tb--;
		}
	}
	if (!tb && toBridgePos < toBridge.size()) {
		tr = 0x600 | toBridge[toBridgePos++] << 1;
		tb = 11;
		tl = 61;
	}
	t->net_rx = tb ? tr & 1 : 1;
}
static void step() { // clk = 14 MHz: a pixel every 2 clocks, the CPU every 4
	t->ce_pix = tick & 1;
	t->ce_cpu_p = (tick & 3) == 1;
	t->ce_cpu_n = (tick & 3) == 3;
	sdCard();
	uart();
	t->clk = 0;
	t->eval();
	t->clk = 1;
	t->eval();
	tick++;
	if (tick % 14000 == 0) pipes.step(); // every millisecond
}
static int keyCode(char c) {
	static const char *z = "abcdefghijklmnopqrstuvwxyz0123456789 |";
	static const int k[] = { 0x1c, 0x32, 0x21, 0x23, 0x24, 0x2b, 0x34, 0x33, 0x43, 0x3b, 0x42, 0x4b, 0x3a,
	                         0x31, 0x44, 0x4d, 0x15, 0x2d, 0x1b, 0x2c, 0x3c, 0x2a, 0x1d, 0x22, 0x35, 0x1a,
	                         0x45, 0x16, 0x1e, 0x26, 0x25, 0x2e, 0x36, 0x3d, 0x3e, 0x46, 0x29, 0x5a };
	for (int i = 0; z[i]; i++)
		if (z[i] == c) return k[i];
	static const char *y = "=-[];',./\\`";
	static const int m[] = { 0x55, 0x4e, 0x54, 0x5b, 0x4c, 0x52, 0x41, 0x49, 0x4a, 0x5d, 0x0e };
	for (int i = 0; y[i]; i++)
		if (y[i] == c) return m[i];
	return c == '^' ? 0x14 : c == '?' ? 0x05 : 0x11;
}
static void pressKey(int k, bool w) {
	t->ps2_key = ((t->ps2_key ^ 0x400) & 0x400) | (w ? 0x200 : 0) | k;
}
static int envInt(const char *n) {
	const char *p = getenv(n);
	return p ? atoi(p) : 0;
}
int main(int argc, char **argv) {
	if (argc < 4) return 2;
	t = new Velwro800;
	pipes.send = [](const std::vector<uint8_t> &b) { toBridge.insert(toBridge.end(), b.begin(), b.end()); };
	pipes.junet = [](uint8_t c) {
		if (net) net->receive(c);
	};
	Screen::now = [] { return (int64_t)(tick / 14000); }; // simulated milliseconds
	pipes.fujiPort = envInt("FUJIPORT");
	pipes.termPort = envInt("TERMPORT");
	t->pipe_on = 1;
	t->text_allowed = 1;
	t->reset = 1;
	t->net_number = getenv("NUMBER") ? atoi(getenv("NUMBER")) : 0;
	t->kbd_original = envInt("ORIGINAL");
	t->zx_vectors = !envInt("OWNVECTORS");
	t->joy1 = t->joy2 = 0;
	t->joy_mode1 = envInt("JOYMODE1");
	t->joy_mode2 = envInt("JOYMODE2");
	t->ps2_key = 0;
	t->rom_we = 0;
	FILE *f = fopen(argv[1], "rb");
	if (!f) return 2;
	int c;
	for (int i = 0; (c = fgetc(f)) != EOF; i++) {
		t->rom_addr = i;
		t->rom_data = c;
		t->rom_we = 1;
		step();
	}
	fclose(f);
	t->rom_we = 0;
	for (int i = 0; i < 64; i++) step();
	t->reset = 0;
	// STATE=file: state after the start (frame 185); the first run saves it, the next ones start from it
	const char *stateFile = getenv("STATE");
	bool restored = false;
	if (stateFile)
		if (FILE *g = fopen(stateFile, "rb")) {
			fclose(g);
			VerilatedRestore r;
			r.open(stateFile);
			r >> *t;
			r.close();
			restored = true;
			tick = 0;
			t->net_number = envInt("NUMBER");
			t->joy_mode1 = envInt("JOYMODE1");
			t->joy_mode2 = envInt("JOYMODE2");
			t->kbd_original = envInt("ORIGINAL");
			t->zx_vectors = !envInt("OWNVECTORS");
		}
	if (const char *p = getenv("NET")) { // NET=folder of disk A[,folder of disk B], CCP=file of 1700h bytes
		net = new Network;
		net->trace = true;
		net->send = [](const Bytes &b) { toBridge.insert(toBridge.end(), b.begin(), b.end()); };
		std::string s = p;
		size_t k = s.find(',');
		net->disks[0] = std::make_unique<Disk>(s.substr(0, k));
		if (k != std::string::npos) net->disks[1] = std::make_unique<Disk>(s.substr(k + 1), true);
		if (const char *q = getenv("CCP")) net->ccp = loadFile(q, 0x1700);
		if (const char *q = getenv("CCP23")) net->ccp23 = loadFile(q, 0x1600);
		if (const char *q = getenv("FUJI")) { // FUJI = server list for FUJI.COM; downloads go to disk B:
			net->fuji = std::make_unique<Fuji>();
			net->fuji->setup(net->disks[1] ? net->disks[1]->folder() : fs::path("/tmp"), q);
		}
		if (const char *q = getenv("START")) {
			Tape y;
			fputs(TapeIndex::loadPath(q, y).c_str(), stdout);
			net->run(y, true);
		}
		if (const char *q = getenv("TAPES")) {
			static TapeIndex ta;
			ta.start({ q }, {});
			ta.wait();
			net->findTape = [](const std::string &x, Tape &y) {
				auto o = ta.search(x, y);
				fputs(o.c_str(), stdout);
				return o;
			};
		}
	}
	for (int d = 0; d < 2; d++) {
		char n[8];
		snprintf(n, 8, "DISK%c", 'A' + d);
		const char *p = getenv(n);
		if (!p) continue;
		FILE *g = fopen(p, "rb");
		if (!g) return 2;
		while ((c = fgetc(g)) != EOF) floppy[d].push_back(c);
		fclose(g);
		t->img_size = floppy[d].size();
		t->img_wp = 0;
		t->img_mounted = 1 << d;
		for (int i = 0; i < 8; i++) step();
		t->img_mounted = 0;
		for (int i = 0; i < 8; i++) step();
	}
	t->tape_fast = envInt("FAST");
	t->tape_start = t->tape_prev = t->tape_next = t->tape_load = t->tape_we = 0;
	if (const char *p = getenv("TAPE")) { // .tap or .tzx file
		FILE *g = fopen(p, "rb");
		if (!g) return 2;
		t->tape_tzx = std::string(p).find(".tzx") != std::string::npos;
		t->tape_load = 1;
		t->tape_addr = 0;
		step();
		while ((c = fgetc(g)) != EOF) {
			t->tape_data = c;
			t->tape_we = 1;
			step();
			t->tape_we = 0;
			t->tape_addr = t->tape_addr + 1;
			step();
		}
		t->tape_load = 0;
		step();
		fclose(g);
		if (t->tape_too_big) printf("tasma za duza\n");
	}
	struct Event {
		int frame, k;
		bool w;
	};
	std::vector<Event> plan;
	int frames = atoi(argv[3]);
	if (argc > 4) {
		int n = 190;
		int sym = 0;
		std::string keys = argv[4];
		for (size_t i = 0; i < keys.size(); i++) {
			char ch = keys[i];
			if (ch == '_') { // a pause of 2 seconds
				n += 100;
				continue;
			}
			if (ch == '{') { // {hex}: a key given by its PS/2 code
				int k = strtol(keys.c_str() + i + 1, nullptr, 16);
				i = keys.find('}', i);
				if (i == std::string::npos) return 2;
				plan.push_back({ n, k, true });
				plan.push_back({ n + 6, k, false });
				n += 12;
				if (sym) {
					plan.push_back({ n, sym, false });
					n += 6;
					sym = 0;
				}
				continue;
			}
			if (ch == '@' || ch == '~' || ch == '%') {
				sym = ch == '@' ? 0x11 : ch == '~' ? 0x12 : 0x14;
				plan.push_back({ n, sym, true });
				n += 4;
				continue;
			}
			plan.push_back({ n, keyCode(ch), true });
			plan.push_back({ n + 6, keyCode(ch), false });
			n += 12;
			if (ch == '|') n += 60;
			if (sym) {
				plan.push_back({ n, sym, false });
				n += 6;
				sym = 0;
			}
		}
	}
	std::vector<unsigned char> o;
	size_t p = 0;
	bool vs = false;
	bool playing = false;
	bool oldSpeaker = false;
	unsigned long firstEdge = 0, lastEdge = 0, edges = 0;
	int joyFrom = envInt("JOYFROM");
	for (int frame = restored ? 185 : 0; frame < frames;) {
		if (stateFile && !restored && frame == 185 && !(tick & 3)) {
			VerilatedSave s;
			s.open(stateFile);
			s << *t;
			s.close();
			puts("migawka zapisana");
			return 0;
		}
		step();
		if (t->speaker && !oldSpeaker && frame > 200) {
			if (tick - lastEdge > 140000) {
				if (edges > 20) printf("dzwiek %.2f Hz, %lu okresow\n", edges * 14e6 / (lastEdge - firstEdge), edges);
				firstEdge = tick;
				edges = 0;
			} else
				edges++;
			lastEdge = tick;
		}
		if (t->tape_playing != playing) {
			playing = t->tape_playing;
			printf("klatka %d: tasma %s\n", frame, playing ? "gra" : "stoi");
			fflush(stdout);
		}
		oldSpeaker = t->speaker;
		if (tick & 1) continue;
		// pixels of the complete picture (without blanking) of the last frame
		if (!t->hblank && !t->vblank) {
			o.push_back(t->r);
			o.push_back(t->g);
			o.push_back(t->b);
		}
		if (t->vsync && !vs) {
			frame++;
			if (frame >= joyFrom) {
				t->joy1 = envInt("JOY1");
				t->joy2 = envInt("JOY2");
			}
			if (frame < frames) o.clear();
			while (p < plan.size() && plan[p].frame <= frame) {
				pressKey(plan[p].k, plan[p].w);
				p++;
			}
		}
		vs = t->vsync;
	}
	if (const char *q = getenv("SAVE")) {
		while (tick & 3) step();
		VerilatedSave s;
		s.open(q);
		s << *t;
		s.close();
	}
	if (edges > 20) printf("dzwiek %.2f Hz, %lu okresow\n", edges * 14e6 / (lastEdge - firstEdge), edges);
	int w = 448 - 96, h = o.size() / 3 / w;
	f = fopen(argv[2], "wb");
	fprintf(f, "P6\n%d %d\n255\n", w, h);
	fwrite(o.data(), 1, w * h * 3, f);
	if (const char *q = getenv("TEXTSHOT")) { // picture of the terminal screen
		FILE *d = fopen(q, "wb");
		fprintf(d, "P6 640 416 255\n");
		while (!t->text_vs) step();
		while (t->text_vs) step();
		while (!t->text_vs) {
			if (t->text_ce && t->text_de) {
				fputc(t->text_r, d);
				fputc(t->text_g, d);
				fputc(t->text_b, d);
			}
			step();
		}
		printf("terminal screen: %s\n", t->text_on ? "on" : "off");
		fclose(d);
	}
	if (const char *q = getenv("DUMPMEM")) { // the 64 KB of RAM after the run
		FILE *d = fopen(q, "wb");
		for (int i = 0; i < 65536; i++) fputc(t->rootp->elwro800__DOT__mem_ram__DOT__mem[i], d);
		fclose(d);
	}
	if (getenv("DUMPB")) { // floppy 2 after the run
		FILE *d = fopen(getenv("DUMPB"), "wb");
		fwrite(floppy[1].data(), 1, floppy[1].size(), d);
		fclose(d);
	}
	fclose(f);
	printf("obraz %dx%d, klatek %d\n", w, h, frames);
	return 0;
}
