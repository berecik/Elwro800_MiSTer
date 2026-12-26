# cpj.py image.dsk [folder]: lists or extracts the files of a CP/J 720K disk (EDSK, 80x2x9x512, 2K blocks)
import sys, os, re

d = open(sys.argv[1], "rb").read()
if len(d) == 737280:
    d = None
    T0 = open(sys.argv[1], "rb").read()
if d is None:
    T = [T0[i * 4608 : (i + 1) * 4608] for i in range(160)]
    ext = n = 0
else:
    ext = d[:8] == b"EXTENDED"
    T = []
    o = 256
    n = d[0x30] * d[0x31]
for i in range(n):
    sz = d[0x34 + i] * 256 if ext else d[0x32] | d[0x33] << 8
    if not sz:
        T.append(b"")
        continue
    t = d[o : o + sz]
    S = {}
    p = 256
    for k in range(t[0x15]):
        q = 0x18 + 8 * k
        l = (t[q + 6] | t[q + 7] << 8) if ext else 128 << t[q + 3]
        S[t[q + 2] & 0x3F] = t[p : p + l]
        p += l
    T.append(b"".join(S[k] for k in sorted(S)))
    o += sz
best = None


def entries(img, size):
    W = []
    for k in range(0, size, 32):
        e = img[k : k + 32]
        if len(e) < 32:
            break
        if e[0] == 0xE5:
            continue
        if e[0] > 31 or not re.fullmatch(rb"[!-~ ]{11}", bytes(b & 127 for b in e[1:12])):
            return None if k < 256 else W
        W.append(e)
    return W


for layout in ("na przemian", "strona 0 potem 1"):
    R = T if layout == "na przemian" else T[0::2] + T[1::2]
    for off in range(0, 9):
        img = b"".join(R[off:])
        W = entries(img, 8192)
        if W and (best is None or len(W) > len(best[3])):
            best = (layout, off, img, W)
if not best:
    sys.exit("nie znalazlem katalogu")
layout, off, img, W = best
print("uklad:", layout, "sciezki systemowe:", off, "wpisow:", len(W))
P = {}
for e in W:
    nm = bytes(b & 127 for b in e[1:12]).decode()
    f = (e[0], nm[:8].strip() + "." + nm[8:].strip())
    bl = [e[i] | e[i + 1] << 8 for i in range(16, 32, 2)]
    P.setdefault(f, []).append((e[12] + 32 * e[14], e[15], bl))
for f in sorted(P):
    b = bytearray()
    for ex, rc, bl in sorted(P[f]):
        c = b"".join(img[x * 2048 : (x + 1) * 2048] for x in bl if x)
        b += c[: ((ex & 0) + rc) * 128] if len(P[f]) == 1 else c[: max(rc * 128, 0)] if len(c) <= rc * 128 + 2047 else c
    print(f[0], f[1], len(b))
    if len(sys.argv) > 2:
        os.makedirs(sys.argv[2], exist_ok=True)
        open(os.path.join(sys.argv[2], ("%d_" % f[0] if f[0] else "") + f[1].replace("/", "_")), "wb").write(b)
