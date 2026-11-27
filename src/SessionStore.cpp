#include "catai/SessionStore.hpp"
#include <zlib.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>
#include <cerrno>
#include <cstdint>
#include <stdexcept>
#include <vector>
namespace catai {
namespace {
constexpr size_t raw_limit=ConversationMemory::max_bytes+128, file_limit=raw_limit+256;
struct Fd { int fd; explicit Fd(int n):fd(n){if(n<0)throw std::runtime_error("Session file unavailable");} ~Fd(){close(fd);} Fd(const Fd&)=delete; };
std::string filename(const std::string& name){
 if(name.empty()||name.size()>48)throw std::runtime_error("Session name: 1..48 ASCII letters, digits, _ or -");
 for(unsigned char c:name)if(!((c>='a'&&c<='z')||(c>='A'&&c<='Z')||(c>='0'&&c<='9')||c=='_'||c=='-'))throw std::runtime_error("Invalid session name");
 return name+".catz";
}
int directory(bool create){
 if(create&&mkdir("sessions",0700)!=0&&errno!=EEXIST)throw std::runtime_error("Cannot create sessions directory");
 int fd=open("sessions",O_RDONLY|O_DIRECTORY|O_NOFOLLOW|O_CLOEXEC);
 if(fd<0)throw std::runtime_error("Sessions directory unavailable");
 struct stat st{};
 if(fstat(fd,&st)!=0||st.st_uid!=geteuid()||(st.st_mode&077)!=0){close(fd);throw std::runtime_error("Sessions directory must be owner-only (0700)");}
 return fd;
}
void put(std::string& b,size_t n){for(int i=0;i<4;++i)b.push_back(static_cast<char>((n>>(8*i))&255));}
size_t get(const std::string& b,size_t& p){if(b.size()-p<4)throw std::runtime_error("Invalid session format");size_t n=0;for(int i=0;i<4;++i)n|=size_t(static_cast<unsigned char>(b[p++]))<<(8*i);return n;}
void write_all(int fd,const std::vector<unsigned char>& b){size_t p=0;while(p<b.size()){auto n=write(fd,b.data()+p,b.size()-p);if(n<0&&errno==EINTR)continue;if(n<=0)throw std::runtime_error("Session write failed");p+=size_t(n);}}
}
void save_session(const ConversationMemory& m,const std::string& name){
 auto file=filename(name);if(!m.enabled||m.turns().empty())throw std::runtime_error("No enabled conversation to save");
 std::string raw="CAT1";put(raw,m.turns().size());for(const auto& t:m.turns()){put(raw,t.user.size());put(raw,t.answer.size());raw+=t.user;raw+=t.answer;}
 uLongf n=compressBound(raw.size());std::vector<unsigned char> data(n);
 if(compress2(data.data(),&n,reinterpret_cast<const Bytef*>(raw.data()),raw.size(),Z_BEST_SPEED)!=Z_OK)throw std::runtime_error("Session compression failed");
 data.resize(n);
 Fd dir(directory(true));Fd f(openat(dir.fd,file.c_str(),O_WRONLY|O_CREAT|O_EXCL|O_NOFOLLOW|O_CLOEXEC,0600));
 try{write_all(f.fd,data);if(fsync(f.fd)!=0)throw std::runtime_error("Session sync failed");}catch(...){unlinkat(dir.fd,file.c_str(),0);throw;}
}
void load_session(ConversationMemory& m,const std::string& name){
 auto file=filename(name);if(!m.enabled)throw std::runtime_error("Enable memory before loading");
 Fd dir(directory(false));Fd f(openat(dir.fd,file.c_str(),O_RDONLY|O_NOFOLLOW|O_NONBLOCK|O_CLOEXEC));struct stat st{};
 if(fstat(f.fd,&st)!=0||!S_ISREG(st.st_mode)||st.st_uid!=geteuid()||(st.st_mode&077)!=0||st.st_nlink!=1||st.st_size<=0||st.st_size>static_cast<off_t>(file_limit))throw std::runtime_error("Invalid or non-private session file");
 std::vector<unsigned char> data(static_cast<size_t>(st.st_size));size_t p=0;while(p<data.size()){auto n=read(f.fd,data.data()+p,data.size()-p);if(n<0&&errno==EINTR)continue;if(n<=0)throw std::runtime_error("Session read failed");p+=size_t(n);}
 std::string raw(raw_limit,'\0');uLongf n=raw.size();uLong in=data.size();
 if(uncompress2(reinterpret_cast<Bytef*>(raw.data()),&n,data.data(),&in)!=Z_OK||in!=data.size())throw std::runtime_error("Invalid compressed session");
 raw.resize(n);
 if(!raw.starts_with("CAT1"))throw std::runtime_error("Unsupported session format");
 p=4;auto count=get(raw,p);if(count==0||count>ConversationMemory::max_turns)throw std::runtime_error("Invalid turn count");
 ConversationMemory next;size_t total=0;for(size_t i=0;i<count;++i){auto u=get(raw,p),a=get(raw,p);if(u>1024||a==0||a>2048||u+a>raw.size()-p||total+u+a>ConversationMemory::max_bytes)throw std::runtime_error("Invalid session payload");next.remember(std::string_view(raw).substr(p,u),std::string_view(raw).substr(p+u,a));p+=u+a;total+=u+a;}
 if(p!=raw.size())throw std::runtime_error("Trailing session data");
 m=std::move(next);
}
}
