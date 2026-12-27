#include "mapping.h"

namespace riff {
static int16_t stick(const uint8_t* data) noexcept {
    const auto value = unsigned(data[0]) | (unsigned(data[1]) << 8);
    return static_cast<int16_t>(value < 32768 ? int(value) : int(value) - 65536);
}

bool decode(uint32_t message, const uint8_t* data, size_t length, Frame& frame) noexcept {
    frame = {};
    if (message != 0x20 || !data || (length != 28 && length != 32)) return false;

    // The separate fret masks preserve combinations across both banks. The
    // duplicated face-button bits in the first two bytes are intentionally ignored.
    const uint8_t solo = data[6] & 31;
    frame.frets = (data[5] | solo) & 31;
    frame.buttons = uint16_t((data[1] & 15) | ((data[0] & 12) << 2));
    constexpr uint16_t fret_buttons[] = {0x1000, 0x2000, 0x8000, 0x4000, 0x0100};
    for (unsigned i = 0; i < 5; ++i) {
        if (frame.frets & (1u << i)) frame.buttons |= fret_buttons[i];
    }
    if (solo || (data[1] & 0x40)) frame.buttons |= 0x0040;
    frame.angle = data[2];
    frame.bar = data[3];
    frame.whammy = int16_t(int(frame.bar) * 257 - 32768);
    frame.tilt = int16_t(int(frame.angle) * 32767 / 255);
    const int selector = data[4] >> 4;
    frame.pickup = uint8_t(selector <= 4 ? 26 + 51 * selector : 26);
    frame.joy_x = stick(data + 10);
    frame.joy_y = stick(data + 12);
    return true;
}
} // namespace riff
