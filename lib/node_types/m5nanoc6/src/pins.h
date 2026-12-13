// Pins on M5Stack NanoC6 (ESP32-C6FH4, 4MB flash)
// see https://docs.m5stack.com/en/core/M5NanoC6

// button on top, also the boot button (active low, internal pullup is used)
#define BUTTON 9
// FLASHBUTTON is used by iotempower main.cpp (e.g. for adoption mode)
#define FLASHBUTTON BUTTON

// blue status led, active high -> used as indicator led for adoption blinking
#define LED_BLUE 7
#define ONBOARDLED LED_BLUE
#define ONBOARDLED_FULL_GPIO 1 // led is switched as regular output (high = on)

// WS2812 rgb led, use the device rgb_onboard(name) to control it
#define RGBLED 20
// the rgb led is only powered when this pin is high
// (done automatically in rgb_onboard's start())
#define RGBLED_POWER 19

#define IR 3 // IR transmitter led

// Grove port (HY2.0-4P): yellow = G2, white = G1
// used as default i2c bus
#define SDA 2
#define SCL 1

// G1 is ADC capable (ADC1_CH1)
#ifndef A0
    #define A0 1
#endif
