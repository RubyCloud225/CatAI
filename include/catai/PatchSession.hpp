#pragma once
#include <string>
#include <stdexcept>
#include <algorithm>
namespace catai {
struct PatchSession {
    std::string snapshot,target,original,model,review,token,source_token;
    bool fixture=false;
    static bool valid_snapshot(const std::string& s){
        constexpr auto prefix="/sandbox/catai-import-";
        return s.starts_with(prefix)&&s.size()==46&&std::all_of(s.begin()+22,s.end(),[](char c){return (c>='0'&&c<='9')||(c>='a'&&c<='f');});
    }
    static bool valid_target(const std::string& s){return s=="include/catai/Comfort.hpp"||s=="include/catai/Profile.hpp";}
    void clear_proposal(){fixture=false;target.clear();original.clear();model.clear();review.clear();token.clear();source_token.clear();}
    void reset(){clear_proposal();snapshot.clear();}
    void bind(const std::string& s){if(!valid_snapshot(s))throw std::runtime_error("Invalid snapshot path");reset();snapshot=s;}
    bool pending()const{return !model.empty();}
    bool reviewed()const{return pending()&&!review.empty()&&token.size()==64;}
    void capture(const std::string& answer){if(answer.empty()||answer.size()>16384)throw std::runtime_error("Empty or oversized model proposal");model=answer;review.clear();token.clear();}
};
}
