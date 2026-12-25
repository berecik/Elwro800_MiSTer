derive_pll_clocks
derive_clock_uncertainty

# core specific constraints

# u765: automat rusza sie tylko na ce (co 16 taktow 56 MHz), a dzielenie TRACK_TIME/liczba sektorow
# czyta bufor sektora ustalony takt po poprzednim ce. Bezpiecznie dajemy mu 4 takty.
set_multicycle_path -from {emu|elwro|fdc|sbuf|*} -to {emu|elwro|fdc|i_rpm_time*} -setup 4
set_multicycle_path -from {emu|elwro|fdc|sbuf|*} -to {emu|elwro|fdc|i_rpm_time*} -hold 3

# T80: rejestry procesora zmieniaja sie tylko na CEN_p/CEN_n (co 8 taktow), wiec sciezki wewnatrz niego maja 2 takty
set_multicycle_path -from {emu|elwro|cpu|*} -to {emu|elwro|cpu|*} -setup 2
set_multicycle_path -from {emu|elwro|cpu|*} -to {emu|elwro|cpu|*} -hold 1
