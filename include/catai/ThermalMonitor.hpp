#pragma once
#include <chrono>
#include <functional>
#include <thread>
#include <condition_variable>
#include <mutex>
#include <string_view>
namespace catai {
enum class ThermalState { Unknown, Nominal, Fair, Serious, Critical };
std::string_view thermal_name(ThermalState state) noexcept;
ThermalState native_thermal_state() noexcept;
class ThermalMonitor {
public:
    using Provider = std::function<ThermalState()>;
    using Observer = std::function<void(ThermalState)>;
    explicit ThermalMonitor(Provider provider);
    ThermalState sample() const noexcept;
    // Reports the initial state and subsequent changes on a dedicated thread.
    // Observer must be thread-safe and must not destroy/stop this monitor.
    void start(Observer observer, std::chrono::milliseconds interval = std::chrono::milliseconds{500});
    void stop();
    ~ThermalMonitor();
    ThermalMonitor(const ThermalMonitor&) = delete;
    ThermalMonitor& operator=(const ThermalMonitor&) = delete;
private:
    Provider provider_;
    std::mutex mutex_;
    std::condition_variable wake_;
    bool stopping_ = false;
    std::thread worker_;
};
}
