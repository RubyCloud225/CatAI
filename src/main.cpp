#include "catai/OllamaClient.hpp"
#include "catai/TerminalStyle.hpp"
#include "catai/ThermalMonitor.hpp"
#include <iostream>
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
    const auto* profile=&catai::default_profile();bool color=isatty(STDOUT_FILENO)&&!std::getenv("NO_COLOR");std::string action,prompt;
    for(int i=1;i<argc;++i){std::string_view arg=argv[i];if(arg=="--help"){std::cout<<"Usage: catai [--profile eco|balanced|reasoning|advanced|advanced-eco] [--no-color] [--models|--status|--thermal|--unload|--prompt TEXT]\n";return 0;}if(arg=="--no-color"){color=false;continue;}if(arg=="--profile"&&i+1<argc){profile=catai::find_profile(argv[++i]);if(!profile){std::cerr<<"Unknown profile\n";return 2;}continue;}if(action.empty()&&(arg=="--models"||arg=="--status"||arg=="--unload"||arg=="--thermal"||arg=="--prompt")){action=arg;if(arg=="--prompt"){if(i+1>=argc){std::cerr<<"Missing prompt\n";return 2;}prompt=argv[++i];}continue;}std::cerr<<"Invalid arguments; use --help\n";return 2;}
    using catai::Tone;auto paint=[&](std::string_view s,Tone t){return catai::style(s,t,color);};
    std::cout<<paint("CatAI 0.3.0 | P0-003",Tone::Blue)<<"\nProfile: "<<profile->name<<"\nModel: "<<profile->model<<"\nContext: "<<profile->context<<"\nMax tokens: "<<profile->max_tokens<<"\nThreads: "<<profile->threads<<"\nBatch: "<<profile->batch<<"\n";
    catai::ThermalMonitor monitor(catai::native_thermal_state);
    auto report=[&](catai::ThermalState state){std::cout<<paint("Thermal: "+std::string(catai::thermal_name(state)),thermal_tone(state))<<"\n"<<std::flush;};
    report(monitor.sample());
    if(action.empty()||action=="--thermal")return 0;
    try{catai::OllamaClient client;if(action=="--models"||action=="--status"){auto models=client.models();std::cout<<paint("Ollama connected",Tone::Green)<<'\n';for(auto& m:models)std::cout<<catai::safe_text(m)<<'\n';return 0;}if(action=="--unload"){client.unload(*profile);std::cout<<paint("Unload request completed",Tone::Green)<<'\n';return 0;}if(prompt.empty())throw std::runtime_error("Empty prompt");std::signal(SIGINT,interrupt);std::cout<<paint("Generating... Ctrl+C to cancel",Tone::Yellow)<<std::endl;monitor.start([&](auto state){ std::cout<<paint("[thermal] "+std::string(catai::thermal_name(state)),thermal_tone(state))<<"\n"<<std::flush; });auto result=client.generate(*profile,prompt,[]{return interrupted!=0;});monitor.stop();std::cout<<paint("Cat AI >",Tone::Purple)<<'\n'<<catai::safe_text(result.text)<<'\n';if(result.reason=="length")std::cout<<paint("Token limit reached; answer may be incomplete",Tone::Yellow)<<'\n';std::cout<<paint("Tokens: "+std::to_string(result.tokens)+" | tok/s: "+std::to_string(result.tokens_per_second())+" | total ms: "+std::to_string(result.total_ns/1000000)+" | load ms: "+std::to_string(result.load_ns/1000000),Tone::Grey)<<'\n';return 0;}catch(const catai::Cancelled&){monitor.stop();std::cerr<<"Cancelled locally; backend termination not independently confirmed.\n";return 130;}catch(const std::exception& e){monitor.stop();std::cerr<<catai::safe_text(e.what())<<'\n';return 1;}
}
