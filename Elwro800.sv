// Elwro 800 Junior for MiSTer FPGA. License: GPL-3.0 or later.
module emu
(
	`include "sys/emu_ports.vh"
);
assign ADC_BUS  = 'Z;
assign USER_OUT = '1;
assign {UART_RTS, UART_DTR} = 0;
assign {SD_SCK, SD_MOSI, SD_CS} = 'Z;
assign {SDRAM_DQ, SDRAM_A, SDRAM_BA, SDRAM_CLK, SDRAM_CKE, SDRAM_DQML, SDRAM_DQMH, SDRAM_nWE, SDRAM_nCAS, SDRAM_nRAS, SDRAM_nCS} = 'Z;
assign {DDRAM_CLK, DDRAM_BURSTCNT, DDRAM_ADDR, DDRAM_DIN, DDRAM_BE, DDRAM_RD, DDRAM_WE} = '0;
assign {VGA_F1, VGA_SCALER, VGA_DISABLE, HDMI_FREEZE, HDMI_BLACKOUT, HDMI_BOB_DEINT} = '0;
assign {LED_DISK, LED_POWER, BUTTONS} = '0;
assign LED_USER = ioctl_download | (|motors) | tape_playing | net_led;

`include "build_id.v"
localparam CONF_STR = {
	"Elwro800;;",
	"-;",
	"S0,DSK,Floppy drive 1;",
	"S1,DSK,Floppy drive 2;",
	"-;",
	"F1,TAPTZX,Load tape;",
	"T[17],Tape: start/stop;",
	"T[18],Tape: previous block;",
	"T[19],Tape: next block;",
	"O[16],Fast TAP loading,Yes,No;",
	"O[15],Tape sound,Yes,No;",
	"-;",
	"F0,ROM,Load ROM;",
	"-;",
	"O[122:121],Aspect ratio,Original,Full screen,[ARC1],[ARC2];",
	"O[5:3],Scandoubler Fx,None,HQ2x,CRT 25%,CRT 50%,CRT 75%;",
	"-;",
	"O[14],Keyboard,IBM PC,Original Elwro;",
	"O[11:10],Joystick 1,Kempston,Sinclair 6-0,Sinclair 1-5,Cursor;",
	"O[13:12],Joystick 2,Sinclair 6-0,Sinclair 1-5,Cursor,Kempston;",
	"-;",
	"O[20],Spectrum interrupts,Yes,No;",
	"O[21],FujiNet and terminal,Yes,No;",
	"O[22],Terminal screen,80x25 (31 kHz),Elwro picture;",
	"O[9:6],JUNET number,1 (SD card folders),2 (teacher),3,4,5,6,7,8,9,10,11,12,13,14,15,16;",
	"-;",
	"R[0],Reset;",
	"J1,Fire;",
	"jn,A;",
	"jp,B;",
	"I,Tape file too big (limit 256 KB);",
	"V,v",`BUILD_DATE
};

wire         net_led, tape_playing, tape_sound, tape_too_big;
wire         clk_sys, pll_locked, forced_scandoubler, ioctl_download, ioctl_wr;
wire   [1:0] buttons;
wire [127:0] status;
wire  [10:0] ps2_key;
wire  [31:0] joystick_0, joystick_1;
wire  [21:0] gamma_bus;
wire  [15:0] ioctl_index;
wire  [26:0] ioctl_addr;
wire   [7:0] ioctl_dout;

wire   [1:0] img_mounted, sd_rd, sd_wr, sd_ack, motors;
wire         img_readonly, sd_buff_wr;
wire  [63:0] img_size;
wire  [31:0] sd_lba;
wire  [13:0] sd_buff_addr;
wire   [7:0] sd_buff_dout, sd_buff_din;

hps_io #(.CONF_STR(CONF_STR), .VDNUM(2)) hps_io
(
	.clk_sys(clk_sys), .HPS_BUS(HPS_BUS), .EXT_BUS(), .gamma_bus(gamma_bus),
	.forced_scandoubler(forced_scandoubler), .buttons(buttons), .status(status), .status_menumask(16'd0), .info_req(tape_too_big), .info(8'd1),
	.ioctl_download(ioctl_download), .ioctl_wr(ioctl_wr), .ioctl_index(ioctl_index), .ioctl_addr(ioctl_addr), .ioctl_dout(ioctl_dout), .ioctl_wait(1'b0),
	.img_mounted(img_mounted), .img_readonly(img_readonly), .img_size(img_size),
	.sd_lba('{sd_lba, sd_lba}), .sd_blk_cnt('{6'd0, 6'd0}), .sd_rd(sd_rd), .sd_wr(sd_wr), .sd_ack(sd_ack),
	.sd_buff_addr(sd_buff_addr), .sd_buff_dout(sd_buff_dout), .sd_buff_din('{sd_buff_din, sd_buff_din}), .sd_buff_wr(sd_buff_wr),
	.ps2_key(ps2_key), .joystick_0(joystick_0), .joystick_1(joystick_1)
);

pll pll(.refclk(CLK_50M), .rst(1'b0), .outclk_0(clk_sys), .locked(pll_locked));  // 56 MHz

reg [3:0] ce_div = 0;
always @(posedge clk_sys) ce_div <= ce_div + 1'd1;
wire ce_pix   = ce_div[2:0] == 0;
wire ce_cpu_p = ce_div == 4;
wire ce_cpu_n = ce_div == 12;

wire rom       = ioctl_download && !ioctl_index[5:0];
wire tape_file = ioctl_index[5:0] == 1;    // [7:6]: 0 = TAP, 1 = TZX
wire reset = RESET | status[0] | buttons[1] | rom | ~pll_locked;

wire [7:0] r, g, b;
wire hblank, vblank, hsync, vsync, speaker, mic;
elwro800 elwro
(
	.clk(clk_sys), .reset(reset), .ce_pix(ce_pix), .ce_cpu_p(ce_cpu_p), .ce_cpu_n(ce_cpu_n),
	.rom_we(rom & ioctl_wr & !ioctl_addr[26:15]), .rom_addr(ioctl_addr[14:0]), .rom_data(ioctl_dout),
	.ps2_key(ps2_key), .joy1(joystick_0[4:0]), .joy2(joystick_1[4:0]), .joy_mode1(status[11:10]), .joy_mode2(status[13:12] + 2'd1),
	.kbd_original(status[14]), .zx_vectors(~status[20]), .pipe_on(~status[21]), .text_allowed(~status[22]), .net_number({2'd0, status[9:6]} + 6'd1),
	.tape_load(ioctl_download & tape_file), .tape_we(ioctl_wr & tape_file), .tape_tzx(ioctl_index[6]), .tape_addr(ioctl_addr[24:0]), .tape_data(ioctl_dout),
	.tape_start(status[17]), .tape_prev(status[18]), .tape_next(status[19]), .tape_fast(~status[16]),
	.net_rx(UART_RXD), .net_tx(UART_TXD), .net_led(net_led),
	.tape_playing(tape_playing), .tape_sound(tape_sound), .tape_too_big(tape_too_big),
	.img_mounted(img_mounted), .img_wp(img_readonly), .img_size(img_size[31:0]), .sd_lba(sd_lba), .sd_rd(sd_rd), .sd_wr(sd_wr), .sd_ack(|sd_ack),
	.sd_buff_addr(sd_buff_addr[8:0]), .sd_buff_dout(sd_buff_dout), .sd_buff_din(sd_buff_din), .sd_buff_wr(sd_buff_wr), .motors(motors),
	.text_on, .text_ce, .text_hs, .text_vs, .text_de, .text_r, .text_g, .text_b,
	.r(r), .g(g), .b(b), .hblank(hblank), .vblank(vblank), .hsync(hsync), .vsync(vsync), .speaker(speaker), .mic(mic)
);

assign AUDIO_S = 0;
assign AUDIO_MIX = 0;
assign AUDIO_L = {1'b0, speaker, 1'b0, mic, tape_sound & ~status[15], 11'd0};    // beeper; MIC at 1/4 and tape at 1/8 of the volume
assign AUDIO_R = AUDIO_L;

wire [1:0] ar = status[122:121];
assign VIDEO_ARX  = (!ar) ? 12'd4 : (ar - 1'd1);
assign VIDEO_ARY  = (!ar) ? 12'd3 : 12'd0;
assign CLK_VIDEO  = clk_sys;
wire [2:0] filter = status[5:3];
assign VGA_SL = filter > 1 && !text_on ? filter[1:0] - 1'd1 : 2'd0;

video_mixer #(.LINE_LENGTH(360), .GAMMA(1)) video_mixer
(
	.CLK_VIDEO(CLK_VIDEO), .CE_PIXEL(mix_ce), .ce_pix(ce_pix),
	.scandoubler(filter != 0 || forced_scandoubler), .hq2x(filter == 1), .gamma_bus(gamma_bus),
	.R(r), .G(g), .B(b),
	.HSync(hsync), .VSync(vsync), .HBlank(hblank), .VBlank(vblank),
	.HDMI_FREEZE(1'b0), .freeze_sync(),
	.VGA_R(mix_r), .VGA_G(mix_g), .VGA_B(mix_b), .VGA_VS(mix_vs), .VGA_HS(mix_hs), .VGA_DE(mix_de)
);
// the terminal screen (640x416, 31 kHz) goes to the output without the scandoubler
wire       text_on, text_ce, text_hs, text_vs, text_de, mix_ce, mix_vs, mix_hs, mix_de;
wire [7:0] text_r, text_g, text_b, mix_r, mix_g, mix_b;
assign CE_PIXEL = text_on ? text_ce : mix_ce;
assign {VGA_R, VGA_G, VGA_B, VGA_VS, VGA_HS, VGA_DE} = text_on ? {text_r, text_g, text_b, text_vs, text_hs, text_de} : {mix_r, mix_g, mix_b, mix_vs, mix_hs, mix_de};
endmodule
