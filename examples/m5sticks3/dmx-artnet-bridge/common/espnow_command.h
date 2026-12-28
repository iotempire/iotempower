#pragma once

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace espnow {
constexpr uint16_t maxChannel = 512;
constexpr uint8_t signature[] = {'D', 'M', 'X', 1};
constexpr size_t packetSize = sizeof(signature) + 3;

struct Command {
  uint16_t channel;
  uint8_t value;
};

inline void encode(uint8_t (&packet)[packetSize], Command command) {
  std::memcpy(packet, signature, sizeof(signature));
  packet[4] = static_cast<uint8_t>(command.channel >> 8);
  packet[5] = static_cast<uint8_t>(command.channel);
  packet[6] = command.value;
}

inline bool decode(const uint8_t *packet, size_t size, Command &command) {
  if (size != packetSize || std::memcmp(packet, signature, sizeof(signature)) != 0) {
    return false;
  }
  const auto channel = static_cast<uint16_t>((packet[4] << 8) | packet[5]);
  if (channel == 0 || channel > maxChannel) {
    return false;
  }
  command = {channel, packet[6]};
  return true;
}
}
