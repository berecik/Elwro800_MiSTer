// Klawiatura Elwro 800 Junior: 8 polrzedow Spectrum (rozszerzonych), rzad 8 (port 7F) i rzad 9 (port FB).
// Dwa uklady:
//   IBM PC (programisty, domyslny): znak taki jak na klawiszu, oba klawisze Shift jednakowe
//   oryginalny (maszynistki): klawisze wg polozenia, prawy Shift = SYMBOL SHIFT, polskie litery takze na bloku numerycznym
// W obu: prawy Alt + litera = polska litera, lewy Alt = SYMBOL SHIFT (ALT), Ctrl, Home = DIR,
// F1 = pomoc, w BASIC-u F2 = EDIT, F3/F4 = TRUE/INV VIDEO, F9 = GRAPHICS.
module klawiatura
(
	input             clk, reset,
	input      [10:0] ps2_key,        // [10] zmiana, [9] wcisniety, [8] rozszerzony, [7:0] kod
	input             oryg,           // uklad oryginalny
	input             cpj,            // pracuje CP/J (inne kody znakow przy cyfrach niz w BASIC-u)
	input             int_n,
	input      [15:0] a,
	input       [4:0] joy_r3, joy_r4, // joystick jako klawisze: rzad 1-5 i rzad 0,9,8,7,6
	output reg        pomoc,
	output reg  [7:0] dane            // bit 6 zawsze 1 (magnetofon)
);
reg [7:0] rzad[0:9];                      // klawisze wprost; Shift i Alt osobno
reg       stary, altgr, sh_l, sh_p, alt, f1, stary_u;
wire      w  = ps2_key[9];
wire [8:0] k = ps2_key[8:0];
integer   i;

// znak przetlumaczony: klawisz + wymagany SHIFT. Zmienia sie tylko na poczatku przerwania,
// zeby program czytajacy klawiature nigdy nie zobaczyl samego klawisza bez SHIFT-a (ani odwrotnie).
reg       tl_nowy, tl_trzyma, tl_wid, stary_int;
reg [8:0] tl_kod;
reg [7:0] tl, wid;                        // {CAPS, SYMBOL, rzad[2:0], bit[2:0]}

localparam BEZ = 2'b00, CS = 2'b10, SS = 2'b01;
wire [1:0] CY = cpj ? CS : SS;            // znaki nad cyframi
wire       shift = sh_l | sh_p;
reg  [8:0] t;                             // {jest, cel}
`define T(m, r, b) t = {1'b1, m, 3'(r), 3'(b)}
always @* begin
	t = 0;
	if (!cpj) case (k)
		'h006: `T(CS, 3, 0);      // F2 EDIT
		'h004: `T(CS, 3, 2);      // F3 TRUE VIDEO
		'h00C: `T(CS, 3, 3);      // F4 INV VIDEO
		'h001: `T(CS, 4, 1);      // F9 GRAPHICS
		default: ;
	endcase
	if (!oryg && !alt && shift) case (k)
		'h016: `T(CY, 3, 0);      // !
		'h01E: `T(BEZ, 3, 7);     // @
		'h026: `T(CY, 3, 2);      // #
		'h025: `T(CY, 3, 3);      // $
		'h02E: `T(CY, 3, 4);      // %
		'h036: `T(BEZ, 7, 7);     // ^
		'h03D: `T(CY, 4, 4);      // &
		'h03E: `T(CS, 0, 5);      // *
		'h046: `T(CY, 4, 2);      // (
		'h045: `T(CY, 4, 1);      // )
		'h04E: `T(CY, 4, 0);      // _
		'h055: `T(CS, 0, 7);      // +
		'h054: `T(CS, 1, 7);      // {
		'h05B: `T(CS, 4, 7);      // }
		'h05D: if (cpj) `T(CS, 7, 7);   // |
		'h04C: `T(BEZ, 0, 5);     // :
		'h052: `T(CY, 3, 1);      // "
		'h041: `T(CS, 2, 7);      // <
		'h049: `T(CS, 2, 5);      // >
		'h04A: `T(CS, 3, 5);      // ?
		'h00E: if (cpj) `T(SS, 7, 7);   // ~
		default: ;
	endcase
	else if (!oryg && !alt) case (k)
		'h055: `T(CS, 1, 5);      // =
		'h05D: `T(CS, 3, 7);      // odwrotny ukosnik
		'h052: `T(CY, 4, 3);      // '
		default: ;
	endcase
