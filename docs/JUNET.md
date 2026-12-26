# Sieć JUNET

Źródła: `LAN.MAC` i `BIOS.MAC` (oryginalny kod CP/J z dysku 03.dsk), kod ROM BOOT 18xx-1Axx, Opis techniczny 2.2.5,
artykuł fhkd.pl o uruchomieniu prawdziwej sieci.

## Użycie

1. Menu Elwro → `Siec - katalogi z karty SD (CP-J 2.23)` albo `(CP-J 2.24)`, potem start CP/J jak zwykle.
   - 2.23: oryginalny system uczniowski z dysku nauczyciela; działa grafika GSJ, ale nie ma lokalnych stacji.
   - 2.24: ma też stacje dyskietek jako `C:` i `D:`; GSJ się w nim zawiesza (także z dyskietki).
2. `A:` = `games/Elwro800/Siec/Dysk A` (tylko odczyt), `B:` = `games/Elwro800/Siec/Dysk B` (odczyt i zapis).
3. W menu rdzenia numer w sieci musi być równy 1 (domyślny).

- Do 700 KB i 256 wpisów na katalog; podkatalogi i pliki zaczynające się kropką są pomijane.
- Dłuższe nazwy są skracane do 8.3; lista jest w pliku `NAZWY.TXT` widocznym tylko w CP/J.
- Pliki dograne na kartę widać po ponownym odczycie katalogu (`DIR`).
- Plik zmieniony lub skasowany w CP/J trafia najpierw do `Dysk B/.kopie` z datą w nazwie. Katalogu tego nic nie czyści.
- CP/M zapisuje pełne rekordy, więc długość zapisanego pliku jest wielokrotnością 128 bajtów (dopełnienie 1Ah).

## Programy ZX Spectrum: `SPEC`

`SPEC.COM` (na dysku A:) szuka taśm TAP i TZX na karcie i uruchamia je w BASIC-u:

    A>SPEC MANIC MINER      szuka; jedna znaleziona taśma startuje od razu
    A>SPEC 3                uruchamia pozycję 3 z ostatniej listy
    A>SPEC +                następna strona listy

- Wystarczą części nazwy w dowolnej kolejności. Przeszukiwane są `Siec/Tasmy`, `games/Spectrum` (oba z podkatalogami)
  oraz dyski A: i B:. Duże katalogi są czytane raz, przy starcie rdzenia.
- `junetd` wysyła plik do magnetofonu rdzenia (limit 256 KB), a `LOAD ""` wykonuje się samo. Działają więc także programy
  wczytujące kolejne części z taśmy. TZX ze zwykłymi blokami jest zamieniany na TAP i wczytuje się szybko.
- Na liście są też migawki SNA i Z80 z ZX Spectrum 48K, oznaczone gwiazdką (`*`). Startują od razu.
- Programy dla ZX Spectrum 128 nie działają. Do CP/J wraca się przez Reset w menu rdzenia.

**Start bez CP/J** (z powłoki MiSTera, w dowolnej chwili pracy rdzenia; komputer przechodzi wtedy do BASIC-a):

    echo /media/fat/games/Spectrum/gra.tap > /tmp/elwro-start; killall -USR1 junetd

## Instalacja plików sieci

Wszystko robi skrypt `elwro800_network` z menu Scripts. Pliki systemowe pochodzą z repozytorium Elwro800_Software; tak samo
(co do bajtu) robi je `tools/make_network.py SYSTEM.NET DYSK_STARTOWY.dsk KATALOG`, a `SYSTEM.NET` (2.23) i `PCSYSJA7.NET` (2.24)
wypakowuje z dysku nauczyciela `tools/cpj.py DYSK.dsk KATALOG`.

## Budowa

- `rtl/junet.sv`: układ 8251 na poziomie bajtów i most do UART HPS (`/dev/ttyS1`, 230400 bodów). Lista poleceń mostu jest na początku tego pliku.
- `junet/network.h`: protokół nauczyciela, `junet/disk.h`: katalog jako dysk CP/M, `junet/junetd.cpp`: program.
- `junet/junetd_watcher.sh`: uruchamia `junetd`, gdy wczytany jest rdzeń Elwro800 (start z `/media/fat/linux/user-startup.sh`).
- `junet/tapes.h`: spis i szukanie taśm, `junet/spec.asm`: program `SPEC.COM` (`junet/build_spec.sh`).
- `junet/build.sh`: kompilacja dla ARM; `junet/test_disk.cpp`, `junet/test_write.cpp`: testy na zwykłym komputerze.

