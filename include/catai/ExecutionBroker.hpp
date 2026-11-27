#pragma once
#include <string>
#include <vector>
#include <functional>
#include <utility>
namespace catai {
enum class Diagnostic { Status, Resources, Verify };
struct ExecutionLimits { int seconds=20; unsigned output_bytes=262144; };
struct DiagnosticResult { bool ok=false; std::string output; };
using DiagnosticRunner=std::function<DiagnosticResult(const std::vector<std::string>&,ExecutionLimits)>;
DiagnosticResult run_diagnostic(const std::vector<std::string>& args,ExecutionLimits limits);
class ExecutionBroker {
    DiagnosticRunner runner_;
    std::vector<std::string> audit_;
    bool locked_=false;
    void record(std::string event);
public:
    explicit ExecutionBroker(DiagnosticRunner runner=run_diagnostic):runner_(std::move(runner)){}
    DiagnosticResult run(Diagnostic op);
    void lock();
    const std::vector<std::string>& audit() const {return audit_;}
    bool save(std::string& path) const;
};
}
