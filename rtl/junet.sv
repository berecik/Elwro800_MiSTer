// Siec JUNET: 8251A w trybie synchronicznym i most do programu junetd (UART).
// Model bajtowy: lacze przesyla jeden znak w 576 taktach procesora (54,7 kbit/s, 9 bitow).
// Nadawane znaki wracaja do wlasnego odbiornika, bo tak dziala wspolna szyna (ROM sprawdza echo).
// Linia BUSY: komputer trzyma ja przez RTS, most od poczatku ramki komputera do konca odpowiedzi.
// Most -> junetd: bajty komputera bez znakow synchronizacji; 7D 01 = poczatek ramki, 7D 5D = bajt 7D.
// junetd -> most: bajty ramki; 7D 5D = bajt 7D, 7D 02 = koniec ramki (nadaj), 7D 03 = zwolnij szyne, 7D 04 = wyczysc.
module junet #(parameter UART = 243, parameter BAJT = 576)   // UART: takty clk na bit
(
	input            clk, ce, reset,      // ce = 3,5 MHz
	input            cs, rd, wr, a0,      // rd i wr: przez caly cykl procesora
	input      [7:0] din,
	output     [7:0] dout,
	input            rxd,
	output           txd,
	output           praca                // trwa transmisja (dioda)
);
// ---- 8251A
reg  [1:0] konf;                             // 0: tryb, 1-2: znaki synchronizacji, 3: polecenia
reg        jeden;                            // jeden znak synchronizacji
reg  [7:0] sync1, sync2, tx_buf, rx_buf;
reg        tx_en, rts, rx_en, szukaj, tx_pelny, tx_aktywny, tx_byl, rx_gotowy, syndet, oe;
reg        faza;                             // ktory znak synchronizacji nastepny
reg  [7:0] tx_znak, poprz;
reg  [9:0] licz;
reg        stary_rd, stary_wr;
wire       busy = rts | trzyma;
assign     dout  = a0 ? {~busy, syndet, 1'b0, oe, 1'b0, ~tx_pelny & ~tx_aktywny, rx_gotowy, ~tx_pelny} : rx_buf;
assign     praca = busy;
wire       koniec_wr = stary_wr & ~(cs & wr), koniec_rd = stary_rd & ~(cs & rd);
reg        a0_l;
reg  [7:0] din_l;
wire       slot = ce && licz == BAJT - 1;

// ---- nadajnik mostu (odpowiedz junetd)
reg  [9:0] fw, fr;
reg  [7:0] fifo[0:1023], f_do;
reg        esc, wyslij, trzyma, nadaje;
reg  [4:0] wstep;                            // znaki synchronizacji przed ramka
reg  [2:0] ogon;
reg        faza_m;
reg [21:0] cierpl;                           // odczekiwanie na junetd: ok. 1,2 s
always @(posedge clk) f_do <= fifo[fr];
wire [7:0] most_znak = (wstep != 0 || ogon != 0) ? (faza_m ? 8'h88 : 8'h80) : f_do;
wire [7:0] szyna = tx_aktywny ? tx_znak : nadaje ? most_znak : 8'hFF;

