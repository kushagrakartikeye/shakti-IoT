# Implementation notes

## Nexys 4 DDR implementation

The Nexys 4 DDR implementation used a Shakti RISC-V hardware configuration adapted through Bluespec Verilog for the project's BMP180 I²C and ESP-01 UART connectivity. The corresponding configuration source supplied for this repository is `hardware/bluespec/Nexys4DDR_IoT_Config.bsv`.

## Arty A7 implementation

The same Shakti-based IoT application was also implemented on the Arty A7. As described for this project, the existing Shakti compatibility on this platform meant that the additional Bluespec Verilog FPGA reconfiguration used for Nexys 4 DDR was not required.

## Embedded C and memory-mapped peripheral configuration

The firmware is written in Embedded C and developed in the Shakti SDK environment from a virtual Ubuntu Linux terminal. It selects the I²C and UART peripheral instances, configures the pinmux, configures the ESP UART baud rate, initializes I²C, and accesses the I²C controller's memory-mapped control register during BMP180 transactions.

The source uses:
- `i2c_instance[1]` for the BMP180 I²C interface
- `uart_instance[1]` for ESP-01 UART communication
- 115200 baud for ESP-01 UART
- Pinmux configuration value `0x5`
- RISC-V GDB remote debugging through `localhost:3333`

## Sensor-to-cloud data flow

1. Read BMP180 factory calibration coefficients over I²C.
2. Trigger temperature and pressure conversions.
3. Apply the BMP180 compensation calculations in firmware.
4. Format temperature and pressure readings.
5. Send AT commands to the ESP-01 over UART.
6. Establish a TCP connection to the ThingSpeak endpoint and transmit the field update.
7. View the uploaded readings in ThingSpeak Field 1 and Field 2 charts.

## Credentials

Wi-Fi SSID, Wi-Fi password, and ThingSpeak Write API key are kept in the local `firmware/weatherstation/secrets.h` file. Only `secrets.h.example` belongs in version control.
