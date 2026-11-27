#include "catai/ThermalMonitor.hpp"
#include <stdexcept>
#include <utility>
namespace catai {
std::string_view thermal_name(ThermalState s) noexcept {
    switch(s) {
        case ThermalState::Nominal: return "NOMINAL";
        case ThermalState::Fair: return "FAIR";
        case ThermalState::Serious: return "SERIOUS";
        case ThermalState::Critical: return "CRITICAL";
        default: return "UNAVAILABLE";
    }
}
ThermalMonitor::ThermalMonitor(Provider provider):provider_(std::move(provider)) {}
ThermalState ThermalMonitor::sample() const noexcept {
    try { return provider_ ? provider_() : ThermalState::Unknown; }
    catch (...) { return ThermalState::Unknown; }
}
void ThermalMonitor::start(Observer observer, std::chrono::milliseconds interval) {
    if (!observer || interval.count() <= 0) throw std::invalid_argument("Invalid thermal monitor configuration");
    if (worker_.joinable()) throw std::logic_error("Thermal monitor already running");
    { std::lock_guard lock(mutex_); stopping_=false; }
    worker_ = std::thread([this, observer=std::move(observer), interval]{
        bool first=true;
        auto previous=ThermalState::Unknown;
        while (true) {
            { std::lock_guard lock(mutex_); if (stopping_) break; }
            auto current=sample();
            if (first || current!=previous) {
                try { observer(current); } catch (...) { /* Diagnostics must not terminate inference. */ }
                first=false; previous=current;
            }
            std::unique_lock lock(mutex_);
            if (wake_.wait_for(lock, interval, [this]{return stopping_;})) break;
        }
    });
}
void ThermalMonitor::stop() {
    if (worker_.joinable()) { { std::lock_guard lock(mutex_); stopping_=true; } wake_.notify_all(); worker_.join(); }
}
ThermalMonitor::~ThermalMonitor(){ stop(); }
}
