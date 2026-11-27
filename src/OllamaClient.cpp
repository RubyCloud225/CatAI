#include "catai/OllamaClient.hpp"
#include <curl/curl.h>
#include <json-c/json.h>
#include <memory>
#include <limits>
namespace catai { namespace {
struct JsonDelete { void operator()(json_object* p) const { if(p) json_object_put(p); } };
using Json = std::unique_ptr<json_object,JsonDelete>;
Json parse(const std::string& s) {
    if(s.size() > static_cast<size_t>(std::numeric_limits<int>::max()-1)) throw std::runtime_error("JSON too large");
    std::unique_ptr<json_tokener,decltype(&json_tokener_free)> t(json_tokener_new(),json_tokener_free);
    if(!t) throw std::bad_alloc();
    json_tokener_set_flags(t.get(),JSON_TOKENER_STRICT);
    Json j(json_tokener_parse_ex(t.get(),s.c_str(),static_cast<int>(s.size()+1)));
    if(json_tokener_get_error(t.get())!=json_tokener_success || !j || !json_object_is_type(j.get(),json_type_object)) throw std::runtime_error("Invalid JSON response");
    return j;
}
json_object* field(json_object* j,const char* k) { json_object* v=nullptr; json_object_object_get_ex(j,k,&v); return v; }
std::string str(json_object* j,const char* k,bool required=false) {
    auto* v=field(j,k); if(!v && !required) return {}; if(!v || !json_object_is_type(v,json_type_string)) throw std::runtime_error(std::string("Invalid field: ")+k); return {json_object_get_string(v),static_cast<size_t>(json_object_get_string_len(v))};
}
long long integer(json_object* j,const char* k) { auto* v=field(j,k); if(!v) return 0; if(!json_object_is_type(v,json_type_int)||json_object_get_int64(v)<0) throw std::runtime_error(std::string("Invalid metric: ")+k); return json_object_get_int64(v); }
void add(json_object* j,const char* k,json_object* v) { if(!v) throw std::bad_alloc(); if(json_object_object_add(j,k,v)!=0) {json_object_put(v);throw std::runtime_error("JSON add failed");} }
json_object* string(std::string_view s) { if(s.size()>static_cast<size_t>(std::numeric_limits<int>::max())) throw std::runtime_error("String too large"); return json_object_new_string_len(s.data(),static_cast<int>(s.size())); }
void check_error(json_object* j) { if(field(j,"error")) throw std::runtime_error("Ollama: "+str(j,"error",true)); }
struct Global { Global(){ if(curl_global_init(CURL_GLOBAL_DEFAULT)!=CURLE_OK) throw std::runtime_error("curl initialisation failed"); } ~Global(){curl_global_cleanup();} };
struct Transfer { std::string response; Cancel cancel; bool cancelled=false; };
size_t write(char* p,size_t a,size_t b,void* data) noexcept { auto& t=*static_cast<Transfer*>(data); if(a && b>std::numeric_limits<size_t>::max()/a)return 0; auto n=a*b; if(n>16*1024*1024-t.response.size())return 0; try{t.response.append(p,n);return n;}catch(...){return 0;} }
int progress(void* data,curl_off_t,curl_off_t,curl_off_t,curl_off_t) noexcept { auto& t=*static_cast<Transfer*>(data); try{if(t.cancel && t.cancel()){t.cancelled=true;return 1;}}catch(...){t.cancelled=true;return 1;} return 0; }
}
OllamaClient::OllamaClient(){static Global g; (void)g;}
std::string OllamaClient::request(const char* path,const std::string* body,Cancel cancel,long timeout_ms){
    Transfer t{{},std::move(cancel),false}; if(progress(&t,0,0,0,0))throw Cancelled();
    std::unique_ptr<CURL,decltype(&curl_easy_cleanup)> h(curl_easy_init(),curl_easy_cleanup); if(!h)throw std::runtime_error("curl handle unavailable");
    std::string url=std::string("http://127.0.0.1:11434")+path;
    std::unique_ptr<curl_slist,decltype(&curl_slist_free_all)> headers(curl_slist_append(nullptr,"Content-Type: application/json"),curl_slist_free_all); if(!headers)throw std::bad_alloc();
    auto set=[&](CURLoption key,auto value){if(curl_easy_setopt(h.get(),key,value)!=CURLE_OK)throw std::runtime_error("curl option failed");};
    set(CURLOPT_URL,url.c_str());set(CURLOPT_PROXY,"");set(CURLOPT_FOLLOWLOCATION,0L);set(CURLOPT_NOSIGNAL,1L);set(CURLOPT_CONNECTTIMEOUT_MS,3000L);set(CURLOPT_TIMEOUT_MS,body?timeout_ms:10000L);set(CURLOPT_WRITEFUNCTION,write);set(CURLOPT_WRITEDATA,&t);set(CURLOPT_NOPROGRESS,0L);set(CURLOPT_XFERINFOFUNCTION,progress);set(CURLOPT_XFERINFODATA,&t);
    if(body){set(CURLOPT_HTTPHEADER,headers.get());set(CURLOPT_POST,1L);set(CURLOPT_POSTFIELDS,body->data());set(CURLOPT_POSTFIELDSIZE_LARGE,static_cast<curl_off_t>(body->size()));}
    auto result=curl_easy_perform(h.get()); if(t.cancelled)throw Cancelled(); if(result!=CURLE_OK)throw std::runtime_error(std::string("Ollama connection: ")+curl_easy_strerror(result));
    long status=0;curl_easy_getinfo(h.get(),CURLINFO_RESPONSE_CODE,&status);if(status<200||status>=300)throw std::runtime_error("Ollama HTTP "+std::to_string(status));return t.response;
}
std::string OllamaClient::request_body(const Profile& p,const std::string& prompt){
    Json j(json_object_new_object()); if(!j)throw std::bad_alloc();add(j.get(),"model",string(p.model));add(j.get(),"prompt",string(prompt));add(j.get(),"stream",json_object_new_boolean(false));add(j.get(),"keep_alive",json_object_new_int(0));
    Json o(json_object_new_object());if(!o)throw std::bad_alloc();add(o.get(),"num_ctx",json_object_new_int(p.context));add(o.get(),"num_predict",json_object_new_int(p.max_tokens));add(o.get(),"num_thread",json_object_new_int(p.threads));add(o.get(),"num_batch",json_object_new_int(p.batch));add(o.get(),"temperature",json_object_new_double(p.temperature));if(p.cpu_only)add(o.get(),"num_gpu",json_object_new_int(0));else if(p.gpu_layers>=0)add(o.get(),"num_gpu",json_object_new_int(p.gpu_layers));add(j.get(),"options",o.release());return json_object_to_json_string_ext(j.get(),JSON_C_TO_STRING_PLAIN);
}
InferenceResult OllamaClient::parse_result(const std::string& s){auto j=parse(s);check_error(j.get());auto* done=field(j.get(),"done");if(!done||!json_object_is_type(done,json_type_boolean)||!json_object_get_boolean(done))throw std::runtime_error("Incomplete inference response");return {str(j.get(),"response",true),str(j.get(),"thinking"),str(j.get(),"done_reason"),integer(j.get(),"eval_count"),integer(j.get(),"eval_duration"),integer(j.get(),"total_duration"),integer(j.get(),"load_duration")};}
std::vector<std::string> OllamaClient::parse_models(const std::string& s){auto j=parse(s);check_error(j.get());auto* a=field(j.get(),"models");if(!a||!json_object_is_type(a,json_type_array))throw std::runtime_error("Invalid model list");std::vector<std::string> out;for(size_t i=0;i<json_object_array_length(a);++i){auto* m=json_object_array_get_idx(a,i);if(!json_object_is_type(m,json_type_object))throw std::runtime_error("Invalid model entry");out.push_back(str(m,"name",true));}return out;}
std::vector<std::string> OllamaClient::models(){return parse_models(request("/api/tags",nullptr));}
InferenceResult OllamaClient::generate(const Profile& p,const std::string& prompt,Cancel cancel){auto body=request_body(p,prompt);return parse_result(request("/api/generate",&body,std::move(cancel)));}
void OllamaClient::unload(const Profile& p){Json j(json_object_new_object());if(!j)throw std::bad_alloc();add(j.get(),"model",string(p.model));add(j.get(),"keep_alive",json_object_new_int(0));add(j.get(),"stream",json_object_new_boolean(false));std::string body=json_object_to_json_string_ext(j.get(),JSON_C_TO_STRING_PLAIN);auto response=parse(request("/api/generate",&body,{},10000L));check_error(response.get());if(!json_object_get_boolean(field(response.get(),"done")))throw std::runtime_error("Unload not confirmed");}
}
