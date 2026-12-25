# Sieć JUNET

Źródła: `LAN.MAC` i `BIOS.MAC` (oryginalny kod CP/J z dysku 03.dsk), kod ROM BOOT 18xx-1Axx, Opis techniczny 2.2.5,
artykuł fhkd.pl o uruchomieniu prawdziwej sieci.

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
| 62 | numer użytkownika |
| 63 / 64 | odczyt / zapis 512 bajtów dysku sieciowego |
| 65 | wczytanie systemu (CCP+BDOS, 1700h bajtów) |
| 68 | operacja z długością z ramki; szczegóły do ustalenia |

W CP/J 2.24 dyski A: i B: są sieciowe, C: i D: lokalne.

## Udostępnianie katalogów z karty SD

    Z80 - 8251A - most JUNET w rdzeniu - UART - junetd (C++, Linux MiSTera) - /media/fat/games/Elwro800/Siec/

- `junetd` gra rolę komputera nauczyciela, zegar daje rdzeń. Junior i jego ROM pozostają bez zmian.
- Każdy wybrany katalog jest widoczny jako dysk CP/M: serwer sam tworzy katalog i bloki dysku z plików.
- Najpierw tylko odczyt. Zapis: zmiana trafia do pliku tymczasowego i zastępuje oryginał dopiero, gdy plik jest kompletny.
  Każda zmieniana wersja zostaje w `.kopie/`.
- Nazwy dłuższe niż 8.3 są skracane, a lista skrótów leży w pliku `NAZWY.TXT`.
- **Programy Spectrum:** ROM zna pliki PRG, COD, ARR i STR. Serwer pokazuje zawartość każdego pliku TAP jako takie pliki,
  więc można je wczytać z BASIC-a. Wzór konwersji: `zrodla/judim/tutorial/konwersja.md`.
  Gry z własną procedurą wczytywania zostają przy taśmie w menu rdzenia.
- Później: dwa MiSTery lub MiSTer i emulator w jednej sieci przez LAN.

Plik `junet.ini`:

    [dyski]
    A = Siec/System        ; system CP/J dla stacji uczniowskiej
    B = Siec/Wspolny       ; katalog do zapisu
    zapis = B
