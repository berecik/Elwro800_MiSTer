// Pamiec dwuportowa synchroniczna (BRAM)
module pamiec2p #(parameter AW = 16)
(
	input               clk,
	input      [AW-1:0] a_adr,
	input         [7:0] a_we_dane,
	input               a_we,
	output reg    [7:0] a_dane,
	input      [AW-1:0] b_adr,
	output reg    [7:0] b_dane
);
reg [7:0] mem[(1<<AW)-1:0] /* synthesis ramstyle = "no_rw_check" */;
always @(posedge clk) begin
	if (a_we) mem[a_adr] <= a_we_dane;
	a_dane <= mem[a_adr];
end
always @(posedge clk) b_dane <= mem[b_adr];
endmodule
