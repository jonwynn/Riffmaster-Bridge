#include "controller.h"

namespace riff {
VIGEM_ERROR Controller::open() {
    client_ = vigem_alloc();
    if (!client_) return VIGEM_ERROR_BUS_ACCESS_FAILED;
    VIGEM_ERROR rc = vigem_connect(client_);
    if (!VIGEM_SUCCESS(rc)) return rc;
    connected_ = true;
    target_ = vigem_target_x360_alloc();
    if (!target_) return VIGEM_ERROR_INVALID_TARGET;

    // Match the instrument identity used by RB4InstrumentMapper. The
    // virtual XInput subtype may still be displayed as a generic gamepad.
    vigem_target_set_vid(target_, 0x1bad);
    vigem_target_set_pid(target_, 0x0719);
    rc = vigem_target_add(client_, target_);
    if (!VIGEM_SUCCESS(rc)) return rc;
    attached_ = true;
    return send({});
}

VIGEM_ERROR Controller::send(const Frame& f) {
    if (!attached_) return VIGEM_ERROR_TARGET_NOT_PLUGGED_IN;
    XUSB_REPORT report{};
    report.wButtons = f.buttons;
    report.sThumbLX = f.joy_x;
    report.sThumbLY = f.joy_y;
    report.sThumbRX = f.whammy;
    report.sThumbRY = f.tilt;
    report.bLeftTrigger = f.pickup;
    return vigem_target_x360_update(client_, target_, report);
}

unsigned Controller::slot() const {
    if (!attached_) return 0;
    ULONG user = 0;
    const auto rc = vigem_target_x360_get_user_index(client_, target_, &user);
    return VIGEM_SUCCESS(rc) && user < 4 ? user + 1 : 0;
}

VIGEM_ERROR Controller::close() {
    VIGEM_ERROR rc = VIGEM_ERROR_NONE;
    if (attached_) {
        send({});
        rc = vigem_target_remove(client_, target_);
        attached_ = false;
    }
    if (target_) vigem_target_free(target_);
    if (connected_) vigem_disconnect(client_);
    if (client_) vigem_free(client_);
    client_ = nullptr;
    target_ = nullptr;
    connected_ = false;
    return rc;
}
}
