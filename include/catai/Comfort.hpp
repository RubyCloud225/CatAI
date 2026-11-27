#pragma once
#include "catai/Profile.hpp"
#include <array>
namespace catai {
struct Comfort {std::string_view name; int rate, work, rest;};
inline constexpr std::array<Comfort,3> comfort_modes{{{"cool",8,15,20},{"balanced",10,20,15},{"performance",15,45,5}}};
inline const Comfort* find_comfort(std::string_view name){for(const auto& c:comfort_modes)if(c.name==name)return &c;return nullptr;}
inline void apply_comfort(Profile& p,const Comfort& c){p.interval_seconds=c.work;p.cooling_seconds=c.rest;p.adaptive_pacing=true;}
}
