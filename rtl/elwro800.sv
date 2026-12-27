// Elwro 800 Junior: CPU, memory, ports. The parent module supplies the clock enables (ce_*).
module elwro800 #(parameter UART = 243)
(
	input             clk, reset,
	input             ce_pix,              // 7 MHz
	input             ce_cpu_p, ce_cpu_n,  // 3.5 MHz, alternating
	input             rom_we,              // boot.rom: BAS0, BAS1, BOOT, 8 KB each
	input      [14:0] rom_addr,
	input       [7:0] rom_data,
	input      [10:0] ps2_key,
	input       [4:0] joy1, joy2,            // fire, up, down, left, right
	input       [1:0] joy_mode1, joy_mode2,  // 0 Kempston, 1 Sinclair 6-0, 2 Sinclair 1-5, 3 cursor keys 5-8 and 0
	input             kbd_original,          // keyboard layout: 0 = IBM PC, 1 = original
	input             zx_vectors,            // IM 2 vectors from the ROM as on the ZX Spectrum
	input       [5:0] net_number,            // JUNET computer number
	input             text_allowed,          // terminal screen: 31 kHz, not for every monitor
	input             pipe_on,               // ports A0-A5: FujiNet and terminal
	// tape deck: TAP or TZX file
	input             tape_load, tape_we, tape_tzx,    // file download, byte write, file type
	input      [24:0] tape_addr,
	input       [7:0] tape_data,
	input             tape_start, tape_prev, tape_next,  // on the rising edge: start/stop, previous and next block
	input             tape_fast,                         // fast TAP loading through the ROM routine
	output            tape_playing, tape_sound, tape_too_big,
	// JUNET network: UART to the junetd program
	input             net_rx,
	output            net_tx, net_led,
	// floppy drives
	input       [1:0] img_mounted,
	input             img_wp,
	input      [31:0] img_size,
	output     [31:0] sd_lba,
	output      [1:0] sd_rd, sd_wr,
	input             sd_ack,
	input       [8:0] sd_buff_addr,
	input       [7:0] sd_buff_dout,
	output      [7:0] sd_buff_din,
	input             sd_buff_wr,
	output      [1:0] motors,
	output      [7:0] r, g, b,
	output            hblank, vblank, hsync, vsync,
	output            text_on,                           // terminal screen instead of the Elwro picture
	output            text_ce, text_hs, text_vs, text_de,
	output      [7:0] text_r, text_g, text_b,
	output reg        speaker, mic
);
wire [15:0] a;
wire  [7:0] cpu_do;
wire        m1_n, mreq_n, iorq_n, rd_n, wr_n, rfsh_n, int_n;
reg   [7:0] cpu_di;