## Łącze

- Wspólna szyna: DATA, CLK, BUSY (aktywne zerem). Zegar nadaje tylko komputer nauczyciela (zworka Z3).
- Szybkość ze schematu e800j rev C: 14 MHz / 16 = 875 kHz (licznik K), K2 = 109,4 kHz, przerzutnik U70B dzieli przez 2:
  **54,7 kbit/s**. Bajt z parzystością trwa 9 bitów = 165 µs = 576 taktów procesora.
- 8251A synchronicznie: tryb `1C` = 8 bitów, parzystość nieparzysta, dwa znaki synchronizacji `80 88`.
- RTS steruje BUSY, a DSR go czyta. Opadające BUSY wywołuje NMI, gdy DTR jest włączony i nie działa ROM BOOT.
- Suma kontrolna: suma bajtów ramki ma dać zero. Błąd parzystości lub sumy powoduje powtórzenie (BIOS: do 100 razy).
- Numer komputera 0-63 z przełącznika, FF = do wszystkich, od 40h = grupy.

## Ramka (robocza kopia pod 3FB0, 23 bajty)

| Bajt | Znaczenie |
|---|---|
| 0 | adresat |
| 1 | nadawca; w odpowiedzi wynik (0 = dobrze) |
| 2 | rodzaj ramki (0E = polecenie) |
| 5 | funkcja |
| 6-16 | parametry dysku (IOPB, 11 bajtów) |
| 17-18 | długość bufora |

| Funkcja | Działanie |
|---|---|
| 40-4F | numer użytkownika CP/M |
| 60 / 61 | blokada / zwolnienie katalogu (operacje P i V) |
| 62 | numer użytkownika sieci (start systemu) |
| 63 / 64 | odczyt / zapis 512 bajtów dysku sieciowego |
| 65 | wczytanie systemu (CCP+BDOS: 2.24 1700h bajtów pod B600, 2.23 1600h bajtów pod B800) |
| 66 / 67 | OPEN / CLOSE |
| 70 | program `SPEC`: 64 znaki zapytania od `[6]`; odpowiedź to ramka `0F`: flaga startu i tekst zakończony `$` |
| 68 | przydział wolnego bloku (0 = dysk pełny); w CP/J 2.23 także blokada katalogu, a dysk jest w polu `[8]` |

Odpowiedzi: `0D` przyjęte, `06` dalej, `05` powtórz, `0F` dane, `08` koniec ze stanem.
Pole `[6]` to dysk, `[9]` ścieżka, `[10]` sektor (od 1), `[11,12]` adres.

W CP/J 2.24 dyski A: i B: są sieciowe, C: i D: lokalne.

## Założenia i dalszy plan

    Z80 - 8251A - most JUNET w rdzeniu - UART - junetd (C++, Linux MiSTera) - /media/fat/games/Elwro800/Siec/

- `junetd` gra rolę komputera nauczyciela, zegar daje rdzeń. Junior i jego ROM pozostają bez zmian.
- Każdy wybrany katalog jest widoczny jako dysk CP/M: serwer sam tworzy katalog i bloki dysku z plików.
- Najpierw tylko odczyt. Zapis: zmiana trafia do pliku tymczasowego i zastępuje oryginał dopiero, gdy plik jest kompletny.
  Każda zmieniana wersja zostaje w `.kopie/`.
- Nazwy dłuższe niż 8.3 są skracane, a lista skrótów leży w pliku `NAZWY.TXT`.
- **Programy Spectrum:** zrobione inaczej, niż planowano: taśma trafia do magnetofonu rdzenia (patrz `SPEC` wyżej).
- Później: dwa MiSTery lub MiSTer i emulator w jednej sieci przez LAN.

Plik `junet.ini` (jeszcze nie zrobiony):

    [dyski]
    A = Siec/System        ; system CP/J dla stacji uczniowskiej
    B = Siec/Wspolny       ; katalog do zapisu
    zapis = B
