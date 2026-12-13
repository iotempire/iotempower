// pins used by the compilation tests (tests/conf_data.py) for M5StickS3
#define IOT_TEST_INPUT BUTTON_A
#define IOT_TEST_OUTPUT HAT_G5      // no gpio-controlled onboard led, use a hat pin
#define IOT_TEST_DIGITAL HAT_G5
#define IOT_TEST_DIGITAL_2 HAT_G6
// ESP32-S3 has no I2S neopixel support in NeoPixelBus -> use RMT
#define IOT_TEST_NEOPIXEL_CONTROL_METHOD NeoEsp32Rmt0Ws2812xMethod
#define IOT_TEST_NEOPIXEL_TESTPIN HAT_G5
