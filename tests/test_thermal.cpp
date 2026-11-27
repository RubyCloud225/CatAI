#include "catai/ThermalMonitor.hpp"
#include <atomic>
#include <condition_variable>
#include <iostream>
#include <mutex>
#include <stdexcept>
#include <vector>
using namespace catai;
using namespace std::chrono_literals;
void require(bool condition){ if(!condition) throw std::runtime_error("Thermal test failed"); }
int main(){
    require(thermal_name(ThermalState::Critical)=="CRITICAL");
    require(thermal_name(ThermalState::Unknown)=="UNAVAILABLE");
    ThermalMonitor failed([]()->ThermalState{throw std::runtime_error("sensor");});
    require(failed.sample()==ThermalState::Unknown);
    std::atomic<ThermalState> state{ThermalState::Nominal};
    std::mutex mutex; std::condition_variable cv; std::vector<ThermalState> events;
    ThermalMonitor monitor([&]{return state.load();});
    require(monitor.sample()==ThermalState::Nominal);
    monitor.start([&](auto s){std::lock_guard lock(mutex);events.push_back(s);cv.notify_all();},5ms);
    auto await=[&](std::size_t n){std::unique_lock lock(mutex);require(cv.wait_for(lock,2s,[&]{return events.size()>=n;}));};
    await(1);
    for(auto s:{ThermalState::Fair,ThermalState::Serious,ThermalState::Critical,ThermalState::Nominal}){state=s;std::size_t n;{std::lock_guard lock(mutex);n=events.size();if(events.back()==s)continue;}await(n+1);}
    monitor.stop();
    require(events==std::vector<ThermalState>{ThermalState::Nominal,ThermalState::Fair,ThermalState::Serious,ThermalState::Critical,ThermalState::Nominal});
    monitor.start([](auto){},1h); monitor.stop();
    std::cout<<"PASS thermal transitions, failure fallback, deduplication and interruptible shutdown\n";
}
