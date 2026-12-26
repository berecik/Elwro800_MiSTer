// test_disk FOLDER: reads every file through the virtual disk (as CP/M does) and compares it with the original
#include "disk.h"
int main(int argc, char **argv) {
	if (argc < 2) return 2;
	Disk d(argv[1]);
	std::map<std::string, std::map<int, std::pair<int, std::vector<int>>>> K;
	uint8_t s[512];
	int errors = 0, ok = 0;
	std::set<int> usedBlocks;
	auto blockData = [&](int b, Bytes &o) {
		for (int i = 0; i < 4; i++) {
			int l = b * 4 + i;
			if (!d.readSector(2 + l / 9, 1 + l % 9, s)) {
				printf("blad odczytu\n");
				errors++;
			}
			o.insert(o.end(), s, s + 512);
		}
	};
	for (int l = 0; l < 16; l++) {
		d.readSector(2 + l / 9, 1 + l % 9, s);
		for (int e = 0; e < 512; e += 32)
			if (s[e] != 0xE5) {
				std::string n;
				for (int i = 1; i < 12; i++) n += (char)(s[e + i] & 127);
				std::vector<int> b;
				for (int i = 16; i < 32; i += 2)
					if (int v = s[e + i] | s[e + i + 1] << 8) {
						b.push_back(v);
						if (v < 4 || v > 354 || !usedBlocks.insert(v).second) {
							printf("zly blok %d\n", v);
							errors++;
						}
					}
				K[n][s[e + 12] + 32 * s[e + 14]] = { s[e + 15], b };
			}
	}
	// the contents of every file must exist among the originals (names may be shortened)
	std::multiset<std::string> O;
	for (auto &f : fs::directory_iterator(argv[1]))
		if (f.is_regular_file() && f.path().filename().string()[0] != '.') {
			auto b = loadFile(f.path());
			b.resize((b.size() + 127) / 128 * 128, 0x1A);
			O.insert(std::string(b.begin(), b.end()));
		}
	for (auto &[n, W] : K) {
		Bytes t;
		int nr = 0;
		for (auto &[x, w] : W) {
			if (x != nr++) {
				printf("dziura w %s\n", n.c_str());
				errors++;
			}
			size_t p = t.size();
			for (int b : w.second) blockData(b, t);
			t.resize(p + w.first * 128);
		}
		auto i = O.find(std::string(t.begin(), t.end()));
		if (i != O.end()) {
			O.erase(i);
			ok++;
		} else if (n == "NAZWY   TXT") {
			ok++;
			printf("%.*s", (int)std::min<size_t>(200, t.size()), t.data());
		} else {
			printf("ROZNICA %s\n", n.c_str());
			errors++;
		}
	}
	printf("\nzgodnych %d, bledow %d, brakujacych %zu\n%s", ok, errors, O.size(), d.report.c_str());
	return errors || O.size() ? 1 : 0;
}
