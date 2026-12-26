// JUNET network: 8251A in synchronous mode and a bridge to the junetd program (UART).
// Byte-level model: the line carries one character in 576 CPU clocks (54.7 kbit/s, 9 bits).
// Transmitted characters come back to the computer's own receiver, as on the real shared bus (the ROM checks the echo).
// BUSY line: the computer holds it through RTS, the bridge from the start of a computer frame to the end of the reply.
// Bridge -> junetd: bytes of the computer without sync characters; 7D 01 = start of frame, 7D 5D = byte 7D.
// junetd -> bridge: frame bytes; 7D 5D = byte 7D, 7D 02 = end of frame (send it), 7D 03 = release the bus, 7D 04 = clear.
// Tape: 7D 05 (TAP) or 7D 06 (TZX), file bytes, 7D 07 = end, BASIC runs LOAD "" by itself, 7D 08 = eject the tape.
// Snapshot: 7D 09, 27 register bytes, 48 KB of memory from 4000, 7D 0A = run. 7D 0B = restart the CPU (starts BASIC).
module junet #(parameter UART = 243, parameter CHAR = 576)   // UART: clk cycles per bit
(
	input            clk, ce, reset,  // ce = 3.5 MHz
	input            cs, rd, wr, a0,  // rd and wr: high for the whole CPU cycle
	input      [7:0] din,
	output     [7:0] dout,
	input            rxd,
	output           txd,
	output           active_led,    // transfer in progress (LED)
	output reg       tape_load, tape_we, tape_tzx, tape_auto,  // tape file from the network
	output reg       snap, snap_we, snap_start, cpu_restart,  // snapshot: loading, byte write, run
	output reg [24:0] tape_addr,
	output reg [7:0] tape_data
);
// ---- 8251A
reg  [1:0] cfg;          // 0: mode, 1-2: sync characters, 3: commands
reg        single_sync;  // single sync character
reg  [7:0] sync1, sync2, tx_buf, rx_buf;
reg        tx_en, rts, rx_en, hunt, tx_full, tx_active, tx_started, rx_ready, syndet, oe;
reg        phase;    // which sync character is next
reg  [7:0] tx_char, prev_char;
reg  [9:0] slot_cnt;
reg        old_rd, old_wr;
wire       busy = rts | br_hold;
assign     dout       = a0 ? {~busy, syndet, 1'b0, oe, 1'b0, ~tx_full & ~tx_active, rx_ready, ~tx_full} : rx_buf;
assign     active_led = busy;
wire       wr_end = old_wr & ~(cs & wr), rd_end = old_rd & ~(cs & rd);
reg        a0_l;
reg  [7:0] din_l;
wire       slot = ce && slot_cnt == CHAR - 1;

// ---- bridge transmitter (reply of junetd)
reg  [9:0] fw, fr;
reg  [7:0] fifo[0:1023], fifo_q;
reg        esc, br_send, br_hold, br_sending;
reg  [4:0] lead_in;    // sync characters before the frame
reg  [2:0] tail;
reg        br_phase;
reg [21:0] hold_timer;    // time allowed for junetd: about 1.2 s
always @(posedge clk) fifo_q <= fifo[fr];
wire [7:0] br_char = (lead_in != 0 || tail != 0) ? (br_phase ? 8'h88 : 8'h80) : fifo_q;
wire [7:0] line = tx_active ? tx_char : br_sending ? br_char : 8'hFF;

