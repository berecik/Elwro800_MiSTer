// test_start: uruchamia rdzen z oryginalnym ROM-em, zapisuje obraz 256x192 jako PPM.
// Uzycie: test_start boot.rom wynik.ppm klatki [tekst]   ('tekst' = klawisze: a-z 0-9 spacja, | = Enter, ^ = Ctrl, @ = lewy Alt+nastepny, ~ = Shift+nastepny, ? = F1; uklad IBM PC)
// Zmienne: DYSKA, DYSKB, NUMER, JOY1, JOY2, TRYB1, TRYB2 (joystick wcisniety od klatki JOYOD). TASMA = plik .tap/.tzx, SZYBKO=1. Podaje tez okres dzwieku i ruch tasmy.
#include "Velwro800.h"
#include "verilated.h"
#include "verilated_save.h"
#include "../junet/siec.h"
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>
static Velwro800 *t; static unsigned long tik;
static std::vector<unsigned char> dysk[2]; static int sdk = -1, sdd; static bool sdw;
static void karta() {                      // karta SD: jeden bajt na 2 takty
    t->sd_buff_wr = 0;
    if (sdk < 0) { t->sd_ack = 0; int q = t->sd_rd | t->sd_wr; if (!q) return; sdd = q & 1 ? 0 : 1; sdw = t->sd_wr != 0; sdk = 0; return; }
    t->sd_ack = 1; int i = sdk >> 1; size_t p = (size_t)t->sd_lba * 512 + i;
    if (i < 512) { t->sd_buff_addr = i;
        if (!sdw) { t->sd_buff_dout = p < dysk[sdd].size() ? dysk[sdd][p] : 0; t->sd_buff_wr = sdk & 1; }
        else if ((sdk & 1) && p < dysk[sdd].size()) dysk[sdd][p] = t->sd_buff_din;
        sdk++; }
    else if (++sdk > 1100) { sdk = -1; t->sd_ack = 0; }
}
// UART do junetd: 61 taktow na bit, bez opoznien Linuksa
static Siec *siec; static std::vector<unsigned char> doMostu; static size_t dmp;
static void uart() {
    static int rb = 0, rl, tb = 0, tl; static unsigned rr, tr; if (!siec) { t->siec_rx = 1; return; }
    if (!rb) { if (!t->siec_tx) { rb = 1; rl = 91; rr = 0; } }
    else if (--rl == 0) { if (rb <= 8) { rr |= (unsigned)t->siec_tx << (rb - 1); rb++; rl = 61; } else { siec->odbierz(rr); rb = 0; } }
    if (tb) { if (--tl == 0) { tr >>= 1; tl = 61; tb--; } }
    if (!tb && dmp < doMostu.size()) { tr = 0x600 | doMostu[dmp++] << 1; tb = 11; tl = 61; }
    t->siec_rx = tb ? tr & 1 : 1;
}
static void takt() {                       // clk = 14 MHz: piksel co 2, procesor co 4
    t->ce_pix = tik & 1; t->ce_cpu_p = (tik & 3) == 1; t->ce_cpu_n = (tik & 3) == 3;
    karta(); uart(); t->clk = 0; t->eval(); t->clk = 1; t->eval(); tik++;
}
static int kod(char c) {
    static const char *z = "abcdefghijklmnopqrstuvwxyz0123456789 |";
    static const int k[] = {0x1c,0x32,0x21,0x23,0x24,0x2b,0x34,0x33,0x43,0x3b,0x42,0x4b,0x3a,0x31,0x44,0x4d,0x15,0x2d,0x1b,0x2c,0x3c,0x2a,0x1d,0x22,0x35,0x1a,
                            0x45,0x16,0x1e,0x26,0x25,0x2e,0x36,0x3d,0x3e,0x46,0x29,0x5a};
    for (int i = 0; z[i]; i++) if (z[i] == c) return k[i];
    static const char *y = "=-[];',./\\`"; static const int m[] = {0x55,0x4e,0x54,0x5b,0x4c,0x52,0x41,0x49,0x4a,0x5d,0x0e};
    for (int i = 0; y[i]; i++) if (y[i] == c) return m[i];
    return c == '^' ? 0x14 : c == '?' ? 0x05 : 0x11;
}
static void klawisz(int k, bool w) { t->ps2_key = ((t->ps2_key ^ 0x400) & 0x400) | (w ? 0x200 : 0) | k; }
static int liczba(const char *n) { const char *p = getenv(n); return p ? atoi(p) : 0; }
int main(int argc, char **argv) {
    if (argc < 4) return 2;
    t = new Velwro800; t->reset = 1; t->numer = getenv("NUMER") ? atoi(getenv("NUMER")) : 0; t->klaw_oryg = liczba("ORYG"); t->joy1 = t->joy2 = 0; t->tryb1 = liczba("TRYB1"); t->tryb2 = liczba("TRYB2"); t->ps2_key = 0; t->rom_we = 0;
    FILE *f = fopen(argv[1], "rb"); if (!f) return 2;
    int c; for (int i = 0; (c = fgetc(f)) != EOF; i++) { t->rom_adr = i; t->rom_dane = c; t->rom_we = 1; takt(); }
    fclose(f); t->rom_we = 0; for (int i = 0; i < 64; i++) takt();
    t->reset = 0;
    // MIGAWKA=plik: stan po starcie (klatka 185); pierwszy raz zapisuje, potem zaczyna od niego
    const char *mig = getenv("MIGAWKA"); bool zMig = false;
    if (mig) if (FILE *g = fopen(mig, "rb")) { fclose(g); VerilatedRestore r; r.open(mig); r >> *t; r.close(); zMig = true; tik = 0; t->numer = liczba("NUMER"); t->tryb1 = liczba("TRYB1"); t->tryb2 = liczba("TRYB2"); t->klaw_oryg = liczba("ORYG"); }
    if (const char *p = getenv("SIEC")) {     // SIEC=katalog dysku A[,katalog dysku B], CCP=plik 1700h bajtow
        siec = new Siec; siec->slad = true; siec->nadaj = [](const Bajty &b) { doMostu.insert(doMostu.end(), b.begin(), b.end()); };
        std::string s = p; size_t k = s.find(','); siec->dyski[0] = std::make_unique<Dysk>(s.substr(0, k)); if (k != std::string::npos) siec->dyski[1] = std::make_unique<Dysk>(s.substr(k + 1), true);
        if (const char *q = getenv("CCP")) siec->ccp = wczytaj(q); }
    for (int d = 0; d < 2; d++) { char n[8]; snprintf(n, 8, "DYSK%c", 'A' + d); const char *p = getenv(n); if (!p) continue;
        FILE *g = fopen(p, "rb"); if (!g) return 2; while ((c = fgetc(g)) != EOF) dysk[d].push_back(c); fclose(g);
        t->img_size = dysk[d].size(); t->img_wp = 0; t->img_mounted = 1 << d; for (int i = 0; i < 8; i++) takt(); t->img_mounted = 0; for (int i = 0; i < 8; i++) takt(); }
    t->tas_szybko = liczba("SZYBKO"); t->tas_start = t->tas_wstecz = t->tas_dalej = t->tas_lad = t->tas_we = 0;
    if (const char *p = getenv("TASMA")) {   // plik .tap lub .tzx
        FILE *g = fopen(p, "rb"); if (!g) return 2; t->tas_tzx = std::string(p).find(".tzx") != std::string::npos; t->tas_lad = 1; t->tas_adr = 0; takt();
        while ((c = fgetc(g)) != EOF) { t->tas_dane = c; t->tas_we = 1; takt(); t->tas_we = 0; t->tas_adr = t->tas_adr + 1; takt(); }
        t->tas_lad = 0; takt(); fclose(g); if (t->tas_za_duza) printf("tasma za duza\n"); }
    struct Z { int kl, k; bool w; }; std::vector<Z> plan; int ile = atoi(argv[3]);
    if (argc > 4) { int n = 190; int sym = 0;
        for (char ch : std::string(argv[4])) { if (ch == '@' || ch == '~') { sym = ch == '@' ? 0x11 : 0x12; plan.push_back({n, sym, true}); n += 4; continue; }
            plan.push_back({n, kod(ch), true}); plan.push_back({n + 6, kod(ch), false}); n += 12; if (ch == '|') n += 60; if (sym) { plan.push_back({n, sym, false}); n += 6; sym = 0; } } }
    std::vector<unsigned char> o; size_t p = 0; bool vs = false;
    bool gra = false;
    bool gl = false; unsigned long pier = 0, ost = 0, zbocza = 0; int jod = liczba("JOYOD");
    for (int kl = zMig ? 185 : 0; kl < ile; ) {
        if (mig && !zMig && kl == 185 && !(tik & 3)) { VerilatedSave s; s.open(mig); s << *t; s.close(); puts("migawka zapisana"); return 0; }
        takt();
        if (t->glosnik && !gl && kl > 200) { if (tik - ost > 140000) { if (zbocza > 20) printf("dzwiek %.2f Hz, %lu okresow\n", zbocza * 14e6 / (ost - pier), zbocza); pier = tik; zbocza = 0; } else zbocza++; ost = tik; }
        if (t->tas_gra != gra) { gra = t->tas_gra; printf("klatka %d: tasma %s\n", kl, gra ? "gra" : "stoi"); fflush(stdout); }
        gl = t->glosnik; if (tik & 1) continue;
        // punkty kompletnego obrazu (bez wygaszania) z ostatniej klatki
        if (!t->hblank && !t->vblank) { o.push_back(t->r); o.push_back(t->g); o.push_back(t->b); }
        if (t->vsync && !vs) { kl++; if (kl >= jod) { t->joy1 = liczba("JOY1"); t->joy2 = liczba("JOY2"); } if (kl < ile) o.clear(); while (p < plan.size() && plan[p].kl <= kl) { klawisz(plan[p].k, plan[p].w); p++; } }
        vs = t->vsync;
    }
    if (const char *q = getenv("ZAPISZ")) { while (tik & 3) takt(); VerilatedSave s; s.open(q); s << *t; s.close(); }
    if (zbocza > 20) printf("dzwiek %.2f Hz, %lu okresow\n", zbocza * 14e6 / (ost - pier), zbocza);
    int w = 448 - 96, h = o.size() / 3 / w; f = fopen(argv[2], "wb"); fprintf(f, "P6\n%d %d\n255\n", w, h); fwrite(o.data(), 1, w * h * 3, f); fclose(f);
    printf("obraz %dx%d, klatek %d\n", w, h, ile); return 0;
}
