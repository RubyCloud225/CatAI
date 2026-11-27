#include "catai/ResourceController.hpp"
#include <algorithm>
namespace catai {
void ResourceController::observe(ThermalState state, Clock::time_point now) {
    using S=ThermalState;
    if(state==S::Nominal) { if(!nominal_since_) nominal_since_=now; }
    else nominal_since_.reset();
    if(state==S::Serious || state==S::Critical) {
        blocked_=true; emergency_|=state==S::Critical;
        until_=std::max(until_,now+(state==S::Critical?policy_.critical:policy_.serious));
    } else if(state==S::Fair && state_!=S::Fair) {
        until_=std::max(until_,now+policy_.fair);
    }
    state_=state;
    if(blocked_ && state==S::Nominal && now>=until_ && now-*nominal_since_>=policy_.stable) blocked_=false;
}
bool ResourceController::admitted(Clock::time_point now) const { return !blocked_ && !cancel() && now>=until_; }
Profile ResourceController::budget(Profile p) const {
    if(state_!=ThermalState::Nominal) {
        p.context=std::min(p.context,2048); p.max_tokens=std::min(p.max_tokens,512);
        p.batch=std::min(p.batch,16); p.threads=std::min(p.threads,2);
    }
    return p;
}
}
