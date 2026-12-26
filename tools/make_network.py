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
    # DI; LD SP,0100; LD HL,0120; LD DE,address; LD BC,length; LDIR; JP start
    loader = (
        b"\xf3\x31"
        + w(0x100)
        + b"\x21"
        + w(0x120)
        + b"\x11"
        + w(address)
        + b"\x01"
        + w(len(s))
        + b"\xed\xb0\xc3"
        + w(start)
    )
    com = loader.ljust(32, b"\0") + bytes(s)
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
