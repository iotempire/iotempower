// dev_sleep_mgr.h
// Header File for sleep management device (deep sleep, power control)

#ifndef _SLEEP_MGR_H_
#define _SLEEP_MGR_H_

#if defined(ENV_M5STICKC_PLUS2) || defined(ENV_M5STICKS3) \
        || defined(ENV_M5CORE_BASIC) || defined(ENV_M5CORE_FIRE)
    #define IOTEMPOWER_M5_POWER 1
    // M5Stack Core Basic/Fire: power chip IP5306 (battery level in 25% steps,
    // charge status, no VBUS measurement), no RTC chip
    #if defined(ENV_M5CORE_BASIC) || defined(ENV_M5CORE_FIRE)
        #define IOTEMPOWER_M5_CORE 1
    #endif
    // boards that report battery/charging
    #if defined(ENV_M5STICKS3) || defined(IOTEMPOWER_M5_CORE)
        #define IOTEMPOWER_M5_CHARGING 1
    #endif
    #include <platform_includes.h> // StickCP2
    #include <device.h>
#else
    #define IOTEMPOWER_M5_POWER 0
    #include <device.h>
#endif

class Filter_Moving_Median;

/**
 * @class SleepManager
 * @brief Sleep management device for IoTempower
 *
 * PURPOSE
 * =======
 * Central sleep and power control for IoT nodes:
 * - ESP deep sleep, immediate or scheduled
 * - MQTT-controlled sleep and power state
 * - Battery reporting and shutdown on M5StickC Plus2 and M5StickS3
 *
 * MQTT INTERFACE
 * ==============
 * Topics:
 * - <node>/sleep_mgr                  → sleep state and countdown
 * - <node>/sleep_mgr/set              ← sleep commands
 * - <node>/sleep_mgr/battery          → battery level in percent (M5)
 * - <node>/sleep_mgr/battery/charging → on/off (M5StickS3, M5Stack Core)
 * - <node>/sleep_mgr/battery/usb      → on/off (M5StickS3)
 *
 * Commands:
 * - "sleep"                           → immediate indefinite deep sleep
 * - "sleep <milliseconds>"            → immediate timed deep sleep
 * - "sleep now" or "sleep 0"          → immediate indefinite deep sleep
 * - "sleep later <milliseconds>"      → scheduled indefinite deep sleep
 * - "sleep <duration> later <delay>"  → scheduled timed deep sleep
 * - "shutdown"                        → power off (M5 boards only)
 * - "shutdown later <milliseconds>"   → scheduled power off (M5 only)
 *
 * BOARD SUPPORT
 * =============
 * ESP8266 and ESP32 use the native deep sleep API. m5stickc_plus2 and
 * m5sticks3 use StickCP2.Power for battery reporting, deep sleep, and
 * shutdown. m5sticks3 also reports charging and USB power.
 * m5core_basic and m5core_fire (IP5306, via M5Unified) report battery level
 * (25% steps) and charging; shutdown only cuts the power on battery (on
 * USB the IP5306 stays on, the ESP32 is in deep sleep then).
 *
 * DEEP SLEEP BEHAVIOR
 * ===================
 * Deep sleep powers down WiFi and the CPU. The node restarts on wake and
 * reconnects. All RAM is lost; only RTC memory survives.
 */
class SleepManager : public Device {
    private:
        bool _sleep_pending = false;          // Is a sleep operation pending?
        bool _shutdown_pending = false;       // Is a shutdown operation pending?
        unsigned long _sleep_duration_ms = 0; // Duration for pending sleep (0 = indefinite)
        unsigned long _sleep_scheduled_time = 0; // When sleep was scheduled (for countdown)
        unsigned long _sleep_delay_ms = 0;    // Delay before sleep starts
        const unsigned long MIN_SLEEP_DURATION_MS = 500; // Minimum 500ms sleep

#if IOTEMPOWER_M5_POWER
        // Sample every 250ms, keep the last 5 seconds, report once per second.
        // The median ignores single outliers; the 2% step reduces traffic.
        static const int BATTERY_MEDIAN_SAMPLES = 20; // 20 * 250ms = 5s
        Ustring _battery_raw;
        Filter_Moving_Median* _battery_median = NULL;
        unsigned long _last_battery_report = 0;
        void update_battery_status();
#ifdef IOTEMPOWER_M5_CHARGING
        // The charge status toggles while charging; hold it for a short window.
        static const unsigned long CHARGING_HOLD_MS = 3000;
        unsigned long _last_charging_seen = 0;
        bool _charging_seen_once = false;
#endif
#ifdef ENV_M5STICKS3
        static const int USB_POWER_MIN_MV = 4500;
#endif
#endif

        void enter_deep_sleep(unsigned long duration_ms = 0); // 0 = indefinite sleep
        void enter_shutdown();
        bool parse_sleep_command(const Ustring& payload, unsigned long& duration_ms,
            unsigned long& delay_ms, bool& shutdown);

    public:
        /**
         * @brief Construct a new SleepManager
         * @param name Device name for MQTT topics
         */
        SleepManager(const char* name);

        /**
         * @brief Initialize the sleep manager device
         */
        void start() override;

        /**
         * @brief Regular device update (called by DeviceManager)
         */
        bool measure() override;

        /**
         * @brief Sleep immediately for specified duration
         * @param duration_ms Sleep duration in milliseconds (0 = indefinite)
         * @return true if sleep was initiated successfully
         */
        bool sleep(unsigned long duration_ms = 0);

        /**
         * @brief Schedule sleep after a delay
         * @param delay_ms Delay before sleep starts in milliseconds
         * @param duration_ms Sleep duration in milliseconds (0 = indefinite)
         * @return true if sleep was scheduled successfully
         */
        bool sleep_in(unsigned long delay_ms, unsigned long duration_ms = 0);

        /**
         * @brief Power off immediately (M5 boards only)
         * @return true if shutdown was initiated successfully
         */
        bool shutdown();

        /**
         * @brief Schedule shutdown after a delay (M5 boards only)
         * @param delay_ms Delay before shutdown starts in milliseconds
         * @return true if shutdown was scheduled successfully
         */
        bool shutdown_in(unsigned long delay_ms);

        /**
         * @brief Get current sleep management status
         * @return Status string for MQTT publishing
         */
        Ustring get_sleep_status();
};

/**
 * @brief Schedule device to enter deep sleep mode
 *
 * @param time_from_now_ms Delay before entering deep sleep (in milliseconds)
 * @param duration_ms How long to sleep (0 = wake only via RST line)
 */
#define deep_sleep(time_from_now_ms, duration_ms) IN(sleep_mgr).sleep_in(time_from_now_ms, duration_ms)

#endif // _SLEEP_MGR_H_
