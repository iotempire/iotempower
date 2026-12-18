// Pins on M5Stack AtomS3 Lite (ESP32-S3FN8)
// see https://docs.m5stack.com/en/core/AtomS3%20Lite

// button, rgb led and IR pin are only shown in the pinmap image of the docs,
// verified with M5Stack source code:
// - button 41, rgb led 35: M5Unified (src/M5Unified.inl, board_M5AtomS3Lite)
// - IR 4: M5AtomS3 library (examples/Basics/ir_nec, ATOMS3_IR_TX_PIN)
#define BUTTON 41  // the big button on top (active low, external pullup)
// FLASHBUTTON is used by iotempower main.cpp (e.g. for adoption mode)
#define FLASHBUTTON BUTTON
// WS2812C rgb led, use the device rgb_onboard(name) to control it
// there is no simple onboard led -> no ONBOARDLED (no adoption blinking)
#define RGBLED 35
#define IR 4       // IR transmitter led

// Grove port (HY2.0-4P): yellow = G2 (SDA), white = G1 (SCL), used as default i2c bus
#define G1 1
#define G2 2
#define GROVE1 G1  // white / SCL
#define GROVE2 G2  // yellow / SDA
#define GROVEW GROVE1  // white wire or pin
#define GROVEY GROVE2  // yellow wire or pin
#define SDA G2
#define SCL G1

// header pins
#define G5 5
#define G6 6
#define G7 7
#define G8 8
#define G38 38
#define G39 39

#ifndef A0
    #define A0 G5
#endif
