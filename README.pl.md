# Elwro 800 Junior dla MiSTer FPGA

[English version](README.md)

Rdzeń odtwarzający **Elwro 800 Junior**, polski komputer szkolny z 1986 roku: Z80 3,5 MHz, 64 KB RAM, BASIC zgodny z ZX Spectrum, dyskowy
system CP/J (krewny CP/M 2.2) i szkolna sieć JUNET.

![CP/J pokazuje zawartość dysku](docs/img/dir.png)

## Dokumentacja

| | Polski | English |
|---|---|---|
| Jak używać komputera: BASIC, klawiatura, taśmy, CP/J | [Jak używać](docs/USER_GUIDE.pl.md) | [USER_GUIDE](docs/USER_GUIDE.md) |
| Katalogi z karty SD w CP/J i uruchamianie programów ZX Spectrum | [Sieć JUNET](docs/JUNET.pl.md) | [JUNET](docs/JUNET.md) |
| Internet: serwery plików, strony WWW, pisanie programów sieciowych | [FujiNet](docs/FUJINET.pl.md) | [FujiNet](docs/FUJINET.md) |
| Historia Elwro 800 Junior | [Historia](docs/HISTORY.pl.md) | [HISTORY](docs/HISTORY.md) |
| Sprzęt i to, jak odtwarza go rdzeń | [Sprzęt](docs/HARDWARE.pl.md) | [HARDWARE](docs/HARDWARE.md) |
| Własne dyski CP/J | [Własne dyski](docs/DISKS.pl.md) | [DISKS](docs/DISKS.md) |
| Plan projektu i znane ograniczenia | [Plan](docs/PLAN.pl.md) | [PLAN](docs/PLAN.md) |

## Stan (27 grudnia 2026)

| Funkcja | Stan |
|---|---|
| BASIC, obraz, klawiatura (układ PC i oryginalny), pomoc pod F1 | działa |
| Dwie stacje dysków 720 KB (DSK), CP/J 2.23 | startuje, czyta i zapisuje pliki |
| Joysticki | tryby Kempston, Sinclair i kursory |
| Taśmy (TAP, TZX) | wczytują się; zapisu nie ma |
| JUNET: katalogi z karty SD jako dyski CP/J | działa, odczyt i zapis |
| Taśmy i migawki ZX Spectrum 48K z karty SD (`SPEC`) | działa; na prawdziwym MiSTerze ruszają prawie wszystkie z 388 sprawdzonych dem |
| FujiNet: serwery plików (`FUJI`), internet dla programów CP/M (`WEBGET`) | działa |
| `TERM`: kolorowy terminal 80x25 dla CP/J, także przez sieć | działa |
| Brzęczyk i dźwięk taśmy | sprawdzone tylko w symulacji |

Moduł SDRAM nie jest potrzebny.

## Instalacja

Potrzebny jest MiSTer z dostępem do internetu. Rdzeń i ROM-y są w dwóch osobnych repozytoriach, dlatego instalacja ma dwa kroki, a trzeci
dotyczy sieci.

### 1. Rdzeń

**Automatycznie, z aktualizacjami (zalecane).** Skopiuj [downloader_Elwro800_MiSTer.ini](downloader_Elwro800_MiSTer.ini) do głównego
katalogu karty SD (`/media/fat`) i uruchom `downloader` albo `update_all` z menu Scripts. Zainstaluje to rdzeń i dwa opisane niżej skrypty
oraz będzie je aktualizować.

**Ręcznie.** Skopiuj na kartę SD:

| Plik | Katalog na karcie |
|---|---|
| najnowszy `Elwro800_*.rbf` z [releases](releases) | `_Computer` |
| [get_elwro800_roms.sh](get_elwro800_roms.sh), [elwro800_network.sh](elwro800_network.sh) | `Scripts` |

### 2. ROM-y i dysk CP/J

Uruchom raz `get_elwro800_roms` z menu Scripts. Skrypt pobiera poniższe pliki, sprawdza ich sumy SHA-256 i nigdy nie zastępuje pliku,
który już masz:

| Plik | Katalog na karcie |
|---|---|
| `boot.rom` | `games/Elwro800` |
| `CP-J 2.23 - system i narzedzia.dsk` | `games/Elwro800/Dyski` |

Teraz wybierz `Elwro800` w menu Computer: powinno pojawić się logo ELWRO.

### 3. Sieć (opcjonalnie)

