#include "catai/Repository.hpp"
#include <cassert>
#include <fstream>
int main(){char tmp[]="/tmp/catai-repo-XXXXXX";assert(mkdtemp(tmp));namespace fs=std::filesystem;fs::path p(tmp);fs::create_directory(p/".git");fs::create_directory(p/"src");std::ofstream(p/"src/a.cpp")<<"int main() {}";fs::create_symlink(p/"src/a.cpp",p/"src/link.cpp");catai::Repository r;r.open_project(tmp);assert(r.read("src/a.cpp").find("int main")!=std::string::npos);for(auto path:{"../a.cpp",".git/config","src/link.cpp","/etc/passwd"}){bool denied=false;try{r.read(path);}catch(...){denied=true;}assert(denied);}r.reset();assert(r.context().empty());fs::remove_all(p);}
