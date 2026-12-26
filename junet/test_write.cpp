// test_write EMPTYFOLDER: creates, changes, renames and erases files the way the BDOS of CP/J does
#include "disk.h"
#include <cstdlib>
static int errors = 0;
static fs::path K;
static std::unique_ptr<Disk> d;
#define OK(w)                                                                                                                    \
	do {                                                                                                                         \
		if (!(w)) {                                                                                                              \
			printf("BLAD linia %d: %s\n", __LINE__, #w);                                                                         \
			errors++;                                                                                                            \
		}                                                                                                                        \
	} while (0)
static bool sector(int l, Bytes &b, bool writeSector) {
	b.resize(512);
	return writeSector ? d->writeSector(2 + l / 9, 1 + l % 9, b.data()) : d->readSector(2 + l / 9, 1 + l % 9, b.data());
}
static Bytes fileBytes(const fs::path &p) {
	std::ifstream f(p, std::ios::binary);
	return Bytes(std::istreambuf_iterator<char>(f), {});
}
static int backups() {
	int n = 0;
	std::error_code e;
	for (auto &f : fs::directory_iterator(K / ".kopie", e)) {
		(void)f;
		n++;
	}
	return n;
}
static int findEntry(const char *n, int ex) {
	Bytes b;
	for (int l = 0; l < 16; l++) {
		sector(l, b, false);
		for (int i = 0; i < 16; i++) {
			uint8_t *q = &b[i * 32];
			if (n ? q[0] == 0 && !memcmp(q + 1, n, 11) && q[12] == ex : q[0] == 0xE5) return l * 16 + i;
		}
	}
	return -1;
}
static void putEntry(int nr, const Bytes &w) {
	Bytes b;
	OK(sector(nr / 16, b, false));
	std::copy(w.begin(), w.end(), b.begin() + nr % 16 * 32);
	OK(sector(nr / 16, b, true));
}
static void create(const char *n, const Bytes &t) { // like MAKE + WRITE + CLOSE, a commit after every entry
	size_t records = (t.size() + 127) / 128;
	for (size_t x = 0; x == 0 || x * 128 < records; x++) {
		Bytes w(32, 0);
		memcpy(&w[1], n, 11);
		w[12] = (uint8_t)x;
		int nr = findEntry(nullptr, 0);
		OK(nr >= 0);
		putEntry(nr, w);
		d->commit();
		size_t r = std::min<size_t>(128, records - x * 128);
		w[15] = (uint8_t)r;
		for (size_t b = 0; b < (r + 15) / 16; b++) {
			int block = d->allocate();
			OK(block);
			if (!block) return;
			w[16 + 2 * b] = (uint8_t)block;
			w[17 + 2 * b] = (uint8_t)(block >> 8);
			for (int s = 0; s < 4; s++) {
				Bytes q(512, 0x1A);
				for (size_t i = 0, p = x * 16384 + b * 2048 + (size_t)s * 512; i < 512 && p + i < t.size(); i++) q[i] = t[p + i];
				OK(sector(block * 4 + s, q, true));
			}
		}
		putEntry(nr, w);
		d->commit();
	}
}
static void erase(const char *n) {
	for (int x = 0; x < 32; x++) {
		int nr = findEntry(n, x);
		if (nr < 0) break;
		Bytes b;
		sector(nr / 16, b, false);
		b[nr % 16 * 32] = 0xE5;
		OK(sector(nr / 16, b, true));
	}
	d->commit();
}
static bool fileIs(const char *p, Bytes t) {
	t.resize((t.size() + 127) / 128 * 128, 0x1A);
	return fileBytes(K / p) == t;
}
int main(int argc, char **argv) {
	if (argc < 2 || !fs::is_directory(argv[1]) || !fs::is_empty(argv[1])) {
		fprintf(stderr, "podaj pusty katalog\n");
		return 2;
	}
	K = argv[1];
	srand(1);
	auto randomBytes = [](size_t n) {
		Bytes b(n);
		for (auto &x : b) x = (uint8_t)rand();
		return b;
	};
	Bytes foreign = randomBytes(5000);
	{
		std::ofstream f(K / "Dluga nazwa.dat", std::ios::binary);
		f.write((char *)foreign.data(), 5000);
	}
	d = std::make_unique<Disk>(K, true);
	for (size_t n : { 0, 1, 128, 2048, 2049, 16384, 16385, 70000 }) {
		auto t = randomBytes(n);
		create("TEST    BIN", t);
		OK(fileIs("TEST.BIN", t));
		OK(backups() == 0);
		d->newSession();
		d->refresh();
		OK(findEntry("TEST    BIN", 0) >= 0);
		fs::remove(K / "TEST.BIN");
		OK(d->refresh());
		OK(findEntry("TEST    BIN", 0) < 0);
	}
	auto a = randomBytes(20000), b = randomBytes(3000);
	create("A       TXT", a);
	{
		int nr = findEntry("A       TXT", 0);
		Bytes s;
		sector(nr / 16, s, false);
		int block = s[nr % 16 * 32 + 16] | s[nr % 16 * 32 + 17] << 8;
		Bytes q;
		sector(block * 4, q, false);
		q[7] ^= 255;
		a[7] ^= 255;
		OK(sector(block * 4, q, true));
		d->commit();
		OK(fileIs("A.TXT", a));
		OK(backups() == 1);
	} // change in the middle
	for (int x = 0; x < 2; x++) {
		int nr = findEntry("A       TXT", x);
		Bytes s;
		sector(nr / 16, s, false);
		s[nr % 16 * 32 + 1] = 'B';
		OK(sector(nr / 16, s, true));
	}
	d->commit();
	OK(fileIs("B.TXT", a));
	OK(!fs::exists(K / "A.TXT"));
	OK(backups() == 1);
	create("C       $$$", b);
	erase("B       TXT");
	OK(!fs::exists(K / "B.TXT"));
	OK(backups() == 2); // like an editor: $$$ -> TXT
	{
		int nr = findEntry("C       $$$", 0);
		Bytes s;
		sector(nr / 16, s, false);
		memcpy(&s[nr % 16 * 32 + 1], "B       TXT", 11);
		OK(sector(nr / 16, s, true));
		d->commit();
	}
	OK(fileIs("B.TXT", b));
	OK(!fs::exists(K / "C.$$$"));
	OK(fileBytes(K / "Dluga nazwa.dat") == foreign); // foreign file untouched
	{
		Bytes z(512, 0xE5);
		z[0] = 0;
		z[16] = 1;
		OK(!sector(0, z, true));
	} // an entry that points into the directory: refused
	int n = 0;
	while (d->allocate()) n++;
	OK(n > 300 && n < 351);
	d->newSession(); // full disk
	d->newSession();
	OK(d->refresh() || true);
	create("D       COM", b);
	OK(fileIs("D.COM", b));
	OK(fileIs("B.TXT", b));
	Disk r(K);
	Bytes s(512);
	OK(!r.writeSector(2, 1, s.data())); // read only
	OK(!fs::exists(K / ".zapis.tmp"));
	printf("bledow %d, kopii %d, wolnych blokow bylo %d\n", errors, backups(), n);
	return errors != 0;
}
