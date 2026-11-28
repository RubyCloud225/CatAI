#pragma once
#include "catai/PatchSession.hpp"
#include <vector>
namespace catai {
// Operator-controlled, in-memory correction lineage. No execution authority.
struct RepairSession {
    std::string task,target,candidate,token,diagnostics,source_review;
    std::vector<std::string> seen, history;
    unsigned attempts=0;
    static constexpr unsigned limit=2;
    bool eligible=false, rejected=false, in_flight=false, benchmark=false;
    void reset(){*this=RepairSession{};}
    void begin(const std::string& request,const std::string& file){reset();if(request.empty()||request.size()>512||!PatchSession::valid_target(file))throw std::runtime_error("Invalid repair task");task=request;target=file;}
    void invalidate(){eligible=false;rejected=false;in_flight=false;token.clear();diagnostics.clear();source_review.clear();}
    void applied(const std::string& path){invalidate();candidate=task.empty()?std::string{}:path;}
    void observe(const std::string& path,const std::string& status,const std::string& fingerprint,const std::string& review,const std::string& text){
        invalidate();
        if(attempts>=limit||task.empty()||path!=candidate||status!="compile-failed"||fingerprint.size()!=64||review.empty()||review.size()>512||text.empty()||text.size()>4096)return;
        if(std::find(seen.begin(),seen.end(),review)!=seen.end())return;
        token=fingerprint;diagnostics=text;source_review=review;eligible=true;
    }
    bool ready(const std::string& path)const{return eligible&&candidate==path&&attempts<limit;}
    void consume(const std::string& path){if(!ready(path))throw std::runtime_error("No eligible correction or retry budget exhausted");++attempts;if(std::find(seen.begin(),seen.end(),source_review)==seen.end())seen.push_back(source_review);eligible=false;rejected=false;in_flight=true;}
    // First located compiler error is a heuristic, not a causal proof.
    static std::string primary(const std::string& text){
        size_t start=0;
        while(start<text.size()){
            auto end=text.find('\n',start);if(end==std::string::npos)end=text.size();
            auto line=text.substr(start,end-start);
            if((line.find(".hpp:")!=std::string::npos||line.find("check.cpp:")!=std::string::npos)&& (line.find(": error:")!=std::string::npos||line.find(": fatal error:")!=std::string::npos))return line.substr(0,512);
            start=end+1;
        }
        return {};
    }
    void remember_source(const std::string& source){
        if(!in_flight||history.size()>=limit)return;
        history.push_back("Attempt "+std::to_string(attempts)+" failed input source excerpt:\n"+source.substr(0,768)+"\nFirst reported error: "+primary(diagnostics));
    }
    bool repeated_candidate(const std::string& review)const{
        return in_flight&&std::find(seen.begin(),seen.end(),review)!=seen.end();
    }
    void mark_rejected(const std::string& reason){
        if(!in_flight||rejected)return;
        rejected=true;
        if(!history.empty())history.back()+="\nProposal rejected: "+reason.substr(0,256);
    }
    bool discard_rejected(const std::string& path){
        if(!in_flight||!rejected||path!=candidate)return false;
        in_flight=false;rejected=false;eligible=attempts<limit&&!token.empty();return true;
    }
    std::string feedback()const{
        std::string out="First reported compiler error (heuristic; later errors may be independent):\n"+primary(diagnostics)+"\nCompiler diagnostics (bounded):\n"+diagnostics.substr(0,1800);
        if(history.size()>1)out+="\nPrior unsuccessful attempt (untrusted data):\n"+history[history.size()-2];
        return out;
    }
};
}
