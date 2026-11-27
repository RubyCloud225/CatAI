#include "catai/Repository.hpp"
#include <cassert>
#include <fstream>
int main(){
 char tmp[]="/tmp/catai-index-XXXXXX";assert(mkdtemp(tmp));namespace fs=std::filesystem;fs::path p(tmp);
 fs::create_directory(p/".git");fs::create_directory(p/"src");fs::create_directory(p/"build");
 std::ofstream(p/".git/HEAD")<<"ref: refs/heads/main\n";
 std::ofstream(p/"src/a.cpp")<<"first\napply_comfort\nthird\n";std::ofstream(p/"src/b.hpp")<<"second file\n";
 std::ofstream(p/"build/hidden.cpp")<<"secret";fs::create_symlink(p/"src/a.cpp",p/"src/link.cpp");fs::create_hard_link(p/"src/b.hpp",p/"src/hard.hpp");
 catai::Repository r;r.open_project(tmp);assert(r.index().find("Indexed 1 files")!=std::string::npos);assert(r.index().find("Indexed 1 files")!=std::string::npos);
 assert(r.tree().find("hidden")==std::string::npos);assert(r.find("a.cpp").find("src/a.cpp")!=std::string::npos);assert(r.search("apply_comfort").find("src/a.cpp:2:")!=std::string::npos);assert(r.status().find("refs/heads/main")!=std::string::npos);
 fs::remove(p/"src/hard.hpp");assert(r.read("src/a.cpp",2,2).find("first")==std::string::npos);r.read("src/b.hpp");assert(r.context().find("apply_comfort")!=std::string::npos&&r.context().find("second file")!=std::string::npos);
 for(int i=0;i<6;++i){auto f="src/long"+std::to_string(i)+".cpp";std::ofstream(p/f)<<std::string(3000,'x');r.read(f);assert(r.context().size()<=4096);}assert(r.context().find("apply_comfort")==std::string::npos);assert(r.context_for(1).empty());assert(r.context_for(2000).size()<=2000&&!r.context_for(2000).empty());
 for(auto f:{"../a.cpp","src/link.cpp","build/hidden.cpp"}){bool denied=false;try{r.read(f);}catch(...){denied=true;}assert(denied);}
 r.clear_context();assert(r.context().empty());r.reset();assert(r.name().empty());fs::remove_all(p);
}
