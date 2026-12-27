# Elwro 800 Senior: plan

[Po polsku](SENIOR.pl.md) · [Project plan](PLAN.md)

One core, two computers, chosen in the core menu:

| | Elwro 800 Junior | Elwro 800 Senior |
|---|---|---|
| What it is | the original computer; the only additions are JUNET, FujiNet and the terminal | a computer that never existed: a CP/M development machine and a full ZX Spectrum |
| Memory | 64 KB | 4 MB, usable from BASIC, Spectrum programs and CP/M |
| CP/M | CP/J 2.23 and 2.24 | CP/J and CP/M 3.1 with banked memory |
| CP/M text | 64x24 on the graphics screen | 80x25 drawn by hardware, and a terminal over the network |
| Spectrum | the programs that run on the Elwro ROM | 48K, 128K and +3 with their own ROMs and timing |
| Sound | beeper | beeper, two AY chips in stereo, SAA1099 as in the SAM Coupé |
| Network | JUNET, FujiNet for CP/J, the `TERM` terminal | the same, and the FujiNet card for the Spectrum |
| Processor | 3.5 MHz | 3.5, 7, 14 or 28 MHz |

Rule: features of steps 2-8 do not change the Junior, and the Junior must pass all tests of `sim/run_tests.py` after each step.

## Memory

- The FPGA has room for the 128 KB of a Spectrum 128 in fast block memory once the tape buffer (256 KB) moves to the MiSTer's DDR3. These pages
  keep exact Spectrum timing.
- The rest of the 4 MB is in DDR3 behind a small cache. An access that misses the cache makes the processor wait. No SDRAM module is needed.
- 16 KB pages, 256 of them. Port 7FFD (and 1FFD of the +3) works as on the Spectrum. Four new ports, A8-AB, choose the page for each
  quarter of the address space, for CP/M and for new programs.

## CP/M 3.1

- Banked version: about 60 KB free for programs, large disks, dates of files, disk buffers in the extra memory.
- Drives: floppies, disk images up to 512 MB, a RAM disk, and the JUNET folders.
- Console: the 80x25 screen or the network terminal, with VT52 codes on both.
- Development set: C, assemblers, Pascal, Forth and others on a ready disk. Only programs whose licence allows it go into the public repository.

## Spectrum

- The picture and memory timing, sound chips, +3 disk and memory card support can be taken from the MiSTer ZX Spectrum core (GPL).
- FujiNet for the Spectrum is a card with its own ROM in the lowest 16 KB. The card's service program runs on the MiSTer, beside `junetd`.

## Steps

| Step | What | Check |
|---|---|---|
| 1 | FujiNet ports for CP/M programs and the CP/J terminal (`TERM`) | programs built with `fujinet-lib`; both CP/J versions |
| 2 | Tape buffer in DDR3 | all tape tests, `SPEC` |
| 3 | Machine switch; 128 KB paging, 48K/128K ROMs and timing; two AY and SAA1099 | memory and timing test programs, 128K games |
| 4 | 4 MB and ports A8-AB | memory test from BASIC and CP/M |
| 5 | The 80x25 screen of `TERM` as the console of CP/M 3.1, faster processor | CP/M programs set up for 80 columns |
| 6 | CP/M 3.1 with large disks and a RAM disk | compiling a program with each language |
| 7 | FujiNet card for the Spectrum | the programs from the FujiNet project |
| 8 | +3 disks and memory card | +3DOS, esxDOS |

Step 1 belongs to both computers and stays in the Junior. The menu option "FujiNet and terminal" switches its ports off.
