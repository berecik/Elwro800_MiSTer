// 256x192 picture in the ZX Spectrum layout: 448 pixels x 312 lines at 7 MHz, without CPU contention
module video
(
	input             clk, ce_pix, reset,
	input       [2:0] border,
	input             reloc,    // screen at E000 instead of 4000
	output     [15:0] v_addr,
	input       [7:0] v_data,
	output reg  [3:0] color,    // bright, green, red, blue
	output reg        hblank, vblank, hsync, vsync,
	output reg        int_n
);
reg [8:0] h = 0, v = 0;
reg [4:0] frame = 0;
reg [7:0] pixels, shift_reg, attr;
reg       visible;

wire active_area = !h[8] && v < 192;
assign v_addr = {reloc, 1'b1, reloc, h[2] ? {3'b110, v[7:3], h[7:3]} : {v[7:6], v[2:0], v[5:3], h[7:3]}};

wire       pixel = visible & (shift_reg[7] ^ (attr[7] & frame[4]));

always @(posedge clk) begin
	if (ce_pix) begin
		h <= h + 1'd1;
		if (h == 447) begin
			h <= 0;
			v <= v + 1'd1;
			if (v == 311) begin v <= 0; frame <= frame + 1'd1; end
		end
		shift_reg <= {shift_reg[6:0], 1'b0};
		if (h[2:0] == 3) pixels <= v_data;
		if (h[2:0] == 7) begin
			visible   <= active_area;
			shift_reg <= pixels;
			attr      <= v_data;
		end
		// the output is 9 pixels behind counter h
		color  <= !visible ? {1'b0, border} : {attr[6], pixel ? attr[2:0] : attr[5:3]};
		hblank <= h >= 313 && h < 409;
		hsync  <= h >= 337 && h < 370;
		if (h == 320) begin
			vblank <= v >= 240 && v < 264;
			vsync  <= v >= 248 && v < 252;
		end
		int_n <= !(v == 248 && h < 64);
	end
	if (reset) frame <= 0;
end
endmodule
