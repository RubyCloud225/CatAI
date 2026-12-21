#include "catai/CliOptions.hpp"
#include "catai/CliSession.hpp"
#include "catai/Comfort.hpp"
#include "catai/LlamaBackend.hpp"
#include <memory>
#include <utility>
#include "catai/OllamaClient.hpp"
#include "catai/TerminalStyle.hpp"
#include "catai/ThermalMonitor.hpp"
#include "catai/ReasoningBudget.hpp"
#include <iostream>
#include <csignal>
#include <cstdlib>
#include <unistd.h>
namespace {
volatile std::sig_atomic_t interrupted=0; void interrupt(int){interrupted=1;} }
int main(int argc,char** argv){
    auto options = catai::cli::parse_options(
        argc, argv, isatty(STDOUT_FILENO) && !std::getenv("NO_COLOR"));
    if (options.help) {
        std::cout << catai::cli::usage;
        return 0;
    }
    if (!options.error.empty()) {
        std::cerr << options.error << '\n';
        return 2;
    }

    catai::SessionState session;
    const auto* profile = options.profile;
    bool color = options.color;
    auto action = std::move(options.action);
    auto prompt = std::move(options.prompt);
    auto gguf = std::move(options.gguf);
    auto& rate = session.rate;
    rate = options.rate;
    bool rate_set = options.rate_set;
    bool show_thinking = options.show_thinking;
    auto& selected = session.profile;
    selected = *profile;
    session.direct = !gguf.empty();
    session.interactive = action == "--interactive";
    if (options.gpu_override >= 0) {
        selected.gpu_layers = options.gpu_override;
    }
    if(!gguf.empty()) {
#ifndef CATAI_LLAMA
        std::cerr<<"Direct backend not built; configure CATAI_LLAMA=ON\n";return 2;
#else
        if((action!="--prompt"&&action!="--interactive")||selected.name!="advanced-eco"){std::cerr<<"Direct backend requires advanced-eco and --prompt or --interactive (DeepSeek R1 14B GGUF)\n";return 2;}
        selected.batch=16; selected.cooldown_seconds=10;
        catai::apply_comfort(selected,*catai::find_comfort("balanced"));
        catai::apply_reasoning(selected,*catai::find_reasoning("balanced"));
#endif
    }
    profile=&selected;
    auto& comfort_mode = session.comfort_mode;
    comfort_mode = rate_set ? "custom" : "balanced";
    auto& reasoning_mode = session.reasoning_mode;
    reasoning_mode = gguf.empty() ? "backend-managed" : "balanced";
    using catai::Tone;auto paint=[&](std::string_view s,Tone t){return catai::style(s,t,color);};
    std::cout<<paint("CatAI 0.10.8 | P0-010.7D",Tone::Blue)<<"\nProfile: "<<profile->name<<"\nModel: "<<(gguf.empty()?std::string(profile->model):std::string("DeepSeek-R1 14B (local GGUF)"))<<"\nContext: "<<profile->context<<"\nMax tokens: "<<profile->max_tokens<<"\nThreads: "<<profile->threads<<"\nBatch: "<<profile->batch<<"\n";
    if(profile->cpu_only) std::cout<<paint("Backend preference: CPU only (verify with ollama ps)",Tone::Grey)<<'\n';
    if(profile->gpu_layers>=0) std::cout<<paint("Backend preference: "+std::to_string(profile->gpu_layers)+" GPU layers requested (verify with ollama ps)",Tone::Grey)<<'\n';
    if(!gguf.empty()) std::cout<<paint("Backend: llama.cpp | Target: "+std::to_string(rate)+" t/s",Tone::Blue)<<'\n';
    if (!gguf.empty()) catai::cli::print_budgets(session);
    catai::ThermalMonitor monitor(catai::native_thermal_state);
    catai::cli::print_thermal(monitor.sample(), color);
    if (action.empty() || action == "--thermal") return 0;
    std::signal(SIGINT,interrupt);
    try {
        std::unique_ptr<catai::InferenceBackend> backend;
#ifdef CATAI_LLAMA
        if(!gguf.empty()){backend=std::make_unique<catai::LlamaBackend>(gguf,rate);}
#endif
        if(!backend)backend=std::make_unique<catai::OllamaClient>();
        auto& client=*backend;
        if(action=="--models"||action=="--status") {
            auto models=client.models(); std::cout<<paint("Ollama connected",Tone::Green)<<'\n';
            for(auto& m:models) std::cout<<catai::safe_text(m)<<'\n';
            return 0;
        }
        if(action=="--unload") {client.unload(*profile); std::cout<<paint("Unload request completed",Tone::Green)<<'\n'; return 0;}
        return catai::cli::run_session(session, client, monitor, gguf,
                                      std::move(prompt), color, show_thinking, interrupted);
    }catch(const std::exception& e){monitor.stop();std::cerr<<paint("[CatAI: ERROR] "+std::string(e.what()),Tone::Red)<<'\n';return 1;}
}
