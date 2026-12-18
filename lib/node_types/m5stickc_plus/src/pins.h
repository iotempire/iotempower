// Pins on M5StickC

#define BUTTON_RIGHT 39
#define BUTTON_HOME 37
// internal I2C (IMU, PMU, RTC)
#define SDA 21
#define SCL 22
// Grove port (HY2.0-4P): G32 (yellow/SDA), G33 (white/SCL)
#define GROVE1 33  // white / SCL
#define GROVE2 32  // yellow / SDA
#define GROVEW GROVE1  // white wire or pin
#define GROVEY GROVE2  // yellow wire or pin
#define IR 9
#define IRQ  35
#define FLASHBUTTON BUTTON_HOME
#define ONBOARDLED 10
#define ONBOARDLED_FULL_GPIO 0
#define IR 9
#define BUZZER 2
#ifndef A0
    #define A0 36
#endif
