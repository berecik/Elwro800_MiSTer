// Katalog z karty SD widoczny jako dysk CP/J (720 KB: bloki 2 KB, 256 wpisow, 2 sciezki systemowe).
// Zapis (gdy wlaczony): sektory czekaja w pamieci; zatwierdz() sklada z nich pliki po CLOSE, ERA i REN.
// Zadna wersja nie ginie: zmieniany lub kasowany plik trafia najpierw do .kopie/.
#pragma once
#include <algorithm>
#include <cctype>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <ctime>
#include <fcntl.h>
#include <unistd.h>
#include <filesystem>
#include <fstream>
#include <map>
#include <set>
#include <string>
#include <vector>
namespace fs = std::filesystem;
using Bajty = std::vector<uint8_t>;

inline Bajty wczytaj(const fs::path &p, size_t najw = 1 << 20) {
    std::ifstream f(p, std::ios::binary); Bajty b;
    if (f) { b.resize(najw); f.read((char *)b.data(), najw); b.resize(f.gcount()); }
    return b;
}

class Dysk {
    static constexpr int BLOK = 2048, BLOKI = 355, WPISY = 256, KATALOG = 4, SEKTORY = 9, SYS = 2;
    struct Plik { fs::path sciezka; uintmax_t dl = 0; fs::file_time_type czas; std::vector<int> bloki; bool jest = false; };
    fs::path kat; std::map<std::string, Plik> pliki; Bajty katalog; std::vector<const Plik *> wlasciciel; std::vector<int> nrBloku;
    Bajty nazwy;                                     // tresc NAZWY.TXT: skrocone nazwy
    std::string otwarty; std::ifstream strumien;
    std::map<int, Bajty> nowe;                       // zapisane bloki, ktorych nie ma jeszcze w pliku
    std::set<int> wydane; bool zmieniony = false;    // bloki przydzielone, a jeszcze bez wpisu w katalogu

    static std::string zwykla(const std::string &w) {
        std::string a = w.substr(0, 8), b = w.substr(8); a.erase(a.find_last_not_of(' ') + 1); b.erase(b.find_last_not_of(' ') + 1); return b.empty() ? a : a + "." + b;
    }
    bool kopia(const fs::path &p) {                  // przenosi plik do .kopie/
        std::error_code e; if (fs::file_size(p, e) == 0 && !e) return fs::remove(p, e);
        fs::path k = kat / ".kopie"; fs::create_directory(k, e); char t[32]; time_t c = time(nullptr); strftime(t, sizeof t, "%Y%m%d-%H%M%S", localtime(&c));
        for (int i = 0; i < 1000; i++) { fs::path c2 = k / (std::string(t) + (i ? "-" + std::to_string(i) : "") + " " + p.filename().string()); if (fs::exists(c2, e)) continue; fs::rename(p, c2, e); return !e; }
        return false;
    }
    // stara tresc jest poczatkiem nowej (plik tylko urosl): kopia niepotrzebna
    static bool urosl(const fs::path &p, const Bajty &t) {
        std::error_code e; auto n = fs::file_size(p, e); if (e || n > t.size()) return false;
        std::ifstream f(p, std::ios::binary); Bajty s(n); f.read((char *)s.data(), (std::streamsize)n); return (size_t)f.gcount() == n && std::equal(s.begin(), s.end(), t.begin());
    }
    static bool zapisz(const fs::path &p, const Bajty &b) {
        int f = open(p.c_str(), O_WRONLY | O_CREAT | O_TRUNC, 0644); if (f < 0) return false; size_t k = 0;
        while (k < b.size()) { ssize_t n = write(f, b.data() + k, b.size() - k); if (n <= 0) break; k += (size_t)n; }
        bool ok = k == b.size() && fsync(f) == 0; return close(f) == 0 && ok;
    }
    void wlasnosc() { wlasciciel.assign(BLOKI, nullptr); nrBloku.assign(BLOKI, 0); for (auto &[n, p] : pliki) if (p.jest) for (size_t i = 0; i < p.bloki.size(); i++) if (p.bloki[i]) { wlasciciel[p.bloki[i]] = &p; nrBloku[p.bloki[i]] = (int)i; } }
    Bajty blok(int bl) {                             // tresc bloku wedlug stanu przed zatwierdzeniem
        if (nowe.count(bl)) return nowe[bl];
        Bajty b(BLOK); int s = bl * 4; for (int i = 0; i < 4; i++, s++) if (!czytaj(SYS + s / SEKTORY, 1 + s % SEKTORY, &b[i * 512])) return {};
        return b;
    }

