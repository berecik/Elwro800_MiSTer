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
| JUNET school network | not yet |

## Installation

1. Copy [downloader_Elwro800_MiSTer.ini](downloader_Elwro800_MiSTer.ini) to the root of the SD card and run `downloader` or
   `update_all`: they install the core and later keep it up to date. Or copy the newest `releases/Elwro800_*.rbf` to
   `_Computer` yourself.
2. The ROMs are not included. Run `get_elwro800_roms` once from the MiSTer Scripts menu (the updater installs it; otherwise
   copy [get_elwro800_roms.sh](get_elwro800_roms.sh) to `Scripts`). It downloads the ROMs published by the
   [codepainters/e800j](https://github.com/codepainters/e800j) project, checks them and builds `games/Elwro800/boot.rom`.

To build it by hand, join three 8 KB ROMs in this order (`cat bas0 bas1 boot > boot.rom`, 24,576 bytes):

| Part | MD5 |
|---|---|
| BAS0 | `9aca06425387314abdf63bf5b3a32e75` |
| BAS1 | `de9cddc5dce922109f96b44fea680ce2` |
| BOOT | `fc7f9f4c0370315baa5d05172c26ded2`, or `a5e10e0991f9015f9471ddb28025595e` (shorter floppy delays) |

## Usage

- **CP/J:** mount a DSK image, press Ctrl, then Left Alt+6 (`CP/J` appears), then Enter. Keep the JUNET number at 2:
  with any other number CP/J waits for the network, which is not there yet.
- **Tape:** choose a TAP or TZX file (up to 256 KB) with `Wczytaj tasme`, then type `LOAD ""` in BASIC. TAP files load fast by
  default. Saving to tape and TZX blocks 18 and 19 are not supported.
- **Programs on disk:** `LOAD *"name"` in BASIC. `narzedzia/dysk.py` turns a folder into a CP/J disk image.
- **F1** shows or hides a transparent help screen: the BASIC keyboard, or the CP/J commands (in Polish).
- **Keyboard:** the default layout types what is printed on a PC keyboard, and Right Alt + letter gives Polish letters.
  The original layout can be chosen in the menu.
- Left Alt = SYMBOL SHIFT, Home = DIR. In BASIC: F2 = EDIT, F3/F4 = TRUE/INV VIDEO, F9 = GRAPHICS.

## Building

Quartus 17.0.2, project `Elwro800.qpf`, or `narzedzia/kompiluj.sh` with Docker. The simulator in `sim/` needs Verilator and GHDL.

## Credits

- [MiSTer template](https://github.com/MiSTer-devel/Template_MiSTer) by Alexey Melnikov (Sorgelig) and contributors
- T80 CPU by Daniel Wallner, MikeJ and Sorgelig
- Tape player (`tape.sv`, `tzxplayer.vhd`) from the ZX Spectrum core by Sorgelig and contributors
- uPD765 floppy controller by Gyorgy Szombathelyi, from the ZX Spectrum core
- Hardware reference: [codepainters/e800j](https://github.com/codepainters/e800j) and the MAME driver
- 4x6 font: X.Org misc-fixed, public domain

License: GPL-3.0 or later, see [LICENSE](LICENSE). Some parts carry their own notices. The first release (2026-12-25) was
published under GPL-2.0 or later.
