#pragma once

#include <Arduino.h>
#include <WiFi.h>

namespace dmx_node {
inline void disableWifiSleep() {
  if (!WiFi.setSleep(false)) {
    Serial.println("Could not disable Wi-Fi power saving.");
  }
}

inline String benchmarkBroker() {
#ifdef mqtt_server
  return mqtt_server;
#else
  const IPAddress gateway = WiFi.gatewayIP();
  return gateway == IPAddress() ? String() : gateway.toString();
#endif
}

inline bool startWorker(TaskFunction_t work, const char *name) {
  if (xTaskCreatePinnedToCore(work, name, 8192, nullptr, 1, nullptr, ARDUINO_RUNNING_CORE) == pdPASS) {
    return true;
  }
  Serial.printf("Could not start %s task.\n", name);
  return false;
}
}
