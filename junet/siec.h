// Protokol JUNET po stronie komputera nauczyciela (numer 2). Bajty z mostu w rdzeniu wchodza przez odbierz(), odpowiedzi wychodza przez nadaj.
#pragma once
#include "dysk.h"
#include <cstdarg>
#include <functional>
#include <memory>
class Siec {
    enum Czeka { NIC, NA_06, NA_08, NA_DANE } czeka = NIC;
    Bajty r, dane, ost; bool esc = false, ramka = false, zero = false; size_t trzeba = 0, poz = 0; uint8_t stan = 0; int powt = 0, zd = 0, zs = 0, zk = 0;
    void log(const char *f, ...) { if (!slad) return; va_list a; va_start(a, f); vfprintf(stderr, f, a); va_end(a); fputc('\n', stderr); }
    void zwolnij() { nadaj({0x7D, 3}); czeka = NIC; }
    void wyslij(const Bajty &b) {
        ost = b; Bajty o; uint8_t s = 0; auto d = [&](uint8_t c) { o.push_back(c); if (c == 0x7D) o.push_back(0x5D); };
        d(0); for (uint8_t c : b) { s = (uint8_t)(s + c); d(c); } d((uint8_t)-s); o.push_back(0x7D); o.push_back(2); nadaj(o);
    }
    void porcja() {                                  // nastepne dane albo ramka konca
        if (poz < dane.size()) { size_t n = std::min<size_t>(512, dane.size() - poz); Bajty b = {0x0F, (uint8_t)n, (uint8_t)(n >> 8)}; b.insert(b.end(), dane.begin() + poz, dane.begin() + poz + n); poz += n; wyslij(b); czeka = NA_06; }
        else { wyslij({8, stan, 0}); czeka = NIC; }
    }
    void odpowiedz(Bajty b, uint8_t st = 0) { dane = std::move(b); poz = 0; stan = st; wyslij({0x0D, 0, 0}); czeka = NA_06; }
    void polecenie() {
        if (r[0] != 2) { log("ramka do %02X, nie do nas", r[0]); zwolnij(); return; }
        int f = r[5], dy = r[6], sc = r[9], se = r[10]; char t[80]; size_t k = 0; for (size_t i = 0; i < 23; i++) k += snprintf(t + k, sizeof t - k, "%02X ", r[i]);
        log("polecenie %s", t); powt = 0;
        switch (f) {
        case 0x62: for (auto &d : dyski) if (d) d->nowaSesja(); odpowiedz({0}); break;
        case 0x63: { Bajty b(512); bool ok = dy < 2 && dyski[dy] && dyski[dy]->czytaj(sc, se, b.data()); if (!ok && !(dy < 2 && dyski[dy])) std::fill(b.begin(), b.end(), 0xE5); odpowiedz(std::move(b), ok || !(dy < 2 && dyski[dy]) ? 0 : 1); } break;
        case 0x65: { Bajty b = v23 ? ccp23 : ccp; b.resize(v23 ? 0x1600 : 0x1700, 0); odpowiedz(std::move(b)); } break;
        case 0x64: zd = dy; zs = sc; zk = se; wyslij({0x0D, 0, 0}); czeka = NA_DANE; break;            // zapis: potem ramka danych
        case 0x61: case 0x67: zatwierdz(); [[fallthrough]];
        case 0x60: case 0x66: odpowiedz({0}); break;   // blokada katalogu, zwolnienie, OPEN, CLOSE
        case 0x68:
            // CP/J 2.23: [7] = FF to semafor katalogu ([6]: 0 = zajmij, FF = zwolnij), inaczej [6,7] = ostatni blok, [8] = dysk.
            // CP/J 2.24: [6] = dysk, od [7] nazwa pliku (nigdy FF), a semafor to funkcje 60 i 61.
            if (r[7] == 0xFF) { v23 = true; if (dy == 0xFF) zatwierdz(); odpowiedz({0, 0}); break; }
            if (v23) dy = r[8];
            { int b = dy < 2 && dyski[dy] ? dyski[dy]->przydziel() : 0; odpowiedz({(uint8_t)b, (uint8_t)(b >> 8)}); } break;   // przydzial bloku, 0 = brak
        default: if (f >= 0x40 && f <= 0x4F) { v23 = false; odpowiedz({0}); break; }      // numer uzytkownika CP/M
            log("nieznane polecenie %02X", f); if (nieznane && nieznane(r, dane)) odpowiedz(dane); else zwolnij();
        }
    }
    void komplet() {
        uint8_t s = 0; for (uint8_t c : r) s = (uint8_t)(s + c); r.pop_back();
        if (s) { log("zla suma, pierwszy bajt %02X", r.empty() ? 0 : r[0]); if (++powt < 20 && r[0] != 2) wyslij({5, 0, 0xFF}); else zwolnij(); return; }
        switch (r[0]) {
        case 6: if (czeka == NA_06) porcja(); else zwolnij(); break;
        case 5: if (!ost.empty() && ++powt < 20) { log("powtorka"); auto b = ost; wyslij(b); } else zwolnij(); break;
        case 8: zwolnij(); break;
        case 0x0F: if (czeka == NA_DANE) { bool ok = r.size() == 515 && zd < 2 && dyski[zd] && dyski[zd]->pisz(zs, zk, &r[3]); wyslij({6, (uint8_t)(ok ? 0 : 0x20), 0}); czeka = NA_08; } else zwolnij(); break;   // 20 = blokada zapisu
        default: polecenie();
        }
    }
public:
    void zatwierdz() { for (auto &d : dyski) if (d) { auto o = d->zatwierdz(); if (!o.empty()) fputs(o.c_str(), stderr); } }
    bool wolna() const { return czeka == NIC; }
    std::function<void(const Bajty &)> nadaj; std::function<bool(const Bajty &, Bajty &)> nieznane; std::unique_ptr<Dysk> dyski[2]; Bajty ccp, ccp23; bool v23 = false, slad = false;
    void odbierz(uint8_t c) {
        if (!esc && c == 0x7D) { esc = true; return; }
        if (esc) { esc = false; if (c == 1) { ramka = true; zero = false; r.clear(); trzeba = 0; return; } c = 0x7D; }
        if (!ramka) return;
        if (!zero) { if (c == 0) zero = true; return; }
        r.push_back(c);
        if (r.size() == 1) trzeba = c == 5 || c == 6 || c == 8 || c == 0x0D ? 4 : c == 0x0F ? 0 : 24;
        if (r[0] == 0x0F && r.size() == 3) trzeba = 4 + (r[1] | r[2] << 8);
        if (trzeba && r.size() == trzeba) { ramka = false; komplet(); }
    }
};
