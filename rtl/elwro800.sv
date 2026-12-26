// Elwro 800 Junior: procesor, pamiec, porty. Zegary (ce_*) daje modul nadrzedny.
module elwro800 #(parameter UART = 243)
(
	input             clk, reset,
	input             ce_pix,             // 7 MHz
	input             ce_cpu_p, ce_cpu_n, // 3,5 MHz, na przemian
	input             rom_we,             // boot.rom: BAS0, BAS1, BOOT po 8 KB
	input      [14:0] rom_adr,
	input       [7:0] rom_dane,
	input      [10:0] ps2_key,
	input       [4:0] joy1, joy2,         // strzal, gora, dol, lewo, prawo
	input       [1:0] tryb1, tryb2,       // 0 Kempston, 1 Sinclair 6-0, 2 Sinclair 1-5, 3 kursory 5-8 i 0
	input             klaw_oryg,          // uklad klawiatury: 0 = IBM PC, 1 = oryginalny
	input       [5:0] numer,              // numer w sieci JUNET
	// magnetofon: plik TAP lub TZX
	input             tas_lad, tas_we, tas_tzx,           // wczytywanie pliku, zapis bajtu, rodzaj
	input      [24:0] tas_adr,
	input       [7:0] tas_dane,
	input             tas_start, tas_wstecz, tas_dalej,   // zbocze: start/stop, poprzedni i nastepny blok
	input             tas_szybko,                         // szybkie wczytywanie TAP przez procedure z ROM-u
	output            tas_gra, tas_dzwiek, tas_za_duza,
	// siec JUNET: UART do programu junetd
	input             siec_rx,
	output            siec_tx, siec_praca,
	// stacje dyskow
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
	output      [1:0] silniki,
	output      [7:0] r, g, b,
	output            hblank, vblank, hsync, vsync,
	output reg        glosnik, mic
);
wire [15:0] a;
wire  [7:0] cpu_do;
wire        m1_n, mreq_n, iorq_n, rd_n, wr_n, rfsh_n, int_n;
reg   [7:0] cpu_di;

