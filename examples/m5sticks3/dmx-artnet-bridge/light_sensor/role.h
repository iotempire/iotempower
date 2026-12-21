#include <Arduino.h>
#include <M5Unified.h>
#include <WiFi.h>
#include <esp_timer.h>

#include <atomic>
#include <cinttypes>

#include "../common/battery_display.h"
#include "../common/runtime.h"
#include "../common/timing_log.h"

namespace {
constexpr uint8_t sensorPin = 5;
constexpr uint8_t triggerPin = 6;
constexpr uint16_t lightThreshold = 600;
constexpr bool brighterIsHigher = false;
constexpr int64_t triggerTimeoutUs = 3000000;
constexpr TickType_t sampleIntervalTicks = pdMS_TO_TICKS(1);
static_assert(configTICK_RATE_HZ == 1000, "The ADC task requires a 1 ms FreeRTOS tick.");
constexpr int64_t displayIntervalUs = 200000;
bool displayReady = false;
enum class TrialState { idle, waiting, measured, noDarkBaseline, timeout };
struct SensorSnapshot {
  uint16_t sample;
  TrialState state;
  int64_t delayUs;
  bool ready;
};
struct TimingEvent {
  const char *status;
  int64_t triggerUs;
  int64_t lightUs;
};
portMUX_TYPE snapshotLock = portMUX_INITIALIZER_UNLOCKED;
SensorSnapshot latestSample{};
QueueHandle_t timingEvents = nullptr;
std::atomic<bool> timingQueueOverflow{false};
portMUX_TYPE triggerLock = portMUX_INITIALIZER_UNLOCKED;
int64_t pendingTriggerUs = -1;
TimingLog timingLog;
WebServer web(80);
bool logServerStarted = false;

void serveWifi(void *) {
  for (;;) {
    if (WiFi.status() == WL_CONNECTED) web.handleClient();
    vTaskDelay(pdMS_TO_TICKS(5));
  }
}

void publishTiming(const TimingEvent &event) {
  char line[96];
  if (event.lightUs >= 0) {
    snprintf(line, sizeof(line), "timing,%s,%" PRId64 ",%" PRId64 ",%" PRId64,
             event.status, event.triggerUs, event.lightUs, event.lightUs - event.triggerUs);
  } else {
    snprintf(line, sizeof(line), "timing,%s,%" PRId64, event.status, event.triggerUs);
  }
  timingLog.append(line);
  Serial.println(line);
}

void recordTiming(const char *status, int64_t triggerUs, int64_t lightUs = -1) {
  const TimingEvent event{status, triggerUs, lightUs};
  if (xQueueSend(timingEvents, &event, 0) != pdPASS) timingQueueOverflow.store(true);
}

void IRAM_ATTR captureTrigger() {
  const int64_t nowUs = esp_timer_get_time();
  portENTER_CRITICAL_ISR(&triggerLock);
  pendingTriggerUs = nowUs;
  portEXIT_CRITICAL_ISR(&triggerLock);
}

void measureTransition(int64_t nowUs, SensorSnapshot &reading) {
  static int64_t activeTriggerUs = -1;
  static bool havePreviousSample = false;
  static bool wasLit = false;
  const bool lit = brighterIsHigher ? reading.sample >= lightThreshold : reading.sample <= lightThreshold;

  portENTER_CRITICAL(&triggerLock);
  int64_t triggerUs = -1;
  if (pendingTriggerUs >= 0 && pendingTriggerUs <= nowUs) {
    triggerUs = pendingTriggerUs;
    pendingTriggerUs = -1;
  }
  portEXIT_CRITICAL(&triggerLock);

  if (triggerUs >= 0) {
    if (activeTriggerUs >= 0) {
      recordTiming("replaced", activeTriggerUs);
    }
    activeTriggerUs = -1;
    if (havePreviousSample && !wasLit) {
      activeTriggerUs = triggerUs;
      reading.state = TrialState::waiting;
    } else {
      recordTiming("no_dark_baseline", triggerUs);
      reading.state = TrialState::noDarkBaseline;
    }
  }
  if (activeTriggerUs >= 0) {
    const int64_t elapsedUs = nowUs - activeTriggerUs;
    if (elapsedUs >= triggerTimeoutUs) {
      recordTiming("timeout", activeTriggerUs);
      activeTriggerUs = -1;
      reading.state = TrialState::timeout;
    } else if (lit) {
      recordTiming("ok", activeTriggerUs, nowUs);
      activeTriggerUs = -1;
      reading.delayUs = elapsedUs;
      reading.state = TrialState::measured;
    }
  }
  havePreviousSample = true;
  wasLit = lit;
}

void sampleAdc(void *) {
  SensorSnapshot reading{};
  TickType_t lastWake = xTaskGetTickCount();
  for (;;) {
    const int64_t nowUs = esp_timer_get_time();
    reading.sample = analogRead(sensorPin);
    measureTransition(nowUs, reading);
    reading.ready = true;
    portENTER_CRITICAL(&snapshotLock);
    latestSample = reading;
    portEXIT_CRITICAL(&snapshotLock);

    const TickType_t nowTick = xTaskGetTickCount();
    if (nowTick - lastWake >= sampleIntervalTicks) lastWake = nowTick;
    vTaskDelayUntil(&lastWake, sampleIntervalTicks);
  }
}

void updateDisplay(const SensorSnapshot &reading) {
  auto &display = M5.Display;
  display.setTextSize(3);
  display.setCursor(12, 12);
  display.printf("%4u", static_cast<unsigned>(reading.sample));

  static String shownWifi;
  const String wifi = !logServerStarted ? "Log offline" :
                      WiFi.status() == WL_CONNECTED ? WiFi.localIP().toString() : "Connecting";
  if (wifi != shownWifi) {
    shownWifi = wifi;
    display.fillRect(0, 72, display.width(), 16, TFT_BLACK);
    display.setTextSize(2);
    display.setCursor(12, 72);
    display.print(wifi);
  }

  static TrialState shownState = TrialState::idle;
  static int64_t shownDelayUs = -1;
  if (reading.state == shownState && reading.delayUs == shownDelayUs) {
    return;
  }
  shownState = reading.state;
  shownDelayUs = reading.delayUs;
  display.fillRect(0, 100, display.width(), display.height() - 100, TFT_BLACK);
  display.setTextSize(2);
  display.setCursor(12, 106);
  switch (reading.state) {
    case TrialState::idle: display.print("No trial yet"); break;
    case TrialState::waiting: display.print("Waiting for light"); break;
    case TrialState::noDarkBaseline: display.print("No dark baseline"); break;
    case TrialState::timeout: display.print("Timeout (3 s)"); break;
    case TrialState::measured:
      display.printf("Delay: %.1f ms", reading.delayUs / 1000.0);
      break;
  }
}
}

