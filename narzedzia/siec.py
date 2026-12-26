#!/usr/bin/env python3
# siec.py SYSTEM WZOR.dsk KATALOG: przygotowuje pliki sieci JUNET z oryginalnego systemu uczniowskiego CP/J.
# SYSTEM: SYSTEM.NET (CP/J 2.23, 10240 bajtow) albo PCSYSJA7.NET (CP/J 2.24, 11264) - wypakowac z dysku nauczyciela przez cpj.py.
# WZOR.dsk: dysk startowy CP/J (sciezki systemowe zostaja). W KATALOGu powstaja: system223.net / system224.net (do games/Elwro800/Siec)
# i "Siec - start CP-J 2.xx.dsk" (do games/Elwro800/Dyski).
import os,sys
import dysk
W={10240:('2.23',0xB800,0xCE00,0x1600),11264:('2.24',0xB600,0xCD00,0x1700)}   # wersja, adres, start, dlugosc CCP+BDOS
def main(a):
    if len(a)!=4: sys.exit('uzycie: siec.py SYSTEM.NET WZOR.dsk KATALOG')
    s=bytearray(open(a[1],'rb').read())
    if len(s) not in W or b'CP/J' not in s[:64]: sys.exit('to nie jest znany plik systemu CP/J: '+a[1])
    v,adr,start,ile=W[len(s)]; siec=bytes(s[:ile])
    if v=='2.23': s[0x27EE]=2                       # numer nauczyciela (DFEE): w pliku jest przypadkowy
    w=lambda x:x.to_bytes(2,'little')
    # DI; LD SP,0100; LD HL,0120; LD DE,adres; LD BC,dlugosc; LDIR; JP start
    lad=b'\xf3\x31'+w(0x100)+b'\x21'+w(0x120)+b'\x11'+w(adr)+b'\x01'+w(len(s))+b'\xed\xb0\xc3'+w(start)
    com=lad.ljust(32,b'\0')+bytes(s)
    d,_=dysk.zrob(a[2],[('AUTOEXECBAT',b'SIEC\r\n'),('SIEC    COM',com)])
    P=[('system'+v.replace('.','')+'.net',siec),(f'Siec - start CP-J {v}.dsk',d)]
    for n,_ in P:
        if os.path.exists(os.path.join(a[3],n)): sys.exit('plik juz istnieje: '+n)
    os.makedirs(a[3],exist_ok=True)
    for n,b in P: open(os.path.join(a[3],n),'wb').write(b); print(n,len(b))
main(sys.argv)
