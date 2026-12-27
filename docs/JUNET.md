# The JUNET network: SD card folders and the SPEC command

[Po polsku](JUNET.pl.md) · [Back to the README](../README.md)

JUNET is the school network of the Elwro 800 Junior: the pupils' computers used the disks of the teacher's computer. In this core the
teacher is a program called `junetd`, and its disks are two folders on the SD card.

## Installation

1. Run `elwro800_network` from the Scripts menu (it needs the internet). It downloads and checks `junetd`, the CP/J pupil systems,
   the start disks and `SPEC.COM`. It also adds one line to `/media/fat/linux/user-startup.sh` (the old version is kept as
   `user-startup.sh.before-elwro`) and starts the network at once.
2. Insert `Dyski/Siec - start CP-J 2.23.dsk` or `2.24` in drive 1. Leave `JUNET number` at 1.
3. Start CP/J as usual: Ctrl, Left Alt+6, Enter.

Run the script again to update. To turn the network off, remove the line with `junetd_watcher.sh` from `user-startup.sh`.

| Version | GSJ graphics | Local drives |
|---|---|---|
| CP/J 2.23 | work | none |
| CP/J 2.24 | work with the repaired files (see below) | `C:` and `D:` |

Many CP/J programs (Pascal, BASIC, COLOR, VEDIT, VCALC, BACKUP and others) contain fixed addresses of CP/J 2.23 and crashed the
original 2.24. The start disk 2.24 therefore puts the old BIOS table and the color bytes back at their old addresses, and moves 13
characters of the font to make room for them. The original programs then work unchanged. CP/J 2.24 also used one memory cell for two
things, which removed GSJ from memory, and never started the motor of drive `D:`. Both are corrected.

`GSJ.COM` and `NOGSJ.COM` also look for a system module on a fixed page, so the script installs repaired copies that work in both versions.
The system disk keeps the originals: do not copy these two from it. The changes are described in `tools/make_network.py` and
`tools/fix_cpj224.py`.

`PRINTER.COM` works only in 2.23: the network version of 2.24 has no printer support, and the program says so and stops.
`BASIC.COM` needs capital letters in file names, for example `SAVE "B:TEST"`.

## Folders

| Disk | Folder in `games/Elwro800` | Access |
|---|---|---|
| `A:` | `Siec/Dysk A` | read only |
| `B:` | `Siec/Dysk B` | read and write |

After installation `A:` holds `SPEC.COM`, `FUJI.COM`, `TERM.COM`, `WEBGET.COM`, `GSJ.COM` and `NOGSJ.COM`. To have the CP/J tools there, unpack the system disk on a PC and copy the files to `Dysk A`
(over Samba or FTP, for example):

    python3 tools/cpj.py "CP-J 2.23 - system i narzedzia.dsk" folder

- There is room for about 700 KB and 256 directory entries per folder. Subfolders and files starting with a dot are skipped.
- Longer names are shortened to 8.3; the list is in `NAZWY.TXT`, a file visible only in CP/J.
- Files copied to the card appear when the directory is read again (`DIR`).
- A file changed or deleted in CP/J is first copied to `Dysk B/.kopie` with the date in its name (not when data was only added at its end).
  Nothing cleans that folder.
- CP/J writes whole records, so the length of a saved file is a multiple of 128 bytes (padded with 1Ah).

## ZX Spectrum programs: SPEC

`SPEC` finds programs on the card and starts them in BASIC:

    A>SPEC MANIC MINER      searches; a single match starts at once
    A>SPEC 3                starts number 3 of the last list
    A>SPEC +                next page of the list

![A list made by SPEC](img/spec.png)

- Parts of the name in any order are enough. `Siec/Tasmy` and `games/Spectrum` (with subfolders) and the disks A: and B: are searched.
  Large folders are read once, when the core starts.
- TAP and TZX tapes can have up to 256 KB. A TZX with ordinary blocks is converted to TAP and loads fast. Programs that load more parts
  from the tape work too.
- SNA and Z80 snapshots of the ZX Spectrum 48K are marked with a star (`*`) and start at once.
- Programs for the ZX Spectrum 128 do not work. To return to CP/J use Reset in the core menu.

