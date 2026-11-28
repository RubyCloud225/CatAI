#include "catai/AdaptiveReasoning.hpp"
#include "catai/ReasoningBudget.hpp"
#include <cassert>
int main(){using namespace catai;
 auto p=profiles[4]; apply_reasoning(p,*find_reasoning("balanced"));
 auto simple=classify_task("What is FIFO?"); auto s=allocate_reasoning(p,simple,true);
 assert(s.reasoning_tokens==256 && s.answer_tokens==1024 && s.max_tokens==1280 && s.context==p.context);
 assert(allocate_reasoning(p,simple,false).max_tokens==5120);
 auto source=allocate_reasoning(p,classify_task("Explain this",true),true); assert(source.max_tokens==2560);
 for(auto a:{classify_task("Write a C++ class"),classify_task("Write a thread-safe FIFO queue"),classify_task("uncertain"),classify_task("change",false,true),classify_task("fix",false,true,true)}) assert(allocate_reasoning(p,a,true).max_tokens==p.max_tokens);
 p.max_tokens=100; assert(allocate_reasoning(p,simple,true).max_tokens==100);
 p.reasoning_tokens=0; assert(allocate_reasoning(p,simple,true).reasoning_tokens==0);
}
