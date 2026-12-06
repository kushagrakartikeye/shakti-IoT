/*****************************************************************************
 * File: weatherstation.c
 * Target: Shakti RISC-V SoC (Pinaka / E-Class, RV32IMACNU) on Artix-7
 * Peripherals: I2C[1] (BMP180 barometric-temperature sensor),
 *              UART[1] (ESP-01 / ESP8266)
 *
 * Application:
 *   BMP180 -> Shakti I2C -> Embedded C compensation -> ESP-01 UART/Wi-Fi
 *   -> ThingSpeak cloud telemetry (Field 1: temperature, Field 2: pressure)
 *
 * Credentials are supplied through a local secrets.h file.
 *****************************************************************************/

#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

#include "i2c.h"
#include "log.h"
#include "uart.h"
#include "pinmux.h"
#include "secrets.h"

/* ---------------- PERIPHERAL & CLOUD CONFIG ---------------- */

#define I2C                 i2c_instance[1]
#define ESP_UART            uart_instance[1]

#define THINGSPEAK_HOST     "api.thingspeak.com"
#define THINGSPEAK_PORT     80

/* BMP180 I2C & Register Definitions */
#define BMP180_ADDR         0xEE    /* 7-bit address 0x77 shifted left by 1 */
#define BMP180_REG_CONTROL  0xF4
#define BMP180_REG_RESULT   0xF6

#define BMP180_CMD_TEMP     0x2E
#define BMP180_CMD_PRESS    0x34    /* OSS = 0 */

/* Bus & Timing Constants */
#define DELAY_VALUE         1000
#define PRESCALER_COUNT     0x1F
#define SCLK_COUNT          0x91
#define ESP_BAUDRATE        115200

/* ---------------- CALIBRATION PARAMETERS ---------------- */

static int16_t  AC1, AC2, AC3;
static uint16_t AC4, AC5, AC6;
static int16_t  B1, B2, MB, MC, MD;

/* ---------------- I2C READ / WRITE HELPERS ---------------- */

static uint8_t read8(uint8_t reg)
{
    uint8_t val = 0, dummy = 0;

    i2c_send_slave_address(I2C, BMP180_ADDR, I2C_WRITE, 800);
    i2c_write_data(I2C, reg, DELAY_VALUE);
    I2C->control = I2C_STOP;

    i2c_send_slave_address(I2C, BMP180_ADDR, I2C_READ, 800);
    i2c_read_data(I2C, &dummy, DELAY_VALUE); /* Dummy read */

    I2C->control = I2C_NACK;
    i2c_read_data(I2C, &val, DELAY_VALUE);
    I2C->control = I2C_STOP;

    return val;
}

static uint16_t read16(uint8_t reg)
{
    uint8_t msb = 0, lsb = 0, dummy = 0;

    i2c_send_slave_address(I2C, BMP180_ADDR, I2C_WRITE, 800);
    i2c_write_data(I2C, reg, DELAY_VALUE);
    I2C->control = I2C_STOP;

    i2c_send_slave_address(I2C, BMP180_ADDR, I2C_READ, 800);
    i2c_read_data(I2C, &dummy, DELAY_VALUE); /* Dummy read */

    i2c_read_data(I2C, &msb, DELAY_VALUE);
    I2C->control = I2C_NACK;
    i2c_read_data(I2C, &lsb, DELAY_VALUE);
    I2C->control = I2C_STOP;

    return (uint16_t)((msb << 8) | lsb);
}

static void write_reg(uint8_t reg, uint8_t val)
{
    i2c_send_slave_address(I2C, BMP180_ADDR, I2C_WRITE, DELAY_VALUE);
    i2c_write_data(I2C, reg, DELAY_VALUE);
    i2c_write_data(I2C, val, DELAY_VALUE);
    I2C->control = I2C_STOP;
}

/* ---------------- SENSOR CALIBRATION & ACQUISITION ---------------- */

static void bmp180_read_calibration(void)
{
    AC1 = (int16_t)read16(0xAA);
    AC2 = (int16_t)read16(0xAC);
    AC3 = (int16_t)read16(0xAE);
    AC4 = read16(0xB0);
    AC5 = read16(0xB2);
    AC6 = read16(0xB4);
    B1  = (int16_t)read16(0xB6);
    B2  = (int16_t)read16(0xB8);
    MB  = (int16_t)read16(0xBA);
    MC  = (int16_t)read16(0xBC);
    MD  = (int16_t)read16(0xBE);
}

static int32_t bmp180_read_temperature(int32_t *B5_out)
{
    int32_t UT, X1, X2, B5, T;

    write_reg(BMP180_REG_CONTROL, BMP180_CMD_TEMP);
    delay_loop(1000, 1000);

    UT = (int32_t)read16(BMP180_REG_RESULT);

    X1 = ((UT - (int32_t)AC6) * (int32_t)AC5) >> 15;
    X2 = ((int32_t)MC << 11) / (X1 + (int32_t)MD);
    B5 = X1 + X2;
    T  = (B5 + 8) >> 4;

    if (B5_out != NULL) {
        *B5_out = B5;
    }

    return T; /* Units: 0.1 deg C */
}

