# Sieć JUNET: katalogi z karty SD i polecenie SPEC

[In English](JUNET.md) · [Powrót do README](../README.pl.md)

JUNET to szkolna sieć Elwro 800 Junior: komputery uczniowskie używały dysków komputera nauczycielskiego. W tym rdzeniu nauczycielem jest
program `junetd`, a jego dyskami są dwa katalogi na karcie SD.

## Instalacja

1. Uruchom `elwro800_network` z menu Scripts (potrzebny jest internet). Skrypt pobiera i sprawdza `junetd`, systemy CP/J dla stacji
   uczniowskiej, dyski startowe i `SPEC.COM`. Dopisuje też jeden wiersz do `/media/fat/linux/user-startup.sh` (starą wersję
   zostawia jako `user-startup.sh.before-elwro`) i od razu uruchamia sieć.
2. Włóż do stacji 1 dysk `Dyski/Siec - start CP-J 2.23.dsk` albo `2.24`. `JUNET number` zostaw na 1.
3. Uruchom CP/J jak zwykle: Ctrl, lewy Alt+6, Enter.

Ponowne uruchomienie skryptu aktualizuje program. Aby wyłączyć sieć, usuń z `user-startup.sh` wiersz z `junetd_watcher.sh`.

| Wersja | Grafika GSJ | Lokalne stacje |
|---|---|---|
| CP/J 2.23 | działa | brak |
| CP/J 2.24 | działa z naprawionymi plikami (niżej) | `C:` i `D:` |

Wiele programów CP/J (Pascal, BASIC, COLOR, VEDIT, VCALC, BACKUP i inne) ma wpisane na stałe adresy CP/J 2.23 i zawieszało
oryginalny system 2.24. Dlatego dysk startowy 2.24 umieszcza dawną tablicę BIOS-u i bajty kolorów pod starymi adresami, a 13 znaków
czcionki przenosi w inne miejsce. Dzięki temu oryginalne programy działają bez zmian. CP/J 2.24 używał też jednej komórki pamięci do dwóch
celów, przez co GSJ znikał z pamięci, i nigdy nie włączał silnika stacji `D:`. Oba błędy są poprawione.

`GSJ.COM` i `NOGSJ.COM` szukają ponadto modułu systemu na stałej stronie pamięci, więc skrypt instaluje naprawione kopie, które działają
w obu wersjach. Na dysku systemowym są oryginały: tych dwóch z niego nie kopiuj. Zmiany opisują `tools/make_network.py`
i `tools/fix_cpj224.py`.

`PRINTER.COM` działa tylko w 2.23: sieciowa wersja 2.24 nie obsługuje drukarki, a program o tym informuje i kończy pracę.
`BASIC.COM` wymaga wielkich liter w nazwach plików, np. `SAVE "B:TEST"`.

## Katalogi

| Dysk | Katalog w `games/Elwro800` | Dostęp |
|---|---|---|
| `A:` | `Siec/Dysk A` | tylko odczyt |
| `B:` | `Siec/Dysk B` | odczyt i zapis |

Po instalacji na `A:` są `SPEC.COM`, `FUJI.COM`, `TERM.COM`, `WEBGET.COM`, `GSJ.COM` i `NOGSJ.COM`. Aby mieć tam narzędzia CP/J, wypakuj na komputerze dysk systemowy i skopiuj pliki do
`Dysk A` (na przykład przez Sambę lub FTP):

    python3 tools/cpj.py "CP-J 2.23 - system i narzedzia.dsk" katalog

- Mieści się około 700 KB i 256 wpisów na katalog. Podkatalogi i pliki zaczynające się kropką są pomijane.
- Dłuższe nazwy są skracane do 8.3; ich lista jest w pliku `NAZWY.TXT`, widocznym tylko w CP/J.
- Pliki dograne na kartę widać po ponownym odczycie katalogu (`DIR`).
- Plik zmieniony lub skasowany w CP/J jest najpierw kopiowany do `Dysk B/.kopie` z datą w nazwie (oprócz sytuacji,
  gdy tylko dopisano dane na końcu). Nic nie czyści tego katalogu.
- CP/J zapisuje pełne rekordy, więc długość zapisanego pliku jest wielokrotnością 128 bajtów (dopełnienie bajtami 1Ah).

## Programy ZX Spectrum: SPEC

