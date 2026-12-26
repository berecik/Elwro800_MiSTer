// Tape deck: a TAP/TZX file in FPGA memory (up to 256 KB), played into bit 6 of port FE.
// Based on smart_tape from ZX-Spectrum_MiSTer (C) 2016 Sorgelig, GPL-3.0 or later.
// The tape starts when a program begins to read it, and a TAP stops after every data block.
// Fast loading: the LD-8-BITS loop of the ROM gets whole bytes instead of pulses.
module tape_deck
(
	input             clk, ce, reset,  // ce = 3.5 MHz
	input             load, we, tzx,   // file download
	input      [24:0] addr,            // at the end of the download: file length
	input       [7:0] data,
	input             start, prev_blk, next_blk, fast_load,
	input             auto_start,    // pulse: BASIC runs LOAD "" by itself
	input      [15:0] a,
	input             m1, fe_rd,    // opcode fetch, read of port FE
	input       [7:0] reg_b,
	input             hdr_search,  // DE = 17, A = 0: the program looks for a header
	input             rom,         // BAS0 is at address 0
	output            do_en,
	output      [7:0] do_cpu,
	output            ear, sound, playing,
	output reg        too_big
);
reg  [2:0] clk_div = 0;
always @(posedge clk) clk_div <= clk_div + 1'd1;

wire        rd, audio, byte_valid, tape_avail, held;
wire [24:0] mem_addr;
wire  [7:0] mem_data, byte_data, unused;
dpram2 #(18) tape_mem(.clk, .a_addr(addr[17:0]), .a_din(data), .a_we(we & load & !addr[24:18]), .a_dout(unused), .b_addr(mem_addr[17:0]), .b_dout(mem_data));

reg         ready, loaded, is_tzx, old_load, turbo, stdload, stdhdr, wait_byte, fast_ok;
reg  [24:0] length;
always @(posedge clk) begin
	old_load <= load;
	ready    <= loaded & ~reset;    // a computer reset rewinds the tape
	if (load) {loaded, too_big} <= 0;
	if (old_load & ~load) begin
		length  <= addr;
		is_tzx  <= tzx;
		loaded  <= addr != 0 && addr <= 25'h40000;
		too_big <= addr > 25'h40000;
	end
	fast_ok <= fast_load & ~is_tzx;
end

wire        loader;
wire        i_blk, i_len_we, i_dat_we, i_txt_clr, i_txt_we;
wire [24:0] i_pos, i_size, i_left;
wire [23:0] i_len;
wire  [7:0] i_byte;
wire  [6:0] i_nav;
tape tape
(
	.clk_sys(clk), .ce_half(1'b1), .ce(ce), .mode48k(1'b1), .turbo(turbo), .byte_wait(wait_byte), .byte_ready(byte_valid), .dout(byte_data),
	.pause(start), .prev(prev_blk), .next(next_blk), .active(playing), .available(tape_avail), .held(held),
	.tape_ready(ready), .tape_mode({is_tzx, 1'b0}), .tape_size(length), .stdload(stdload), .loader(loader), .req_hdr(stdhdr),
	.audio_out(audio), .rd_en(clk_div[2]), .rd(rd), .addr(mem_addr), .din(mem_data),
	.i_blk, .i_pos, .i_len_we, .i_len, .i_dat_we, .i_txt_clr, .i_txt_we, .i_byte, .i_size, .i_left, .i_nav
);

// the signal lasts 0.3 s after the last edge, then silence (bit 6 = 0)
reg [19:0] silence = 0;
reg        old_audio;
always @(posedge clk) begin
	old_audio <= audio;
	if (old_audio ^ audio) silence <= '1; else if (ce && silence != 0) silence <= silence - 1'd1;
	if (!ready) silence <= 0;
end
assign ear   = silence != 0 && !audio;
assign sound = ear;

// fast loading: 05CA: JR $ (waits for a byte), LD L,byte, then NOPs
wire ld1 = a >= 16'h05CA && a < 16'h05D8 && rom && turbo;
wire ld2 = a >= 16'h056C && a < 16'h059F && rom && turbo;    // without looking for the pilot tone and sync pulses (the end of the tape signal looked like a sync pulse)
reg  [7:0] jr_offset = 8'hFE, ld_byte = 8'hFF;
// automatic LOAD "": the WAIT-KEY1 loop (15DE) gets LD A,char / SCF, followed by the ROM's own RET C
reg  [2:0] type_cnt = 0;
reg        type_now = 0;
wire       type_sel = type_now && rom && a >= 16'h15DE && a < 16'h15E1;
wire [7:0] type_char = type_cnt == 4 ? 8'hEF : type_cnt == 1 ? 8'h0D : 8'h22;  // LOAD " " ENTER
assign do_en  = ld1 | ld2 | type_sel;
assign do_cpu = type_sel ? (a[1:0] == 2 ? 8'h3E : a[1:0] == 3 ? type_char : 8'h37) : ld2 ? 8'h00 : a == 16'h05CA ? 8'h18 : a == 16'h05CB ? jr_offset : a == 16'h05CC ? 8'h2E : a == 16'h05CD ? ld_byte : 8'h00;

reg  [8:0] ld_gap = '1;
reg  [7:0] ld_b;
reg  [3:0] ld_count;
reg        old_m1, old_fe;
reg [22:0] starved = 0;    // fast loading: how long the ROM has been waiting for a byte
assign     loader = ld_count > 10 && ~&ld_gap;
always @(posedge clk) begin
	old_m1 <= m1;
	if (auto_start) type_cnt <= 4;
	if (m1 & ~old_m1) begin
		if (a == 16'h15DE && rom) type_now <= ready && type_cnt != 0;
		if (a == 16'h15E1 && rom && type_now) begin type_now <= 0; type_cnt <= type_cnt - 1'd1; end
		if (a == 16'h05ED && rom) stdload <= 1;
		if (a == 16'h0562 && rom) {turbo, stdhdr} <= {fast_ok & tape_avail, hdr_search};
		if (a >= 16'h0605 || a < 16'h053F || !rom) {turbo, stdhdr, stdload} <= 0;
		if (ld1 && a < 16'h05CC) begin
			wait_byte <= 1;
			ld_byte   <= byte_data;
			if (byte_valid) jr_offset <= 0;
		end
		else wait_byte <= 0;
		if (!ld1) jr_offset <= 8'hFE;
	end
	// no byte for 2.4 s (a block shorter than its header says): back to the ROM code, which then reports a tape error
	if (!turbo || byte_valid) starved <= 0; else if (ce && !(&starved)) starved <= starved + 1'd1;
	if (m1 && !old_m1 && a == 16'h05CA && &starved) turbo <= 0;
	// a game's own loader: frequent reads of FE with B changing by 1
	old_fe <= fe_rd;
	if (ce && ~&ld_gap) ld_gap <= ld_gap + 1'd1;
	if (fe_rd & ~old_fe) begin
		ld_gap <= 0;
		ld_b   <= reg_b;
		if (~&ld_gap && (reg_b == ld_b + 8'd1 || reg_b == ld_b - 8'd1)) begin
			if (~&ld_count) ld_count <= ld_count + 1'd1;
		end
		else ld_count <= 0;
	end
	if (reset) {turbo, stdhdr, stdload, wait_byte, ld_count, type_cnt, type_now} <= 0;
end
endmodule
