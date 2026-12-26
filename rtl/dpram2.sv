// Synchronous dual-port memory (BRAM)
module dpram2 #(parameter AW = 16)
(
	input               clk,
	input      [AW-1:0] a_addr,
	input         [7:0] a_din,
	input               a_we,
	output reg    [7:0] a_dout,
	input      [AW-1:0] b_addr,
	output reg    [7:0] b_dout
);
reg [7:0] mem[(1<<AW)-1:0] /* synthesis ramstyle = "no_rw_check" */;
always @(posedge clk) begin
	if (a_we) mem[a_addr] <= a_din;
	a_dout <= mem[a_addr];
end
always @(posedge clk) b_dout <= mem[b_addr];
endmodule
