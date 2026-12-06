// File: hardware/bluespec/Nexys4DDR_IoT_Config.bsv
// Representative Bluespec Verilog configuration supplied for Shakti
// E-Class / Pinaka on Nexys 4 DDR.

package Nexys4DDR_IoT_Config;

import I2C_Types    :: *;
import UART_Types   :: *;
import Pinmux_Types :: *;

typedef 50_000_000 CoreClockHz;
typedef 115200     EspUartDefaultBaud;

typedef True       Enable_UART0;
typedef True       Enable_UART1;
typedef True       Enable_I2C0;
typedef True       Enable_I2C1;
typedef True       Enable_Pinmux;
typedef True       Enable_DebugJTAG;

interface Ifc_Nexys4DDR_IoT_Pads;
  (* always_ready, always_enabled *)
  interface RS232 uart0_io;

  (* always_ready, always_enabled *)
  interface RS232 esp8266_uart_io;

  (* always_ready, always_enabled *)
  interface I2C_IO sensor_i2c_io;

  method Action led_status(Bit#(4) leds);
endinterface

function Bit#(32) default_nexys4_pinmux_reset();
  return 32'h0000_0005;
endfunction

function Bool is_uart1_addr(Bit#(32) addr);
  return (addr >= 32'h0001_1400 && addr < 32'h0001_1500);
endfunction

function Bool is_i2c1_addr(Bit#(32) addr);
  return (addr >= 32'h0001_1200 && addr < 32'h0001_1300);
endfunction

function Bool is_pinmux_addr(Bit#(32) addr);
  return (addr >= 32'h0001_1600 && addr < 32'h0001_1700);
endfunction

endpackage : Nexys4DDR_IoT_Config