// ---- UART
reg  [9:0] ut_licz, ur_licz;
reg  [9:0] ut_reg = '1;
reg  [3:0] ut_bit = 0, ur_bit = 0;
reg  [7:0] ur_reg, ur_dane;
reg        ur_jest;
reg  [2:0] rx_s = '1;
reg  [7:0] kol[0:63];                        // kolejka do junetd
reg  [5:0] kw = 0, kr = 0;
reg  [7:0] doda1, doda2;
reg  [1:0] ile;
assign txd = ut_reg[0];
always @(posedge clk) begin
	rx_s <= {rx_s[1:0], rxd};
	ur_jest <= 0;
	if (ur_bit == 0) begin
		if (~rx_s[2]) begin ur_bit <= 1; ur_licz <= UART / 2; end
	end
	else if (ur_licz != 0) ur_licz <= ur_licz - 1'd1;
	else begin
		ur_licz <= UART - 1;
		ur_bit  <= ur_bit + 1'd1;
		if (ur_bit == 1 && rx_s[2]) ur_bit <= 0;                 // zaklocenie zamiast bitu startu
		if (ur_bit >= 2 && ur_bit <= 9) ur_reg <= {rx_s[2], ur_reg[7:1]};
		if (ur_bit == 10) begin ur_bit <= 0; ur_dane <= ur_reg; ur_jest <= rx_s[2]; end
	end
	if (ut_bit != 0) begin
		if (ut_licz != 0) ut_licz <= ut_licz - 1'd1;
		else begin ut_licz <= UART - 1; ut_reg <= {1'b1, ut_reg[9:1]}; ut_bit <= ut_bit - 1'd1; end
	end
	else if (kw != kr) begin ut_reg <= {1'b1, kol[kr], 1'b0}; kr <= kr + 1'd1; ut_bit <= 10; ut_licz <= UART - 1; end
	if (ile != 0) begin kol[kw] <= ile == 2 ? doda1 : doda2; kw <= kw + 1'd1; end
	if (reset) begin kr <= 0; kw <= 0; end
end

always @(posedge clk) begin
	stary_wr <= cs & wr; stary_rd <= cs & rd;
	if (cs & (wr | rd)) begin a0_l <= a0; din_l <= din; end
	if (ile != 0) ile <= ile - 1'd1;
	if (ce) licz <= slot ? 10'd0 : licz + 1'd1;

	// koniec znaku na szynie
	if (slot) begin
		poprz <= szyna;
		if (rx_en) begin
			if (szukaj) begin
				if (jeden ? szyna == sync1 : (poprz == sync1 && szyna == sync2)) begin szukaj <= 0; syndet <= 1; end
			end
			else begin rx_buf <= szyna; rx_gotowy <= 1; if (rx_gotowy) oe <= 1; end
		end
		// nastepny znak komputera: z bufora albo wstawiana synchronizacja
		if (tx_pelny) begin tx_znak <= tx_buf; tx_pelny <= 0; tx_aktywny <= 1; tx_byl <= 1; faza <= 0; end
		else if (tx_en & tx_byl) begin tx_znak <= faza & ~jeden ? sync2 : sync1; faza <= ~faza; tx_aktywny <= 1; end
		else begin tx_aktywny <= 0; tx_byl <= 0; end
		// nastepny znak mostu
		if (nadaje) begin
			faza_m <= ~faza_m;
			if (wstep != 0) wstep <= wstep - 1'd1;
			else if (ogon != 0) begin
				ogon <= ogon - 1'd1;
				if (ogon == 1) begin nadaje <= 0; wyslij <= 0; trzyma <= 0; fw <= 0; fr <= 0; end
			end
			else begin fr <= fr + 1'd1; if (fr + 10'd1 == fw) begin ogon <= 2; faza_m <= 0; end end
		end
		else if (wyslij & ~rts) begin nadaje <= 1; wstep <= 16; faza_m <= 0; end
	end

	// procesor
	if (koniec_rd) begin
		if (a0_l) syndet <= 0;
		else      rx_gotowy <= 0;
	end
	if (koniec_wr) begin
		if (~a0_l) begin
			tx_buf <= din_l; tx_pelny <= 1;
			if (din_l == 8'h7D) begin doda1 <= 8'h7D; doda2 <= 8'h5D; ile <= 2; end else begin doda2 <= din_l; ile <= 1; end
		end
		else case (konf)
			0: begin jeden <= din_l[7]; konf <= din_l[1:0] == 0 ? 2'd1 : 2'd3; end
			1: begin sync1 <= din_l; konf <= jeden ? 2'd3 : 2'd2; end
			2: begin sync2 <= din_l; konf <= 3; end
			3: if (din_l[6]) begin konf <= 0; tx_en <= 0; rts <= 0; rx_en <= 0; szukaj <= 0; tx_pelny <= 0; rx_gotowy <= 0; syndet <= 0; oe <= 0; end
			else begin
				tx_en <= din_l[0]; rx_en <= din_l[2]; rts <= din_l[5];
				if (din_l[4]) oe <= 0;
				if (din_l[7]) begin szukaj <= 1; syndet <= 0; rx_gotowy <= 0; poprz <= 0; end
				if (din_l[0] & ~tx_en) begin                    // poczatek ramki komputera
					doda1 <= 8'h7D; doda2 <= 8'h01; ile <= 2;
					trzyma <= 1; cierpl <= '1; nadaje <= 0; wyslij <= 0; fw <= 0; fr <= 0; ogon <= 0; wstep <= 0; esc <= 0;
				end
			end
		endcase
	end

	// polecenia i dane od junetd
	if (trzyma & ~rts & ~nadaje & ce) begin
		if (cierpl != 0) cierpl <= cierpl - 1'd1; else begin trzyma <= 0; fw <= 0; fr <= 0; wyslij <= 0; end
	end
	if (ur_jest) begin
		esc <= 0;
		if (~esc && ur_dane == 8'h7D) esc <= 1;
		else if (esc && ur_dane != 8'h5D) case (ur_dane)
			2: if (trzyma && fw != 0) wyslij <= 1;
			3: begin trzyma <= 0; wyslij <= 0; nadaje <= 0; fw <= 0; fr <= 0; end
			4: begin wyslij <= 0; nadaje <= 0; fw <= 0; fr <= 0; end
			default:;
		endcase
		else if (trzyma & ~wyslij) begin fifo[fw] <= esc ? 8'h7D : ur_dane; fw <= fw + 1'd1; end
	end
	if (reset) begin
		konf <= 0; jeden <= 0; tx_en <= 0; rts <= 0; rx_en <= 0; szukaj <= 0; tx_pelny <= 0; tx_aktywny <= 0; tx_byl <= 0; rx_gotowy <= 0;
		syndet <= 0; oe <= 0; ile <= 0; trzyma <= 0; wyslij <= 0; nadaje <= 0; fw <= 0; fr <= 0; esc <= 0; ogon <= 0; wstep <= 0; licz <= 0;
	end
end
endmodule
