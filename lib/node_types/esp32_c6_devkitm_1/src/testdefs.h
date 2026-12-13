// pins used by the compilation tests (tests/conf_data.py) for ESP32-C6-DevKitM-1
// (own file instead of inheriting esp32/src/testdefs.h, because on the C6
// GPIO12/13 are the USB data lines and NeoPixelBus has no I2S/RMT methods)
#define IOT_TEST_INPUT 9        // boot button
#define IOT_TEST_OUTPUT 8       // onboard WS2812 data pin, usable as plain output
#define IOT_TEST_DIGITAL 4
#define IOT_TEST_DIGITAL_2 5
// NeoPixelBus (2.8.x) only supports bit banging on the ESP32-C6
#define IOT_TEST_NEOPIXEL_CONTROL_METHOD NeoEsp32BitBangWs2812xMethod
#define IOT_TEST_NEOPIXEL_TESTPIN 8 // onboard WS2812 rgb led of the devkit