**Without CP/J**, from the MiSTer shell, at any time while the core is running:

    echo /media/fat/games/Spectrum/game.tap > /tmp/elwro-start; killall -USR1 junetd

## FujiNet servers: FUJI

`FUJI` opens the file servers used by FujiNet (TNFS) from CP/J. It needs the MiSTer connected to the internet.

    A>FUJI                  list of servers
    A>FUJI 1                opens number 1 of the last list: a server, a folder or a file
    A>FUJI MANIC            searches the open folder
    A>FUJI G 3              saves file 3 on B:
    A>FUJI //HOST.NAME      any other TNFS server

- A ZX Spectrum tape or 48K snapshot (marked with `*`) starts at once, as with `SPEC`. Any other file is saved on `B:`, never over an existing
  file; press Ctrl+C or type `DIR` to see it. `FUJI G number` saves tapes too.
- `FUJI +` shows the next page, `FUJI .` the whole folder, `FUJI ..` the folder above, `FUJI ?` a help page (in Polish).
- Limits: 700 KB for a saved file, 256 KB for a tape, 5000 names in a folder, 12 servers on the list.
- The list of servers is `Siec/fujinet.txt` on the SD card: one address and a description per line. You can change it; the installer keeps
  your version.
- TNFS has no encryption and no passwords here, and the files come from other people's servers.

This is only the file server part of FujiNet. Disk images and programs made for FujiNet on other computers do not work on the Elwro.

## Terminal for CP/J: TERM

![Terminal](img/term.png)

`TERM` moves the CP/J console from the graphics screen to a real terminal. The core then shows 80x25 characters with 16 colors and a status line, and
the keyboard works like that of a PC.

    A>TERM                  text and keys go through the terminal
    A>TERM 2                the text is also written on the Elwro screen
    A>TERM 0                back to the Elwro screen

It also works when CP/J was started from an ordinary floppy, but `junetd` must be installed.

| Key | What it does |
|---|---|
| F11 | shows the Elwro picture, and the terminal again |
| Shift+Page Up, Shift+Page Down | history (2000 lines) |
| right Alt + letter | Polish letter |
| arrows, Ctrl+arrows, Page Up/Down, Home, End, Insert, Delete | WordStar codes |

- The CP/J screen codes (a part of VT52) and ANSI/VT100 codes both work, so programs can be set up for an ANSI terminal with 80x24 characters.
- Programs that draw on the screen by themselves (VEDIT, VCALC, GSJ, FILEKIT) still use the Elwro picture: press F11.
- The terminal picture is 640x416 at 31 kHz, for HDMI and VGA monitors. For a 15 kHz television choose "Terminal screen: Elwro picture" in the core menu
  and use a terminal on another computer.

**On another computer**, at the same time: `tools/elwro-terminal ADDRESS` (Linux and macOS, Python 3) or `telnet ADDRESS 2323`. The status line shows the
address. The connection has no password and no encryption. It is open only while `TERM` is active; use it in a home network only.

## CP/M programs for FujiNet

