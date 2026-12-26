# compare.py mame.png core.ppm: compares the picture of the core with MAME (colors rounded, aligned to the logo)
import subprocess, sys


def rd(p):
    o = subprocess.run(["magick", p, "-depth", "8", "ppm:-"], capture_output=True).stdout
    h = o.split(b"\n", 3)
    w, _ = map(int, h[1].split())
    d = h[3]
    k = lambda v: 0 if v < 96 else 1 if v < 224 else 2
    return [
        [(k(d[i]), k(d[i + 1]), k(d[i + 2])) for i in range(3 * w * y, 3 * w * (y + 1), 3)]
        for y in range(len(d) // 3 // w)
    ]


def corner(o):
    t = o[0][0]
    return min(x for r in o for x, p in enumerate(r) if p != t), min(
        y for y, r in enumerate(o) if any(p != t for p in r)
    )


a, b = rd(sys.argv[1]), rd(sys.argv[2])
(ax, ay), (bx, by) = corner(a), corner(b)
ax, ay, bx, by = ax - 47 + 0, ay - 47, bx - 47, by - 47
R = [
    (x, y)
    for y in range(20, 260)
    for x in range(20, 330)
    if 0 <= y + ay < len(a) and 0 <= y + by < len(b) and a[y + ay][x + ax] != b[y + by][x + bx]
]
print("rozne punkty:", len(R), "z", 240 * 310)
if R:
    print("obszary (8x8, kolumna/wiersz):", sorted({(y // 8, x // 8) for x, y in R})[:40])
