// Pins on M5StickC PLus2

#define BUTTON_LEFT 35
#define BUTTON_POWER BUTTON_LEFT
#define BUTTON_RIGHT 39
#define BUTTON_HOME 37
// internal I2C (IMU, RTC)
#define SDA 21
#define SCL 22
// Grove port (HY2.0-4P): G32 (yellow/SDA), G33 (white/SCL)
#define GROVE1 33  // white / SCL
#define GROVE2 32  // yellow / SDA
#define GROVEW GROVE1  // white wire or pin
#define GROVEY GROVE2  // yellow wire or pin
#define IRQ  35
#define FLASHBUTTON BUTTON_HOME
#define ONBOARDLED 19
#define ONBOARDLED_FULL_GPIO 1
#define IR 19
#define BUZZER 2
#ifndef A0
    #define A0 36
#endif
