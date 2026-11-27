#include "catai/SessionStore.hpp"
#include <cassert>
#include <filesystem>
#include <fstream>
#include <sys/stat.h>
#include <unistd.h>
#include <cstdlib>
int main(){namespace fs=std::filesystem;char path[]="/tmp/catai-session-XXXXXX";assert(mkdtemp(path));auto old=fs::current_path();fs::current_path(path);
 catai::ConversationMemory m;m.remember("Aurora",std::string(2000,'a'));catai::save_session(m,"demo");assert(fs::file_size("sessions/demo.catz")<m.bytes());struct stat st{};assert(stat("sessions/demo.catz",&st)==0&&(st.st_mode&077)==0);
 auto fails=[](auto fn){try{fn();return false;}catch(...){return true;}};
 assert(fails([&]{catai::save_session(m,"demo");}));assert(fails([&]{catai::save_session(m,"../escape");}));
 m.clear();catai::load_session(m,"demo");assert(m.turns().size()==1&&m.turns()[0].user=="Aurora"&&m.turns()[0].answer==std::string(2000,'a'));
 fs::create_symlink("demo.catz","sessions/link.catz");assert(fails([&]{catai::load_session(m,"link");}));
 {std::ofstream out("sessions/bad.catz");out<<"bad";}chmod("sessions/bad.catz",0600);assert(fails([&]{catai::load_session(m,"bad");}));assert(m.turns()[0].user=="Aurora");
 m.enabled=false;assert(fails([&]{catai::load_session(m,"demo");}));
 fs::current_path(old);fs::remove_all(path);
}
