# FujiNet on the Elwro 800 Junior

[Po polsku](FUJINET.pl.md) · [Back to the README](../README.md) · [JUNET, SPEC and TERM](JUNET.md)

[FujiNet](https://fujinet.online) is a network adapter for old computers. In this core no extra hardware is needed: its program runs in the MiSTer's
Linux and the core has the ports to reach it. The real Elwro never had such a card; the ports can be switched off in the core menu.

- [What you get](#what-you-get) · [Installation](#installation) · [FUJI: file servers](#fuji-file-servers) · [WEBGET: web pages](#webget-web-pages)
- [Settings and files](#settings-and-files) · [Safety](#safety) · [Problems](#problems)
- For programmers: [Writing programs](#writing-programs) · [Ports](#ports) · [How it works](#how-it-works) · [Building](#building) · [What was tested](#what-was-tested)

## What you get

There are two separate parts:

| Part | What it is for | What does the work |
|---|---|---|
| `FUJI` | browse FujiNet file servers (TNFS), download files, start ZX Spectrum tapes and snapshots | `junetd`; the FujiNet program is not used |
| FujiNet ports | internet for CP/M programs built with the official `fujinet-lib`; `WEBGET` is an example | the FujiNet program |

Both work in CP/J 2.23 and 2.24. Not available: FujiNet disk images as CP/J drives, the FujiNet printer and modem, programs made for FujiNet on other
computers, and FujiNet in BASIC.

## Installation

1. Connect the MiSTer to the internet and run `elwro800_network` from the Scripts menu.
2. Insert `Dyski/Siec - start CP-J 2.23.dsk` or `2.24` in drive 1 and start CP/J: Ctrl, Left Alt+6, Enter.
3. Type `FUJI` or `WEBGET http://example.com`.

The menu option `FujiNet and terminal` must be `Yes` (the default) for `WEBGET` and `TERM`. Run the script again to update; your settings, server list
and files are kept.

`WEBGET.COM` and `TERM.COM` also work from an ordinary CP/J floppy: copy them to it. The script must have been run, because `junetd` does the network work.
Use `FUJI` with the network disks; it was not tested from an ordinary floppy.

## FUJI: file servers

    A>FUJI                  list of servers
    A>FUJI 1                opens number 1 of the last list: a server, a folder or a file
    A>FUJI MANIC            searches the open folder
    A>FUJI G 3              saves file 3 on B:, also a tape

| Command | What it does |
|---|---|
| `FUJI` | the list of servers |
| `FUJI number` | opens a server or folder; starts a Spectrum program; saves any other file on `B:` |
| `FUJI G number` | saves the file on `B:` |
| `FUJI text` | searches for a name in the open folder (not in its subfolders) |
| `FUJI +` | next page |
| `FUJI .` | the whole open folder |
| `FUJI ..` | the folder above; from the top folder, the list of servers |
| `FUJI //host.name` | any other TNFS server |
| `FUJI ?` | help, in Polish |

`<kat>` marks a folder. A star (`*`) marks a tape or snapshot (TAP, TZX, SNA, Z80). Dots appear during a download, one for every 8 KB.

**Example:** start a demo from the internet. The numbers can change, so read the list first.

    A>FUJI                  the list of servers
    A>FUJI 1                tnfs.markround.com
    A>FUJI DEMOS            finds the folder
    A>FUJI 1                opens it; then choose a folder and a file in the same way

- After a download press Ctrl+C or type `DIR` to see the new file. On the SD card it is in `Siec/Dysk B`.
- An existing file is never overwritten: the new one gets a number in its name.
- Only programs for the ZX Spectrum 48K run. To return to CP/J use Reset in the core menu.
- Text files from other systems can look like stairs in `TYPE`, because their lines end with LF only.
- Limits: 700 KB for a saved file, 256 KB for a tape, 5000 names in a folder, 14 names on a page.

**Your own servers:** edit `Siec/fujinet.txt` on the SD card, for example over the network. One server per line: address, space, description. An address can end
with a port (`host.name:16384`). Lines starting with `#` are comments. The list can have up to 12 servers.

## WEBGET: web pages

    A>WEBGET http://example.com
    A>WEBGET http://192.168.1.20:8000/^README.txt

It shows the text of the address as it comes from the server, so a web page appears with its HTML tags. Without an address it shows only the FujiNet version.

CP/M changes commands to capital letters. `WEBGET` changes the address back to small ones; write `^` before a letter that must stay a capital. The address can have
about 120 characters. Pages are easiest to read in the 80x25 terminal: type `TERM` first.

## Settings and files

| Place on the SD card | Contents |
|---|---|
| `games/Elwro800/Siec/fujinet.txt` | servers for `FUJI` |
| `games/Elwro800/Siec/Dysk A/` | `FUJI.COM`, `WEBGET.COM`, `TERM.COM`, `SPEC.COM` |
| `games/Elwro800/Siec/Dysk B/` | files saved by `FUJI` |
| `games/Elwro800/Siec/FujiNet/` | the FujiNet program, its web page (`data`), license and source information |
| `games/Elwro800/Siec/FujiNet/fnconfig.ini` | FujiNet settings |
| `games/Elwro800/Siec/FujiNet/SD/` | the folder which FujiNet sees as its SD card |

FujiNet has a settings page at `http://ADDRESS:8000`, where ADDRESS is the address of the MiSTer. `TERM` shows it on the status line. The Elwro needs no changes there.
FujiNet uses the MiSTer's network connection, so there is no WiFi to set up.

In `fnconfig.ini` the section `[BOIP]` must stay as it is: `enabled=1`, `host=127.0.0.1`, `port=1985`. This is the connection to `junetd`.

`junetd` and FujiNet run only while the Elwro800 core is loaded. Logs: `/tmp/junetd.log` and `/tmp/elwro-fujinet.log`.

## Safety

- The settings page (port 8000) has no password and can be opened from every computer in your network. Use it in a home network only and do not forward the port.
- The link between `junetd` and FujiNet (port 1985) is open only inside the MiSTer.
- TNFS and `http` have no encryption, and the files come from other people's servers. Do not send passwords this way.
- To run without the FujiNet program, delete `Siec/FujiNet/fujinet`. `FUJI` still works. The next run of the script installs it again.

## Problems

| What you see | What to do |
|---|---|
| `FUJI?` or `WEBGET?` | the program is not on this disk: go to `A:` or use `A:FUJI` |
| `FujiNet does not answer.` | set `FujiNet and terminal` to `Yes`; wait a few seconds after loading the core; check `/tmp/elwro-fujinet.log` |
| `Cannot open the address, error ...` | check the address and the internet connection of the MiSTer; use `^` for capital letters |
| `404` or `File not found` in the page | the server does not have this file; most often a capital letter |
| `Serwer nie odpowiada` | the server does not answer: try later or choose another one |
| `Serwer odmowil` | the server refused: open the folder again |
| `Plik jest za duzy` | the file is over the limit |
| `Plik przyszedl niecaly, sprobuj jeszcze raz` | the download was not complete; repeat it |
| `Najpierw wybierz serwer` | the last list was the list of servers; choose a number from it |
| `Poprzednie polecenie jeszcze trwa` | wait: the last command has not finished |
| Letters typed during a command are lost | wait for `A>` |

## Writing programs

Use C with [z88dk](https://github.com/z88dk/z88dk) and the official [fujinet-lib](https://github.com/FujiNetWIFI/fujinet-lib), target `s100-cpm`. The library finds the ports by itself.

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

- Every address starts with `N:`, the FujiNet network device.
- `junet/examples/webget.c` is a complete program, and `junet/examples/build.sh` builds it in docker. Copy both to start your own.
- Useful options for `zcc`: `+cpm -clib=8080 -D__S100__ -create-app`. The library file name must not contain two dots: copy it as `fujinet.lib`.
- Put the `COM` file in `Siec/Dysk A` and type `DIR`, then its name.

## Ports

The core decodes these addresses only when the menu option is on.

| Port | Read | Write |
|---|---|---|
| A0h | next byte from FujiNet (FFh when there is none) | byte to FujiNet |
| A1h | status: bit 7 = byte available, bits 6-1 = 010110, bit 0 = transmitter full | bit 3 = 1: drop waiting bytes |
| A2h | milliseconds, modulo 256 | - |
| A4h | next key of the terminal | character for the terminal |
| A5h | status: bit 7 = key available, bits 6-1 = 101001, bit 0 = transmitter full | bit 0: terminal on or off |

- A program can recognise the ports by the fixed bits: `(A1h AND 7Eh) = 2Ch` for FujiNet and `(A5h AND 7Eh) = 52h` for the terminal.
- A0h-A2h are the ports of the FujiNet S-100 card. A4h and A5h belong only to this core.
- The ports carry plain bytes. The commands for FujiNet are made by `fujinet-lib`.
- No interrupts are used: check the status before every byte.

## How it works

    CP/M program - ports A0-A2 (rtl/pipe.sv) - UART, 230,400 baud - junetd - TCP 127.0.0.1:1985 - FujiNet program - internet
    FUJI.COM - JUNET frames (rtl/junet.sv) - the same UART - junetd - TNFS, UDP port 16384 - file server

- One UART is shared by JUNET, FujiNet and the terminal. The byte 7Dh starts a control code; the list is at the top of `rtl/junet.sv`.
- The core has 2048 bytes of memory for data from FujiNet. `junetd` sends at most 1536 bytes ahead, and more only after the program has read some, so nothing is lost
  when the program is slow.
- `FUJI` works in the background thread of `junetd`, because the Elwro waits only 1.2 s for a network reply. `FUJI.COM` asks again until the result is ready.
- A reset of the Elwro closes the connection to FujiNet.
- `junetd_watcher.sh` starts both programs with the core and stops them when another core is loaded.

| File | What it does |
|---|---|
| `rtl/pipe.sv` | the ports |
| `junet/pipes.h` | connection between the ports, the FujiNet program and the terminal |
| `junet/tnfs.h`, `junet/fuji.h` | TNFS client and the commands of `FUJI` |
| `junet/spec.asm` | `SPEC.COM` and `FUJI.COM` (one source) |
| `junet/fujinet.txt` | default list of servers |
| `junet/examples/` | `WEBGET` |

`junetd` reads the port of the FujiNet program from the variable `FUJINET_PORT` (default 1985; 0 = off).

## Building

| Command | Result |
|---|---|
| `sh junet/build.sh` | `junetd` |
| `sh junet/build_spec.sh` | `SPEC.COM`, `FUJI.COM`, `TERM.COM` |
| `sh junet/examples/build.sh` | `WEBGET.COM` (downloads `fujinet-lib`) |
| `sh tools/fujinet_arm.sh` | the FujiNet program for the MiSTer |

All results go to `build/`, and docker is needed. The FujiNet program is [fujinet-firmware](https://github.com/FujiNetWIFI/fujinet-firmware) (GPL-3.0), revision `a00e10b2`,
unchanged, target `RS232`. `tools/fujinet/Dockerfile` has the full recipe and is also in the installed folder.

Tests without the Elwro: `junet/test_fuji.cpp` (runs `FUJI` commands on a PC, with any TNFS server) and `junet/test_pipes.cpp` (ports, flow control, terminal).

## What was tested

Core 20261231, 27 December 2026, on a real MiSTer unless the table says otherwise:

| Test | Result |
|---|---|
| `FUJI`: lists, search, unknown server | works |
| `FUJI`: paging, saving tapes with `G` | works (test program on a PC) |
| `FUJI`: a 35 KB file saved on `B:` | works, the length and the text are right |
| `FUJI`: demo started from `tnfs.markround.com` | works |
| `WEBGET http://example.com` in CP/J 2.24 from JUNET and in 2.23 from a floppy | works |
| Downloads with 15% of the packets lost each way | works (test program on a PC) |
| Leaving the core and loading it again | FujiNet and `junetd` stop and start again |
| `https`, TCP and UDP connections, JSON, sending data | not tested; they are functions of the library and of the FujiNet program |

Plans: a FujiNet card for ZX Spectrum programs in the [Elwro 800 Senior](SENIOR.md).
