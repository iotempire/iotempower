#undef init
#undef start

// PlatformIO's dependency scanner only follows headers inside the staged project.
#include <HTTPClient.h>
#include <PubSubClient.h>
#include <WebServer.h>
// IoTEmpower links this file as build/src/setup.h.
#include "../../role.h"

virtual(wifi_status).with_fps(1).with_loop([] {
  static int previous = -1;
  const int connected = WiFi.isConnected();
  if (connected != previous) {
    IN(wifi_status).report(connected ? "connected" : "disconnected");
    previous = connected;
  }
});

void iotempower_init() {
  pinMode(triggerPin, OUTPUT);
  digitalWrite(triggerPin, LOW);
}

void iotempower_start() {
  dmx_node::watchBattery(IN(sleep_mgr));
  startSender();
}
