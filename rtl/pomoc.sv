// Ekran pomocy na obrazie: 88x36 znakow 4x8, tlo przyciemnione do 1/4, wiec widac przez nie program.
// Tresc: narzedzia/pomoc.py -> pomoc_tekst.hex (kolor[9:7], znak[6:0]) i pomoc_font.hex
module pomoc
(
	input             clk, ce_pix, hblank, vblank,
	input             wl,             // pokaz
	input             strona,         // 0 = BASIC, 1 = CP/J
	input       [3:0] kolor,          // jasnosc, zielony, czerwony, niebieski
	output reg  [7:0] r, g, b
);
reg [9:0] tekst[0:16383];
reg [3:0] font[0:1023];
initial begin
	$readmemh("rtl/pomoc_tekst.hex", tekst);
	$readmemh("rtl/pomoc_font.hex", font);
end

reg [8:0] x, y;
reg       sh, pokaz, str_l;
reg [9:0] znak;
reg [3:0] glif, wiersz;
reg [2:0] tusz, tusz_n;
wire [6:0] kol = hblank ? 7'd0 : x[8:2] + 7'd1;     // znak pobierany z wyprzedzeniem

always @(posedge clk) begin
	znak   <= tekst[{str_l, y[8:3], kol}];
	glif   <= font[{znak[6:0], y[2:0]}];
	tusz_n <= znak[9:7];
	if (ce_pix) begin
		sh <= hblank;
		x  <= hblank ? 9'd0 : x + 1'd1;
		if (vblank) begin y <= 0; pokaz <= wl; str_l <= strona; end    // zmiana tylko miedzy klatkami
		else if (hblank & ~sh) y <= y + 1'd1;
		if (hblank || x[1:0] == 3) begin wiersz <= glif; tusz <= tusz_n; end
	end
end

wire [7:0] j = kolor[3] ? 8'hFF : 8'hC0;
always @* begin
	{r, g, b} = {kolor[1] ? j : 8'd0, kolor[2] ? j : 8'd0, kolor[0] ? j : 8'd0};
	if (pokaz) begin
		{r, g, b} = {2'b00, r[7:2], 2'b00, g[7:2], 2'b00, b[7:2]};
		if (wiersz[~x[1:0]]) case (tusz)
			1: {r, g, b} = 24'hFFE040;
			2: {r, g, b} = 24'h60FF60;
			3: {r, g, b} = 24'hFF8070;
			4: {r, g, b} = 24'h60E0FF;
			5: {r, g, b} = 24'hC0C0C0;
			default: {r, g, b} = 24'hFFFFFF;
		endcase
	end
end
endmodule