`SPEC` szuka programów na karcie i uruchamia je w BASIC-u:

    A>SPEC MANIC MINER      szuka; jeden znaleziony program startuje od razu
    A>SPEC 3                uruchamia pozycję 3 z ostatniej listy
    A>SPEC +                następna strona listy

![Lista programu SPEC](img/spec.png)

- Wystarczą części nazwy w dowolnej kolejności. Przeszukiwane są `Siec/Tasmy` i `games/Spectrum` (z podkatalogami) oraz dyski
  A: i B:. Duże katalogi są czytane raz, przy starcie rdzenia.
- Taśmy TAP i TZX mogą mieć do 256 KB. TZX ze zwykłymi blokami jest zamieniany na TAP i wczytuje się szybko. Działają też programy
  wczytujące kolejne części z taśmy.
- Migawki SNA i Z80 z ZX Spectrum 48K są oznaczone gwiazdką (`*`) i startują od razu.
- Programy dla ZX Spectrum 128 nie działają. Do CP/J wraca się przez Reset w menu rdzenia.

**Start bez CP/J**, z powłoki MiSTera, w dowolnej chwili pracy rdzenia:

    echo /media/fat/games/Spectrum/gra.tap > /tmp/elwro-start; killall -USR1 junetd

## Serwery FujiNet: FUJI

`FUJI` otwiera z CP/J serwery plików używane przez FujiNet (TNFS). MiSTer musi być podłączony do internetu.

    A>FUJI                  lista serwerów
    A>FUJI 1                otwiera pozycję 1 ostatniej listy: serwer, katalog albo plik
    A>FUJI MANIC            szuka w otwartym katalogu
    A>FUJI G 3              zapisuje plik 3 na B:
    A>FUJI //NAZWA.HOSTA    dowolny inny serwer TNFS

- Taśma ZX Spectrum albo migawka 48K (z gwiazdką `*`) uruchamia się od razu, jak w `SPEC`. Każdy inny plik zapisuje się na `B:`, nigdy na
  miejscu już istniejącego; zobaczysz go po Ctrl+C albo `DIR`. `FUJI G numer` zapisuje także taśmy.
- `FUJI +` pokazuje następną stronę, `FUJI .` cały katalog, `FUJI ..` katalog wyżej, `FUJI ?` pomoc.
- Ograniczenia: 700 KB na zapisywany plik, 256 KB na taśmę, 5000 nazw w katalogu, 12 serwerów na liście.
- Lista serwerów to `Siec/fujinet.txt` na karcie SD: w każdym wierszu adres i opis. Możesz ją zmienić; instalator zostawi Twoją wersję.
- TNFS nie ma tu szyfrowania ani haseł, a pliki pochodzą z cudzych serwerów.

To tylko ta część FujiNet, która dotyczy serwerów plików. Obrazy dysków i programy FujiNet dla innych komputerów na Elwro nie działają.

## Terminal dla CP/J: TERM

![Terminal](img/term.png)

`TERM` przenosi konsolę CP/J z ekranu graficznego do prawdziwego terminala. Rdzeń pokazuje wtedy 80x25 znaków w 16 kolorach i wiersz stanu,
a klawiatura działa jak w zwykłym PC.

    A>TERM                  tekst i klawisze idą przez terminal
    A>TERM 2                tekst jest pisany także na ekranie Elwro
    A>TERM 0                powrót na ekran Elwro

Działa także, gdy CP/J uruchomiono ze zwykłej dyskietki, ale `junetd` musi być zainstalowany.

| Klawisz | Co robi |
|---|---|
| F11 | pokazuje obraz Elwro i z powrotem terminal |
| Shift+Page Up, Shift+Page Down | historia (2000 wierszy) |
| prawy Alt + litera | polska litera |
| strzałki, Ctrl+strzałki, Page Up/Down, Home, End, Insert, Delete | kody WordStara |

- Działają kody ekranu CP/J (część VT52) i kody ANSI/VT100, więc programy można ustawić na terminal ANSI, 80x24 znaki.
- Programy, które same rysują na ekranie (VEDIT, VCALC, GSJ, FILEKIT), nadal używają obrazu Elwro: naciśnij F11.
- Obraz terminala ma 640x416 punktów przy 31 kHz: dla HDMI i monitorów VGA. Dla telewizora 15 kHz wybierz w menu rdzenia
  „Terminal screen: Elwro picture" i użyj terminala na innym komputerze.

