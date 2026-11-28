#include "catai/RepairSession.hpp"
#include <cassert>
int main(){
 catai::RepairSession r; const std::string a="/sandbox/catai-import-"+std::string(24,'a'),b="/sandbox/catai-import-"+std::string(24,'b'),c="/sandbox/catai-import-"+std::string(24,'c'),t(64,'a');
 r.begin("fix comment","include/catai/Comfort.hpp"); r.applied(a);
 r.observe(b,"compile-failed",t,"hashes","error");assert(!r.ready(a));
 r.observe(a,"unverified",t,"hashes","error");assert(!r.ready(a));
 r.observe(a,"compile-failed",t,"hashes","error");assert(r.ready(a));r.consume(a);assert(r.attempts==1&&!r.ready(a));
 r.applied(b);r.observe(b,"compile-failed",t,"hashes","error");assert(!r.ready(b));
 r.observe(b,"compile-failed",t,"other hashes","error");assert(r.ready(b));r.consume(b);assert(r.repeated_candidate("hashes"));assert(r.repeated_candidate("other hashes"));assert(!r.repeated_candidate("new hashes"));r.applied(c);r.observe(c,"compile-failed",t,"third hashes","error");assert(!r.ready(c)&&r.attempts==2);
 r.benchmark=true;r.invalidate();assert(r.benchmark);r.reset();assert(r.attempts==0&&!r.ready(c)&&!r.benchmark);
 r.begin("fix duration","include/catai/Comfort.hpp");r.applied(a);
 const std::string diag="In file included from check.cpp:1:\nComfort.hpp:6:120: error: invalid aggregate\ncheck.cpp:3:44: error: non-constant condition";
 r.observe(a,"compile-failed",t,"hashes",diag);r.consume(a);r.remember_source("broken braces");assert(r.repeated_candidate("hashes"));assert(!r.repeated_candidate("new hashes"));
 assert(r.feedback().find("Comfort.hpp:6:120: error: invalid aggregate")!=std::string::npos);
 assert(!r.discard_rejected(a));r.mark_rejected("No change");auto size=r.history.back().size();r.mark_rejected("No change");assert(r.history.back().size()==size);assert(!r.discard_rejected(b));assert(r.discard_rejected(a));assert(r.ready(a)&&r.attempts==1);
 r.consume(a);r.remember_source("broken braces");assert(r.feedback().find("Proposal rejected: No change")!=std::string::npos);
 r.mark_rejected("No change");assert(r.discard_rejected(a));assert(!r.ready(a)&&r.attempts==2);
 r.reset();assert(r.history.empty());
 r.begin("fix duration","include/catai/Comfort.hpp");r.applied(a);r.observe(a,"compile-failed",t,"hashes",diag);r.consume(a);r.remember_source("broken braces");r.mark_rejected("No change");r.invalidate();assert(!r.discard_rejected(a));assert(!r.ready(a));
}
