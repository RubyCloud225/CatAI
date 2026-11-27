#pragma once
#include "catai/Pacer.hpp"
#include "catai/ThermalMonitor.hpp"
#include <deque>
#include <string>
#include <unordered_set>
namespace catai {
struct AdaptivePolicy {
    int interval_seconds=45, cooling_seconds=5;
    bool adaptive=true, stagnation=true;
};
inline int adaptive_rate(int target,ThermalState state,int cycles,bool enabled){
    if(!enabled)return target;
    if(state!=ThermalState::Nominal)return std::min(target,8);
    return cycles>=2?std::min(target,12):target;
}
// Exact repeated token windows, not a measure of semantic quality.
class RepetitionDetector {
    std::deque<int> recent_;
    int count_=0;
public:
    bool observe(int token){
        ++count_;recent_.push_back(token);if(recent_.size()>192)recent_.pop_front();
        if(count_<256||count_%16!=0||recent_.size()<192)return false;
        for(int period=16;period<=64;++period){
            bool same=true;for(int i=0;i<2*period;++i)if(recent_[191-i]!=recent_[191-i-period]){same=false;break;}
            if(same)return true;
        }
        // Detect several repeated 8-token phrases even if separated by other text.
        std::unordered_set<std::string> seen;int duplicates=0;
        for(size_t i=0;i+8<=recent_.size();i+=4){std::string key;for(size_t j=i;j<i+8;++j){key+=std::to_string(recent_[j]);key+=',';}if(!seen.insert(key).second)++duplicates;}
        return duplicates>=18;
    }
};
class CoolingSchedule {
public:
    using Clock=Pacer::Clock;
    explicit CoolingSchedule(AdaptivePolicy policy,Clock::time_point now):policy_(policy),start_(now){}
    bool due(Clock::time_point now) const{return now-start_>=std::chrono::seconds(policy_.interval_seconds);}
    void resumed(Clock::time_point now){start_=now;++cycles_;}
    int cycles() const{return cycles_;}
private: AdaptivePolicy policy_;Clock::time_point start_;int cycles_=0;
};
}
