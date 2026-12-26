# dump_proms.py: prints the PROMs of the memory decoder, the I/O decoder and the video generator (source data for rtl/)
import os

R = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "roms", "")
io = open(R + "junior_io_prom.bin", "rb").read()
mem = open(R + "junior_mem_prom.bin", "rb").read()
tv = open(R + "tv_2716.e11", "rb").read()
print("PAMIEC (tryb = LS175 Q3..Q0; bity PROM aktywne zerem)")
last = {}
for m in range(8):
    o = []
    for a in range(64):
        v = mem[m << 6 | a]
        if o and o[-1][2] == v:
            o[-1][1] = a
        else:
            o.append([a, a, v])
    print(m, " ".join("%04X-%04X:%02X" % (a << 10, (b << 10) | 0x3FF, v) for a, b, v in o))
print("WE/WY (A0-A8)")
for b, n in enumerate(("FE klawiatura/ULA", "F7 pamiec", "8255", "FDC", "8251", "F1 silniki", "bit6", "bit7")):
    s = [a for a in range(512) if not io[a] >> b & 1]
    print(n, len(s), " ".join("%03X" % a for a in s[:24]))
print("TV 2716: wartosci", sorted({x for x in tv}))
for p in range(0, 2048, 256):
    r = []
    for i, x in enumerate(tv[p : p + 256]):
        if r and r[-1][1] == x:
            r[-1][2] = i
        else:
            r.append([i, x, i])
    print("%03X" % p, " ".join("%02X-%02X:%02X" % (a, c, x) for a, x, c in r)[:700])
