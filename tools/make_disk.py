#!/usr/bin/env python3
# make_disk.py TEMPLATE.dsk FOLDER RESULT.dsk: makes a CP/J disk (80 tracks, 2 sides, 9x512) from the files in a folder.
# The layout and the system tracks come from TEMPLATE (its files are NOT copied), so a disk made from a system template also boots.
import os, re, sys

B = 2048
ENTRIES = 256
SYS_TRACKS = 2


def collect(folder):
    W = []
    for n in sorted(os.listdir(folder)):
        p = os.path.join(folder, n)
        if not os.path.isfile(p):
            continue
        m = re.fullmatch(r"([A-Z0-9$#@!%&'()\-_/+]{1,8})(?:\.([A-Z0-9$#@!%&'()\-_/+]{0,3}))?", n.upper())
        if not m:
            sys.exit("nazwa nie pasuje do 8.3: " + n)
        W.append((m[1].ljust(8) + (m[2] or "").ljust(3), open(p, "rb").read()))
    if len({n for n, _ in W}) != len(W):
        sys.exit("powtorzona nazwa")
    return W


def build(template, files):
    d = bytearray(open(template, "rb").read())
    ext = d[:8] == b"EXTENDED"
    o = 256
    S = []
    if (d[0x30], d[0x31]) != (80, 2):
        sys.exit("wzor nie ma 80 sciezek i 2 stron")
    for k in range(160):
        sz = d[0x34 + k] * 256 if ext else d[0x32] | d[0x33] << 8
        if d[o + 0x15] != 9:
            sys.exit("wzor nie ma 9 sektorow na sciezce")
        p = o + 256
        s = {}
        for q in range(9):
            s[d[o + 0x18 + 8 * q + 2] & 0x3F] = p + 512 * q
        S += [s[i] for i in sorted(s)]
        o += sz
    S = S[SYS_TRACKS * 9 :]
    count = len(S) * 512 // B
    data = bytearray(b"\xe5" * (count * B))
    bl = ENTRIES * 32 // B
    w = 0
    for n, b in files:
        ex = 0
        r = -(-len(b) // 128)
        b = b + b"\x1a" * (r * 128 - len(b))
        while ex == 0 or ex * 128 < r:
            rc = min(128, r - ex * 128)
            nb = -(-rc * 128 // B)
            if w >= ENTRIES:
                sys.exit("za duzo plikow")
            if bl + nb > count:
                sys.exit("brak miejsca")
            e = (
                bytes([0])
                + n.encode()
                + bytes([ex & 31, 0, ex >> 5, rc])
                + b"".join((bl + i).to_bytes(2, "little") for i in range(nb))
            )
            data[w * 32 : w * 32 + 32] = e.ljust(32, b"\0")
            c = b[ex * 16384 : ex * 16384 + rc * 128]
            data[bl * B : bl * B + len(c)] = c
            bl += nb
            w += 1
            ex += 1
    for i, p in enumerate(S[: len(data) // 512]):
        d[p : p + 512] = data[i * 512 : i * 512 + 512]
    return bytes(d), (count - bl) * B // 1024


if __name__ == "__main__":
    if len(sys.argv) != 4:
        sys.exit(__doc__ or "make_disk.py WZOR.dsk KATALOG WYNIK.dsk")
    if os.path.exists(sys.argv[3]):
        sys.exit("plik juz istnieje: " + sys.argv[3])
    P = collect(sys.argv[2])
    d, free_kb = build(sys.argv[1], P)
    open(sys.argv[3], "wb").write(d)
    print(sys.argv[3], len(P), "plikow, wolne", free_kb, "KB")
