#!/usr/bin/env python3
# make_network.py SYSTEM TEMPLATE.dsk FOLDER: prepares the JUNET network files from the original pupil system of CP/J.
# SYSTEM: SYSTEM.NET (CP/J 2.23, 10240 bytes) or PCSYSJA7.NET (CP/J 2.24, 11264), extracted from the teacher disk with cpj.py.
# TEMPLATE.dsk: a CP/J boot disk (its system tracks are kept). Files made in FOLDER: system223.net / system224.net (for games/Elwro800/Siec)
# and "Siec - start CP-J 2.xx.dsk" (for games/Elwro800/Dyski).
import os, sys
import make_disk

W = {
    10240: ("2.23", 0xB800, 0xCE00, 0x1600),
    11264: ("2.24", 0xB600, 0xCD00, 0x1700),
}  # version, address, start, length of CCP+BDOS


JUMPS, OLD_JUMPS, JUMPS_LENGTH = 0xCD00, 0xCE00, 0x33  # BIOS table of 2.24, its place in 2.23
MESSAGE, HOOK = 0xCF80, 0xCFB4  # the start message (needed once) makes room for the moved characters and the hook


def compatible(s, at):
    """Many programs call the BIOS of 2.23 at fixed addresses and write the screen colors to D077 and D078. In 2.24 those places hold
    13 characters of the font and a delay loop. This moves them away and puts the old table back. Returns the code that is run once,
    after the start message is printed; it is loaded at address 2D20 in low memory."""
    w = lambda x: x.to_bytes(2, "little")

    def patch(a, old, new):
        if s[at(a) : at(a) + len(old)] != old or len(old) != len(new):
            sys.exit("nieznana wersja systemu CP/J 2.24: %04X" % a)
        s[at(a) : at(a) + len(new)] = new

    colors = bytes(s[at(0xCF77) : at(0xCF79)])
    for a, op, color in (
        [(x, 0x3A, 0xCF77) for x in (0xD5A5, 0xD5E2, 0xD602, 0xD7CF, 0xD807)]
        + [(x, 0x3A, 0xCF78) for x in (0xD608, 0xDA59, 0xDA80)]
        + [(0xDA91, 0x32, 0xCF78)]
    ):
        patch(a, bytes([op]) + w(color), bytes([op]) + w(color + 0x100))
    # LD D,3; wait: CALL CF77; DEC D; JR NZ,wait; JR D079; NOP; colors
    patch(0xD06C, bytes.fromhex("160301ffff0b78b120fb1520f5"), bytes.fromhex("1603cd77cf1520fa180300") + colors)
    # LD BC,FFFF; loop: DEC BC; LD A,B; OR C; JR NZ,loop; RET
    delay = bytes.fromhex("01ffff0b78b120fbc9")
    # LD DE,CD74; ADD HL,DE; EX DE,HL (font address of character C, as in the original); LD A,C; SUB 23; CP 0D; JR NC,end; SET 7,E; INC D
    # end: JP D89F (this address is also called from elsewhere, for wide letters, so it must stay)
    hook = bytes.fromhex("1174cd19eb79d623fe0d3003cbfb14c39fd8")
    code_at = 0x120 + len(s)
    copy = lambda src, dst, n: b"\x21" + w(src) + b"\x11" + w(dst) + b"\x01" + w(n) + b"\xed\xb0"  # LDIR
    size = 59
    code = b"\xcd\xbc\xd2"  # print the message
    code += copy(OLD_JUMPS, MESSAGE, 0x34)
    code += copy(code_at + size, 0xCF77, len(delay))
    code += copy(code_at + size + len(delay), HOOK, len(hook))
    code += b"\x21\xc3" + w(HOOK)[:1] + b"\x22" + w(0xD89A) + b"\x3e" + w(HOOK)[1:] + b"\x32" + w(0xD89C)  # D89A: JP HOOK
    code += copy(JUMPS, OLD_JUMPS, JUMPS_LENGTH) + b"\xc9"
    if len(code) != size or s[at(0xD89A) : at(0xD89F)] != hook[:5] or HOOK + len(hook) > 0xCFC7:
        sys.exit("blad: kod zgodnosci z CP/J 2.23")
    patch(0xD033, b"\xcd\xbc\xd2", b"\xcd" + w(code_at))
    return code + delay + hook


def main(a):
    if len(a) != 4:
        sys.exit("uzycie: make_network.py SYSTEM.NET WZOR.dsk KATALOG")
    s = bytearray(open(a[1], "rb").read())
    if len(s) not in W or b"CP/J" not in s[:64]:
        sys.exit("to nie jest znany plik systemu CP/J: " + a[1])
    v, address, start, length = W[len(s)]
    system = bytes(s[:length])
    if v == "2.23":
        s[0x27EE] = 2  # teacher number (DFEE): random in the file
    w = lambda x: x.to_bytes(2, "little")
    once = b""
    if v == "2.24":
        # The BIOS keeps its "busy" flag at DFAE, but the CCP reads the list of resident modules (RSX) from the same address, so GSJ graphics
        # could not stay in memory. The flag moves to D00A: the zero in LD (0038),A of the cold start, which never runs again.
        at = lambda x: x - address
        if s[at(0xD008) : at(0xD00B)] != b"\x32\x38\x00":
            sys.exit("nieznana wersja systemu CP/J 2.24")
        for x in (0xD643, 0xD649, 0xD6D4, 0xD96F, 0xD976, 0xD9A2, 0xDCE1):
            if s[at(x) : at(x) + 2] != w(0xDFAE):
                sys.exit("nieznana wersja systemu CP/J 2.24")
            s[at(x) : at(x) + 2] = w(0xD00A)
        # Drive D: never started its motor: the BIOS works out the motor bit (AND 1; INC A) and then overwrites it with LD A,1.
        if s[at(0xD289) : at(0xD28E)] != bytes.fromhex("e6013c3e01"):
            sys.exit("nieznana wersja systemu CP/J 2.24")
        s[at(0xD28C) : at(0xD28E)] = b"\0\0"
        once = compatible(s, at)
    # DI; LD SP,0100; LD HL,0120; LD DE,address; LD BC,length; LDIR; JP start
    loader = b"\xf3\x31" + w(0x100) + b"\x21" + w(0x120) + b"\x11" + w(address) + b"\x01" + w(len(s)) + b"\xed\xb0\xc3" + w(start)
    com = loader.ljust(32, b"\0") + bytes(s) + once
    d, _ = make_disk.build(a[2], [("AUTOEXECBAT", b"SIEC\r\n"), ("SIEC    COM", com)])
    P = [("system" + v.replace(".", "") + ".net", system), (f"Siec - start CP-J {v}.dsk", d)]
    for n, _ in P:
        if os.path.exists(os.path.join(a[3], n)):
            sys.exit("plik juz istnieje: " + n)
    os.makedirs(a[3], exist_ok=True)
    for n, b in P:
        open(os.path.join(a[3], n), "wb").write(b)
        print(n, len(b))


main(sys.argv)
