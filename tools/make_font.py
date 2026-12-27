#!/usr/bin/env python3
# make_font.py FONT.psfu.gz: 8x16 console font with a Unicode table -> rtl/term_font.hex and junet/term_font.h
# Used with Lat2-Terminus16 from the kbd package (Terminus Font 4.20, (C) 2006 Dimitar Toshkov Zhekov, GPL-2.0 or later).
import gzip, os, struct, sys

P = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
d = gzip.open(sys.argv[1]).read()
table = {}
if d[:2] == b"\x36\x04":  # PSF1
    mode, size = d[2], d[3]
    count, start = (512 if mode & 1 else 256), 4
    u = d[start + count * size :]
    glyph = 0
    skip = False
    for i in range(0, len(u) - 1, 2):
        c = struct.unpack_from("<H", u, i)[0]
        if c == 0xFFFF:
            glyph, skip = glyph + 1, False
        elif c == 0xFFFE:
            skip = True  # sequences are not used
        elif not skip:
            table.setdefault(c, glyph)
elif d[:4] == b"\x72\xb5\x4a\x86":  # PSF2: the table is in UTF-8, FF ends a glyph, FE starts sequences
    start, flags, count, size = struct.unpack_from("<4I", d, 8)
    for glyph, item in enumerate(d[start + count * size :].split(b"\xff")[:count]):
        for c in item.split(b"\xfe")[0].decode("utf-8"):
            table.setdefault(ord(c), glyph)
else:
    sys.exit("not a PSF font")
if size != 16:
    sys.exit("the font must be 8x16")
glyphs = [d[start + 16 * i : start + 16 * i + 16] for i in range(min(count, 256))]
table = {c: g for c, g in table.items() if g < 256}
with open(P + "/rtl/term_font.hex", "w") as f:
    for g in glyphs:
        f.write(" ".join("%02x" % b for b in g) + "\n")
with open(P + "/junet/term_font.h", "w") as f:
    f.write("// Made by tools/make_font.py: Unicode character and its number in rtl/term_font.hex, sorted.\n// Terminus Font 4.20, (C) 2006 Dimitar Toshkov Zhekov, GPL-2.0 or later.\n#pragma once\n#include <cstdint>\n")
    f.write("static const struct { uint16_t unicode; uint8_t glyph; } TERM_FONT[] = {\n")
    items = ["{ 0x%04X, %d }" % x for x in sorted(table.items())]
    for i in range(0, len(items), 8):
        f.write("\t" + ", ".join(items[i : i + 8]) + ",\n")
    f.write("};\n")
need = "ąćęłńóśżźĄĆĘŁŃÓŚŻŹ─│┌┐└┘├┤┬┴┼█▒"
print(count, "glyphs,", len(table), "characters; missing:", "".join(c for c in need if ord(c) not in table) or "-")