Uruchom `elwro800_network` z menu Scripts, aby używać katalogów z karty SD jako dysków CP/J i uruchamiać programy ZX Spectrum poleceniem
`SPEC`. Skrypt dopisuje jeden wiersz do `/media/fat/linux/user-startup.sh`. Szczegóły: [docs/JUNET.pl.md](docs/JUNET.pl.md).

## Repozytorium z ROM-ami i dyskami

Wśród obecnych plików tego repozytorium **nie ma ROM-ów ani obrazów dysków**. Są w repozytorium
**[berecik/Elwro800_Software](https://github.com/berecik/Elwro800_Software)**: trzy ROM-y, dysk systemowy CP/J 2.23, dyski startowe sieci
i systemy CP/J dla komputerów uczniowskich. Skrypty zawsze biorą stamtąd jedną ustaloną, sprawdzoną wersję.

Licencja GPL tego projektu nie obejmuje tych plików. Przed pobraniem przeczytaj
[notę prawną](https://github.com/berecik/Elwro800_Software/blob/main/LEGAL.md).

Jeśli masz własne zrzuty ROM-ów, połącz trzy części po 8 KB w tej kolejności (24 576 bajtów) i umieść wynik w `games/Elwro800`:

    cat bas0 bas1 boot > boot.rom

| Część | MD5 |
|---|---|
| BAS0 | `9aca06425387314abdf63bf5b3a32e75` |
| BAS1 | `de9cddc5dce922109f96b44fea680ce2` |
| BOOT | `fc7f9f4c0370315baa5d05172c26ded2` albo `a5e10e0991f9015f9471ddb28025595e` (krótsze opóźnienia stacji) |

## Szybki start

| Co chcesz zrobić | Jak |
|---|---|
| Pisać w BASIC-u | uruchom rdzeń i pisz; `P` daje PRINT, `J` daje LOAD |
| Zobaczyć, co robią klawisze | naciśnij **F1** |
| Uruchomić CP/J | włóż dysk systemowy do stacji 1 (F12, `Floppy drive 1`), potem Ctrl, lewy Alt+6, Enter |
| Wczytać taśmę | F12, `Load tape`, potem wpisz `LOAD ""` |
| Wczytać program z dysku w BASIC-u | `LOAD *"nazwa"` |
| Uruchomić program ZX Spectrum z CP/J | `SPEC nazwa` (wymaga sieci) |
| Wrócić do BASIC-a | F12, `Reset` |

## Budowanie

| Część | Jak |
|---|---|
| Rdzeń | Quartus 17.0.2, projekt `Elwro800.qpf`, albo `tools/compile.sh` z Dockerem |
| `junetd` (statyczny program ARM) i `SPEC.COM` | `junet/build.sh` i `junet/build_spec.sh`, oba z Dockerem; gotowe pliki są w `junet/bin/` |
| Symulator | `sim/`, wymaga Verilatora i GHDL; `sim/run_tests.py` to test całości (foldery podaj w `ROMS` i `DISKS`) |

## Autorzy i źródła

- [Szablon MiSTera](https://github.com/MiSTer-devel/Template_MiSTer): Alexey Melnikov (Sorgelig) i współautorzy
- Procesor T80: Daniel Wallner, MikeJ i Sorgelig
- Odtwarzacz taśm (`tape.sv`, `tzxplayer.vhd`) z rdzenia ZX Spectrum: Sorgelig i współautorzy
- Sterownik stacji uPD765 z rdzenia ZX Spectrum: Gyorgy Szombathelyi
- Wiedza o sprzęcie: [codepainters/e800j](https://github.com/codepainters/e800j) i sterownik MAME
- Czcionka 4x6: X.Org misc-fixed, domena publiczna
- Samo Elwro 800 Junior: zespół Politechniki Poznańskiej i zakłady Elwro ([historia](docs/HISTORY.pl.md))

## Licencja

GPL 3.0 lub nowsza, zobacz [LICENSE](LICENSE). Niektóre części mają własne informacje o prawach. Pierwsze wydanie (2026-12-25)
opublikowano na licencji GPL 2.0 lub nowszej.

Krój terminala to Terminus Font 4.20, (C) 2006 Dimitar Toshkov Zhekov (GPL 2.0 lub nowsza). `junet/bin/fujinet.tar.gz` to [FujiNet](https://github.com/FujiNetWIFI/fujinet-firmware)
(GPL 3.0); licencja, wersja źródeł i plik budowania są w archiwum.
