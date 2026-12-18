// Pins on M5Stack Core Basic (ESP32-D0WDQ6, 16MB flash on v2.6/v2.7, no PSRAM)
// see https://docs.m5stack.com/en/core/basic_v2.7
//
// Pins verified with M5Unified (src/M5Unified.inl, board_M5Stack), which
// handles Basic, Gray and Fire as the same board and detects IMU etc. at
// runtime. Display (ILI9342C 320x240, SPI 18/23/19, CS 14, DC 27, RST 33,
// backlight 32), speaker (DAC 25) and power chip (IP5306, i2c 0x75) are
// controlled by M5Unified/M5GFX -> do not use these pins for other devices.

// 3 buttons below the display (active low, external pullups, input only)
#define BUTTON_A 39
#define BUTTON_B 38
#define BUTTON_C 37
// FLASHBUTTON is used by iotempower main.cpp (e.g. for adoption mode)
#define FLASHBUTTON BUTTON_A
// no simple onboard led -> no ONBOARDLED (no adoption blinking)

#define SPEAKER 25  // DAC speaker, use M5.Speaker (M5Unified)
#define SD_CS 4     // micro SD card (shares the SPI bus with the display)

// Port A (red, Grove, i2c), also the internal i2c bus (IP5306, IMU on Fire)
#define SDA 21
#define SCL 22
#define GROVE1 SCL  // white / SCL (Port A)
#define GROVE2 SDA  // yellow / SDA (Port A)
#define GROVEW GROVE1  // white wire or pin
#define GROVEY GROVE2  // yellow wire or pin
// Port B (black): GPIO 26 (also DAC2) and 36 (input only, ADC)
#define PORT_B_OUT 26
#define PORT_B_IN 36
// Port C (blue, uart): only usable without PSRAM -> not on the Fire
#define PORT_C_RX 16
#define PORT_C_TX 17
// M5-Bus (bottom 2x15 header) also exposes G1 and G2
#define G1 1  // UART0 TX - shares the USB serial console
#define G2 2

#ifndef A0
    #define A0 PORT_B_IN
#endif
