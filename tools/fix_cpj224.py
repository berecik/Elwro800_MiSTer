#!/usr/bin/env python3
# fix_cpj224.py IN_FOLDER OUT_FOLDER: makes GSJ.COM and NOGSJ.COM work in CP/J 2.24 as well as in 2.23.
# The originals look for the last resident module on page C0 (2.24 has it on page BE, so they search forever), and GSJ loads below B800.
# The other fixed addresses of 2.23 (BIOS table, colors) are served by the start disk of 2.24, see make_network.py.
# A small routine now checks the BIOS page at address 2. In 2.24 (CD) it changes those bytes in memory before the program starts.
# In 2.23 nothing changes.
import os, sys

BIOS_224 = 0xCD
# program: (address of the routine, end of the free space, [(address, bytes for 2.23, bytes for 2.24)])
FIX = {
    "GSJ.COM": (
        0x0380,
        0x0400,
        [(0x0108, "C0", "BE"), (0x012A, "C0", "BE"), (0x012E, "B8", "B6"), (0x017C, "C0", "BE")],
    ),
    "NOGSJ.COM": (0x01C0, 0x0200, [(0x0105, "C0", "BE")]),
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
    if at + len(code) > end:
        sys.exit(name + ": the routine is too long")
    d[at - 0x100 : at - 0x100 + len(code)] = code
    d[:3] = b"\xc3" + word(at)
    return bytes(d)


if __name__ == "__main__":
    if len(sys.argv) != 3:
        sys.exit("uzycie: fix_cpj224.py KATALOG_WE KATALOG_WY")
    os.makedirs(sys.argv[2], exist_ok=True)
    for n in FIX:
        open(os.path.join(sys.argv[2], n), "wb").write(fix(n, open(os.path.join(sys.argv[1], n), "rb").read()))
        print(n)
