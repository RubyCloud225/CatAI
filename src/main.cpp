#include "catai/Security.hpp"
#include "catai/ExecutionBroker.hpp"
#include "catai/Comfort.hpp"
#include <sys/resource.h>
#include "catai/LlamaBackend.hpp"
#include <memory>
#include "catai/OllamaClient.hpp"
#include "catai/TerminalStyle.hpp"
#include "catai/ThermalMonitor.hpp"
#include "catai/ResourceController.hpp"
#include "catai/ReasoningBudget.hpp"
#include <atomic>
#include <charconv>
#include <algorithm>
#include <thread>
#include <iostream>
#include <fstream>
#include <filesystem>
#include <csignal>
#include <cstdlib>
#include <unistd.h>
namespace {
catai::Tone thermal_tone(catai::ThermalState s) {
    using S=catai::ThermalState; using T=catai::Tone;
    switch(s){case S::Nominal:return T::Green;case S::Fair:return T::Yellow;case S::Serious:return T::Orange;case S::Critical:return T::Red;default:return T::Grey;}
}
volatile std::sig_atomic_t interrupted=0; void interrupt(int){interrupted=1;} }
int main(int argc,char** argv){
    const auto* profile=&catai::default_profile();bool color=isatty(STDOUT_FILENO)&&!std::getenv("NO_COLOR");std::string action,prompt; int gpu_override=-1, rate=10; std::string gguf; bool rate_set=false; bool show_thinking=true;
    for(int i=1;i<argc;++i){std::string_view arg=argv[i];if(arg=="--help"){std::cout<<"Usage: catai [--profile eco|balanced|reasoning|advanced|advanced-eco|advanced-cool|advanced-hybrid] [--gpu-layers 1..48 (hybrid only)] [--gguf PATH --rate 1..60] [--no-color] [--show-thinking|--hide-thinking] [--models|--status|--thermal|--unload|--interactive|--prompt TEXT]\n";return 0;}if(arg=="--gguf"&&i+1<argc){gguf=argv[++i];continue;}if(arg=="--rate"&&i+1<argc){rate_set=true;std::string_view v=argv[++i];auto [end,ec]=std::from_chars(v.data(),v.data()+v.size(),rate);if(ec!=std::errc{}||end!=v.data()+v.size()||rate<1||rate>60){std::cerr<<"Invalid rate\n";return 2;}continue;}if(arg=="--gpu-layers" && i+1<argc){std::string_view v=argv[++i];auto [end,ec]=std::from_chars(v.data(),v.data()+v.size(),gpu_override);if(ec!=std::errc{}||end!=v.data()+v.size()||gpu_override<1||gpu_override>48){std::cerr<<"Invalid GPU layer count (1..48)\n";return 2;}continue;}if(arg=="--show-thinking"){show_thinking=true;continue;}if(arg=="--hide-thinking"){show_thinking=false;continue;}if(arg=="--no-color"){color=false;continue;}if(arg=="--profile"&&i+1<argc){profile=catai::find_profile(argv[++i]);if(!profile){std::cerr<<"Unknown profile\n";return 2;}continue;}if(action.empty()&&(arg=="--models"||arg=="--status"||arg=="--unload"||arg=="--thermal"||arg=="--interactive"||arg=="--prompt")){action=arg;if(arg=="--prompt"){if(i+1>=argc){std::cerr<<"Missing prompt\n";return 2;}prompt=argv[++i];}continue;}std::cerr<<"Invalid arguments; use --help\n";return 2;}
    if(rate_set&&gguf.empty()){std::cerr<<"--rate requires --gguf\n";return 2;}
    auto selected=*profile;
    if(gpu_override>=0){if(selected.name!="advanced-hybrid"){std::cerr<<"--gpu-layers requires advanced-hybrid\n";return 2;}selected.gpu_layers=gpu_override;}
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
    std::string comfort_mode=rate_set?"custom":"balanced";
    std::string reasoning_mode=gguf.empty()?"backend-managed":"balanced";
    using catai::Tone;auto paint=[&](std::string_view s,Tone t){return catai::style(s,t,color);};
    std::cout<<paint("CatAI 0.6.0 | P0-006C",Tone::Blue)<<"\nProfile: "<<profile->name<<"\nModel: "<<(gguf.empty()?std::string(profile->model):std::string("DeepSeek-R1 14B (local GGUF)"))<<"\nContext: "<<profile->context<<"\nMax tokens: "<<profile->max_tokens<<"\nThreads: "<<profile->threads<<"\nBatch: "<<profile->batch<<"\n";
    if(profile->cpu_only) std::cout<<paint("Backend preference: CPU only (verify with ollama ps)",Tone::Grey)<<'\n';
    if(profile->gpu_layers>=0) std::cout<<paint("Backend preference: "+std::to_string(profile->gpu_layers)+" GPU layers requested (verify with ollama ps)",Tone::Grey)<<'\n';
    if(!gguf.empty()) std::cout<<paint("Backend: llama.cpp | Target: "+std::to_string(rate)+" t/s",Tone::Blue)<<'\n';
    auto budgets=[&]{std::cout<<"Reasoning mode: "<<reasoning_mode<<" | context: "<<selected.context<<" | total budget: "<<selected.max_tokens<<" | reasoning: "<<selected.reasoning_tokens<<" | answer: "<<selected.answer_tokens<<'\n';};
    if(!gguf.empty())budgets();
    catai::ThermalMonitor monitor(catai::native_thermal_state);
    auto report=[&](catai::ThermalState state){std::cout<<paint("Thermal: "+std::string(catai::thermal_name(state)),thermal_tone(state))<<"\n"<<std::flush;};
    report(monitor.sample());
    if(action.empty()||action=="--thermal")return 0;
    using S=catai::ThermalState;
    using Clock=catai::ResourceController::Clock;
    catai::ResourceController controller;
    std::atomic<bool> thermal_cancel{false}, emergency{false}, fair_seen{false};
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
        const bool interactive=action=="--interactive";
        auto next_allowed=Clock::time_point{};
        long long requests=0,completed=0,limited=0,cancelled=0,failed=0,tokens_total=0,reasoning_total=0,answer_total=0,injected_total=0,elapsed_ns=0;
        long long cooling_total=0,cycles_total=0,stagnation_total=0;
        std::vector<std::string> thermal_history;
        auto process_usage=[](std::ostream& out){struct rusage u{};if(getrusage(RUSAGE_SELF,&u)!=0){out<<"Process usage unavailable\n";return;}out<<"Process CPU seconds (lifetime): user "<<u.ru_utime.tv_sec+u.ru_utime.tv_usec/1e6<<" | system "<<u.ru_stime.tv_sec+u.ru_stime.tv_usec/1e6<<"\n";
#ifdef __APPLE__
        out<<"Peak process RSS bytes: "<<u.ru_maxrss<<'\n';
#else
        out<<"Peak process RSS KiB: "<<u.ru_maxrss<<'\n';
#endif
        out<<"CPU/GPU watts, energy and physical temperature: not measured.\n";};
        auto session_report=[&](std::ostream& out=std::cout){out<<"Session | requests: "<<requests<<" | complete: "<<completed<<" | limited: "<<limited<<" | cancelled: "<<cancelled<<" | failed: "<<failed<<"\nGenerated tokens: "<<tokens_total<<" | reasoning: "<<reasoning_total<<" | answer: "<<answer_total<<" | injected: "<<injected_total<<" | inference ms: "<<elapsed_ns/1000000<<'\n';if(gguf.empty())out<<"Reasoning/answer split unavailable for Ollama.\n";out<<"Intermediate cooling cycles: "<<cycles_total<<" | cooling ms: "<<cooling_total/1000000<<" | stagnation transitions: "<<stagnation_total<<"\nToken totals exclude cancelled/failed requests.\n";if(!gguf.empty())out<<"Current comfort: "<<comfort_mode<<" | rate: "<<rate<<" | work: "<<selected.interval_seconds<<" | rest: "<<selected.cooling_seconds<<"\n";process_usage(out);};
        auto run_request=[&]() -> int {
        ++requests; interrupted=0; thermal_cancel=false; emergency=false; fair_seen=false;
        try {
        while(Clock::now()<next_allowed){if(interrupted){++cancelled;return 130;}std::this_thread::sleep_for(std::chrono::milliseconds(100));}
        if(prompt.empty()) throw std::runtime_error("Empty prompt");
        // Admission and recovery are owned by the main thread; active cancellation is latched.
        auto state=monitor.sample(); controller.observe(state,Clock::now());
        if(!controller.admitted(Clock::now())) {
            std::cout<<paint("[resource] Cooling before inference",Tone::Yellow)<<std::endl;
            if(state==S::Critical) { try{client.unload(*profile);}catch(const std::exception& e){std::cerr<<"Unload failed: "<<catai::safe_text(e.what())<<'\n';} }
            auto deadline=Clock::now()+std::chrono::minutes(2);
            while(!controller.admitted(Clock::now())) {
                if(interrupted){++cancelled;return 130;}
                if(Clock::now()>=deadline) {std::cerr<<"Thermal admission timeout; inference refused.\n";++failed;return 75;}
                std::this_thread::sleep_for(std::chrono::milliseconds(500));
                state=monitor.sample(); controller.observe(state,Clock::now());
            }
        }
        auto effective=controller.budget(*profile);
        std::cout<<paint("[resource] Effective tokens: "+std::to_string(effective.max_tokens)+" | batch: "+std::to_string(effective.batch),Tone::Grey)<<std::endl;
        if(state==S::Unknown) std::cout<<paint("[resource] Thermal telemetry unavailable; restricted budget",Tone::Yellow)<<std::endl;
        std::cout<<paint("Generating... Ctrl+C to cancel",Tone::Yellow)<<std::endl;
        // Sample on the HTTP progress path as well as the diagnostic worker to close the startup race.
        auto check=[&](S s){if(s==S::Fair)fair_seen.store(true);if(s==S::Critical)emergency.store(true);if(s==S::Serious||s==S::Critical)thermal_cancel.store(true);};
        // The monitor worker only latches flags; main thread owns terminal output.
        monitor.start([check](S s){check(s);});
        struct MonitorGuard {catai::ThermalMonitor& monitor; ~MonitorGuard(){monitor.stop();}} monitor_guard{monitor};
        std::cout<<paint("[thermal] "+std::string(catai::thermal_name(monitor.sample())),thermal_tone(monitor.sample()))<<std::endl;
        catai::StreamRenderer renderer(std::cout,color,show_thinking);
        client.set_stream([&](bool thinking,std::string_view text){renderer.feed(thinking,text);});
        struct StreamGuard {catai::InferenceBackend& client; ~StreamGuard(){client.set_stream({});}} stream_guard{client};
        auto last_state=monitor.sample();
        thermal_history.push_back("Request "+std::to_string(requests)+" initial: "+std::string(catai::thermal_name(last_state)));
        auto result=client.generate(effective,prompt,[&]{auto current=monitor.sample();check(current);if(current!=last_state){std::cerr<<'\n'<<paint("[thermal] "+std::string(catai::thermal_name(current)),thermal_tone(current))<<'\n';thermal_history.push_back("Request "+std::to_string(requests)+": "+std::string(catai::thermal_name(current)));last_state=current;}return interrupted!=0||thermal_cancel.load();});
        monitor.stop();
        if(thermal_cancel.load())throw catai::Cancelled();
        if(!client.supports_streaming()) {
            if(!result.thinking.empty())renderer.feed(true,result.thinking);
            renderer.feed(false,result.text);
        } else if(result.text=="No final answer produced within the reasoning budget.")renderer.feed(false,result.text);
        renderer.finish();
        tokens_total+=result.tokens;reasoning_total+=result.reasoning_count;answer_total+=result.answer_count;injected_total+=result.injected_count;elapsed_ns+=result.total_ns;cooling_total+=result.cooling_ns;cycles_total+=result.cooling_cycles;stagnation_total+=result.stagnation_transition;
        if(result.reason=="stop")++completed;else ++limited;
        std::cout<<paint("Stop: "+catai::safe_text(result.reason)+(result.reason=="stop"?"":" (answer may be incomplete)"),result.reason=="stop"?Tone::Green:Tone::Yellow)<<'\n';
        if(!gguf.empty())std::cout<<"Reasoning tokens: "<<result.reasoning_count<<" | answer tokens: "<<result.answer_count<<" | injected delimiter tokens: "<<result.injected_count<<" | forced transition: "<<(result.forced_transition?"yes":"no")<<'\n';
        std::cout<<paint("Tokens: "+std::to_string(result.tokens)+" | tok/s: "+std::to_string(result.tokens_per_second())+" | total ms: "+std::to_string(result.total_ns/1000000)+" | load ms: "+std::to_string(result.load_ns/1000000),Tone::Grey)<<'\n';
        if(!gguf.empty())std::cout<<"Intermediate cooling cycles: "<<result.cooling_cycles<<" | cooling ms: "<<result.cooling_ns/1000000<<" | final target rate: "<<result.final_rate<<" | stagnation transition: "<<(result.stagnation_transition?"yes":"no")<<'\n';
        const int cooldown=std::max(profile->cooldown_seconds,fair_seen.load()?5:0);
        next_allowed=Clock::now()+std::chrono::seconds(cooldown);
        if(cooldown>0) {std::cout<<paint("[resource] Preventative cooldown ("+std::to_string(cooldown)+" s)",Tone::Yellow)<<std::endl; for(int i=0;i<cooldown*2&&!interrupted;++i)std::this_thread::sleep_for(std::chrono::milliseconds(500));}
        return 0;
    } catch(const catai::Cancelled&) {
        ++cancelled; monitor.stop();
        next_allowed=Clock::now()+std::chrono::seconds(std::max(profile->cooldown_seconds,fair_seen.load()?5:0));
        if(thermal_cancel.load()) {
            std::cerr<<paint("[resource] Thermal cancellation; no automatic retry",Tone::Red)<<'\n';
            // Unload is best effort, not a guarantee of backend termination.
            try {client.unload(*profile);std::cerr<<"Unload requested / direct context released\n";}catch(const std::exception& e){std::cerr<<"Unload failed: "<<catai::safe_text(e.what())<<'\n';}
            controller.observe(emergency.load()?S::Critical:S::Serious,Clock::now());
            std::cerr<<"Cooling before exit; Ctrl+C skips waiting, not cancellation.\n";
            auto deadline=Clock::now()+std::chrono::minutes(2);
            while(!interrupted && Clock::now()<deadline && !controller.admitted(Clock::now())) {std::this_thread::sleep_for(std::chrono::milliseconds(500));controller.observe(monitor.sample(),Clock::now());}
            return 75;
        }
        std::cerr<<"Cancelled locally; backend termination not independently confirmed.\n";return 130;
    } catch(const std::exception& e){++failed;monitor.stop();std::cerr<<catai::safe_text(e.what())<<'\n';return 1;}
        };
        if(!interactive)return run_request();
        std::cout<<"Text-only model session; independent prompts; no model file or shell tools. Operator sandbox diagnostics available. /help for commands.\n";
        catai::ExecutionBroker broker;
        std::string input;
        while(true){
            interrupted=0;
            std::cout<<paint("You > ",Tone::Cyan)<<std::flush;
            if(!std::getline(std::cin,input))break;
            if(input.empty())continue;
            if(input=="/exit")break;
            if(input=="/help"){std::cout<<"/help /status /thermal /comfort cool|balanced|performance /power /reasoning direct|balanced|deep|research /budget N /context N /report [save] /thermal history /interval N /cooldown N /adaptive on|off /stagnation on|off /rate N /thinking on|off /color on|off /clear /models /unload /security /sandbox [status|verify|resources|lock] /permissions /audit [save] /exit\n";continue;}
            if(input=="/security"||input=="/sandbox"){std::cout<<catai::SecurityBoundary{}.status()<<'\n';continue;}
            if(input=="/permissions"){std::cout<<"Model capabilities: all denied. Operator-only fixed sandbox diagnostics available.\n";continue;}
            if(input=="/sandbox lock"){broker.lock();std::cout<<"Diagnostics locked; model tools remain denied.\n";continue;}
            if(input=="/audit"){for(auto& e:broker.audit())std::cout<<e<<'\n';continue;}
            if(input=="/audit save"){std::string path;if(broker.save(path))std::cout<<"Saved: "<<path<<'\n';else std::cout<<"Audit save failed\n";continue;}
            if(input=="/sandbox status"||input=="/sandbox resources"||input=="/sandbox verify"){
                auto state=monitor.sample();if(state==catai::ThermalState::Serious||state==catai::ThermalState::Critical){std::cout<<"Thermal pressure: diagnostic deferred\n";continue;}
                auto op=input.ends_with("status")?catai::Diagnostic::Status:input.ends_with("resources")?catai::Diagnostic::Resources:catai::Diagnostic::Verify;
                auto r=broker.run(op);next_allowed=std::max(next_allowed,Clock::now()+std::chrono::seconds(10));std::cout<<catai::safe_text(r.output)<<"\n"<<(r.ok?"Diagnostic completed":"Diagnostic failed; locked")<<" | model tools denied\n";continue;}
            if(input=="/power"){process_usage(std::cout);report(monitor.sample());continue;}
            if(input=="/comfort"||input.starts_with("/comfort ")){
                if(gguf.empty()){std::cout<<"Comfort profiles require direct GGUF backend.\n";continue;}
                if(input!="/comfort") {auto c=catai::find_comfort(std::string_view(input).substr(9));if(!c||!client.set_rate(c->rate)){std::cout<<"Choose cool, balanced or performance.\n";continue;}catai::apply_comfort(selected,*c);rate=c->rate;comfort_mode=c->name;}
                std::cout<<"Comfort: "<<comfort_mode<<" | rate: "<<rate<<" | work: "<<selected.interval_seconds<<" s | rest: "<<selected.cooling_seconds<<" s\n";continue;
            }
            if(input=="/report"){session_report();continue;}
            if(input=="/report save"){
                try{std::filesystem::create_directories("reports");auto path="reports/session_"+std::to_string(std::chrono::system_clock::now().time_since_epoch().count())+".txt";std::ofstream out(path);session_report(out);for(const auto& line:thermal_history)out<<line<<'\n';out.close();if(!out)throw std::runtime_error("Report write failed");std::cout<<"Saved: "<<path<<'\n';}catch(const std::exception& e){std::cerr<<catai::safe_text(e.what())<<'\n';}continue;
            }
            if(input=="/thermal history"){for(const auto& line:thermal_history)std::cout<<line<<'\n';continue;}
            if(input.starts_with("/interval ")||input.starts_with("/cooldown ")){
                bool interval=input.starts_with("/interval ");auto v=std::string_view(input).substr(10);int n=0;auto [end,ec]=std::from_chars(v.data(),v.data()+v.size(),n);
                if(gguf.empty()||ec!=std::errc{}||end!=v.data()+v.size()||n<(interval?10:1)||n>(interval?120:60)){std::cout<<"Direct backend only: interval 10..120; cooldown 1..60 seconds.\n";continue;}
                comfort_mode="custom";if(interval)selected.interval_seconds=n;else selected.cooling_seconds=n;std::cout<<"Cooling: "<<selected.interval_seconds<<" s work / "<<selected.cooling_seconds<<" s rest\n";continue;
            }
            if(input=="/adaptive on"||input=="/adaptive off"||input=="/stagnation on"||input=="/stagnation off"){
                if(gguf.empty()){std::cout<<"Direct backend only.\n";continue;}if(input.starts_with("/adaptive")){selected.adaptive_pacing=input.ends_with("on");comfort_mode="custom";}else selected.detect_stagnation=input.ends_with("on");continue;
            }
            if(input=="/status"||input=="/thermal"){if(!gguf.empty()){budgets();std::cout<<"Comfort: "<<comfort_mode<<" | Cooling: "<<selected.interval_seconds<<" s work / "<<selected.cooling_seconds<<" s rest | adaptive: "<<selected.adaptive_pacing<<" | stagnation: "<<selected.detect_stagnation<<'\n';}report(monitor.sample());std::cout<<"Profile: "<<profile->name<<" | rate: "<<(gguf.empty()?"backend managed":std::to_string(rate))<<"\n";continue;}
            if(input=="/thinking on"||input=="/thinking off"){show_thinking=input=="/thinking on";continue;}
            if(input=="/color on"||input=="/color off"){color=input=="/color on"&&isatty(STDOUT_FILENO)&&!std::getenv("NO_COLOR");continue;}
            if(input=="/clear"){std::cout<<"No retained conversation context.\n";continue;}
            if(input=="/models"||input=="/unload"){try{if(input=="/models"){for(auto& m:client.models())std::cout<<catai::safe_text(m)<<'\n';}else{client.unload(*profile);std::cout<<"Unload completed\n";}}catch(const std::exception& e){std::cerr<<catai::safe_text(e.what())<<'\n';}continue;}
            if(input=="/budget"||input=="/context"||input=="/reasoning"){if(gguf.empty())std::cout<<"Reasoning controls require direct GGUF backend.\n";else budgets();continue;}
            if(input.starts_with("/reasoning ")){auto m=catai::find_reasoning(std::string_view(input).substr(11));if(!m||gguf.empty()){std::cout<<"Choose direct, balanced, deep or research (direct GGUF only).\n";continue;}catai::apply_reasoning(selected,*m);reasoning_mode=m->name;budgets();continue;}
            if(input.starts_with("/budget ")||input.starts_with("/context ")){bool ctx=input.starts_with("/context ");auto v=std::string_view(input).substr(ctx?9:8);int n=0;auto [end,ec]=std::from_chars(v.data(),v.data()+v.size(),n);if(gguf.empty()||ec!=std::errc{}||end!=v.data()+v.size()||!(ctx?catai::valid_context(n):catai::valid_budget(n))){std::cout<<"Invalid limit or unsupported backend (context 2048..32768; budget 1..12288).\n";continue;}if(ctx)selected.context=n;else{selected.max_tokens=n;selected.reasoning_tokens=std::min(selected.reasoning_tokens,std::max(0,n-1));selected.answer_tokens=n-selected.reasoning_tokens;}budgets();continue;}
            if(input.starts_with("/rate ")){auto v=std::string_view(input).substr(6);int n=0;auto [end,ec]=std::from_chars(v.data(),v.data()+v.size(),n);if(ec==std::errc{}&&end==v.data()+v.size()&&n>=1&&n<=60&&client.set_rate(n)){rate=n;comfort_mode="custom";std::cout<<"Target: "<<rate<<" t/s\n";}else std::cout<<"Rate requires direct backend and 1..60\n";continue;}
            if(input.starts_with('/')){std::cout<<"Unknown command; /help\n";continue;}
            prompt=input; (void)run_request();
        }
        if(!gguf.empty())client.unload(*profile);return 0;
    }catch(const std::exception& e){monitor.stop();std::cerr<<catai::safe_text(e.what())<<'\n';return 1;}
}
