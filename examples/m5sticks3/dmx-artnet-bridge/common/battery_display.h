#pragma once

#include <M5Unified.h>
#include <atomic>

namespace dmx_node {
constexpr int batteryWidth = 56;
constexpr int batteryRowHeight = 28;

inline std::atomic<int> &batteryPercent() {
  static std::atomic<int> percent{-1};
  return percent;
}

inline void watchBattery(Device &sleepManager) {
  static Callback update([](Device &device) {
    // IoTEmpower's sleep manager puts battery percentage in subdevice 1.
    const auto &battery = device.value(1);
    if (!battery.empty()) {
      const long percent = battery.as_int();
      if (percent >= 0 && percent <= 100) {
        batteryPercent().store(static_cast<int>(percent));
      }
    }
    return true;
  });
  sleepManager.with_on_change_callback(update);
}

inline void drawBattery() {
  static int shown = -2;
  const int percent = batteryPercent().load();
  if (percent == shown) return;
  shown = percent;

  char label[5];
  if (percent < 0) {
    snprintf(label, sizeof(label), "--%%");
  } else {
    snprintf(label, sizeof(label), "%d%%", percent);
  }
  auto &display = M5.Display;
  const auto style = display.getTextStyle();
  display.fillRect(display.width() - batteryWidth, 0, batteryWidth, batteryRowHeight, TFT_BLACK);
  display.setTextColor(TFT_WHITE, TFT_BLACK);
  display.setTextSize(2);
  display.setTextDatum(top_right);
  display.drawString(label, display.width() - 8, 8);
  display.setTextStyle(style);
}
}
