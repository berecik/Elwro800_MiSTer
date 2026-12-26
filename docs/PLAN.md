# Plan rdzenia Elwro 800 Junior dla MiSTera

## Co już wiadomo

- Gotowego rdzenia nie znalazłem (GitHub, forum MiSTera; stan na 2026-12-25).
- Są komplet ROM-ów 0.4/1.4 (z MAME) i 0.3/1.3, zrzuty PROM-ów, schematy, opis techniczny, dysk nauczyciela z JUNET
  i oryginalny kod źródłowy CP/J.
- 64 KB RAM i 24 KB ROM mieszczą się w pamięci samego układu FPGA. Moduł SDRAM nie będzie potrzebny.
- MAME uruchamia BASIC, ale CP/J się zatrzymywał: sterownik ma stację 360 obr./min zamiast 300. Po poprawce CP/J 2.23 działa.

## Z czego składamy

| Część | Źródło |
|---|---|
| Szkielet | Template_MiSTer |
| Z80 (T80), uPD765, taśma, klawiatura | ZX-Spectrum_MiSTer (GPL), z przeróbkami |
| Pamięć, porty, obraz | nowe, wprost z PROM-ów i schematu |
| 8251A synchroniczny, most JUNET | nowe |
| `junetd` i testy | nowe, C++ |

Całość na licencji GPL 3.0, bo taśma i `sys/hps_io.sv` są na GPL 3.0 lub nowszej. Schematy codepainters i konkotgit nie mają podanej licencji:
służą tylko do czytania.

## Etapy

Każdy etap kończy się sprawdzeniem. Bez niego nie ma następnego.

| Nr | Etap | Gotowe, gdy |
|---|---|---|
| 0 | Wzorzec: uruchomić CP/J w MAME lub znaleźć przyczynę; ustalić z schematu szybkość zegara sieci | jest obraz działającego CP/J i zapis pracy portów. **Gotowe** (sieć: 54,7 kbit/s) |
| 1 | Symulacja: Z80, pamięć, porty, obraz | ekran startowy z ROM-u taki sam jak w MAME. **Gotowe** |
| 2 | Pierwszy rdzeń na MiSTerze: obraz, klawiatura z polskimi literami, dźwięk, joystick | można pisać i uruchomić program w BASIC-u. **Działa** na MiSTerze; dźwięk sprawdzony tylko w symulacji. Klawiatura IBM PC i oryginalna, pomoc pod F1 |
| 3 | Taśma TAP/TZX i zgodność ze Spectrum | działa 10 wybranych gier; różnice opisane. **Częściowo**: TAP (szybko i zwykle) i TZX wczytują się na MiSTerze (taśma testowa, Jet Set Willy); z dysku startuje 13 z 14 sprawdzonych programów |
| 4 | Stacja dysków (DSK, IMG) i CP/J | system startuje z dysku, Turbo Pascal zapisuje i czyta plik. **Częściowo**: start, odczyt i zapis (PIP) działają; Turbo Pascal sprawdzony przez sieć |
| 5 | JUNET, odczyt: 8251A, most, `junetd` | Junior bez dyskietki wczytuje CP/J z sieci i kopiuje plik z karty SD. **Gotowe** na MiSTerze (CP/J 2.23 i 2.24; start z małego dysku `Siec - start`) |
| 6 | JUNET, zapis i programy Spectrum z TAP | zapisany plik zgadza się co do bajtu; gra startuje z katalogu sieciowego. **Częściowo**: zapis gotowy, programy Spectrum jeszcze nie |
| 7 | Dodatki: 7/14 MHz, AY, grafika Timexa, wariant 804 Junior PC, drukarka do pliku | każdy osobno, domyślnie wyłączony |
| 8 | Wydanie: menu MiSTera, zestaw programisty CP/J (C, asembler, Pascal), opis po polsku | instalacja z jednego katalogu |

## Ryzyka

1. **CP/J nie startuje w MAME.** Rozwiązane (obroty stacji).
2. **Czas obrazu i dźwięku inny niż w Spectrum.** Efekty liczone co do taktu mogą wyglądać inaczej, tak jak na oryginale.
3. **Szybkość sieci.** ROM czeka na odpowiedź w pętli programowej; most musi odpowiadać sam, zanim Linux poda dane.
4. **Zapis z CP/M do katalogu.** System zapisuje bloki i katalog osobno, więc serwer musi czekać na komplet. Stąd kopie.

## Budowanie

- Kompilacja: obraz dockera `theypsilon/quartus-lite-c5:17.0.2` (już na paul). Ten rdzeń kompiluje się około 10 minut. Dlatego większość pracy odbywa się w symulacji.
- Symulacja: `verilator` (jest na paul).

## Do decyzji

1. Nazwa rdzenia i katalogu gier: proponuję `Elwro800`.
2. Repozytorium na GitHubie: prywatne. Zawiera ROM-y i dysk, więc przed upublicznieniem trzeba sprawdzić prawa do nich (`roms/README.md`).
