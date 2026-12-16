// dev_sleep_mgr.cpp
// Implementation of the sleep management device

#include "dev_sleep_mgr.h"
#include "device-manager.h"
#include "filter.h"

#if IOTEMPOWER_M5_POWER
    #include <esp_sleep.h>
#elif defined(ESP8266)
    extern "C" {
        #include "user_interface.h"
    }
#elif defined(ESP32)
    #include <esp_sleep.h>
#endif

#if IOTEMPOWER_M5_POWER
SleepManager::SleepManager(const char* name) : Device(name, 250000) { // battery sampling
#else
SleepManager::SleepManager(const char* name) : Device(name, 1000000) { // status only
#endif
    add_subdevice(new Subdevice()); // 0: sleep state and countdown

#if IOTEMPOWER_M5_POWER
    add_subdevice(new Subdevice(F("battery"))); // 1: battery level in percent
#endif

    // Command subdevice: index 2 on M5 boards, 1 elsewhere.
    add_subdevice(new Subdevice(str_set, true))->with_receive_cb(
        [&] (const Ustring& payload) {
            ulog(F("Sleep command received: %s"), payload.as_cstr());

            unsigned long duration_ms = 0;
            unsigned long delay_ms = 0;
            bool shutdown = false;

            if (parse_sleep_command(payload, duration_ms, delay_ms, shutdown)) {
                if (shutdown) {
                    if (delay_ms == 0) {
                        return this->shutdown();
                    }
                    return shutdown_in(delay_ms);
                }
                if (delay_ms == 0) {
                    return sleep(duration_ms);
                }
                return sleep_in(delay_ms, duration_ms);
            }

            ulog(F("Sleep: Invalid command '%s'. Use 'sleep [<duration>] [later <delay>]' or 'shutdown [later <delay>]'"), payload.as_cstr());
            value().from(F("invalid_command"));
            return false;
        }
    );

#ifdef IOTEMPOWER_M5_CHARGING
    add_subdevice(new Subdevice(F("battery/charging"))); // 3: on/off
#endif
#ifdef ENV_M5STICKS3
    add_subdevice(new Subdevice(F("battery/usb")));      // 4: on/off
#endif

#if IOTEMPOWER_M5_POWER
    _battery_median = new Filter_Moving_Median(_battery_raw, BATTERY_MEDIAN_SAMPLES);
#endif

    value().from(F("ready"));
}

void SleepManager::start() {
    #ifdef mqtt_discovery_prefix
        // Register as a switch that can be used to trigger sleep
        create_discovery_info(F("switch"),
            true,   // command_topic (has set)
            NULL,   // no specific on command
            NULL,   // no specific off command
            true,   // state_topic (publishes status)
            "ready", // on_state
            "off");  // off_state
    #endif

    _started = true;
    value().from(F("ready"));
    ulog(F("Sleep management device started"));
}

#if IOTEMPOWER_M5_POWER
void SleepManager::update_battery_status() {
    unsigned long now = millis();

    int level = StickCP2.Power.getBatteryLevel();
    bool battery_ready = false;
    if(level >= 0 && level <= 100 && _battery_median) {
        _battery_raw.from(level);
        battery_ready = _battery_median->call(*this);
    }

#ifdef IOTEMPOWER_M5_CHARGING
    // The charge status toggles while charging; remember when it was last seen.
    if(StickCP2.Power.isCharging()) {
        _last_charging_seen = now;
        _charging_seen_once = true;
    }
#endif

    // Report once per second.
    if(_last_battery_report != 0 && now - _last_battery_report < 1000) return;
    _last_battery_report = now;

    if(battery_ready) {
        int median = (int)(_battery_raw.as_float());
        value(1).from(median/2*2); // 2% steps to reduce traffic
    }

#ifdef IOTEMPOWER_M5_CHARGING
    bool charging = _charging_seen_once && (now - _last_charging_seen < CHARGING_HOLD_MS);
    value(3).from(charging ? str_on : str_off);
#endif
#ifdef ENV_M5STICKS3
    // USB power: VBUS voltage is stable, unlike the charge status.
    bool usb = StickCP2.Power.getVBUSVoltage() > USB_POWER_MIN_MV;
    value(4).from(usb ? str_on : str_off);
#endif
}
#endif

bool SleepManager::measure() {
#if IOTEMPOWER_M5_POWER
    // StickCP2.update() seems to wreak havoc on the wakeup process.
    update_battery_status();
#endif

    // Update status to show countdown if sleep is pending.
    if (_sleep_pending) {
        unsigned long current_time = millis();
        unsigned long elapsed = current_time - _sleep_scheduled_time;

        if (elapsed < _sleep_delay_ms) {
            value().copy(get_sleep_status());
        } else {
            // Failsafe: do_later normally handles this.
            _sleep_pending = false;
            if (_shutdown_pending) {
                _shutdown_pending = false;
                enter_shutdown();
            } else {
                enter_deep_sleep(_sleep_duration_ms);
            }
        }
    } else {
        value().copy(get_sleep_status());
    }
    return true;
}

bool SleepManager::sleep(unsigned long duration_ms) {
    // Validate minimum sleep duration (except for indefinite sleep).
    if (duration_ms > 0 && duration_ms < MIN_SLEEP_DURATION_MS) {
        ulog(F("Sleep: Sleep duration %lu ms too short, minimum is %lu ms"),
             duration_ms, MIN_SLEEP_DURATION_MS);
        value().from(F("error_duration_too_short"));
        return false;
    }

    if (duration_ms == 0) {
        value().from(F("powering_off"));
    } else {
        Ustring status(F("sleeping_for_"));
        status.add(duration_ms);
        status.add(F("ms"));
        value().copy(status);
    }

    // Give a brief moment for status to be published.
    do_later(100, [this, duration_ms]() {
        enter_deep_sleep(duration_ms);
    });

    return true;
}

bool SleepManager::sleep_in(unsigned long delay_ms, unsigned long duration_ms) {
    // Validate minimum sleep duration (except for indefinite sleep).
    if (duration_ms > 0 && duration_ms < MIN_SLEEP_DURATION_MS) {
        ulog(F("Sleep: Sleep duration %lu ms too short, minimum is %lu ms"),
             duration_ms, MIN_SLEEP_DURATION_MS);
        return false;
    }

    _sleep_pending = true;
    _shutdown_pending = false;
    _sleep_duration_ms = duration_ms;
    _sleep_delay_ms = delay_ms;
    _sleep_scheduled_time = millis();

    do_later(delay_ms, [this, duration_ms]() {
        _sleep_pending = false;
        enter_deep_sleep(duration_ms);
    });

    ulog(F("Sleep: Sleep scheduled in %lu ms for %lu ms"), delay_ms, duration_ms);
    return true;
}

bool SleepManager::shutdown() {
#if IOTEMPOWER_M5_POWER
    value().from(F("shutting_down"));
    delay(100); // Allow status to be published.
    enter_shutdown();
    return true;
#else
    ulog(F("Sleep: shutdown is only supported on M5 boards"));
    value().from(F("shutdown_unsupported"));
    return false;
#endif
}

bool SleepManager::shutdown_in(unsigned long delay_ms) {
#if IOTEMPOWER_M5_POWER
    _sleep_pending = true;
    _shutdown_pending = true;
    _sleep_duration_ms = 0; // Not used for shutdown.
    _sleep_delay_ms = delay_ms;
    _sleep_scheduled_time = millis();

    do_later(delay_ms, [this]() {
        _sleep_pending = false;
        _shutdown_pending = false;
        enter_shutdown();
    });

    ulog(F("Sleep: Shutdown scheduled in %lu ms"), delay_ms);
    return true;
#else
    ulog(F("Sleep: shutdown is only supported on M5 boards"));
    value().from(F("shutdown_unsupported"));
    return false;
#endif
}

void SleepManager::enter_deep_sleep(unsigned long duration_ms) {
    if (duration_ms == 0) {
        ulog(F("Sleep: entering indefinite deep sleep"));

#if IOTEMPOWER_M5_POWER
        // M5 power management; the ESP32 has no true indefinite sleep.
        esp_sleep_enable_timer_wakeup(0x7FFFFFFFFFFFFFFFLL);
        StickCP2.Power.deepSleep();
#elif defined(ESP8266)
        ESP.deepSleep(0); // 0 = indefinite sleep
#elif defined(ESP32)
        esp_sleep_enable_timer_wakeup(0x7FFFFFFFFFFFFFFFLL);
        esp_deep_sleep_start();
#else
        while(true) delay(1000);
#endif
    } else {
        ulog(F("Sleep: entering deep sleep for %lu ms"), duration_ms);

#if IOTEMPOWER_M5_POWER
    #ifdef ENV_M5STICKS3
        // The StickS3 has no RTC chip, so Power.timerSleep() would power the
        // board off with no wake source. Use the ESP32-S3 timer deep sleep;
        // M5PM1 stays powered and the ESP wakes itself.
        esp_sleep_enable_timer_wakeup(duration_ms * 1000); // microseconds
        esp_deep_sleep_start();
    #elif defined(IOTEMPOWER_M5_CORE)
        // The M5Stack Core has no RTC chip either. M5Unified's deepSleep()
        // also switches the IP5306 to "boost keep on", otherwise it would
        // cut the power because of the low load during deep sleep.
        StickCP2.Power.deepSleep((uint64_t)duration_ms * 1000); // microseconds
    #else
        esp_sleep_enable_timer_wakeup(duration_ms * 1000); // microseconds
        StickCP2.Power.timerSleep(duration_ms / 1000);     // seconds
    #endif
#elif defined(ESP8266)
        ESP.deepSleep(duration_ms * 1000); // microseconds
#elif defined(ESP32)
        esp_sleep_enable_timer_wakeup(duration_ms * 1000); // microseconds
        esp_deep_sleep_start();
#else
        delay(duration_ms);
#endif
    }
}

void SleepManager::enter_shutdown() {
#if IOTEMPOWER_M5_POWER
    ulog(F("Sleep: shutting down"));
    delay(100); // Allow the log to flush.
    StickCP2.Power.powerOff();
#else
    ulog(F("Sleep: shutdown is only supported on M5 boards"));
    value().from(F("shutdown_unsupported"));
#endif
}

bool SleepManager::parse_sleep_command(const Ustring& payload, unsigned long& duration_ms,
        unsigned long& delay_ms, bool& shutdown) {
    Ustring command(payload);

    shutdown = false;
    if (command.starts_with(F("shutdown"))) {
        shutdown = true;
    }
    if (!shutdown && !command.starts_with(F("sleep"))) {
        return false;
    }

    command.strip_param(); // Remove the command and the following space.

    duration_ms = 0; // 0 = indefinite
    delay_ms = 0;    // 0 = immediate

    if (command.empty()) {
        return true;
    }

    // Format: "sleep [<duration>] later <delay>"
    if (!command.starts_with(F("later"))) {
        if(command.starts_with(F("now"))) {
            duration_ms = 0; // indefinite
        } else {
            long duration_long = command.as_int();
            if (duration_long >= 0) {
                duration_ms = (unsigned long)duration_long;
            } else {
                return false;
            }
        }
        command.strip_param();
    }

    if (command.starts_with(F("later"))) {
        command.strip_param();
        if (command.empty()) {
            return false;
        }
        long delay_long = command.as_int();
        if (delay_long >= 0) {
            delay_ms = (unsigned long)delay_long;
            return true;
        }
        return false;
    }

    return true;
}

Ustring SleepManager::get_sleep_status() {
    if (_sleep_pending) {
        unsigned long current_time = millis();
        unsigned long elapsed = current_time - _sleep_scheduled_time;

        if (elapsed < _sleep_delay_ms) {
            unsigned long remaining_delay = _sleep_delay_ms - elapsed;
            unsigned long remaining_seconds = (remaining_delay + 999) / 1000; // Round up

            Ustring status;
            if (_shutdown_pending) {
                status.from(F("shutting_down_in_"));
                status.add(remaining_seconds);
                status.add(F("s"));
            } else if (_sleep_duration_ms == 0) {
                status.from(F("powering_off_in_"));
                status.add(remaining_seconds);
                status.add(F("s"));
            } else {
                status.from(F("sleeping_in_"));
                status.add(remaining_seconds);
                status.add(F("s_for_"));
                status.add(_sleep_duration_ms);
                status.add(F("ms"));
            }
            return status;
        }
    }
    return Ustring(F("ready"));
}
