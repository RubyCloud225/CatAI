#include "catai/LlamaBackend.hpp"
#include "catai/OllamaClient.hpp"
#include "catai/Pacer.hpp"
#include "catai/PatchGrammar.hpp"
#include "catai/ReasoningBudget.hpp"
#include <llama.h>
#include "catai/AdaptiveControl.hpp"
#include "catai/ReasoningProgress.hpp"
#include <iostream>
#include <memory>
#include <limits>
#include <cstdio>
namespace catai {
struct LlamaBackend::State {
    State(){
        llama_log_set([](enum ggml_log_level level,const char* text,void*) {
            if(level==GGML_LOG_LEVEL_ERROR || level==GGML_LOG_LEVEL_WARN) std::fputs(text,stderr);
        },nullptr);
        llama_backend_init();
    }
    ~State(){model.reset();llama_backend_free();llama_log_set(nullptr,nullptr);}
    std::unique_ptr<llama_model,decltype(&llama_model_free)> model{nullptr,llama_model_free};
    int gpu_layers=-1;
};
LlamaBackend::LlamaBackend(std::string path,int rate,NativeModelFormat format):path_(std::move(path)),rate_(rate),format_(format){}
LlamaBackend::~LlamaBackend()=default;
void LlamaBackend::unload(const Profile&){state_.reset();}
InferenceResult LlamaBackend::generate(const Profile& p,const std::string& prompt,Cancel cancel) {
    return generate_impl(p,prompt,std::move(cancel),GenerationMode::Conversational);
}
InferenceResult LlamaBackend::generate_patch(const Profile& p,const std::string& prompt,Cancel cancel) {
    return generate_impl(p,prompt,std::move(cancel),GenerationMode::StructuredPatch);
}
InferenceResult LlamaBackend::generate_impl(const Profile& p,const std::string& prompt,Cancel cancel,GenerationMode mode) {
    const bool structured=mode==GenerationMode::StructuredPatch;
    const bool plain=format_==NativeModelFormat::Qwen25Coder;
    if(structured && plain) throw std::runtime_error("Native Qwen structured patch mode is not enabled");
    using Clock=Pacer::Clock;
    auto check=[&]{if(cancel&&cancel())throw Cancelled();};
    auto ns=[](auto d){return std::chrono::duration_cast<std::chrono::nanoseconds>(d).count();};
    const auto start=Clock::now(); check();
    if(!state_)state_=std::make_unique<State>();
    if(!llama_supports_gpu_offload())throw std::runtime_error("llama.cpp GPU offload unavailable; check Metal build");
    const int layers=p.cpu_only?0:(p.gpu_layers>=0?p.gpu_layers:999);
    if(!state_->model||state_->gpu_layers!=layers){
        state_->model.reset();
        auto mp=llama_model_default_params();mp.n_gpu_layers=layers;
        state_->model.reset(llama_model_load_from_file(path_.c_str(),mp));
        state_->gpu_layers=layers;
    }
    check(); if(!state_->model)throw std::runtime_error("Cannot load GGUF model");
    auto& model=state_->model;
    auto cp=llama_context_default_params(); cp.n_ctx=p.context; cp.n_batch=p.batch; cp.n_ubatch=p.batch; cp.n_threads=p.threads; cp.n_threads_batch=p.threads;
    std::unique_ptr<llama_context,decltype(&llama_free)> ctx(llama_init_from_model(model.get(),cp),llama_free);
    if(!ctx)throw std::runtime_error("Cannot allocate llama context");
    check();
    InferenceResult r; r.load_ns=ns(Clock::now()-start);
    const auto* vocab=llama_model_get_vocab(model.get());
    const bool direct=plain || p.reasoning_tokens==0;
    const std::string input=native_prompt(format_,prompt,direct);
    if(input.size()>1000000)throw std::runtime_error("Prompt too large");
    auto n=llama_tokenize(vocab,input.data(),static_cast<int32_t>(input.size()),nullptr,0,true,true);
    if(n>=0)throw std::runtime_error("Unexpected token count");
    std::vector<llama_token> tokens(static_cast<size_t>(-n));
    n=llama_tokenize(vocab,input.data(),static_cast<int32_t>(input.size()),tokens.data(),static_cast<int32_t>(tokens.size()),true,true);
    if(n<=0||n>=p.context)throw std::runtime_error("Prompt exceeds context");
    AdaptivePolicy policy{p.interval_seconds,p.cooling_seconds,p.adaptive_pacing,p.detect_stagnation};
    CoolingSchedule schedule(policy,Clock::now());
    RepetitionDetector repetition;ReasoningProgress progress;bool stagnant=false;
    auto checkpoint=[&]{
        check();
        const auto thermal=native_thermal_state();
        bool elevated=p.require_nominal_start && thermal==ThermalState::Fair;
        if(schedule.due(Clock::now()) || elevated){
            const auto begin=Clock::now();
            std::cerr<<"\n[resource] Intermediate cooldown ("<<policy.cooling_seconds<<" s)\n";
            if(cooling_) cooling_(true);
            const auto until=begin+std::chrono::seconds(policy.cooling_seconds);
            const auto deadline=begin+std::chrono::minutes(2);
            while(true) {
                check();
                const auto temperature=native_thermal_state();
                if(p.require_nominal_start && temperature==ThermalState::Fair) elevated=true;
                const auto now=Clock::now();
                if(now>=until && (!elevated || temperature==ThermalState::Nominal)) break;
                if(now>=deadline) throw std::runtime_error("Native cooling timed out before nominal recovery");
                std::this_thread::sleep_for(std::chrono::milliseconds(100));
            }
            check();r.cooling_ns+=ns(Clock::now()-begin);schedule.resumed(Clock::now());r.cooling_cycles=schedule.cycles();
            if(cooling_) cooling_(false);
        }
        r.final_rate=adaptive_rate(rate_,native_thermal_state(),schedule.cycles(),policy.adaptive);
    };
    auto wait=[&](Clock::time_point t){return Pacer(r.final_rate).wait(t,cancel);};
    // Bound prompt processing into small chunks, with a short idle interval between chunks.
    for(int i=0;i<n;i+=p.batch){checkpoint();auto t=Clock::now();if(llama_decode(ctx.get(),llama_batch_get_one(tokens.data()+i,std::min(p.batch,n-i)))!=0)throw std::runtime_error("Prompt decode failed");llama_synchronize(ctx.get());if(!wait(t))throw Cancelled();}
    using SamplerPtr=std::unique_ptr<llama_sampler,decltype(&llama_sampler_free)>;
    auto make_sampler=[&](bool constrained){
        SamplerPtr chain(llama_sampler_chain_init(llama_sampler_chain_default_params()),llama_sampler_free);
        if(!chain)throw std::runtime_error("Cannot allocate sampler");
        if(constrained){
            auto* grammar=llama_sampler_init_grammar(vocab,patch_grammar,"root");
            if(!grammar)throw std::runtime_error("Cannot initialise patch grammar");
            llama_sampler_chain_add(chain.get(),grammar);
        }
        llama_sampler_chain_add(chain.get(),llama_sampler_init_top_p(0.95f,1));
        llama_sampler_chain_add(chain.get(),llama_sampler_init_temp(static_cast<float>(p.temperature)));
        llama_sampler_chain_add(chain.get(),llama_sampler_init_dist(LLAMA_DEFAULT_SEED));
        return chain;
    };
    auto sampler=make_sampler(false);
    SamplerPtr answer_sampler(nullptr,llama_sampler_free);
    if(structured)answer_sampler=make_sampler(true);
    auto eval=Clock::now(); std::string output; ThinkSplitter splitter([&](bool thinking,std::string_view text){if(thinking&&!direct&&policy.stagnation)progress.feed(text);if(stream_&&(!thinking||!direct))stream_(thinking,text);});
    if(direct) {
        if(!plain) output="</think>\n";
        splitter.feed("</think>\n");
    }
    const int budget=generation_capacity(p,n);
    r.reason="length";
    int occupied=n;
    // Closing delimiter is injected into the model context, not merely the display.
    const std::string closing="\n</think>\n";
    int32_t close_n=0;
    std::vector<llama_token> closing_tokens;
    if(!plain) {
        close_n=llama_tokenize(vocab,closing.data(),static_cast<int32_t>(closing.size()),nullptr,0,false,true);
        if(close_n>=0)throw std::runtime_error("Cannot tokenize reasoning delimiter");
        closing_tokens.resize(static_cast<size_t>(-close_n));
        close_n=llama_tokenize(vocab,closing.data(),static_cast<int32_t>(closing.size()),closing_tokens.data(),static_cast<int32_t>(closing_tokens.size()),false,true);
        if(close_n<=0)throw std::runtime_error("Cannot tokenize reasoning delimiter");
    }
    auto decode=[&](llama_token token){checkpoint();auto t=Clock::now();if(llama_decode(ctx.get(),llama_batch_get_one(&token,1))!=0)throw std::runtime_error("Token decode failed");llama_synchronize(ctx.get());++occupied;if(!wait(t))throw Cancelled();};
    while(r.tokens<budget){
        checkpoint();
        if(splitter.thinking()&&p.reasoning_tokens>=0&&(stagnant||r.reasoning_count>=effective_reasoning_limit(p,budget))){
            if(occupied+close_n>=p.context){r.reason="context_limit";break;}
            for(auto token:closing_tokens){decode(token);llama_sampler_accept(sampler.get(),token);++r.injected_count;}
            output+=closing;splitter.feed(closing);r.forced_transition=true;r.stagnation_transition=stagnant;
        }
        if(!splitter.thinking()&&p.answer_tokens>=0&&r.answer_count>=p.answer_tokens){r.reason="answer_limit";break;}
        if(occupied>=p.context){r.reason="context_limit";break;}
        auto t=Clock::now();auto* active=structured&&!splitter.thinking()?answer_sampler.get():sampler.get();auto token=llama_sampler_sample(active,ctx.get(),-1);
        if(llama_vocab_is_eog(vocab,token)){r.reason=splitter.thinking()?"reasoning_eos":"stop";break;}
        const bool was_thinking=splitter.thinking();
        const auto old_size=output.size();char piece[256];auto len=llama_token_to_piece(vocab,token,piece,sizeof(piece),0,true);
        if(len<0){std::vector<char> buf(static_cast<size_t>(-len));len=llama_token_to_piece(vocab,token,buf.data(),static_cast<int32_t>(buf.size()),0,true);if(len<0)throw std::runtime_error("Token conversion failed");output.append(buf.data(),len);}else output.append(piece,len);
        splitter.feed(std::string_view(output).substr(old_size));
        if(structured&&was_thinking&&!splitter.thinking()&&!safe_patch_transition(output)){r.reason="unsafe_patch_transition";break;}
        ++r.tokens;if(was_thinking){++r.reasoning_count;if(policy.stagnation&&splitter.thinking()&&repetition.observe(token))stagnant=true;}else ++r.answer_count;
        if(r.tokens<budget&&occupied<p.context){if(llama_decode(ctx.get(),llama_batch_get_one(&token,1))!=0)throw std::runtime_error("Token decode failed");llama_synchronize(ctx.get());++occupied;}
        if(!wait(t))throw Cancelled();
    }
    if(r.reason=="length"&&occupied>=p.context)r.reason="context_limit";
    else if(r.reason=="length"&&p.answer_tokens>=0&&r.answer_count>=p.answer_tokens)r.reason="answer_limit";
    splitter.finish();r.progress_windows=progress.windows();r.progress_alerts=progress.alerts();r.progress_similarity=progress.similarity();check();r.evaluation_ns=ns(Clock::now()-eval);r.total_ns=ns(Clock::now()-start);
    if(plain) r.text=std::move(output);
    else {
        auto end=output.find("</think>");if(end!=std::string::npos){r.thinking=output.substr(0,end);r.text=output.substr(end+8);}else{r.thinking=output;r.text="No final answer produced within the reasoning budget.";}
    }
    return r;
}
}
