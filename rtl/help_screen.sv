// Help screen over the picture: 88x36 characters of 4x8, background dimmed to 1/4 so the program stays visible.
// Contents: tools/make_help.py -> help_text.hex (color[9:7], character[6:0]) and help_font.hex
module help_screen
(
	input             clk, ce_pix, hblank, vblank,
	input             enable,  // show it
	input             page,    // 0 = BASIC, 1 = CP/J
	input       [3:0] color,   // bright, green, red, blue
	output reg  [7:0] r, g, b
);
reg [9:0] text[0:16383];
reg [3:0] font[0:1023];
initial begin
	$readmemh("rtl/help_text.hex", text);
	$readmemh("rtl/help_font.hex", font);
end

reg [8:0] x, y;
reg       old_hblank, show, page_q;
reg [9:0] char_q;
reg [3:0] glyph, glyph_row;
reg [2:0] ink, ink_next;
wire [6:0] column = hblank ? 7'd0 : x[8:2] + 7'd1;  // the character is fetched in advance

always @(posedge clk) begin
	char_q   <= text[{page_q, y[8:3], column}];
	glyph    <= font[{char_q[6:0], y[2:0]}];
	ink_next <= char_q[9:7];
	if (ce_pix) begin
		old_hblank <= hblank;
		x          <= hblank ? 9'd0 : x + 1'd1;
		if (vblank) begin y <= 0; show <= enable; page_q <= page; end  // changes only between frames
		else if (hblank & ~old_hblank) y <= y + 1'd1;
		if (hblank || x[1:0] == 3) begin glyph_row <= glyph; ink <= ink_next; end
	end
end

wire [7:0] level = color[3] ? 8'hFF : 8'hC0;
always @* begin
	{r, g, b} = {color[1] ? level : 8'd0, color[2] ? level : 8'd0, color[0] ? level : 8'd0};
	if (show) begin
		{r, g, b} = {2'b00, r[7:2], 2'b00, g[7:2], 2'b00, b[7:2]};
		if (glyph_row[~x[1:0]]) case (ink)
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
