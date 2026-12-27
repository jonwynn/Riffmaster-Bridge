#pragma once

#include "mapping.h"
#include <memory>

namespace riff {
enum class Phase {
    starting, waiting, multiple, attaching, ready, live, closed,
    runtime_error, input_error, driver_error, output_error, overflow, cleanup_error
};

struct Status {
    Phase phase = Phase::starting;
    unsigned error = 0;
    unsigned slot = 0; // 1 through 4 are Windows slots only. Zero is unknown.
    uint64_t sent = 0;
    uint64_t bad = 0;
    uint64_t up = 0, down = 0;
    uint16_t seen = 0;
    uint8_t played = 0, peak_bar = 0;
    Frame current{};
};

class Bridge {
public:
    Bridge();
    ~Bridge();
    Bridge(const Bridge&) = delete;
    Bridge& operator=(const Bridge&) = delete;
    Status status() const;
    void request_stop() noexcept;
    bool finished() const noexcept;

private:
    struct Worker;
    std::unique_ptr<Worker> worker_;
};
}
