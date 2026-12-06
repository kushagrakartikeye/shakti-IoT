# Shakti RISC-V IoT Telemetry Pipeline on Artix-7 FPGAs (Nexys 4 DDR & Arty A7)

An end-to-end RISC-V hardware–software telemetry pipeline built around the **Shakti** processor (**Pinaka** SoC, Shakti E-class 32-bit core, `RV32IMACNU` ISA) and deployed across **Digilent Nexys 4 DDR** and **Digilent Arty A7** Xilinx Artix-7 FPGA boards. The repository brings together a Bluespec Verilog (`Nexys4DDR_IoT_Config.bsv`) hardware configuration template, Vivado `.xdc` pin/clock constraint templates, bare-metal Embedded C firmware (`firmware/weatherstation/weatherstation.c` + `Makefile`) for the **Shakti SDK**, UART/AT-command Wi-Fi transport over **ESP8266 / ESP-01** to **ThingSpeak**, and remote debugging via **`riscv32-unknown-elf-gdb`** (`localhost:3333`) with serial monitoring in **`Minicom`**.

> **Bring-Up & Telemetry Snapshot:**
> * **SoC & ISA:** Boots `Pinaka` on `hart 0` (Shakti E-class, 32-bit, `RV32IMACNU`, Processor Arch ID `0`, Device ID `1`, `vspi1.0`).
> 
> 
> * **Sensor & Cloud Path:** Reads temperature (`°C`) and barometric pressure (`Pa`) over I2C (`i2c_instance[1]`) and transmits `GET [https://api.thingspeak.com/update](https://api.thingspeak.com/update)` payloads (`field1`, `field2`) over UART (`uart_instance[1]`) via `AT+CIPSTART`, `AT+CIPSEND`, and `AT+CIPCLOSE` to ThingSpeak channel `shakti`.
> 
> 
> 
> 
<img width="1138" height="859" alt="WhatsApp Image 2026-12-06 at 23 45 18" src="https://github.com/user-attachments/assets/4c5b0376-d02f-4ee3-8556-a2d442a40bbf" />

---

## Visual Bench & Telemetry Gallery (Placeholders)

Add your captured bench photos and terminal/browser screenshots under `docs/screenshots/` and keep these Markdown image placeholders in place:

* **ThingSpeak Channel Telemetry (`Field 1 Chart` & `Field 2 Chart`):**

<img width="1600" height="764" alt="WhatsApp Image 2026-03-28 at 20 22 01" src="https://github.com/user-attachments/assets/2ee92674-4561-49d8-a999-524af2080d82" />

* **Arty A7 Hardware Bench Setup:**

<img width="1600" height="1013" alt="WhatsApp Image 2026-03-28 at 15 37 14" src="https://github.com/user-attachments/assets/208363d1-57a0-49ab-8621-a595652ab1d6" />

* **Ubuntu Terminal — Live Sensor & AT Command Log (`Minicom` on `/dev/ttyUSB1`):**

<img width="1600" height="845" alt="WhatsApp Image 2026-03-28 at 20 20 52" src="https://github.com/user-attachments/assets/49071a1e-cb24-4aad-ae7d-0ce545b2595f" />

* **Ubuntu Terminal — Remote Debugging with `riscv32-unknown-elf-gdb` (`localhost:3333`):**

<img width="1138" height="859" alt="WhatsApp Image 2026-12-06 at 23 45 18" src="https://github.com/user-attachments/assets/9f3828cd-2cd1-45ec-938f-e778524849e5" />

* **Ubuntu Terminal — Shakti Pinaka Boot Banner (`RV32IMACNU`):**

<img width="499" height="461" alt="Screenshot 2026-01-17 132156" src="https://github.com/user-attachments/assets/4ec052d5-e8b9-4af7-843e-96633267acb5" />

* **Nexys 4 DDR Hardware Bench Setup:**

<img width="1600" height="1200" alt="WhatsApp Image 2026-12-06 at 23 45 16" src="https://github.com/user-attachments/assets/657f629c-6e72-4106-8c7d-d65188c66681" />

---

## Table of Contents

