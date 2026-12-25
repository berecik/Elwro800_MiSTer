// Obraz 256x192 w ukladzie ZX Spectrum: 448 punktow x 312 linii przy 7 MHz, bez wstrzymywania procesora
module obraz
(
	input             clk, ce_pix, reset,
	input       [2:0] ramka,
	input             relok,          // ekran pod E000 zamiast 4000
	output     [15:0] v_adr,
	input       [7:0] v_dane,
	output reg  [3:0] kolor,          // jasnosc, zielony, czerwony, niebieski
	output reg        hblank, vblank, hsync, vsync,
	output reg        int_n
);
reg [8:0] h = 0, v = 0;
reg [4:0] klatka = 0;
reg [7:0] piksele, rej, atr;
reg       widac;

wire ekran = !h[8] && v < 192;
assign v_adr = {relok, 1'b1, relok, h[2] ? {3'b110, v[7:3], h[7:3]} : {v[7:6], v[2:0], v[5:3], h[7:3]}};

wire       punkt = widac & (rej[7] ^ (atr[7] & klatka[4]));

always @(posedge clk) begin
	if (ce_pix) begin
		h <= h + 1'd1;
		if (h == 447) begin
			h <= 0;
			v <= v + 1'd1;
			if (v == 311) begin v <= 0; klatka <= klatka + 1'd1; end
		end
		rej <= {rej[6:0], 1'b0};
		if (h[2:0] == 3) piksele <= v_dane;
		if (h[2:0] == 7) begin
			widac <= ekran;
			rej   <= piksele;
			atr   <= v_dane;
		end
		// wyjscie opoznione o 9 punktow wobec licznika h
		kolor  <= !widac ? {1'b0, ramka} : {atr[6], punkt ? atr[2:0] : atr[5:3]};
		hblank <= h >= 313 && h < 409;
		hsync  <= h >= 337 && h < 370;
		if (h == 320) begin
			vblank <= v >= 240 && v < 264;
			vsync  <= v >= 248 && v < 252;
		end
		int_n <= !(v == 248 && h < 64);
	end
	if (reset) klatka <= 0;
end
endmodule
