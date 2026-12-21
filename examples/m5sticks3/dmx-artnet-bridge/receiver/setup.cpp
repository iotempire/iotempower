#undef init
#undef start

#include <WebServer.h>
#include <esp_dmx.h>
#include "../../role.h"

virtual(dmx_status).with_fps(1).with_loop([] {
  static int previous = -1;
  const int ready = dmxReady.load();
  if (ready != previous) {
    IN(dmx_status).report(ready ? "ready" : "not_ready");
    previous = ready;
  }
});

void iotempower_start() {
  dmx_node::watchBattery(IN(sleep_mgr));
  startReceiver();
}
