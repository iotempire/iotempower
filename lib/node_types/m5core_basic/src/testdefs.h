// pins used by the compilation tests (tests/conf_data.py) for M5Stack Core Basic
#define IOT_TEST_INPUT BUTTON_A
#define IOT_TEST_OUTPUT PORT_B_OUT  // no simple onboard led, use port B
#define IOT_TEST_DIGITAL 5          // M-Bus pin
#define IOT_TEST_DIGITAL_2 13       // M-Bus pin
// classic ESP32: I2S would work, but M5Unified uses I2S0 for speaker/mic
// -> use RMT for neopixels
#define IOT_TEST_NEOPIXEL_CONTROL_METHOD NeoEsp32Rmt0Ws2812xMethod
#define IOT_TEST_NEOPIXEL_TESTPIN PORT_B_OUT
