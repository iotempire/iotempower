// dev_rgb_onboard.h
// control a single onboard WS2812 rgb led (e.g. M5Stack NanoC6, AtomS3 Lite)
//
// Why not rgb_strip_bus (NeoPixelBus)?
// NeoPixelBus drives WS2812 leds via the legacy RMT driver of esp-idf.
// Newer chips like the ESP32-C6 require arduino-esp32 core 3.x (esp-idf 5),
// whose core functions use the new RMT driver. Both drivers in one firmware
// lead to a "driver_ng is not allowed to be used with the legacy driver"
// abort at boot. For a single onboard led, the rgb led function of the
// arduino-esp32 core itself is sufficient: it needs no extra library and
// works on all esp32 variants (classic, S2, S3, C3, C6).
//
// The board's pins.h can define:
//   RGBLED        - data pin of the onboard rgb led (used as default pin)
//   RGBLED_POWER  - pin that has to be pulled high to power the led
//                   (NanoC6: G19), switched on in start()
//
// Usage in setup.cpp:
//   rgb_onboard(name);        // use RGBLED from pins.h
//   rgb_onboard(name, pin);   // explicit data pin

#ifndef _RGB_ONBOARD_H_
#define _RGB_ONBOARD_H_

#include <dev_rgb_base.h>
// pins-wrapper.h is normally included after the device headers (see
// iotempower.h), but we need RGBLED here already for the default parameter
#include <pins-wrapper.h>

class RGB_Onboard : public RGB_Base {
    private:
        uint8_t _pin; // data pin of the WS2812 led
    public:
#ifdef RGBLED
        RGB_Onboard(const char* name, uint8_t pin=RGBLED)
#else
        // board has no known onboard rgb led -> pin must be given
        RGB_Onboard(const char* name, uint8_t pin)
#endif
                : RGB_Base(name, 1) { // exactly one led
            _pin = pin;
        }
        void start();
        // write color directly to the led (single led -> lednr is ignored)
        virtual void process_color(int lednr, ICRGB color, bool show=false);
        // we cannot read back from a WS2812, so return the last set color
        virtual ICRGB get_color(int lednr) {
            return avg_color;
        }
        virtual void show() {
            // color is written at process-time, so nothing to do here
        }
};

#endif // _RGB_ONBOARD_H_
