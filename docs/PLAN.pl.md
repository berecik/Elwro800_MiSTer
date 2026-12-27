# Plan projektu

[In English](PLAN.md) · [Powrót do README](../README.pl.md)

Stan na 27 grudnia 2026. „Działa" znaczy: sprawdzone na prawdziwym MiSTerze, chyba że w tabeli napisano inaczej.

| Etap | Cel | Stan |
|---|---|---|
| 0 | Wzorzec: CP/J w emulatorze, szybkość sieci odczytana ze schematu | gotowe (54,7 kbit/s) |
| 1 | Symulacja procesora, pamięci, portów i obrazu | gotowe; ekran startowy zgodny z MAME |
| 2 | Obraz, klawiatura z polskimi literami, joysticki, dźwięk, pomoc pod F1 | działa; dźwięk sprawdzony tylko w symulacji |
| 3 | Taśmy TAP i TZX, zgodność z ZX Spectrum | taśmy się wczytują, sprawdzone 388 dema na prawdziwym MiSTerze; brakuje zapisu |
| 4 | Stacje dysków i CP/J | działa: start, odczyt i zapis (PIP) |
| 5 | JUNET, odczyt: CP/J startuje przez sieć z katalogów na karcie SD | działa (CP/J 2.23 i 2.24) |
| 6 | JUNET, zapis, oraz programy ZX Spectrum (`SPEC`) | działa, także migawki |
| 7 | Dodatki: 7/14 MHz, dźwięk AY, grafika Timexa, 804 Junior PC, drukarka do pliku | niezaczęte; każdy byłby domyślnie wyłączony |
| 8 | Wydanie: skrypty instalacyjne, baza dla downloadera, dokumentacja w dwóch językach | gotowe |
| 9 | Serwery plików FujiNet w CP/J (`FUJI`) | działa: listy, pobieranie, uruchamianie taśm |
| 10 | FujiNet dla programów CP/M, terminal 80x25 (`TERM`) | działa na MiSTerze: strony WWW, obie wersje CP/J, zdalny terminal |

Drugi komputer w tym samym rdzeniu, z 4 MB, CP/M 3.1 i pełną zgodnością ze Spectrum: zobacz [plan Elwro 800 Senior](SENIOR.pl.md).

Pomysły na później: dwa MiSTery albo MiSTer i emulator w jednej sieci JUNET przez LAN.

## Skąd pochodzą części

| Część | Źródło |
|---|---|
| Szkielet | Template_MiSTer |
| Z80 (T80), uPD765, odtwarzacz taśm | ZX-Spectrum_MiSTer (GPL), z przeróbkami |
| Pamięć, porty, obraz, klawiatura, 8251 i most JUNET | napisane dla tego rdzenia na podstawie PROM-ów i schematów |
| `junetd`, `SPEC.COM`, narzędzia i testy | napisane dla tego rdzenia |

## Znane ograniczenia

- Efekty liczące takty procesora mogą wyglądać inaczej niż w ZX Spectrum.
- Nie ma zapisu na taśmę, pióra świetlnego ani sieci typu Spectrum. Drukarka tylko udaje gotową, a wydruk przepada.
- CP/J 2.23 w sieci nie ma lokalnych stacji; 2.24 je ma.