void runSensor();

void startSensor() {
  displayReady = M5.getDisplayCount() > 0;
  if (displayReady) {
    auto &display = M5.Display;
    display.setRotation(1);
    display.fillScreen(TFT_BLACK);
    display.setTextColor(TFT_WHITE, TFT_BLACK);
    display.setTextSize(2);
    display.setCursor(12, 46);
    display.printf("Lit: %s %u", brighterIsHigher ? ">=" : "<=",
                   static_cast<unsigned>(lightThreshold));
  } else {
    Serial.println("Could not initialize the StickS3 display.");
  }

  analogReadResolution(12);
  analogSetPinAttenuation(sensorPin, ADC_11db);
  pinMode(triggerPin, INPUT_PULLDOWN);
  dmx_node::disableWifiSleep();
  timingEvents = xQueueCreate(16, sizeof(TimingEvent));
  if (!timingEvents ||
      xTaskCreatePinnedToCore(sampleAdc, "sensor-adc", 4096, nullptr, 2, nullptr, ARDUINO_RUNNING_CORE) != pdPASS) {
    if (timingEvents) {
      vQueueDelete(timingEvents);
      timingEvents = nullptr;
    }
    Serial.println("Could not start the ADC sampling task.");
    if (displayReady) {
      M5.Display.setCursor(12, 106);
      M5.Display.print("ADC task failed");
    }
    return;
  }
  attachInterrupt(digitalPinToInterrupt(triggerPin), captureTrigger, RISING);

  web.on("/timing-log", HTTP_GET, [] { timingLog.serve(web); });
  web.begin();
  logServerStarted = xTaskCreatePinnedToCore(serveWifi, "sensor-http", 4096, nullptr, 1, nullptr, 0) == pdPASS;
  if (!logServerStarted) {
    web.stop();
    Serial.println("Could not start sensor Wi-Fi log server task.");
  }
  if (!dmx_node::startWorker([](void *) { for (;;) runSensor(); }, "sensor-events") && displayReady) {
    M5.Display.setCursor(12, 106);
    M5.Display.print("Event task failed");
  }
}

void runSensor() {
  static int64_t lastDisplayUs = -displayIntervalUs;
  TimingEvent event;
  while (timingEvents && xQueueReceive(timingEvents, &event, 0) == pdPASS) {
    publishTiming(event);
  }
  if (timingQueueOverflow.exchange(false)) {
    Serial.println("Sensor timing queue overflow: trial events were lost.");
  }
  const int64_t nowUs = esp_timer_get_time();
  if (displayReady && nowUs - lastDisplayUs >= displayIntervalUs) {
    dmx_node::drawBattery();
    lastDisplayUs = nowUs;
    portENTER_CRITICAL(&snapshotLock);
    const SensorSnapshot reading = latestSample;
    portEXIT_CRITICAL(&snapshotLock);
    if (reading.ready) updateDisplay(reading);
  }
  delay(1);
}
