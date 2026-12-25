#!/usr/bin/env python3
# tasma_test.py katalog: robi probna tasme test.tap i test.tzx (program BASIC, ktory wczytuje jeszcze blok CODE)
import sys
K=dict(PRINT=0xF5,LOAD=0xEF,CODE=0xAF,PEEK=0xBE)
def liczba(n): return str(n).encode()+bytes([14,0,0,n&255,n>>8,0])
def linia(n,b): b+=b'\r'; return bytes([n>>8,n&255,len(b)&255,len(b)>>8])+b
def blok(f,d):
    b=bytes([f])+d; x=0
    for v in b: x^=v
    return b+bytes([x])
def nagl(t,n,l,a,b): return blok(0,bytes([t])+n.ljust(10).encode()+l.to_bytes(2,'little')+a.to_bytes(2,'little')+b.to_bytes(2,'little'))
prog=(linia(10,bytes([K['PRINT']])+b'"Tasma dziala"')+linia(20,bytes([K['LOAD']])+b'""'+bytes([K['CODE']]))
     +linia(30,bytes([K['PRINT']])+b'"Suma: ";'+b'+'.join(bytes([K['PEEK']])+liczba(40000+i) for i in (0,1,99))))
kod=bytes((i*7+3)&255 for i in range(100))
B=[nagl(0,'test',len(prog),10,len(prog)),blok(255,prog),nagl(3,'kod',100,40000,32768),blok(255,kod)]
d=sys.argv[1]
open(d+'/test.tap','wb').write(b''.join(len(b).to_bytes(2,'little')+b for b in B))
tzx=b'ZXTape!\x1a\x01\x14'+b'\x30\x05Elwro'+b'\x10\xe8\x03'+len(B[0]).to_bytes(2,'little')+B[0]
b=B[1]; tzx+=b'\x11'+b''.join(v.to_bytes(2,'little') for v in (2168,667,735,855,1710,3223))+b'\x08'+(1000).to_bytes(2,'little')+len(b).to_bytes(3,'little')+b
for b in B[2:]: tzx+=b'\x10\xe8\x03'+len(b).to_bytes(2,'little')+b
open(d+'/test.tzx','wb').write(tzx)
print('oczekiwana suma',kod[0]+kod[1]+kod[99])
