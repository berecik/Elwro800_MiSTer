# Hardware of the Elwro 800 Junior

[Po polsku](HARDWARE.pl.md) · [Back to the README](../README.md)

How the machine is built and how the core reproduces it. Sources: Elwro's technical description (volume I), the
[codepainters/e800j](https://github.com/codepainters/e800j) schematics, PROM dumps (printed by `tools/dump_proms.py`), and the MAME driver.

| Part | Details | In the core |
|---|---|---|
| Processor | Z80 (U880D) at 3.5 MHz, 14 MHz main clock | T80, no wait states during the picture |
| Memory | 64 KB RAM; 24 KB ROM: BAS0, BAS1, BOOT, 8 KB each | FPGA block memory, no SDRAM module needed |
| Picture | as on the ZX Spectrum: 256x192, 16 colors, 15,625 Hz | `rtl/video.sv` |
| Sound | beeper (port FE) | mono on both channels |
| Tape | connector for a cassette recorder | TAP and TZX files, reading only |
| Floppy | i8272 / uPD765, 2 drives, 720 KB: 80 tracks, 2 sides, 9 sectors of 512 bytes | DSK images; formatting clears the sectors, but cannot change their layout |
| Network | 8251A (JUNET), plus a simple Spectrum-compatible network | JUNET only, see [JUNET.md](JUNET.md) |
| Other | 8255: Kempston joystick and Centronics printer | joystick; the printer is always ready, but the printout is lost |

## Memory (port F7)

Three signals choose the memory map: BOOT, F7Q1 and RELOC (RELOK in the original documents).

| RELOC | F7Q1 | BOOT | 0000-1FFF | 2000-3FFF | Screen |
|---|---|---|---|---|---|
| 0 | 0 | 0 | BAS0 | BAS1 | 4000 |
| 0 | 0 | 1 | BOOT | RAM | 4000 |
| 0 | 1 | 0 | BAS0 | RAM | 4000 |
| 0 | 1 | 1 | BOOT | BAS1 | 4000 |
| 1 | 0 | 0 | BAS0 | BAS1 | E000 |
| 1 | 0 | 1 | BOOT | RAM | E000 |
| 1 | 1 | 0 | RAM | RAM | E000 (CP/J at work) |
| 1 | 1 | 1 | BOOT | BAS1 | E000 |

With RAM everywhere, an opcode fetch from 0066 returns DF (RST 18), because CP/J keeps its FCB at 005C-007F. A fourth signal (NR)
replaces the keyboard with the computer's network number.

The decoders in `rtl/maps.sv` are checked against the original PROMs for every address and mode.

## Ports

| Port | Device |
|---|---|
| FE, FB, 7F | keyboard (9 rows and an extra one through FB), border, beeper, tape |
| F7 | memory map |
| 1F, DC-DF | 8255: joystick, printer |
| EE, EF | floppy controller: status, data |
| F1 | drive motors (they keep turning for 4.8 s after switching off), TC and controller reset |
| BE, BF | 8251: data, control |

## What differs from a ZX Spectrum

- The processor is never held up by the picture, so programs that count clock cycles for border or color effects may look different.
- The Spectrum ROM has an unused area full of FFh bytes (386Eh-3CFFh), and many programs keep their interrupt table there. The Elwro has its
  own code in that place, so such programs fail on the real computer. The core returns FFh there, but only while the processor reads an
  interrupt vector. The menu option `Spectrum interrupts` turns this off.
- There is no 128K memory and no AY sound chip.
- There are no Timex graphics modes. The 64 columns of CP/J are drawn in software with a 4x8 font.
- Extra keys send Polish letters and commands, and the ROM knows disk commands.
