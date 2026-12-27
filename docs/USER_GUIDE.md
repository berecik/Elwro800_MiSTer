# Using the Elwro 800 Junior

[Po polsku](USER_GUIDE.pl.md) · [Back to the README](../README.md)

This guide assumes that the core and `boot.rom` are installed ([how to install](../README.md#installation)). The computer speaks
Polish: its messages are left as they were in 1986-1989. The core menu (F12) is in English.

- [First start](#first-start) · [Core menu](#core-menu) · [Keyboard](#keyboard) · [BASIC](#basic) · [Tapes](#tapes)
- [CP/J](#cpj) · [Programs on the system disk](#programs-on-the-system-disk) · [Joysticks](#joysticks) · [Problems](#problems)

## First start

Choose `Elwro800` in the MiSTer's Computer menu. The start screen shows the ELWRO logo, `64kB RAM`, `24kB ROM` and `wersja dyskowa`
(version with a disk controller). You are now in BASIC.

![Start screen](img/start.png)

The computer has two modes:

| Mode | What it is | How to get there |
|---|---|---|
| **BASIC** | behaves like a ZX Spectrum 48K, with extra disk commands | after power-on or Reset |
| **CP/J** | disk operating system, a relative of CP/M 2.2 | Ctrl, then Left Alt+6, then Enter |

To return from CP/J to BASIC, choose `Reset` in the core menu.

## Core menu

Press F12 to open it.

| Menu entry | Meaning |
|---|---|
| Floppy drive 1 / 2 | insert a floppy (DSK) in drive 1 / 2 |
| Load tape | insert a tape (TAP or TZX) |
| Tape: start/stop, previous block, next block | control the tape |
| Fast TAP loading | TAP tapes load at once, without waiting |
| Tape sound | whether the tape is heard |
| Load ROM | load another ROM file |
| Aspect ratio, Scandoubler Fx | how the picture looks |
| Keyboard | IBM PC (programmer's layout) or Original Elwro (Polish typist's layout) |
| Joystick 1 / 2 | Kempston, Sinclair 6-0, Sinclair 1-5, Cursor |
| Spectrum interrupts | many Spectrum demos need `Yes`; `No` is exactly like the real Elwro |
| JUNET number | network number: keep 1 for SD card folders |
| FujiNet and terminal | the added ports for FujiNet and `TERM`; `No` is exactly like the real Elwro |
| Terminal screen | what is shown after `TERM`: the 80x25 terminal, or the Elwro picture (for a 15 kHz television) |
| Reset | restart the computer |

Settings are kept if you save them in the MiSTer system menu.

## Keyboard

**F1 shows and hides a transparent help screen.** In BASIC it shows which keyword is on which key; in CP/J it lists the commands.

![Help screen under F1](img/help.png)

| PC key | Elwro key |
|---|---|
| Left Alt | SYMBOL SHIFT (ALT) |
| Ctrl | CTRL: in BASIC the extended mode, in CP/J the control key |
| Home | DIR |
| Right Alt + letter | Polish letter |
| F2 | EDIT (BASIC) |
| F3 / F4 | TRUE VIDEO / INV VIDEO (BASIC) |
| F9 | GRAPHICS (BASIC) |
| F1 | help screen (added by the core) |

The core has two layouts:

- **IBM PC** (default): each key types what is printed on a PC keyboard, including the numeric keypad.
- **Original:** keys are placed as on the Elwro, Right Shift is SYMBOL SHIFT, and the numeric keypad 0-8 types Ę Ó Ś Ł Ź Ń Ą Ć Ż.

## BASIC

It works like ZX Spectrum BASIC: with the **K** cursor a key gives a whole keyword (P = PRINT, J = LOAD, R = RUN), and with **L** it
gives letters. For example, `P`, then `1/3`, then Enter prints 0.33333333. Shift+Space stops a program.

| Color on the help screen | How to type it |
|---|---|
| White | the key alone at the start of a command (K cursor) |
| Yellow | Left Alt + key |
| Green | Ctrl, then the key |
| Red | Ctrl, then Left Alt + key |

### Disks in BASIC

Insert a DSK image in drive 1. A star after the command means the disk instead of the tape:

    SAVE *"name"        save the program
    LOAD *"name"        load a program (it starts if it was saved to start by itself)

The DIR command shows the disk's contents: press Ctrl, then Left Alt+9, then Enter. When a program asks about
sending to the network, answer `n`.

## Tapes

1. Choose a TAP or TZX file (up to 256 KB) with `Load tape`.
2. Type `LOAD ""`: press `J`, then `"` twice, then Enter.

TAP files load fast. If a program does not load, set `Fast TAP loading` to `No` and try again at normal speed. Saving to
tape and TZX blocks 18 and 19 are not supported. Programs for the ZX Spectrum 128 do not work.

If a Spectrum program stops or restarts the computer, check that `Spectrum interrupts` is set to `Yes`. A few programs cannot work,
because they use the letter shapes or other data from the original Spectrum ROM.

With the network installed there is a quicker way: [the SPEC command](JUNET.md#zx-spectrum-programs-spec).

## CP/J

1. Insert `CP-J 2.23 - system i narzedzia.dsk` in drive 1.
2. Press **Ctrl** and release it. Press **Left Alt+6**: `CP/J` appears on the screen. Press **Enter**.
3. After a few seconds the `A>` prompt appears. `A:` is drive 1 and `B:` is drive 2. Type `dir` and press Enter.

![CP/J: the DIR command](img/dir.png)

| Command | What it does |
|---|---|
| `DIR`, `DIR *.COM` | lists files; `*` means any text, `?` any one character |
| `B:` | changes the current disk |
| `TYPE FILE.TXT` | shows a text file |
| `REN NEW=OLD` | renames a file |
| `ERA FILE` | deletes a file |
| `USER 1` | changes the user area (0-15) |
| `SAVE 4 FILE.COM` | saves 4 pages (256 bytes each) of memory |
| `NAME` | starts the program NAME.COM |

Ctrl+C returns to the system, Ctrl+S pauses and resumes output, and Ctrl+P switches the printer copy.
**After changing a floppy press Ctrl+C**, so that the system reads the new directory.

Copy with PIP: `PIP B:=A:*.TXT` copies all TXT files from A: to B:, and `PIP NEW.TXT=OLD.TXT` makes a copy on the same disk.

If the file `AUTOEXEC.BAT` is on A:, its commands run after CP/J starts from a floppy.

### Comfortable text screen and the internet

These need the network installed with `elwro800_network` from the Scripts menu ([JUNET and TERM](JUNET.md), [FujiNet](FUJINET.md)).

| Command | What it does |
|---|---|
| `TERM`, `TERM 0` | a large 80x25 text screen in 16 colors, and back; F11 switches the picture |
| `FUJI` | finds, downloads and starts Spectrum programs from FujiNet (TNFS) servers |
| `WEBGET` | shows a web page |
| `SPEC` | starts Spectrum programs from the SD card |

## Programs on the system disk

These are on `CP-J 2.23 - system i narzedzia.dsk`. Pascal, BASIC for CP/J and other programs by foreign companies are left out of the public
disk ([why](https://github.com/berecik/Elwro800_Software/blob/main/LEGAL.md)), although the core's help screen mentions some of them.

| Program | Use |
|---|---|
| PIP, STAT, XDIR, FK | copying, free space, extended directory, file manager |
| FORMAT, DISKCOPY, SYSGEN | formatting (**erases the disk**), copying a disk, copying the system |
| EDJ | text editor |
| MAC, LOAD | macro assembler; HEX to COM converter |
| SID, ZSID, DUMP | debuggers for 8080 and Z80; hexadecimal viewer |
| GSJ, GSJINST, GSJ.DOC | GSJ graphics system and its manual (in Polish) |
| MODE, PRINTER, SUBMIT, JUMP, REM | screen mode, printer choice, command files |
| JUNET, INSTAL, NUM, MESS, PRINT | the original network programs of the teacher's computer |
| CPJ223.HLP, RSX.HLP | original notes about CP/J 2.23 (in Polish); read them with `TYPE` |

Example, from source to program: `mac hello`, `load hello`, `hello` (with `HELLO.ASM` on the disk).

`BACKUP` (not on the system disk) copies whole floppy disks. Its `A:` and `B:` always mean floppy drives 1 and 2, also in the network, where
`A:` and `B:` are folders. It skips empty sectors (filled with E5), so on a used disk
also switch on option 5 (format the target); without it the old contents stay in those places.

## Joysticks

Joystick 1 is a Kempston by default, and joystick 2 is a Sinclair (keys 6-0). Both can be changed in the menu. If a game does not react, try
another type here and in the game's own menu.

## Problems

| What you see | What to do |
|---|---|
| Black screen or no logo | `boot.rom` is missing: run `get_elwro800_roms` from Scripts |
| CP/J does not start | check that a **system** disk is in drive 1 and that the network number is 1; choose Reset and try again |
| CP/J hangs when starting from a `Siec - start` disk | the network is not running: run `elwro800_network` from Scripts |
| Typed letters are lost in CP/J | the computer was busy; wait for the prompt |
| A tape does not load | switch fast loading off; check that the program is not for the Spectrum 128 |
| `Tape file too big` | the tape file is over 256 KB |
| A program looks odd at the border or in color effects | timing differs from the ZX Spectrum, see [HARDWARE.md](HARDWARE.md#what-differs-from-a-zx-spectrum) |
