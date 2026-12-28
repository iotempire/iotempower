#pragma once

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace artnet {
constexpr uint16_t port = 6454;
constexpr uint16_t universe = 0;
constexpr size_t headerSize = 18;
constexpr size_t maxSlots = 512;

struct ArtDmx {
  const uint8_t *slots;
  size_t count;
  uint8_t sequence;
};

inline ArtDmx parse(const uint8_t *packet, size_t size) {
  if (size < headerSize || std::memcmp(packet, "Art-Net", 8) != 0 ||
      packet[8] != 0x00 || packet[9] != 0x50 ||
      ((packet[10] << 8) | packet[11]) < 14 ||
      ((packet[15] << 8) | packet[14]) != universe) {
    return {};
  }
  const size_t count = (packet[16] << 8) | packet[17];
  if (count < 2 || count > maxSlots || count % 2 != 0 || size != headerSize + count) {
    return {};
  }
  return {packet + headerSize, count, packet[12]};
}

inline bool isNewSequence(uint8_t previous, uint8_t next) {
  if (previous == 0 || next == 0) {
    return true;
  }
  // The enabled sequence wraps from 255 to 1, skipping 0.
  const int distance = (next - previous + 255) % 255;
  return distance > 0 && distance <= 127;
}
}  // namespace artnet
