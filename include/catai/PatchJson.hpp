#pragma once
#include "catai/PatchSession.hpp"
#include <json-c/json.h>
#include <memory>
namespace catai {
using JsonPtr=std::unique_ptr<json_object,decltype(&json_object_put)>;
inline std::string patch_request_json(const PatchSession& p,const std::string& op){
    JsonPtr obj(json_object_new_object(),json_object_put);
    auto add=[&](const char* key,const std::string& v){json_object_object_add(obj.get(),key,json_object_new_string_len(v.data(),static_cast<int>(v.size())));};
    add("op",op);add("snapshot",p.snapshot);add("target",p.target);add("original",p.original);add("model",p.model);add("token",p.token);add("source_token",p.source_token);
    return json_object_to_json_string_ext(obj.get(),JSON_C_TO_STRING_PLAIN);
}
inline JsonPtr patch_response(const std::string& raw){
    auto* tok=json_tokener_new();if(!tok)throw std::runtime_error("JSON allocation failed");
    json_tokener_set_flags(tok,JSON_TOKENER_STRICT);auto* obj=json_tokener_parse_ex(tok,raw.data(),static_cast<int>(raw.size()));auto err=json_tokener_get_error(tok);auto end=json_tokener_get_parse_end(tok);json_tokener_free(tok);
    JsonPtr result(obj,json_object_put);
    if(err!=json_tokener_success||!result||!json_object_is_type(result.get(),json_type_object)||raw.find_first_not_of(" \t\r\n",end)!=std::string::npos)throw std::runtime_error("Invalid patch bridge response");
    return result;
}
inline std::string patch_field(json_object* obj,const char* key){json_object* v=nullptr;if(!json_object_object_get_ex(obj,key,&v)||!json_object_is_type(v,json_type_string))throw std::runtime_error("Missing patch response field");return {json_object_get_string(v),static_cast<size_t>(json_object_get_string_len(v))};}
inline bool patch_ok(json_object* obj){json_object* v=nullptr;return json_object_object_get_ex(obj,"ok",&v)&&json_object_is_type(v,json_type_boolean)&&json_object_get_boolean(v);}
}