    static std::string czysc(const std::string &s, size_t n) {
        std::string o; for (unsigned char c : s) { if (o.size() == n) break; if (isalnum(c) && c < 128) o += (char)toupper(c); else if (strchr("$#@!%&'()-_/+", c) && c && c != '/') o += (char)c; else if (c < 128) o += '_'; }
        return o;
    }
    static std::string pelna(const std::string &n, const std::string &r) { std::string s = n; s.resize(8, ' '); std::string t = r; t.resize(3, ' '); return s + t; }
    // nazwa 8.3; przy skroceniu lub powtorzeniu dostaje numer: DLUGAN-1.TXT
    static std::string nazwa83(const std::string &dl, const std::set<std::string> &zajete, bool &skrot) {
        size_t k = dl.rfind('.'); std::string a = k == std::string::npos || k == 0 ? dl : dl.substr(0, k), b = k == std::string::npos || k == 0 ? "" : dl.substr(k + 1);
        std::string n = czysc(a, 8), r = czysc(b, 3), g = dl; for (auto &c : g) c = (char)toupper((unsigned char)c);
        if (n.empty()) n = "PLIK";
        std::string w = pelna(n, r), po = r.empty() ? n : n + "." + r; skrot = po != g && po + "." != g;
        for (int i = 1; (zajete.count(w) || (skrot && a.size() > 8 && i == 1)) && i < 1000; i++) { std::string nr = "-" + std::to_string(i); w = pelna(n.substr(0, 8 - nr.size()) + nr, r); skrot = true; if (!zajete.count(w)) break; }
        return w;
    }
public:
    std::string opis; bool zapis = false;
    explicit Dysk(fs::path k, bool z = false) : kat(std::move(k)), zapis(z) { odswiez(); }
    const fs::path &katalogPliku() const { return kat; }
    size_t ile() const { return pliki.size(); }

