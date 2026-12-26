# Sprzęt Elwro 800 Junior

Źródła: Opis techniczny tom I, schematy `cpu800j1/2.gif` i `fdc-800j.gif`, zrzuty PROM-ów (`tools/dump_proms.py`),
sterownik MAME, równania GAL z projektu codepainters.

| Element | Dane |
|---|---|
| Procesor | Z80 (U880D), 3,5 MHz; zegar główny 14 MHz. W MAME bez wstrzymywania procesora przez obraz |
| Pamięć | 64 KB RAM, 24 KB ROM: BAS0, BAS1, BOOT po 8 KB |
| Obraz | jak ZX Spectrum: 256x192, 16 kolorów; 15625 Hz; synchronizacja z EPROM-u 2716 |
| Dźwięk | brzęczyk (port FE), magnetofon |
| Dyskietka | i8272/uPD765, 2 napędy, 720 KB: 80 ścieżek, 2 strony, 9 sektorów po 512 B |
| Sieć | 8251A (JUNET); dodatkowo prosta sieć zgodna ze Spectrum |
| Reszta | 8255: joystick Kempston i drukarka Centronics |

## Pamięć (port F7)

Tryb wybierają trzy sygnały: BOOT, F7Q1 i RELOK.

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

W trybie samego RAM-u pobranie rozkazu spod 0066 zwraca DF (RST 18), bo pod 005C-007F leży blok FCB systemu.
Czwarty sygnał (NR) przełącza odczyt klawiatury na numer komputera w sieci.

## Porty

| Port | Układ |
|---|---|
| FE, FB, 7F | klawiatura (9 rzędów + dodatkowy przez FB), ramka, brzęczyk, magnetofon |
| F7 | pamięć |
| 1F, DC-DF | 8255: joystick, drukarka |
| EE, EF | stacja dysków: stan, dane |
| F1 | silniki, TC i reset stacji dysków |
| BE, BF | 8251: dane, sterowanie |

**Tryb Timex:** dekoder portów nie zna portu FF, więc oryginał nie miał trybów graficznych Timexa (512x192).
Tryb BASIC to zgodność z ZX Spectrum. 64 kolumny w CP/J rysuje program czcionką 4x8 punktów.
Grafikę Timexa można dodać jako opcję w menu (etap 7).
