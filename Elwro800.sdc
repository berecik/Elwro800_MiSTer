derive_pll_clocks
derive_clock_uncertainty

# core specific constraints

# u765: the state machine moves only on ce (every 16 clocks of 56 MHz), and the division TRACK_TIME/sector count
# reads a sector buffer that is stable one clock after the previous ce. 4 clocks are safe.
set_multicycle_path -from {emu|elwro|fdc|sbuf|*} -to {emu|elwro|fdc|i_rpm_time*} -setup 4
set_multicycle_path -from {emu|elwro|fdc|sbuf|*} -to {emu|elwro|fdc|i_rpm_time*} -hold 3

# T80: the CPU registers change only on CEN_p/CEN_n (every 8 clocks), so paths inside it have 2 clocks
set_multicycle_path -from {emu|elwro|cpu|*} -to {emu|elwro|cpu|*} -setup 2
set_multicycle_path -from {emu|elwro|cpu|*} -to {emu|elwro|cpu|*} -hold 1
