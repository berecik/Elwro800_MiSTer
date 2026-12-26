// Address decoders, equivalent to the 74S474 PROMs (checked by sim/test_maps.cpp)
module memory_map
(
	input  [15:0] a,
	input         boot, f7q1, reloc,
	output        rom_bas0, rom_boot, rom_bas1, ram
);
wire str0 = a[15:13] == 3'b000;
wire str1 = a[15:13] == 3'b001;
assign rom_bas0 = str0 & ~boot & ~(reloc & f7q1);
assign rom_boot = str0 & boot;
assign rom_bas1 = str1 & (boot == f7q1);
assign ram      = ~(rom_bas0 | rom_boot | rom_bas1);
endmodule

module port_map
(
	input  [7:0] a,
	output       fe, f7, c8255, fdc, c8251, f1
);
assign fe    = a == 8'hFE || a == 8'hFB || a == 8'h7F;
assign f7    = a == 8'hF7;
assign c8255 = a == 8'h1F || a[7:2] == 6'b110111;
assign fdc   = a[7:1] == 7'b1110111;
assign c8251 = a[7:1] == 7'b1011111;
assign f1    = a == 8'hF1;
endmodule
