# Elwro 800 Senior: plan

[English](SENIOR.md) · [Plan projektu](PLAN.pl.md)

Jeden rdzeń, dwa komputery do wyboru w menu:

| | Elwro 800 Junior | Elwro 800 Senior |
|---|---|---|
| Co to jest | oryginalny komputer; dodane są tylko JUNET, FujiNet i terminal | komputer, którego nigdy nie było: maszyna do programowania w CP/M i pełne ZX Spectrum |
| Pamięć | 64 KB | 4 MB, dostępne z BASIC-a, programów Spectrum i CP/M |
| CP/M | CP/J 2.23 i 2.24 | CP/J oraz CP/M 3.1 z pamięcią stronicowaną |
| Tekst w CP/M | 64x24 na ekranie graficznym | 80x25 rysowane sprzętowo oraz terminal przez sieć |
| Spectrum | programy działające z ROM-em Elwro | 48K, 128K i +3 z ich własnymi ROM-ami i czasami |
| Dźwięk | głośnik | głośnik, dwa układy AY w stereo, SAA1099 jak w SAM Coupé |
| Sieć | JUNET, FujiNet dla CP/J, terminal `TERM` | to samo oraz karta FujiNet dla Spectrum |
| Procesor | 3,5 MHz | 3,5, 7, 14 albo 28 MHz |

Zasada: kroki 2-8 nie zmieniają Juniora, a po każdym kroku Junior musi przejść wszystkie testy `sim/run_tests.py`.

## Pamięć

- Gdy bufor taśmy (256 KB) przejdzie do pamięci DDR3 MiSTera, w szybkiej pamięci FPGA zmieści się 128 KB Spectrum 128. Te strony zachowają
  dokładne czasy Spectrum.
- Reszta z 4 MB leży w DDR3 za małą pamięcią podręczną. Gdy danych w niej nie ma, procesor czeka. Moduł SDRAM nie jest potrzebny.
- Strony mają 16 KB, jest ich 256. Port 7FFD (i 1FFD z +3) działa jak w Spectrum. Cztery nowe porty, A8-AB, wybierają stronę dla każdej ćwiartki
  przestrzeni adresowej, dla CP/M i nowych programów.

## CP/M 3.1

- Wersja stronicowana: około 60 KB dla programów, duże dyski, daty plików, bufory dysków w dodatkowej pamięci.
- Stacje: dyskietki, obrazy dysków do 512 MB, RAM-dysk i katalogi JUNET.
- Konsola: ekran 80x25 albo terminal sieciowy, na obu kody VT52.
- Zestaw dla programisty: C, asemblery, Pascal, Forth i inne na gotowym dysku. Do publicznego repozytorium trafią tylko programy, których
  licencja na to pozwala.

## Spectrum

- Czasy obrazu i pamięci, układy dźwiękowe, dyski +3 i obsługę karty pamięci można wziąć z rdzenia ZX Spectrum dla MiSTera (GPL).
- FujiNet dla Spectrum to karta z własnym ROM-em w najniższych 16 KB. Jej program obsługi działa na MiSTerze, obok `junetd`.

## Kroki

| Krok | Co | Sprawdzenie |
|---|---|---|
| 1 | Porty FujiNet dla programów CP/M i terminal CP/J (`TERM`) | programy z `fujinet-lib`; obie wersje CP/J |
| 2 | Bufor taśmy w DDR3 | wszystkie testy taśm, `SPEC` |
| 3 | Przełącznik maszyn; stronicowanie 128 KB, ROM-y i czasy 48K/128K; dwa AY i SAA1099 | programy testujące pamięć i czasy, gry 128K |
| 4 | 4 MB i porty A8-AB | test pamięci z BASIC-a i CP/M |
| 5 | Ekran 80x25 z `TERM` jako konsola CP/M 3.1, szybszy procesor | programy CP/M ustawione na 80 kolumn |
| 6 | CP/M 3.1 z dużymi dyskami i RAM-dyskiem | kompilacja programu w każdym języku |
| 7 | Karta FujiNet dla Spectrum | programy projektu FujiNet |
| 8 | Dyski +3 i karta pamięci | +3DOS, esxDOS |

Krok 1 należy do obu komputerów i zostaje w Juniorze. Jego porty wyłącza opcja menu „FujiNet and terminal".
