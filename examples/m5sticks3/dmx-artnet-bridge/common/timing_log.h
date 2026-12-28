#pragma once

#include <Arduino.h>
#include <WebServer.h>
#include <esp_system.h>

class TimingLog {
 public:
  void append(const char *line) {
    portENTER_CRITICAL(&lock_);
    auto &entry = entries_[latest_ % capacity];
    strncpy(entry, line, sizeof(entry) - 1);
    entry[sizeof(entry) - 1] = '\0';
    ++latest_;
    portEXIT_CRITICAL(&lock_);
  }

  void serve(WebServer &server) {
    if (!boot_) boot_ = esp_random() | 1;
    portENTER_CRITICAL(&lock_);
    const uint32_t latest = latest_;
    portEXIT_CRITICAL(&lock_);
    const uint32_t first = latest > capacity ? latest - capacity + 1 : 1;
    String body;
    if (latest && !body.reserve((latest - first + 1) * (sizeof(entries_[0]) + 12))) {
      server.send(503, "text/plain", "Could not allocate timing log snapshot.");
      return;
    }
    for (uint32_t id = first; id <= latest; ++id) {
      char line[sizeof(entries_[0])];
      portENTER_CRITICAL(&lock_);
      const bool available = latest_ - id < capacity;
      if (available) memcpy(line, entries_[(id - 1) % capacity], sizeof(line));
      portEXIT_CRITICAL(&lock_);
      if (!available) {
        server.send(503, "text/plain", "Timing log changed during download.");
        return;
      }
      body += id;
      body += ',';
      body += line;
      body += '\n';
    }
    server.sendHeader("X-Timing-Boot", String(boot_));
    server.sendHeader("Cache-Control", "no-store");
    server.send(200, "text/plain", body);
  }

 private:
  static constexpr uint32_t capacity = 128;
  char entries_[capacity][96] = {};
  portMUX_TYPE lock_ = portMUX_INITIALIZER_UNLOCKED;
  uint32_t latest_ = 0;
  uint32_t boot_ = 0;
};
