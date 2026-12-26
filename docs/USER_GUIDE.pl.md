# Jak używać Elwro 800 Junior

[In English](USER_GUIDE.md) · [Powrót do README](../README.pl.md)

Zakładamy, że rdzeń i plik `boot.rom` są już zainstalowane ([jak zainstalować](../README.pl.md#instalacja)). Komunikaty komputera
pozostały takie, jakie były w latach 1986-1989.

- [Pierwsze uruchomienie](#pierwsze-uruchomienie) · [Menu rdzenia](#menu-rdzenia) · [Klawiatura](#klawiatura) · [BASIC](#basic) · [Taśmy](#taśmy)
- [CP/J](#cpj) · [Programy na dysku systemowym](#programy-na-dysku-systemowym) · [Joysticki](#joysticki) · [Kłopoty](#kłopoty)

## Pierwsze uruchomienie

Wybierz `Elwro800` w menu Computer MiSTera. Na ekranie startowym widać logo ELWRO, `64kB RAM`, `24kB ROM` i napis `wersja dyskowa`
(komputer ze sterownikiem stacji dysków). Jesteś teraz w BASIC-u.

![Ekran startowy](img/start.png)

Komputer ma dwa tryby pracy:

| Tryb | Co to jest | Jak do niego przejść |
|---|---|---|
| **BASIC** | zachowuje się jak ZX Spectrum 48K, ma dodatkowe polecenia dyskowe | po włączeniu albo po Reset |
| **CP/J** | dyskowy system operacyjny, krewny CP/M 2.2 | Ctrl, potem lewy Alt+6, potem Enter |

Z CP/J do BASIC-a wraca się przez `Reset` w menu rdzenia.

## Menu rdzenia

Otwiera je F12.

| Pozycja | Znaczenie |
|---|---|
| Dyskietka w stacji 1 / 2 | wkłada dyskietkę (DSK) do stacji 1 / 2 |
| Wczytaj tasme | wkłada taśmę (TAP lub TZX) |
| Tasma: start/stop, poprzedni blok, nastepny blok | sterowanie magnetofonem |
| Szybkie wczytywanie TAP | taśmy TAP wczytują się od razu, bez czekania |
| Dzwiek tasmy | czy słychać taśmę |
| Wczytaj ROM | wczytuje inny plik ROM |
| Proporcje obrazu, Filtr obrazu | wygląd obrazu |
| Klawiatura | IBM PC (programisty) albo oryginalna (maszynistki) |
| Joystick 1 / 2 | Kempston, Sinclair 6-0, Sinclair 1-5, Kursory |
| Przerwania jak w Spectrum | wiele dem ze Spectrum wymaga `Tak`; `Nie` działa dokładnie tak jak prawdziwe Elwro |
| Numer w sieci JUNET | dla katalogów z karty SD zostaw 1 |
| Reset | uruchamia komputer od nowa |

Ustawienia zostają na stałe, jeśli zapiszesz je w menu systemowym MiSTera.

## Klawiatura

**F1 pokazuje i chowa przezroczystą pomoc.** W BASIC-u widać na niej, które słowo jest pod którym klawiszem, a w CP/J listę poleceń.

![Pomoc pod F1](img/help.png)

| Klawisz PC | Klawisz Elwro |
|---|---|
| Lewy Alt | SYMBOL SHIFT (ALT) |
| Ctrl | CTRL: w BASIC-u tryb rozszerzony, w CP/J klawisz sterujący |
| Home | DIR |
| Prawy Alt + litera | polska litera |
| F2 | EDIT (BASIC) |
| F3 / F4 | TRUE VIDEO / INV VIDEO (BASIC) |
| F9 | GRAPHICS (BASIC) |
| F1 | pomoc (dodatek rdzenia) |

Rdzeń ma dwa układy klawiatury:

- **IBM PC** (domyślny): klawisz daje znak, który jest na nim napisany.
- **Oryginalny:** klawisze leżą tak jak w Elwro, prawy Shift to SYMBOL SHIFT, a blok numeryczny 0-8 daje Ę Ó Ś Ł Ź Ń Ą Ć Ż.

## BASIC

Działa jak BASIC w ZX Spectrum: przy kursorze **K** klawisz daje całe słowo (P = PRINT, J = LOAD, R = RUN), a przy kursorze **L** litery.
Na przykład `P`, potem `1/3` i Enter wypisze 0.33333333. Shift+Spacja zatrzymuje program.

| Kolor na ekranie pomocy | Jak wpisać |
|---|---|
| Biały | sam klawisz na początku polecenia (kursor K) |
| Żółty | lewy Alt + klawisz |
| Zielony | Ctrl, potem klawisz |
| Czerwony | Ctrl, potem lewy Alt + klawisz |

### Dyski w BASIC-u

Włóż obraz DSK do stacji 1. Gwiazdka po poleceniu oznacza dysk zamiast taśmy:

    SAVE *"nazwa"       zapisuje program
    LOAD *"nazwa"       wczytuje program (rusza sam, jeśli tak go zapisano)

Zawartość dysku pokazuje polecenie DIR: naciśnij Ctrl, potem lewy Alt+9 i Enter. Gdy program pyta o wysłanie
do sieci, odpowiedz `n`.

## Taśmy

1. Wybierz plik TAP lub TZX (do 256 KB) w `Wczytaj tasme`.
2. Wpisz `LOAD ""`: naciśnij `J`, potem dwa razy `"` i Enter.

Pliki TAP wczytują się szybko. Jeśli program się nie wczytuje, ustaw `Szybkie wczytywanie TAP` na `Nie` i spróbuj ze zwykłą
szybkością. Zapis na taśmę oraz bloki TZX 18 i 19 nie są obsługiwane. Programy dla ZX Spectrum 128 nie działają.

Jeśli program ze Spectrum zatrzymuje się albo uruchamia komputer od nowa, sprawdź, czy `Przerwania jak w Spectrum` jest ustawione na
`Tak`. Kilka programów nie może działać, bo korzysta z kształtów liter lub innych danych z oryginalnego ROM-u Spectrum.

Po zainstalowaniu sieci jest szybszy sposób: [polecenie SPEC](JUNET.pl.md#programy-zx-spectrum-spec).

## CP/J

1. Włóż `CP-J 2.23 - system i narzedzia.dsk` do stacji 1.
2. Naciśnij i puść **Ctrl**. Naciśnij **lewy Alt+6**: na ekranie pojawi się `CP/J`. Naciśnij **Enter**.
3. Po kilku sekundach pojawi się znak `A>`. `A:` to stacja 1, a `B:` stacja 2. Wpisz `dir` i naciśnij Enter.

![CP/J: polecenie DIR](img/dir.png)

| Polecenie | Działanie |
|---|---|
| `DIR`, `DIR *.COM` | lista plików; `*` to dowolny ciąg znaków, `?` to jeden znak |
| `B:` | zmienia bieżący dysk |
| `TYPE PLIK.TXT` | wyświetla plik tekstowy |
| `REN NOWA=STARA` | zmienia nazwę pliku |
| `ERA PLIK` | usuwa plik |
| `USER 1` | zmienia obszar użytkownika (0-15) |
| `SAVE 4 PLIK.COM` | zapisuje 4 strony pamięci (po 256 bajtów) |
| `NAZWA` | uruchamia program NAZWA.COM |

Ctrl+C wraca do systemu, Ctrl+S zatrzymuje i wznawia wypisywanie, a Ctrl+P włącza i wyłącza kopię na drukarce.
**Po zmianie dyskietki naciśnij Ctrl+C**, aby system odczytał nowy katalog.

Pliki kopiuje PIP: `PIP B:=A:*.TXT` kopiuje wszystkie pliki TXT z A: na B:, a `PIP NOWY.TXT=STARY.TXT` robi kopię na tym samym dysku.

Jeśli na A: jest plik `AUTOEXEC.BAT`, jego polecenia wykonują się po starcie CP/J z dyskietki.

## Programy na dysku systemowym

Są na dysku `CP-J 2.23 - system i narzedzia.dsk`. Pascal, BASIC dla CP/J i inne programy firm zagranicznych zostały na publicznym dysku
pominięte ([dlaczego](https://github.com/berecik/Elwro800_Software/blob/main/LEGAL.md)), choć ekran pomocy rdzenia wymienia niektóre z nich.

| Program | Do czego służy |
|---|---|
| PIP, STAT, XDIR, FK | kopiowanie, wolne miejsce, poszerzony katalog, menedżer plików |
| FORMAT, DISKCOPY, SYSGEN | formatowanie (**kasuje dyskietkę**), kopia dyskietki, kopia systemu |
| EDJ | edytor tekstu |
| MAC, LOAD | makroasembler; zamiana HEX na COM |
| SID, ZSID, DUMP | debuggery 8080 i Z80; podgląd szesnastkowy |
| GSJ, GSJINST, GSJ.DOC | system graficzny GSJ i jego podręcznik |
| MODE, PRINTER, SUBMIT, JUMP, REM | tryb ekranu, wybór drukarki, pliki poleceń |
| JUNET, INSTAL, NUM, MESS, PRINT | oryginalne programy sieciowe komputera nauczyciela |
| CPJ223.HLP, RSX.HLP | oryginalne opisy CP/J 2.23; można je czytać poleceniem `TYPE` |

Przykład, od źródła do programu: `mac hello`, `load hello`, `hello` (gdy na dysku jest `HELLO.ASM`).

## Joysticki

Joystick 1 to domyślnie Kempston, a joystick 2 to Sinclair (klawisze 6-0). Oba można zmienić w menu. Jeśli gra nie reaguje, wybierz
inny rodzaj tutaj i w menu samej gry.

## Kłopoty

| Objaw | Co zrobić |
|---|---|
| Czarny ekran albo brak logo | brakuje `boot.rom`: uruchom `get_elwro800_roms` z menu Scripts |
| CP/J nie startuje | sprawdź, czy w stacji 1 jest dysk **systemowy**, a numer w sieci to 1; wybierz Reset i spróbuj znowu |
| CP/J zatrzymuje się przy starcie z dysku `Siec - start` | sieć nie działa: uruchom `elwro800_network` z menu Scripts |
| W CP/J giną wpisane litery | komputer był zajęty; poczekaj na znak zachęty |
| Taśma się nie wczytuje | wyłącz szybkie wczytywanie; sprawdź, czy program nie jest dla Spectrum 128 |
| `Plik tasmy za duzy` | plik taśmy ma ponad 256 KB |
| Ramka lub kolory w programie wyglądają dziwnie | czasy różnią się od ZX Spectrum, zobacz [HARDWARE.pl.md](HARDWARE.pl.md#różnice-wobec-zx-spectrum) |
