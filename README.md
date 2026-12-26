# Elwro 800 Junior for MiSTer FPGA

[Opis po polsku](README.pl.md)

A core for the **Elwro 800 Junior**, a Polish school computer from 1986: a Z80 at 3.5 MHz, 64 KB of RAM, a ZX Spectrum
compatible BASIC, and the CP/J disk system (a CP/M 2.2 relative).

## Status (2026-12-26)

| Feature | State |
|---|---|
| BASIC, picture, keyboard | works |
| Two 720 KB floppy drives (DSK), CP/J 2.23 | boots, reads and writes files |
| Joysticks | Kempston, Sinclair and cursor modes |
| Beeper | pitch checked in simulation only |
| Tape (TAP/TZX) | loads on real hardware; tape sound and custom loaders not checked yet |
| JUNET school network | two SD card folders are the CP/J disks A: (read-only) and B: |
| ZX Spectrum tapes and snapshots from the network (`SPEC`) | they run on real hardware; the `SPEC` command itself checked in simulation only |

## Installation

1. Copy [downloader_Elwro800_MiSTer.ini](downloader_Elwro800_MiSTer.ini) to the root of the SD card and run `downloader` or
   `update_all`: they install the core and its scripts and keep them up to date. Or copy the newest `releases/Elwro800_*.rbf` to
   `_Computer` and [get_elwro800_roms.sh](get_elwro800_roms.sh) to `Scripts` yourself.
2. Run `get_elwro800_roms` once from the MiSTer Scripts menu. This repository contains no ROMs or disk images: the script downloads
   `boot.rom` and a CP/J system disk from [Elwro800_Software](https://github.com/berecik/Elwro800_Software) and checks them.
   Please read the legal notice there.
3. Optional: run `elwro800_network` for [SD card folders and the SPEC command](#sd-card-folders-over-junet).

To build it by hand, join three 8 KB ROMs in this order (`cat bas0 bas1 boot > boot.rom`, 24,576 bytes):

| Part | MD5 |
|---|---|
| BAS0 | `9aca06425387314abdf63bf5b3a32e75` |
| BAS1 | `de9cddc5dce922109f96b44fea680ce2` |
| BOOT | `fc7f9f4c0370315baa5d05172c26ded2`, or `a5e10e0991f9015f9471ddb28025595e` (shorter floppy delays) |

## Usage

- **CP/J:** mount a DSK image, press Ctrl, then Left Alt+6 (`CP/J` appears), then Enter. Keep the JUNET number at 1 (default).
- **Network folders:** see [SD card folders](#sd-card-folders-over-junet) below.
- **Tape:** choose a TAP or TZX file (up to 256 KB) with `Wczytaj tasme`, then type `LOAD ""` in BASIC. TAP files load fast by
  default. Saving to tape and TZX blocks 18 and 19 are not supported.
- **Programs on disk:** `LOAD *"name"` in BASIC. `tools/make_disk.py` turns a folder into a CP/J disk image.
- **F1** shows or hides a transparent help screen: the BASIC keyboard, or the CP/J commands (in Polish).
- **Keyboard:** the default layout types what is printed on a PC keyboard, and Right Alt + letter gives Polish letters.
  The original layout can be chosen in the menu.
- Left Alt = SYMBOL SHIFT, Home = DIR. In BASIC: F2 = EDIT, F3/F4 = TRUE/INV VIDEO, F9 = GRAPHICS.

## SD card folders over JUNET

The program `junetd` plays the teacher's computer of the JUNET school network. Two folders of the SD card become the CP/J disks
A: (`games/Elwro800/Siec/Dysk A`, read-only) and B: (`Siec/Dysk B`, read and write).

1. Run `elwro800_network` from the Scripts menu. It installs `junetd` and the CP/J pupil systems, adds one line to
   `/media/fat/linux/user-startup.sh`, and starts the watcher that runs `junetd` only while this core is loaded.
2. Mount `Dyski/Siec - start CP-J 2.23.dsk` (or 2.24), leave the JUNET number at 1 and start CP/J as usual.

CP/J 2.23 has GSJ graphics but no local drives; 2.24 has the floppies as C: and D:, but GSJ hangs in it.
Limits: about 700 KB and 256 entries per folder, 8.3 file names. Changed and deleted files are first copied to `Dysk B/.kopie`.

**`SPEC` starts ZX Spectrum programs** from `Siec/Tasmy` and `games/Spectrum` (with subfolders):

    A>SPEC MANIC MINER      searches; a single match starts at once
    A>SPEC 3                starts number 3 of the last list
    A>SPEC +                next page

It takes TAP and TZX tapes up to 256 KB and 48K SNA and Z80 snapshots. Programs for the Spectrum 128 do not work.
Use Reset in the core menu to return to CP/J. Details (in Polish): [docs/JUNET.md](docs/JUNET.md).

## Building

Quartus 17.0.2, project `Elwro800.qpf`, or `tools/compile.sh` with Docker. The simulator in `sim/` needs Verilator and GHDL.
`junet/build.sh` builds `junetd` for the MiSTer (static ARM program) and `junet/build_spec.sh` builds `SPEC.COM`, both with Docker;
`junet/bin/` has the ready files.

## Credits

- [MiSTer template](https://github.com/MiSTer-devel/Template_MiSTer) by Alexey Melnikov (Sorgelig) and contributors
- T80 CPU by Daniel Wallner, MikeJ and Sorgelig
- Tape player (`tape.sv`, `tzxplayer.vhd`) from the ZX Spectrum core by Sorgelig and contributors
- uPD765 floppy controller by Gyorgy Szombathelyi, from the ZX Spectrum core
- Hardware reference: [codepainters/e800j](https://github.com/codepainters/e800j) and the MAME driver
- 4x6 font: X.Org misc-fixed, public domain

License: GPL-3.0 or later, see [LICENSE](LICENSE). Some parts carry their own notices. The first release (2026-12-25) was
published under GPL-2.0 or later.
