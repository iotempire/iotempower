// Pins on M5StickS3 (ESP32-S3-PICO-1-N8R8, 8MB flash, 8MB PSRAM)
// see https://docs.m5stack.com/en/core/StickS3
//
// Display, IMU, microphone and power management are handled by M5Unified
// (M5.begin() in platform_extras.h), the drivers are inherited from the
// m5stickc_plus2 node type: m5stickc_display, m5stickc_imu, m5stickc_mic.

// display backlight - controlled by M5GFX (M5.Display.setBrightness),
// do not use as plain output when the display is used
#define BACKLIGHT 38

#define BUTTON_A 11  // KEY1 (front, active low)
#define BUTTON_B 12  // KEY2 (side, active low)
#define BUTTON_HOME BUTTON_A
// FLASHBUTTON is used by iotempower main.cpp (e.g. for adoption mode)
#define FLASHBUTTON BUTTON_A
// no simple onboard led accessible via GPIO -> no ONBOARDLED
// (no adoption blinking)

// internal I2C bus (BMI270 IMU 0x68, M5PM1 power management 0x6E,
// ES8311 codec 0x18) - not the default bus
#define SDA_INTERNAL 47
#define SCL_INTERNAL 48

// Grove port (PORT.CUSTOM, HY2.0-4P): yellow = G9 (SDA), white = G10 (SCL)
// used as default i2c bus for external sensors
#define SDA 9
#define SCL 10
#define GROVE1 SCL  // white / SCL
#define GROVE2 SDA  // yellow / SDA
#define GROVEW GROVE1  // white wire or pin
#define GROVEY GROVE2  // yellow wire or pin

#define IR_TX 46  // IR transmitter led
#define IR_RX 42  // IR receiver (docs: use RMT, not gpio polling)
#define IR IR_TX

// Hat2-Bus header (2.54mm, 16 pins)
// (prefixed with HAT_, because plain G6/G8 macros clash with M5GFX color
// functions like G8())
#define HAT_G1 1
#define HAT_G2 2
// Plain aliases for the Hat2 pins that do not clash with M5GFX color names
#define G1 HAT_G1
#define G2 HAT_G2
#define HAT_G3 3
#define HAT_G4 4
#define HAT_G5 5
#define HAT_G6 6
#define HAT_G7 7
#define HAT_G8 8
#define HAT_G43 43
#define HAT_G44 44

// G1 is ADC capable (ADC1_CH0)
#ifndef A0
    #define A0 HAT_G1
#endif
