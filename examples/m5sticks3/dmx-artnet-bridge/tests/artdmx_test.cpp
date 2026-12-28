// SPDX-FileCopyrightText: 2026 SebasAbt
// SPDX-License-Identifier: MIT
#include "../bridge/artdmx.h"

#include <cassert>

int main() {
    artnet::Frame frame{};
    artnet::Packet packet{};
    for (size_t i = 1; i < sizeof(frame); ++i) frame[i] = static_cast<uint8_t>(i + i / 256);

    assert(artnet::encode(frame, 0x1234, packet));
    const uint8_t expected[] = {'A', 'r', 't', '-', 'N', 'e', 't', 0,
                                0, 0x50, 0, 14, 0, 0, 0x34, 0x12, 2, 0};
    assert(std::memcmp(packet, expected, sizeof(expected)) == 0);
    assert(sizeof(packet) == sizeof(expected) + 512);
    assert(std::memcmp(packet + sizeof(expected), frame + 1, 512) == 0);
    assert(!artnet::encode(frame, 0x8000, packet));
    frame[0] = 0xcc;
    assert(!artnet::encode(frame, 0, packet));
}
