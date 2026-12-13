/* All GPIO assignments in one place. VERIFY against your board's schematic
 * before first power-up: the Ethernet values are those of Espressif's
 * ESP32-P4-Function-EV-Board (IP101 PHY); the audio pins are free GPIOs
 * chosen for the ADC breakout header and must match hardware/adc-board. */
#ifndef BOARD_PINS_H
#define BOARD_PINS_H

/* Ethernet RMII + SMI (P4 internal EMAC, IP101GRI) */
#define PIN_ETH_MDC       31
#define PIN_ETH_MDIO      52
#define PIN_ETH_PHY_RST   51
#define ETH_PHY_ADDR      1

/* TDM bus: ADC6140 #1 is the clock controller; P4 is target on BCLK/FSYNC */
#define PIN_I2S_BCLK      20
#define PIN_I2S_FSYNC     21
#define PIN_I2S_DIN       22    /* ADC SDOUT (shared, slots 0-7) */
#define PIN_I2S_DOUT      23    /* to PCM5122 DIN, slots 0-1 */

/* I2C control bus: 2x ADC6140 (addr set by ADDR pins), PCM5122 */
#define PIN_I2C_SDA       7
#define PIN_I2C_SCL       8
#define I2C_ADDR_ADC1     0x4C
#define I2C_ADDR_ADC2     0x4D
#define I2C_ADDR_DAC      0x4E

/* Front panel */
#define PIN_ENC_A         32
#define PIN_ENC_B         33

/* Network defaults (direct cable, static addressing) */
#define NET_BOX_IP        "192.168.77.2"
#define NET_PC_IP         "192.168.77.1"
#define NET_NETMASK       "255.255.255.0"
#define NET_AUDIO_PORT    47000
#define NET_DEBUG_PORT    47001
#endif
