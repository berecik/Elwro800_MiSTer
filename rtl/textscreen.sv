// Terminal screen for CP/J: 80 columns, 25 rows and a status line, 8x16 characters, 16 colors, cursor.
// 640x416 in a frame of 896x625 at 28 MHz: 31.25 kHz, 50 Hz. junetd (junet/screen.h) is the terminal; this module only draws.
// Commands from junetd: 01 row column = write position (memory row), 02 attribute {background[3:0], ink[3:0]}, 03 character,
// 04 count character = repeat, 05 row memory-row = which memory row is shown there (scrolling), 06 row column shape = cursor
// (0 none, 1 underline, 2 block), 07 enable; 20-FF = character at the write position, which then moves right.
module textscreen
(
	input            clk, reset,
	input            we,       // command byte
	input      [7:0] data,
	output reg       enable,
	output reg       ce_pix,   // 28 MHz
	output reg [7:0] r, g, b,
	output reg       hsync, vsync, de
);
reg [15:0] mem[0:4095];
reg  [7:0] font[0:4095];
initial $readmemh("rtl/term_font.hex", font);
reg  [4:0] row_map[0:31];

// ---- commands
reg  [4:0] w_row, cur_row;
reg  [6:0] w_col, cur_col;
reg  [7:0] attr, fill, cmd, arg1, arg2;
reg  [1:0] argc, cur_shape;
reg        put;
reg  [7:0] put_char;
wire [1:0] args = cmd == 1 || cmd == 4 || cmd == 5 ? 2'd2 : cmd == 6 ? 2'd3 : 2'd1;
integer i;
always @(posedge clk) begin
	put <= 0;
	if (put) begin
		mem[{w_row, w_col}] <= {attr, put_char};
		w_col <= w_col + 1'd1;
		if (fill != 0) begin fill <= fill - 1'd1; end
	end
	else if (fill != 0) put <= 1;
	if (we) begin
		if (cmd == 0) begin
			if (data >= 8'h20) begin put <= 1; put_char <= data; end
			else if (data >= 1 && data <= 7) begin cmd <= data; argc <= 0; end
		end
		else begin
			argc <= argc + 1'd1;
			if (argc == 0) arg1 <= data;
			if (argc == 1) arg2 <= data;
			if (argc + 2'd1 == args) begin
				cmd <= 0;
				case (cmd)
					1: begin w_row <= arg1[4:0]; w_col <= data[6:0]; end
					2: attr <= data;
					3: begin put <= 1; put_char <= data; end
					4: begin fill <= arg1; put_char <= data; end
					5: row_map[arg1[4:0]] <= data[4:0];
					6: begin cur_row <= arg1[4:0]; cur_col <= arg2[6:0]; cur_shape <= data[1:0]; end
					7: enable <= data[0];
				endcase
			end
		end
	end
	if (reset) begin
		enable <= 0; cmd <= 0; argc <= 0; put <= 0; fill <= 0; cur_shape <= 0;
		for (i = 0; i < 32; i = i + 1) row_map[i] <= 5'(i);
	end
end

// ---- picture: a character is read while the one before it is drawn, so everything is 8 pixels later than the counter
reg  [9:0] h = 0, v = 0;
reg  [5:0] frame = 0;
reg [15:0] cell_q;
reg  [7:0] glyph, bits, color_attr;
reg        shown, cursor;
wire [4:0] line_row = v[8:4];
reg  [4:0] mem_row;
always @(posedge clk) begin
	mem_row <= row_map[line_row];
	cell_q  <= mem[{mem_row, h[9:3]}];
	glyph   <= font[{cell_q[7:0], v[3:0]}];
end
wire       ink = bits[7] ^ cursor;
wire [3:0] c   = ink ? color_attr[3:0] : color_attr[7:4];
reg [23:0] rgb;
always @* case (c)    // ANSI order: bit 0 red, 1 green, 2 blue, 3 bright; lighter than usual, so that every color can be read on black
	0: rgb = 24'h000000; 1: rgb = 24'hD04040; 2: rgb = 24'h38B838; 3: rgb = 24'hC8A038;
	4: rgb = 24'h3058D8; 5: rgb = 24'hB850B8; 6: rgb = 24'h30B0B8; 7: rgb = 24'hD0D0D0;
	8: rgb = 24'h787878; 9: rgb = 24'hFF7070; 10: rgb = 24'h70FF70; 11: rgb = 24'hFFF070;
	12: rgb = 24'h88A8FF; 13: rgb = 24'hFF80FF; 14: rgb = 24'h70FFFF; default: rgb = 24'hFFFFFF;
endcase
always @(posedge clk) begin
	ce_pix <= ~ce_pix;
	if (ce_pix) begin
		h <= h + 1'd1;
		if (h == 895) begin
			h <= 0;
			v <= v + 1'd1;
			if (v == 624) begin v <= 0; frame <= frame + 1'd1; end
		end
		bits <= {bits[6:0], 1'b0};
		if (h[2:0] == 7) begin
			bits       <= glyph;
			color_attr <= cell_q[15:8];
			shown      <= h < 640 && v < 416;
			cursor     <= !frame[4] && line_row == cur_row && h[9:3] == cur_col && (cur_shape == 2 || (cur_shape == 1 && v[3:1] == 7));
		end
		{r, g, b} <= shown ? rgb : 24'd0;
		de    <= shown;
		hsync <= h >= 696 && h < 803;
		if (h == 696) vsync <= v >= 520 && v < 523;
	end
end
endmodule
