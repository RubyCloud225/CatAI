#include "catai/ContextSelection.hpp"
#include <cassert>
int main(){
 using catai::select_context;
 std::string a="Repository excerpt: Comfort.hpp\napply_comfort profile interval_seconds\n";
 std::string b="Repository excerpt: Queue.hpp\nmutex dequeue shutdown\n";
 auto r=select_context({a,b},"Explain APPLY_COMFORT",a.size());assert(r.text==a&&r.selected==1&&r.matched);
 r=select_context({a,b},"unknown",b.size());assert(r.text==b&&!r.matched);
 r=select_context({a,a,b},"Comfort",4096);assert(r.duplicates==1&&r.selected==2&&r.text==a+b);
 r=select_context({a,b},"Comfort",b.size());assert(r.text==b);
 r=select_context({a,b},"Comfort",0);assert(r.text.empty());
 r=select_context({},"Comfort",4096);assert(r.selected==0);
 r=select_context({std::string(5000,'x')},"x",9000);assert(r.text.empty());
}