**Na innym komputerze**, równocześnie: `tools/elwro-terminal ADRES` (Linux i macOS, Python 3) albo `telnet ADRES 2323`. Adres pokazuje wiersz stanu.
Połączenie nie ma hasła ani szyfrowania. Jest otwarte tylko wtedy, gdy działa `TERM`; używaj go tylko w domowej sieci.

## Programy CP/M dla FujiNet

Rdzeń ma porty karty FujiNet dla S-100 (A0-A3), więc programy CP/M zbudowane z oficjalną biblioteką
[fujinet-lib](https://github.com/FujiNetWIFI/fujinet-lib) (`s100-cpm`) same znajdują FujiNet: strony WWW, połączenia TCP i UDP, JSON i inne.

- `elwro800_network` instaluje program FujiNet w `Siec/FujiNet`; uruchamia się on razem z `junetd`. Jego strona z ustawieniami:
  `http://ADRES:8000`. Nie ma hasła, więc używaj jej tylko w domowej sieci.
- Przykład: `WEBGET http://host/sciezka` pokazuje stronę z internetu. Przed wielką literą adresu napisz `^` (`^README`). Źródło: `junet/examples/webget.c`.
- Porty wyłącza opcja menu rdzenia „FujiNet and terminal".

## Kłopoty

| Objaw | Co zrobić |
|---|---|
| CP/J zatrzymuje się przy starcie | sprawdź, czy `junetd` działa (`ps \| grep junetd`), i czy numer w sieci to 1; opis pracy jest w `/tmp/junetd.log` |
| `junetd juz dziala na ...` | działa już jeden `junetd` i drugi nie jest potrzebny |
| Pliku nie widać | nie mieści się w limicie, jest w podkatalogu albo zaczyna się kropką |

## Jak to działa

    Z80 - 8251A - most JUNET w rdzeniu - UART - junetd (C++, Linux MiSTera) - katalogi na karcie SD

`junetd` gra rolę komputera nauczyciela, a zegar sieci daje rdzeń. ROM i system Juniora pozostają bez zmian.

- `rtl/junet.sv`: układ 8251 na poziomie bajtów i most do UART HPS (`/dev/ttyS1`, 230400 bodów). Lista poleceń mostu jest na początku tego pliku.
- `junet/network.h`: protokół nauczyciela, `junet/disk.h`: katalog jako dysk CP/M, `junet/junetd.cpp`: program.
- `junet/junetd_watcher.sh`: uruchamia `junetd`, gdy wczytany jest rdzeń Elwro800 (start z `/media/fat/linux/user-startup.sh`).
- `junet/tapes.h`: spis i szukanie taśm, `junet/spec.asm`: programy `SPEC.COM` i `FUJI.COM` (`junet/build_spec.sh`).
- `junet/tnfs.h`: klient TNFS, `junet/fuji.h`: polecenia `FUJI`. Praca w internecie idzie w tle, bo mostek czeka na odpowiedź tylko 1,2 s;
  do tego czasu `FUJI.COM` ponawia pytanie.
- `junet/build.sh`: kompilacja dla ARM; `junet/test_disk.cpp`, `junet/test_write.cpp`, `junet/test_fuji.cpp`: testy na zwykłym komputerze.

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
| 71 / 72 | program `FUJI`: polecenie / „czy gotowe?"; ramki jak w 70, flaga 2 = jeszcze nie, zapytaj ponownie przez 72 |
| 68 | przydział wolnego bloku (0 = dysk pełny); w CP/J 2.23 także blokada katalogu, a dysk jest w polu `[8]` |

Odpowiedzi: `0D` przyjęte, `06` dalej, `05` powtórz, `0F` dane, `08` koniec ze stanem.
Pole `[6]` to dysk, `[9]` ścieżka, `[10]` sektor (od 1), `[11,12]` adres.

W CP/J 2.24 dyski A: i B: są sieciowe, C: i D: lokalne.

## Źródła

Oryginalny kod źródłowy CP/J (`LAN.MAC`, `BIOS.MAC`), kod ROM-u BOOT, Opis techniczny Elwro 2.2.5 oraz artykuł z fhkd.pl
o uruchomieniu prawdziwej sieci. Pliki systemowe w Elwro800_Software robi `tools/make_network.py SYSTEM.NET DYSK_STARTOWY.dsk KATALOG`
z plików `SYSTEM.NET` (2.23) i `PCSYSJA7.NET` (2.24), wypakowanych z dysku nauczyciela.
