// Test of the terminal: junet/screen.h sends its commands to rtl/textscreen.sv, and the memory of the core must match what the terminal wants.
// test_textscreen picture.ppm. Build: make obj_text/test_textscreen
#include "../junet/screen.h"
#include "Vtextscreen.h"
#include "Vtextscreen___024root.h"
#include <random>
static Vtextscreen *t;
static void tick() {
	t->clk = 0;
	t->eval();
	t->clk = 1;
	t->eval();
}
static void send(const std::vector<uint8_t> &b) {
	for (uint8_t c : b) {
		t->we = 1;
		t->data = c;
		tick();
		t->we = 0;
		for (int i = 0; i < 2400 / 10; i++) tick(); // the UART is even slower: 2430 clocks per byte
	}
}
static void show(Screen &s) {
	std::vector<uint8_t> b;
	while (!s.render(b, 300)) {}
	send(b);
}
static std::string row(int r) { // glyph numbers of a row as the core shows it
	std::string o;
	int m = t->rootp->textscreen__DOT__row_map[r];
	for (int c = 0; c < 80; c++) o += (char)(t->rootp->textscreen__DOT__mem[m << 7 | c] & 0xFF);
	return o;
}
static int failed = 0;
static void check(const char *name, bool ok) {
	printf("%s %s\n", ok ? "ok  " : "FAIL", name);
	failed += !ok;
}
int main(int argc, char **argv) {
	t = new Vtextscreen;
	t->reset = 1;
	for (int i = 0; i < 5; i++) tick();
	t->reset = 0;
	Screen s;
	show(s);
	check("the screen is switched on", t->enable);
	for (int i = 1; i <= 60; i++) s.feed("wiersz " + std::to_string(i) + "\r\n");
	show(s);
	check("scrolling", row(0).substr(0, 9) == "wiersz 37" && row(23).substr(0, 9) == "wiersz 60" && row(24).substr(0, 5) == "     ");
	s.key(0x12, true);
	s.key(0x17D, true);
	show(s);
	check("history", row(0).substr(0, 9) == "wiersz 13");
	s.key(0x17D, false);
	s.key(0x12, false);
	s.key(0x1C, true);
	show(s);
	check("a key ends the history", row(0).substr(0, 9) == "wiersz 37");
	s.key(0x1C, false);
	s.feed("\033[5;20r\033[20;1H\nX\033[r\033[3;1H\033[M\033[1;3H\033[P");
	show(s);
	check("scroll region, deleted line and character", row(0).substr(0, 8) == "wirsz 37" && row(2).substr(0, 9) == "wiersz 40" && row(3).substr(0, 9) == "wiersz 42" && row(18)[0] == 'X' && row(19).substr(0, 9) == "wiersz 57");
	// random output: two terminals with the same input, one shown often, the other once, must give the same screen
	std::mt19937 g(1);
	Screen a, b;
	t->reset = 1;
	tick();
	t->reset = 0;
	for (int i = 0; i < 1500; i++) {
		static const char *const CODES[] = { "\033[2J", "\033[K", "\033[L", "\033[3M", "\r\n", "\n", "\033M", "\033[7m", "\033[0m", "\033[1;32m", "\033[44m", "\033[4;18r", "\033[r", "ął─", "\033[5P", "\033[2@", "\b", "\t" };
		std::string o;
		unsigned k = g() % 40;
		if (k < 18) o = CODES[k];
		else if (k < 24) o = "\033[" + std::to_string(g() % 26) + ";" + std::to_string(g() % 81) + "H";
		else o = std::string(g() % 30, (char)('a' + g() % 26));
		a.feed(o);
		b.feed(o);
		if (g() % 4 == 0) show(a);
	}
	show(a);
	std::vector<std::string> first;
	std::vector<int> attrs;
	auto grab = [&] {
		std::string o;
		for (int r = 0; r < 25; r++)
			for (int c = 0; c < 80; c++) {
				int v = t->rootp->textscreen__DOT__mem[t->rootp->textscreen__DOT__row_map[r] << 7 | c];
				o += (char)v;
				o += (char)(v >> 8);
			}
		return o;
	};
	auto one = grab();
	show(b);
	check("random output, sent in parts and at once", one == grab());
	// a picture to look at
	Screen p;
	t->reset = 1;
	tick();
	t->reset = 0;
	p.info = "telnet 192.168.1.20 2323";
	p.feed("46k CP/J wersja 2.24 JC\r\n\nA>dir\r\nA: TERM     COM : FUJI     COM : WEBGET   COM : TURBO    COM\r\nA: ZAŻÓŁĆ   TXT : gęślą    jaźń\r\n\nA>_\r\n\n");
	for (int i = 0; i < 16; i++) p.feed("\033[" + std::to_string(i < 8 ? 30 + i : 82 + i) + "m kolor " + std::to_string(i) + "\033[0m" + (i % 8 == 7 ? "\r\n" : " "));
	p.feed("\r\n┌──────────────┬───────┐\r\n│ \033[7m odwrócony \033[0m  │ █▒░   │\r\n├──────────────┼───────┤\r\n│ ABCDEFGHIJKL │ 01234 │\r\n└──────────────┴───────┘\r\nA>");
	show(p);
	FILE *f = fopen(argc > 1 ? argv[1] : "/dev/null", "wb");
	fprintf(f, "P6 640 416 255\n");
	while (!t->vsync) tick();
	while (t->vsync) tick();
	int n = 0, hs = 0, old = 0, lines = 0;
	long clocks = 0;
	while (!t->vsync) {
		if (t->ce_pix && t->de) {
			fputc(t->r, f);
			fputc(t->g, f);
			fputc(t->b, f);
			n++;
		}
		if (t->hsync && !old) lines++;
		old = t->hsync;
		hs += t->hsync;
		tick();
	}
	while (t->vsync) tick();
	fclose(f);
	check("640x416 pixels", n == 640 * 416);
	while (!t->vsync) tick();
	do tick(), clocks++; while (t->vsync);
	do tick(), clocks++; while (!t->vsync);
	check("50 Hz at 56 MHz", clocks == 56000000 / 50);
	printf(failed ? "FAILED\n" : "all passed\n");
	return failed != 0;
}
