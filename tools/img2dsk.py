# img2dsk.py in.img out.dsk: raw 720K image (80x2x9x512) -> EDSK, interleave 1,6,2,7,3,8,4,9,5 as on CP/J disks
import sys

d = open(sys.argv[1], "rb").read()
assert len(d) == 737280
K = [1, 6, 2, 7, 3, 8, 4, 9, 5]
h = (b"EXTENDED CPC DSK File\r\nDisk-Info\r\n" + b"elwro800      " + bytes([80, 2, 0, 0]) + bytes([19] * 160)).ljust(
    256, b"\0"
)
o = [h]
for i in range(160):
    c, s = i // 2, i % 2
    t = (
        b"Track-Info\r\n\0\0\0\0"
        + bytes([c, s, 0, 0, 2, 9, 0x2A, 0xE5])
        + b"".join(bytes([c, s, k, 2, 0, 0, 0, 2]) for k in K)
    ).ljust(256, b"\0")
    o.append(t + b"".join(d[(i * 9 + k - 1) * 512 : (i * 9 + k) * 512] for k in K))
open(sys.argv[2], "wb").write(b"".join(o))
