# m6809sv timing test: one core clock, 96 MHz = 10.417 ns.
# The CPU runs on a clock enable (cen4) generated inside the design, so every path is a single-cycle path.
create_clock -name clk -period 10.417 [get_ports clk]
derive_clock_uncertainty
set_false_path -from [get_ports {reset_pin halt_pin irq_pin firq_pin nmi_pin mrdy_pin dma_pin}]
set_false_path -to [get_ports {bus_sig[*] ctl_out[*]}]
