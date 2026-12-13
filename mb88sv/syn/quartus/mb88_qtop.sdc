# mb88 / mb88sv timing test: one core clock at the fleet users' highest (49.152 MHz = 20.345 ns); ena = clk / 4 inside
create_clock -name clk -period 20.345 [get_ports clk]
derive_clock_uncertainty
set_false_path -from [get_ports {reset_pin ram_clr_pin pin_in[*] rom_pin[*]}]
set_false_path -to [get_ports {sig_out[*]}]
