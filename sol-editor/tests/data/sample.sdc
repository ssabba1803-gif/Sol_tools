# constraints sample (plain text highlighting)
create_clock -name clk -period 10.0 [get_ports clk]
set_input_delay  -clock clk 1.5 [get_ports valid]
set_output_delay -clock clk 1.5 [get_ports count]
set_false_path -from [get_ports rst_n]