T80pa cpu
(
	.RESET_n(~reset & ~snap & ~cpu_restart), .CLK(clk), .CEN_p(ce_cpu_p), .CEN_n(ce_cpu_n),
	.WAIT_n(1'b1), .INT_n(int_n), .NMI_n(1'b1), .BUSRQ_n(1'b1),
	.M1_n(m1_n), .MREQ_n(mreq_n), .IORQ_n(iorq_n), .RD_n(rd_n), .WR_n(wr_n), .RFSH_n(rfsh_n),
	.HALT_n(), .BUSAK_n(), .OUT0(1'b0), .A(a), .DI(cpu_di), .DO(cpu_do),
	.REG(cpu_regs), .DIRSet(snap || snap_dir != 0), .DIR(snap_regs[211:0])
);

// snapshot from the network: registers (in T80 order), then memory from 4000
wire         snap, snap_we, snap_start, cpu_restart;
wire  [24:0] net_addr;
wire   [7:0] net_data;
reg  [215:0] snap_regs;
reg    [2:0] snap_dir  = 0;
wire  [15:0] snap_addr = net_addr[15:0] + 16'h3FE5;    // 27 -> 4000
wire         snap_ram  = snap_we && net_addr >= 27 && net_addr < 27 + 49152;
always @(posedge clk) begin
	if (snap_we && net_addr < 27) snap_regs <= {net_data, snap_regs[215:8]};
	if (snap) snap_dir <= '1; else if (snap_dir != 0) snap_dir <= snap_dir - 1'd1;    // a few clocks more after reset is released
end

// port F7: LS175
reg boot, f7q1, reloc, number_sel;
reg [2:0] border;

wire rom_bas0, rom_boot, rom_bas1, ram;
memory_map mem_map(.*);
wire p_fe, p_f7, p_8255, p_fdc, p_8251, p_f1;
wire p_pipe = pipe_on && a[7:3] == 5'b10100;    // A0-A7: not used by the original computer
port_map io_map(.a(a[7:0]), .fe(p_fe), .f7(p_f7), .c8255(p_8255), .fdc(p_fdc), .c8251(p_8251), .f1(p_f1));

wire [7:0] ram_do, rom_do, v_data;
wire [15:0] v_addr;
dpram2 #(16) mem_ram(.clk, .a_addr(snap ? snap_addr : a), .a_din(snap ? net_data : cpu_do), .a_we(snap ? snap_ram : ram & ~mreq_n & ~wr_n), .a_dout(ram_do), .b_addr(v_addr), .b_dout(v_data));
wire [7:0] unused;
dpram2 #(15) mem_rom(.clk, .a_addr(rom_addr), .a_din(rom_data), .a_we(rom_we), .a_dout(unused), .b_addr({rom_boot, rom_bas1, a[12:0]}), .b_dout(rom_do));

// tape deck: the LOAD routine in BAS0 (04C2-0604) is the same as in the ZX Spectrum
wire [211:0] cpu_regs;
wire         ear, tape_en;
// tape file from the menu or from the network; the address must stay with the source that loaded it
wire         net_load, net_we, net_tzx, net_auto;
reg          net_sel;
always @(posedge clk) if (tape_load) net_sel <= 0; else if (net_load) net_sel <= 1;
wire   [7:0] tape_do;
tape_deck tape_deck
(
	.clk, .ce(ce_cpu_p), .reset, .load(tape_load | net_load), .we(tape_load ? tape_we : net_we), .tzx(net_sel ? net_tzx : tape_tzx),
	.addr(net_sel ? net_addr : tape_addr), .data(net_sel ? net_data : tape_data), .auto_start(net_auto),
	.start(tape_start), .prev_blk(tape_prev), .next_blk(tape_next), .fast_load(tape_fast),
	.a, .m1(~m1_n & ~mreq_n), .fe_rd(p_fe & ~iorq_n & ~rd_n), .reg_b(cpu_regs[95:88]), .hdr_search(cpu_regs[111:96] == 16'h11 && !cpu_regs[7:0]),
	.rom(~boot & ~(reloc & f7q1)),
	.do_en(tape_en), .do_cpu(tape_do), .ear, .sound(tape_sound), .playing(tape_playing), .too_big(tape_too_big)
);

// Many ZX Spectrum programs point their IM 2 vector at 386E-3CFF, which is filled with FF in the Spectrum ROM.
// The Elwro has its own code there, so with this option a vector fetch (and nothing else) reads FF from that area.
// Between the interrupt acknowledge and the next opcode fetch, the CPU reads memory only for the vector.
reg  vector = 0;
always @(posedge clk) if (reset) vector <= 0; else if (!m1_n) vector <= ~iorq_n | (vector & mreq_n);
wire zx_vector = zx_vectors & vector & m1_n & ~boot & ~reloc & ~f7q1 & (a >= 16'h386E) & (a <= 16'h3CFF);

wire [7:0] kbd_data;
wire       help_on;
// joysticks: Kempston through the 8255, the others as keys
wire [4:0] kempston = (joy_mode1 == 0 ? joy1 : 5'd0) | (joy_mode2 == 0 ? joy2 : 5'd0);
function [9:0] joy_to_keys(input [1:0] mode, input [4:0] j);    // {row 0,9,8,7,6; row 1-5}
	case (mode)
		1: joy_to_keys = {j[1], j[0], j[2], j[3], j[4], 5'd0};
		2: joy_to_keys = {5'd0, j[4], j[3], j[2], j[0], j[1]};
		3: joy_to_keys = {j[2], j[3], j[0], 1'b0, j[4], j[1], 4'd0};
		default: joy_to_keys = 0;
	endcase
endfunction
wire [9:0] joy_keys = joy_to_keys(joy_mode1, joy1) | joy_to_keys(joy_mode2, joy2);
keyboard keyboard(.clk, .reset(reset | text_on), .ps2_key, .original(kbd_original), .cpj(reloc), .int_n, .help(help_on), .a, .joy_r3(joy_keys[4:0]), .joy_r4(joy_keys[9:5]), .data(kbd_data));

always @* begin
	cpu_di = 8'hFF;
	if (!iorq_n && !rd_n) begin
		if (p_fe)        cpu_di = number_sel ? {2'b11, ~net_number} : {kbd_data[7], ear, kbd_data[5:0]};
		// port DD bit 0: the printer took the character. There is no printer, but without this LPRINT would wait forever.
		else if (p_8255) cpu_di = (a[1:0] == 3) ? {3'b000, kempston} : (a[1:0] == 1) ? 8'h01 : 8'h00;
		else if (p_fdc)  cpu_di = fdc_do;
		else if (p_8251) cpu_di = net_do;
		else if (p_pipe) cpu_di = pipe_do;
	end
	else if (!mreq_n)    cpu_di = (reloc && f7q1 && !boot && !m1_n && a == 16'h0066) ? 8'hDF : zx_vector ? 8'hFF : tape_en ? tape_do : ram ? ram_do : rom_do;
end

// port F1: 0-1 motors, 2 TC, 3 run (0 = controller reset)
reg  [3:0] f1;
wire [7:0] fdc_do;
assign     motors = f1[1:0];
// A disk keeps turning for a while after its motor is switched off (4.8 s here). BACKUP, COMPRESS, DOCTOR and XFORMAT need that:
// they end each transfer with 0C, 08 on this port, which clears the motor bits, and start the motor again only for the next cylinder.
reg [25:0] spin0, spin1;
always @(posedge clk) begin
	spin0 <= reset ? 26'd0 : f1[0] ? 26'h3FFFFFF : spin0 - |spin0;
	spin1 <= reset ? 26'd0 : f1[1] ? 26'h3FFFFFF : spin1 - |spin1;
end
u765 #(20'd3500) fdc
(
	.clk_sys(clk), .ce(ce_cpu_p), .reset(reset | ~f1[3]), .ready(2'b11), .motor({|spin1, |spin0}), .available(2'b11), .tc(f1[2]), .fast(1'b1),
	.a0(a[0]), .nRD(~p_fdc | iorq_n | rd_n), .nWR(~p_fdc | iorq_n | wr_n), .din(cpu_do), .dout(fdc_do),
	.img_mounted, .img_wp, .img_size, .sd_lba, .sd_rd, .sd_wr, .sd_ack, .sd_buff_addr, .sd_buff_dout, .sd_buff_din, .sd_buff_wr
);

wire [7:0] net_do, pipe_do, rx_byte;
wire       term_on, screen_we, text_enable;
assign     text_on = text_enable & text_allowed;
textscreen textscreen(.clk, .reset(reset | ~term_on), .we(screen_we), .data(rx_byte), .enable(text_enable), .ce_pix(text_ce), .r(text_r), .g(text_g), .b(text_b), .hsync(text_hs), .vsync(text_vs), .de(text_de));
junet #(.UART(UART)) junet
(
	.clk, .ce(ce_cpu_p), .reset, .cs(p_8251 & ~iorq_n & m1_n), .rd(~rd_n), .wr(~wr_n), .a0(a[0]), .din(cpu_do), .dout(net_do),
	.pipe_cs(p_pipe & ~iorq_n & m1_n), .pipe_a(a[2:0]), .pipe_dout(pipe_do),
	.term_on, .screen_we, .rx_byte, .ps2_key, .text_on,
	.rxd(net_rx), .txd(net_tx), .active_led(net_led),
	.tape_load(net_load), .tape_we(net_we), .tape_tzx(net_tzx), .tape_auto(net_auto), .tape_addr(net_addr), .tape_data(net_data),
	.snap, .snap_we, .snap_start, .cpu_restart
);

reg old_wr;
wire io_wr = ~iorq_n & ~wr_n;
always @(posedge clk) begin
	old_wr <= io_wr;
	if (io_wr & ~old_wr) begin
		if (p_f7) {f7q1, boot, reloc, number_sel} <= cpu_do[7:4];
		if (p_f1) f1 <= cpu_do[3:0];
		if (p_fe) {speaker, mic, border}   <= cpu_do[4:0];
	end
	if (snap_start) {speaker, mic, border} <= {2'b00, snap_regs[214:212]};
	if (snap | cpu_restart) {f7q1, boot, reloc, number_sel} <= 0;
	if (reset) begin f1 <= 0; {f7q1, boot, reloc, number_sel} <= 0; {speaker, mic, border} <= 0; end
end

wire [3:0] color;
video video(.*);
help_screen help_screen(.clk, .ce_pix, .hblank, .vblank, .enable(help_on), .page(reloc), .color, .r, .g, .b);

`ifdef TRACE
// port trace for the simulator (compared with MAME)
reg sr;
wire io_rd = ~iorq_n & ~rd_n;
always @(posedge clk) begin
	sr <= io_rd;
	if (sr & ~io_rd & (p_fdc | p_f1 | p_f7 | p_8251)) $display("IN  %02X=%02X", a[7:0], cpu_di_l);
	if (io_wr & ~old_wr & (p_fdc | p_f1 | p_f7 | p_8251)) $display("OUT %02X=%02X", a[7:0], cpu_do);
end
reg [7:0] cpu_di_l;
always @(posedge clk) if (io_rd) cpu_di_l <= cpu_di;
`endif
endmodule
