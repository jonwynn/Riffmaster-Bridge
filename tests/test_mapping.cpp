// Standalone mapping tests. No hardware, service, game or virtual controller required.
#include "mapping.h"
#include <array>
#include <cstdio>
#include <cstdlib>

using namespace riff;
static unsigned checks;
static void check(bool value, const char* test) {
    if (!value) { std::fprintf(stderr, "FAIL %s\n", test); std::exit(1); }
    ++checks;
}

int main() {
    std::array<uint8_t, 64> sample{};
    Frame f{};
    check(is_receiver(0x0e6f, 0x0248) && !is_receiver(0x0e6f, 0x0249) &&
          !is_receiver(0x1bad, 0x0719), "only supported Xbox receiver, never virtual output");
    for (unsigned size = 0; size <= 64; ++size) {
        check(decode(0x20, sample.data(), size, f) == (size == 28 || size == 32), "known GIP sizes");
    }
    check(!decode(0x20, nullptr, 32, f) && !decode(0x21, sample.data(), 32, f), "invalid data");
    check(decode(0x20, sample.data(), 32, f) && f.buttons == 0 && f.whammy == -32768 &&
          f.tilt == 0 && f.joy_x == 0 && f.joy_y == 0 && f.pickup == 26, "rest state");
    constexpr uint16_t masks[] = {0x1000, 0x2000, 0x8000, 0x4000, 0x0100};
    for (int upper = 0; upper < 32; ++upper) {
        for (int lower = 0; lower < 32; ++lower) {
            sample[5] = uint8_t(upper); sample[6] = uint8_t(lower);
            uint16_t expected = lower ? 0x40 : 0;
            for (int i = 0; i < 5; ++i) if ((upper | lower) & (1 << i)) expected |= masks[i];
            check(decode(0x20, sample.data(), 32, f) && f.buttons == expected &&
                  f.frets == (upper | lower), "upper and solo fret combinations");
        }
    }
    sample.fill(0);
    for (int bits = 0; bits < 65536; ++bits) {
        sample[0] = uint8_t(bits); sample[1] = uint8_t(bits >> 8);
        const int expected = ((bits >> 8) & 15) | ((bits & 12) << 2) |
                             ((bits & 0x4000) ? 0x40 : 0);
        check(decode(0x20, sample.data(), 28, f) && f.buttons == expected, "menu, view, directions, stick");
    }
    sample.fill(0);
    sample[5] = 3; sample[1] = 2;
    check(decode(0x20, sample.data(), 32, f) && f.buttons == 0x3002, "green + red + down");
    sample.fill(0);
    check(decode(0x20, sample.data(), 32, f) && f.buttons == 0, "release after chord");
    for (int i = 0; i <= 255; ++i) {
        sample[2] = sample[3] = uint8_t(i);
        auto old = f;
        check(decode(0x20, sample.data(), 32, f) && f.whammy >= old.whammy && f.tilt >= old.tilt &&
              f.tilt >= 0 && f.buttons == 0, "continuous axes independent of strum");
    }
    check(f.whammy == 32767 && f.tilt == 32767, "full positive endpoints");
    sample[10] = 0x00; sample[11] = 0x80; sample[12] = 0xff; sample[13] = 0x7f;
    check(decode(0x20, sample.data(), 32, f) && f.joy_x == -32768 && f.joy_y == 32767,
          "signed joystick axes");
    sample[5] = 0xff; sample[6] = 0xe0;
    check(decode(0x20, sample.data(), 32, f) && f.buttons == 0xf100, "unused fret bits ignored");
    check(!decode(0x20, sample.data(), 0, f) && f.buttons == 0 && f.whammy == -32768,
          "invalid packet cannot retain a held chord");
    std::printf("PASS %u mapping assertions\n", checks);
}
