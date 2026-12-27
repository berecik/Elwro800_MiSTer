// Elwro 800 Junior keyboard: 8 (extended) Spectrum half-rows, row 8 (port 7F) and row 9 (port FB).
// Two layouts:
//   IBM PC (default): a key gives the character printed on it, both Shift keys are the same
//   original: keys by position, right Shift = SYMBOL SHIFT, Polish letters also on the numeric keypad
// In both: right Alt + letter = Polish letter, left Alt = SYMBOL SHIFT (ALT), Ctrl, Home = DIR,
// F1 = help, in BASIC F2 = EDIT, F3/F4 = TRUE/INV VIDEO, F9 = GRAPHICS.
module keyboard
(
	input             clk, reset,
	input      [10:0] ps2_key,   // [10] toggle, [9] pressed, [8] extended, [7:0] code
	input             original,  // original layout
	input             cpj,       // CP/J is running (its characters above the digits differ from BASIC)
	input             int_n,
	input      [15:0] a,
	input       [4:0] joy_r3, joy_r4, // joystick as keys: row 1-5 and row 0,9,8,7,6
	output reg        help,
	output reg  [7:0] data    // bit 6 is always 1 (tape)
);
reg [7:0] row[0:9];    // direct keys; Shift and Alt are separate
reg       old_toggle, altgr, sh_l, sh_p, alt, f1, old_layout;
wire      pressed = ps2_key[9];
wire [8:0] k      = ps2_key[8:0];
integer   i;

// translated character: key + required SHIFT. It changes only at the start of an interrupt, so that
// a program scanning the keyboard never sees the key without its SHIFT (or the other way round).
reg       xl_new, xl_held, xl_visible, old_int;
reg [8:0] xl_code;
reg [7:0] xl, shown;    // {CAPS, SYMBOL, row[2:0], bit[2:0]}

localparam NONE = 2'b00, CS = 2'b10, SS = 2'b01;
wire [1:0] CY = cpj ? CS : SS;    // characters above the digits
wire       shift = sh_l | sh_p;
reg  [8:0] t;    // {valid, target}
`define T(m, r, b) t = {1'b1, m, 3'(r), 3'(b)}
always @* begin
	t = 0;
	if (!cpj) case (k)
		'h006: `T(CS, 3, 0);  // F2 EDIT
		'h004: `T(CS, 3, 2);  // F3 TRUE VIDEO
		'h00C: `T(CS, 3, 3);  // F4 INV VIDEO
		'h001: `T(CS, 4, 1);  // F9 GRAPHICS
		default: ;
	endcase
	if (!original && !alt) case (k)
		'h079: `T(CS, 0, 7);  // keypad +
		'h07C: `T(CS, 0, 5);  // keypad *
		default: ;
	endcase
	if (!original && !alt && shift) case (k)
		'h016: `T(CY, 3, 0);    // !
		'h01E: `T(NONE, 3, 7);  // @
		'h026: `T(CY, 3, 2);    // #
		'h025: `T(CY, 3, 3);    // $
		'h02E: `T(CY, 3, 4);    // %
		'h036: `T(NONE, 7, 7);  // ^
		'h03D: `T(CY, 4, 4);    // &
		'h03E: `T(CS, 0, 5);    // *
		'h046: `T(CY, 4, 2);    // (
		'h045: `T(CY, 4, 1);    // )
		'h04E: `T(CY, 4, 0);    // _
		'h055: `T(CS, 0, 7);    // +
		'h054: `T(CS, 1, 7);    // {
		'h05B: `T(CS, 4, 7);    // }
		'h05D: if (cpj) `T(CS, 7, 7);   // |
		'h04C: `T(NONE, 0, 5);  // :
		'h052: `T(CY, 3, 1);    // "
		'h041: `T(CS, 2, 7);    // <
		'h049: `T(CS, 2, 5);    // >
		'h04A: `T(CS, 3, 5);    // ?
		'h00E: if (cpj) `T(SS, 7, 7);   // ~
		default: ;
	endcase
	else if (!original && !alt) case (k)
		'h055: `T(CS, 1, 5);  // =
		'h05D: `T(CS, 3, 7);  // backslash
		'h052: `T(CY, 4, 3);  // '
		default: ;
	endcase
