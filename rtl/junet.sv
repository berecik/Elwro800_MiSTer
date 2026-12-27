// JUNET network: 8251A in synchronous mode and a bridge to the junetd program (UART).
// Byte-level model: the line carries one character in 576 CPU clocks (54.7 kbit/s, 9 bits).
// Transmitted characters come back to the computer's own receiver, as on the real shared bus (the ROM checks the echo).
// BUSY line: the computer holds it through RTS, the bridge from the start of a computer frame to the end of the reply.
// Bridge -> junetd: bytes of the computer without sync characters; 7D 01 = start of frame, 7D 5D = byte 7D.
// Both ways: 7D 10, 7D 11, 7D 12 = the next bytes belong to JUNET, to the FujiNet pipe, to the terminal (pipe.sv). 7D 01 also selects JUNET.
// junetd -> bridge: 7D 13 = the next bytes are commands of the terminal screen (textscreen.sv).
// Bridge -> junetd: 7D 80-9F, 7D A0-BF = a key pressed or released on the terminal screen.
// Bridge -> junetd, from pipe.sv: 7D 13 = reset, 7D 14 = pipe flushed, 7D 15/16 = terminal on/off, 7D 17 = one key read, 7D 18 = 128 pipe bytes read.
// junetd -> bridge: frame bytes; 7D 5D = byte 7D, 7D 02 = end of frame (send it), 7D 03 = release the bus, 7D 04 = clear.
// Tape: 7D 05 (TAP) or 7D 06 (TZX), file bytes, 7D 07 = end, BASIC runs LOAD "" by itself, 7D 08 = eject the tape.
// Snapshot: 7D 09, 27 register bytes, 48 KB of memory from 4000, 7D 0A = run. 7D 0B = restart the CPU (starts BASIC).
module junet #(parameter UART = 243, parameter CHAR = 576)   // UART: clk cycles per bit
(
	input            clk, ce, reset,  // ce = 3.5 MHz
	input            cs, rd, wr, a0,  // rd and wr: high for the whole CPU cycle
	input            pipe_cs,         // ports A0-A7
	input      [2:0] pipe_a,
	output     [7:0] pipe_dout,
	output           term_on,         // the CP/J console is on the terminal
	output           screen_we,       // bytes for textscreen.sv
	output     [7:0] rx_byte,
	input     [10:0] ps2_key,         // sent to junetd while its screen is shown
	input            text_on,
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
reg  [1:0] rx_chan;    // channel of the bytes from junetd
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
reg  [9:0] queue[0:511], queue_q;    // queue to junetd: {channel, byte}, channel 3 = command
reg  [8:0] queue_w = 0, queue_r = 0;
reg  [1:0] tx_chan = 0;       // the channel junetd knows about
reg  [1:0] tx_step = 0;       // 0 idle, 1 entry read from memory, 2 entry ready, 3 second byte
reg  [7:0] tx_second;
reg        push;
reg  [9:0] push_data;
wire       pipe_push;
assign     screen_we = rx_plain && rx_chan == 3;
assign     rx_byte = esc ? 8'h7D : ur_data;
wire       rx_plain = ur_valid & (esc ? ur_data == 8'h5D : ur_data != 8'h7D);
wire       pipe_we = rx_plain && rx_chan == 1, term_we = rx_plain && rx_chan == 2;
wire [9:0] pipe_push_data;
wire [8:0] queue_used = queue_w - queue_r;
reg        queue_full;
reg        key_toggle = 0;
reg  [1:0] key_step = 0;
reg  [9:0] key;
pipe #(.MS(UART * 230)) pipe
(
	.clk, .reset, .cs(pipe_cs), .rd, .wr, .a(pipe_a), .din, .dout(pipe_dout), .pipe_we(pipe_we), .term_we(term_we), .rx_data(rx_byte),
	.tx_full(queue_full), .term_on, .push(pipe_push), .push_data(pipe_push_data)
);
always @(posedge clk) begin
	if (push | pipe_push | key_step != 0) queue[queue_w] <= push ? push_data : pipe_push ? pipe_push_data : {2'd3, key_step == 2 ? {3'b100, key[9:5]} : {3'b101, key[4:0]}};
	queue_q <= queue[queue_r];
end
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
	else case (tx_step)
		0: if (queue_w != queue_r) tx_step <= 1; else if (tx_chan != 0) tx_chan <= 3;    // after a pause the channel is sent again
		1: tx_step <= 2;
		2: begin
			ut_bit <= 10; ut_cnt <= UART - 1;
			if (queue_q[9:8] == 3 || (queue_q[9:8] == tx_chan && queue_q[7:0] == 8'h7D)) begin
				ut_reg <= {1'b1, 8'h7D, 1'b0}; tx_second <= queue_q[9:8] == 3 ? queue_q[7:0] : 8'h5D; tx_step <= 3; queue_r <= queue_r + 1'd1;
				if (queue_q == {2'd3, 8'h01}) tx_chan <= 0;
			end
			else if (queue_q[9:8] != tx_chan) begin
				ut_reg <= {1'b1, 8'h7D, 1'b0}; tx_second <= {6'b000100, queue_q[9:8]}; tx_step <= 3; tx_chan <= queue_q[9:8];
			end
			else begin ut_reg <= {1'b1, queue_q[7:0], 1'b0}; queue_r <= queue_r + 1'd1; tx_step <= 0; end
		end
		3: begin ut_reg <= {1'b1, tx_second, 1'b0}; ut_bit <= 10; ut_cnt <= UART - 1; tx_step <= 0; end
	endcase
	if (push | pipe_push | key_step != 0) queue_w <= queue_w + 1'd1;
	// a key of the PS/2 keyboard: two commands, 100 pressed extended code[7:5] and 101 code[4:0]
	key_toggle <= ps2_key[10];
	if (key_toggle != ps2_key[10] && term_on && (text_on || ps2_key[8:0] == 9'h078)) begin key <= ps2_key[9:0]; key_step <= 2; end    // 078 = F11
	else if (key_step != 0 && ~push && ~pipe_push) key_step <= key_step - 1'd1;
	queue_full <= queue_used > 9'd448;
	if (reset) begin queue_r <= 0; queue_w <= 0; tx_step <= 0; tx_chan <= 3; key_step <= 0; end
end

always @(posedge clk) begin
	old_wr <= cs & wr; old_rd <= cs & rd;
	if (cs & (wr | rd)) begin a0_l <= a0; din_l <= din; end
	push <= 0;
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
			push <= 1; push_data <= {2'd0, din_l};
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
					push <= 1; push_data <= {2'd3, 8'h01};
					br_hold <= 1; hold_timer <= '1; br_sending <= 0; br_send <= 0; fw <= 0; fr <= 0; tail <= 0; lead_in <= 0; esc <= 0;
				end
			end
		endcase
	end

	// commands and data from junetd (pipe.sv takes the bytes of channels 1 and 2)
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
			16, 17, 18, 19: rx_chan <= ur_data[1:0];
			default:;
		endcase
		else if (rx_chan != 0);
		else if (snap) begin tape_data <= esc ? 8'h7D : ur_data; snap_we <= 1; end
		else if (tape_load) begin tape_data <= esc ? 8'h7D : ur_data; tape_we <= 1; end
		else if (br_hold & ~br_send) begin fifo[fw] <= esc ? 8'h7D : ur_data; fw <= fw + 1'd1; end
	end
	if (reset) begin
		{snap, snap_we, snap_start, cpu_restart, tape_load, tape_we, tape_auto, tape_tzx, tape_addr} <= 0;
		cfg <= 0; single_sync <= 0; tx_en <= 0; rts <= 0; rx_en <= 0; hunt <= 0; tx_full <= 0; tx_active <= 0; tx_started <= 0; rx_ready <= 0;
		syndet <= 0; oe <= 0; push <= 0; br_hold <= 0; br_send <= 0; br_sending <= 0; fw <= 0; fr <= 0; esc <= 0; tail <= 0; lead_in <= 0; slot_cnt <= 0; rx_chan <= 0;
	end
end
endmodule
