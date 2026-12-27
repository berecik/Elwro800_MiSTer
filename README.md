# Elwro 800 Junior for MiSTer FPGA

[Wersja polska](README.pl.md)

A core for the **Elwro 800 Junior**, the Polish school computer of 1986: a Z80 at 3.5 MHz, 64 KB of RAM, a BASIC compatible with the
ZX Spectrum, the CP/J disk system (a relative of CP/M 2.2) and the JUNET school network.

![CP/J listing its disk](docs/img/dir.png)

## Documentation

| | English | Polski |
|---|---|---|
| How to use the computer: BASIC, keyboard, tapes, CP/J | [USER_GUIDE](docs/USER_GUIDE.md) | [Jak używać](docs/USER_GUIDE.pl.md) |
| SD card folders in CP/J, and starting ZX Spectrum programs | [JUNET](docs/JUNET.md) | [Sieć JUNET](docs/JUNET.pl.md) |
| Internet: file servers, web pages, writing network programs | [FujiNet](docs/FUJINET.md) | [FujiNet](docs/FUJINET.pl.md) |
| History of the Elwro 800 Junior | [HISTORY](docs/HISTORY.md) | [Historia](docs/HISTORY.pl.md) |
| Hardware and how the core reproduces it | [HARDWARE](docs/HARDWARE.md) | [Sprzęt](docs/HARDWARE.pl.md) |
| Making your own CP/J disks | [DISKS](docs/DISKS.md) | [Własne dyski](docs/DISKS.pl.md) |
| Project plan and known limits | [PLAN](docs/PLAN.md) | [Plan](docs/PLAN.pl.md) |

## Status (27 December 2026)

| Feature | State |
|---|---|
| BASIC, picture, keyboard (PC and original layout), F1 help | works |
| Two 720 KB floppy drives (DSK), CP/J 2.23 | starts, reads and writes files |
| Joysticks | Kempston, Sinclair and cursor modes |
| Tapes (TAP, TZX) | load; saving is not supported |
| JUNET: SD card folders as CP/J disks | works, reading and writing |
| ZX Spectrum 48K tapes and snapshots from the SD card (`SPEC`) | works; almost all of 388 demos tried on a real MiSTer run |
| FujiNet: file servers (`FUJI`), internet for CP/M programs (`WEBGET`) | works |
| `TERM`: 80x25 color terminal for CP/J, also over the network | works |
| Beeper and tape sound | checked only in simulation |

The core needs no SDRAM module.

## Installation

You need a MiSTer connected to the internet. The core and the ROMs are in two separate repositories, so there are two steps, and a third one
for the network.

### 1. The core

**Automatic, with updates (recommended).** Copy [downloader_Elwro800_MiSTer.ini](downloader_Elwro800_MiSTer.ini) to the root of the
SD card (`/media/fat`) and run `downloader` or `update_all` from the Scripts menu. It installs the core and the two scripts below, and keeps them
up to date.

**By hand.** Copy these files to the SD card:

| File | Folder on the card |
|---|---|
| newest `Elwro800_*.rbf` from [releases](releases) | `_Computer` |
| [get_elwro800_roms.sh](get_elwro800_roms.sh), [elwro800_network.sh](elwro800_network.sh) | `Scripts` |

### 2. The ROMs and the CP/J disk

Run `get_elwro800_roms` once from the Scripts menu. It downloads these files, checks their SHA-256 sums and never replaces a file you
already have:

| File | Folder on the card |
|---|---|
| `boot.rom` | `games/Elwro800` |
| `CP-J 2.23 - system i narzedzia.dsk` | `games/Elwro800/Dyski` |

Now choose `Elwro800` in the Computer menu: the ELWRO logo should appear.

### 3. The network (optional)

Run `elwro800_network` from the Scripts menu to use SD card folders as CP/J disks and to start ZX Spectrum programs with the `SPEC`
command. It adds one line to `/media/fat/linux/user-startup.sh`. Details: [docs/JUNET.md](docs/JUNET.md).

## The ROM and disk repository

This repository contains **no ROMs and no disk images** in its current files. They are in
**[berecik/Elwro800_Software](https://github.com/berecik/Elwro800_Software)**: the three ROMs, the CP/J 2.23 system disk, the network start
disks and the CP/J systems for pupils' computers. The scripts always take one fixed, checked version from there.

These files are not covered by this project's GPL license. Please read the
[legal notice](https://github.com/berecik/Elwro800_Software/blob/main/LEGAL.md) before you download them.

If you have your own ROM dumps, join the three 8 KB parts in this order (24,576 bytes) and put the result in `games/Elwro800`:

    cat bas0 bas1 boot > boot.rom

| Part | MD5 |
|---|---|
| BAS0 | `9aca06425387314abdf63bf5b3a32e75` |
| BAS1 | `de9cddc5dce922109f96b44fea680ce2` |
| BOOT | `fc7f9f4c0370315baa5d05172c26ded2`, or `a5e10e0991f9015f9471ddb28025595e` (shorter floppy delays) |

## Quick start

| To do this | Do that |
|---|---|
| Write in BASIC | start the core and type; `P` gives PRINT, `J` gives LOAD |
| See what the keys do | press **F1** |
| Start CP/J | put the system disk in drive 1 (F12, `Floppy drive 1`), then press Ctrl, Left Alt+6, Enter |
| Load a tape | F12, `Load tape`, then type `LOAD ""` |
| Load a program from disk in BASIC | `LOAD *"name"` |
| Start a ZX Spectrum program from CP/J | `SPEC name` (needs the network) |
| Go back to BASIC | F12, `Reset` |

The core menu is in English; the messages of the computer are in Polish, as on the original. The [user guide](docs/USER_GUIDE.md#core-menu) explains the menu.

## Building

| Part | How |
|---|---|
| Core | Quartus 17.0.2, project `Elwro800.qpf`, or `tools/compile.sh` with Docker |
| `junetd` (static ARM program) and `SPEC.COM` | `junet/build.sh` and `junet/build_spec.sh`, both with Docker; ready files are in `junet/bin/` |
| Simulator | `sim/`, needs Verilator and GHDL; `sim/run_tests.py` is the regression test (set `ROMS` and `DISKS` to your folders) |

## Credits

- [MiSTer template](https://github.com/MiSTer-devel/Template_MiSTer) by Alexey Melnikov (Sorgelig) and contributors
- T80 processor by Daniel Wallner, MikeJ and Sorgelig
- Tape player (`tape.sv`, `tzxplayer.vhd`) from the ZX Spectrum core, by Sorgelig and contributors
- uPD765 floppy controller by Gyorgy Szombathelyi, from the ZX Spectrum core
- Hardware reference: [codepainters/e800j](https://github.com/codepainters/e800j) and the MAME driver
- 4x6 font: X.Org misc-fixed, public domain
- The Elwro 800 Junior itself: the team of the Poznań University of Technology and the Elwro works ([history](docs/HISTORY.md))

## License

GPL-3.0 or later, see [LICENSE](LICENSE). Some parts carry their own notices. The first release (2026-12-25) was published under GPL-2.0
or later.

The terminal font is the Terminus Font 4.20, (C) 2006 Dimitar Toshkov Zhekov (GPL-2.0 or later). `junet/bin/fujinet.tar.gz` is [FujiNet](https://github.com/FujiNetWIFI/fujinet-firmware)
(GPL-3.0); its license, source revision and build file are in the archive.
