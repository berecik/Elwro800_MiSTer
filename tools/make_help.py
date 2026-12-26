#!/usr/bin/env python3
# make_help.py: makes rtl/help_text.hex and rtl/help_font.hex (the help screens under F1).
# Page 0: BASIC keyboard, from the tables in roms/boot.rom. Page 1: help/cpj.txt ({0}-{5} = color).
import os

P = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
W, H = 88, 36
WHITE, YELLOW, GREEN, RED, BLUE, GREY = range(6)


def new_page():
    return [[(" ", 0)] * W for _ in range(H)]


def put(s, x, y, t, k):
    for c in t:
        assert x < W and y < H, (t, x, y)
        s[y][x] = (c, k)
        x += 1


def basic():
    d = open(P + "/roms/boot.rom", "rb").read()
    T = []
    w = ""
    for c in d[0x96:0x205]:
        w += chr(c & 127)
        if c & 128:
            T.append(w)
            w = ""
    n = lambda c: T[c - 0xA5] if c >= 0xA5 else "©" if c == 0x7F else chr(c)
    s = new_page()
    put(s, 1, 1, "Klawiatura BASIC-a", BLUE)
    put(s, 71, 1, "F1 zamyka pomoc", GREY)
    F = {"1": "F2 EDIT", "3": "F3 TRUE", "4": "F4 INV", "9": "F9 GRAPH", "0": "Backsp."}
    for r, (keys, y) in enumerate((("1234567890", 3), ("QWERTYUIOP", 10), ("ASDFGHJKL⏎", 17), ("⇧ZXCVBNM^ ", 24))):
        for i, k in enumerate(keys):
            x = int(i * 8.8) + 1
            if k in "⏎⇧^ ":
                put(s, x, y + 2, {"⏎": "Enter", "⇧": "Shift", "^": "Alt", " ": "Spacja"}[k], GREY)
                continue
            if k.isdigit():
                j = int(k)
                e, es, ss = None, n(d[0x284 + j]), "_!\"#$%&'()"[j]
                kw = F.get(k, "")
                color = BLUE
            else:
                j = ord(k) - 65
                e, es, ss = n(d[0x22C + j]), n(d[0x246 + j]), n(d[0x26A + j])
                kw = n(ord(k) + 0xA5)[:8]
                color = WHITE
            if e:
                put(s, x, y, e, GREEN)
            put(s, x, y + 1, es, RED)
            put(s, x, y + 2, k, BLUE)
            put(s, x + 2, y + 2, ss, YELLOW)
            put(s, x, y + 3, kw, color)
    put(s, 1, 30, "Biały:", WHITE)
    put(s, 8, 30, "sam klawisz na początku polecenia (kursor K)", GREY)
    put(s, 1, 31, "Żółty:", YELLOW)
    put(s, 8, 31, "lewy Alt + klawisz", GREY)
    put(s, 1, 32, "Zielony:", GREEN)
    put(s, 10, 32, "Ctrl, potem klawisz", GREY)
    put(s, 1, 33, "Czerwony:", RED)
    put(s, 11, 33, "Ctrl, potem lewy Alt + klawisz.  Start CP/J: Ctrl, Alt+6, Enter", GREY)
    put(s, 1, 34, 'Znaki ! " # = ? i pozostałe: tak jak na klawiaturze IBM PC', GREY)
    return s


def cpj():
    s = new_page()
    for y, l in enumerate(open(P + "/help/cpj.txt", encoding="utf8").read().split("\n")):
        x, k, i = 1, 0, 0
        while i < len(l):
            if l[i] == "{" and l[i + 2 : i + 3] == "}":
                k = int(l[i + 1])
                i += 3
                continue
            put(s, x, y + 1, l[i], k)
            x += 1
            i += 1
    return s


S = [basic(), cpj()]
charset = sorted({c for s in S for w in s for c, _ in w})
assert charset[0] == " " and len(charset) <= 128, len(charset)
G = {}
code = None
bitmap = None
for l in open(P + "/help/4x6.bdf", encoding="latin1"):
    a = l.split()
    if a[0] == "ENCODING":
        code = int(a[1])
    elif a[0] == "BBX":
        bw, bh, bx, by = map(int, a[1:])
    elif a[0] == "BITMAP":
        bitmap = []
    elif a[0] == "ENDCHAR":
        g = [0] * 8
        top = 1 + 5 - (by + bh)  # text line: 5 rows above, 1 below; rows 0 and 7 are empty
        for i, b in enumerate(bitmap):
            g[top + i] = (b >> 4) >> bx
        G[code] = g
        bitmap = None
    elif bitmap is not None:
        bitmap.append(int(a[0], 16))
with open(P + "/rtl/help_font.hex", "w") as f:
    for z in range(128):
        f.write(" ".join("%X" % (v & 15) for v in (G[ord(charset[z])] if z < len(charset) else [0] * 8)) + "\n")
with open(P + "/rtl/help_text.hex", "w") as f:  # address = page, row (6 bits), column (7 bits)
    for s in S:
        for y in range(64):
            f.write(
                " ".join(
                    "%03X" % (s[y][x][1] << 7 | charset.index(s[y][x][0]) if y < H and x < W else 0) for x in range(128)
                )
                + "\n"
            )
print("znakow", len(charset))
