#include "catai/Comfort.hpp"
#include "catai/ReasoningBudget.hpp"
int main(){using namespace catai;auto p=profiles.back();apply_reasoning(p,*find_reasoning("deep"));for(auto c:comfort_modes){apply_comfort(p,c);if(p.interval_seconds!=c.work||p.cooling_seconds!=c.rest||!p.adaptive_pacing||p.reasoning_tokens!=2048||p.context!=16384)return 1;}auto b=find_comfort("balanced");return !b||b->rate!=10||b->work!=20||b->rest!=15||find_comfort("invalid")!=nullptr;}
