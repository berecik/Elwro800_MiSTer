// Elwro 800 Junior dla MiSTer FPGA. Licencja: GPL-2.0 lub nowsza.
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
assign LED_USER = ioctl_download | (|silniki) | tas_gra | siec_praca;

`include "build_id.v"
localparam CONF_STR = {
	"Elwro800;;",
	"-;",
	"S0,DSK,Dyskietka w stacji 1;",
	"S1,DSK,Dyskietka w stacji 2;",
	"-;",
	"F1,TAPTZX,Wczytaj tasme;",
	"T[17],Tasma: start/stop;",
	"T[18],Tasma: poprzedni blok;",
	"T[19],Tasma: nastepny blok;",
	"O[16],Szybkie wczytywanie TAP,Tak,Nie;",
	"O[15],Dzwiek tasmy,Tak,Nie;",
	"-;",
	"F0,ROM,Wczytaj ROM;",
	"-;",
	"O[122:121],Proporcje obrazu,Oryginalne,Pelny ekran,[ARC1],[ARC2];",
	"O[5:3],Filtr obrazu,Brak,HQ2x,CRT 25%,CRT 50%,CRT 75%;",
	"-;",
	"O[14],Klawiatura,IBM PC (programisty),Oryginalna (maszynistki);",
	"O[11:10],Joystick 1,Kempston,Sinclair 6-0,Sinclair 1-5,Kursory;",
	"O[13:12],Joystick 2,Sinclair 6-0,Sinclair 1-5,Kursory,Kempston;",
	"-;",
	"O[9:6],Numer w sieci JUNET,1 (katalogi z karty),2 (nauczyciel),3,4,5,6,7,8,9,10,11,12,13,14,15,16;",
	"-;",
	"R[0],Reset;",
	"J1,Strzal;",
	"jn,A;",
	"jp,B;",
	"I,Plik tasmy za duzy (limit 256 KB);",
	"V,v",`BUILD_DATE
};

wire         siec_praca, tas_gra, tas_dzwiek, tas_za_duza;
wire         clk_sys, zegar_ok, forced_scandoubler, ioctl_download, ioctl_wr;
wire   [1:0] buttons;
wire [127:0] status;
wire  [10:0] ps2_key;
wire  [31:0] joystick_0, joystick_1;
wire  [21:0] gamma_bus;
wire  [15:0] ioctl_index;
wire  [26:0] ioctl_addr;
wire   [7:0] ioctl_dout;

wire   [1:0] img_mounted, sd_rd, sd_wr, sd_ack, silniki;
wire         img_readonly, sd_buff_wr;
wire  [63:0] img_size;
wire  [31:0] sd_lba;
wire  [13:0] sd_buff_addr;
wire   [7:0] sd_buff_dout, sd_buff_din;

