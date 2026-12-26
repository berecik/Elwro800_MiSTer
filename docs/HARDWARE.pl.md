# Sprzęt Elwro 800 Junior

[In English](HARDWARE.md) · [Powrót do README](../README.pl.md)

Budowa komputera i to, jak odtwarza ją rdzeń. Źródła: opis techniczny Elwro (tom I), schematy
[codepainters/e800j](https://github.com/codepainters/e800j), zrzuty PROM-ów (wypisuje je `tools/dump_proms.py`) i sterownik MAME.

| Element | Dane | W rdzeniu |
|---|---|---|
| Procesor | Z80 (U880D), 3,5 MHz, zegar główny 14 MHz | T80, bez wstrzymywania przez obraz |
| Pamięć | 64 KB RAM; 24 KB ROM: BAS0, BAS1, BOOT po 8 KB | pamięć układu FPGA, moduł SDRAM niepotrzebny |
| Obraz | jak w ZX Spectrum: 256x192, 16 kolorów, 15 625 Hz | `rtl/video.sv` |
| Dźwięk | brzęczyk (port FE) | mono w obu kanałach |
| Taśma | gniazdo magnetofonu | pliki TAP i TZX, tylko odczyt |
| Dyskietka | i8272 / uPD765, 2 stacje, 720 KB: 80 ścieżek, 2 strony, 9 sektorów po 512 bajtów | obrazy DSK; formatowanie czyści sektory, ale nie zmienia ich układu |
| Sieć | 8251A (JUNET) oraz prosta sieć zgodna ze Spectrum | tylko JUNET, zobacz [JUNET.pl.md](JUNET.pl.md) |
| Reszta | 8255: joystick Kempston i drukarka Centronics | joystick; drukarka jest zawsze gotowa, ale wydruk przepada |

## Pamięć (port F7)

Układ pamięci wybierają trzy sygnały: BOOT, F7Q1 i RELOK (w kodzie rdzenia `reloc`).

| RELOK | F7Q1 | BOOT | 0000-1FFF | 2000-3FFF | Ekran |
|---|---|---|---|---|---|
| 0 | 0 | 0 | BAS0 | BAS1 | 4000 |
| 0 | 0 | 1 | BOOT | RAM | 4000 |
| 0 | 1 | 0 | BAS0 | RAM | 4000 |
| 0 | 1 | 1 | BOOT | BAS1 | 4000 |
| 1 | 0 | 0 | BAS0 | BAS1 | E000 |
| 1 | 0 | 1 | BOOT | RAM | E000 |
| 1 | 1 | 0 | RAM | RAM | E000 (praca w CP/J) |
| 1 | 1 | 1 | BOOT | BAS1 | E000 |

Gdy wszędzie jest RAM, pobranie rozkazu spod 0066 zwraca DF (RST 18), bo CP/J trzyma blok FCB pod 005C-007F. Czwarty sygnał (NR)
zastępuje odczyt klawiatury numerem komputera w sieci.

Dekodery w `rtl/maps.sv` są sprawdzane z oryginalnymi PROM-ami dla każdego adresu i trybu.

## Porty

| Port | Układ |
|---|---|
| FE, FB, 7F | klawiatura (9 rzędów i dodatkowy przez FB), ramka, brzęczyk, magnetofon |
| F7 | układ pamięci |
| 1F, DC-DF | 8255: joystick, drukarka |
| EE, EF | sterownik stacji dysków: stan, dane |
| F1 | silniki stacji (po wyłączeniu kręcą się jeszcze 4,8 s), TC i zerowanie sterownika |
| BE, BF | 8251: dane, sterowanie |

## Różnice wobec ZX Spectrum

- Obraz nigdy nie wstrzymuje procesora, więc programy liczące takty dla efektów na ramce lub w kolorach mogą wyglądać inaczej.
- ROM Spectrum ma nieużywany obszar pełen bajtów FFh (386Eh-3CFFh) i wiele programów trzyma tam tablicę przerwań. Elwro ma w tym miejscu
  własny kod, więc na prawdziwym komputerze takie programy zawodzą. Rdzeń zwraca tam FFh, ale tylko wtedy, gdy procesor czyta wektor
  przerwania. Wyłącza to opcja menu `Spectrum interrupts`.
- Nie ma pamięci 128K ani układu dźwiękowego AY.
- Nie ma trybów graficznych Timexa. 64 kolumny w CP/J rysuje program czcionką 4x8.
- Dodatkowe klawisze dają polskie litery i polecenia, a ROM zna polecenia dyskowe.
