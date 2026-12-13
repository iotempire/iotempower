// dev_rgb_onboard.cpp
// control a single onboard WS2812 rgb led
// (see dev_rgb_onboard.h for background)

#include "dev_rgb_onboard.h"

// Send one color to the led via the rgb led support of the arduino-esp32 core.
// The core function takes care of the GRB byte order of WS2812 leds, so the
// color is given here in normal r,g,b order.
static void rgb_onboard_write(uint8_t pin, ICRGB color) {
#if ESP_ARDUINO_VERSION_MAJOR >= 3
    // core 3.x (pioarduino, needed for ESP32-C6)
    rgbLedWrite(pin, color.r, color.g, color.b);
#else
    // core 2.x (espressif32@6.x platform, used for most other esp32 boards)
    neopixelWrite(pin, color.r, color.g, color.b);
#endif
}

void RGB_Onboard::start() {
#ifdef RGBLED_POWER
    // Some boards (e.g. NanoC6) switch the supply of the rgb led via a gpio.
    // Only power it when the device is actually used to save energy.
    pinMode(RGBLED_POWER, OUTPUT);
    digitalWrite(RGBLED_POWER, HIGH);
    delay(10); // let power settle before sending the first color
#endif
    _started = true;
    set_color(ALL_LEDS, ICRGB::Black); // start in off state
}

void RGB_Onboard::process_color(int lednr, ICRGB color, bool show) {
    if(!started()) return;
    // single led: lednr and show can be ignored, color is written immediately
    rgb_onboard_write(_pin, color);
    avg_color = color; // remember for get_color() and the mqtt status
}
