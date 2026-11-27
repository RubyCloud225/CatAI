#pragma once
#include <functional>
#include <string>
#include <string_view>
#include <ostream>
namespace catai {
using Stream = std::function<void(bool,std::string_view)>; // true = reasoning
class ThinkSplitter {
public:
    explicit ThinkSplitter(Stream sink):sink_(std::move(sink)){}
    void feed(std::string_view bytes);
    void finish();
    bool thinking() const noexcept {return thinking_;}
private:
    Stream sink_; std::string pending_; bool thinking_=true;
};
// Model output is data, never terminal commands. Buffer lines for syntax colouring.
class StreamRenderer {
public:
    StreamRenderer(std::ostream& out,bool color,bool thinking):out_(out),color_(color),show_(thinking){}
    void feed(bool thinking,std::string_view text);
    void finish();
private:
    void line(std::string_view);
    std::ostream& out_; bool color_,show_,started_=false,thinking_=true,code_=false,partial_=false;
    std::string pending_;
};
std::string highlight_code(std::string_view line,bool color);
}
