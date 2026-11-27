#pragma once
#include "catai/ThermalMonitor.hpp"
#include "catai/Profile.hpp"
#include <optional>
namespace catai {
struct ThermalPolicy {
    std::chrono::milliseconds fair{5000}, serious{15000}, critical{30000}, stable{10000};
};
// Single-owner deterministic policy; caller synchronizes concurrent access.
class ResourceController {
public:
    using Clock=std::chrono::steady_clock;
    explicit ResourceController(ThermalPolicy policy={}):policy_(policy) {}
    void observe(ThermalState, Clock::time_point);
    bool admitted(Clock::time_point) const;
    bool cancel() const {return state_==ThermalState::Serious || state_==ThermalState::Critical;}
    bool emergency() const {return emergency_;}
    Profile budget(Profile) const;
    bool cooling() const {return blocked_;}
private:
    ThermalPolicy policy_;
    ThermalState state_=ThermalState::Unknown;
    bool blocked_=false, emergency_=false;
    Clock::time_point until_{};
    std::optional<Clock::time_point> nominal_since_;
};
}
