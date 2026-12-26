#!/usr/bin/env python3
# fix_cpj224.py IN_FOLDER OUT_FOLDER: makes GSJ.COM, NOGSJ.COM and PASCAL.COM (those that are there) work in CP/J 2.24 as well as in 2.23.
# The originals contain fixed addresses of CP/J 2.23:
# - GSJ and NOGSJ look for the last resident module on page C0 (2.24 has it on page BE, so they search forever); GSJ also loads
#   below B800 and calls the 2.23 BIOS;
# - PASCAL calls the 2.23 BIOS when it starts and when it ends; in 2.24 the font is there, so leaving Pascal crashed the computer.
# A small routine now checks the BIOS page at address 2. In 2.24 (CD) it changes those bytes in memory before the program starts.
# In 2.23 nothing changes.
import os, sys

BIOS_224 = 0xCD
# program: (address of the routine, end of the free space, [(address, bytes for 2.23, bytes for 2.24)]); no end = added after the program
FIX = {
    "GSJ.COM": (
        0x0380,
        0x0400,
        [(0x0108, "C0", "BE"), (0x012A, "C0", "BE"), (0x012E, "B8", "B6"), (0x017C, "C0", "BE")]
        + [(a + 2, "CE", "CD") for a in (0x0BF1, 0x0C5A, 0x0C5F, 0x0C64, 0x0C69, 0x0C70)]  # CALL CONOUT
        + [(a + 2, "D0", "CF") for a in (0x0A08, 0x0EAA)],  # screen color
    ),
    "NOGSJ.COM": (0x01C0, 0x0200, [(0x0105, "C0", "BE")]),
    "PASCAL.COM": (
        0x7A00,
        None,
        # CALL CONOUT; the end of the program: JP 0 without reading track 0 first
        [(0x010A, "CE", "CD"), (0x71CA, "0E00CD", "C30000")],
    ),
}


def fix(name, data):
    d = bytearray(data)
    at, end, places = FIX[name]
    word = lambda x: x.to_bytes(2, "little")
    body = b""
    for a, old, new in places:
        old, new = bytes.fromhex(old), bytes.fromhex(new)
        if d[a - 0x100 : a - 0x100 + len(old)] != old:
            sys.exit("%s: unexpected bytes at %04X" % (name, a))
        for i, x in enumerate(new):
            body += b"\x3e" + bytes([x]) + b"\x32" + word(a + i)  # LD A,x; LD (a),A
    code = b"\x3a\x02\x00\xfe" + bytes([BIOS_224]) + b"\x20" + bytes([len(body)]) + body  # LD A,(2); CP CD; JR NZ
    # put back the first instruction and start the program
    code += b"\x21" + bytes(d[:2]) + b"\x22\x00\x01\x3e" + bytes(d[2:3]) + b"\x32\x02\x01\xc3\x00\x01"
    if end is None:
        if len(d) != at - 0x100:
            sys.exit(name + ": unexpected length")
        d += bytes(-len(code) % 128 + len(code))
    elif at + len(code) > end:
        sys.exit(name + ": the routine is too long")
    d[at - 0x100 : at - 0x100 + len(code)] = code
    d[:3] = b"\xc3" + word(at)
    return bytes(d)


if __name__ == "__main__":
    if len(sys.argv) != 3:
        sys.exit("uzycie: fix_cpj224.py KATALOG_WE KATALOG_WY")
    os.makedirs(sys.argv[2], exist_ok=True)
    for n in FIX:
        if not os.path.exists(os.path.join(sys.argv[1], n)):
            continue
        open(os.path.join(sys.argv[2], n), "wb").write(fix(n, open(os.path.join(sys.argv[1], n), "rb").read()))
        print(n)