static int32_t bmp180_read_pressure(int32_t B5)
{
    int32_t UP, B6, X1, X2, X3, B3, p;
    uint32_t B4, B7;
    uint8_t msb, lsb, xlsb;

    write_reg(BMP180_REG_CONTROL, BMP180_CMD_PRESS);
    delay_loop(2000, 2000);

    msb  = read8(0xF6);
    lsb  = read8(0xF7);
    xlsb = read8(0xF8);

    UP = (((int32_t)msb << 16) | ((int32_t)lsb << 8) | (int32_t)xlsb) >> 8;

    B6 = B5 - 4000;

    X1 = ((int32_t)B2 * ((B6 * B6) >> 12)) >> 11;
    X2 = ((int32_t)AC2 * B6) >> 11;
    X3 = X1 + X2;

    B3 = (((((int32_t)AC1 * 4) + X3) + 2) >> 2);

    X1 = ((int32_t)AC3 * B6) >> 13;
    X2 = ((int32_t)B1 * ((B6 * B6) >> 12)) >> 16;
    X3 = ((X1 + X2) + 2) >> 2;

    B4 = ((uint32_t)AC4 * (uint32_t)(X3 + 32768)) >> 15;
    B7 = ((uint32_t)UP - (uint32_t)B3) * 50000U;

    if (B7 < 0x80000000U) {
        p = (int32_t)((B7 << 1) / B4);
    } else {
        p = (int32_t)((B7 / B4) << 1);
    }

    X1 = (p >> 8) * (p >> 8);
    X1 = (X1 * 3038) >> 16;
    X2 = (-7357 * p) >> 16;

    p = p + ((X1 + X2 + 3791) >> 4);

    return p; /* Units: Pascal (Pa) */
}

/* ---------------- ESP8266 UART & AT COMMANDS ---------------- */

static void write_to_esp8266(const char *data)
{
    while (*data != '\0') {
        write_uart_character(ESP_UART, *data);
        data++;
    }
    write_uart_character(ESP_UART, '\r');
    write_uart_character(ESP_UART, '\n');
}

static void write_enter_to_esp8266(void)
{
    write_uart_character(ESP_UART, '\r');
    write_uart_character(ESP_UART, '\n');
}

static void setup_esp8266(void)
{
    char cmd_buf[128];

    write_to_esp8266("AT");
    delay_loop(1000, 1000);

    printf("Set ESP8266 mode to Station (CWMODE=1)\n");
    write_to_esp8266("AT+CWMODE=1");
    delay_loop(1000, 1000);

    printf("Connect ESP8266 to AP: %s\n", WIFI_SSID);
    snprintf(cmd_buf, sizeof(cmd_buf), "AT+CWJAP=\"%s\",\"%s\"", WIFI_SSID, WIFI_PASS);
    write_to_esp8266(cmd_buf);
    delay_loop(1000, 1000);

    printf("Disable AT echo (ATE0)\n");
    write_to_esp8266("ATE0");
    delay_loop(50, 50);

    printf("Set single connection mode (AT+CIPMUX=0)\n");
    write_to_esp8266("AT+CIPMUX=0");
    delay_loop(50, 50);
}

static void transmit_data(int32_t temperature, int32_t pressure)
{
    char sendData[256];
    char cipsendCmd[32];
    char cipstartCmd[96];
    int length;

    memset(sendData, 0, sizeof(sendData));
    memset(cipsendCmd, 0, sizeof(cipsendCmd));
    memset(cipstartCmd, 0, sizeof(cipstartCmd));

    snprintf(sendData, sizeof(sendData),
             "GET https://%s/update?api_key=%s&field1=%ld.%ld&field2=%ld.%02ld",
             THINGSPEAK_HOST,
             API_KEY,
             (long)(temperature / 10),
             (long)labs(temperature % 10),
             (long)(pressure / 100),
             (long)labs(pressure % 100));

    length = (int)strlen(sendData) + 2;
    snprintf(cipsendCmd, sizeof(cipsendCmd), "AT+CIPSEND=%d", length);
    snprintf(cipstartCmd, sizeof(cipstartCmd), "AT+CIPSTART=\"TCP\",\"%s\",%d",
             THINGSPEAK_HOST, THINGSPEAK_PORT);

    printf("\nOpen connection to %s\n", THINGSPEAK_HOST);
    printf("Sending: %s\n", sendData);
    flush_uart(ESP_UART);
    write_to_esp8266(cipstartCmd);

    printf("%s\n", cipsendCmd);
    flush_uart(ESP_UART);
    write_to_esp8266(cipsendCmd);
    delay_loop(200, 200);

    printf("Write Data\n");
    flush_uart(ESP_UART);
    write_to_esp8266(sendData);
    write_enter_to_esp8266();

    printf("Write AT+CIPCLOSE\n");
    flush_uart(ESP_UART);
    write_to_esp8266("AT+CIPCLOSE");
}

/* ---------------- MAIN APPLICATION ---------------- */

int main(void)
{
    int32_t temperature = 0;
    int32_t pressure = 0;
    int32_t B5 = 0;

    printf("\nSetting PIN MUX config to 0x5...\n");
    *pinmux_config_reg = 0x5;
    printf("PIN MUX config updated.\n");

    set_baud_rate(ESP_UART, ESP_BAUDRATE);
    printf("Sending telemetry data to cloud server...\n");
    printf("ESP UART baud rate set to %d\n", ESP_BAUDRATE);
    printf("Waiting for ESP8266 to initialize...\n");
    delay_loop(1000, 1000);

    setup_esp8266();

    log_debug("\nSensor / I2C Init\n");
    i2c_init();

    if (config_i2c(I2C, PRESCALER_COUNT, SCLK_COUNT)) {
        log_error("I2C init failed\n");
        return -1;
    }

    bmp180_read_calibration();

    while (1) {
        temperature = bmp180_read_temperature(&B5);
        pressure    = bmp180_read_pressure(B5);

        printf("\nTemp: %ld.%ld C", (long)(temperature / 10), (long)labs(temperature % 10));
        printf("\nPressure: %ld Pa\n", (long)pressure);

        transmit_data(temperature, pressure);

        delay_loop(2000, 2000);
    }

    return 0;
}
