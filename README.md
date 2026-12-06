# Shakti RISC-V Weather Station — BMP180 + ESP-01 + ThingSpeak

A Shakti RISC-V-based IoT application implemented on Digilent Nexys 4 DDR and Arty A7 FPGA platforms. The application interfaces with a BMP180 barometric pressure/temperature sensor over I²C, communicates through an ESP-01 (ESP8266) Wi-Fi module over UART, and uploads telemetry to ThingSpeak.

## Project highlights

- **Nexys 4 DDR:** Shakti hardware configuration adapted using Bluespec Verilog for the project's peripheral connectivity.
- **Arty A7:** The same Shakti application implemented using the platform's existing Shakti compatibility, without the additional Bluespec Verilog FPGA reconfiguration used for Nexys 4 DDR.
- **Embedded software:** Embedded C application developed in the Shakti SDK environment, including peripheral selection/configuration, pinmux setup, and memory-mapped peripheral register access.
- **Linux development workflow:** Built and debugged from a virtual Ubuntu Linux terminal using the RISC-V GNU toolchain and `riscv32-unknown-elf-gdb`.
- **Cloud telemetry:** BMP180 temperature and pressure readings transmitted through ESP-01 to ThingSpeak for remote logging and graph visualization.

## Repository layout

```text
shakti-riscv-weatherstation/
├── .gitignore
├── README.md
├── docs/
│   └── implementation-notes.md
├── firmware/
│   └── weatherstation/
│       ├── Makefile
│       ├── weatherstation.c
│       └── secrets.h.example
├── hardware/
│   ├── bluespec/
│   │   └── Nexys4DDR_IoT_Config.bsv
│   └── constraints/
│       ├── nexys4_ddr_iot.xdc
│       └── arty_a7_100t_iot.xdc
├── scripts/
│   ├── build_shakti_app.sh
│   ├── gdb_load_weatherstation.gdb
│   └── start_minicom.sh
└── reference/
    └── upstream-resources.md
```

## System architecture

```text
       BMP180 sensor
       (temperature /
        pressure)
            |
          I²C
            |
            v
     Shakti RISC-V SoC
     Embedded C firmware
     Memory-mapped peripherals
            |
           UART
            |
            v
       ESP-01 / ESP8266
         Wi-Fi module
            |
       Wi-Fi / HTTP
            |
            v
      ThingSpeak cloud
     Channel fields / charts
```

## Hardware and software

| Layer | Components / tools |
|---|---|
| Processor | Shakti RISC-V |
| FPGA platforms | Digilent Nexys 4 DDR (Artix-7), Digilent Arty A7 |
| Hardware configuration | Bluespec Verilog, Verilog, Vivado |
| Firmware | Embedded C, Shakti SDK |
| Sensor interface | BMP180 over I²C |
| Wireless interface | ESP-01 / ESP8266 over UART, AT commands |
| Development | Ubuntu Linux virtual machine, RISC-V GNU toolchain |
| Debugging | RISC-V GDB, remote target at `localhost:3333` |
| Cloud | ThingSpeak |

## Firmware configuration

The firmware expects a local `secrets.h` file in this directory. Create it from the template:

```bash
cp firmware/weatherstation/secrets.h.example firmware/weatherstation/secrets.h
```

Edit `secrets.h` with your Wi-Fi credentials and ThingSpeak Write API key. The real file is excluded by `.gitignore`; do not commit it to GitHub.

The application selects `i2c_instance[1]` for the BMP180 and `uart_instance[1]` for the ESP-01, as specified in the supplied firmware. The pinmux configuration is set in the application. Confirm that the selected instances and memory-mapped addresses match the FPGA image and Shakti SDK build used for each board.

## Build and run

The repository includes a Makefile and helper scripts. The SDK build command referenced by the project setup is:

```bash
cd ~/shakti-sdk
make software PROGRAM=weatherstation TARGET=artix7_100t
```

You can use the helper script:

```bash
chmod +x scripts/build_shakti_app.sh
./scripts/build_shakti_app.sh "$HOME/shakti-sdk" weatherstation artix7_100t
```

The application should be placed in the Shakti SDK application directory expected by your checkout, for example:

```text
software/examples/i2c_applns/weatherstation/
```

Copy the firmware source, Makefile, and local `secrets.h` there, or adapt the SDK's application registration/build rules to point to this repository.

For remote debugging, start the relevant OpenOCD/target server on port `3333`, then run:

```bash
riscv32-unknown-elf-gdb -x scripts/gdb_load_weatherstation.gdb
```

The GDB script uses a placeholder-free path relative to the conventional SDK location under `$HOME/shakti-sdk`; edit the path if your SDK is installed elsewhere. For serial monitoring:

```bash
./scripts/start_minicom.sh /dev/ttyUSB1 115200
```

## ThingSpeak channel

The firmware sends temperature to `field1` and pressure to `field2`. The ThingSpeak channel screenshot associated with the project showed both fields receiving entries and plotting telemetry over time.

## Upstream references

- Shakti SDK: https://gitlab.com/shaktiproject/software/shakti-sdk
- Shakti SoC: https://gitlab.com/shaktiproject/cores/shakti-soc
- Shakti documentation: https://shakti.org.in/
- Nexys 4 DDR RISC-V FPGA tutorial: https://www.youtube.com/watch?v=Kci44y6xYH8

## Repository evidence to add

To make the public repository easier to reproduce and assess, add:
- Nexys 4 DDR and Arty A7 implementation photographs
- Vivado project screenshots / bitstream build evidence
- UART output showing BMP180 readings
- ThingSpeak channel screenshots
- The exact Shakti SDK commit, board revision, FPGA part, and toolchain versions
