#include "catai/ExecutionBroker.hpp"
#include <spawn.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/wait.h>
#include <signal.h>
#include <poll.h>
#include <chrono>
#include <cerrno>
#include <ctime>
extern char **environ;
namespace catai {
static DiagnosticResult run_fixed(const char* executable,const std::vector<std::string>& args,ExecutionLimits limits){
    int fd[2]; if(pipe(fd))return {false,"pipe failed"};
    if(fcntl(fd[0],F_SETFL,O_NONBLOCK)<0){close(fd[0]);close(fd[1]);return {false,"nonblocking pipe failed"};}
    posix_spawn_file_actions_t fa; posix_spawnattr_t attr;
    if(posix_spawn_file_actions_init(&fa)){close(fd[0]);close(fd[1]);return {false,"spawn actions failed"};}
    if(posix_spawnattr_init(&attr)){posix_spawn_file_actions_destroy(&fa);close(fd[0]);close(fd[1]);return {false,"spawn attributes failed"};}
    int err=posix_spawn_file_actions_addopen(&fa,0,"/dev/null",O_RDONLY,0);
    err|=posix_spawn_file_actions_adddup2(&fa,fd[1],1);err|=posix_spawn_file_actions_adddup2(&fa,fd[1],2);
    err|=posix_spawn_file_actions_addclose(&fa,fd[0]);err|=posix_spawn_file_actions_addclose(&fa,fd[1]);
    err|=posix_spawnattr_setflags(&attr,POSIX_SPAWN_SETPGROUP);err|=posix_spawnattr_setpgroup(&attr,0);
    std::vector<char*> argv{const_cast<char*>(executable)};for(auto& a:args)argv.push_back(const_cast<char*>(a.c_str()));argv.push_back(nullptr);
    pid_t pid;int rc=err?err:posix_spawn(&pid,executable,&fa,&attr,argv.data(),environ);
    posix_spawn_file_actions_destroy(&fa);posix_spawnattr_destroy(&attr);close(fd[1]);
    if(rc){close(fd[0]);return {false,"OpenShell spawn failed"};}
    using C=std::chrono::steady_clock;auto end=C::now()+std::chrono::seconds(limits.seconds);
    std::string out;int status=0;bool exited=false,eof=false;std::string error;
    while(!(exited&&eof)){
        if(C::now()>=end){error="Host diagnostic deadline exceeded; remote termination unverified";break;}
        char b[4096];auto n=read(fd[0],b,sizeof b);
        if(n>0){if(out.size()+static_cast<size_t>(n)>limits.output_bytes){error="Diagnostic output limit exceeded";break;}out.append(b,n);}
        else if(n==0)eof=true;else if(errno!=EAGAIN&&errno!=EINTR){error="Diagnostic read failed";break;}
        if(!exited){auto w=waitpid(pid,&status,WNOHANG);if(w==pid)exited=true;else if(w<0&&errno!=EINTR){error="Wait failed";break;}}
        if(n<=0){pollfd p{fd[0],POLLIN,0};poll(&p,1,25);}
    }
    close(fd[0]);if(!error.empty()){if(!exited){kill(-pid,SIGKILL);while(waitpid(pid,&status,0)<0&&errno==EINTR){}}return {false,error};}
    return {WIFEXITED(status)&&WEXITSTATUS(status)==0,std::move(out)};
}
DiagnosticResult run_diagnostic(const std::vector<std::string>& args,ExecutionLimits limits){
    for(auto p:{"/opt/homebrew/bin/openshell","/usr/local/bin/openshell"}) if(access(p,X_OK)==0)return run_fixed(p,args,limits);
    return {false,"OpenShell executable not found in standard installation locations"};
}
DiagnosticResult ExecutionBroker::patch_request(const std::string& request){
    if(locked_){record("denied: patch diagnostics locked");return {false,"Diagnostics locked"};}
    record("requested operator patch bridge");
    auto finish=[&](DiagnosticResult r){record(r.ok?"patch bridge completed":"patch bridge failed; diagnostics locked");if(!r.ok)locked_=true;return r;};
    if(request.size()>128*1024)return finish({false,"Patch request too large"});
    const char* python=nullptr;
    for(auto p:{"/opt/homebrew/bin/python3","/usr/local/bin/python3","/usr/bin/python3"})if(access(p,X_OK)==0){python=p;break;}
    if(!python)return finish({false,"Python 3 not found"});
    char path[]="/tmp/catai-patch-XXXXXX";int fd=mkstemp(path);if(fd<0)return finish({false,"Cannot create private request"});
    struct Cleanup {const char* p;~Cleanup(){unlink(p);}} cleanup{path};
    size_t offset=0;while(offset<request.size()){auto n=write(fd,request.data()+offset,request.size()-offset);if(n<0&&errno==EINTR)continue;if(n<=0){close(fd);return finish({false,"Request write failed"});}offset+=n;}
    if(close(fd))return finish({false,"Request close failed"});
    return finish(run_fixed(python,{"-I",CATAI_PATCH_SCRIPT,path},{180,262144}));
}
void ExecutionBroker::record(std::string e){if(audit_.size()==256)audit_.erase(audit_.begin());audit_.push_back(std::to_string(std::time(nullptr))+" "+e);}
void ExecutionBroker::lock(){locked_=true;record("operator lock; diagnostics disabled until restart");}
DiagnosticResult ExecutionBroker::run(Diagnostic op){
    if(locked_){record("denied: diagnostics locked");return {false,"Diagnostics locked; restart session to retry. Model tools always denied."};}
    std::vector<std::string> args;std::string name;
    switch(op){
    case Diagnostic::Status:name="status";args={"sandbox","get","catai-probe"};break;
    case Diagnostic::Resources:name="resources";args={"sandbox","exec","-n","catai-probe","--timeout","15","--no-tty","--","/bin/bash","-eu","-c","getconf _NPROCESSORS_ONLN; grep -E 'MemTotal|SwapTotal' /proc/meminfo; df -h /sandbox /tmp; ulimit -a"};break;
    case Diagnostic::Verify:name="verify";args={"sandbox","exec","-n","catai-probe","--timeout","15","--no-tty","--","/bin/bash","-eu","-c","test \"$(id -u)\" = 1000; test -d /sandbox; test -w /sandbox; echo 'Preliminary UID and workspace checks passed; not security certification'"};break;
    case Diagnostic::RepositoryProbe:
        name="repository-probe";
        args={"sandbox","exec","-n","catai-probe","--timeout","15","--no-tty","--","/bin/bash","-eu","-c",
            "test \"$(id -u)\" = 1000; test -d /sandbox; umask 077; d=$(mktemp -d /sandbox/catai-source.XXXXXXXX); trap 'rm -f -- \"$d/probe.hpp\"; rmdir -- \"$d\"' EXIT; printf '%s\\n' '#pragma once' 'inline constexpr int probe_workers = 4;' > \"$d/probe.hpp\"; test -f \"$d/probe.hpp\"; test ! -L \"$d/probe.hpp\"; head -c 1537 -- \"$d/probe.hpp\""};break;
    default:record("denied: unknown operation");return {false,"Unknown operation"};
    }
    record("requested "+name);DiagnosticResult r;
    try{r=runner_(args,op==Diagnostic::RepositoryProbe?ExecutionLimits{20,2048}:ExecutionLimits{});
        if(op==Diagnostic::RepositoryProbe&&r.ok&&r.output!="#pragma once\ninline constexpr int probe_workers = 4;\n")r={false,"Unexpected sandbox source response; diagnostics locked"};}catch(...){r={false,"Diagnostic runner failed"};}
    record(name+(r.ok?" completed":" failed; diagnostics locked"));if(!r.ok)locked_=true;return r;
}
bool ExecutionBroker::save(std::string& path)const{
    char p[]="catai-audit-XXXXXX";int fd=mkstemp(p);if(fd<0)return false;path=p;bool ok=true;
    for(auto& e:audit_){auto line=e+"\n";size_t off=0;while(off<line.size()){auto n=write(fd,line.data()+off,line.size()-off);if(n<0&&errno==EINTR)continue;if(n<=0){ok=false;break;}off+=n;}if(!ok)break;}
    if(close(fd))ok=false;return ok;
}
}
