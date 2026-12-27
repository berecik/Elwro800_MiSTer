// Two byte pipes to the junetd program, which shares the UART with JUNET (junet.sv).
// Ports A0-A2: the pipe of the FujiNet S-100 card, so CP/M programs built with fujinet-lib (bus/s100) find it by themselves.
//   A0 read: next byte, write: send a byte; A1 read: status {available, 010110, transmitter full}, write: bit 3 = flush;
//   A2 read: milliseconds modulo 256.
// Ports A4-A5: terminal for the CP/J console (TERM.COM).
//   A4 read: next key, write: send a character; A5 read: status {available, 101001, transmitter full}, write: bit 0 = terminal on.
// Each access makes at most one entry for the transmit queue: {channel, byte}; channel 3 = command.
module pipe #(parameter MS = 56000)   // clk cycles per millisecond
(
	input            clk, reset,
	input            cs, rd, wr,      // rd and wr: high for the whole CPU cycle
	input      [2:0] a,
	input      [7:0] din,
	output reg [7:0] dout,
	// received bytes
	input            pipe_we, term_we,
	input      [7:0] rx_data,
	// transmit queue
	input            tx_full,
	output reg       term_on,         // the CP/J console is on the terminal
	output reg       push,
	output reg [9:0] push_data
);
reg [10:0] pw = 0, pr = 0;
reg  [7:0] tw = 0, tr = 0;
reg  [7:0] pipe_mem[0:2047], term_mem[0:255], pipe_q, term_q, ms;
reg [15:0] ms_cnt;
always @(posedge clk) begin
	if (pipe_we) pipe_mem[pw] <= rx_data;
	pipe_q <= pipe_mem[pr];
end
always @(posedge clk) begin
	if (term_we) term_mem[tw] <= rx_data;
	term_q <= term_mem[tr];
end
always @* case (a)
	0: dout = pw != pr ? pipe_q : 8'hFF;
	1: dout = {pw != pr, 6'b010110, tx_full};
	2: dout = ms;
	4: dout = tw != tr ? term_q : 8'hFF;
	5: dout = {tw != tr, 6'b101001, tx_full};
	default: dout = 8'hFF;
endcase

reg       old_rd, old_wr;
reg [2:0] a_l;
reg [7:0] din_l;
reg [1:0] hello = 0;
always @(posedge clk) begin
	old_rd <= cs & rd; old_wr <= cs & wr;
	if (cs & (rd | wr)) begin a_l <= a; din_l <= din; end
	push <= 0;
	if (ms_cnt == MS - 1) begin ms_cnt <= 0; ms <= ms + 1'd1; end else ms_cnt <= ms_cnt + 1'd1;
	if (pipe_we) pw <= pw + 1'd1;
	if (term_we) tw <= tw + 1'd1;
	if (old_rd & ~(cs & rd)) case (a_l)    // junetd counts the bytes on their way, so it must know when they have been read
		0: if (pw != pr) begin pr <= pr + 1'd1; if (&pr[6:0]) begin push <= 1; push_data <= {2'd3, 8'h18}; end end
		4: if (tw != tr) begin tr <= tr + 1'd1; push <= 1; push_data <= {2'd3, 8'h17}; end
		default:;
	endcase
	if (old_wr & ~(cs & wr)) case (a_l)
		0: begin push <= 1; push_data <= {2'd1, din_l}; end
		1: if (din_l[3]) begin pr <= 0; pw <= 0; push <= 1; push_data <= {2'd3, 8'h14}; end
		4: begin push <= 1; push_data <= {2'd2, din_l}; end
		5: begin term_on <= din_l[0]; tr <= 0; tw <= 0; push <= 1; push_data <= {2'd3, din_l[0] ? 8'h15 : 8'h16}; end
		default:;
	endcase
	if (reset) begin
		pr <= 0; pw <= 0; tr <= 0; tw <= 0; push <= 0; ms <= 0; ms_cnt <= 0; hello <= 3; term_on <= 0;
	end
	else if (hello != 0) begin    // tell junetd about the reset
		hello <= hello - 1'd1;
		if (hello == 1) begin push <= 1; push_data <= {2'd3, 8'h13}; end
	end
end
endmodule
