#include "bridge.h"
#include "controller.h"
#include <GameInput.h>
#include <wrl/client.h>
#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <mutex>
#include <thread>
#include <vector>

namespace riff {
using namespace GameInput::v4;
using Microsoft::WRL::ComPtr;
using namespace std::chrono_literals;

struct Bridge::Worker {
    mutable std::mutex lock;
    std::condition_variable changed;
    std::vector<ComPtr<IGameInputDevice>> devices;
    uint64_t generation = 0, active = 0, last_time = 0;
    bool stopping = false, overrun = false;
    std::array<Frame, 256> queue{};
    size_t head = 0, size = 0;
    Status view{};
    std::atomic<bool> done{false};
    std::thread thread;

    Worker() : thread([this] { run(); done.store(true); }) {}
    ~Worker() {
        stop();
        if (thread.joinable()) thread.join();
    }

    void stop() noexcept {
        std::lock_guard guard(lock);
        stopping = true;
        changed.notify_all();
    }

    void phase(Phase value, unsigned code = 0) {
        std::lock_guard guard(lock);
        view.phase = value;
        view.error = code;
        view.current = {};
        view.slot = 0;
    }

    static void CALLBACK on_device(GameInputCallbackToken, void* context,
                                   GameInputDeviceEvent event, IGameInputDevice* device) noexcept {
        if (event != GameInputDeviceEventConnected && event != GameInputDeviceEventDisconnected) return;
        auto& self = *static_cast<Worker*>(context);
        std::lock_guard guard(self.lock);
        if (self.stopping) return;
        auto& all = self.devices;
        const auto item = std::find_if(all.begin(), all.end(), [device](const auto& entry) {
            return entry.Get() == device;
        });
        if (event == GameInputDeviceEventConnected) {
            if (item != all.end() || !is_receiver(device->GetVendorId(), device->GetProductId())) return;
            try { all.emplace_back(device); }
            catch (...) { self.overrun = true; self.changed.notify_all(); return; }
        } else {
            if (item == all.end()) return;
            all.erase(item);
        }
        ++self.generation;
        self.changed.notify_all();
    }

    static void CALLBACK on_reading(GameInputCallbackToken, void* context, IGameInputReading* reading) noexcept {
        auto& self = *static_cast<Worker*>(context);
        ComPtr<IGameInputRawDeviceReport> report;
        if (!reading->GetRawReport(&report) || !report) return;
        GameInputRawDeviceReportInfo info{};
        report->GetReportInfo(&info);
        if (info.id != 0x20 || info.kind != GameInputRawInputReport) return;
        const auto count = report->GetRawDataSize();
        uint8_t bytes[32]{};
        Frame frame{};
        const bool valid = count > 0 && count <= sizeof(bytes) &&
            report->GetRawData(count, bytes) == count && decode(info.id, bytes, count, frame);

        std::lock_guard guard(self.lock);
        if (self.stopping || !self.active || self.generation != self.active || self.overrun) return;
        // GameInput can send a zero-length initial rest state before the first physical input.
        if (!count && !self.last_time) return;
        const auto stamp = reading->GetTimestamp();
        if (stamp < self.last_time) return;
        self.last_time = stamp;
        if (!valid) ++self.view.bad;
        if (self.size >= self.queue.size()) {
            self.overrun = true;
        } else {
            self.queue[(self.head + self.size) % self.queue.size()] = valid ? frame : Frame{};
            ++self.size;
        }
        self.changed.notify_all();
    }

    bool pump(IGameInput* game, IGameInputDevice* device, uint64_t id) {
        Controller controller;
        const auto connected = controller.open();
        if (!VIGEM_SUCCESS(connected)) {
            phase(Phase::driver_error, unsigned(connected));
            return false;
        }
        const unsigned slot = controller.slot();
        {
            std::lock_guard guard(lock);
            if (generation != id || stopping) return true;
            view = {};
            view.phase = Phase::ready;
            view.slot = slot;
            active = id;
            size = head = last_time = 0;
        }

        GameInputCallbackToken token{};
        HRESULT result = game->RegisterReadingCallback(device, GameInputKindRawDeviceReport,
                                                       this, on_reading, &token);
        if (FAILED(result)) {
            phase(Phase::input_error, unsigned(result));
            return false;
        }
        // Only the worker writes to ViGEmBus. No driver I/O runs under the callback mutex.
        bool ok = true;
        while (ok) {
            Frame next;
            {
                std::unique_lock guard(lock);
                changed.wait(guard, [&] { return stopping || overrun || generation != id || size; });
                if (stopping || overrun || generation != id) break;
                next = queue[head];
                head = (head + 1) % queue.size();
                --size;
            }
            const auto rc = controller.send(next);
            if (!VIGEM_SUCCESS(rc)) {
                phase(Phase::output_error, unsigned(rc));
                ok = false;
            } else {
                std::lock_guard guard(lock);
                const auto rise = next.buttons & ~view.current.buttons;
                view.up += unsigned((rise & 1) != 0);
                view.down += unsigned((rise & 2) != 0);
                view.current = next;
                view.seen |= next.buttons;
                view.played |= next.frets;
                view.peak_bar = (std::max)(view.peak_bar, next.bar);
                ++view.sent;
                view.phase = Phase::live;
            }
        }
        {
            std::lock_guard guard(lock);
            active = 0;
            size = 0;
            view.current = {};
            view.slot = 0;
        }
        game->UnregisterCallback(token);
        const auto unplug = controller.close();
        if (!VIGEM_SUCCESS(unplug)) {
            phase(Phase::cleanup_error, unsigned(unplug));
            return false;
        }
        return ok;
    }

    void run() {
        ComPtr<IGameInput> game;
        HRESULT result = GameInputCreate(&game);
        if (FAILED(result)) { phase(Phase::runtime_error, unsigned(result)); return; }
        game->EnableBackgroundInput(true);
        GameInputCallbackToken token{};
        result = game->RegisterDeviceCallback(nullptr, GameInputKindRawDeviceReport,
                                               this, on_device, &token);
        if (FAILED(result)) { phase(Phase::input_error, unsigned(result)); return; }
        while (true) {
            ComPtr<IGameInputDevice> device;
            uint64_t id = 0;
            {
                std::unique_lock guard(lock);
                if (stopping || overrun) break;
                id = generation;
                if (devices.size() != 1) {
                    view.phase = devices.empty() ? Phase::waiting : Phase::multiple;
                    changed.wait(guard, [&] { return stopping || overrun || generation != id; });
                    continue;
                }
                view.phase = Phase::attaching;
                if (changed.wait_for(guard, 200ms, [&] { return stopping || overrun || generation != id; }))
                    continue;
                device = devices.front();
            }
            if (!pump(game.Get(), device.Get(), id)) break;
        }
        game->UnregisterCallback(token);
        std::lock_guard guard(lock);
        if (overrun) view.phase = Phase::overflow;
        else if (stopping && view.phase != Phase::cleanup_error) view.phase = Phase::closed;
        devices.clear();
    }
};

Bridge::Bridge() : worker_(std::make_unique<Worker>()) {}
Bridge::~Bridge() = default;
Status Bridge::status() const {
    std::lock_guard guard(worker_->lock);
    return worker_->view;
}
void Bridge::request_stop() noexcept { worker_->stop(); }
bool Bridge::finished() const noexcept { return worker_->done.load(); }
}
