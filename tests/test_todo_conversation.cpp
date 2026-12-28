#include "catai/TodoConversation.hpp"
#include <iostream>
using namespace catai::todo;
void require(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
template<class F> void rejects(F f){bool rejected=false;try{f();}catch(const std::exception&){rejected=true;}require(rejected,"expected rejection");}
int main(){
    char temp[]="/tmp/catai-todo-chat-XXXXXX";if(!::mkdtemp(temp))return 1;
    const std::filesystem::path path(temp);Store store(path/"tasks");
    try{
        store.add("normal","-","Work","Send report");
        const auto snapshot=store.list();
        const auto prompt=conversational_prompt("Finish the report and add a meeting tomorrow",snapshot,"2027-01-10");
        require(prompt.find("2027-01-10")!=std::string::npos&&prompt.find("Send report")!=std::string::npos,"date/context");
        require(!parse_proposal("Your next action is to send the report.",snapshot).has_changes(),"read-only answer");
        const std::string header=std::string(proposal_header)+'\n';
        auto r=parse_proposal(header+"STATUS\t1\tdone\nADD\thigh\t2027-01-11\tWork\tArrange meeting\n",snapshot);
        require(r.has_changes()&&r.after.size()==2&&r.after[0].status=="done","batch preview");
        require(store.list().size()==1&&store.list()[0].status=="open","no write before approval");
        require(r.description.find("FROM #1")!=std::string::npos&&r.description.find("Arrange meeting")!=std::string::npos,"explicit review");
        r.apply(store);require(store.list().size()==2&&store.list()[0].status=="done","approved atomic batch");
        rejects([&]{r.apply(store);}); // repeated or concurrent change rejected
        const auto current=store.list();
        auto edit=parse_proposal(header+"EDIT\t2\tlow\t-\tAdmin\tMove meeting",current);
        require(edit.after[1].title=="Move meeting"&&edit.after[1].status=="open","edit preserves status");
        store.set_status(2,"doing");rejects([&]{edit.apply(store);});
        require(store.list()[1].title=="Arrange meeting","stale edit unchanged");
        rejects([&]{parse_proposal(header+"ADD\turgent\t-\tX\tBad",current);});
        rejects([&]{parse_proposal(header+"ADD\thigh\t2027-02-29\tX\tBad",current);});
        rejects([&]{parse_proposal(header+"STATUS\t99\tdone",current);});
        rejects([&]{parse_proposal(header+"STATUS\t2\tdone\nEDIT\t2\tlow\t-\tX\tBad",current);});
        rejects([&]{parse_proposal(header+"DELETE\t2",current);});
        rejects([&]{parse_proposal(header+"ADD\thigh\t-\tX\tBad\t",current);});
        rejects([&]{parse_proposal(header+"STATUS\t2\topen",current);});
        require(!parse_proposal("Some text\n"+header+"STATUS\t2\tdone",current).has_changes(),"no embedded protocol");
        ProposalCapture capture;capture.append(header);capture.append("STATUS\t2\tdone");
        rejects([&]{capture.review(current,true);});capture.finish("length");rejects([&]{capture.review(current,true);});
        capture.finish("stop");rejects([&]{capture.review(current,false);});require(capture.review(current,true).has_changes(),"completed generation");
        ProposalCapture big;big.append(std::string(max_reply+1,'x'));big.finish("stop");rejects([&]{big.review(current,true);});
        require(store.list()[1].status=="doing","failed proposals never write");
        std::filesystem::remove_all(path);std::cout<<"todo conversation tests passed\n";return 0;
    }catch(const std::exception& e){std::filesystem::remove_all(path);std::cerr<<e.what()<<'\n';return 1;}
}
