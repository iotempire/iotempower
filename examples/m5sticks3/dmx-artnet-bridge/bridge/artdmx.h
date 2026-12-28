// SPDX-FileCopyrightText: 2026 SebasAbt
// SPDX-License-Identifier: MIT
#pragma once

#include "../common/artnet.h"

namespace artnet {
using Frame = uint8_t[maxSlots + 1];
using Packet = uint8_t[headerSize + maxSlots];

inline bool encode(const Frame &frame, uint16_t universe, Packet &packet) {
    if (frame[0] != 0 || universe > 0x7fff) return false;
    const uint8_t header[headerSize] = {
        'A', 'r', 't', '-', 'N', 'e', 't', 0,
        0x00, 0x50, 0, 14, 0, 0,
        static_cast<uint8_t>(universe), static_cast<uint8_t>(universe >> 8), 2, 0};
    std::memcpy(packet, header, sizeof(header));
    std::memcpy(packet + headerSize, frame + 1, maxSlots);
    return true;
}
}
