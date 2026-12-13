// pins used by the compilation tests (tests/conf_data.py) for NanoC6
#define IOT_TEST_INPUT BUTTON
#define IOT_TEST_OUTPUT ONBOARDLED
#define IOT_TEST_DIGITAL 2      // Grove port
#define IOT_TEST_DIGITAL_2 1    // Grove port
// NeoPixelBus (2.8.x) does not support RMT, I2S or DMA methods on the
// ESP32-C6 (excluded in NeoMethods.h), only bit banging is available.
// Bit banging blocks interrupts while sending, so it is only suitable for
// short strips. For the onboard rgb led use rgb_onboard(name) instead.
#define IOT_TEST_NEOPIXEL_CONTROL_METHOD NeoEsp32BitBangWs2812xMethod
#define IOT_TEST_NEOPIXEL_TESTPIN RGBLED