1. [Repository File Map](https://www.google.com/search?q=%23repository-file-map)
2. [System Architecture & Hardware–Software Partitioning](https://www.google.com/search?q=%23system-architecture--hardware-software-partitioning)
3. [Hardware Configuration (`Nexys4DDR_IoT_Config.bsv` & `.xdc`)](https://www.google.com/search?q=%23hardware-configuration-nexys4ddr_iot_configbsv--xdc)
4. [Embedded C Firmware (`weatherstation.c` & `Makefile`)](https://www.google.com/search?q=%23embedded-c-firmware-weatherstationc--makefile)
5. [Build, Flash, `Minicom` Console & `riscv32-unknown-elf-gdb` Workflow](https://www.google.com/search?q=%23build-flash-minicom-console--riscv32-unknown-elf-gdb-workflow)
6. [ThingSpeak Cloud Ingestion & Channel Visualization](https://www.google.com/search?q=%23thingspeak-cloud-ingestion--channel-visualization)
7. [Cross-Platform Porting: Nexys 4 DDR vs. Arty A7](https://www.google.com/search?q=%23cross-platform-porting-nexys-4-ddr-vs-arty-a7)

---

## Repository File Map

```text
shakti-riscv-weatherstation/
├── .gitignore
├── README.md
├── docs/
│   └── screenshots/
│       ├── thingspeak_channel_charts.png
│       ├── arty_a7_hardware_setup.jpg
│       ├── ubuntu_thingspeak_at_log.png
│       ├── riscv_gdb_elf_load.png
│       ├── shakti_pinaka_boot_log.png
│       └── nexys4_ddr_hardware_setup.jpg
├── hardware/
│   ├── bluespec/
│   │   └── Nexys4DDR_IoT_Config.bsv
│   └── constraints/
│       ├── nexys4_ddr_iot.xdc
│       └── arty_a7_100t_iot.xdc
├── firmware/
│   └── weatherstation/
│       ├── Makefile
│       └── weatherstation.c
└── scripts/
    ├── build_shakti_app.sh
    ├── gdb_load_weatherstation.gdb
    └── start_minicom.sh

```

---

## System Architecture & Hardware–Software Partitioning

```text
+-----------------------------------------------------------------------------+
|                         Xilinx Artix-7 FPGA Fabric                          |
|                    (Digilent Nexys 4 DDR / Arty A7-100T)                    |
|                                                                             |
|  +-----------------------------------------------------------------------+  |
|  |            Shakti E-Class Core (Pinaka, hart 0, RV32IMACNU)           |  |
|  +---------+----------------------------------------+--------------------+  |
|            | i2c_instance[1] / MMIO                 | uart_instance[1] / JTAG |
|  +---------v---------+                  +-----------v---------------------+  |
|  |   I2C1 Controller |                  | UART1 (ESP8266) & Debug Bridge  |  |
|  +---------+---------+                  +----+---------------------+------+  |
+------------|--------------------------------|---------------------|--------+
             | SCL / SDA                      | TX / RX             | USB-JTAG
             v                                v                     v
  +---------------------+          +-------------------+   +-----------------+
  |   BMP180 / Sensor   |          | ESP8266 / ESP-01  |   | Ubuntu 64-Bit   |
  | Temp (°C) / Pres(Pa)|          | AT TCP / HTTP GET |   | - Shakti SDK    |
  +---------------------+          +---------+---------+   | - riscv32-gdb   |
                                             | Wi-Fi       | - Minicom       |
                                             v             +-----------------+
                                    +-------------------+
                                    | ThingSpeak API    |
                                    | /update?field1/2  |
                                    +-------------------+

```

* **Hardware Layer (`hardware/`):** Exposes `UART0`, `UART1`, `I2C0`, `I2C1`, pinmux routing, and debug JTAG on the Artix-7 SoC, constrained to board I/O pins via Vivado `.xdc` files.


* **Firmware Layer (`firmware/weatherstation/`):** Configures pinmux (`*pinmux_config_reg = 0x5`), sets `ESP_UART` (`uart_instance[1]`) to `115200` baud, initializes `I2C` (`i2c_instance[1]`) with `PRESCALER_COUNT = 0x1F` and `SCLK_COUNT = 0x91`, reads calibration and measurement registers, and transmits formatted ThingSpeak payloads.


* **Host Tooling & Scripts (`scripts/`):** Automates Shakti SDK builds (`build_shakti_app.sh`), remote GDB section loading (`gdb_load_weatherstation.gdb`), and serial terminal sessions (`start_minicom.sh`).



---

## Hardware Configuration (`Nexys4DDR_IoT_Config.bsv` & `.xdc`)

### `hardware/bluespec/Nexys4DDR_IoT_Config.bsv`

The Bluespec Verilog configuration package defines the target parameters and peripheral enable flags for a **Nexys 4 DDR** Shakti build:

* **Clock & Default Baud:** `CoreClockHz` (`50_000_000`) and `EspUartDefaultBaud` (`115200`).
* **Enabled SoC Peripherals:** `Enable_UART0`, `Enable_UART1`, `Enable_I2C0`, `Enable_I2C1`, `Enable_Pinmux`, and `Enable_DebugJTAG`.
* **Top-Level Pad Interface (`Ifc_Nexys4DDR_IoT_Pads`):** Groups `uart0_io` (`RS232`), `esp8266_uart_io` (`RS232`), `sensor_i2c_io` (`I2C_IO`), and `led_status` (`Bit#(4)`).
* **Pinmux & Address Decoders:** Provides `default_nexys4_pinmux_reset()` (`32'h0000_0005`) and example address range predicates (`is_uart1_addr`, `is_i2c1_addr`, `is_pinmux_addr`) to align with your generated SoC memory map.

### Vivado Constraints (`hardware/constraints/`)

* `hardware/constraints/nexys4_ddr_iot.xdc`: Declares the `100 MHz` system clock on `E3` (`sys_clk_pin`) with commented `LVCMOS33` pin templates (including `PULLUP true` for I2C `SCL`/`SDA`) for Nexys 4 DDR headers.


* `hardware/constraints/arty_a7_100t_iot.xdc`: Declares the `100 MHz` system clock on `E3` (`sys_clk_pin`) with commented `LVCMOS33` pin templates for Arty A7 (`xc7a100tcsg324-1`).



> **Before Synthesis:** Replace the commented placeholder package pins in `nexys4_ddr_iot.xdc` and `arty_a7_100t_iot.xdc` with the exact board pins connected to your sensor (`SDA`/`SCL`) and ESP8266 (`TX`/`RX`).
> 
> 

---

## Embedded C Firmware (`weatherstation.c` & `Makefile`)

### Key Constants & Driver Instances (`firmware/weatherstation/weatherstation.c`)

* **Peripheral Instances:** `I2C` maps to `i2c_instance[1]` and `ESP_UART` maps to `uart_instance[1]`.
* **Pinmux & Bus Setup:** Sets `*pinmux_config_reg = 0x5`, configures `ESP_UART` at `115200` baud, calls `i2c_init()`, and configures I2C timing with `config_i2c(I2C, 0x1F, 0x91)` (`DELAY_VALUE = 1000`).
* **Sensor Calibration & Compensation:**
* Reads 16-bit/8-bit calibration words (`AC1`–`AC6`, `B1`, `B2`, `MB`, `MC`, `MD`) from registers `0xAA`–`0xBE` using `read8()`, `read16()`, and `write_reg()` with slave address `0xEE` (`0x77 << 1`).
* `bmp180_read_temperature(&B5)` writes `0x2E` to `0xF4`, reads `0xF6` (`UT`), computes `B5`, and returns temperature in `0.1 °C` units.
* `bmp180_read_pressure(B5)` writes `0x34` (`OSS = 0`) to `0xF4`, reads `0xF6`–`0xF8` (`msb`, `lsb`, `xlsb`), computes `UP`, and applies fixed-point compensation to return pressure in `Pa`.


* **ESP8266 AT Command Sequence:**
* `setup_esp8266()` sends `AT`, `AT+CWMODE=1`, `AT+CWJAP="<SSID>","<PASS>"`, `ATE0`, and `AT+CIPMUX=0`.
* `transmit_data(temperature, pressure)` builds `GET [https://api.thingspeak.com/update?api_key=](https://api.thingspeak.com/update?api_key=)<API_KEY>&field1=<T_INT>.<T_FRAC>&field2=<P_INT>.<P_FRAC>`, computes `strlen(sendData) + 2` for `AT+CIPSEND=<length>`, opens `AT+CIPSTART="TCP","api.thingspeak.com",80`, writes the payload + CRLF, and closes with `AT+CIPCLOSE`.





### Build Rules (`firmware/weatherstation/Makefile`)

* Compiles with `riscv32-unknown-elf-gcc` using `-march=rv32imac -mabi=ilp32 -O2 -Wall -Wextra -ffunction-sections -fdata-sections` and links with `-Wl,--gc-sections`.
* Produces `output/weatherstation.shakti` and `output/weatherstation.bin`, and prints section sizes via `riscv32-unknown-elf-size`.

---

## Build, Flash, `Minicom` Console & `riscv32-unknown-elf-gdb` Workflow

### 1. Build the Firmware

From the repository root using the helper script (passing your Shakti SDK path, program name, and target):

```bash
./scripts/build_shakti_app.sh "$HOME/shakti-sdk" weatherstation artix7_100t

```

Or directly inside `firmware/weatherstation/` (with `SHAKTI_SDK_DIR` pointing to your Shakti SDK root):

```bash
make -C firmware/weatherstation SHAKTI_SDK_DIR="$HOME/shakti-sdk"

```

### 2. Monitor Serial Console (`Minicom`)

Launch `Minicom` on the serial port (bench logs show `19200 8N1`, `VT102`, `/dev/ttyUSB1`):

```bash
./scripts/start_minicom.sh /dev/ttyUSB1 19200

```

### 3. Remote Debugging with `riscv32-unknown-elf-gdb`

With the GDB remote bridge running on `localhost:3333`:

```bash
riscv32-unknown-elf-gdb -x scripts/gdb_load_weatherstation.gdb

```

`scripts/gdb_load_weatherstation.gdb` runs:

```gdb
set remotetimeout unlimited
target remote localhost:3333
file /home/aakarsh/shakti-sdk/software/examples/i2c_applns/weatherstation/output/weatherstation.shakti
load
continue

```

Observed GDB session characteristics include loading `.text.init` at LMA `0x80000000` followed by `.text`, `.rodata`, `.eh_frame`, `.sdata`, and `.data` (start address `0x80000000`, `38805` bytes loaded at ~`23 KB/sec`).

---

## ThingSpeak Cloud Ingestion & Channel Visualization

* **Channel & Charts:** The `shakti` ThingSpeak channel displays `Field 1 Chart` and `Field 2 Chart` against `Date`, alongside **Channel Stats** (`Created`, `Last entry`, `Entries`).


* **Payload & Field Mapping:** Each update sends `field1` and `field2` query parameters (for example, `field1=26.4&field2=1001.38` corresponding to `26.4 °C` and `100138 Pa` in serial logs).


* **Credential Hygiene:** Rotate and externalize `API_KEY`, `WIFI_SSID`, and `WIFI_PASS` before publishing a repository publicly.

---

## Cross-Platform Porting: Nexys 4 DDR vs. Arty A7

| Aspect | Digilent Nexys 4 DDR | Digilent Arty A7 |
| --- | --- | --- |
| **Target FPGA** | Xilinx Artix-7

 | Xilinx Artix-7 (`100T` `CSG324`)

 |
| **Processor Core** | Shakti E-class (`Pinaka`, `RV32IMACNU`)

 | Shakti E-class (`Pinaka`, `RV32IMACNU`)

 |
| **Hardware Configuration** | `Nexys4DDR_IoT_Config.bsv` + `nexys4_ddr_iot.xdc`

 | Compatible Shakti build + `arty_a7_100t_iot.xdc`

 |
| **Firmware & Debug Stack** | `weatherstation.c`, Shakti SDK, `riscv32-unknown-elf-gdb`, `Minicom`, ThingSpeak

 | Identical `weatherstation.c` firmware, GDB/UART workflow, and ThingSpeak channel

 |
