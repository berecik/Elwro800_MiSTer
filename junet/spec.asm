; SPEC.COM: starts a ZX Spectrum program from a tape on the SD card (JUNET network, junetd program).
; It sends the command line to junetd (function 70h), prints the reply and, when its flag is 1, switches the computer
; to BASIC. junetd puts the tape into the tape deck, and the core itself runs LOAD "". Build: junet/build_spec.sh
; The same source with FUJI = 1 gives FUJI.COM (FujiNet servers, function 71h). Its flag 2 means "not ready yet":
; the program prints the text, waits and asks again (function 72h). Ctrl+C or Esc stops asking.
FUJI	=	0
	.area	CODE (ABS)
	.org	0x100
DATA	=	0xBE
CTRL	=	0xBF
	ld	sp,#0x3F00
	; frame: to 02, from 01, 0E, 0, 0, 70h, 64 characters, checksum
	ld	hl,#frame+6
	ld	b,#64
	xor	a
clear:	ld	(hl),a
	inc	hl
	djnz	clear
	ld	a,(0x80)
	or	a
	jr	z,send
	cp	#64
	jr	c,len_ok
	ld	a,#63
len_ok:	ld	c,a
	ld	b,#0
	ld	hl,#0x81
	ld	de,#frame+6
	ldir
send:	di
	ld	hl,#setup
	ld	bc,#0x700+CTRL	; 8251 mode: 8 bits, odd parity, sync characters 80 88
init:	ld	a,(hl)
	out	(c),a
	inc	hl
	djnz	init
	ld	de,#0
wait_bus:
	in	a,(CTRL)	; wait until the bus is free
	rlca
	jr	c,bus_ok
	dec	de
	ld	a,d
	or	e
	jr	nz,wait_bus
	jp	no_link
bus_ok:	ld	a,#0x31	; transmit
	out	(CTRL),a
	xor	a
	call	tx
	ld	hl,#frame
	ld	b,#70
	ld	c,#0
tx_loop:
	ld	a,(hl)
	inc	hl
	push	af
	add	a,c
	ld	c,a
	pop	af
	call	tx
	djnz	tx_loop
	ld	a,c
	neg
	call	tx
tx_wait:
	in	a,(CTRL)	; buffer empty, then the time of one character (576 clocks)
	rrca	; (TxE never comes: the 8251 keeps inserting sync characters)
	jr	nc,tx_wait
	ld	b,#60
tx_rest:
	djnz	tx_rest
	ld	a,#0x94	; receive: hunt for sync
	out	(CTRL),a
rx_sync:
	in	a,(CTRL)
	rlca
	jr	c,no_link	; bus free: nobody has answered
	rlca
	jr	nc,rx_sync
	ld	a,#0x14
	out	(CTRL),a
rx_zero:
	call	rx
	jr	c,no_link
	or	a
	jr	nz,rx_zero
	ld	c,a
	call	rx
	jr	c,no_link
	cp	#0x0F
	jr	nz,no_link
	call	rx
	jr	c,no_link
	ld	e,a
	call	rx
	jr	c,no_link
	ld	d,a
	ld	hl,#reply
rx_loop:
	call	rx
	jr	c,no_link
	ld	(hl),a
	inc	hl
	dec	de
	ld	a,d
	or	e
	jr	nz,rx_loop
	call	rx
	jr	c,no_link
	ld	a,c
	or	a
	jr	nz,no_link
	ei
	ld	de,#reply+1
	ld	c,#9
	call	5
	ld	a,(reply)
	dec	a
	.if	FUJI
	jr	z,start
	dec	a
	jp	nz,0
	ld	a,#0x72
	ld	(frame+5),a
	ld	b,#12		; about 0.25 s
pause:	push	bc
	ld	bc,#2800
pause1:	dec	bc
	ld	a,b
	or	c
	jr	nz,pause1
	pop	bc
	djnz	pause
	ld	e,#0xFF		; a key?
	ld	c,#6
	call	5
	cp	#3
	jp	z,0
	cp	#27
	jp	z,0
	jp	send
start:
	.else
	jp	nz,0
	.endif
	; switch to BASIC: the code must be in RAM that is visible in both modes
	di
	ld	hl,#stub
	ld	de,#0x8000
	ld	bc,#6
	ldir
	jp	0x8000
stub:	xor	a
	out	(0xF7),a
	jp	0
no_link:
	ei
	ld	de,#error
	ld	c,#9
	call	5
	jp	0
; sends A
tx:	push	af
tx1:	in	a,(CTRL)
	rrca
	jr	nc,tx1
	pop	af
	out	(DATA),a
	ret
; receives into A and adds it to checksum C; carry set: the sender has finished
rx:	in	a,(CTRL)
	bit	1,a
	jr	nz,rx_ok
	rlca
	jr	nc,rx
	ret
rx_ok:	in	a,(DATA)
	push	af
	add	a,c
	ld	c,a
	pop	af
	or	a
	ret
setup:	.db	0,0,0,0x40,0x1C,0x80,0x88
frame:	.db	2,1,0x0E,0,0,0x70+FUJI
	.ds	64
error:	.ascii	"Nie ma polaczenia z siecia (junetd)."
	.db	13,10,0x24
reply:
