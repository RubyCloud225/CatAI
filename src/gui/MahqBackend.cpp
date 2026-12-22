#include "MahqBackend.hpp"
#include "catai/OllamaClient.hpp"
#include <QElapsedTimer>
#include <QFile>
#include <QFileInfo>
#include <QDir>
#include <QProcess>
#include <QProcessEnvironment>
#include <QTemporaryDir>
#include <algorithm>
#include <sstream>
#include <stdexcept>

namespace catai::desktop {
namespace {
constexpr int max_tokens=64;
constexpr qint64 max_response=64*32;
constexpr qint64 timeout_ms=10*60*1000;
QString executablePath(){return qEnvironmentVariable("CATAI_MAHQ_RUNTIME");}
QString modelPath(){return qEnvironmentVariable("CATAI_MAHQ_MODEL");}
bool validPaths(const QString& executable,const QString& model){
    const QFileInfo binary(executable),dir(model);
    return binary.isAbsolute()&&binary.isFile()&&binary.isExecutable()&&
           dir.isAbsolute()&&dir.isDir()&&
           QFileInfo(QDir(model).filePath("COMPLETE")).isFile()&&
           QFileInfo(QDir(model).filePath("checkpoint.txt")).isFile();
}
QByteArray readBounded(const QString& path,qint64 cap){
    QFile file(path);
    if(!file.open(QIODevice::ReadOnly)||file.size()>cap)
        throw std::runtime_error("MAHQ output unavailable or oversized");
    const auto bytes=file.read(cap+1);
    if(bytes.size()>cap||file.error()!=QFileDevice::NoError||!file.atEnd())
        throw std::runtime_error("MAHQ output read failed");
    return bytes;
}
// Keep valid UTF-8 and ordinary code whitespace; escape control bytes.
// Invalid UTF-8 becomes the Unicode replacement character in the GUI.
std::string displayBytes(const QByteArray& input){
    QByteArray safe;
    constexpr char hex[]="0123456789abcdef";
    for(unsigned char b:input){
        if((b<32&&b!='\n'&&b!='\t')||b==127){
            safe+="\\x";safe+=hex[b>>4];safe+=hex[b&15];
        }else safe+=static_cast<char>(b);
    }
    return QString::fromUtf8(safe).toUtf8().toStdString();
}
}
bool MahqBackend::configured(){return validPaths(executablePath(),modelPath());}
MahqBackend::MahqBackend(){
    const auto executable=executablePath(),model=modelPath();
    if(!validPaths(executable,model))
        throw std::runtime_error("Set CATAI_MAHQ_RUNTIME and CATAI_MAHQ_MODEL to absolute local paths");
    executable_=QFileInfo(executable).canonicalFilePath();
    model_=QFileInfo(model).canonicalFilePath();
    if(executable_.isEmpty()||model_.isEmpty())
        throw std::runtime_error("MAHQ paths could not be resolved");
}
std::vector<std::string> MahqBackend::models(){return {"MAHQ Native"};}
void MahqBackend::unload(const Profile&){}
InferenceResult MahqBackend::generate(const Profile& profile,const std::string& prompt,Cancel cancel){
    if(prompt.empty()||prompt.size()>32768||prompt.find('\0')!=std::string::npos)
        throw std::runtime_error("MAHQ prompt must contain 1..32768 bytes and no NUL");
    if(profile.max_tokens<1)throw std::runtime_error("MAHQ token budget exhausted");
    const int limit=std::min(profile.max_tokens,max_tokens);
    const auto cancelled=[&]{return cancel&&cancel();};
    if(cancelled())throw Cancelled();
    QTemporaryDir temp;
    if(!temp.isValid())throw std::runtime_error("MAHQ private request directory unavailable");
    const auto promptPath=temp.filePath("prompt.txt"),response=temp.filePath("response.txt");
    QFile input(promptPath);
    if(!input.open(QIODevice::WriteOnly|QIODevice::NewOnly)||
       input.write(prompt.data(),static_cast<qint64>(prompt.size()))!=static_cast<qint64>(prompt.size())||
       !input.flush())throw std::runtime_error("MAHQ prompt write failed");
    input.close();
    QProcess process;
    auto env=QProcessEnvironment::systemEnvironment();
    env.insert("MAHQ_THERMAL_PROFILE","eco");
    env.insert("MAHQ_GENERATIVE_BACKEND","cpu");
    env.insert("OMP_NUM_THREADS","2");
    process.setProcessEnvironment(env);
    process.setWorkingDirectory(temp.path());
    process.setStandardOutputFile(QProcess::nullDevice());
    process.setStandardErrorFile(QProcess::nullDevice());
    QElapsedTimer timer;timer.start();
    process.start(executable_,{"--generate",model_,promptPath,response,QString::number(limit)});
    if(!process.waitForStarted(3000))
        throw std::runtime_error("MAHQ runtime could not start");
    const auto stop=[&]{
        if(process.state()!=QProcess::NotRunning){
            process.kill();process.waitForFinished(3000);
        }
    };
    try {
        while(process.state()!=QProcess::NotRunning){
            if(cancelled())throw Cancelled();
            if(timer.elapsed()>=timeout_ms)throw std::runtime_error("MAHQ request timed out");
            process.waitForFinished(50);
        }
        if(cancelled())throw Cancelled();
        if(process.exitStatus()!=QProcess::NormalExit||process.exitCode()!=0)
            throw std::runtime_error("MAHQ runtime failed (exit "+std::to_string(process.exitCode())+
                                     "); run mahq_inference --generate in Terminal for diagnostics");
        const auto meta=readBounded(response+".meta",256);
        std::istringstream fields(meta.toStdString());
        std::string tag,reason,extra;int width=0,count=-1;long long size=-1;
        if(!(fields>>tag>>width>>count>>size>>reason)||(fields>>extra)||
           tag!="MAHQ_RESPONSE_V1"||(width!=4&&width!=8)||
           count<0||count>limit||size<0||size>max_response||size>count*32ll||size<count||
           !((reason=="eos"&&count<limit)||(reason=="token_limit"&&count==limit)))
            throw std::runtime_error("MAHQ response metadata invalid");
        const auto raw=readBounded(response,max_response);
        if(raw.size()!=size)throw std::runtime_error("MAHQ response byte count mismatch");
        if(cancelled())throw Cancelled();
        InferenceResult result;
        result.text=displayBytes(raw);
        result.reason=reason=="eos"?"stop":"length";
        result.tokens=result.answer_count=count;
        result.total_ns=timer.nsecsElapsed();
        // Runtime includes checkpoint load; do not invent a separate evaluation time.
        return result;
    }catch(...){stop();throw;}
}
}
