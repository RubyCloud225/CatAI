#pragma once
#include "catai/PatchSession.hpp"
#include <vector>
namespace catai {
// Operator-controlled, in-memory correction lineage. No execution authority.
struct RepairSession {
    std::string task,target,candidate,token,diagnostics,source_review;
    std::vector<std::string> seen;
    unsigned attempts=0;
    static constexpr unsigned limit=2;
    bool eligible=false;
    void reset(){*this=RepairSession{};}
    void begin(const std::string& request,const std::string& file){reset();if(request.empty()||request.size()>512||!PatchSession::valid_target(file))throw std::runtime_error("Invalid repair task");task=request;target=file;}
    void invalidate(){eligible=false;token.clear();diagnostics.clear();source_review.clear();}
    void applied(const std::string& path){invalidate();candidate=task.empty()?std::string{}:path;}
    void observe(const std::string& path,const std::string& status,const std::string& fingerprint,const std::string& review,const std::string& text){
        invalidate();
        if(attempts>=limit||task.empty()||path!=candidate||status!="compile-failed"||fingerprint.size()!=64||review.empty()||review.size()>512||text.empty()||text.size()>4096)return;
        if(std::find(seen.begin(),seen.end(),review)!=seen.end())return;
        token=fingerprint;diagnostics=text;source_review=review;eligible=true;
    }
    bool ready(const std::string& path)const{return eligible&&candidate==path&&attempts<limit;}
    // Remember source hashes (not path), preventing retries of identical candidates.
    void consume(const std::string& path){if(!ready(path))throw std::runtime_error("No eligible correction or retry budget exhausted");++attempts;seen.push_back(source_review);invalidate();}
};
}
