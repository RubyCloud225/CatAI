#include "catai/RepairSession.hpp"
#include <cassert>
int main(){
 catai::RepairSession r; const std::string a="/sandbox/catai-import-"+std::string(24,'a'),b="/sandbox/catai-import-"+std::string(24,'b'),c="/sandbox/catai-import-"+std::string(24,'c'),t(64,'a');
 r.begin("fix comment","include/catai/Comfort.hpp"); r.applied(a);
 r.observe(b,"compile-failed",t,"hashes","error");assert(!r.ready(a));
 r.observe(a,"unverified",t,"hashes","error");assert(!r.ready(a));
 r.observe(a,"compile-failed",t,"hashes","error");assert(r.ready(a));r.consume(a);assert(r.attempts==1&&!r.ready(a));
 r.applied(b);r.observe(b,"compile-failed",t,"hashes","error");assert(!r.ready(b));
 r.observe(b,"compile-failed",t,"other hashes","error");assert(r.ready(b));r.consume(b);r.applied(c);r.observe(c,"compile-failed",t,"third hashes","error");assert(!r.ready(c)&&r.attempts==2);
 r.reset();assert(r.attempts==0&&!r.ready(c));
}
