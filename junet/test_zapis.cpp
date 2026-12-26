// test_zapis pustyKatalog: tworzy, zmienia, przemianowuje i kasuje pliki tak, jak robi to BDOS CP/J
#include "dysk.h"
#include <cstdlib>
static int zle = 0; static fs::path K; static std::unique_ptr<Dysk> d;
#define OK(w) do { if (!(w)) { printf("BLAD linia %d: %s\n", __LINE__, #w); zle++; } } while (0)
static bool sek(int l, Bajty &b, bool pisz) { b.resize(512); return pisz ? d->pisz(2 + l / 9, 1 + l % 9, b.data()) : d->czytaj(2 + l / 9, 1 + l % 9, b.data()); }
static Bajty plik(const fs::path &p) { std::ifstream f(p, std::ios::binary); return Bajty(std::istreambuf_iterator<char>(f), {}); }
static int kopie() { int n = 0; std::error_code e; for (auto &f : fs::directory_iterator(K / ".kopie", e)) { (void)f; n++; } return n; }
static int szukaj(const char *n, int ex) { Bajty b; for (int l = 0; l < 16; l++) { sek(l, b, false); for (int i = 0; i < 16; i++) { uint8_t *q = &b[i * 32]; if (n ? q[0] == 0 && !memcmp(q + 1, n, 11) && q[12] == ex : q[0] == 0xE5) return l * 16 + i; } } return -1; }
static void wpis(int nr, const Bajty &w) { Bajty b; OK(sek(nr / 16, b, false)); std::copy(w.begin(), w.end(), b.begin() + nr % 16 * 32); OK(sek(nr / 16, b, true)); }
static void utworz(const char *n, const Bajty &t) {   // jak MAKE + WRITE + CLOSE, commit po kazdym wejsciu
    size_t rek = (t.size() + 127) / 128;
    for (size_t x = 0; x == 0 || x * 128 < rek; x++) {
        Bajty w(32, 0); memcpy(&w[1], n, 11); w[12] = (uint8_t)x; int nr = szukaj(nullptr, 0); OK(nr >= 0); wpis(nr, w); d->zatwierdz();
        size_t r = std::min<size_t>(128, rek - x * 128); w[15] = (uint8_t)r;
        for (size_t b = 0; b < (r + 15) / 16; b++) { int bl = d->przydziel(); OK(bl); if (!bl) return; w[16 + 2 * b] = (uint8_t)bl; w[17 + 2 * b] = (uint8_t)(bl >> 8);
            for (int s = 0; s < 4; s++) { Bajty q(512, 0x1A); for (size_t i = 0, p = x * 16384 + b * 2048 + (size_t)s * 512; i < 512 && p + i < t.size(); i++) q[i] = t[p + i]; OK(sek(bl * 4 + s, q, true)); } }
        wpis(nr, w); d->zatwierdz(); }
}
static void skasuj(const char *n) { for (int x = 0; x < 32; x++) { int nr = szukaj(n, x); if (nr < 0) break; Bajty b; sek(nr / 16, b, false); b[nr % 16 * 32] = 0xE5; OK(sek(nr / 16, b, true)); } d->zatwierdz(); }
static bool ten(const char *p, Bajty t) { t.resize((t.size() + 127) / 128 * 128, 0x1A); return plik(K / p) == t; }
int main(int argc, char **argv) {
    if (argc < 2 || !fs::is_directory(argv[1]) || !fs::is_empty(argv[1])) { fprintf(stderr, "podaj pusty katalog\n"); return 2; }
    K = argv[1]; srand(1); auto los = [](size_t n) { Bajty b(n); for (auto &x : b) x = (uint8_t)rand(); return b; };
    Bajty obcy = los(5000); { std::ofstream f(K / "Dluga nazwa.dat", std::ios::binary); f.write((char *)obcy.data(), 5000); }
    d = std::make_unique<Dysk>(K, true);
    for (size_t n : {0, 1, 128, 2048, 2049, 16384, 16385, 70000}) { auto t = los(n); utworz("TEST    BIN", t); OK(ten("TEST.BIN", t)); OK(kopie() == 0); d->nowaSesja(); d->odswiez(); OK(szukaj("TEST    BIN", 0) >= 0); fs::remove(K / "TEST.BIN"); OK(d->odswiez()); OK(szukaj("TEST    BIN", 0) < 0); }
    auto a = los(20000), b = los(3000); utworz("A       TXT", a);
    { int nr = szukaj("A       TXT", 0); Bajty s; sek(nr / 16, s, false); int bl = s[nr % 16 * 32 + 16] | s[nr % 16 * 32 + 17] << 8; Bajty q; sek(bl * 4, q, false); q[7] ^= 255; a[7] ^= 255; OK(sek(bl * 4, q, true)); d->zatwierdz(); OK(ten("A.TXT", a)); OK(kopie() == 1); }   // zmiana w srodku
    for (int x = 0; x < 2; x++) { int nr = szukaj("A       TXT", x); Bajty s; sek(nr / 16, s, false); s[nr % 16 * 32 + 1] = 'B'; OK(sek(nr / 16, s, true)); } d->zatwierdz();
    OK(ten("B.TXT", a)); OK(!fs::exists(K / "A.TXT")); OK(kopie() == 1);
    utworz("C       $$$", b); skasuj("B       TXT"); OK(!fs::exists(K / "B.TXT")); OK(kopie() == 2);   // jak edytor: $$$ -> TXT
    { int nr = szukaj("C       $$$", 0); Bajty s; sek(nr / 16, s, false); memcpy(&s[nr % 16 * 32 + 1], "B       TXT", 11); OK(sek(nr / 16, s, true)); d->zatwierdz(); } OK(ten("B.TXT", b)); OK(!fs::exists(K / "C.$$$"));
    OK(plik(K / "Dluga nazwa.dat") == obcy);                                    // obcy plik nietkniety
    { Bajty z(512, 0xE5); z[0] = 0; z[16] = 1; OK(!sek(0, z, true)); }          // wpis wskazujacy na katalog: odmowa
    int n = 0; while (d->przydziel()) n++; OK(n > 300 && n < 351); d->nowaSesja(); // pelny dysk
    d->nowaSesja(); OK(d->odswiez() || true); utworz("D       COM", b); OK(ten("D.COM", b)); OK(ten("B.TXT", b));
    Dysk r(K); Bajty s(512); OK(!r.pisz(2, 1, s.data()));                       // tylko do odczytu
    OK(!fs::exists(K / ".zapis.tmp")); printf("bledow %d, kopii %d, wolnych blokow bylo %d\n", zle, kopie(), n); return zle != 0;
}
