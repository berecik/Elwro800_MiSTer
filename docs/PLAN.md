# Project plan

[Po polsku](PLAN.pl.md) · [Back to the README](../README.md)

State on 26 December 2026. "Works" means checked on a real MiSTer unless the table says otherwise.

| Stage | Goal | State |
|---|---|---|
| 0 | Reference: CP/J running in an emulator, network speed read from the schematics | done (54.7 kbit/s) |
| 1 | Simulation of the processor, memory, ports and picture | done; the start screen matches MAME |
| 2 | Picture, keyboard with Polish letters, joysticks, sound, help under F1 | works; sound checked only in simulation |
| 3 | TAP and TZX tapes, ZX Spectrum compatibility | tapes load, 388 demos checked on a real MiSTer; saving is missing |
| 4 | Floppy drives and CP/J | works: start, reading and writing (PIP) |
| 5 | JUNET, reading: CP/J starts over the network from SD card folders | works (CP/J 2.23 and 2.24) |
| 6 | JUNET, writing, and ZX Spectrum programs (`SPEC`) | works, snapshots included |
| 7 | Extras: 7/14 MHz, AY sound, Timex graphics, 804 Junior PC, printer to a file | not started; each would be off by default |
| 8 | Release: installation scripts, downloader database, documentation in two languages | done |
| 9 | FujiNet file servers in CP/J (`FUJI`) | works: lists, downloads, starting tapes |
| 10 | FujiNet for CP/M programs, 80x25 terminal (`TERM`) | works on the MiSTer: web pages, both CP/J versions, remote terminal |

A second computer in the same core, with 4 MB, CP/M 3.1 and full Spectrum compatibility: see the [Elwro 800 Senior plan](SENIOR.md).

Ideas for later: two MiSTers, or a MiSTer and an emulator, in one JUNET network over a LAN.

## Where the parts come from

| Part | Source |
|---|---|
| Framework | Template_MiSTer |
| Z80 (T80), uPD765, tape player | ZX-Spectrum_MiSTer (GPL), modified |
| Memory, ports, picture, keyboard, 8251 and the JUNET bridge | written for this core from the PROMs and schematics |
| `junetd`, `SPEC.COM`, tools and tests | written for this core |

## Known limits

- Effects that count clock cycles may look different from a ZX Spectrum.
- No tape saving, light pen or Spectrum-type network. The printer is only simulated as ready; its output is lost.
- CP/J 2.23 on the network has no local drives; 2.24 has them.
