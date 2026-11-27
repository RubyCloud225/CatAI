#pragma once
#include "catai/InferenceBackend.hpp"
#include <chrono>
#include <thread>
#include <algorithm>
#include <stdexcept>
namespace catai {
class Pacer {
public:
    using Clock=std::chrono::steady_clock;
    explicit Pacer(int rate):period_(period(rate)) {}
    static Clock::duration period(int rate) {
        if(rate<1||rate>60) throw std::invalid_argument("Rate must be 1..60");
        return std::chrono::duration_cast<Clock::duration>(std::chrono::duration<double>(1.0/rate));
    }
    bool wait(Clock::time_point start,const Cancel& cancel) const {
        const auto end=start+period_;
        while(Clock::now()<end) {
            if(cancel&&cancel()) return false;
            std::this_thread::sleep_until(std::min(end,Clock::now()+std::chrono::milliseconds(10)));
        }
        return !cancel||!cancel();
    }
private: Clock::duration period_;
};
}
