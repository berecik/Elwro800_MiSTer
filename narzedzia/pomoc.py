#!/usr/bin/env python3
# pomoc.py: robi rtl/pomoc_tekst.hex i rtl/pomoc_font.hex (ekrany pomocy pod F1).
# Strona 0: klawiatura BASIC-a, z tablic w roms/boot.rom. Strona 1: pomoc/cpj.txt ({0}-{5} = kolor).
import os
P=os.path.dirname(os.path.dirname(os.path.abspath(__file__))); W,H=88,36
BIALY,ZOLTY,ZIELONY,CZERWONY,BLEKIT,SZARY=range(6)
def strona(): return [[(' ',0)]*W for _ in range(H)]
def pisz(s,x,y,t,k):
    for c in t:
        assert x<W and y<H,(t,x,y); s[y][x]=(c,k); x+=1
def basic():
    d=open(P+'/roms/boot.rom','rb').read(); T=[]; w=''
    for c in d[0x96:0x205]:
        w+=chr(c&127)
        if c&128: T.append(w); w=''
    n=lambda c: T[c-0xA5] if c>=0xA5 else '©' if c==0x7F else chr(c)
    s=strona(); pisz(s,1,1,'Klawiatura BASIC-a',BLEKIT); pisz(s,71,1,'F1 zamyka pomoc',SZARY)
    F={'1':'F2 EDIT','3':'F3 TRUE','4':'F4 INV','9':'F9 GRAPH','0':'Backsp.'}
    for r,(rzad,y) in enumerate((('1234567890',3),('QWERTYUIOP',10),('ASDFGHJKL⏎',17),('⇧ZXCVBNM^ ',24))):
        for i,k in enumerate(rzad):
            x=int(i*8.8)+1
            if k in '⏎⇧^ ': pisz(s,x,y+2,{'⏎':'Enter','⇧':'Shift','^':'Alt',' ':'Spacja'}[k],SZARY); continue
            if k.isdigit():
                j=int(k); e,es,ss=None,n(d[0x284+j]),"_!\"#$%&'()"[j]; kw=F.get(k,''); kol=BLEKIT
            else:
                j=ord(k)-65; e,es,ss=n(d[0x22C+j]),n(d[0x246+j]),n(d[0x26A+j]); kw=n(ord(k)+0xA5)[:8]; kol=BIALY
            if e: pisz(s,x,y,e,ZIELONY)
            pisz(s,x,y+1,es,CZERWONY); pisz(s,x,y+2,k,BLEKIT); pisz(s,x+2,y+2,ss,ZOLTY); pisz(s,x,y+3,kw,kol)
    pisz(s,1,30,'Biały:',BIALY);        pisz(s,8,30,'sam klawisz na początku polecenia (kursor K)',SZARY)
    pisz(s,1,31,'Żółty:',ZOLTY);        pisz(s,8,31,'lewy Alt + klawisz',SZARY)
    pisz(s,1,32,'Zielony:',ZIELONY);    pisz(s,10,32,'Ctrl, potem klawisz',SZARY)
    pisz(s,1,33,'Czerwony:',CZERWONY);  pisz(s,11,33,'Ctrl, potem lewy Alt + klawisz.  Start CP/J: Ctrl, Alt+6, Enter',SZARY)
    pisz(s,1,34,'Znaki ! " # = ? i pozostałe: tak jak na klawiaturze IBM PC',SZARY)
    return s
def cpj():
    s=strona()
    for y,l in enumerate(open(P+'/pomoc/cpj.txt',encoding='utf8').read().split('\n')):
        x,k,i=1,0,0
        while i<len(l):
            if l[i]=='{' and l[i+2:i+3]=='}': k=int(l[i+1]); i+=3; continue
            pisz(s,x,y+1,l[i],k); x+=1; i+=1
    return s
S=[basic(),cpj()]
znaki=sorted({c for s in S for w in s for c,_ in w}); assert znaki[0]==' ' and len(znaki)<=128,len(znaki)
G={}; kod=None; bity=None
for l in open(P+'/pomoc/4x6.bdf',encoding='latin1'):
    a=l.split()
    if a[0]=='ENCODING': kod=int(a[1])
    elif a[0]=='BBX': bw,bh,bx,by=map(int,a[1:])
    elif a[0]=='BITMAP': bity=[]
    elif a[0]=='ENDCHAR':
        g=[0]*8; gora=1+5-(by+bh)            # linia pisma: 5 wierszy nad, 1 pod; wiersz 0 i 7 puste
        for i,b in enumerate(bity): g[gora+i]=(b>>4)>>bx
        G[kod]=g; bity=None
    elif bity is not None: bity.append(int(a[0],16))
with open(P+'/rtl/pomoc_font.hex','w') as f:
    for z in range(128): f.write(' '.join('%X'%(v&15) for v in (G[ord(znaki[z])] if z<len(znaki) else [0]*8))+'\n')
with open(P+'/rtl/pomoc_tekst.hex','w') as f:      # adres = strona, wiersz (6 bitow), kolumna (7 bitow)
    for s in S:
        for y in range(64): f.write(' '.join('%03X'%(s[y][x][1]<<7|znaki.index(s[y][x][0]) if y<H and x<W else 0) for x in range(128))+'\n')
print('znakow',len(znaki))
