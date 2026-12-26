# Elwro 800 Junior dla MiSTer FPGA

Rdzeń odtwarzający polski komputer szkolny Elwro 800 Junior: tryb Spectrum (BASIC), system CP/J
i sieć JUNET, przez którą widać wybrane katalogi z karty SD.

Stan (2026-12-26): rdzeń działa na MiSTerze: BASIC, klawiatura, stacja dysków, CP/J 2.23 z dysku nauczyciela (`DIR`).
Zapis na dysk sprawdzony (PIP). Klawiatura, pomoc i oba joysticki sprawdzone na MiSTerze,
dźwięk na razie w symulacji. Taśma TAP/TZX działa na MiSTerze. Sieć JUNET działa: katalogi z karty SD są dyskami A: i B: ([docs/JUNET.md](docs/JUNET.md));
potrzebne pliki instaluje skrypt `elwro800_network`. Dalszy plan: [docs/PLAN.md](docs/PLAN.md).

**Start CP/J:** wybierz obraz DSK w menu, potem naciśnij Ctrl, Alt+6 (na ekranie pojawi się `CP/J`) i Enter.
Numer w sieci zostaw na 1 (domyślny).

**Taśma:** w menu `Wczytaj tasme` (TAP lub TZX, do 256 KB), potem w BASIC-u `LOAD ""`. **Dysk w BASIC-u:** `LOAD *"nazwa"`.
`tools/make_disk.py` robi obraz dysku CP/J z katalogu. Licencja: GPL 3.0 lub nowsza.

**Budowanie:** `tools/compile.sh` (około 10 minut). 

**Instalacja i aktualizacje:** skopiuj [downloader_Elwro800_MiSTer.ini](downloader_Elwro800_MiSTer.ini) do głównego katalogu
karty SD i uruchom `downloader` albo `update_all`.

**ROM-y i dyski:** nie ma ich w tym repozytorium. Uruchom raz `get_elwro800_roms` z menu Scripts: skrypt pobiera `boot.rom`
i dysk systemowy CP/J z repozytorium [Elwro800_Software](https://github.com/berecik/Elwro800_Software) (tam jest nota prawna) i je sprawdza.

**Sieć i programy ZX Spectrum:** uruchom `elwro800_network` z menu Scripts, potem wystartuj CP/J z dysku `Siec - start`.
Katalogi z karty SD są wtedy dyskami A: i B:, a polecenie `SPEC nazwa` znajduje i uruchamia taśmy (TAP, TZX) i migawki (SNA, Z80).

**Klawiatura** (menu rdzenia: `Klawiatura`):
- *IBM PC (programisty)*, domyślna: klawisz daje znak, który jest na nim napisany; prawy Alt + litera = polska litera.
- *Oryginalna (maszynistki)*: klawisze według położenia w Elwro; polskie litery także na bloku numerycznym
  (0-8: Ę Ó Ś Ł Ź Ń Ą Ć Ż), prawy Shift = SYMBOL SHIFT.
- W obu układach: lewy Alt = SYMBOL SHIFT (ALT), Ctrl = CTRL, Home = DIR; w BASIC-u F2 = EDIT, F3/F4 = TRUE/INV VIDEO,
  F9 = GRAPHICS.
- **F1** pokazuje i chowa przezroczystą pomoc: klawiaturę BASIC-a albo polecenia CP/J, zależnie od trybu pracy.

**Joysticki:** pierwszy domyślnie Kempston, drugi Sinclair 6-0; w menu także Sinclair 1-5 i kursory.

| Katalog | Zawartość |
|---|---|
| `docs/` | plan, opis sprzętu, opis sieci JUNET |
| `rtl/` | kod rdzenia (SystemVerilog) |
| `sim/` | symulacja w C++ (Verilator) i testy |
| `help/` | tekst pomocy CP/J (F1) i czcionka 4x6 (domena publiczna) |
| `tools/` | `make_help.py` (ekrany pomocy), `dump_proms.py` (PROM-y), `cpj.py` (pliki z dysku CP/J), `img2dsk.py` (IMG na DSK), `make_network.py` (pliki sieci) |
| `junet/` | `junetd`: program udostępniający katalogi z karty SD |
| `releases/` | gotowy rdzeń (`.rbf`) |

