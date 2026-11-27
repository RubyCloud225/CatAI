#include "catai/ExecutionBroker.hpp"
#include "catai/Security.hpp"
#include <cassert>
int main(){using namespace catai;int calls=0;ExecutionBroker b([&](auto& a,auto l){++calls;assert(l.seconds==20&&l.output_bytes==262144);assert(a[0]=="sandbox");assert(a[1]=="get"||a[1]=="exec");return DiagnosticResult{calls<3,"fixture"};});assert(b.run(Diagnostic::Status).ok);assert(b.run(Diagnostic::Resources).ok);assert(!b.run(Diagnostic::Verify).ok);assert(!b.run(Diagnostic::Status).ok);assert(calls==3);assert(b.audit().size()==7);assert(!SecurityBoundary{}.allows(Capability::Execute));ExecutionBroker c([&](auto&,auto){++calls;return DiagnosticResult{true,""};});c.lock();assert(!c.run(Diagnostic::Status).ok);assert(calls==3);}
