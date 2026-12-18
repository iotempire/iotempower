// Pins on M5Stack Core Fire (ESP32-D0WDQ6, 16MB flash, PSRAM)
// see https://docs.m5stack.com/en/core/fire_v2.7
//
// Same core as the M5Stack Core Basic (node type m5core_basic, the base of
// this node type) plus the M5GO bottom: 10 SK6812 leds, microphone,
// IMU (MPU6886 + BMM150 on the internal i2c bus) and a bigger battery.
// Note: unplugging USB restarts the Fire (real power loss while the IP5306
// switches to battery, not a brownout), it then runs on battery.
// Verified with M5Unified (src/M5Unified.inl, board_M5Stack).
// Display, speaker and power chip: see m5core_basic/src/pins.h

// 3 buttons below the display (active low, external pullups, input only)
#define BUTTON_A 39
#define BUTTON_B 38
#define BUTTON_C 37
// FLASHBUTTON is used by iotempower main.cpp (e.g. for adoption mode)
#define FLASHBUTTON BUTTON_A
// no simple onboard led -> no ONBOARDLED (no adoption blinking)

#define SPEAKER 25  // DAC speaker, use M5.Speaker (M5Unified)
#define SD_CS 4     // micro SD card (shares the SPI bus with the display)

// M5GO bottom: 2 led bars with 5 SK6812 each (10 leds in one chain)
// e.g. rgb_strip_bus(leds, 10, F_GRB, NeoEsp32Rmt0Ws2812xMethod, RGBLEDS);
// (use RMT, M5Unified uses I2S0 for speaker and microphone)
#define RGBLEDS 15
#define RGBLEDS_COUNT 10
// Analog microphone on GPIO 34. NOT supported yet: the microphone itself
// works (analogRead(MIC) shows the signal), but the ADC mode of M5.Mic
// (M5Unified 0.2.29 and 0.3.1, arduino core 2.0.17) only returns a constant
// value and blocks for ~200-1000ms per recording, so m5stickc_mic does not
// work on the Fire. Tested 2026-12-15.
#define MIC 34

// Port A (red, Grove, i2c), also the internal i2c bus (IP5306, IMU)
#define SDA 21
#define SCL 22
#define GROVE1 SCL  // white / SCL (Port A)
#define GROVE2 SDA  // yellow / SDA (Port A)
#define GROVEW GROVE1  // white wire or pin
#define GROVEY GROVE2  // yellow wire or pin
// Port B (black): GPIO 26 (also DAC2) and 36 (input only, ADC)
#define PORT_B_OUT 26
#define PORT_B_IN 36
// Port C (blue, uart) is NOT usable: GPIO 16/17 are connected to the PSRAM
// M5-Bus (bottom 2x15 header) also exposes G1 and G2
#define G1 1  // UART0 TX - shares the USB serial console
#define G2 2

#ifndef A0
    #define A0 PORT_B_IN
#endif