// ---- UART
reg  [9:0] ut_cnt, ur_cnt;
reg  [9:0] ut_reg = '1;
reg  [3:0] ut_bit = 0, ur_bit = 0;
reg  [7:0] ur_reg, ur_data;
reg        ur_valid;
reg  [2:0] rx_s = '1;
reg  [7:0] queue[0:63];    // queue to junetd
reg  [5:0] queue_w = 0, queue_r = 0;
reg  [7:0] push1, push2;
reg  [1:0] push_cnt;
assign txd = ut_reg[0];
always @(posedge clk) begin
	rx_s <= {rx_s[1:0], rxd};
	ur_valid <= 0;
	if (ur_bit == 0) begin
		if (~rx_s[2]) begin ur_bit <= 1; ur_cnt <= UART / 2; end
	end
	else if (ur_cnt != 0) ur_cnt <= ur_cnt - 1'd1;
	else begin
		ur_cnt <= UART - 1;
		ur_bit <= ur_bit + 1'd1;
		if (ur_bit == 1 && rx_s[2]) ur_bit <= 0;    // glitch instead of a start bit
		if (ur_bit >= 2 && ur_bit <= 9) ur_reg <= {rx_s[2], ur_reg[7:1]};
		if (ur_bit == 10) begin ur_bit <= 0; ur_data <= ur_reg; ur_valid <= rx_s[2]; end
	end
	if (ut_bit != 0) begin
		if (ut_cnt != 0) ut_cnt <= ut_cnt - 1'd1;
		else begin ut_cnt <= UART - 1; ut_reg <= {1'b1, ut_reg[9:1]}; ut_bit <= ut_bit - 1'd1; end
	end
	else if (queue_w != queue_r) begin ut_reg <= {1'b1, queue[queue_r], 1'b0}; queue_r <= queue_r + 1'd1; ut_bit <= 10; ut_cnt <= UART - 1; end
	if (push_cnt != 0) begin queue[queue_w] <= push_cnt == 2 ? push1 : push2; queue_w <= queue_w + 1'd1; end
	if (reset) begin queue_r <= 0; queue_w <= 0; end
end

always @(posedge clk) begin
	old_wr <= cs & wr; old_rd <= cs & rd;
	if (cs & (wr | rd)) begin a0_l <= a0; din_l <= din; end
	if (push_cnt != 0) push_cnt <= push_cnt - 1'd1;
	if (ce) slot_cnt <= slot ? 10'd0 : slot_cnt + 1'd1;

	// end of a character on the bus
	if (slot) begin
		prev_char <= line;
		if (rx_en) begin
			if (hunt) begin
				if (single_sync ? line == sync1 : (prev_char == sync1 && line == sync2)) begin hunt <= 0; syndet <= 1; end
			end
			else begin rx_buf <= line; rx_ready <= 1; if (rx_ready) oe <= 1; end
		end
		// next character of the computer: from the buffer, or an inserted sync
		if (tx_full) begin tx_char <= tx_buf; tx_full <= 0; tx_active <= 1; tx_started <= 1; phase <= 0; end
		else if (tx_en & tx_started) begin tx_char <= phase & ~single_sync ? sync2 : sync1; phase <= ~phase; tx_active <= 1; end
		else begin tx_active <= 0; tx_started <= 0; end
		// next character of the bridge
		if (br_sending) begin
			br_phase <= ~br_phase;
			if (lead_in != 0) lead_in <= lead_in - 1'd1;
			else if (tail != 0) begin
				tail <= tail - 1'd1;
				if (tail == 1) begin br_sending <= 0; br_send <= 0; br_hold <= 0; fw <= 0; fr <= 0; end
			end
			else begin fr <= fr + 1'd1; if (fr + 10'd1 == fw) begin tail <= 2; br_phase <= 0; end end
		end
		else if (br_send & ~rts) begin br_sending <= 1; lead_in <= 16; br_phase <= 0; end
	end

	// CPU
	if (rd_end) begin
		if (a0_l) syndet <= 0;
		else      rx_ready <= 0;
	end
	if (wr_end) begin
		if (~a0_l) begin
			tx_buf <= din_l; tx_full <= 1;
			if (din_l == 8'h7D) begin push1 <= 8'h7D; push2 <= 8'h5D; push_cnt <= 2; end else begin push2 <= din_l; push_cnt <= 1; end
		end
		else case (cfg)
			0: begin single_sync <= din_l[7]; cfg <= din_l[1:0] == 0 ? 2'd1 : 2'd3; end
			1: begin sync1       <= din_l; cfg <= single_sync ? 2'd3 : 2'd2; end
			2: begin sync2       <= din_l; cfg <= 3; end
			3: if (din_l[6]) begin cfg <= 0; tx_en <= 0; rts <= 0; rx_en <= 0; hunt <= 0; tx_full <= 0; rx_ready <= 0; syndet <= 0; oe <= 0; end
			else begin
				tx_en <= din_l[0]; rx_en <= din_l[2]; rts <= din_l[5];
				if (din_l[4]) oe <= 0;
				if (din_l[7]) begin hunt <= 1; syndet <= 0; rx_ready <= 0; prev_char <= 0; end
				if (din_l[0] & ~tx_en) begin    // start of a computer frame
					push1 <= 8'h7D; push2 <= 8'h01; push_cnt <= 2;
					br_hold <= 1; hold_timer <= '1; br_sending <= 0; br_send <= 0; fw <= 0; fr <= 0; tail <= 0; lead_in <= 0; esc <= 0;
				end
			end
		endcase
	end

	// commands and data from junetd
	{tape_we, tape_auto, snap_we, snap_start, cpu_restart} <= 0;
	if (tape_we | snap_we) tape_addr <= tape_addr + 1'd1;
	if (br_hold & ~rts & ~br_sending & ce) begin
		if (hold_timer != 0) hold_timer <= hold_timer - 1'd1; else begin br_hold <= 0; fw <= 0; fr <= 0; br_send <= 0; end
	end
	if (ur_valid) begin
		esc <= 0;
		if (~esc && ur_data == 8'h7D) esc <= 1;
		else if (esc && ur_data != 8'h5D) case (ur_data)
			2: if (br_hold && fw != 0) br_send <= 1;
			3: begin br_hold <= 0; br_send <= 0; br_sending <= 0; fw <= 0; fr <= 0; end
			4: begin br_send <= 0; br_sending <= 0; fw <= 0; fr <= 0; end
			5, 6: begin tape_load <= 1; tape_tzx <= ~ur_data[0]; tape_addr <= 0; end
			7: begin tape_load <= 0; tape_auto <= tape_load; end
			8: begin tape_load <= 0; tape_addr <= 0; end
			9: begin snap <= 1; tape_addr <= 0; end
			10: begin snap <= 0; snap_start <= snap; end
			11: cpu_restart <= 1;
			default:;
		endcase
		else if (snap) begin tape_data <= esc ? 8'h7D : ur_data; snap_we <= 1; end
		else if (tape_load) begin tape_data <= esc ? 8'h7D : ur_data; tape_we <= 1; end
		else if (br_hold & ~br_send) begin fifo[fw] <= esc ? 8'h7D : ur_data; fw <= fw + 1'd1; end
	end
	if (reset) begin
		{snap, snap_we, snap_start, cpu_restart, tape_load, tape_we, tape_auto, tape_tzx, tape_addr} <= 0;
		cfg <= 0; single_sync <= 0; tx_en <= 0; rts <= 0; rx_en <= 0; hunt <= 0; tx_full <= 0; tx_active <= 0; tx_started <= 0; rx_ready <= 0;
		syndet <= 0; oe <= 0; push_cnt <= 0; br_hold <= 0; br_send <= 0; br_sending <= 0; fw <= 0; fr <= 0; esc <= 0; tail <= 0; lead_in <= 0; slot_cnt <= 0;
	end
end
endmodule
