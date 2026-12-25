// Magnetofon: plik TAP/TZX w pamieci FPGA (do 256 KB), odtwarzany do bitu 6 portu FE.
// Wedlug modulu smart_tape z ZX-Spectrum_MiSTer (C) 2016 Sorgelig, GPL-3.0 lub nowsza.
// Tasma rusza sama, gdy program zaczyna czytac, a TAP staje po kazdym bloku danych.
// Szybkie wczytywanie: ROM dostaje w petli LD-8-BITS gotowe bajty zamiast impulsow.
module tasma
(
	input             clk, ce, reset,        // ce = 3,5 MHz
	input             lad, we, tzx,          // wczytywanie pliku
	input      [24:0] adr,                   // na koncu wczytywania: dlugosc pliku
	input       [7:0] dane,
	input             start, wstecz, dalej, szybko,
	input      [15:0] a,
	input             m1, fe_rd,             // pobranie rozkazu, odczyt portu FE
	input       [7:0] rej_b,
	input             naglowek,              // DE = 17, A = 0: program szuka naglowka
	input             rom,                   // BAS0 jest pod adresem 0
	output            do_en,
	output      [7:0] do_cpu,
	output            ear, dzwiek, gra,
	output reg        za_duza
);
reg  [2:0] lk = 0;
always @(posedge clk) lk <= lk + 1'd1;

wire        rd, audio, bajt_jest, jest, held;
wire [24:0] buf_adr;
wire  [7:0] buf_dane, bajt, nic;
pamiec2p #(18) bufor(.clk, .a_adr(adr[17:0]), .a_we_dane(dane), .a_we(we & lad & !adr[24:18]), .a_dane(nic), .b_adr(buf_adr[17:0]), .b_dane(buf_dane));

reg         gotowa, zal, tryb_tzx, stare_lad, turbo, stdload, stdhdr, czekaj, zgoda;
reg  [24:0] dlugosc;
always @(posedge clk) begin
	stare_lad <= lad;
	gotowa    <= zal & ~reset;               // zerowanie komputera przewija tasme
	if (lad) {zal, za_duza} <= 0;
	if (stare_lad & ~lad) begin
		dlugosc  <= adr;
		tryb_tzx <= tzx;
		zal      <= adr != 0 && adr <= 25'h40000;
		za_duza  <= adr > 25'h40000;
	end
	zgoda <= szybko & ~tryb_tzx;
end

wire        loader;
wire        i_blk, i_len_we, i_dat_we, i_txt_clr, i_txt_we;
wire [24:0] i_pos, i_size, i_left;
wire [23:0] i_len;
wire  [7:0] i_byte;
wire  [6:0] i_nav;
tape tape
(
	.clk_sys(clk), .ce_half(1'b1), .ce(ce), .mode48k(1'b1), .turbo(turbo), .byte_wait(czekaj), .byte_ready(bajt_jest), .dout(bajt),
	.pause(start), .prev(wstecz), .next(dalej), .active(gra), .available(jest), .held(held),
	.tape_ready(gotowa), .tape_mode({tryb_tzx, 1'b0}), .tape_size(dlugosc), .stdload(stdload), .loader(loader), .req_hdr(stdhdr),
	.audio_out(audio), .rd_en(lk[2]), .rd(rd), .addr(buf_adr), .din(buf_dane),
	.i_blk, .i_pos, .i_len_we, .i_len, .i_dat_we, .i_txt_clr, .i_txt_we, .i_byte, .i_size, .i_left, .i_nav
);

// po ostatnim zboczu sygnal trwa jeszcze 0,3 s, potem cisza (bit 6 = 0)
reg [19:0] cisza = 0;
reg        stare_audio;
always @(posedge clk) begin
	stare_audio <= audio;
	if (stare_audio ^ audio) cisza <= '1; else if (ce && cisza != 0) cisza <= cisza - 1'd1;
	if (!gotowa) cisza <= 0;
end
assign ear    = cisza != 0 && !audio;
assign dzwiek = ear;

// szybkie wczytywanie: 05CA: JR $ (czeka na bajt), LD L,bajt, dalej NOP-y
wire ld1 = a >= 16'h05CA && a < 16'h05D8 && rom && turbo;
wire ld2 = a >= 16'h056C && a < 16'h058F && rom && turbo;    // bez szukania pilota i synchronizacji
reg  [7:0] skok = 8'hFE, dana = 8'hFF;
assign do_en  = ld1 | ld2;
assign do_cpu = ld2 ? 8'h00 : a == 16'h05CA ? 8'h18 : a == 16'h05CB ? skok : a == 16'h05CC ? 8'h2E : a == 16'h05CD ? dana : 8'h00;

reg  [8:0] ld_odst = '1;
reg  [7:0] ld_b;
reg  [3:0] ld_licz;
reg        stare_m1, stare_fe;
assign     loader = ld_licz > 10 && ~&ld_odst;
always @(posedge clk) begin
	stare_m1 <= m1;
	if (m1 & ~stare_m1) begin
		if (a == 16'h05ED && rom) stdload <= 1;
		if (a == 16'h0562 && rom) {turbo, stdhdr} <= {zgoda & jest, naglowek};
		if (a >= 16'h0605 || a < 16'h053F || !rom) {turbo, stdhdr, stdload} <= 0;
		if (ld1 && a < 16'h05CC) begin
			czekaj <= 1;
			dana   <= bajt;
			if (bajt_jest) skok <= 0;
		end
		else czekaj <= 0;
		if (!ld1) skok <= 8'hFE;
	end
	// wlasna procedura gry: czeste odczyty FE, B zmienia sie co 1
	stare_fe <= fe_rd;
	if (ce && ~&ld_odst) ld_odst <= ld_odst + 1'd1;
	if (fe_rd & ~stare_fe) begin
		ld_odst <= 0;
		ld_b    <= rej_b;
		if (~&ld_odst && (rej_b == ld_b + 8'd1 || rej_b == ld_b - 8'd1)) begin
			if (~&ld_licz) ld_licz <= ld_licz + 1'd1;
		end
		else ld_licz <= 0;
	end
	if (reset) {turbo, stdhdr, stdload, czekaj, ld_licz} <= 0;
end
endmodule
