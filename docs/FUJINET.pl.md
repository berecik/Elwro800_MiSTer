# FujiNet w Elwro 800 Junior

[In English](FUJINET.md) · [Powrót do README](../README.pl.md) · [JUNET, SPEC i TERM](JUNET.pl.md)

[FujiNet](https://fujinet.online) to karta sieciowa dla starych komputerów. W tym rdzeniu nie trzeba żadnego dodatkowego sprzętu: program FujiNet działa w Linuksie MiSTera,
a rdzeń ma porty do rozmowy z nim. Prawdziwe Elwro nigdy nie miało takiej karty; porty można wyłączyć w menu rdzenia.

- [Co to daje](#co-to-daje) · [Instalacja](#instalacja) · [FUJI: serwery plików](#fuji-serwery-plików) · [WEBGET: strony WWW](#webget-strony-www)
- [Ustawienia i pliki](#ustawienia-i-pliki) · [Bezpieczeństwo](#bezpieczeństwo) · [Kłopoty](#kłopoty)
- Dla programistów: [Własne programy](#własne-programy) · [Porty](#porty) · [Jak to działa](#jak-to-działa) · [Kompilacja](#kompilacja) · [Co sprawdzono](#co-sprawdzono)

## Co to daje

Są dwie osobne części:

| Część | Do czego służy | Co wykonuje pracę |
|---|---|---|
| `FUJI` | przegląda serwery plików FujiNet (TNFS), pobiera pliki, uruchamia taśmy i migawki ZX Spectrum | `junetd`; program FujiNet nie jest używany |
| Porty FujiNet | internet dla programów CP/M zbudowanych z oficjalną biblioteką `fujinet-lib`; przykładem jest `WEBGET` | program FujiNet |

Obie działają w CP/J 2.23 i 2.24. Nie ma: obrazów dysków FujiNet jako stacji CP/J, drukarki i modemu FujiNet, programów napisanych dla FujiNet na innych komputerach
ani FujiNet w BASIC-u.

## Instalacja

1. Podłącz MiSTera do internetu i uruchom `elwro800_network` z menu Scripts.
2. Włóż `Dyski/Siec - start CP-J 2.23.dsk` albo `2.24` do stacji 1 i uruchom CP/J: Ctrl, lewy Alt+6, Enter.
3. Wpisz `FUJI` albo `WEBGET http://example.com`.

Dla `WEBGET` i `TERM` opcja menu `FujiNet and terminal` musi mieć wartość `Yes` (tak jest domyślnie). Aby zaktualizować programy, uruchom skrypt jeszcze raz;
ustawienia, lista serwerów i pliki zostają.

`WEBGET.COM` i `TERM.COM` działają też ze zwykłej dyskietki CP/J: skopiuj je na nią. Skrypt i tak trzeba wcześniej uruchomić, bo pracę w sieci wykonuje `junetd`.
`FUJI` używaj z dyskami sieciowymi; ze zwykłej dyskietki nie był sprawdzany.

## FUJI: serwery plików

    A>FUJI                  lista serwerów
    A>FUJI 1                otwiera pozycję 1 z ostatniej listy: serwer, katalog albo plik
    A>FUJI MANIC            szuka w otwartym katalogu
    A>FUJI G 3              zapisuje plik 3 na B:, także taśmę

| Polecenie | Działanie |
|---|---|
| `FUJI` | lista serwerów |
| `FUJI numer` | otwiera serwer lub katalog; uruchamia program Spectrum; inny plik zapisuje na `B:` |
| `FUJI G numer` | zapisuje plik na `B:` |
| `FUJI tekst` | szuka nazwy w otwartym katalogu (bez podkatalogów) |
| `FUJI +` | następna strona |
| `FUJI .` | cały otwarty katalog |
| `FUJI ..` | katalog wyżej, a z głównego katalogu: lista serwerów |
| `FUJI //adres` | dowolny inny serwer TNFS |
| `FUJI ?` | pomoc |

`<kat>` oznacza katalog. Gwiazdka (`*`) oznacza taśmę albo migawkę (TAP, TZX, SNA, Z80). Podczas pobierania pojawiają się kropki, jedna na każde 8 KB.

**Przykład:** uruchomienie dema z internetu. Numery mogą się zmienić, więc najpierw przeczytaj listę.

    A>FUJI                  lista serwerów
    A>FUJI 1                tnfs.markround.com
    A>FUJI DEMOS            znajduje katalog
    A>FUJI 1                otwiera go; dalej tak samo wybierz katalog i plik

- Po pobraniu naciśnij Ctrl+C albo wpisz `DIR`, żeby zobaczyć nowy plik. Na karcie SD leży on w `Siec/Dysk B`.
- Istniejący plik nigdy nie jest zastępowany: nowy dostaje numer w nazwie.
- Działają tylko programy dla ZX Spectrum 48K. Do CP/J wraca się przez Reset w menu rdzenia.
- Pliki tekstowe z innych systemów mogą w `TYPE` wyglądać jak schody, bo ich wiersze kończą się samym znakiem LF.
- Ograniczenia: 700 KB na zapisywany plik, 256 KB na taśmę, 5000 nazw w katalogu, 14 nazw na stronie.

**Własne serwery:** zmień plik `Siec/fujinet.txt` na karcie SD, na przykład przez sieć. Jeden serwer w wierszu: adres, odstęp, opis. Adres może kończyć się numerem
portu (`adres:16384`). Wiersze zaczynające się od `#` to komentarze.
Na liście może być do 12 serwerów.

## WEBGET: strony WWW

    A>WEBGET http://example.com
    A>WEBGET http://192.168.1.20:8000/^README.txt

Pokazuje tekst dokładnie tak, jak przyszedł z serwera, więc strona WWW ma widoczne znaczniki HTML. Bez adresu pokazuje tylko wersję FujiNet.

CP/M zamienia polecenia na wielkie litery. `WEBGET` zamienia adres z powrotem na małe; przed literą, która ma zostać wielka, napisz `^`. Adres może mieć około 120 znaków.
Strony najwygodniej czyta się w terminalu 80x25: najpierw wpisz `TERM`.

## Ustawienia i pliki

| Miejsce na karcie SD | Zawartość |
|---|---|
| `games/Elwro800/Siec/fujinet.txt` | serwery dla `FUJI` |
| `games/Elwro800/Siec/Dysk A/` | `FUJI.COM`, `WEBGET.COM`, `TERM.COM`, `SPEC.COM` |
| `games/Elwro800/Siec/Dysk B/` | pliki zapisane przez `FUJI` |
| `games/Elwro800/Siec/FujiNet/` | program FujiNet, jego strona WWW (`data`), licencja i informacja o źródłach |
| `games/Elwro800/Siec/FujiNet/fnconfig.ini` | ustawienia FujiNet |
| `games/Elwro800/Siec/FujiNet/SD/` | katalog, który FujiNet widzi jako swoją kartę SD |

FujiNet ma stronę z ustawieniami: `http://ADRES:8000`, gdzie ADRES to adres MiSTera. Pokazuje go `TERM` w wierszu stanu. Dla Elwro nic nie trzeba tam zmieniać.
FujiNet korzysta z połączenia sieciowego MiSTera, więc nie ustawia się WiFi.

W `fnconfig.ini` część `[BOIP]` musi zostać bez zmian: `enabled=1`, `host=127.0.0.1`, `port=1985`. To połączenie z `junetd`.

`junetd` i FujiNet działają tylko wtedy, gdy załadowany jest rdzeń Elwro800. Dzienniki: `/tmp/junetd.log` i `/tmp/elwro-fujinet.log`.

## Bezpieczeństwo

- Strona z ustawieniami (port 8000) nie ma hasła i można ją otworzyć z każdego komputera w sieci. Używaj jej tylko w domowej sieci i nie udostępniaj tego portu w internecie.
- Połączenie `junetd` z FujiNet (port 1985) jest dostępne tylko wewnątrz MiSTera.
- TNFS i `http` nie mają szyfrowania, a pliki pochodzą z cudzych serwerów. Nie wysyłaj tą drogą haseł.
- Aby nie uruchamiać programu FujiNet, usuń `Siec/FujiNet/fujinet`. `FUJI` nadal działa. Następne uruchomienie skryptu zainstaluje program ponownie.

## Kłopoty

| Objaw | Co zrobić |
|---|---|
| `FUJI?` albo `WEBGET?` | programu nie ma na tym dysku: przejdź na `A:` albo wpisz `A:FUJI` |
| `FujiNet does not answer.` | ustaw `FujiNet and terminal` na `Yes`; odczekaj kilka sekund po załadowaniu rdzenia; zajrzyj do `/tmp/elwro-fujinet.log` |
| `Cannot open the address, error ...` | sprawdź adres i połączenie MiSTera z internetem; przed wielkimi literami pisz `^` |
| `404` albo `File not found` na stronie | serwer nie ma takiego pliku; najczęściej chodzi o wielką literę |
| `Serwer nie odpowiada` | spróbuj później albo wybierz inny |
| `Serwer odmowil` | otwórz katalog jeszcze raz |
| `Plik jest za duzy` | plik przekracza ograniczenie |
| `Plik przyszedl niecaly, sprobuj jeszcze raz` | pobieranie nie było pełne; powtórz je |
| `Najpierw wybierz serwer` | ostatnia lista to lista serwerów; wybierz z niej numer |
| `Poprzednie polecenie jeszcze trwa` | poczekaj, poprzednie polecenie się nie skończyło |
| Giną litery wpisane w czasie polecenia | poczekaj na `A>` |

## Własne programy

Pisz w C z [z88dk](https://github.com/z88dk/z88dk) i oficjalną biblioteką [fujinet-lib](https://github.com/FujiNetWIFI/fujinet-lib), odmiana `s100-cpm`. Biblioteka sama znajduje porty.

    #include <stdint.h>
    #include <stdio.h>
    #include "fujinet-fuji.h"
    #include "fujinet-network.h"

    static uint8_t buf[257];

    int main(void)
    {
        int n;
        char *url = "N:http://example.com/";
        if (network_init() != FN_ERR_OK) return 1;
        if (network_open(url, OPEN_MODE_HTTP_GET, OPEN_TRANS_CRLF) != FN_ERR_OK) return 1;
        while ((n = network_read(url, buf, 256)) > 0) {
            buf[n] = 0;
            printf("%s", buf);
        }
        network_close(url);
        return 0;
    }

- Każdy adres zaczyna się od `N:`; to urządzenie sieciowe FujiNet.
- `junet/examples/webget.c` to kompletny program, a `junet/examples/build.sh` kompiluje go w dockerze. Skopiuj oba, żeby zacząć własny.
- Przydatne opcje `zcc`: `+cpm -clib=8080 -D__S100__ -create-app`. Nazwa pliku biblioteki nie może mieć dwóch kropek: skopiuj ją jako `fujinet.lib`.
- Włóż plik `COM` do `Siec/Dysk A`, wpisz `DIR`, a potem jego nazwę.

## Porty

Rdzeń obsługuje te adresy tylko przy włączonej opcji menu.

| Port | Odczyt | Zapis |
|---|---|---|
| A0h | następny bajt z FujiNet (FFh, gdy nic nie ma) | bajt do FujiNet |
| A1h | stan: bit 7 = jest bajt, bity 6-1 = 010110, bit 0 = nadajnik pełny | bit 3 = 1: odrzuca czekające bajty |
| A2h | milisekundy, modulo 256 | - |
| A4h | następny klawisz terminala | znak dla terminala |
| A5h | stan: bit 7 = jest klawisz, bity 6-1 = 101001, bit 0 = nadajnik pełny | bit 0: włącza i wyłącza terminal |

- Program może rozpoznać porty po stałych bitach: `(A1h AND 7Eh) = 2Ch` dla FujiNet i `(A5h AND 7Eh) = 52h` dla terminala.
- A0h-A2h to porty karty FujiNet dla magistrali S-100. A4h i A5h ma tylko ten rdzeń.
- Porty przenoszą zwykłe bajty. Polecenia dla FujiNet tworzy `fujinet-lib`.
- Przerwań nie ma: przed każdym bajtem sprawdź stan.

## Jak to działa

    program CP/M - porty A0-A2 (rtl/pipe.sv) - UART, 230 400 bodów - junetd - TCP 127.0.0.1:1985 - program FujiNet - internet
    FUJI.COM - ramki JUNET (rtl/junet.sv) - ten sam UART - junetd - TNFS, port UDP 16384 - serwer plików

- Jeden UART służy sieci JUNET, FujiNet i terminalowi. Bajt 7Dh zaczyna kod sterujący; lista jest na początku `rtl/junet.sv`.
- Rdzeń ma 2048 bajtów pamięci na dane z FujiNet. `junetd` wysyła z wyprzedzeniem najwyżej 1536 bajtów, a następne dopiero, gdy program część odczyta, więc przy wolnym
  programie nic nie ginie.
- `FUJI` pracuje w osobnym wątku `junetd`, bo Elwro czeka na odpowiedź sieci tylko 1,2 s. `FUJI.COM` pyta ponownie, aż wynik będzie gotowy.
- Reset Elwro zamyka połączenie z FujiNet.
- `junetd_watcher.sh` uruchamia oba programy razem z rdzeniem i zatrzymuje je po załadowaniu innego.

| Plik | Co robi |
|---|---|
| `rtl/pipe.sv` | porty |
| `junet/pipes.h` | łączy porty, program FujiNet i terminal |
| `junet/tnfs.h`, `junet/fuji.h` | klient TNFS i polecenia `FUJI` |
| `junet/spec.asm` | `SPEC.COM` i `FUJI.COM` (jedno źródło) |
| `junet/fujinet.txt` | domyślna lista serwerów |
| `junet/examples/` | `WEBGET` |

Port programu FujiNet `junetd` czyta ze zmiennej `FUJINET_PORT` (domyślnie 1985; 0 = wyłączone).

## Kompilacja

| Polecenie | Wynik |
|---|---|
| `sh junet/build.sh` | `junetd` |
| `sh junet/build_spec.sh` | `SPEC.COM`, `FUJI.COM`, `TERM.COM` |
| `sh junet/examples/build.sh` | `WEBGET.COM` (pobiera `fujinet-lib`) |
| `sh tools/fujinet_arm.sh` | program FujiNet dla MiSTera |

Wszystkie wyniki trafiają do `build/`; potrzebny jest docker. Program FujiNet to [fujinet-firmware](https://github.com/FujiNetWIFI/fujinet-firmware) (GPL 3.0), wersja `a00e10b2`,
bez zmian, odmiana `RS232`. Pełny przepis jest w `tools/fujinet/Dockerfile`, a także w zainstalowanym katalogu.

Testy bez Elwro: `junet/test_fuji.cpp` (wykonuje polecenia `FUJI` na PC, z dowolnym serwerem TNFS) oraz `junet/test_pipes.cpp` (porty, sterowanie przepływem, terminal).

## Co sprawdzono

Rdzeń 20261231, 27 grudnia 2026, na prawdziwym MiSTerze, chyba że w tabeli napisano inaczej:

| Test | Wynik |
|---|---|
| `FUJI`: listy, szukanie, nieznany serwer | działa |
| `FUJI`: strony listy, zapis taśm przez `G` | działa (program testowy na PC) |
| `FUJI`: plik 35 KB zapisany na `B:` | działa, długość i tekst są poprawne |
| `FUJI`: demo uruchomione z `tnfs.markround.com` | działa |
| `WEBGET http://example.com` w CP/J 2.24 z sieci JUNET i w 2.23 z dyskietki | działa |
| Pobieranie przy 15% pakietów gubionych w każdą stronę | działa (program testowy na PC) |
| Wyjście z rdzenia i ponowne załadowanie | FujiNet i `junetd` zatrzymują się i startują ponownie |
| `https`, połączenia TCP i UDP, JSON, wysyłanie danych | niesprawdzone; to funkcje biblioteki i programu FujiNet |

Plany: karta FujiNet dla programów ZX Spectrum w [Elwro 800 Senior](SENIOR.pl.md).