end
`undef T
wire modifier = k == 'h012 || k == 'h059 || k == 'h011 || k == 'h111 || k == 'h014 || k == 'h114;

always @* begin
	data = 8'hFF;
	for (i = 0; i < 8; i = i + 1) if (!a[8 + i]) data = data & row[i];
	if (!a[8]  && (xl_visible ? shown[7] : sh_l | (sh_p & ~original))) data[0] = 0;
	if (!a[15] && (xl_visible ? shown[6] : alt  | (sh_p &  original))) data[1] = 0;
	if (xl_visible && !a[{1'b1, shown[5:3]}]) data[shown[2:0]] = 0;
	if (!a[11]) data[4:0] = data[4:0] & ~joy_r3;
	if (!a[12]) data[4:0] = data[4:0] & ~joy_r4;
	if (!a[7]) data = data & row[8];
	if (a[7:0] == 8'hFB) data = data & row[9];
end

`define K(r, b) row[r][b] <= ~pressed
`define P(r, b, rp, bp) begin if (altgr && pressed) row[rp][bp] <= 0; else row[r][b] <= ~pressed; if (!pressed) row[rp][bp] <= 1; end
always @(posedge clk) begin
	old_toggle <= ps2_key[10];
	old_int <= int_n;
	if (old_int && !int_n) begin
		if (xl_new) begin xl_visible <= 1; shown <= xl; xl_new <= 0; end
		else if (!xl_held) xl_visible <= 0;
	end
	if (old_toggle != ps2_key[10]) begin
		if (pressed && !modifier) begin
			xl_held <= t[8];
			if (t[8]) begin
				xl <= t[7:0]; xl_code <= k;
				if (!(xl_held && xl_code == k)) xl_new <= 1;    // not on key repeat
			end
		end
		if (!pressed && k == xl_code) xl_held <= 0;
		if (!(pressed && t[8])) case (k)
		'h012: sh_l <= pressed;
		'h059: sh_p <= pressed;
		'h011: alt  <= pressed;
		'h111: altgr <= pressed;
		'h005: if (pressed && !f1) begin help <= ~help; end
		'h01A: `P(0,1, 9,7) 'h022: `P(0,2, 8,4) 'h021: `P(0,3, 9,5) 'h02A: `K(0,4);    // Z(Z.) X(Z') C V
		'h055: if (original || alt || !pressed) `K(0,5);
		'h04C: `K(0,7);                                                                                // : ;
		'h01C: `P(1,0, 8,7) 'h01B: `P(1,1, 8,2) 'h023: `K(1,2);  'h02B: `K(1,3);  'h034: `K(1,4);      // A S D F G
		'h04E: `K(1,5);  'h054: `K(1,7);                                                               // - [
		'h015: `K(2,0);  'h01D: `K(2,1);  'h024: `P(2,2, 8,0) 'h02D: `K(2,3);  'h02C: `K(2,4);         // Q W E R T
		'h049: `K(2,5);  'h041: `K(2,7);                                                               // . ,
		'h016: `K(3,0);  'h01E: `K(3,1);  'h026: `K(3,2);  'h025: `K(3,3);  'h02E: `K(3,4);            // 1-5
		'h04A: `K(3,5);                                                                                // /
		'h05D: if (original || alt || !pressed) `K(3,7);                                               // @
		'h045: `K(4,0);  'h046: `K(4,1);  'h03E: `K(4,2);  'h03D: `K(4,3);  'h036: `K(4,4);            // 0-6
		'h171: `K(4,5);  'h05B: `K(4,7);                                                               // DEL ]
		'h04D: `K(5,0);  'h044: `P(5,1, 8,1) 'h043: `K(5,2);  'h03C: `K(5,3);  'h035: `K(5,4);         // P O I U Y
		'h076: `K(5,5);  'h066: `K(5,7);                                                               // ESC BS
		'h05A, 'h15A: `K(6,0);  'h04B: `P(6,1, 8,3) 'h042: `K(6,2);  'h03B: `K(6,3);  'h033: `K(6,4);  // ENTER L K J H
		'h00D: `K(6,5);  'h058: `K(6,7);                                                               // TAB SHIFT LOCK
		'h029: `K(7,0);  'h03A: `K(7,2);  'h031: `P(7,3, 8,5) 'h032: `K(7,4);                          // SP M N B
		'h014, 'h114: `K(7,5);
		'h00E: if (original || alt || !pressed) `K(7,7);                                     // CTRL ^
		'h16C: `K(9,0);  'h172: `K(9,1);  'h175: `K(9,2);  'h174: `K(9,3);  'h16B: `K(9,4);  // DIR, arrows
		// numeric keypad: digits, or separate Polish letter keys in the original layout
		'h070: if (original) `K(8,0); else `K(4,0);
		'h069: if (original) `K(8,1); else `K(3,0);
		'h072: if (original) `K(8,2); else `K(3,1);
		'h07A: if (original) `K(8,3); else `K(3,2);
		'h06B: if (original) `K(8,4); else `K(3,3);
		'h073: if (original) `K(8,5); else `K(3,4);
		'h074: if (original) `K(8,7); else `K(4,4);
		'h06C: if (original) `K(9,5); else `K(4,3);
		'h075: if (original) `K(9,7); else `K(4,2);
		'h07D: `K(4,1);
		'h071: `K(2,5);
		'h07B: `K(1,5);
		'h14A: `K(3,5);
		default: ;
		endcase
		if (k == 'h005) f1 <= pressed;
	end
	old_layout <= original;
	if (reset || old_layout != original) begin
		{altgr, sh_l, sh_p, alt, f1, xl_new, xl_held, xl_visible} <= 0;
		for (i = 0; i < 10; i = i + 1) row[i] <= 8'hFF;
	end
	if (reset) help <= 0;
end
`undef K
`undef P
endmodule
