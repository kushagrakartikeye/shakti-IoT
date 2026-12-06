## Nexys 4 DDR (Artix-7) Clock & Peripheral Pin Constraints
## Peripheral assignments are the supplied project values; verify against
## the exact board revision and top-level HDL port names before implementation.

set_property -dict { PACKAGE_PIN E3 IOSTANDARD LVCMOS33 } [get_ports { clk_100mhz }];
create_clock -add -name sys_clk_pin -period 10.00 -waveform {0 5} [get_ports { clk_100mhz }];

## I2C1 (Sensor SDA / SCL) on Pmod JA
# set_property -dict { PACKAGE_PIN C17 IOSTANDARD LVCMOS33 PULLUP true } [get_ports { sensor_i2c_scl }];
# set_property -dict { PACKAGE_PIN D18 IOSTANDARD LVCMOS33 PULLUP true } [get_ports { sensor_i2c_sda }];

## UART1 (ESP8266 TX / RX) on Pmod JB
# set_property -dict { PACKAGE_PIN D14 IOSTANDARD LVCMOS33 } [get_ports { esp8266_uart_tx }];
# set_property -dict { PACKAGE_PIN F16 IOSTANDARD LVCMOS33 } [get_ports { esp8266_uart_rx }];
