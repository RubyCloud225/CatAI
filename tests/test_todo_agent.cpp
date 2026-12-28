#include "catai/TodoAgent.hpp"
#include <iostream>
#include <fstream>

using namespace catai::todo;
void require(bool ok,const char* reason){if(!ok)throw std::runtime_error(reason);}
template<class F> void rejects(F f){bool rejected=false;try{f();}catch(const std::exception&){rejected=true;}require(rejected,"expected rejection");}
int main(){
    char tmp[]="/tmp/catai-todo-test-XXXXXX";
    if(!::mkdtemp(tmp))return 1;
    const std::filesystem::path root(tmp),path=root/"tasks";
    try{
        Store s(path);require(s.list().empty(),"empty store");
        require(s.add("normal","-","Research","Review evidence")==1,"first ID");
        require(s.add("high","2027-03-18","Outreach","Arrange introduction")==2,"second ID");
        require(s.add("high","2027-02-28","Research","Verify claims")==3,"third ID");
        auto tasks=Store(path).list();require(tasks.size()==3,"persistent tasks");
        auto sorted=ordered(tasks);require(sorted[0].id==3&&sorted[1].id==2,"priority and deadline order");
        s.set_status(3,"blocked");s.set_status(1,"done");
        sorted=ordered(s.list());require(sorted.size()==2&&sorted[0].id==2&&sorted[1].id==3,"blocked/done ordering");
        rejects([&]{s.add("urgent","-","Research","Invalid priority");});
        rejects([&]{s.add("high","2027-02-29","Research","Invalid date");});
        rejects([&]{s.add("high","-","Research","line\nbreak");});
        rejects([&]{s.set_status(99,"done");});
        require(valid_due("2028-02-29"),"leap year");
        require(s.list().size()==3,"rejected writes unchanged");
        std::ostringstream out;
        require(command(s,"/todo add low - Learning Speak Mandarin",out).empty(),"add is deterministic");
        require(command(s,"/todo status 4 doing",out).empty(),"status is deterministic");
        require(command(s,"/todo edit 4 high 2027-03-01 Learning Practise Mandarin",out).empty(),"edit is deterministic");
        require(command(s,"/todo plan",out).empty()&&out.str().find("Blocked:")!=std::string::npos,"local planning");
        require(command(s,"/todo list all",out).empty(),"list is deterministic");
        require(out.str().find("#4")!=std::string::npos,"command output");
        auto prompt=command(s,"/todo ask",out);require(prompt.find("Arrange introduction")!=std::string::npos&&prompt.find("Review evidence")==std::string::npos,"only active planning tasks");
        require(prompt.find("Do not claim to perform tasks")!=std::string::npos,"review-only planning boundary");
        require(Store(path).list()[3].status=="doing"&&Store(path).list()[3].title=="Practise Mandarin","edit survives and planning does not mutate");
        struct stat st{};require(::stat((path/"tasks.tsv").c_str(),&st)==0&&(st.st_mode&077)==0,"private data");
        ::chmod((path/"tasks.tsv").c_str(),0644);rejects([&]{s.list();});::chmod((path/"tasks.tsv").c_str(),0600);
        auto link=root/"link";std::filesystem::create_directory_symlink(path,link);rejects([&]{Store(link).list();});
        std::filesystem::remove(path/"tasks.tsv");std::filesystem::create_symlink(root/"missing",path/"tasks.tsv");rejects([&]{s.list();});
        std::filesystem::remove(path/"tasks.tsv");{std::ofstream f(path/"tasks.tsv");f<<"corrupt";}::chmod((path/"tasks.tsv").c_str(),0600);rejects([&]{s.add("high","-","Research","Must not overwrite");});
        std::filesystem::remove_all(root);std::cout<<"todo agent tests passed\n";return 0;
    }catch(const std::exception& e){std::filesystem::remove_all(root);std::cerr<<e.what()<<'\n';return 1;}
}
