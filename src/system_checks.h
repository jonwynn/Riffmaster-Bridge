#pragma once
#include <string>

namespace riff {
enum class Mode { none, legacy, native_game, unknown };
enum class Gate { ok, native_game, mapper, runtime, developer, bus, receiver, multiple, platform };

struct SystemChecks {
    Mode game = Mode::none;
    bool mapper = false;
    bool admin = false;
    bool developer = false;
    bool driver = false;
    bool runtime = false;
    bool wrong_driver = false;
    int receivers = -1;
    std::wstring installed;
    Gate gate() const noexcept;
    bool operator==(const SystemChecks& o) const;
};
SystemChecks inspect();
bool admin_mode();
bool developer_mode();
bool read_light_preference();
bool save_light_preference(bool light);
bool request_admin(unsigned& error);
}