The core has the ports of the FujiNet S-100 card (A0-A3), so CP/M programs built with the official
[fujinet-lib](https://github.com/FujiNetWIFI/fujinet-lib) (`s100-cpm`) find FujiNet by themselves: web pages, TCP and UDP connections, JSON and more.

- `elwro800_network` installs the FujiNet program in `Siec/FujiNet`; it starts together with `junetd`. Its settings page is `http://ADDRESS:8000`:
  it has no password, so use it in a home network only.
- `WEBGET http://host/path` is an example: it shows a page from the internet. Write `^` before a capital letter of the address (`^README`). Source: `junet/examples/webget.c`.
- The core menu option "FujiNet and terminal" switches the ports off.

## Problems

| What you see | What to do |
|---|---|
| CP/J hangs at the start | check that `junetd` is running (`ps \| grep junetd`) and that the network number is 1; the log is `/tmp/junetd.log` |
| `junetd juz dziala na ...` | one `junetd` is already running; a second one is not needed |
| A file is missing | it is over the limit, in a subfolder, or starts with a dot |

## How it works

    Z80 - 8251A - JUNET bridge in the core - UART - junetd (C++, MiSTer Linux) - SD card folders

`junetd` plays the teacher's computer, and the core provides the network clock. The Junior's ROM and system are not changed.

- `rtl/junet.sv`: the 8251 at byte level and the bridge to the HPS UART (`/dev/ttyS1`, 230,400 baud). Its commands are listed at the
  top of that file.
- `junet/network.h`: the teacher's protocol, `junet/disk.h`: a folder as a CP/M disk, `junet/junetd.cpp`: the program.
- `junet/junetd_watcher.sh`: runs `junetd` while the Elwro800 core is loaded (started from `/media/fat/linux/user-startup.sh`).
- `junet/tapes.h`: tape list and search, `junet/spec.asm`: `SPEC.COM` and `FUJI.COM` (`junet/build_spec.sh`).
- `junet/tnfs.h`: the TNFS client, `junet/fuji.h`: the `FUJI` commands. The network work runs in the background, because the bridge waits only 1.2 s
  for a reply; until then `FUJI.COM` keeps asking.
- `junet/build.sh`: builds for ARM; `junet/test_disk.cpp`, `junet/test_write.cpp`,
  `junet/test_fuji.cpp`: tests that run on a PC.

## The link

- A shared bus: DATA, CLK, BUSY (active low). Only the teacher's computer sends the clock (jumper Z3).
- Speed according to the e800j rev. C schematics: 14 MHz / 16 = 875 kHz (counter K), K2 = 109.4 kHz, and flip-flop U70B divides by 2:
  **54.7 kbit/s**. A byte with parity takes 9 bits = 165 µs = 576 processor cycles.
- 8251A in synchronous mode: mode byte `1C` = 8 bits, odd parity, two sync characters `80 88`.
- RTS drives BUSY and DSR reads it. A falling BUSY causes an NMI when DTR is on and the BOOT ROM is not running.
- Checksum: the bytes of a frame add up to zero. After a parity or checksum error the frame is repeated (BIOS: up to 100 times).
- Computer number 0-63 from the switch, FF = everybody, from 40h = groups.

## The frame (working copy at 3FB0, 23 bytes)

| Byte | Meaning |
|---|---|
| 0 | receiver |
| 1 | sender; in a reply the result (0 = good) |
| 2 | kind of frame (0E = command) |
| 5 | function |
| 6-16 | disk parameters (IOPB, 11 bytes) |
| 17-18 | buffer length |

| Function | Action |
|---|---|
| 40-4F | CP/M user number |
| 60 / 61 | lock / unlock the directory (P and V operations) |
| 62 | network user number (system start) |
| 63 / 64 | read / write 512 bytes of a network disk |
| 65 | load the system (CCP+BDOS: 2.24 1700h bytes at B600, 2.23 1600h bytes at B800) |
| 66 / 67 | OPEN / CLOSE |
| 68 | allocate a free block (0 = disk full); in CP/J 2.23 also locks the directory, and the disk is in field `[8]` |
| 70 | the `SPEC` program: 64 characters of the query from `[6]`; the reply is an `0F` frame: start flag and text ending with `$` |
| 71 / 72 | the `FUJI` program: a command / "is it ready?"; frames as in 70, flag 2 = not ready yet, ask again with 72 |

Replies: `0D` accepted, `06` go on, `05` repeat, `0F` data, `08` end with status.
Field `[6]` is the disk, `[9]` the track, `[10]` the sector (from 1), `[11,12]` the address.

## Sources

The original CP/J source code (`LAN.MAC`, `BIOS.MAC`), the BOOT ROM code, Elwro's technical description 2.2.5, and an article on fhkd.pl
about bringing up a real network. The system files in Elwro800_Software are made by
`tools/make_network.py SYSTEM.NET START_DISK.dsk FOLDER` from `SYSTEM.NET` (2.23) and `PCSYSJA7.NET` (2.24), extracted from a teacher's disk.
