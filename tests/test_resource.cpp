#include "catai/ResourceController.hpp"
#include <iostream>
using namespace catai;
using namespace std::chrono_literals;
#define CHECK(x) do {if(!(x)){std::cerr<<"FAIL line "<<__LINE__<<'\n';return 1;}}while(0)
int main(){
    using S=ThermalState; auto t=ResourceController::Clock::time_point{}; ResourceController c;
    c.observe(S::Nominal,t); CHECK(c.admitted(t)); CHECK(c.budget(default_profile()).max_tokens==1024);
    c.observe(S::Fair,t); CHECK(!c.admitted(t+4s)); CHECK(c.admitted(t+5s)); CHECK(c.budget(default_profile()).batch==16); CHECK(!c.cancel());
    c.observe(S::Serious,t+6s); CHECK(c.cancel()); CHECK(!c.admitted(t+100s));
    c.observe(S::Nominal,t+7s); CHECK(!c.cancel()); CHECK(!c.admitted(t+20s));
    c.observe(S::Nominal,t+21s); CHECK(c.admitted(t+21s));
    c.observe(S::Critical,t+22s); CHECK(c.cancel()); CHECK(c.emergency());
    c.observe(S::Unknown,t+23s); CHECK(!c.admitted(t+100s));
    c.observe(S::Nominal,t+50s); CHECK(!c.admitted(t+59s)); c.observe(S::Nominal,t+60s); CHECK(c.admitted(t+60s));
    ResourceController unknown; unknown.observe(S::Unknown,t); CHECK(unknown.admitted(t)); CHECK(unknown.budget(default_profile()).max_tokens==512);
    std::cout<<"PASS deterministic admission, budgets, cancellation and recovery\n";
}
