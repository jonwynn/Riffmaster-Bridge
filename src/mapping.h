#pragma once

#include <cstddef>
#include <cstdint>

namespace riff {
constexpr bool is_receiver(uint16_t vendor, uint16_t product) noexcept {
    return vendor == 0x0e6f && product == 0x0248;
}

struct Frame {
    uint16_t buttons = 0;
    int16_t joy_x = 0, joy_y = 0, whammy = -32768, tilt = 0;
    uint8_t pickup = 26, frets = 0, bar = 0, angle = 0;
};

// GameInput supplies the message ID separately from the GIP payload.
bool decode(uint32_t message, const uint8_t* data, size_t length, Frame& frame) noexcept;
}