end
`undef T
wire modyf = k == 'h012 || k == 'h059 || k == 'h011 || k == 'h111 || k == 'h014 || k == 'h114;

always @* begin
	dane = 8'hFF;
	for (i = 0; i < 8; i = i + 1) if (!a[8 + i]) dane = dane & rzad[i];
	if (!a[8]  && (tl_wid ? wid[7] : sh_l | (sh_p & ~oryg))) dane[0] = 0;
	if (!a[15] && (tl_wid ? wid[6] : alt  | (sh_p &  oryg))) dane[1] = 0;
	if (tl_wid && !a[{1'b1, wid[5:3]}]) dane[wid[2:0]] = 0;
	if (!a[11]) dane[4:0] = dane[4:0] & ~joy_r3;
	if (!a[12]) dane[4:0] = dane[4:0] & ~joy_r4;
	if (!a[7]) dane = dane & rzad[8];
	if (a[7:0] == 8'hFB) dane = dane & rzad[9];
end

`define K(r, b) rzad[r][b] <= ~w
`define P(r, b, rp, bp) begin if (altgr && w) rzad[rp][bp] <= 0; else rzad[r][b] <= ~w; if (!w) rzad[rp][bp] <= 1; end
always @(posedge clk) begin
	stary <= ps2_key[10];
	stary_int <= int_n;
	if (stary_int && !int_n) begin
		if (tl_nowy) begin tl_wid <= 1; wid <= tl; tl_nowy <= 0; end
		else if (!tl_trzyma) tl_wid <= 0;
	end
	if (stary != ps2_key[10]) begin
		if (w && !modyf) begin
			tl_trzyma <= t[8];
			if (t[8]) begin
				tl <= t[7:0]; tl_kod <= k;
				if (!(tl_trzyma && tl_kod == k)) tl_nowy <= 1;       // nie przy powtarzaniu klawisza
			end
		end
		if (!w && k == tl_kod) tl_trzyma <= 0;
		if (!(w && t[8])) case (k)
		'h012: sh_l <= w;
		'h059: sh_p <= w;
		'h011: alt  <= w;
		'h111: altgr <= w;
		'h005: if (w && !f1) begin pomoc <= ~pomoc; end
		'h01A: `P(0,1, 9,7) 'h022: `P(0,2, 8,4) 'h021: `P(0,3, 9,5) 'h02A: `K(0,4);                    // Z(Z.) X(Z') C V
		'h055: if (oryg || alt || !w) `K(0,5);
		'h04C: `K(0,7);                                                                                // : ;
		'h01C: `P(1,0, 8,7) 'h01B: `P(1,1, 8,2) 'h023: `K(1,2);  'h02B: `K(1,3);  'h034: `K(1,4);      // A S D F G
		'h04E: `K(1,5);  'h054: `K(1,7);                                                               // - [
		'h015: `K(2,0);  'h01D: `K(2,1);  'h024: `P(2,2, 8,0) 'h02D: `K(2,3);  'h02C: `K(2,4);         // Q W E R T
		'h049: `K(2,5);  'h041: `K(2,7);                                                               // . ,
		'h016: `K(3,0);  'h01E: `K(3,1);  'h026: `K(3,2);  'h025: `K(3,3);  'h02E: `K(3,4);            // 1-5
		'h04A: `K(3,5);                                                                                // /
		'h05D: if (oryg || alt || !w) `K(3,7);                                                         // @
		'h045: `K(4,0);  'h046: `K(4,1);  'h03E: `K(4,2);  'h03D: `K(4,3);  'h036: `K(4,4);            // 0-6
		'h171: `K(4,5);  'h05B: `K(4,7);                                                               // DEL ]
		'h04D: `K(5,0);  'h044: `P(5,1, 8,1) 'h043: `K(5,2);  'h03C: `K(5,3);  'h035: `K(5,4);         // P O I U Y
		'h076: `K(5,5);  'h066: `K(5,7);                                                               // ESC BS
		'h05A, 'h15A: `K(6,0);  'h04B: `P(6,1, 8,3) 'h042: `K(6,2);  'h03B: `K(6,3);  'h033: `K(6,4);  // ENTER L K J H
		'h00D: `K(6,5);  'h058: `K(6,7);                                                               // TAB SHIFT LOCK
		'h029: `K(7,0);  'h03A: `K(7,2);  'h031: `P(7,3, 8,5) 'h032: `K(7,4);                          // SP M N B
		'h014, 'h114: `K(7,5);
		'h00E: if (oryg || alt || !w) `K(7,7);                                                         // CTRL ^
		'h16C: `K(9,0);  'h172: `K(9,1);  'h175: `K(9,2);  'h174: `K(9,3);  'h16B: `K(9,4);            // DIR, strzalki
		// blok numeryczny: cyfry, a w ukladzie oryginalnym osobne klawisze polskich liter
		'h070: if (oryg) `K(8,0); else `K(4,0);
		'h069: if (oryg) `K(8,1); else `K(3,0);
		'h072: if (oryg) `K(8,2); else `K(3,1);
		'h07A: if (oryg) `K(8,3); else `K(3,2);
		'h06B: if (oryg) `K(8,4); else `K(3,3);
		'h073: if (oryg) `K(8,5); else `K(3,4);
		'h074: if (oryg) `K(8,7); else `K(4,4);
		'h06C: if (oryg) `K(9,5); else `K(4,3);
		'h075: if (oryg) `K(9,7); else `K(4,2);
		'h07D: `K(4,1);
		'h071: `K(2,5);
		'h07B: `K(1,5);
		'h14A: `K(3,5);
		default: ;
		endcase
		if (k == 'h005) f1 <= w;
	end
	stary_u <= oryg;
	if (reset || stary_u != oryg) begin
		{altgr, sh_l, sh_p, alt, f1, tl_nowy, tl_trzyma, tl_wid} <= 0;
		for (i = 0; i < 10; i = i + 1) rzad[i] <= 8'hFF;
	end
	if (reset) pomoc <= 0;
end
`undef K
`undef P
endmodule
