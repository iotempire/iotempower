// hcsr04.h
// ultrasonic distance sensor
//
// Refer to: https://cdn.sparkfun.com/datasheets/Sensors/Proximity/HCSR04.pdf

#ifndef _HCSR04_H_
#define _HCSR04_H_

#include <Arduino.h>
#include <device.h>
#include <filter.h> // TODO: check why this needs to be included explicitely

// minimum measurement cycle in ms; HC-SR04 recommends 60ms, and waterproof
// SR04-M2/JSN-SR04T modules need at least 50-60ms between triggers
#define IOTEMPOWER_HCSR04_INTERVAL 60
#define IOTEMPOWER_HCSR04_TIMEOUT_US 60000
// should be odd for true median finding
#define IOTEMPOWER_HCSR04_BUFFER_SIZE 9
#define IOTEMPOWER_HCSR04_MAX_DISTANCE 5000 // 5m maximum distance

class Hcsr04 : public Device {
    private:
        unsigned long _interval_us;
        unsigned long _trigger_pulse_us = 20;
        bool _trigger_active_low = false;
        unsigned int distance_buffer[IOTEMPOWER_HCSR04_BUFFER_SIZE];
        int distance_buffer_fill = 0;
        unsigned long distance_sum = 0;
        volatile bool triggered = false;
        volatile bool echo_started = false;
        volatile bool measured = false;
        unsigned long _timeout_us;
        volatile unsigned long interval_start;
        volatile unsigned long interval_end;
        unsigned long last_triggered;
        uint8_t _echo_pin;
        uint8_t _trigger_pin;
        void echo_changed();
    public:
        Hcsr04(const char* name, uint8_t trigger_pin, uint8_t echo_pin,
                unsigned long timeout_us = IOTEMPOWER_HCSR04_TIMEOUT_US,
                unsigned long interval_ms = IOTEMPOWER_HCSR04_INTERVAL);
        Hcsr04& with_precision(int precision) {
            if(precision < 1) precision = 1;
            return (Hcsr04&)with_filter_callback(*new Filter_Minchange<int>(precision));
        }
        Hcsr04& precision(int precision) {
            return with_precision(precision);
        }
        Hcsr04& with_timeout_us(unsigned long timeout_us) {
            _timeout_us = timeout_us;
            return *this;
        }
        Hcsr04& with_interval_ms(unsigned long interval_ms) {
            _interval_us = interval_ms * 1000UL;
            return *this;
        }
        Hcsr04& with_trigger_pulse_us(unsigned long pulse_us) {
            _trigger_pulse_us = pulse_us;
            return *this;
        }
        Hcsr04& with_trigger_active_low(bool active_low = true) {
            _trigger_active_low = active_low;
            return *this;
        }
        void start();
        bool measure();
};


#endif // _HCSR04_H_