hps_io #(.CONF_STR(CONF_STR), .VDNUM(2)) hps_io
(
	.clk_sys(clk_sys), .HPS_BUS(HPS_BUS), .EXT_BUS(), .gamma_bus(gamma_bus),
	.forced_scandoubler(forced_scandoubler), .buttons(buttons), .status(status), .status_menumask(16'd0), .info_req(tas_za_duza), .info(8'd1),
	.ioctl_download(ioctl_download), .ioctl_wr(ioctl_wr), .ioctl_index(ioctl_index), .ioctl_addr(ioctl_addr), .ioctl_dout(ioctl_dout), .ioctl_wait(1'b0),
	.img_mounted(img_mounted), .img_readonly(img_readonly), .img_size(img_size),
	.sd_lba('{sd_lba, sd_lba}), .sd_blk_cnt('{6'd0, 6'd0}), .sd_rd(sd_rd), .sd_wr(sd_wr), .sd_ack(sd_ack),
	.sd_buff_addr(sd_buff_addr), .sd_buff_dout(sd_buff_dout), .sd_buff_din('{sd_buff_din, sd_buff_din}), .sd_buff_wr(sd_buff_wr),
	.ps2_key(ps2_key), .joystick_0(joystick_0), .joystick_1(joystick_1)
);

pll pll(.refclk(CLK_50M), .rst(1'b0), .outclk_0(clk_sys), .locked(zegar_ok));   // 56 MHz

reg [3:0] dz = 0;
always @(posedge clk_sys) dz <= dz + 1'd1;
wire ce_pix   = dz[2:0] == 0;
wire ce_cpu_p = dz == 4;
wire ce_cpu_n = dz == 12;

wire rom = ioctl_download && !ioctl_index[5:0];
wire tas = ioctl_index[5:0] == 1;                            // [7:6]: 0 = TAP, 1 = TZX
wire reset = RESET | status[0] | buttons[1] | rom | ~zegar_ok;

wire [7:0] r, g, b;
wire hblank, vblank, hsync, vsync, glosnik, mic;
elwro800 elwro
(
	.clk(clk_sys), .reset(reset), .ce_pix(ce_pix), .ce_cpu_p(ce_cpu_p), .ce_cpu_n(ce_cpu_n),
	.rom_we(rom & ioctl_wr & !ioctl_addr[26:15]), .rom_adr(ioctl_addr[14:0]), .rom_dane(ioctl_dout),
	.ps2_key(ps2_key), .joy1(joystick_0[4:0]), .joy2(joystick_1[4:0]), .tryb1(status[11:10]), .tryb2(status[13:12] + 2'd1),
	.klaw_oryg(status[14]), .numer({2'd0, status[9:6]} + 6'd1),
	.tas_lad(ioctl_download & tas), .tas_we(ioctl_wr & tas), .tas_tzx(ioctl_index[6]), .tas_adr(ioctl_addr[24:0]), .tas_dane(ioctl_dout),
	.tas_start(status[17]), .tas_wstecz(status[18]), .tas_dalej(status[19]), .tas_szybko(~status[16]),
	.siec_rx(UART_RXD), .siec_tx(UART_TXD), .siec_praca(siec_praca),
	.tas_gra(tas_gra), .tas_dzwiek(tas_dzwiek), .tas_za_duza(tas_za_duza),
	.img_mounted(img_mounted), .img_wp(img_readonly), .img_size(img_size[31:0]), .sd_lba(sd_lba), .sd_rd(sd_rd), .sd_wr(sd_wr), .sd_ack(|sd_ack),
	.sd_buff_addr(sd_buff_addr[8:0]), .sd_buff_dout(sd_buff_dout), .sd_buff_din(sd_buff_din), .sd_buff_wr(sd_buff_wr), .silniki(silniki),
	.r(r), .g(g), .b(b), .hblank(hblank), .vblank(vblank), .hsync(hsync), .vsync(vsync), .glosnik(glosnik), .mic(mic)
);

assign AUDIO_S = 0;
assign AUDIO_MIX = 0;
assign AUDIO_L = {1'b0, glosnik, 1'b0, mic, tas_dzwiek & ~status[15], 11'd0};     // brzeczyk; MIC 1/4, tasma 1/8 glosnosci
assign AUDIO_R = AUDIO_L;

wire [1:0] ar = status[122:121];
assign VIDEO_ARX = (!ar) ? 12'd4 : (ar - 1'd1);
assign VIDEO_ARY = (!ar) ? 12'd3 : 12'd0;
assign CLK_VIDEO = clk_sys;
wire [2:0] filtr = status[5:3];
assign VGA_SL = filtr > 1 ? filtr[1:0] - 1'd1 : 2'd0;

video_mixer #(.LINE_LENGTH(360), .GAMMA(1)) video_mixer
(
	.CLK_VIDEO(CLK_VIDEO), .CE_PIXEL(CE_PIXEL), .ce_pix(ce_pix),
	.scandoubler(filtr != 0 || forced_scandoubler), .hq2x(filtr == 1), .gamma_bus(gamma_bus),
	.R(r), .G(g), .B(b),
	.HSync(hsync), .VSync(vsync), .HBlank(hblank), .VBlank(vblank),
	.HDMI_FREEZE(1'b0), .freeze_sync(),
	.VGA_R(VGA_R), .VGA_G(VGA_G), .VGA_B(VGA_B), .VGA_VS(VGA_VS), .VGA_HS(VGA_HS), .VGA_DE(VGA_DE)
);
endmodule
