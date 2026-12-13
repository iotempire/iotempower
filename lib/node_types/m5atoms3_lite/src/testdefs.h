// pins used by the compilation tests (tests/conf_data.py) for AtomS3 Lite
#define IOT_TEST_INPUT BUTTON
#define IOT_TEST_OUTPUT G5      // no simple onboard led, use a header pin
#define IOT_TEST_DIGITAL G6
#define IOT_TEST_DIGITAL_2 G7
// ESP32-S3 has no I2S neopixel support in NeoPixelBus -> use RMT
#define IOT_TEST_NEOPIXEL_CONTROL_METHOD NeoEsp32Rmt0Ws2812xMethod
#define IOT_TEST_NEOPIXEL_TESTPIN RGBLED
