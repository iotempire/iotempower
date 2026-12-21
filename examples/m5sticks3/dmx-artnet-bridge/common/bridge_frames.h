#pragma once

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace bridge_frames {
constexpr size_t slots = 512;
constexpr char hexDigits[] = "0123456789abcdef";
constexpr uint8_t mqttPrefix[] = {'D', 'M', 'X', 2};
constexpr size_t mqttSize = sizeof(mqttPrefix) + slots;
constexpr uint8_t fragmentPrefix[] = {'D', 'M', 'X', 3};
constexpr size_t fragmentHeader = sizeof(fragmentPrefix) + 2;
constexpr size_t fragmentSlots = 240;
constexpr uint8_t fragmentCount = (slots + fragmentSlots - 1) / fragmentSlots;
constexpr size_t maxFragmentSize = fragmentHeader + fragmentSlots;

inline void encodeHex(const uint8_t *values, char (&text)[slots * 2 + 1]) {
  for (size_t i = 0; i < slots; ++i) {
    text[2 * i] = hexDigits[values[i] >> 4];
    text[2 * i + 1] = hexDigits[values[i] & 15];
  }
  text[slots * 2] = '\0';
}

inline bool decodeHex(const char *text, size_t length, uint8_t (&values)[slots]) {
  if (length != slots * 2) return false;
  for (size_t i = 0; i < slots; ++i) {
    const char high = text[2 * i];
    const char low = text[2 * i + 1];
    const char *h = high ? std::strchr(hexDigits, high) : nullptr;
    const char *l = low ? std::strchr(hexDigits, low) : nullptr;
    if (!h || !l) return false;
    values[i] = static_cast<uint8_t>(((h - hexDigits) << 4) | (l - hexDigits));
  }
  return true;
}

inline size_t fragmentLength(uint8_t index) {
  return index < fragmentCount - 1 ? fragmentSlots : slots - fragmentSlots * (fragmentCount - 1);
}

inline size_t encodeFragment(const uint8_t *values, uint8_t frameId, uint8_t index,
                             uint8_t (&packet)[maxFragmentSize]) {
  std::memcpy(packet, fragmentPrefix, sizeof(fragmentPrefix));
  packet[4] = frameId;
  packet[5] = index;
  const size_t count = fragmentLength(index);
  std::memcpy(packet + fragmentHeader, values + index * fragmentSlots, count);
  return fragmentHeader + count;
}

class Assembly {
public:
  void reset() { next = 0; }

  bool accept(const uint8_t *mac, const uint8_t *packet, size_t size, uint32_t nowMs) {
    if (size < fragmentHeader || std::memcmp(packet, fragmentPrefix, sizeof(fragmentPrefix))) return false;
    const uint8_t index = packet[5];
    if (index >= fragmentCount || size != fragmentHeader + fragmentLength(index)) return false;
    if (index == 0) {
      std::memcpy(source, mac, sizeof(source));
      frameId = packet[4];
      started = nowMs;
      next = 0;
    }
    if (next != index || packet[4] != frameId || std::memcmp(source, mac, sizeof(source)) ||
        nowMs - started >= 200) return false;
    std::memcpy(values + index * fragmentSlots, packet + fragmentHeader, fragmentLength(index));
    if (++next != fragmentCount) return false;
    reset();
    return true;
  }

  uint8_t values[slots]{};

private:
  uint8_t source[6]{};
  uint8_t frameId = 0;
  uint8_t next = 0;
  uint32_t started = 0;
};
}
