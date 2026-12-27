#pragma once

#include "mapping.h"
#include <windows.h>
#include <ViGEm/Client.h>

namespace riff {
class Controller {
public:
    Controller() = default;
    ~Controller() { close(); }
    Controller(const Controller&) = delete;
    Controller& operator=(const Controller&) = delete;

    VIGEM_ERROR open();
    VIGEM_ERROR send(const Frame& frame);
    VIGEM_ERROR close();
    unsigned slot() const;

private:
    PVIGEM_CLIENT client_ = nullptr;
    PVIGEM_TARGET target_ = nullptr;
    bool connected_ = false;
    bool attached_ = false;
};
}
