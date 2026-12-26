// test_tapes FOLDER: sample tapes and SPEC queries; FOLDER must not exist yet
#include "tapes.h"
#include <cassert>
#include <cstdlib>
int main(int, char **v) {
	fs::path d = v[1];
	auto z = [&](std::string n, Bytes b) {
		fs::create_directories((d / n).parent_path());
		std::ofstream(d / n, std::ios::binary).write((char *)b.data(), b.size());
	};
	if (fs::exists(d)) {
		puts("podaj nowy katalog");
		return 2;
	}
	Bytes x = { 3, 0, 0, 1, 1 };
	for (int i = 0; i < 40; i++)
		z("g/Gra " + std::to_string(i) + (i < 2 ? " Żółw.tap" : ".TAP"), { 3, 0, 0, (uint8_t)i, (uint8_t)i });
	z("g/s/Manic Miner.tap", x);
	z("h/Manic_Miner.tap", x);
	z("h/Manic Miner 2.tzx", { 'Z', 'X', 'T', 'a', 'p', 'e', '!', 26, 1, 20, 0x10, 0xe8, 3, 2, 0, 5, 5, 0x30, 2, 'a', 'b' });
	z("h/Turbo.tzx", { 'Z', 'X', 'T', 'a', 'p', 'e', '!', 26, 1, 20, 0x11, 0xe8, 3 });
	z("h/Za duza.tap", Bytes(0x40001, 1));
	z("h/zly.tzx", { 'Z', 'X', 'T', 'a', 'p', 'e', '!', 26, 1, 20, 0x10, 0xe8, 3, 200, 0, 5 });
	z("B/moja.tap", x);
	z("B/pusta.tap", {});
	TapeIndex t;
	t.start({ d / "g", d / "h", d / "nie ma" }, { d / "B" });
	t.wait();
	Tape o;
	auto q = [&](const char *s) {
		o = Tape();
		auto r = t.search(s, o);
		printf("[%s] %zu tzx=%d %zu\n%s", s, o.data.size(), o.tzx, r.size(), r.c_str());
		assert(r.size() < 900);
	};
	for (auto s : { "", " GRA", " +", " +", " +", " 17", " 99", " MANIC MINER", " 2", " TURBO", " ZA DUZA", " ZLY", " MOJA",
	                " PUSTA", " NIEMA", " !!!" })
		q(s);
}
