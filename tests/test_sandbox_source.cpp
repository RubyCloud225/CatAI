#include "catai/ExecutionBroker.hpp"
#include "catai/Repository.hpp"
#include <cassert>
int main(){
 using namespace catai;
 const std::string fixture="#pragma once\ninline constexpr int probe_workers = 4;\n";
 int calls=0;
 ExecutionBroker broker([&](const auto& args,auto limits){++calls;assert(args.at(0)=="sandbox");assert(args.at(1)=="exec");assert(args.at(3)=="catai-probe");assert(limits.output_bytes==2048);assert(limits.seconds==20);return DiagnosticResult{true,calls==1?fixture:"unexpected"};});
 auto r=broker.run(Diagnostic::RepositoryProbe);assert(r.ok);
 Repository repo;repo.select_sandbox_probe(r.output);assert(repo.context().find("probe_workers = 4")!=std::string::npos);assert(repo.context_for(1).empty());assert(!repo.name().empty());
 bool rejected=false;try{repo.read("src/a.cpp");}catch(...){rejected=true;}assert(rejected);
 assert(!broker.run(Diagnostic::RepositoryProbe).ok);assert(!broker.run(Diagnostic::Status).ok);assert(calls==2);
 repo.reset();assert(repo.context().empty()&&repo.name().empty());
}
