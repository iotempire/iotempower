// hcsr04.cpp

// Important to include Functional Interrupt as else it does not allow to 
// define a class-based (object specific) interrupt
#include <FunctionalInterrupt.h>
#include "dev_distance_hcsr04.h"

void Hcsr04::echo_changed(void) {
    unsigned long current = micros();  // directly read time to be as precise as possible
    if(triggered) {
        if(digitalRead(_echo_pin)) { // this went up -> measure burst start
            interval_start = current;
            echo_started = true;
        } else if(echo_started) { // is down, so that is the measure burst end
            interval_end = current;
            echo_started = false;
            triggered = false; // prevent another trigger
            measured = true;
        }
    }
}

Hcsr04::Hcsr04(const char* name, uint8_t trigger_pin, uint8_t echo_pin,
        unsigned long timeout_us, unsigned long interval_ms)
    : Device(name, 10000) {
    
    _timeout_us = timeout_us;
    _interval_us = interval_ms * 1000UL;
    _echo_pin = echo_pin;
    _trigger_pin = trigger_pin;
    add_subdevice(new Subdevice());
}

void Hcsr04::start() {
    pinMode(_echo_pin, INPUT); // no pullup
    digitalWrite(_trigger_pin, _trigger_active_low ? HIGH : LOW);
    pinMode(_trigger_pin, OUTPUT);
    digitalWrite(_trigger_pin, _trigger_active_low ? HIGH : LOW);
    triggered = false;
    echo_started = false;
    measured = false;
    last_triggered = micros()-_interval_us;
    delay(1);  // let port settle
    attachInterrupt(digitalPinToInterrupt(_echo_pin),
         [&] () { echo_changed(); }, CHANGE); 
    _started = true;
}


bool Hcsr04::measure() {
    unsigned long current = micros();

    // Process a completed measurement first so a new trigger cannot discard it.
    if(measured) {
        unsigned long delta = interval_end - interval_start;
        measured = false; // release lock
        unsigned int d = (unsigned int)(delta*100/582);
        if(d<=IOTEMPOWER_HCSR04_MAX_DISTANCE) {
            if(distance_buffer_fill < IOTEMPOWER_HCSR04_BUFFER_SIZE) {
                // let buffer fill first
                distance_buffer[distance_buffer_fill] = d;
                distance_sum += d;
                distance_buffer_fill ++;
            } else { // we start returning values, when the buffer is full
                // add new distance to buffer start
                distance_sum -= distance_buffer[IOTEMPOWER_HCSR04_BUFFER_SIZE-1]; // this is replaced
                for(int i=IOTEMPOWER_HCSR04_BUFFER_SIZE-1; i>=1; i--) {
                    distance_buffer[i] = distance_buffer[i-1];
                }
                distance_buffer[0] = d;
                distance_sum += d;
                // real median
                unsigned int median_buffer[IOTEMPOWER_HCSR04_BUFFER_SIZE];
                for(int i=0; i<IOTEMPOWER_HCSR04_BUFFER_SIZE; i++) {
                    int j;
                    for(j=i; j>0; j--) { // swap it down to right position
                        if(distance_buffer[i]<median_buffer[j-1])
                            median_buffer[j] = median_buffer[j-1]; // make space and move up
                        else break;
                    }
                    median_buffer[j]=distance_buffer[i]; // add at right position
                }
                d = median_buffer[IOTEMPOWER_HCSR04_BUFFER_SIZE/2]; // TODO: consider doing median only via filter
                value().from(d);
                return true;
            } // endif buffer is filled
        } // endif under max distance
    }

    // triggering means to pull up the trigger pin for at least 10us
    // this triggers an echo to be sent out
    // when the echo is started to be sent out the echo pin is pulled
    // up by the hcsr04 until it receives the echo back then that is pulled
    // down.
    if(triggered) {
        if(current - last_triggered >= _timeout_us) { // timed out -> reset
            ulog(F("hcrs04 timeout %lu echo=%d started=%d"), current,
                 digitalRead(_echo_pin), echo_started ? 1 : 0);
            digitalWrite(_trigger_pin, 0); // set pin back to 0 (should already be)
            triggered = false;
            echo_started = false;
            measured = false;
        }
    } else if(current - last_triggered >= _interval_us &&
            (!digitalRead(_echo_pin) ||
             current - last_triggered >= _timeout_us + _interval_us)) {
        // Do not retrigger while the module still holds ECHO high (busy or
        // ring-down, especially on waterproof single-transducer modules). If
        // ECHO stays high far longer than a measurement cycle, trigger anyway
        // so a wiring/mode problem produces timeouts instead of silence.
        last_triggered = current;
        digitalWrite(_trigger_pin, _trigger_active_low ? LOW : HIGH); // start signal
        delayMicroseconds(_trigger_pulse_us);
        digitalWrite(_trigger_pin, _trigger_active_low ? HIGH : LOW);
        triggered = true;
        echo_started = false;
    }
    return false; // no new value available
}
