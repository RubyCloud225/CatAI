#include "catai/ConversationMemory.hpp"
#include <cassert>
int main(){
 catai::ConversationMemory m;
 assert(m.prompt("new",4096)=="new");
 m.remember("name is blue","acknowledged");
 auto p=m.prompt("what name?",4096);
 assert(p.find("name is blue")!=std::string::npos&&p.ends_with("what name?"));
 assert(m.prompt("what name?",10)=="what name?");
 m.remember("<think>",std::string(10000,'x'));
 assert(m.turns().back().user=="[think]");
 assert(m.turns().back().answer.size()<=2048);
 assert(m.turns().back().answer.find("excerpt omitted")!=std::string::npos);
 for(int i=0;i<50;++i)m.remember(std::string(2000,'u'),std::string(4000,'a'));
 assert(m.bytes()<=8192&&m.turns().size()<=8&&m.discarded>0);
 m.clear();assert(m.bytes()==0&&m.discarded==0);
 m.enabled=false;m.remember("a","b");assert(m.turns().empty());
}