T80pa cpu
(
	.RESET_n(~reset), .CLK(clk), .CEN_p(ce_cpu_p), .CEN_n(ce_cpu_n),
	.WAIT_n(1'b1), .INT_n(int_n), .NMI_n(1'b1), .BUSRQ_n(1'b1),
	.M1_n(m1_n), .MREQ_n(mreq_n), .IORQ_n(iorq_n), .RD_n(rd_n), .WR_n(wr_n), .RFSH_n(rfsh_n),
	.HALT_n(), .BUSAK_n(), .OUT0(1'b0), .A(a), .DI(cpu_di), .DO(cpu_do),
	.REG(rej), .DIRSet(1'b0), .DIR(212'd0)
);

// port F7: LS175
reg boot, f7q1, relok, nr;
reg [2:0] ramka;

wire rom_bas0, rom_boot, rom_bas1, ram;
mapa_pamieci mapa_p(.*);
wire p_fe, p_f7, p_8255, p_fdc, p_8251, p_f1;
mapa_portow mapa_io(.a(a[7:0]), .fe(p_fe), .f7(p_f7), .c8255(p_8255), .fdc(p_fdc), .c8251(p_8251), .f1(p_f1));

wire [7:0] ram_do, rom_do, v_dane;
wire [15:0] v_adr;
pamiec2p #(16) mem_ram(.clk, .a_adr(a), .a_we_dane(cpu_do), .a_we(ram & ~mreq_n & ~wr_n), .a_dane(ram_do), .b_adr(v_adr), .b_dane(v_dane));
wire [7:0] nic;
pamiec2p #(15) mem_rom(.clk, .a_adr(rom_adr), .a_we_dane(rom_dane), .a_we(rom_we), .a_dane(nic), .b_adr({rom_boot, rom_bas1, a[12:0]}), .b_dane(rom_do));

// magnetofon: procedura LOAD w BAS0 (04C2-0604) jest taka sama jak w ZX Spectrum
wire [211:0] rej;
wire         ear, tas_en;
wire   [7:0] tas_do;
tasma tasma
(
	.clk, .ce(ce_cpu_p), .reset, .lad(tas_lad), .we(tas_we), .tzx(tas_tzx), .adr(tas_adr), .dane(tas_dane),
	.start(tas_start), .wstecz(tas_wstecz), .dalej(tas_dalej), .szybko(tas_szybko),
	.a, .m1(~m1_n & ~mreq_n), .fe_rd(p_fe & ~iorq_n & ~rd_n), .rej_b(rej[95:88]), .naglowek(rej[111:96] == 16'h11 && !rej[7:0]),
	.rom(~boot & ~(relok & f7q1)),
	.do_en(tas_en), .do_cpu(tas_do), .ear, .dzwiek(tas_dzwiek), .gra(tas_gra), .za_duza(tas_za_duza)
);

wire [7:0] klaw;
wire       pomoc_wl;
// joysticki: Kempston przez 8255, pozostale jako klawisze
wire [4:0] kempston = (tryb1 == 0 ? joy1 : 5'd0) | (tryb2 == 0 ? joy2 : 5'd0);
function [9:0] klawisze(input [1:0] tryb, input [4:0] j);        // {rzad 0,9,8,7,6; rzad 1-5}
	case (tryb)
		1: klawisze = {j[1], j[0], j[2], j[3], j[4], 5'd0};
		2: klawisze = {5'd0, j[4], j[3], j[2], j[0], j[1]};
		3: klawisze = {j[2], j[3], j[0], 1'b0, j[4], j[1], 4'd0};
		default: klawisze = 0;
	endcase
endfunction
wire [9:0] jk = klawisze(tryb1, joy1) | klawisze(tryb2, joy2);
klawiatura klawiatura(.clk, .reset, .ps2_key, .oryg(klaw_oryg), .cpj(relok), .int_n, .pomoc(pomoc_wl), .a, .joy_r3(jk[4:0]), .joy_r4(jk[9:5]), .dane(klaw));

always @* begin
	cpu_di = 8'hFF;
	if (!iorq_n && !rd_n) begin
		if (p_fe)        cpu_di = nr ? {2'b11, ~numer} : {klaw[7], ear, klaw[5:0]};
		else if (p_8255) cpu_di = (a[1:0] == 3) ? {3'b000, kempston} : 8'h00;
		else if (p_fdc)  cpu_di = fdc_do;
		else if (p_8251) cpu_di = siec_do;
	end
	else if (!mreq_n)    cpu_di = (relok && f7q1 && !boot && !m1_n && a == 16'h0066) ? 8'hDF : tas_en ? tas_do : ram ? ram_do : rom_do;
end

// port F1: 0-1 silniki, 2 TC, 3 praca (0 = reset kontrolera)
reg  [3:0] f1;
wire [7:0] fdc_do;
assign     silniki = f1[1:0];
u765 #(20'd3500) fdc
(
	.clk_sys(clk), .ce(ce_cpu_p), .reset(reset | ~f1[3]), .ready(2'b11), .motor(f1[1:0]), .available(2'b11), .tc(f1[2]), .fast(1'b1),
	.a0(a[0]), .nRD(~p_fdc | iorq_n | rd_n), .nWR(~p_fdc | iorq_n | wr_n), .din(cpu_do), .dout(fdc_do),
	.img_mounted, .img_wp, .img_size, .sd_lba, .sd_rd, .sd_wr, .sd_ack, .sd_buff_addr, .sd_buff_dout, .sd_buff_din, .sd_buff_wr
);

wire [7:0] siec_do;
junet #(.UART(UART)) junet
(
	.clk, .ce(ce_cpu_p), .reset, .cs(p_8251 & ~iorq_n & m1_n), .rd(~rd_n), .wr(~wr_n), .a0(a[0]), .din(cpu_do), .dout(siec_do),
	.rxd(siec_rx), .txd(siec_tx), .praca(siec_praca)
);

reg stary_wr;
wire io_wr = ~iorq_n & ~wr_n;
always @(posedge clk) begin
	stary_wr <= io_wr;
	if (io_wr & ~stary_wr) begin
		if (p_f7) {f7q1, boot, relok, nr} <= cpu_do[7:4];
		if (p_f1) f1 <= cpu_do[3:0];
		if (p_fe) {glosnik, mic, ramka}   <= cpu_do[4:0];
	end
	if (reset) begin f1 <= 0; {f7q1, boot, relok, nr} <= 0; {glosnik, mic, ramka} <= 0; end
end

wire [3:0] kolor;
obraz obraz(.*);
pomoc pomoc(.clk, .ce_pix, .hblank, .vblank, .wl(pomoc_wl), .strona(relok), .kolor, .r, .g, .b);

`ifdef SLAD
// slad portow dla symulatora (porownanie z MAME)
reg sr;
wire io_rd = ~iorq_n & ~rd_n;
always @(posedge clk) begin
	sr <= io_rd;
	if (sr & ~io_rd & (p_fdc | p_f1 | p_f7 | p_8251)) $display("IN  %02X=%02X", a[7:0], cpu_di_l);
	if (io_wr & ~stary_wr & (p_fdc | p_f1 | p_f7 | p_8251)) $display("OUT %02X=%02X", a[7:0], cpu_do);
end
reg [7:0] cpu_di_l;
always @(posedge clk) if (io_rd) cpu_di_l <= cpu_di;
`endif
endmodule
