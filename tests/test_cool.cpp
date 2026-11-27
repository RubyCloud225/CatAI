#include "catai/OllamaClient.hpp"
#include "catai/ResourceController.hpp"
#include <json-c/json.h>
#include <memory>
#include <iostream>
int main(){
    const auto* p=catai::find_profile("advanced-cool");
    if(!p || !p->cpu_only || p->max_tokens!=1024 || p->batch!=16 || p->threads!=2 || p->cooldown_seconds!=10 || p->model!=catai::default_profile().model) return 1;
    catai::ResourceController c; c.observe(catai::ThermalState::Fair,catai::ResourceController::Clock::now());
    auto restricted=c.budget(*p); if(!restricted.cpu_only || restricted.cooldown_seconds!=10 || restricted.max_tokens!=512) return 2;
    for(auto profile:{*p,catai::default_profile()}){
        auto body=catai::OllamaClient::request_body(profile,"test");
        std::unique_ptr<json_object,decltype(&json_object_put)> j(json_tokener_parse(body.c_str()),json_object_put);
        json_object *o=nullptr,*g=nullptr;
        if(!j || !json_object_object_get_ex(j.get(),"options",&o)) return 3;
        bool found=json_object_object_get_ex(o,"num_gpu",&g);
        if(found!=profile.cpu_only || (found && json_object_get_int(g)!=0)) return 4;
    }
    return 0;
}
