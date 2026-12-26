# Własne dyski CP/J

[In English](DISKS.md) · [Powrót do README](../README.pl.md)

Rdzeń używa obrazów DSK (rozszerzony format CPC DSK) o pojemności 720 KB: 80 ścieżek, 2 strony, 9 sektorów po 512 bajtów. Poniższe
programy wymagają tylko Pythona 3 i działają na zwykłym komputerze.

**Dysk z katalogu:**

    python3 tools/make_disk.py "CP-J 2.23 - system i narzedzia.dsk" moj_katalog moj_dysk.dsk

- Pierwszy plik to wzór: pochodzi z niego układ dysku i ścieżki systemowe, ale jego pliki nie są kopiowane. Dysk zrobiony ze wzoru
  systemowego także startuje więc CP/J.
- Nazwy plików muszą pasować do 8.3. Mieści się 256 wpisów katalogu i około 700 KB.

**Lista plików na dysku i kopiowanie ich do katalogu:**

    python3 tools/cpj.py dysk.dsk
    python3 tools/cpj.py dysk.dsk katalog

**Surowy obraz (737 280 bajtów) na DSK:**

    python3 tools/img2dsk.py dysk.img dysk.dsk

Do przenoszenia plików bez obrazów dysków służą [katalogi z karty SD](JUNET.pl.md).
Programy CP/M działają, jeśli wystarcza im pamięć, którą zostawia CP/J, i jeśli używają zwykłego tekstu albo terminala
obsługiwanego przez CP/J.
