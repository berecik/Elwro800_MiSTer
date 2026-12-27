; TERM.COM: moves the CP/J console to a terminal program on another computer (telnet), through the ports A4-A5 of the core.
;   TERM     keys and text go through the terminal; the Elwro keyboard still works
;   TERM 2   the text is also shown on the Elwro screen (slower)
;   TERM 0   back to the Elwro screen
; A small routine stays in memory above the CP/J screen and replaces CONST, CONIN and CONOUT in the BIOS table.
; Build: junet/build_spec.sh
	.area	CODE (ABS)
	.org	0x100
DATA	=	0xA4
STATUS	=	0xA5
RES	=	0xFE00	; not used by CP/J 2.23, 2.24 and the disk ROM (FC00-FDFF is: tables and a buffer of the ROM; the stacks end above FF00)
OLD224	=	0xCE00	; in CP/J 2.24 the start disk keeps a copy of the BIOS table here, at its place in 2.23
	ld	hl,#0x80
	ld	b,(hl)
	ld	c,#'1
	inc	b
arg:	inc	hl
	dec	b
	jr	z,arg_ok
	ld	a,(hl)
	cp	#0x20
	jr	z,arg
	ld	c,a
arg_ok:	ld	a,c
	ld	(mode),a
	in	a,(STATUS)
	and	#0x7E
	cp	#0x52
	ld	de,#t_core
	jp	nz,print
	; already in memory?
	ld	hl,#RES
	ld	de,#image
	ld	b,#4
sign:	ld	a,(de)
	cp	(hl)
	jr	nz,fresh
	inc	hl
	inc	de
	djnz	sign
	call	restore
fresh:	ld	a,(mode)
	cp	#'0
	jr	nz,on
	xor	a
	out	(STATUS),a
	ld	de,#t_off
	jp	print
on:	ld	a,#1
	out	(STATUS),a
	; junetd answers with a text, which ends with 0: the address of the terminal
	ld	de,#0
	ld	bc,#0
wait:	in	a,(STATUS)
	rlca
	jr	c,answer
	dec	bc
	ld	a,b
	or	c
	jr	nz,wait
	inc	d
	ld	a,d
	cp	#4		; about 2 seconds
	jr	c,wait
	xor	a
	out	(STATUS),a
	ld	de,#t_none
	jp	print
answer:	in	a,(DATA)
	or	a
	jr	z,install
	ld	e,a
	ld	c,#2
	call	5
	ld	de,#0
	ld	bc,#0
	jr	wait
install:
	ld	de,#t_on
	ld	c,#9
	call	5
	ld	hl,(1)		; BIOS table + 3
	inc	hl
	inc	hl
	inc	hl		; CONST
	push	hl
	ld	de,#o_const
	ld	bc,#9		; the three jumps
	ldir
	ld	hl,#image
	ld	de,#RES
	ld	bc,#image_end-image
	ldir
	ld	a,(mode)
	cp	#'2
	jr	z,both
	ld	a,#0xC9		; RET instead of the jump to the old CONOUT
	ld	(RES+o_conout-image),a
both:	pop	de
	ld	hl,#jumps
	call	table
	ret
; writes three jumps from HL to the BIOS table at DE, and to the copy of 2.24 if it is there
table:	push	hl
	ld	a,(2)
	cp	#0xCD
	ld	bc,#9
	jr	nz,one
	push	hl
	push	de
	ld	a,(OLD224)
	cp	#0xC3
	jr	nz,skip
	ld	de,#OLD224+6
	di
	ldir
skip:	pop	de
	pop	hl
	ld	bc,#9
one:	di
	ldir
	ei
	pop	hl
	ret
restore:
	ld	hl,(1)
	ld	de,#3
	add	hl,de
	ex	de,hl
	ld	hl,#RES+o_const-image
	push	de
	ld	de,#saved
	ld	bc,#9
	ldir
	ld	a,#0xC3
	ld	(saved+6),a	; may have been changed to RET
	pop	de
	ld	hl,#saved
	jp	table
print:	ld	c,#9
	call	5
	ret
jumps:	jp	RES+n_const-image
	jp	RES+n_conin-image
	jp	RES+n_conout-image
; resident part, moved to RES: only relative jumps inside
image:	.ascii	'TRM1'
n_const:
	in	a,(STATUS)
	rlca
	jr	nc,o_const
	ld	a,#0xFF
	ret
n_conin:
	in	a,(STATUS)
	rlca
	jr	c,key
	call	RES+o_const-image
	or	a
	jr	z,n_conin
	jr	o_conin
key:	in	a,(DATA)
	ret
n_conout:
	in	a,(STATUS)
	rrca
	jr	c,n_conout
	ld	a,c
	out	(DATA),a
	jr	o_conout
o_const:
	jp	0
o_conin:
	jp	0
o_conout:
	jp	0
image_end:
mode:	.db	0
saved:	.ds	9
t_core:	.ascii	'Ten rdzen nie ma terminala albo jest wylaczony w menu.\r\n$'
t_none:	.ascii	'Program junetd nie odpowiada.\r\n$'
t_on:	.ascii	'TERM 0 = powrot na ekran Elwro.\r\n$'
t_off:	.ascii	'Konsola na ekranie Elwro.\r\n$'
