#include "catai/OllamaClient.hpp"
#include "catai/ResourceController.hpp"
#include <json-c/json.h>
#include <memory>
int main(){
    const auto* p=catai::find_profile("advanced-hybrid");
    if(!p || p->cpu_only || p->gpu_layers!=16 || p->model!=catai::default_profile().model || p->cooldown_seconds!=10 || p->max_tokens!=1024) return 1;
    catai::ResourceController c; c.observe(catai::ThermalState::Fair,catai::ResourceController::Clock::now());
    auto restricted=c.budget(*p); if(restricted.gpu_layers!=16 || restricted.max_tokens!=512) return 2;
    for(int n:{1,8,16,24,48}){
        auto q=*p;q.gpu_layers=n;
        auto body=catai::OllamaClient::request_body(q,"test");
        std::unique_ptr<json_object,decltype(&json_object_put)> j(json_tokener_parse(body.c_str()),json_object_put);
        json_object *o=nullptr,*g=nullptr;
        if(!j || !json_object_object_get_ex(j.get(),"options",&o) || !json_object_object_get_ex(o,"num_gpu",&g) || json_object_get_int(g)!=n) return 3;
    }
    return 0;
}
