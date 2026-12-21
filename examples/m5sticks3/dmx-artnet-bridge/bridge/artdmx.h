// SPDX-FileCopyrightText: 2026 SebasAbt
// SPDX-License-Identifier: MIT
#pragma once

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace artnet {
constexpr uint16_t port = 6454;
constexpr size_t slots = 512;
constexpr size_t headerSize = 18;
using Frame = uint8_t[slots + 1];
using Packet = uint8_t[headerSize + slots];

inline bool encode(const Frame &frame, uint16_t universe, Packet &packet) {
    if (frame[0] != 0 || universe > 0x7fff) return false;
    const uint8_t header[headerSize] = {
        'A', 'r', 't', '-', 'N', 'e', 't', 0,
        0x00, 0x50, 0, 14, 0, 0,
        static_cast<uint8_t>(universe), static_cast<uint8_t>(universe >> 8), 2, 0};
    std::memcpy(packet, header, sizeof(header));
    std::memcpy(packet + headerSize, frame + 1, slots);
    return true;
}
}