    // Ponowne odczytanie katalogu. Pliki bez zmian zachowuja swoje bloki.
    bool odswiez() {
        if (zmieniony || !nowe.empty()) return false;   // najpierw zatwierdz()
        std::vector<std::pair<std::string, fs::directory_entry>> L; std::error_code e;
        for (auto &d : fs::directory_iterator(kat, fs::directory_options::skip_permission_denied, e)) { std::error_code e2; auto n = d.path().filename().string(); if (d.is_regular_file(e2) && n[0] != '.') L.push_back({n, d}); }
        std::sort(L.begin(), L.end(), [](auto &a, auto &b) { return a.first < b.first; });
        std::map<std::string, Plik> N; std::set<std::string> zaj; std::string opisy; bool zmiana = false;
        // najpierw pliki, ktore juz maja nazwe
        std::map<std::string, std::string> znane; for (auto &[n, p] : pliki) if (!p.sciezka.empty()) { znane[p.sciezka.filename().string()] = n; }
        for (auto &[n, d] : L) if (znane.count(n)) zaj.insert(znane[n]);
        for (auto &[n, d] : L) {
            bool sk = false; std::string w = znane.count(n) ? znane[n] : nazwa83(n, zaj, sk); zaj.insert(w);
            std::error_code e2; Plik p; p.sciezka = d.path(); p.dl = d.file_size(e2); if (e2) continue; p.czas = d.last_write_time(e2);
            auto s = pliki.find(w); if (s != pliki.end() && s->second.dl == p.dl && s->second.czas == p.czas) p.bloki = s->second.bloki; else zmiana = true;
            std::string kr = w.substr(0, 8); kr.erase(kr.find_last_not_of(' ') + 1); std::string r = w.substr(8); r.erase(r.find_last_not_of(' ') + 1); if (!r.empty()) kr += "." + r;
            std::string G = n; for (auto &c : G) c = (char)toupper((unsigned char)c); if (kr != G) opisy += kr + std::string(14 - std::min<size_t>(13, kr.size()), ' ') + n + "\r\n";
            N[w] = p;
        }
        if (!zmiana && N.size() == pliki.size() - (pliki.count("NAZWY   TXT") && pliki["NAZWY   TXT"].sciezka.empty() ? 1 : 0) && !katalog.empty()) return false;
        if (!opisy.empty() && !N.count("NAZWY   TXT")) { nazwy.assign(opisy.begin(), opisy.end()); Plik p; p.dl = nazwy.size(); N["NAZWY   TXT"] = p; }
        // przydzial blokow i wpisow
        wlasciciel.assign(BLOKI, nullptr); nrBloku.assign(BLOKI, 0); std::vector<bool> zajety(BLOKI, false); for (int i = 0; i < KATALOG; i++) zajety[i] = true;
        for (auto &[n, p] : N) for (int b : p.bloki) zajety[b] = true;
        for (int b : wydane) zajety[b] = true;
        katalog.assign(WPISY * 32, 0xE5); int w = 0; opis.clear();
        for (auto &[n, p] : N) {
            size_t trzeba = (p.dl + BLOK - 1) / BLOK, wpisy = std::max<size_t>(1, (p.dl + 16383) / 16384);
            if (p.bloki.size() != trzeba) { p.bloki.clear(); size_t wolne = std::count(zajety.begin(), zajety.end(), false);
                if (trzeba > wolne || w + (int)wpisy > WPISY) { opis += "nie miesci sie: " + n + "\n"; continue; }
                for (int b = KATALOG; b < BLOKI && p.bloki.size() < trzeba; b++) if (!zajety[b]) { zajety[b] = true; p.bloki.push_back(b); } }
            else if (w + (int)wpisy > WPISY) { opis += "nie miesci sie: " + n + "\n"; continue; }
            size_t rek = (p.dl + 127) / 128;
            for (size_t x = 0; x < wpisy; x++, w++) { uint8_t *q = &katalog[w * 32]; memset(q, 0, 32); memcpy(q + 1, n.data(), 11); if (!zapis || p.sciezka.empty()) q[9] |= 0x80;   // R/O
                q[12] = x & 31; q[14] = x >> 5; q[15] = (uint8_t)std::min<size_t>(128, rek - x * 128);
                for (size_t i = 0; i < 8 && x * 8 + i < p.bloki.size(); i++) { int b = p.bloki[x * 8 + i]; q[16 + 2 * i] = b & 255; q[17 + 2 * i] = b >> 8; } }
            p.jest = true;
        }
        pliki.swap(N); wlasnosc();
        otwarty.clear(); return true;
    }
    // sektor 512 bajtow; sciezka liczona od 0 razem z systemowymi, sektor od 1
    bool czytaj(int sc, int se, uint8_t *b) {
        memset(b, 0xE5, 512); if (se < 1 || se > SEKTORY || sc < 0 || sc >= 160) return false; if (sc < SYS) return true;
        size_t adr = (size_t)((sc - SYS) * SEKTORY + se - 1) * 512; int bl = (int)(adr / BLOK); size_t w = adr % BLOK;
        if (adr == 0) odswiez();
        if (adr < katalog.size()) { memcpy(b, &katalog[adr], 512); return true; }
        if (nowe.count(bl)) { memcpy(b, &nowe[bl][w], 512); return true; }
        if (bl >= BLOKI || !wlasciciel[bl]) return true;
        const Plik &p = *wlasciciel[bl]; size_t poz = (size_t)nrBloku[bl] * BLOK + w; memset(b, 0x1A, 512); if (poz >= p.dl) return true;
        size_t n = std::min<size_t>(512, p.dl - poz); if (p.sciezka.empty()) { memcpy(b, &nazwy[poz], n); return true; }
        if (otwarty != p.sciezka.string()) { strumien.close(); strumien.clear(); strumien.open(p.sciezka, std::ios::binary); otwarty = p.sciezka.string(); }
        strumien.clear(); strumien.seekg((std::streamoff)poz); strumien.read((char *)b, (std::streamsize)n);
        if ((size_t)strumien.gcount() != n) { otwarty.clear(); return false; }
        return true;
    }
    // zapis sektora; falsz = blokada zapisu
    bool pisz(int sc, int se, const uint8_t *b) {
        if (!zapis || se < 1 || se > SEKTORY || sc < SYS || sc >= 160) return false;
        size_t adr = (size_t)((sc - SYS) * SEKTORY + se - 1) * 512; int bl = (int)(adr / BLOK);
        if (adr < katalog.size()) {
            for (int e = 0; e < 512; e += 32) { if (b[e] == 0xE5) continue; if (b[e] != 0) return false;      // tylko uzytkownik 0
                for (int i = 16; i < 32; i += 2) { int v = b[e + i] | b[e + i + 1] << 8; if (v && (v < KATALOG || v >= BLOKI)) return false; } }
            if (memcmp(&katalog[adr], b, 512)) { memcpy(&katalog[adr], b, 512); zmieniony = true; } return true;
        }
        if (bl >= BLOKI) return false;
        if (!nowe.count(bl)) { Bajty s = blok(bl); if (s.empty()) return false; nowe[bl] = s; }
        memcpy(&nowe[bl][adr % BLOK], b, 512); return true;
    }
    int przydziel() {                                // numer wolnego bloku albo 0
        if (!zapis) return 0;
        std::set<int> z = wydane; for (int e = 0; e < WPISY * 32; e += 32) if (katalog[e] != 0xE5) for (int i = 16; i < 32; i += 2) z.insert(katalog[e + i] | katalog[e + i + 1] << 8);
        for (int b = KATALOG; b < BLOKI; b++) if (!z.count(b)) { wydane.insert(b); nowe[b] = Bajty(BLOK, 0x1A); return b; }
        return 0;
    }
    void nowaSesja() { zatwierdz(); wydane.clear(); nowe.clear(); }
    // Porownuje katalog CP/M z plikami i wykonuje zmiany na karcie. Zwraca opis zmian.
    std::string zatwierdz() {
        if (!zmieniony && nowe.empty()) return "";
        struct Wpis { std::map<int, std::pair<int, std::vector<int>>> ex; }; std::map<std::string, Wpis> K; std::string o;
        for (int e = 0; e < WPISY * 32; e += 32) if (katalog[e] != 0xE5) { std::string n; for (int i = 1; i < 12; i++) n += (char)(katalog[e + i] & 127); std::vector<int> b; for (int i = 16; i < 32; i += 2) b.push_back(katalog[e + i] | katalog[e + i + 1] << 8); K[n].ex[(katalog[e + 12] & 31) + 32 * (katalog[e + 14] & 63)] = {katalog[e + 15], b}; }
        std::map<std::string, Plik> N; std::map<std::string, Bajty> tresc; std::set<std::string> uzyte;
        for (auto &[n, w] : K) {
            std::vector<int> bl; size_t rek = 0; for (auto &[x, p] : w.ex) { bl.resize((size_t)x * 8, 0); bl.insert(bl.end(), p.second.begin(), p.second.end()); rek = (size_t)x * 128 + std::min(128, p.first); }
            size_t trzeba = (rek + 15) / 16; bl.resize(trzeba, 0);
            auto s = pliki.find(n); bool ten = s != pliki.end() && s->second.jest && s->second.bloki == bl && (s->second.dl + 127) / 128 == rek;
            bool dotkniety = std::any_of(bl.begin(), bl.end(), [&](int b) { return nowe.count(b) > 0; });
            if (ten && !dotkniety) { N[n] = s->second; continue; }
            // zmiana samej nazwy: te same bloki, nic nie zapisano
            if (!dotkniety && !bl.empty()) { bool jest = false; for (auto &[m, p] : pliki) if (p.jest && !p.sciezka.empty() && !K.count(m) && p.bloki == bl && (p.dl + 127) / 128 == rek && !uzyte.count(m)) {
                fs::path c = kat / zwykla(n); std::error_code e; if (fs::exists(c, e) && !kopia(c)) break; fs::rename(p.sciezka, c, e); if (e) break; uzyte.insert(m); Plik q = p; q.sciezka = c; N[n] = q; o += "zmiana nazwy: " + zwykla(m) + " -> " + zwykla(n) + "\n"; jest = true; break; } if (jest) continue; }
            Bajty t; bool blad = false; for (int b : bl) { Bajty x = b ? blok(b) : Bajty(BLOK, 0); if (x.empty()) blad = true; t.insert(t.end(), x.begin(), x.end()); }
            if (blad) { o += "BLAD odczytu bloku: " + zwykla(n) + "\n"; continue; }
            t.resize(rek * 128); tresc[n] = t; Plik q; q.bloki = bl; q.jest = true; if (s != pliki.end()) q.sciezka = s->second.sciezka; N[n] = q;
        }
        bool ok = o.find("BLAD") == std::string::npos;
        for (auto &[n, t] : tresc) { Plik &q = N[n]; fs::path c = q.sciezka.empty() ? kat / zwykla(n) : q.sciezka, tmp = kat / ".zapis.tmp"; std::error_code e;
            if (!zapisz(tmp, t) || (fs::exists(c, e) && !urosl(c, t) && !kopia(c)) || (fs::rename(tmp, c, e), e)) { o += "BLAD zapisu: " + zwykla(n) + "\n"; ok = false; continue; }
            q.sciezka = c; q.dl = t.size(); o += "zapis: " + c.filename().string() + " (" + std::to_string(t.size()) + ")\n"; }
        if (!ok) return o;                           // zmiany zostaja w pamieci, nastepna proba pozniej
        for (auto &[n, p] : pliki) if (p.jest && !p.sciezka.empty() && !N.count(n) && !uzyte.count(n)) { std::error_code e; if (fs::exists(p.sciezka, e) && kopia(p.sciezka)) o += "usuniety (jest w .kopie): " + p.sciezka.filename().string() + "\n"; }
        for (auto &[n, p] : pliki) if (!p.jest && !N.count(n)) N[n] = p;        // pliki, ktore sie nie miescily
        for (auto &[n, p] : N) { std::error_code e; if (!p.sciezka.empty()) { p.dl = fs::file_size(p.sciezka, e); p.czas = fs::last_write_time(p.sciezka, e); } for (int b : p.bloki) { wydane.erase(b); nowe.erase(b); } }
        for (auto i = nowe.begin(); i != nowe.end();) if (!wydane.count(i->first)) i = nowe.erase(i); else ++i;
        pliki.swap(N); wlasnosc(); otwarty.clear(); zmieniony = false; return o;
    }
};
