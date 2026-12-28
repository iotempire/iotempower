#undef init
#undef start

#include <WebServer.h>
#include "../../role.h"

virtual(adc).with_fps(1).with_loop([] {
  static int previous = -1;
  portENTER_CRITICAL(&snapshotLock);
  const SensorSnapshot reading = latestSample;
  portEXIT_CRITICAL(&snapshotLock);
  if (reading.ready && reading.sample != previous) {
    IN(adc).report(static_cast<int>(reading.sample));
    previous = reading.sample;
  }
});

void iotempower_start() {
  dmx_node::watchBattery(IN(sleep_mgr));
  startSensor();
}
